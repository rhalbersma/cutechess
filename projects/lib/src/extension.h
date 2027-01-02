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

#ifndef EXTENSION_H
#define EXTENSION_H

#include <QCoreApplication>
#include <QStringList>

/*!
 * \brief A game that Cute Chess doesn't know by itself.
 *
 * An extension is a folder with a file extension.json, which names programs that come
 * with it:
 *
 * \code
 * {
 *   "name": "Draughts",
 *   "referee": { "command": "referee/dref" },
 *   "protocols": {
 *     "hub": { "command": "protocols/hub_bridge", "arguments": [] }
 *   },
 *   "engines": "engines/catalog.json"
 * }
 * \endcode
 *
 * The referee knows the rules, see Referee. Each variant that it has becomes
 * one of Cute Chess.
 *
 * A protocol is that of engines which don't speak UCI or Xboard. Its program is
 * a bridge: it speaks UCI to Cute Chess, and gets the command line of the
 * engine, which it starts, as its last arguments. Instead of a move it can
 * answer "bestmove resign", "bestmove draw" or "bestmove win". The last two are
 * for a protocol in which the engine ends the game, and need "trust": true.
 *
 * The engines are those that EngineInstaller can install.
 *
 * All three are optional. A command is a path from the folder of the extension, or if
 * there is no such file the name of a program that is installed.
 */
class LIB_EXPORT Extension
{
	Q_DECLARE_TR_FUNCTIONS(Extension)

	public:
		/*! A program that comes with an extension. */
		struct Program
		{
			QString command;
			QStringList arguments;
			bool trust = false;	//!< Is a bridge's claim of a draw or a win true?
		};

		/*! The engines that an extension knows. */
		struct Catalog
		{
			QString fileName;
			QString folder;		//!< That of the extension.
		};

		/*!
		 * Loads all extensions that are in folders of their own in \a path.
		 * It's not an error if there are none. An extension that doesn't work
		 * gives a warning.
		 */
		static void loadAll(const QString& path);
		/*!
		 * Loads the extension in the folder \a path.
		 * Returns true if successful; otherwise returns false and sets
		 * \a error.
		 */
		static bool load(const QString& path, QString* error);
		/*!
		 * Returns the bridge for \a protocol. Its command is empty if the
		 * protocol doesn't need one.
		 */
		static Program bridge(const QString& protocol);
		/*! Returns the catalogs of engines of all extensions. */
		static QList<Catalog> catalogs();
		/*!
		 * Returns the name of the variant for which \a name is another name,
		 * or \a name itself if it's not one of those.
		 */
		static QString variant(const QString& name);

	private:
		Extension();
};

#endif // EXTENSION_H
