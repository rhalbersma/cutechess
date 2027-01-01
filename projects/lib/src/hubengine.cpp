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

#include "hubengine.h"

#include <QTimer>
#include <QMap>
#include <QRegularExpression>
#include "board/draughtsboard.h"
#include "enginecheckoption.h"
#include "enginecombooption.h"
#include "engineconfiguration.h"
#include "enginespinoption.h"
#include "enginetextoption.h"
#include "timecontrol.h"
// Last, as on Windows it defines min and max
#include "engineprocess.h"

namespace {

// The variants by the names that Hub has for them.
const QMap<QString, QString>& variantNames()
{
	static const QMap<QString, QString> names = []()
	{
		QMap<QString, QString> map;
		const QStringList variants = DraughtsReferee::variants();
		for (const QString& variant : variants)
			map[DraughtsReferee(variant).hubVariant()] = variant;
		return map;
	}();
	return names;
}

// Splits a line such as: param name=book value="my book" type=string
QString split(const QString& line, QMap<QString, QString>& args)
{
	QString command;
	int i = 0;
	while (i < line.size())
	{
		if (line.at(i).isSpace())
		{
			i++;
			continue;
		}
		QString name;
		QString value;
		while (i < line.size() && !line.at(i).isSpace() && line.at(i) != '=')
			name += line.at(i++);
		if (i < line.size() && line.at(i) == '=')
		{
			i++;
			const bool quoted = i < line.size() && line.at(i) == '"';
			if (quoted)
				i++;
			while (i < line.size() && (quoted ? line.at(i) != '"' : !line.at(i).isSpace()))
				value += line.at(i++);
			if (quoted)
				i++;
		}
		if (command.isEmpty())
			command = name;
		else
			args[name] = value;
	}
	return command;
}

QString quoted(const QString& value)
{
	if (!value.isEmpty() && !value.contains(' ') && !value.contains('='))
		return value;
	return '"' + value + '"';
}

QString seconds(int milliseconds)
{
	return QString::number(qMax(milliseconds, 0) / 1000.0, 'f', 3);
}

} // namespace

HubEngine::HubEngine(QObject* parent)
	: ChessEngine(parent),
	  m_limitTimer(new QTimer(this)),
	  m_moveOverhead(0),
	  m_ignoreThinking(false),
	  m_hasVariants(false),
	  m_isChanged(false),
	  m_isQuitting(false)
{
	setName("HubEngine");
	m_limitTimer->setSingleShot(true);
	m_limitTimer->setTimerType(Qt::PreciseTimer);
	connect(m_limitTimer, SIGNAL(timeout()), this, SLOT(onTimeLimit()));
	connect(this, SIGNAL(moveMade(Chess::Move)), m_limitTimer, SLOT(stop()));
}

void HubEngine::applyConfiguration(const EngineConfiguration& configuration)
{
	ChessEngine::applyConfiguration(configuration);
	m_moveOverhead = configuration.moveOverhead();
	if (m_moveOverhead < 0)
		m_moveOverhead = defaultMoveOverhead();
	m_timeManager = TimeManager(m_moveOverhead);
}

int HubEngine::defaultMoveOverhead() const
{
	return 0;
}

TimeManager::Plan HubEngine::planTime()
{
	const TimeControl* tc = timeControl();
	const TimeControl* other = opponent()->timeControl();
	const int otherTime = other->isInfinite() ? tc->timeLeft() : other->timeLeft();
	const TimeManager::Plan plan = m_timeManager.plan({ tc->timeLeft(), tc->timeIncrement(), tc->movesLeft(),
							    otherTime, board()->plyCount() });
	// Not at the maximum of the plan: in a fast game that comes before some
	// engines have found any move. For the same reason an engine that gets
	// very little time isn't stopped at all, as it won't take long.
	const int minimumLimit = 20;
	if (plan.limit >= minimumLimit)
		m_limitTimer->start(plan.limit);
	else
		m_limitTimer->stop();
	return plan;
}

void HubEngine::onTimeLimit()
{
	if (state() == Thinking)
		sendStop();
}

QString HubEngine::protocol() const
{
	return "hub";
}

Chess::DraughtsBoard* HubEngine::draughtsBoard()
{
	// An engine that speaks Hub has no other variants than these
	const auto draughts = dynamic_cast<Chess::DraughtsBoard*>(board());
	Q_ASSERT(draughts != nullptr);
	return draughts;
}

bool HubEngine::sendPing()
{
	if (m_isQuitting)
		return false;
	write("ping");
	return true;
}

void HubEngine::sendStop()
{
	write("stop");
}

void HubEngine::sendQuit()
{
	// What still waited for an answer of the engine doesn't matter any more.
	clearWriteBuffer();
	write("quit", Unbuffered);
	m_isQuitting = true;

	// Some engines, such as Scan, don't end before there is nothing to read.
	if (const auto process = qobject_cast<EngineProcess*>(device()))
		process->closeWriteChannel();
}

void HubEngine::startProtocol()
{
	write("hub");
}

