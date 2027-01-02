#include <QtTest/QtTest>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QScopedPointer>
#include <QTemporaryDir>
#include <QThread>
#include <board/board.h>
#include <board/boardfactory.h>
#include <chessgame.h>
#include <chessplayer.h>
#include <enginebuilder.h>
#include <engineconfiguration.h>
#include <enginefactory.h>
#include <openingsuite.h>
#include <pgngame.h>
#include <pgnstream.h>
#include <extension.h>
#include <referee.h>
#include <timecontrol.h>

class tst_Extension: public QObject
{
	Q_OBJECT

	private slots:
		void initTestCase();
		void brokenExtensions_data();
		void brokenExtensions();
		void variants();
		void game();
		void misere();
		void positions();
		void threads();
		void pgn();
		void epd();
		void pgnOpenings();
		void refereeStops();
		void bridge();
		void claims_data();
		void claims();
		void engineDoesNotStart();
};

static QJsonObject program(const QString& command, const QString& argument)
{
	return QJsonObject{{"command", command}, {"arguments", QJsonArray{argument}}};
}

static void write(const QString& path, const QByteArray& text)
{
	QFile file(path);
	QVERIFY(file.open(QIODevice::WriteOnly));
	file.write(text);
}

static Chess::Board* create(const QString& variant)
{
	Chess::Board* board = Chess::BoardFactory::create(variant);
	if (board != nullptr)
		board->reset();
	return board;
}

void tst_Extension::initTestCase()
{
	QTemporaryDir dir;
	QVERIFY(dir.isValid());

	// The program is in the folder of the extension, as it would be
	const QFileInfo nim(NIM_PROGRAM);
	QVERIFY(QDir(dir.path()).mkpath("nim/bin"));
	QVERIFY(QDir(dir.path()).mkpath("other"));
	QJsonObject trusted(program(nim.absoluteFilePath(), "bridge"));
	trusted["trust"] = true;
	const QJsonObject json
	{
		{"name", "Nim"},
		{"referee", program(nim.absoluteFilePath(), "referee")},
		{"protocols", QJsonObject{{"nimp", program(nim.absoluteFilePath(), "bridge")},
					  {"trusted", trusted},
					  {"uci", program(nim.absoluteFilePath(), "bridge")}}},
		{"engines", "engines.json"}
	};
	write(dir.filePath("nim/engines.json"), "[]");
	write(dir.filePath("nim/extension.json"), QJsonDocument(json).toJson());

	QTest::ignoreMessage(QtWarningMsg, "There is already a protocol uci");
	Extension::loadAll(dir.path());
	Extension::loadAll(dir.filePath("nothing"));
	QCOMPARE(Extension::catalogs().size(), 1);
	QCOMPARE(Extension::catalogs()[0].fileName, dir.filePath("nim/engines.json"));
	QCOMPARE(Extension::catalogs()[0].folder, dir.filePath("nim"));
}

void tst_Extension::brokenExtensions_data()
{
	QTest::addColumn<QByteArray>("json");

	QTest::newRow("no JSON") << QByteArray("name: Nim");
	QTest::newRow("no command") << QByteArray(R"({"referee": {}})");
	QTest::newRow("no program") << QByteArray(R"({"referee": {"command": "there/is/no/referee"}})");
	QTest::newRow("no bridge") << QByteArray(R"({"protocols": {"new": {}}})");
	QTest::newRow("no engines") << QByteArray(R"({"engines": "engines.json"})");
}

void tst_Extension::brokenExtensions()
{
	QFETCH(QByteArray, json);

	QTemporaryDir dir;
	QString error;
	QVERIFY(!Extension::load(dir.path(), &error));
	QVERIFY(!error.isEmpty());

	error.clear();
	write(dir.filePath("extension.json"), json);
	QVERIFY(!Extension::load(dir.path(), &error));
	QVERIFY(!error.isEmpty());
	QVERIFY(!EngineFactory::protocols().contains("new"));
}

void tst_Extension::variants()
{
	const QStringList variants(Chess::BoardFactory::variants());
	QVERIFY(variants.contains("nim"));
	QVERIFY(variants.contains("nim-misere"));
	QVERIFY(!variants.contains("heap"));
	QCOMPARE(Extension::variant("heap"), QString("nim"));
	QCOMPARE(Extension::variant("nim"), QString("nim"));
	QCOMPARE(Extension::variant("standard"), QString("standard"));
	QVERIFY(EngineFactory::protocols().contains("nimp"));
	QVERIFY(Extension::bridge("uci").command.isEmpty());
}

