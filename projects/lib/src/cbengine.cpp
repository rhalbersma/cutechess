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

#include "cbengine.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QtEndian>

namespace {

// Whether a DLL is for 32 bits, going by the header that all of them have.
bool isFor32Bits(const QString& fileName)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly) || !file.seek(0x3c))
		return false;
	const QByteArray offset = file.read(4);
	if (offset.size() != 4 || !file.seek(qFromLittleEndian<quint32>(offset.constData()) + 4))
		return false;
	const QByteArray machine = file.read(2);
	return machine.size() == 2 && qFromLittleEndian<quint16>(machine.constData()) == 0x14c;
}

} // namespace

CbEngine::CbEngine(QObject* parent)
	: HubEngine(parent)
{
}

QString CbEngine::findBridge(const QString& programs,
			     QString& command,
			     QStringList& arguments,
			     QString& workingDirectory)
{
	if (!command.endsWith(".dll", Qt::CaseInsensitive))
		return QString();

	const QFileInfo dll(QDir(workingDirectory).absoluteFilePath(command));
	if (!dll.isFile())
		return tr("There is no engine %1").arg(QDir::toNativeSeparators(dll.absoluteFilePath()));

#ifdef Q_OS_WIN
	const QString suffix(".exe");
#else
	const QString suffix;
#endif
	const QString name = (isFor32Bits(dll.absoluteFilePath()) ? "cb_bridge32" : "cb_bridge") + suffix;
	const QFileInfo bridge(QDir(programs), name);
	if (!bridge.isFile())
		return tr("This engine needs %1, which is not in %2")
		       .arg(name, QDir::toNativeSeparators(bridge.absolutePath()));

	if (workingDirectory.isEmpty())
	{
		QDir dir = dll.absoluteDir();
		if (dir.dirName().compare("engines", Qt::CaseInsensitive) == 0)
			dir.cdUp();
		workingDirectory = dir.absolutePath();
	}
	command = bridge.absoluteFilePath();
	arguments.prepend(QDir::toNativeSeparators(dll.absoluteFilePath()));
	return QString();
}

QString CbEngine::protocol() const
{
	return "cb";
}

int CbEngine::defaultMoveOverhead() const
{
	return 10;
}

QString CbEngine::clockArguments()
{
	// The bridge passes this on to engines that don't know of the clock
	return HubEngine::clockArguments()
	       + QString(" average=%1").arg(planTime().optimum / 1000.0, 0, 'f', 3);
}
