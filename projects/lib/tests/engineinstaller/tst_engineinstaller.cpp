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
#include <QCryptographicHash>
#include <QTemporaryDir>
#include <QUrl>
#include <engineconfiguration.h>
#include <engineinstaller.h>
#include <enginemanager.h>

class tst_EngineInstaller: public QObject
{
	Q_OBJECT

	private slots:
		void init();
		void cleanup();

		void installsAnEngine();
		void installsWhatAnEngineUses();
		void keepsWhatIsConfigured();
		void leavesABrokenConfigurationAlone();
		void refusesAnotherDownload();
		void reportsWhatIsNotThere();
		void refusesACatalogThatIsNotComplete_data() const;
		void refusesACatalogThatIsNotComplete();
		void knowsThePlatform();
		void usesTheInstallerOfAnExtension();
		void readsSeveralCatalogs();

	private:
		QString path(const QString& name) const;
		void write(const QString& name, const QString& text) const;
		QString read(const QString& name) const;
		void writeCatalog(const QString& platform = EngineInstaller::defaultPlatform()) const;
		QList<EngineConfiguration> configured() const;

		QTemporaryDir* m_dir;
};

static const QString s_engine("This is an engine");

void tst_EngineInstaller::init()
{
	m_dir = new QTemporaryDir;
	QVERIFY(m_dir->isValid());
	write("toy.dll", s_engine);
}

void tst_EngineInstaller::cleanup()
{
	delete m_dir;
}

QString tst_EngineInstaller::path(const QString& name) const
{
	return m_dir->filePath(name);
}

void tst_EngineInstaller::write(const QString& name, const QString& text) const
{
	QFile file(path(name));
	QVERIFY(file.open(QIODevice::WriteOnly));
	file.write(text.toUtf8());
}