void tst_Extension::game()
{
	QScopedPointer<Chess::Board> board(create("nim"));
	QVERIFY(board != nullptr);
	QCOMPARE(board->variant(), QString("nim"));
	QCOMPARE(board->width(), 1);
	QCOMPARE(board->height(), 10);
	QCOMPARE(board->fenString(), QString("10 white"));
	QCOMPARE(board->startingFenString(), QString("10 white"));
	QCOMPARE(board->sideToMove(), Chess::Side(Chess::Side::White));
	QCOMPARE(board->legalMoves().size(), 3);
	QCOMPARE(board->pgnTags().size(), 1);
	QCOMPARE(board->pgnTags().first().second, QString("10 in all"));

	const quint64 key = board->key();
	for (const QString str : {"3", "3x", "2"})
	{
		const Chess::Move move(board->moveFromString(str));
		QVERIFY(board->isLegalMove(move));
		QCOMPARE(board->moveString(move, Chess::Board::LongAlgebraic), str.left(1));
		QCOMPARE(board->moveString(move, Chess::Board::StandardAlgebraic), str.left(1) + 'x');
		QVERIFY(board->moveFromGenericMove(board->genericMove(move)) == move);
		board->makeMove(move);
		QVERIFY(board->key() != key);
	}
	QCOMPARE(board->fenString(), QString("2 black"));
	QCOMPARE(board->sideToMove(), Chess::Side(Chess::Side::Black));
	QCOMPARE(board->legalMoves().size(), 2);
	QVERIFY(board->moveFromString("3").isNull());
	QVERIFY(board->result().isNone());

	QScopedPointer<Chess::Board> copy(board->copy());
	copy->makeMove(copy->moveFromString("2"));
	QCOMPARE(copy->result().winner(), Chess::Side(Chess::Side::Black));
	QCOMPARE(copy->result().description(), QString("Black wins: last stone"));
	QVERIFY(copy->legalMoves().isEmpty());
	QCOMPARE(board->fenString(), QString("2 black"));

	while (board->plyCount() > 0)
		board->undoMove();
	QCOMPARE(board->fenString(), QString("10 white"));
	QCOMPARE(board->key(), key);
	QCOMPARE(board->sideToMove(), Chess::Side(Chess::Side::White));
}

void tst_Extension::misere()
{
	// Both boards ask the same referee
	QScopedPointer<Chess::Board> nim(create("nim"));
	QScopedPointer<Chess::Board> misere(create("nim-misere"));
	for (Chess::Board* board : {nim.data(), misere.data()})
	{
		QVERIFY(board->setFenString("1 black"));
		QCOMPARE(board->startingSide(), Chess::Side(Chess::Side::Black));
	}
	nim->makeMove(nim->moveFromString("1"));
	misere->makeMove(misere->moveFromString("1"));
	QCOMPARE(nim->result().winner(), Chess::Side(Chess::Side::Black));
	QCOMPARE(misere->result().winner(), Chess::Side(Chess::Side::White));
}

void tst_Extension::positions()
{
	QScopedPointer<Chess::Board> board(create("nim"));
	board->makeMove(board->moveFromString("3"));
	QVERIFY(!board->setFenString(""));
	QVERIFY(!board->setFenString("many white"));
	QCOMPARE(board->fenString(), QString("7 black"));
	QVERIFY(board->setFenString("4 white"));
	QCOMPARE(board->plyCount(), 0);
	QCOMPARE(board->legalMoves().size(), 3);
}

void tst_Extension::threads()
{
	// A board is made in one thread, and used in another
	QScopedPointer<Chess::Board> board(create("nim"));
	QScopedPointer<QThread> thread(QThread::create([&]()
	{
		for (const char* str : {"3", "3", "3", "1"})
			board->makeMove(board->moveFromString(str));
	}));
	thread->start();
	QVERIFY(thread->wait());
	QCOMPARE(board->fenString(), QString("0 white"));
	QCOMPARE(board->result().winner(), Chess::Side(Chess::Side::Black));
}

void tst_Extension::pgn()
{
	const QByteArray text("[Variant \"nim\"]\n[FEN \"8 black\"]\n\n1... 1x {a comment} 2. 3x 3x 3.1x 1-0\n");
	PgnStream in(&text);
	PgnGame game;
	QVERIFY(game.read(in));
	QCOMPARE(game.moves().size(), 4);
	QCOMPARE(game.moves().at(1).moveString, QString("3x"));
	QCOMPARE(game.result().winner(), Chess::Side(Chess::Side::White));
}

