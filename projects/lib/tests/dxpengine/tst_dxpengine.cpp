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

#include <QtTest/QtTest>
#include <QTemporaryDir>
#include <dxpengine.h>
#include <timecontrol.h>

class tst_DxpEngine: public QObject
{
	Q_OBJECT

	private slots:
		void findsTheBridge_data() const;
		void findsTheBridge();
		void refusesWhatIsNoPlace_data() const;
		void refusesWhatIsNoPlace();
		void startsDam();
		void namesWhatIsMissing();
		void checksTheTimeControl_data() const;
		void checksTheTimeControl();
};

#ifdef Q_OS_WIN
static const QString s_bridge("dxp_bridge.exe");
#else
static const QString s_bridge("dxp_bridge");
#endif

void tst_DxpEngine::findsTheBridge_data() const
{
	QTest::addColumn<QString>("command");
	QTest::addColumn<QStringList>("arguments");

	QTest::newRow("host and port") << "localhost:1234" << QStringList({"localhost", "1234"});
	QTest::newRow("host") << "192.168.0.1" << QStringList({"192.168.0.1", "27531"});
	QTest::newRow("serial port") << "COM2" << QStringList("serial=COM2");
	QTest::newRow("serial port with a colon") << "com12:" << QStringList("serial=com12");
	QTest::newRow("device") << "/dev/ttyS0" << QStringList("serial=/dev/ttyS0");
}

void tst_DxpEngine::findsTheBridge()
{
	QFETCH(QString, command);
	QFETCH(QStringList, arguments);

	QTemporaryDir dir;
	QFile file(dir.filePath(s_bridge));
	QVERIFY(file.open(QIODevice::WriteOnly));

	QStringList found;
	QCOMPARE(DxpEngine::findBridge(dir.path(), command, found), QString());
	QCOMPARE(command, dir.filePath(s_bridge));
	QCOMPARE(found, arguments);
}

void tst_DxpEngine::refusesWhatIsNoPlace_data() const
{
	QTest::addColumn<QString>("command");

	QTest::newRow("program") << "C:\\Damage\\DAMAGE.EXE";
	QTest::newRow("program without a folder") << "damage.exe";
	QTest::newRow("path") << "./dam";
	QTest::newRow("port that is no number") << "localhost:dam";
	QTest::newRow("port that is too high") << "localhost:65536";
}

void tst_DxpEngine::refusesWhatIsNoPlace()
{
	QFETCH(QString, command);

	QStringList arguments;
	QVERIFY(DxpEngine::findBridge(QString(), command, arguments).contains("localhost:27531"));
}

void tst_DxpEngine::startsDam()
{
	QTemporaryDir dir;
	QString command = dir.filePath("DAM.EXE");
	QStringList arguments;
	QVERIFY(DxpEngine::findBridge(dir.path(), command, arguments).contains("dam22_bridge"));

	const QString bridge = QString(s_bridge).replace("dxp", "dam22");
	QFile file(dir.filePath(bridge));
	QVERIFY(file.open(QIODevice::WriteOnly));
	QCOMPARE(DxpEngine::findBridge(dir.path(), command, arguments), QString());
	QCOMPARE(command, dir.filePath(bridge));
	QCOMPARE(arguments, QStringList(QDir::toNativeSeparators(dir.filePath("DAM.EXE"))));
}

void tst_DxpEngine::namesWhatIsMissing()
{
	QTemporaryDir dir;
	QString command("localhost");
	QStringList arguments;
	QVERIFY(DxpEngine::findBridge(dir.path(), command, arguments).contains(s_bridge));
}

void tst_DxpEngine::checksTheTimeControl_data() const
{
	QTest::addColumn<QString>("timeControl");
	QTest::addColumn<bool>("isRight");

	QTest::newRow("five minutes") << "5:00" << true;
	QTest::newRow("sixty seconds") << "60" << true;
	QTest::newRow("half a minute") << "30" << false;
	QTest::newRow("no whole minutes") << "90" << false;
	QTest::newRow("increment") << "60+1" << false;
	QTest::newRow("number of moves") << "40/60" << false;
	QTest::newRow("infinite") << "inf" << false;
}

void tst_DxpEngine::checksTheTimeControl()
{
	QFETCH(QString, timeControl);
	QFETCH(bool, isRight);

	QCOMPARE(DxpEngine::checkTimeControl(TimeControl(timeControl)).isEmpty(), isRight);
}

QTEST_MAIN(tst_DxpEngine)
#include "tst_dxpengine.moc"
