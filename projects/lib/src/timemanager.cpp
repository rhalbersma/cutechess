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

#include "timemanager.h"
#include <algorithm>
#include <cmath>

TimeManager::TimeManager(int overhead)
	: m_overhead(overhead),
	  m_adjustment(-1.0)
{
}

void TimeManager::reset()
{
	m_adjustment = -1.0;
}

TimeManager::Plan TimeManager::plan(const Clock& clock)
{
	const int time = std::max(clock.timeLeft, 1);
	const int increment = clock.increment;

	// The number of moves to plan for, which is less in the last second
	int moves = clock.movesLeft > 0 ? std::min(clock.movesLeft, 50) : 50;
	if (time < 1000 && clock.movesLeft == 0)
		moves = int(time * 0.05);

	const int overhead = m_overhead * (2 + moves);
	const double timeLeft = std::max(1, time + increment * (moves - 1) - overhead);

	double optimumScale;
	double maximumScale;
	if (clock.movesLeft == 0)
	{
		if (m_adjustment < 0)
			m_adjustment = 0.3272 * std::log10(timeLeft) - 0.4141;

		const double logTime = std::log10(time / 1000.0);
		const double optimumConstant = std::min(0.0029869 + 0.00033554 * logTime, 0.004905);
		const double maximumConstant = std::max(3.3744 + 3.0608 * logTime, 3.1441);

		optimumScale = std::min(0.012112 + std::pow(clock.plyCount + 3.22713, 0.46866) * optimumConstant,
					0.19404 * time / timeLeft)
			       * m_adjustment;
		maximumScale = std::min(6.873, maximumConstant + clock.plyCount / 12.352);
	}
	else
	{
		optimumScale = std::min((0.88 + clock.plyCount / 116.4) / moves,
					0.88 * time / timeLeft);
		maximumScale = 1.3 + 0.11 * moves;
	}

	// Less time for a player who is behind on the clock
	if (clock.movesLeft != 1)
	{
		const double advantage = (time - clock.opponentTimeLeft)
					 / (1.0 + time + clock.opponentTimeLeft);
		optimumScale *= 1 + 0.9 * std::min(advantage, 0.0);
	}

	const double optimum = std::max(1.0, std::floor(optimumScale * timeLeft));
	const double limit = std::max(optimum, 0.8097 * time - m_overhead);
	const double maximum = std::min(limit, maximumScale * optimum);
	return { std::max(1, time - overhead), int(optimum), int(maximum), int(limit) };
}