void HubEngine::startGame()
{
	const QString variant = draughtsBoard()->hubVariant();
	m_ignoreThinking = false;
	m_limitTimer->stop();
	m_timeManager.reset();

	if (variant != m_variant || m_isChanged)
	{
		if (m_hasVariants)
			write("set-param name=variant value=" + variant);
		write("init");
		// What follows waits for the engine's answer, "ready". That can
		// take long, when the engine has to read endgame databases.
		const int timeoutFactor = 10;
		ping(false, timeoutFactor);
		m_variant = variant;
		m_isChanged = false;
	}
	write("new-game");
}

void HubEngine::endGame(const Chess::Result& result)
{
	m_ignoreThinking = true;
	if (stopThinking())
		ping(false);
	ChessEngine::endGame(result);
}

void HubEngine::makeMove(const Chess::Move&)
{
	// The whole position goes out before the engine thinks.
}

void HubEngine::startThinking()
{
	write("pos " + draughtsBoard()->hubPosition());

	const TimeControl* tc = timeControl();
	QString level("level");
	if (tc->plyLimit() > 0)
		level += QString(" depth=%1").arg(tc->plyLimit());
	if (tc->nodeLimit() > 0)
		level += QString(" nodes=%1").arg(tc->nodeLimit());
	if (tc->isInfinite())
	{
		if (tc->plyLimit() == 0 && tc->nodeLimit() == 0)
			level += " infinite";
	}
	else if (tc->timePerMove() > 0)
		level += " move-time=" + seconds(tc->timeLeft());
	else
		level += clockArguments();
	write(level);
	write("go think");
}

QString HubEngine::clockArguments()
{
	const TimeControl* tc = timeControl();
	const int timeLeft = m_moveOverhead > 0 ? planTime().timeLeft : tc->timeLeft();
	QString args;
	if (tc->movesLeft() > 0)
		args += QString(" moves=%1").arg(tc->movesLeft());
	// The engine adds the increment for this move itself.
	args += " time=" + seconds(timeLeft - tc->timeIncrement());
	if (tc->timeIncrement() > 0)
		args += " inc=" + seconds(tc->timeIncrement());
	return args;
}

void HubEngine::sendOption(const QString& name, const QVariant& value)
{
	m_isChanged = true;
	write(QString("set-param name=%1 value=%2").arg(name, quoted(value.toString())));
}

void HubEngine::parseParameter(const QMap<QString, QString>& args)
{
	const QString name = args.value("name");
	const QString value = args.value("value");
	const QString type = args.value("type");
	const QStringList values = args.value("values").split(' ', Qt::SkipEmptyParts);

	if (name == "variant")
	{
		m_hasVariants = true;
		for (const QString& v : values)
		{
			if (variantNames().contains(v))
				addVariant(variantNames().value(v));
		}
		return;
	}
	if (type == "int")
		addOption(new EngineSpinOption(name, value.toInt(), value.toInt(),
					       args.value("min", QString::number(INT_MIN)).toInt(),
					       args.value("max", QString::number(INT_MAX)).toInt()));
	else if (type == "bool")
		addOption(new EngineCheckOption(name, value == "true", value == "true"));
	else if (type == "enum")
		addOption(new EngineComboOption(name, value, value, values));
	else
		addOption(new EngineTextOption(name, value, value));
}

void HubEngine::parseInfo(const QMap<QString, QString>& args)
{
	if (m_ignoreThinking || state() != Thinking || args.value("pv").isEmpty())
		return;

	MoveEvaluation eval;
	eval.setDepth(args.value("depth").toInt());
	eval.setScore(qRound(args.value("score").toDouble() * 100));
	eval.setTime(qRound(args.value("time").toDouble() * 1000));
	eval.setNodeCount(args.value("nodes").toULongLong());
	eval.setPv(args.value("pv"));
	m_eval = eval;
	emit thinking(m_eval);
}

void HubEngine::parseDone(const QMap<QString, QString>& args)
{
	if (state() != Thinking || m_ignoreThinking)
	{
		pong();
		return;
	}
	QString text = args.value("move");
	// A bridge has nothing else to say when the engine behind it is gone or
	// doesn't want to play. An error came before that.
	if (text.isEmpty())
	{
		forfeit(Chess::Result::StalledConnection);
		return;
	}
	// Some engines write 07-12 for 7-12.
	static const QRegularExpression leadingZeros("(?<![0-9])0+(?=[0-9])");
	text.remove(leadingZeros);
	const Chess::Move move = board()->moveFromString(text);
	if (move.isNull())
	{
		forfeit(Chess::Result::IllegalMove, text);
		return;
	}
	emitMove(move);
}

void HubEngine::parseLine(const QString& line)
{
	QMap<QString, QString> args;
	const QString command = split(line, args);

	if (command == "id")
	{
		if (name() == "HubEngine" && !args.value("name").isEmpty())
			setName((args.value("name") + ' ' + args.value("version")).trimmed());
	}
	else if (command == "param")
		parseParameter(args);
	else if (command == "wait")
	{
		if (state() != Starting)
			return;
		if (variants().isEmpty())
			addVariant("international");
		onProtocolStart();
		emit ready();
	}
	else if (command == "ready" || command == "pong")
		pong();
	else if (command == "info")
		parseInfo(args);
	else if (command == "done")
		parseDone(args);
	else if (command == "error" && state() == Starting)
		setError(args.value("message"));	// shown if it doesn't start
	else if (command == "error")
		qWarning("Error from %s: %s", qUtf8Printable(name()), qUtf8Printable(args.value("message")));
}
