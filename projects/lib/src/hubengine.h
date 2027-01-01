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

#ifndef HUBENGINE_H
#define HUBENGINE_H

#include "chessengine.h"
#include "timemanager.h"

class QTimer;

namespace Chess { class DraughtsBoard; }

/*!
 * \brief A draughts engine that uses version 2 of the Hub protocol.
 *
 * \sa https://github.com/rhalbersma/hub/blob/master/protocol.txt
 */
class LIB_EXPORT HubEngine : public ChessEngine
{
	Q_OBJECT

	public:
		HubEngine(QObject* parent = nullptr);

		// Inherited from ChessEngine
		virtual void applyConfiguration(const EngineConfiguration& configuration);
		virtual void endGame(const Chess::Result& result);
		virtual void makeMove(const Chess::Move& move);
		virtual QString protocol() const;

	protected:
		// Inherited from ChessEngine
		virtual bool sendPing();
		virtual void sendStop();
		virtual void sendQuit();
		virtual void startProtocol();
		virtual void startGame();
		virtual void startThinking();
		virtual void parseLine(const QString& line);
		virtual void sendOption(const QString& name, const QVariant& value);
		/*! Returns the arguments of a level command for the time on the clock. */
		virtual QString clockArguments();
		/*!
		 * Returns the time in milliseconds to keep back for each move
		 * if the configuration doesn't have it. With 0, the engine
		 * knows the whole clock and has to take care of itself.
		 */
		virtual int defaultMoveOverhead() const;
		/*!
		 * Divides the time on the clock, as Stockfish would, and has
		 * the engine told to move when it reaches the limit.
		 */
		TimeManager::Plan planTime();

	private slots:
		void onTimeLimit();

	private:
		Chess::DraughtsBoard* draughtsBoard();
		void parseParameter(const QMap<QString, QString>& args);
		void parseInfo(const QMap<QString, QString>& args);
		void parseDone(const QMap<QString, QString>& args);

		TimeManager m_timeManager;
		QTimer* m_limitTimer;	// after which the engine has to move
		int m_moveOverhead;
		QString m_variant;	// that the engine was initialized for
		bool m_ignoreThinking;
		bool m_hasVariants;	// the engine has a parameter for it
		bool m_isChanged;	// an option was set since then
		bool m_isQuitting;
};

#endif // HUBENGINE_H
