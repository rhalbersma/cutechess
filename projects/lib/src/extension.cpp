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

#include "extension.h"
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include "board/boardfactory.h"
#include "board/extensionboard.h"
#include "enginefactory.h"
#include "referee.h"
#include "uciengine.h"

namespace {

QMap<QString, Extension::Program>& bridges()
{
	static QMap<QString, Extension::Program> bridges;
	return bridges;
}

QMap<QString, QString>& aliases()
{
	static QMap<QString, QString> aliases;
	return aliases;
}

QList<Extension::Catalog>& allCatalogs()
{
	static QList<Extension::Catalog> catalogs;
	return catalogs;
}

Extension::Program programFromJson(const QDir& dir, const QJsonValue& value)
{
	const QJsonObject object(value.toObject());
	Extension::Program program;
	program.command = object["command"].toString();

	// On Windows the name doesn't need its suffix
	for (const char* suffix : {"", ".exe"})
	{
		const QFileInfo file(dir, program.command + suffix);
		if (!program.command.isEmpty() && file.isFile())
		{
			program.command = file.absoluteFilePath();
			break;
		}
	}

	const QJsonArray arguments(object["arguments"].toArray());
	for (const QJsonValue& argument : arguments)
		program.arguments.append(argument.toString());
	program.trust = object["trust"].toBool();
	return program;
}

} // anonymous namespace

void Extension::loadAll(const QString& path)
{
	const QDir dir(path);
	const auto folders = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
	for (const QString& folder : folders)
	{
		if (!dir.exists(folder + "/extension.json"))
			continue;

		QString error;
		if (!load(dir.absoluteFilePath(folder), &error))
			qWarning("Cannot load extension %s: %s",
				 qUtf8Printable(folder), qUtf8Printable(error));
	}
}

bool Extension::load(const QString& path, QString* error)
{
	const QDir dir(path);
	QFile file(dir.filePath("extension.json"));
	if (!file.open(QIODevice::ReadOnly))
	{
		*error = file.errorString();
		return false;
	}

	QJsonParseError parseError;
	const QJsonObject json(QJsonDocument::fromJson(file.readAll(), &parseError).object());
	if (json.isEmpty())
	{
		*error = tr("extension.json: %1").arg(parseError.errorString());
		return false;
	}

	// First everything that can fail, and then the registration
	QList<Referee::Variant> variants;
	const Program referee(programFromJson(dir, json["referee"]));
	if (!referee.command.isEmpty())
	{
		Referee* r = Referee::instance(referee.command, referee.arguments);
		if (!r->variants(&variants))
		{
			*error = r->errorString();
			return false;
		}
	}
	else if (json.contains("referee"))
	{
		*error = tr("extension.json: the referee has no command");
		return false;
	}

	QMap<QString, Program> protocols;
	const QJsonObject object(json["protocols"].toObject());
	for (auto it = object.begin(); it != object.end(); ++it)
	{
		const Program bridge(programFromJson(dir, it.value()));
		if (bridge.command.isEmpty())
		{
			*error = tr("extension.json: protocol %1 has no command").arg(it.key());
			return false;
		}
		protocols[it.key()] = bridge;
	}

	const QString catalog(json["engines"].toString());
	if (json.contains("engines"))
	{
		if (catalog.isEmpty() || !dir.exists(catalog))
		{
			*error = tr("extension.json: there is no file %1 with engines").arg(catalog);
			return false;
		}
		allCatalogs() << Catalog{dir.absoluteFilePath(catalog), dir.absolutePath()};
	}

	// An extension can't replace what is there already
	for (const Referee::Variant& variant : std::as_const(variants))
	{
		if (Chess::BoardFactory::variants().contains(variant.name))
		{
			qWarning("There is already a variant %s", qUtf8Printable(variant.name));
			continue;
		}
		Chess::BoardFactory::registry()->add([variant, referee]() -> Chess::Board*
		{
			return new Chess::ExtensionBoard(variant, referee.command, referee.arguments);
		}, variant.name);
	}
	for (const Referee::Variant& variant : std::as_const(variants))
	{
		for (const QString& alias : variant.aliases)
		{
			if (!Chess::BoardFactory::variants().contains(alias) && !aliases().contains(alias))
				aliases()[alias] = variant.name;
		}
	}
	for (auto it = protocols.constBegin(); it != protocols.constEnd(); ++it)
	{
		if (EngineFactory::protocols().contains(it.key()))
		{
			qWarning("There is already a protocol %s", qUtf8Printable(it.key()));
			continue;
		}
		EngineFactory::registry()->add(&ClassRegistry<ChessEngine>::factory<UciEngine>, it.key());
		bridges()[it.key()] = it.value();
	}
	return true;
}

Extension::Program Extension::bridge(const QString& protocol)
{
	return bridges().value(protocol);
}

QList<Extension::Catalog> Extension::catalogs()
{
	return allCatalogs();
}

QString Extension::variant(const QString& name)
{
	return aliases().value(name, name);
}