void tst_Extension::epd()
{
	QTemporaryDir dir;
	write(dir.filePath("nim.epd"), "9 black id \"nine\";\n5 white\n");
	OpeningSuite suite(dir.filePath("nim.epd"), OpeningSuite::EpdFormat);
	suite.setEpdFieldCount(QScopedPointer<Chess::Board>(create("nim"))->epdFieldCount());
	QVERIFY(suite.initialize());
	QCOMPARE(suite.nextGame(10).startingFenString(), QString("9 black"));
	QCOMPARE(suite.nextGame(10).startingFenString(), QString("5 white"));
	QCOMPARE(QScopedPointer<Chess::Board>(create("standard"))->epdFieldCount(), 0);
}

void tst_Extension::pgnOpenings()
{
	QTemporaryDir dir;
	write(dir.filePath("nim.pgn"),
	      "[Event \"1\"]\n\n1. 3x 1x *\n\n"
	      "[Event \"2\"]\n[Variant \"nim-misere\"]\n\n1. 2x *\n\n"
	      "[Event \"3\"]\n[FEN \"8 black\"]\n\n1... 1x *\n\n"
	      "[Event \"4\"]\n[FEN \"7 black\"]\n\n*\n");
	OpeningSuite suite(dir.filePath("nim.pgn"), OpeningSuite::PgnFormat);
	suite.setVariant("nim");
	QVERIFY(suite.initialize());
	for (const int size : {2, 1, 1, 0, 2})
		QCOMPARE(suite.nextGame(10).moves().size(), size);
}

void tst_Extension::refereeStops()
{
	Referee fragile(NIM_PROGRAM, QStringList("fragile"));
	Referee::Position position;
	for (const char* fen : {"1 white", "1 black", "1 white"})
	{
		QVERIFY(fragile.position("nim-misere", fen, QStringList("1"), &position));
		QCOMPARE(position.fen.left(1), QString("0"));
		QCOMPARE(position.result.winner(), position.side);
	}
	QVERIFY(!fragile.position("nim-misere", QString(), QStringList("4"), &position));
	QCOMPARE(fragile.errorString(), QString("illegal 4"));
}

void tst_Extension::bridge()
{
	EngineConfiguration config("", "an engine", "nimp");
	config.addArgument("with");
	config.addArgument("arguments");

	QString error;
	QScopedPointer<ChessPlayer> player(EngineBuilder(config).create(nullptr, nullptr, nullptr, &error));
	QVERIFY2(player != nullptr, qPrintable(error));
	QTRY_COMPARE(player->name(), QString("an engine with arguments"));
	QTRY_VERIFY(player->supportsVariant("nim-misere"));
	player->kill();
}

void tst_Extension::claims_data()
{
	QTest::addColumn<QString>("protocol");
	QTest::addColumn<QString>("claim");
	QTest::addColumn<QString>("result");

	QTest::newRow("resign") << "nimp" << "resign" << "0-1 {White resigns}";
	QTest::newRow("draw") << "trusted" << "draw" << "1/2-1/2 {Draw by adjudication: claimed by white}";
	QTest::newRow("win") << "trusted" << "win" << "1-0 {White wins by adjudication: claimed by white}";
	QTest::newRow("untrusted draw") << "nimp" << "draw" << "0-1 {Black wins by adjudication: Invalid result claim}";
	QTest::newRow("untrusted win") << "nimp" << "win" << "0-1 {Black wins by adjudication: Invalid result claim}";
	QTest::newRow("not a claim") << "trusted" << "lose" << "0-1 {White makes an illegal move: lose}";
}

void tst_Extension::claims()
{
	QFETCH(QString, protocol);
	QFETCH(QString, claim);
	QFETCH(QString, result);

	PgnGame pgn;
	ChessGame game(create("nim"), &pgn);
	game.setTimeControl(TimeControl("10"));
	for (const auto side : {Chess::Side::White, Chess::Side::Black})
	{
		EngineConfiguration config("", claim, protocol);
		game.setPlayer(side, EngineBuilder(config).create(nullptr, nullptr, nullptr, nullptr));
	}
	QSignalSpy finished(&game, SIGNAL(finished(ChessGame*, Chess::Result)));
	game.start();
	QTRY_COMPARE(finished.count(), 1);
	QCOMPARE(game.result().toVerboseString(), result);
}

void tst_Extension::engineDoesNotStart()
{
	const EngineConfiguration config("", NIM_PROGRAM, "uci");
	QScopedPointer<ChessPlayer> player(EngineBuilder(config).create(nullptr, nullptr, nullptr, nullptr));
	QVERIFY(player != nullptr);
	QTRY_COMPARE(player->state(), ChessPlayer::Disconnected);
	QCOMPARE(player->errorString(), QString("no engine"));
}

QTEST_MAIN(tst_Extension)
#include "tst_extension.moc"
