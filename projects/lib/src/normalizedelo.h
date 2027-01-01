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

#ifndef NORMALIZEDELO_H
#define NORMALIZEDELO_H

#include <QVector>

/*!
 * \brief The normalized Elo difference of two players
 *
 * Normalized Elo is the average score above 50%, divided by the standard
 * deviation of the score of a game. The number of games that it takes to
 * measure a difference depends on it alone, whatever the ratio of drawn games.
 * It's the same as Elo for a small difference between players that never draw.
 *
 * \sa https://www.cantate.be/Fishtest/normalized_elo_practical.pdf
 */
class LIB_EXPORT NormalizedElo
{
	public:
		/*!
		 * Creates a new NormalizedElo object.
		 *
		 * \a counts has the number of losses, draws and wins of the first
		 * player.
		 */
		explicit NormalizedElo(const QVector<int>& counts);

		/*! Returns the difference, or NaN if all scores are the same. */
		double diff() const;
		/*! Returns the error margin of diff(), with 95% confidence. */
		double errorMargin() const;
		/*!
		 * Returns the log-likelihood ratio of a difference of \a elo1
		 * to one of \a elo0.
		 */
		double llr(double elo0, double elo1) const;

	private:
		// The most likely probabilities if the difference were elo
		QVector<double> probabilities(double elo) const;

		QVector<double> m_counts;
		double m_total;
};

#endif // NORMALIZEDELO_H
