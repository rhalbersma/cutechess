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

#ifndef CBENGINE_H
#define CBENGINE_H

#include "hubengine.h"

/*!
 * \brief An engine for CheckerBoard, behind a program that translates.
 *
 * The program, cb_bridge, speaks Hub. An engine for CheckerBoard either gets
 * the time for a move, or divides the time on the clock itself, but keeps
 * nothing back for what a move costs besides. So the time is divided here.
 */
class LIB_EXPORT CbEngine : public HubEngine
{
	Q_OBJECT

	public:
		CbEngine(QObject* parent = nullptr);

		/*!
		 * Finds the program that runs the engine in the DLL \a command.
		 *
		 * The program is taken from the folder \a programs, and fits a
		 * DLL for 32 or 64 bits. On success \a command is the program,
		 * \a arguments has the DLL and \a workingDirectory, if it was
		 * empty, is CheckerBoard's folder, where engines look for their
		 * files. A command that isn't a DLL is left as it is.
		 *
		 * Returns an error message, which is empty on success.
		 */
		static QString findBridge(const QString& programs,
					  QString& command,
					  QStringList& arguments,
					  QString& workingDirectory);

		virtual QString protocol() const;

	protected:
		// Inherited from HubEngine
		virtual QString clockArguments();
		virtual int defaultMoveOverhead() const;

};

#endif // CBENGINE_H
