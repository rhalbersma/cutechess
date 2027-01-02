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

#ifndef ENGINEINSTALLER_H
#define ENGINEINSTALLER_H

#include <QCoreApplication>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVariantMap>

/*!
 * \brief Installs engines from the websites of their authors.
 *
 * A catalog, which is a JSON file of an extension, says for each engine where its author
 * offers it, the SHA-256 checksum of that download, and how to run it.
 * Each engine gets a folder of its own, and a place in the engine
 * configuration file (engines.json).
 */
class LIB_EXPORT EngineInstaller
{
	Q_DECLARE_TR_FUNCTIONS(EngineInstaller)

	public:
		/*! An engine of the catalog. */
		struct Entry
		{
			QString id;		//!< What a user calls it.
			QString version;
			QString website;
			QStringList variants;
			QString needs;		//!< What not every computer has.
			QString url;
			QString sha256;
			/*!
			 * What the download is: "archive", "file", "setup",
			 * which is a program made with Inno Setup that installs
			 * the engine, or "other", which \a installer installs.
			 */
			QString kind;
			/*!
			 * A program and its arguments, which get the download
			 * and the folder of the engine after them.
			 */
			QStringList installer;
			QVariantMap engine;	//!< For the configuration file.
			/*!
			 * Files that the download lacks, each with the id of
			 * the engine that has it, which is installed too.
			 */
			QVariantMap uses;
		};

		/*!
		 * Creates an installer for the engine configuration file
		 * \a configFile. The engines go to a folder beside it.
		 */
		explicit EngineInstaller(const QString& configFile);

		/*!
		 * Adds the engines in the catalog \a fileName that are for
		 * \a platform. The command of an installer is a path from
		 * \a folder, the one of the extension. An engine that an earlier
		 * catalog has too is left out. Returns false on failure.
		 */
		bool loadCatalog(const QString& fileName,
				 const QString& folder,
				 const QString& platform = defaultPlatform());
		const QList<Entry>& entries() const;

		/*!
		 * Installs the engine \a id. Returns false on failure.
		 *
		 * An engine that is there already is not downloaded again.
		 */
		bool install(const QString& id);

		/*! The name of the last engine that was installed. */
		QString engineName() const;
		/*! What went wrong. */
		QString errorString() const;

		/*! Returns "windows", "linux" or "macos". */
		static QString defaultPlatform();

	private:
		bool fail(const QString& message);
		const Entry* find(const QString& id) const;
		bool download(const Entry& entry, const QString& fileName);
		bool unpack(const Entry& entry,
			    const QString& fileName,
			    const QString& folder);
		bool configure(const QVariantMap& engine);
		int run(const QString& program, const QStringList& arguments);

		QString m_configFile;
		QString m_folder;
		QString m_engineName;
		QString m_error;
		QList<Entry> m_entries;
};

#endif // ENGINEINSTALLER_H
