#include <QtTest/QtTest>
#include <QTextStream>
#include <board/board.h>
#include <board/boardfactory.h>
#include <board/draughtsboard.h>
#include <epdrecord.h>
#include <pgngame.h>
#include <pgnstream.h>

using namespace Chess;

class tst_DraughtsBoard: public QObject
{
	Q_OBJECT

	private slots:
		void initTestCase();
		void moves_data() const;
		void moves();
		void results_data() const;
		void results();
		void invalidFen();
		void gameType();
		void epd();
		void pgn();
};

void tst_DraughtsBoard::initTestCase()
{
	if (DraughtsReferee::variants().isEmpty())
		QSKIP("The library ludi_dref is not here");
}

void tst_DraughtsBoard::moves_data() const
{
	QTest::addColumn<QString>("variant");
	QTest::addColumn<QString>("fen");
	QTest::addColumn<int>("moveCount");
	QTest::addColumn<QString>("move");
	QTest::addColumn<QString>("lan");
	QTest::addColumn<QString>("result");

	QTest::newRow("international")
		<< "international" << QString() << 9
		<< "32-28" << "32-28" << QString();
	QTest::newRow("checkers")
		<< "checkers" << QString() << 7
		<< "11-15" << "11-15" << QString();
	QTest::newRow("russian")
		<< "russian" << QString() << 7
		<< "c3-d4" << "22-18" << QString();
	QTest::newRow("capture")
		<< "international" << "W:W28:B12,22" << 1
		<< "28x8" << "28x8x12x22" << "B:W8";
}

void tst_DraughtsBoard::moves()
{
	QFETCH(QString, variant);
	QFETCH(QString, fen);
	QFETCH(int, moveCount);
	QFETCH(QString, move);
	QFETCH(QString, lan);
	QFETCH(QString, result);

	QScopedPointer<Board> board(BoardFactory::create(variant));
	QVERIFY(!board.isNull());
	QCOMPARE(board->variant(), variant);
	board->reset();
	if (!fen.isEmpty())
		QVERIFY(board->setFenString(fen));

	const QString start = board->fenString();
	const auto legalMoves = board->legalMoves();
	QCOMPARE(int(legalMoves.size()), moveCount);
	for (const Move& legalMove : legalMoves)
	{
		const QString str = board->moveString(legalMove, Board::LongAlgebraic);
		QVERIFY(board->moveFromString(str) == legalMove);
		board->makeMove(legalMove);
		QVERIFY(board->fenString() != start);
		board->undoMove();
		QCOMPARE(board->fenString(), start);
	}
	const Move m = board->moveFromString(move);
	QVERIFY(!m.isNull());
	QCOMPARE(board->moveString(m, Board::StandardAlgebraic), move);
	QCOMPARE(board->moveString(m, Board::LongAlgebraic), lan);
	board->makeMove(m);
	if (!result.isEmpty())
		QCOMPARE(board->fenString(), result);

	// The next game is on the same board
	QVERIFY(board->setFenString(start));
	QCOMPARE(board->fenString(), start);
	QCOMPARE(board->legalMoves().size(), legalMoves.size());
}

void tst_DraughtsBoard::results_data() const
{
	QTest::addColumn<QString>("variant");
	QTest::addColumn<QString>("fen");
	QTest::addColumn<QString>("result");

	QTest::newRow("start") << "international" << "W:W31-50:B1-20" << "*";
	QTest::newRow("white has no moves") << "international" << "W:W:B1" << "0-1";
	QTest::newRow("black has no moves") << "checkers" << "B:WK1:B" << "1-0";
	QTest::newRow("first king") << "breakthrough" << "B:WK1:B20" << "1-0";
	QTest::newRow("nothing left to give") << "losing" << "W:W:B1" << "1-0";
	QTest::newRow("one king each") << "frisian" << "W:WK46:BK4" << "1/2-1/2";
}

void tst_DraughtsBoard::results()
{
	QFETCH(QString, variant);
	QFETCH(QString, fen);
	QFETCH(QString, result);

	QScopedPointer<Board> board(BoardFactory::create(variant));
	QVERIFY(board->setFenString(fen));
	QCOMPARE(board->result().toShortString(), result);
}

void tst_DraughtsBoard::invalidFen()
{
	QScopedPointer<Board> board(BoardFactory::create("international"));
	board->reset();
	const QString fen = board->fenString();
	QVERIFY(!board->setFenString(QString()));
	QVERIFY(!board->setFenString("W:W99:B1"));
	QVERIFY(!board->setFenString("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1"));
	QCOMPARE(board->fenString(), fen);
}

void tst_DraughtsBoard::gameType()
{
	QCOMPARE(DraughtsBoard("russian").gameType(), QString("25,W,8,8,A0,0"));
	QCOMPARE(DraughtsBoard("checkers").gameType(), QString("21,B,8,8,N1,0"));
}

void tst_DraughtsBoard::epd()
{
	QString text("B:W21-32:B1-8,10-12,14 id \"ACF 1: 9-14\";\n"
		     "W:WK46:BK5\n");
	QTextStream stream(&text);
	EpdRecord record;
	QVERIFY(record.parse(stream));
	QScopedPointer<Board> board(BoardFactory::create("checkers"));
	QVERIFY(board->setFenString(record.fen()));
	QCOMPARE(record.operands("id").join(QString(" ")), QString("ACF 1: 9-14"));
	QVERIFY(record.parse(stream));
	QVERIFY(record.fen().startsWith("W:WK46:BK5"));
}

void tst_DraughtsBoard::pgn()
{
	QByteArray text("[Event \"?\"]\n[Variant \"international\"]\n[Result \"*\"]\n\n"
			"1. 32-28 19-23 2. 28x19 14x23 *\n");
	PgnStream in(&text);
	PgnGame game;
	QVERIFY(game.read(in));
	QCOMPARE(int(game.moves().size()), 4);
	QCOMPARE(game.moves().at(2).moveString, QString("28x19"));
}

QTEST_MAIN(tst_DraughtsBoard)
#include "tst_draughtsboard.moc"
