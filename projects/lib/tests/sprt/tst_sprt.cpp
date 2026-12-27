#include <QtTest/QTest>
#include <sprt.h>


class tst_Sprt: public QObject
{
	Q_OBJECT

	private slots:
		void sprt_data() const;
		void sprt();
		void twoSided_data() const;
		void twoSided();
		void twoSidedDecisionIsFinal();

	private:
		void addGames(Sprt& sprt, int wins, int losses, int draws) const;
		bool fuzzyCompare(double val1, double val2);
};


bool tst_Sprt::fuzzyCompare(double val1, double val2)
{
	double delta = 0.01;
	return (val1 - delta <= val2 && val1 + delta >= val2);
}

void tst_Sprt::sprt_data() const
{
	QTest::addColumn<double>("elo0");
	QTest::addColumn<double>("elo1");
	QTest::addColumn<double>("alpha");
	QTest::addColumn<double>("beta");
	QTest::addColumn<int>("wins");
	QTest::addColumn<int>("losses");
	QTest::addColumn<int>("draws");
	QTest::addColumn<double>("llr");
	QTest::addColumn<double>("lbound");
	QTest::addColumn<double>("ubound");

	QTest::newRow("test1")
		<< 0.0
		<< 10.0
		<< 0.01
		<< 0.01
		<< 1477
		<< 1351
		<< 2942
		<< 2.52
		<< -4.6
		<< 4.6;

	QTest::newRow("test2")
		<< 0.0
		<< 10.0
		<< 0.01
		<< 0.01
		<< 555
		<< 555
		<< 298
		<< -0.74
		<< -4.6
		<< 4.6;

	QTest::newRow("test3")
		<< 0.0
		<< 10.0
		<< 0.01
		<< 0.01
		<< 3
		<< 149
		<< 1
		<< -4.69
		<< -4.6
		<< 4.6;
}

void tst_Sprt::sprt()
{
	QFETCH(double, elo0);
	QFETCH(double, elo1);
	QFETCH(double, alpha);
	QFETCH(double, beta);
	QFETCH(int, wins);
	QFETCH(int, losses);
	QFETCH(int, draws);
	QFETCH(double, llr);
	QFETCH(double, lbound);
	QFETCH(double, ubound);

	Sprt sprt;
	sprt.initialize(elo0, elo1, alpha, beta);

	for (int i = 0; i < wins; i++)
		sprt.addGameResult(Sprt::Win);
	for (int i = 0; i < losses; i++)
		sprt.addGameResult(Sprt::Loss);
	for (int i = 0; i < draws; i++)
		sprt.addGameResult(Sprt::Draw);

	Sprt::Status status = sprt.status();
	QVERIFY(fuzzyCompare(status.llr, llr));
	QVERIFY(fuzzyCompare(status.lBound, lbound));
	QVERIFY(fuzzyCompare(status.uBound, ubound));
}

void tst_Sprt::addGames(Sprt& sprt, int wins, int losses, int draws) const
{
	// Mix the results, because the order matters to a two-sided test
	const qint64 count = wins + losses + draws;
	int w = 0;
	int l = 0;
	int d = 0;
	for (qint64 i = 1; i <= count; i++)
	{
		for (; w < wins * i / count; w++)
			sprt.addGameResult(Sprt::Win);
		for (; l < losses * i / count; l++)
			sprt.addGameResult(Sprt::Loss);
		for (; d < draws * i / count; d++)
			sprt.addGameResult(Sprt::Draw);
	}
}

void tst_Sprt::twoSided_data() const
{
	QTest::addColumn<int>("wins");
	QTest::addColumn<int>("losses");
	QTest::addColumn<int>("draws");
	QTest::addColumn<int>("result");

	QTest::newRow("no games") << 0 << 0 << 0 << int(Sprt::Continue);
	QTest::newRow("too few games") << 20 << 18 << 60 << int(Sprt::Continue);
	QTest::newRow("first is stronger") << 700 << 400 << 900 << int(Sprt::AcceptH1);
	QTest::newRow("second is stronger") << 400 << 700 << 900 << int(Sprt::AcceptH2);
	QTest::newRow("equal") << 2500 << 2500 << 5000 << int(Sprt::AcceptH0);
}

void tst_Sprt::twoSided()
{
	QFETCH(int, wins);
	QFETCH(int, losses);
	QFETCH(int, draws);
	QFETCH(int, result);

	Sprt sprt;
	sprt.initialize(0.0, 10.0, 0.05, 0.05, true);
	QVERIFY(sprt.isTwoSided());
	addGames(sprt, wins, losses, draws);

	const Sprt::Status status = sprt.status();
	QCOMPARE(int(status.result), result);

	// The bounds are those of a one-sided test with half of alpha
	Sprt oneSided;
	oneSided.initialize(0.0, 10.0, 0.025, 0.05);
	QVERIFY(!oneSided.isTwoSided());
	addGames(oneSided, wins, losses, draws);
	QCOMPARE(status.lBound, oneSided.status().lBound);
	QCOMPARE(status.uBound, oneSided.status().uBound);
	QCOMPARE(status.llr, oneSided.status().llr);

	// llr2 is what llr is with the players swapped
	Sprt swapped;
	swapped.initialize(0.0, 10.0, 0.05, 0.05, true);
	addGames(swapped, losses, wins, draws);
	QCOMPARE(status.llr2, swapped.status().llr);
	QCOMPARE(status.llr, swapped.status().llr2);
}

void tst_Sprt::twoSidedDecisionIsFinal()
{
	Sprt sprt;
	sprt.initialize(0.0, 10.0, 0.05, 0.05, true);
	addGames(sprt, 700, 400, 900);
	QCOMPARE(sprt.status().result, Sprt::AcceptH1);

	// Games that were still going on don't change the outcome
	addGames(sprt, 0, 300, 0);
	QCOMPARE(sprt.status().result, Sprt::AcceptH1);
}

QTEST_MAIN(tst_Sprt)
#include "tst_sprt.moc"
