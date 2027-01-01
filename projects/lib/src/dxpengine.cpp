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

#include "dxpengine.h"
#include <QDir>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTimer>
#include "timecontrol.h"

DxpEngine::DxpEngine(QObject* parent)
	: HubEngine(parent),
	  m_silenceTimer(new QTimer(this)),
	  m_hasMoved(false)
{
	m_silenceTimer->setSingleShot(true);
	connect(m_silenceTimer, SIGNAL(timeout()), this, SLOT(onSilence()));
	connect(this, SIGNAL(moveMade(Chess::Move)), this, SLOT(onMoveMade()));
	connect(this, SIGNAL(disconnected()), m_silenceTimer, SLOT(stop()));
}

QString DxpEngine::findBridge(const QString& programs,
			      QString& command,
			      QStringList& arguments)
{
	static const QRegularExpression serialPort("^(COM[0-9]+:?|/dev/.+)$",
						   QRegularExpression::CaseInsensitiveOption);
	static const QRegularExpression address("^([^\\s:/\\\\]+)(?::([0-9]+))?$");

	QStringList where;
	QString name("dxp_bridge");
	if (QFileInfo(command).fileName().compare("dam.exe", Qt::CaseInsensitive) == 0)
	{
		name = "dam22_bridge";
		where << QDir::toNativeSeparators(QFileInfo(command).absoluteFilePath());
	}
	else if (serialPort.match(command).hasMatch())
	{
		if (command.endsWith(':'))
			command.chop(1);
		where << "serial=" + command;
	}
	else
	{
		const QRegularExpressionMatch match = address.match(command);
		const int port = match.captured(2).isEmpty() ? 27531 : match.captured(2).toInt();
		if (!match.hasMatch() || port < 1 || port > 65535
		||  command.endsWith(".exe", Qt::CaseInsensitive))
			return tr("With protocol dxp the command is where the program waits, "
				  "such as localhost:27531 or COM2, or Dam's DAM.EXE, and not %1")
			       .arg(command);
		where << match.captured(1) << QString::number(port);
	}

#ifdef Q_OS_WIN
	name += ".exe";
#endif
	const QFileInfo bridge(QDir(programs), name);
	if (!bridge.isFile())
		return tr("Protocol dxp needs %1, which is not in %2")
		       .arg(name, QDir::toNativeSeparators(bridge.absolutePath()));

	command = bridge.absoluteFilePath();
	arguments = where + arguments;
	return QString();
}

QString DxpEngine::checkTimeControl(const TimeControl& timeControl)
{
	const int minute = 60000;
	if (!timeControl.isInfinite()
	&&  !timeControl.isHourglass()
	&&  timeControl.timePerMove() == 0
	&&  timeControl.movesPerTc() == 0
	&&  timeControl.timeIncrement() == 0
	&&  timeControl.plyLimit() == 0
	&&  timeControl.nodeLimit() == 0
	&&  timeControl.timePerTc() >= minute
	&&  timeControl.timePerTc() % minute == 0)
		return QString();
	return tr("Protocol dxp only has whole minutes for a whole game, without an increment, "
		  "such as tc=5:00");
}

QString DxpEngine::protocol() const
{
	return "dxp";
}

void DxpEngine::startThinking()
{
	// A program that is set to have a human play asks that human first.
	const int minimumTime = 15000;
	if (!m_hasMoved)
		m_silenceTimer->start(qMax(minimumTime, timeControl()->timeLeft() / 10));
	HubEngine::startThinking();
}

void DxpEngine::onMoveMade()
{
	m_hasMoved = true;
	m_silenceTimer->stop();
}

void DxpEngine::onSilence()
{
	if (state() == Thinking)
		qWarning("%s has not made a move yet. Does it ask whether to accept the game? "
			 "Then accept it, and set the program to have the computer play",
			 qUtf8Printable(name()));
}
