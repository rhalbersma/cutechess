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
#include <cbengine.h>

class tst_CbEngine: public QObject
{
	Q_OBJECT

	private slots:
		void init();
		void findsTheBridge_data() const;
		void findsTheBridge();
		void keepsTheWorkingDirectory();
		void leavesAProgramAsItIs();
		void namesWhatIsMissing();

	private:
		void writeFile(const QString& name, const QByteArray& data = QByteArray());

		QScopedPointer<QTemporaryDir> m_dir;
};

#ifdef Q_OS_WIN
static const QString s_suffix(".exe");
#else
static const QString s_suffix;
#endif

// The parts of the header of a DLL that say what machine it is for.
static QByteArray dllFor(quint16 machine)
{
	QByteArray data(0x86, 0);
	data[0x3c] = char(0x80);
	data[0x84] = char(machine & 0xff);
	data[0x85] = char(machine >> 8);
	return data;
}

void tst_CbEngine::init()
{
	m_dir.reset(new QTemporaryDir);
	QVERIFY(m_dir->isValid());
	QVERIFY(QDir(m_dir->path()).mkpath("cb/engines"));
	QVERIFY(QDir(m_dir->path()).mkpath("programs"));
}

void tst_CbEngine::writeFile(const QString& name, const QByteArray& data)
{
	QFile file(m_dir->filePath(name));
	QVERIFY(file.open(QIODevice::WriteOnly));
	QCOMPARE(file.write(data), data.size());
}

void tst_CbEngine::findsTheBridge_data() const
{
	QTest::addColumn<QString>("dll");
	QTest::addColumn<int>("machine");
	QTest::addColumn<QString>("bridge");
	QTest::addColumn<QString>("folder");

	QTest::newRow("64 bits") << "cb/engines/a.dll" << 0x8664 << "cb_bridge" << "cb";
	QTest::newRow("32 bits") << "cb/engines/a.dll" << 0x14c << "cb_bridge32" << "cb";
	QTest::newRow("in another folder") << "cb/A.DLL" << 0x8664 << "cb_bridge" << "cb";
}

void tst_CbEngine::findsTheBridge()
{
	QFETCH(QString, dll);
	QFETCH(int, machine);
	QFETCH(QString, bridge);
	QFETCH(QString, folder);

	writeFile(dll, dllFor(quint16(machine)));
	writeFile("programs/cb_bridge" + s_suffix);
	writeFile("programs/cb_bridge32" + s_suffix);

	QString command = m_dir->filePath(dll);
	QString workingDirectory;
	QStringList arguments("extra");
	QCOMPARE(CbEngine::findBridge(m_dir->filePath("programs"), command, arguments, workingDirectory), QString());
	QCOMPARE(command, m_dir->filePath("programs/" + bridge + s_suffix));
	QCOMPARE(arguments, QStringList() << QDir::toNativeSeparators(m_dir->filePath(dll)) << "extra");
	QCOMPARE(workingDirectory, m_dir->filePath(folder));
}

void tst_CbEngine::keepsTheWorkingDirectory()
{
	writeFile("cb/engines/a.dll", dllFor(0x8664));
	writeFile("programs/cb_bridge" + s_suffix);

	QString command("engines/a.dll");
	QString workingDirectory = m_dir->filePath("cb");
	QStringList arguments;
	QCOMPARE(CbEngine::findBridge(m_dir->filePath("programs"), command, arguments, workingDirectory), QString());
	QCOMPARE(arguments, QStringList(QDir::toNativeSeparators(m_dir->filePath("cb/engines/a.dll"))));
	QCOMPARE(workingDirectory, m_dir->filePath("cb"));
}

void tst_CbEngine::leavesAProgramAsItIs()
{
	QString command("my_bridge");
	QString workingDirectory;
	QStringList arguments("a.dll");
	QCOMPARE(CbEngine::findBridge(m_dir->path(), command, arguments, workingDirectory), QString());
	QCOMPARE(command, QString("my_bridge"));
	QCOMPARE(arguments, QStringList("a.dll"));
	QVERIFY(workingDirectory.isEmpty());
}

void tst_CbEngine::namesWhatIsMissing()
{
	QString workingDirectory;
	QStringList arguments;
	QString command = m_dir->filePath("cb/engines/a.dll");
	QVERIFY(CbEngine::findBridge(m_dir->path(), command, arguments, workingDirectory).contains("a.dll"));

	writeFile("cb/engines/a.dll", dllFor(0x14c));
	QVERIFY(CbEngine::findBridge(m_dir->path(), command, arguments, workingDirectory).contains("cb_bridge32"));
}

QTEST_MAIN(tst_CbEngine)
#include "tst_cbengine.moc"