QString tst_EngineInstaller::read(const QString& name) const
{
	QFile file(path(name));
	return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

void tst_EngineInstaller::writeCatalog(const QString& platform) const
{
	const QByteArray hash = QCryptographicHash::hash(s_engine.toUtf8(), QCryptographicHash::Sha256);
	write("catalog.json",
	      QString("[{\"id\": \"toy\", \"version\": \"1.0\", \"platform\": \"%1\", "
		      "\"website\": \"https://example.com\", \"url\": \"%2\", \"sha256\": \"%3\", "
		      "\"kind\": \"file\", \"engine\": {\"name\": \"Toy 1.0\", \"command\": \"toy.dll\", "
		      "\"protocol\": \"cb\", \"arguments\": [\"a\", \"b c\"]}}]")
	      .arg(platform, QUrl::fromLocalFile(path("toy.dll")).toString(),
		   QString::fromLatin1(hash.toHex())));
}

QList<EngineConfiguration> tst_EngineInstaller::configured() const
{
	EngineManager manager;
	manager.loadEngines(path("engines.json"));
	return manager.engines();
}

void tst_EngineInstaller::installsAnEngine()
{
	writeCatalog();
	EngineInstaller installer(path("engines.json"));
	QVERIFY2(installer.loadCatalog(path("catalog.json"), m_dir->path()), qUtf8Printable(installer.errorString()));
	QVERIFY2(installer.install("Toy"), qUtf8Printable(installer.errorString()));
	QCOMPARE(installer.engineName(), QString("Toy 1.0"));
	QCOMPARE(read("engines/toy-1.0/toy.dll"), s_engine);

	const auto engines = configured();
	QCOMPARE(engines.size(), 1);
	QCOMPARE(engines[0].name(), QString("Toy 1.0"));
	QCOMPARE(QDir::fromNativeSeparators(engines[0].command()), path("engines/toy-1.0/toy.dll"));
	QCOMPARE(engines[0].arguments(), QStringList({"a", "b c"}));
	QCOMPARE(EngineConfiguration(engines[0].toVariant()).arguments(), engines[0].arguments());

	// Nothing is left of the download, and it isn't needed again.
	QCOMPARE(QDir(path("engines")).entryList(QDir::AllEntries | QDir::NoDotAndDotDot),
		 QStringList("toy-1.0"));
	QVERIFY(QFile::remove(path("toy.dll")));
	QVERIFY(installer.install("toy"));
	QCOMPARE(configured().size(), 1);
}

void tst_EngineInstaller::installsWhatAnEngineUses()
{
	writeCatalog();
	QString toy = read("catalog.json").mid(1).chopped(1);
	const QString car = QString(toy).replace("\"toy\"", "\"car\"").replace("Toy", "Car").replace("toy.dll", "car.dll");
	write("car.dll", s_engine);
	write("catalog.json", "[" + toy.chopped(1) + ", \"uses\": {\"car.dll\": \"car\"}}, " + car + "]");

	EngineInstaller installer(path("engines.json"));
	QVERIFY2(installer.loadCatalog(path("catalog.json"), m_dir->path()), qUtf8Printable(installer.errorString()));
	QVERIFY2(installer.install("toy"), qUtf8Printable(installer.errorString()));
	QCOMPARE(installer.engineName(), QString("Toy 1.0"));
	QCOMPARE(read("engines/toy-1.0/car.dll"), s_engine);
	QCOMPARE(configured().size(), 2);

	// Also for an engine that was there without it
	QVERIFY(QFile::remove(path("engines/toy-1.0/car.dll")));
	QVERIFY(installer.install("toy"));
	QCOMPARE(read("engines/toy-1.0/car.dll"), s_engine);
}

void tst_EngineInstaller::keepsWhatIsConfigured()
{
	write("engines.json", "[{\"name\": \"Mine\", \"command\": \"mine.exe\", \"protocol\": \"hub\", \"colour\": \"red\"}]");
	writeCatalog();
	EngineInstaller installer(path("engines.json"));
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY(installer.install("toy"));
	QCOMPARE(configured().size(), 2);
	QCOMPARE(configured()[0].name(), QString("Mine"));
	QVERIFY(read("engines.json").contains("colour"));
}

void tst_EngineInstaller::leavesABrokenConfigurationAlone()
{
	const QString broken("[{\"name\": \"Mine\",");
	write("engines.json", broken);
	writeCatalog();
	EngineInstaller installer(path("engines.json"));
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY(!installer.install("toy"));
	QVERIFY(installer.errorString().contains("engines.json"));
	QCOMPARE(read("engines.json"), broken);
}

void tst_EngineInstaller::refusesAnotherDownload()
{
	writeCatalog();
	write("toy.dll", "This is something else");
	EngineInstaller installer(path("engines.json"));
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY(!installer.install("toy"));
	QVERIFY(installer.errorString().contains("https://example.com"));
	QVERIFY(!QFile::exists(path("engines/toy-1.0")));
	QVERIFY(!QFile::exists(path("engines.json")));
}

void tst_EngineInstaller::reportsWhatIsNotThere()
{
	writeCatalog();
	EngineInstaller installer(path("engines.json"));
	QVERIFY(!installer.loadCatalog(path("none.json"), m_dir->path()));
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY(!installer.install("top"));
	QVERIFY(installer.errorString().contains("top"));
	QVERIFY(QFile::remove(path("toy.dll")));
	QVERIFY(!installer.install("toy"));
	QVERIFY(!QFile::exists(path("engines.json")));
}

void tst_EngineInstaller::refusesACatalogThatIsNotComplete_data() const
{
	QTest::addColumn<QString>("before");
	QTest::addColumn<QString>("after");

	QTest::newRow("no version") << "\"1.0\"" << "\"\"";
	QTest::newRow("another folder") << "\"1.0\"" << "\"/../../1.0\"";
	QTest::newRow("unknown kind") << "\"file\"" << "\"fiel\"";
	QTest::newRow("no installer") << "\"file\"" << "\"other\"";
	QTest::newRow("no command") << "\"command\"" << "\"comand\"";
}

void tst_EngineInstaller::refusesACatalogThatIsNotComplete()
{
	QFETCH(QString, before);
	QFETCH(QString, after);

	writeCatalog();
	QString text = read("catalog.json");
	QVERIFY(text.contains(before));
	write("catalog.json", text.replace(before, after));
	EngineInstaller installer(path("engines.json"));
	QVERIFY(!installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY(installer.errorString().contains("toy"));
}

void tst_EngineInstaller::knowsThePlatform()
{
	writeCatalog("amiga");
	EngineInstaller installer(path("engines.json"));
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY(installer.entries().isEmpty());
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path(), "amiga"));
	QCOMPARE(installer.entries().size(), 1);
}

void tst_EngineInstaller::usesTheInstallerOfAnExtension()
{
	writeCatalog();
	const QString program("\"kind\": \"other\", \"installer\": {\"command\": \"%1\", \"arguments\": [\"-E\", \"copy\"]}");
	QString text = read("catalog.json").replace("\"kind\": \"file\"", program.arg(CMAKE_PROGRAM));
	write("catalog.json", text);
	EngineInstaller installer(path("engines.json"));
	QVERIFY2(installer.loadCatalog(path("catalog.json"), m_dir->path()), qUtf8Printable(installer.errorString()));
	QVERIFY2(installer.install("toy"), qUtf8Printable(installer.errorString()));
	QCOMPARE(read("engines/toy-1.0/toy.dll"), s_engine);
}

void tst_EngineInstaller::readsSeveralCatalogs()
{
	writeCatalog();
	const QString toy = read("catalog.json");
	write("other.json", QString(toy).replace("\"toy\"", "\"car\"").chopped(1) + ", " + QString(toy).replace("1.0", "2.0").mid(1));
	EngineInstaller installer(path("engines.json"));
	QVERIFY(installer.loadCatalog(path("catalog.json"), m_dir->path()));
	QVERIFY2(installer.loadCatalog(path("other.json"), m_dir->path()), qUtf8Printable(installer.errorString()));
	QCOMPARE(installer.entries().size(), 2);
	QCOMPARE(installer.entries()[0].version, QString("1.0"));
	QCOMPARE(installer.entries()[1].id, QString("car"));
}

QTEST_MAIN(tst_EngineInstaller)
#include "tst_engineinstaller.moc"
