#include <QtTest/QTest>
#include <normalizedelo.h>
#include <sprt.h>


class tst_Sprt: public QObject
{
	Q_OBJECT

	private slots:
		void sprt_data() const;
		void sprt();
		void normalizedElo();
		void normalizedLlr_data() const;
		void normalizedLlr();
		void pairs();

	private:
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

void tst_Sprt::normalizedElo()
{
	// An average of 0.01439 above 50% is 10 Elo
	NormalizedElo noDraws({ 485613, 0, 514387 });
	QVERIFY(fuzzyCompare(noDraws.diff(), 10.0));
	NormalizedElo manyDraws({ 35613, 900000, 64387 });
	QVERIFY(fuzzyCompare(manyDraws.diff(), 31.74));
	QVERIFY(fuzzyCompare(manyDraws.errorMargin(), 0.68));

	// Pairs of independent games give the same difference, and those with
	// two wins of the same color a larger one
	NormalizedElo independent({ 2500, 0, 5000, 0, 2500 });
	QVERIFY(fuzzyCompare(independent.diff(), 0.0));
	NormalizedElo games({ 400, 0, 600 });
	NormalizedElo pairs({ 160, 0, 480, 0, 360 });
	QVERIFY(fuzzyCompare(games.diff(), pairs.diff()));
	NormalizedElo biased({ 60, 0, 680, 0, 260 });
	QVERIFY(biased.diff() > pairs.diff() + 10.0);
}

void tst_Sprt::normalizedLlr_data() const
{
	QTest::addColumn<QVector<int>>("counts");
	QTest::addColumn<double>("elo0");
	QTest::addColumn<double>("elo1");
	QTest::addColumn<double>("llr");

	// From a separate program for the same formulas
	QTest::newRow("games") << QVector<int>{ 1351, 2942, 1477 } << 0.0 << 10.0 << 2.790;
	QTest::newRow("negative") << QVector<int>{ 1351, 2942, 1477 } << -5.0 << 30.0 << -2.754;
	QTest::newRow("pairs") << QVector<int>{ 500, 2000, 5000, 2300, 600 } << 0.0 << 10.0 << 13.633;
	QTest::newRow("many draws") << QVector<int>{ 5, 60, 4000, 120, 10 } << 0.0 << 10.0 << 8.270;
	QTest::newRow("only draws") << QVector<int>{ 0, 0, 10000, 0, 0 } << 0.0 << 10.0 << -14.738;
}

void tst_Sprt::normalizedLlr()
{
	QFETCH(QVector<int>, counts);
	QFETCH(double, elo0);
	QFETCH(double, elo1);
	QFETCH(double, llr);

	QVERIFY(fuzzyCompare(NormalizedElo(counts).llr(elo0, elo1), llr));
}

void tst_Sprt::pairs()
{
	Sprt sprt;
	sprt.initialize(0.0, 10.0, 0.05, 0.05, Sprt::NormalizedModel, true);
	QVERIFY(sprt.isOverPairs());

	// Every opening is won by the same color, which says nothing about the
	// players
	for (int i = 0; i < 5; i++)
		sprt.addPairResult(Sprt::Win, Sprt::Loss);
	sprt.addPairResult(Sprt::Win, Sprt::NoResult);
	QCOMPARE(sprt.status().result, Sprt::Continue);

	for (int i = 0; i < 1000 && sprt.status().result == Sprt::Continue; i++)
	{
		sprt.addPairResult(Sprt::Win, Sprt::Draw);
		sprt.addPairResult(Sprt::Draw, Sprt::Draw);
	}
	QCOMPARE(sprt.status().result, Sprt::AcceptH1);
}

QTEST_MAIN(tst_Sprt)
#include "tst_sprt.moc"
