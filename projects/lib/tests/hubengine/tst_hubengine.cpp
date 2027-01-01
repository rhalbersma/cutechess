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
#include <QSettings>
#include <QTemporaryDir>
#include <board/boardfactory.h>
#include <board/draughtsreferee.h>
#include <enginecheckoption.h>
#include <enginecombooption.h>
#include <engineconfiguration.h>
#include <enginespinoption.h>
#include <enginetextoption.h>
#include <hubengine.h>

/*
 * The other end of the line: it keeps what Cute Chess says and answers what the
 * test tells it to.
 */
class FakeEngine: public QIODevice
{
	public:
		FakeEngine() { open(QIODevice::ReadWrite | QIODevice::Unbuffered); }

		void say(const QByteArray& line)
		{
			m_output += line + '\n';
			emit readyRead();
		}

		// What Cute Chess said since the last time.
		QStringList heard()
		{
			QStringList lines = QString(m_input).split('\n', Qt::SkipEmptyParts);
			m_input.clear();
			return lines;
		}

		bool isSequential() const override { return true; }
		qint64 bytesAvailable() const override { return m_output.size() + QIODevice::bytesAvailable(); }
		bool canReadLine() const override { return m_output.contains('\n') || QIODevice::canReadLine(); }

	protected:
		qint64 readData(char* data, qint64 maxSize) override
		{
			const qint64 size = qMin(maxSize, qint64(m_output.size()));
			memcpy(data, m_output.constData(), size_t(size));
			m_output.remove(0, size);
			return size;
		}

		qint64 writeData(const char* data, qint64 size) override
		{
			m_input.append(data, size);
			return size;
		}

	private:
		QByteArray m_output;
		QByteArray m_input;
};

class tst_HubEngine: public QObject
{
	Q_OBJECT

	private slots:
		void initTestCase();
		void init();
		void cleanup();
		void readsTheParameters();
		void plays10x10WithoutAVariant();
		void saysWhyItDoesntStart();
		void sendsTheOptions();
		void startsAGame();
		void startsTheNextGame();
		void waitsForASlowStart();
		void sendsTheLevel_data() const;
		void sendsTheLevel();
		void readsTheMove_data() const;
		void readsTheMove();
		void refusesAnIllegalMove();
		void losesWithoutAMove();
		void readsTheThinking();
		void forgetsAMoveAfterTheGame();
		void quitsWhileItWaits();

	private:
		void handshake();
		void newGame(const QString& variant = "international");
		void thinkOfAMove();

		HubEngine* m_engine;
		FakeEngine* m_line;
		HubEngine* m_opponent;
		QScopedPointer<Chess::Board> m_board;
};

void tst_HubEngine::initTestCase()
{
	QCoreApplication::setOrganizationName("cutechess");
	QCoreApplication::setApplicationName("tst_hubengine");
}

void tst_HubEngine::init()
{
	if (DraughtsReferee::variants().isEmpty())
		QSKIP("The library ludi_dref isn't there");

	m_engine = new HubEngine(this);
	m_opponent = new HubEngine(this);
	m_line = new FakeEngine;
	m_engine->setDevice(m_line);
}

void tst_HubEngine::cleanup()
{
	qDeleteAll(findChildren<HubEngine*>(Qt::FindDirectChildrenOnly));
	m_board.reset();
}

// As much as an engine has to say before its first game.
void tst_HubEngine::handshake()
{
	m_engine->start();
	m_line->say("id name=Scan version=3.1");
	m_line->say("param name=variant value=normal type=enum values=\"normal killer frisian\"");
	m_line->say("param name=threads value=1 type=int min=1 max=16");
	m_line->say("param name=ponder value=true type=bool");
	m_line->say("param name=dir value=\"my files\" type=string");
	m_line->say("param name=style value=solid type=enum values=\"solid wild\"");
	m_line->say("wait");
}

void tst_HubEngine::newGame(const QString& variant)
{
	m_board.reset(Chess::BoardFactory::create(variant));
	m_board->setFenString(m_board->defaultFenString());
	m_engine->newGame(Chess::Side::White, m_opponent, m_board.data());
}

// Until the engine is thinking in its first game
void tst_HubEngine::thinkOfAMove()
{
	handshake();
	m_engine->setTimeControl(TimeControl("60+1"));
	newGame();
	m_line->say("ready");
	m_engine->go();
	m_line->say("pong");
	m_line->heard();
	QCOMPARE(m_engine->state(), ChessPlayer::Thinking);
}

