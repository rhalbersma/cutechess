#include <QtTest/QTest>
#include <QTemporaryDir>
#include <openingsuite.h>

class tst_OpeningSuite: public QObject
{
	Q_OBJECT

	private slots:
		void size_data();
		void size();
};

void tst_OpeningSuite::size_data()
{
	QTest::addColumn<QByteArray>("text");
	QTest::addColumn<OpeningSuite::Format>("format");
	QTest::addColumn<int>("size");

	const QByteArray fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - hmvc 0; fmvn 1;\n");
	const QByteArray game("[Event \"?\"]\n\n1. e4 e5 *\n\n");

	QTest::newRow("epd") << fen + fen + fen << OpeningSuite::EpdFormat << 3;
	QTest::newRow("epd with empty lines") << fen + "\n" + fen + "\n\n" << OpeningSuite::EpdFormat << 2;
	QTest::newRow("empty epd") << QByteArray() << OpeningSuite::EpdFormat << 0;
	QTest::newRow("pgn") << game + game << OpeningSuite::PgnFormat << 2;
	QTest::newRow("empty pgn") << QByteArray() << OpeningSuite::PgnFormat << 0;
}

void tst_OpeningSuite::size()
{
	QFETCH(QByteArray, text);
	QFETCH(OpeningSuite::Format, format);

	QTemporaryDir dir;
	QFile file(dir.filePath("openings"));
	QVERIFY(file.open(QIODevice::WriteOnly));
	file.write(text);
	file.close();

	QTEST(OpeningSuite(file.fileName(), format).size(), "size");
}

QTEST_MAIN(tst_OpeningSuite)
#include "tst_openingsuite.moc"
