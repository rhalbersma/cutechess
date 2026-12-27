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
 * It can also be calculated from pairs of games with the same opening and
 * reversed colors. An opening that favors one side then doesn't add to the
 * deviation, because both players get it.
 *
 * \sa https://www.cantate.be/Fishtest/normalized_elo_practical.pdf
 */
class LIB_EXPORT NormalizedElo
{
	public:
		/*!
		 * Creates a new NormalizedElo object.
		 *
		 * \a counts has the number of results for each score of the first
		 * player, from the lowest to the highest. It's either the losses,
		 * draws and wins of single games, or the number of pairs with a
		 * score of 0, 0.5, 1, 1.5 and 2 points.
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
		// The normalized Elo of a result with an average of one
		// standard deviation above 50%
		double m_scale;
};

#endif // NORMALIZEDELO_H