void tst_HubEngine::readsTheParameters()
{
	m_engine->start();
	QCOMPARE(m_line->heard(), QStringList("hub"));
	QCOMPARE(m_engine->state(), ChessPlayer::Starting);

	handshake();
	QCOMPARE(m_engine->state(), ChessPlayer::Idle);
	QCOMPARE(m_engine->name(), QString("Scan 3.1"));
	QCOMPARE(m_engine->variants(), QStringList({"international", "killer", "frisian"}));

	const QList<EngineOption*> options = m_engine->options();
	QCOMPARE(options.size(), 4);
	const auto threads = dynamic_cast<EngineSpinOption*>(options.at(0));
	QVERIFY(threads != nullptr);
	QCOMPARE(threads->name(), QString("threads"));
	QCOMPARE(threads->value().toInt(), 1);
	QCOMPARE(threads->max(), 16);
	QVERIFY(dynamic_cast<EngineCheckOption*>(options.at(1)) != nullptr);
	QCOMPARE(options.at(1)->value().toBool(), true);
	QVERIFY(dynamic_cast<EngineTextOption*>(options.at(2)) != nullptr);
	QCOMPARE(options.at(2)->value().toString(), QString("my files"));
	const auto style = dynamic_cast<EngineComboOption*>(options.at(3));
	QVERIFY(style != nullptr);
	QCOMPARE(style->choices(), QStringList({"solid", "wild"}));
}

void tst_HubEngine::plays10x10WithoutAVariant()
{
	m_engine->start();
	m_line->say("wait");
	QCOMPARE(m_engine->variants(), QStringList("international"));
	m_line->heard();

	newGame();
	QCOMPARE(m_line->heard(), QStringList("init"));
}

void tst_HubEngine::saysWhyItDoesntStart()
{
	m_engine->start();
	m_line->say("error message=\"there is no book\"");
	QCOMPARE(m_engine->errorString(), QString("there is no book"));
}

void tst_HubEngine::sendsTheOptions()
{
	m_engine->setOption("threads", 4);
	m_engine->setOption("dir", "other files");
	m_engine->setOption("ponder", false);
	m_engine->setOption("style", "wild");
	handshake();
	QStringList heard = m_line->heard();
	QCOMPARE(heard.takeFirst(), QString("hub"));
	heard.sort();
	QCOMPARE(heard, QStringList({"set-param name=dir value=\"other files\"",
				     "set-param name=ponder value=false",
				     "set-param name=style value=wild",
				     "set-param name=threads value=4"}));

	QTest::ignoreMessage(QtWarningMsg, "Invalid value for option threads: 17");
	m_engine->setOption("threads", 17);
	QTest::ignoreMessage(QtWarningMsg, "Scan 3.1 doesn't have option hash");
	m_engine->setOption("hash", 1);
	QCOMPARE(m_line->heard(), QStringList());
}

void tst_HubEngine::startsAGame()
{
	handshake();
	m_line->heard();
	m_engine->setTimeControl(TimeControl("60+1"));
	newGame("frisian");
	QCOMPARE(m_line->heard(), QStringList({"set-param name=variant value=frisian", "init"}));

	// It waits for the engine, which reads its files now.
	m_engine->go();
	QCOMPARE(m_line->heard(), QStringList());
	m_line->say("ready");
	QCOMPARE(m_line->heard(), QStringList({"new-game",
		"pos pos=Wbbbbbbbbbbbbbbbbbbbbeeeeeeeeeewwwwwwwwwwwwwwwwwwww",
		"level time=60.000 inc=1.000", "go think"}));
}

void tst_HubEngine::startsTheNextGame()
{
	thinkOfAMove();
	m_line->say("done move=32-28");
	m_engine->endGame(Chess::Result(Chess::Result::Resignation, Chess::Side::White));
	QCOMPARE(m_line->heard(), QStringList("ping"));
	m_line->say("pong");
	QCOMPARE(m_engine->state(), ChessPlayer::Idle);

	// The same variant doesn't need init again, another one does.
	newGame();
	QCOMPARE(m_line->heard(), QStringList("new-game"));
	m_engine->endGame(Chess::Result(Chess::Result::Resignation, Chess::Side::White));
	m_line->say("pong");
	m_line->heard();
	newGame("killer");
	QCOMPARE(m_line->heard(), QStringList({"set-param name=variant value=killer", "init"}));
	m_line->say("ready");
	QCOMPARE(m_line->heard(), QStringList("new-game"));
}

void tst_HubEngine::waitsForASlowStart()
{
	// Engines normally have 15 seconds to answer, here 150 milliseconds.
	QTemporaryDir dir;
	QSettings::setDefaultFormat(QSettings::IniFormat);
	QSettings::setPath(QSettings::IniFormat, QSettings::UserScope, dir.path());
	QSettings().setValue("Timing/PingTimeout", 150);
	m_engine->applyConfiguration(EngineConfiguration());
	handshake();
	newGame();
	QTest::qWait(400);
	QVERIFY(m_engine->state() != ChessPlayer::Disconnected);
	m_line->say("ready");

	// After that the engine has to be quick again.
	QTest::ignoreMessage(QtWarningMsg, QRegularExpression("no response to ping"));
	m_engine->go();
	QTRY_COMPARE_WITH_TIMEOUT(m_engine->state(), ChessPlayer::Disconnected, 1000);
}

