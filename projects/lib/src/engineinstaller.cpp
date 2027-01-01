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

#include "engineinstaller.h"
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QTextStream>
#include <QUrl>
#include <algorithm>
#include "jsonparser.h"
#include "jsonserializer.h"

namespace {

QVariantList readList(const QString& fileName, QString& error)
{
	QFile file(fileName);
	if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
	{
		error = EngineInstaller::tr("Cannot read %1").arg(QDir::toNativeSeparators(fileName));
		return QVariantList();
	}

	QTextStream stream(&file);
	JsonParser parser(stream);
	const QVariantList list(parser.parse().toList());
	if (parser.hasError())
		error = EngineInstaller::tr("Line %1 of %2 is wrong: %3")
			.arg(parser.errorLineNumber())
			.arg(QDir::toNativeSeparators(fileName), parser.errorString());
	return list;
}

// Windows has had these two since 2018. Another one in the path, such as the
// tar that comes with Git, may not know zip files.
QString systemProgram(const QString& name)
{
#ifdef Q_OS_WIN
	return QDir(qEnvironmentVariable("SystemRoot", "C:\\Windows"))
	       .filePath("System32/" + name + ".exe");
#else
	return name;
#endif
}

} // namespace

EngineInstaller::EngineInstaller(const QString& configFile)
	: m_configFile(QFileInfo(configFile).absoluteFilePath()),
	  m_folder(QFileInfo(m_configFile).dir().filePath("engines"))
{
}

QString EngineInstaller::defaultPlatform()
{
#if defined(Q_OS_WIN)
	return "windows";
#elif defined(Q_OS_MACOS)
	return "macos";
#else
	return "linux";
#endif
}

const QList<EngineInstaller::Entry>& EngineInstaller::entries() const
{
	return m_entries;
}

QString EngineInstaller::engineName() const
{
	return m_engineName;
}

QString EngineInstaller::errorString() const
{
	return m_error;
}

bool EngineInstaller::fail(const QString& message)
{
	m_error = message;
	return false;
}

const EngineInstaller::Entry* EngineInstaller::find(const QString& id) const
{
	const auto it = std::find_if(m_entries.cbegin(), m_entries.cend(), [&](const Entry& entry)
	{
		return entry.id.compare(id, Qt::CaseInsensitive) == 0;
	});
	return it == m_entries.cend() ? nullptr : &*it;
}

bool EngineInstaller::loadCatalog(const QString& fileName,
				  const QString& folder,
				  const QString& platform)
{
	m_error.clear();
	const QVariantList list = readList(fileName, m_error);
	if (!m_error.isEmpty())
		return false;

	static const QStringList kinds({"archive", "file", "setup", "other"});
	for (const QVariant& item : list)
	{
		const QVariantMap map = item.toMap();
		const QVariantMap program = map["installer"].toMap();
		QStringList installer = program["arguments"].toStringList();
		if (!program["command"].toString().isEmpty())
		{
			QString command = QDir(folder).absoluteFilePath(program["command"].toString());
			// On Windows the name doesn't need its suffix
			if (!QFile::exists(command) && QFile::exists(command + ".exe"))
				command += ".exe";
			installer.prepend(command);
		}
		const Entry entry = {
			map["id"].toString(),
			map["version"].toString(),
			map["website"].toString(),
			map["variants"].toStringList(),
			map["needs"].toString(),
			map["url"].toString(),
			map["sha256"].toString().toLower(),
			map["kind"].toString(),
			installer,
			map["engine"].toMap(),
			map["uses"].toMap()
		};
		// The first two become the name of a folder.
		const QString name = entry.id + entry.version;
		if (entry.id.isEmpty() || entry.version.isEmpty()
		||  name.contains('/') || name.contains('\\') || name.contains("..")
		||  !QUrl(entry.url).isValid() || entry.url.isEmpty()
		||  !kinds.contains(entry.kind)
		||  (entry.kind == "other" && program["command"].toString().isEmpty())
		||  entry.engine["name"].toString().isEmpty()
		||  entry.engine["command"].toString().isEmpty())
			return fail(tr("Engine \"%1\" in %2 is not complete")
				    .arg(entry.id, QDir::toNativeSeparators(fileName)));
		if (map["platform"].toString() == platform && find(entry.id) == nullptr)
			m_entries << entry;
	}
	return true;
}

int EngineInstaller::run(const QString& program, const QStringList& arguments)
{
	QProcess process;
	process.setProcessChannelMode(QProcess::ForwardedChannels);
	process.start(program, arguments);
	if (!process.waitForStarted() || !process.waitForFinished(-1))
	{
		fail(tr("Cannot run %1").arg(program));
		return -1;
	}
	if (process.exitStatus() != QProcess::NormalExit)
	{
		fail(tr("%1 has crashed").arg(program));
		return -1;
	}
	return process.exitCode();
}

