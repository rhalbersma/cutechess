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

#ifndef DXPENGINE_H
#define DXPENGINE_H

#include "hubengine.h"

class TimeControl;

/*!
 * \brief A program that waits for a connection of the DamExchange protocol.
 *
 * Cute Chess doesn't start that program, unless it is Dam. Behind a bridge, dxp_bridge, which
 * speaks Hub, it plays the games that it is asked for.
 *
 * \sa http://www.mesander.nl/damexchange/edxpmain.htm
 */
class LIB_EXPORT DxpEngine : public HubEngine
{
	Q_OBJECT

	public:
		DxpEngine(QObject* parent = nullptr);

		/*!
		 * Finds the bridge to the program that waits at \a command.
		 *
		 * That is a host with or without a port, such as localhost:27531,
		 * or a serial port, such as COM2 or /dev/ttyS0. Or it is the
		 * file DAM.EXE of Dam 2.2, which has a bridge, dam22_bridge, that
		 * starts it and has it wait. The bridge is taken from the
		 * folder \a programs. On success \a command is the
		 * bridge, and \a arguments says where it connects to.
		 *
		 * Returns an error message, which is empty on success.
		 */
		static QString findBridge(const QString& programs,
					  QString& command,
					  QStringList& arguments);
		/*!
		 * Returns what is wrong with \a timeControl for a program that
		 * only knows of a number of minutes for a game, or an empty
		 * string if nothing is.
		 */
		static QString checkTimeControl(const TimeControl& timeControl);

		virtual QString protocol() const;

	protected:
		// Inherited from HubEngine
		virtual void startThinking();

	private slots:
		void onMoveMade();
		void onSilence();

	private:
		QTimer* m_silenceTimer;
		bool m_hasMoved;	// since the connection was made
};

#endif // DXPENGINE_H
