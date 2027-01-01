/*
    This file is part of Cute Chess.
    Copyright (C) 2008-2018 Cute Chess authors

    Cute Chess is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Cute Chess is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Cute Chess.  If not, see <http://www.gnu.org/licenses/>.
*/

#include "referee.h"
#include <QDeadlineTimer>
#include <QThreadStorage>

namespace {

// A referee answers in less than a millisecond, unless the computer is very busy
const int s_timeout = 10000;

struct Referees
{
	QHash<QString, Referee*> items;
	~Referees()
	{
		qDeleteAll(items);
	}
};

QString firstWord(const QString& line)
{
	return line.section(' ', 0, 0);
}

QString afterFirstWord(const QString& line)
{
	return line.section(' ', 1);
}

} // anonymous namespace

Referee::Referee(const QString& program, const QStringList& arguments)
	: m_program(program),
	  m_arguments(arguments),
	  m_process(nullptr)
{
}

Referee::~Referee()
{
	stop();
}

Referee* Referee::instance(const QString& program, const QStringList& arguments)
{
	static QThreadStorage<Referees> storage;

	Referee*& referee = storage.localData().items[(QStringList(program) + arguments).join('\n')];
	if (referee == nullptr)
		referee = new Referee(program, arguments);
	return referee;
}

QString Referee::errorString() const
{
	return m_error;
}

bool Referee::start()
{
	if (m_process != nullptr && m_process->state() == QProcess::Running)
		return true;

	stop();
	m_process = new QProcess();
	m_process->setProcessChannelMode(QProcess::ForwardedErrorChannel);
	m_process->start(m_program, m_arguments);
	if (!m_process->waitForStarted())
	{
		m_error = tr("Cannot start referee %1: %2").arg(m_program, m_process->errorString());
		return false;
	}
	return true;
}

void Referee::stop()
{
	m_variant.clear();
	if (m_process == nullptr)
		return;

	if (m_process->state() == QProcess::Running)
	{
		m_process->write("quit\n");
		m_process->closeWriteChannel();
		if (!m_process->waitForFinished(1000))
		{
			m_process->kill();
			m_process->waitForFinished(1000);
		}
	}
	delete m_process;
	m_process = nullptr;
}

bool Referee::tryToAsk(const QString& question, QStringList* answer)
{
	static const QStringList lastWords =
	{
		"refereeok", "startpos", "result", "illegal", "error"
	};

	answer->clear();
	if (!start())
		return false;

	m_process->write(question.toUtf8() + '\n');
	QDeadlineTimer deadline(s_timeout);
	for (;;)
	{
		while (m_process->canReadLine())
		{
			answer->append(QString::fromUtf8(m_process->readLine()).trimmed());
			if (lastWords.contains(firstWord(answer->last())))
				return true;
		}
		if (!m_process->waitForReadyRead(int(deadline.remainingTime())))
		{
			m_error = tr("Referee %1 doesn't answer").arg(m_program);
			stop();
			return false;
		}
	}
}

bool Referee::setVariant(const QString& name, QStringList* answer)
{
	m_variant.clear();
	if (!tryToAsk("variant " + name, answer))
		return false;
	if (firstWord(answer->last()) == "startpos")
		m_variant = name;
	return true;
}

/*
 * A referee that has stopped is started again. That doesn't harm the games, as
 * the variant is all that it has to know about them.
 */
bool Referee::ask(const QString& question, const QString& lastWord, QStringList* answer)
{
	const QString variant(m_variant);

	if (!tryToAsk(question, answer))
	{
		if (!variant.isEmpty() && !setVariant(variant, answer))
			return false;
		if (!tryToAsk(question, answer))
			return false;
	}
	if (firstWord(answer->last()) == lastWord)
		return true;

	m_error = answer->last();
	return false;
}

bool Referee::variants(QList<Variant>* variants)
{
	variants->clear();

	QStringList answer;
	m_variant.clear();
	if (!ask("referee", "refereeok", &answer))
		return false;

	const QStringList lines(answer);
	for (const QString& line : lines)
	{
		if (firstWord(line) != "variant")
			continue;

		Variant variant;
		variant.aliases = afterFirstWord(line).split(' ', Qt::SkipEmptyParts);
		if (variant.aliases.isEmpty())
			continue;
		variant.name = variant.aliases.takeFirst();
		if (!setVariant(variant.name, &answer))
			return false;

		for (const QString& property : std::as_const(answer))
		{
			const QString word(firstWord(property));
			const QString value(afterFirstWord(property));
			if (word == "board")
			{
				variant.width = value.section(' ', 0, 0).toInt();
				variant.height = value.section(' ', 1, 1).toInt();
			}
			else if (word == "tag")
				variant.tags.append(qMakePair(firstWord(value), afterFirstWord(value)));
			else if (word == "startpos")
				variant.startingFen = value;
		}
		if (variant.width < 1 || variant.width > 30
		||  variant.height < 1 || variant.height > 30
		||  variant.startingFen.isEmpty())
		{
			m_error = tr("Referee %1 doesn't describe variant %2").arg(m_program, variant.name);
			return false;
		}
		variants->append(variant);
	}
	return true;
}

bool Referee::position(const QString& variant,
		       const QString& fen,
		       const QStringList& moves,
		       Position* position)
{
	QStringList answer;
	if (variant != m_variant && !setVariant(variant, &answer))
		return false;

	QString question("position ");
	question += fen.isEmpty() ? "startpos" : "fen " + fen;
	if (!moves.isEmpty())
		question += " moves " + moves.join(' ');
	if (!ask(question, "result", &answer))
		return false;

	*position = Position();
	for (const QString& line : std::as_const(answer))
	{
		const QString word(firstWord(line));
		const QString value(afterFirstWord(line));
		if (word == "position")
			position->fen = value;
		else if (word == "turn")
			position->side = value == "black" ? Chess::Side::Black : Chess::Side::White;
		else if (word == "moves")
		{
			const QStringList words(value.split(' ', Qt::SkipEmptyParts));
			position->moves.reserve(words.size());
			for (const QString& move : words)
			{
				const int i = move.indexOf('=');
				position->moves.append({ move.left(i), move.mid(i + 1) });
			}
		}
		else if (word == "result" && value != "none")
		{
			const QString reason(afterFirstWord(value));
			if (firstWord(value) == "draw")
				position->result = Chess::Result(Chess::Result::Draw,
								 Chess::Side::NoSide,
								 tr("Draw by %1").arg(reason));
			else
			{
				const Chess::Side winner(firstWord(value) == "black" ? Chess::Side::Black
										     : Chess::Side::White);
				position->result = Chess::Result(Chess::Result::Win,
								 winner,
								 tr("%1 wins: %2").arg(winner.toString(), reason));
			}
		}
	}
	if (position->side.isNull())
	{
		m_error = tr("Referee %1 doesn't say whose turn it is").arg(m_program);
		return false;
	}
	return true;
}
