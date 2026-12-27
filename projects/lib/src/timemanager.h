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

#ifndef TIMEMANAGER_H
#define TIMEMANAGER_H

#include <QtGlobal>

/*!
 * \brief Divides the time of a game for an engine that can't do that well.
 *
 * The formulas are those of Stockfish's src/timeman.cpp, which is
 * Copyright (C) 2004-2026 The Stockfish developers, and comes under the
 * GNU General Public License, version 3 or later.
 *
 * \note All times are in milliseconds.
 */
class LIB_EXPORT TimeManager
{
	public:
		/*! What the player whose turn it is has on the clock. */
		struct Clock
		{
			int timeLeft;		//!< With the increment for this move
			int increment;
			int movesLeft;		//!< To the next time control, or 0
			int opponentTimeLeft;
			int plyCount;		//!< That were played in the game
		};

		/*! The time for one move. */
		struct Plan
		{
			int timeLeft;	//!< What can be used, without the overhead
			int optimum;	//!< The time to use on average
			int maximum;	//!< The most that this move should use
			int limit;	//!< The most that this move can use
		};

		/*! Creates a manager for an engine that needs \a overhead for a move. */
		explicit TimeManager(int overhead = 10);

		/*! Starts a new game. */
		void reset();
		/*! Returns the plan for the next move. */
		Plan plan(const Clock& clock);

	private:
		int m_overhead;
		double m_adjustment;	// from the first move, or below 0
};

#endif // TIMEMANAGER_H