void tst_HubEngine::sendsTheLevel_data() const
{
	QTest::addColumn<QString>("timeControl");
	QTest::addColumn<int>("depth");
	QTest::addColumn<int>("nodes");
	QTest::addColumn<QString>("level");

	QTest::newRow("whole game") << "60" << 0 << 0 << "level time=60.000";
	QTest::newRow("increment") << "1+0.01" << 0 << 0 << "level time=1.000 inc=0.010";
	QTest::newRow("moves") << "40/60" << 0 << 0 << "level moves=40 time=60.000";
	QTest::newRow("infinite") << "inf" << 0 << 0 << "level infinite";
	QTest::newRow("depth") << "inf" << 9 << 0 << "level depth=9";
	QTest::newRow("nodes") << "inf" << 0 << 100000 << "level nodes=100000";
	QTest::newRow("move time") << "st" << 0 << 0 << "level move-time=0.100";
}

void tst_HubEngine::sendsTheLevel()
{
	QFETCH(QString, timeControl);
	QFETCH(int, depth);
	QFETCH(int, nodes);
	QFETCH(QString, level);

	TimeControl tc;
	if (timeControl == "st")
		tc.setTimePerMove(100);
	else
		tc = TimeControl(timeControl);
	tc.setPlyLimit(depth);
	tc.setNodeLimit(nodes);

	handshake();
	m_engine->setTimeControl(tc);
	newGame();
	m_line->say("ready");
	m_engine->go();
	m_line->say("pong");
	QVERIFY2(m_line->heard().contains(level), qPrintable(level));
}

void tst_HubEngine::readsTheMove_data() const
{
	QTest::addColumn<QByteArray>("answer");

	QTest::newRow("move") << QByteArray("done move=32-28");
	QTest::newRow("with a move to ponder on") << QByteArray("done move=32-28 ponder=19-23");
	QTest::newRow("end of line of Windows") << QByteArray("done move=32-28\r");
}

void tst_HubEngine::readsTheMove()
{
	QFETCH(QByteArray, answer);

	thinkOfAMove();
	QSignalSpy moves(m_engine, SIGNAL(moveMade(Chess::Move)));
	m_line->say(answer);
	QCOMPARE(moves.count(), 1);
	const auto move = moves.at(0).at(0).value<Chess::Move>();
	QCOMPARE(m_board->moveString(move, Chess::Board::StandardAlgebraic), QString("32-28"));
}

void tst_HubEngine::refusesAnIllegalMove()
{
	thinkOfAMove();
	QSignalSpy claims(m_engine, SIGNAL(resultClaim(Chess::Result)));
	m_line->say("done move=32-26");
	QCOMPARE(claims.count(), 1);
	const auto result = claims.at(0).at(0).value<Chess::Result>();
	QCOMPARE(result.type(), Chess::Result::IllegalMove);
	QCOMPARE(result.winner(), Chess::Side(Chess::Side::Black));
}

void tst_HubEngine::losesWithoutAMove()
{
	thinkOfAMove();
	QSignalSpy claims(m_engine, SIGNAL(resultClaim(Chess::Result)));
	m_line->say("done");
	QCOMPARE(claims.count(), 1);
	QCOMPARE(claims.at(0).at(0).value<Chess::Result>().type(), Chess::Result::StalledConnection);
}

void tst_HubEngine::readsTheThinking()
{
	thinkOfAMove();
	m_line->say("info depth=12 mean-depth=11.5 score=-0.35 nodes=123456 time=0.25 nps=0.5 pv=\"32-28 19-23\"");
	const MoveEvaluation& eval = m_engine->evaluation();
	QCOMPARE(eval.depth(), 12);
	QCOMPARE(eval.score(), -35);
	QCOMPARE(eval.nodeCount(), quint64(123456));
	QCOMPARE(eval.time(), 250);
	QCOMPARE(eval.pv(), QString("32-28 19-23"));
}

void tst_HubEngine::forgetsAMoveAfterTheGame()
{
	thinkOfAMove();
	QSignalSpy moves(m_engine, SIGNAL(moveMade(Chess::Move)));
	m_engine->endGame(Chess::Result(Chess::Result::Adjudication));
	QCOMPARE(m_line->heard(), QStringList("stop"));
	m_line->say("done move=32-28");
	QCOMPARE(moves.count(), 0);
	QCOMPARE(m_line->heard(), QStringList("ping"));
	m_line->say("pong");
	QCOMPARE(m_engine->state(), ChessPlayer::Idle);
}

void tst_HubEngine::quitsWhileItWaits()
{
	handshake();
	newGame();
	m_line->heard();
	m_engine->quit();
	QCOMPARE(m_line->heard(), QStringList("quit"));
	m_line->say("ready");
	QCOMPARE(m_line->heard(), QStringList());
}

QTEST_GUILESS_MAIN(tst_HubEngine)
#include "tst_hubengine.moc"