bool EngineInstaller::download(const Entry& entry, const QString& fileName)
{
	const int code = run(systemProgram("curl"),
			     {"--fail", "--location", "--progress-bar",
			      "--proto", "=http,https,file",
			      "--proto-redir", "=http,https",
			      "--output", fileName, entry.url});
	if (code < 0)
		return false;
	if (code > 0)
		return fail(tr("Cannot download %1. Its website is %2")
			    .arg(entry.url, entry.website));

	QFile file(fileName);
	QCryptographicHash hash(QCryptographicHash::Sha256);
	if (!file.open(QIODevice::ReadOnly) || !hash.addData(&file))
		return fail(tr("Cannot read %1").arg(QDir::toNativeSeparators(fileName)));

	const QString found = QString::fromLatin1(hash.result().toHex());
	if (found != entry.sha256)
		return fail(tr("%1 is not the file that the catalog knows, so it is not installed. "
			       "There may be a new version, see %2. Its SHA-256 checksum is %3")
			    .arg(entry.url, entry.website, found));
	return true;
}

bool EngineInstaller::unpack(const Entry& entry,
			     const QString& fileName,
			     const QString& folder)
{
	const QString nativeFile = QDir::toNativeSeparators(fileName);
	const QString nativeFolder = QDir::toNativeSeparators(folder);

	if (!QDir().mkpath(folder))
		return fail(tr("Cannot make the folder %1").arg(nativeFolder));

	int code = 0;
	if (entry.kind == "file")
		code = QFile::copy(fileName, QDir(folder).filePath(QFileInfo(fileName).fileName())) ? 0 : 1;
#ifndef Q_OS_WIN
	else if (entry.kind == "archive" && fileName.endsWith(".zip"))
		code = run("unzip", {"-q", "-o", fileName, "-d", folder});
#endif
	else if (entry.kind == "archive")
		code = run(systemProgram("tar"), {"-xf", nativeFile, "-C", nativeFolder});
	else if (entry.kind == "setup")
		code = run(fileName, {"/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART",
				      "/CURRENTUSER", "/DIR=" + nativeFolder});
	else
	{
		const QStringList files({nativeFile, nativeFolder});
		code = run(entry.installer.first(), entry.installer.mid(1) + files);
	}

	if (code < 0)
		return false;
	if (code > 0)
		return fail(tr("Cannot install %1 in %2")
			    .arg(QFileInfo(fileName).fileName(), nativeFolder));
	return true;
}

bool EngineInstaller::configure(const QVariantMap& engine)
{
	// The rest of the file stays as the user has it.
	QVariantList engines;
	if (QFile::exists(m_configFile))
	{
		QString error;
		engines = readList(m_configFile, error);
		if (!error.isEmpty())
			return fail(error);
	}

	for (const QVariant& other : std::as_const(engines))
	{
		if (other.toMap()["name"] == engine["name"])
			return true;
	}
	engines << engine;

	QSaveFile file(m_configFile);
	if (file.open(QIODevice::WriteOnly | QIODevice::Text))
	{
		QTextStream stream(&file);
		JsonSerializer serializer(engines);
		serializer.serialize(stream);
		stream << '\n';
		stream.flush();
		if (file.commit())
			return true;
	}
	return fail(tr("Cannot write %1").arg(QDir::toNativeSeparators(m_configFile)));
}

bool EngineInstaller::install(const QString& id)
{
	const Entry* entry = find(id);
	if (entry == nullptr)
		return fail(tr("There is no engine \"%1\" in the catalog for this computer").arg(id));

	const QDir folder(QDir(m_folder).filePath(entry->id + "-" + entry->version));
	QVariantMap engine = entry->engine;

	const QString command = folder.filePath(engine["command"].toString());
	if (!QFile::exists(command))
	{
		if (!QDir().mkpath(m_folder))
			return fail(tr("Cannot make the folder %1").arg(QDir::toNativeSeparators(m_folder)));
		QTemporaryDir temporary(QDir(m_folder).filePath("download-XXXXXX"));
		if (!temporary.isValid())
			return fail(tr("Cannot write in the folder %1").arg(QDir::toNativeSeparators(m_folder)));

		const QString fileName = temporary.filePath(QUrl(entry->url).fileName());
		if (!download(*entry, fileName))
			return false;
		if (!unpack(*entry, fileName, folder.path()))
			return false;
		if (!QFile::exists(command))
			return fail(tr("%1 has no file %2").arg(entry->url, engine["command"].toString()));
	}

	for (auto it = entry->uses.cbegin(); it != entry->uses.cend(); ++it)
	{
		if (QFile::exists(folder.filePath(it.key())))
			continue;
		if (!install(it.value().toString()))
			return false;
		const Entry* owner = find(it.value().toString());
		const QDir other(QDir(m_folder).filePath(owner->id + "-" + owner->version));
		if (!QFile::copy(other.filePath(it.key()), folder.filePath(it.key())))
			return fail(tr("%1 has no file %2").arg(QDir::toNativeSeparators(other.path()), it.key()));
	}
	m_engineName = engine["name"].toString();

	engine["command"] = QDir::toNativeSeparators(command);
	if (engine.contains("workingDirectory"))
		engine["workingDirectory"] =
			QDir::toNativeSeparators(folder.filePath(engine["workingDirectory"].toString()));
	return configure(engine);
}
