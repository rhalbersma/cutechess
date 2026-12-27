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
#include <timemanager.h>

class tst_TimeManager: public QObject
{
	Q_OBJECT

	private slots:
		void plan_data() const;
		void plan();
		void neverMoreThanTheClock();
		void lessWhenBehind();
};

void tst_TimeManager::plan_data() const
{
	QTest::addColumn<int>("start");
	QTest::addColumn<int>("time");
	QTest::addColumn<int>("increment");
	QTest::addColumn<int>("movesLeft");
	QTest::addColumn<int>("ply");
	QTest::addColumn<int>("timeLeft");
	QTest::addColumn<int>("optimum");
	QTest::addColumn<int>("maximum");
	QTest::addColumn<int>("limit");

	QTest::newRow("60+0.6, first move")
		<< 60600 << 60600 << 600 << 0 << 0 << 60080 << 1977 << 13587 << 49057;
	QTest::newRow("60+0.6, move 20")
		<< 60600 << 36600 << 600 << 0 << 40 << 36080 << 2576 << 17704 << 29625;
	QTest::newRow("10+0.1, move 40")
		<< 10100 << 3600 << 100 << 0 << 80 << 3080 << 282 << 1938 << 2904;
	QTest::newRow("1+0.01, first move")
		<< 1010 << 1010 << 10 << 0 << 1 << 490 << 9 << 31 << 807;
	QTest::newRow("1+0.01, move 40")
		<< 1010 << 360 << 10 << 0 << 81 << 160 << 6 << 41 << 281;
	QTest::newRow("0.2+0.002, move 20")
		<< 202 << 122 << 2 << 0 << 40 << 42 << 1 << 6 << 88;
	QTest::newRow("an almost empty clock")
		<< 202 << 20 << 2 << 0 << 120 << 1 << 1 << 6 << 6;
	QTest::newRow("75 moves in an hour")
		<< 3600000 << 3600000 << 0 << 75 << 0 << 3599480 << 63350 << 430780 << 2914910;
	QTest::newRow("one move in a minute")
		<< 60000 << 60000 << 0 << 1 << 80 << 59970 << 52800 << 52800 << 52800;
}

void tst_TimeManager::plan()
{
	QFETCH(int, start);
	QFETCH(int, time);
	QFETCH(int, increment);
	QFETCH(int, movesLeft);
	QFETCH(int, ply);

	TimeManager manager(10);
	manager.plan({ start, increment, movesLeft, start, ply % 2 });
	const TimeManager::Plan plan = manager.plan({ time, increment, movesLeft, time, ply });
	QTEST(plan.timeLeft, "timeLeft");
	QTEST(plan.optimum, "optimum");
	QTEST(plan.maximum, "maximum");
	QTEST(plan.limit, "limit");
}

void tst_TimeManager::neverMoreThanTheClock()
{
	for (int overhead : { 0, 10, 100 })
	{
		for (int increment : { 0, 1, 100, 5000 })
		{
			for (int time : { 2, 10, 50, 999, 1000, 60000, 7200000 })
			{
				for (int ply : { 0, 1, 80, 400 })
				{
					TimeManager manager(overhead);
					const TimeManager::Plan plan = manager.plan({ time, increment, 0, time, ply });
					QVERIFY(plan.timeLeft >= 1 && plan.timeLeft <= time);
					QVERIFY(plan.optimum >= 1 && plan.optimum <= plan.maximum);
					QVERIFY(plan.maximum <= plan.limit);
					QVERIFY(plan.limit < time);
				}
			}
		}
	}
}

void tst_TimeManager::lessWhenBehind()
{
	TimeManager manager;
	const int even = manager.plan({ 60000, 600, 0, 60000, 20 }).optimum;
	const int ahead = manager.plan({ 60000, 600, 0, 30000, 20 }).optimum;
	const int behind = manager.plan({ 60000, 600, 0, 120000, 20 }).optimum;
	QCOMPARE(ahead, even);
	QVERIFY(behind < even);
}

QTEST_MAIN(tst_TimeManager)
#include "tst_timemanager.moc"
