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

#ifndef SPRT_H
#define SPRT_H

#include <QVector>

/*!
 * \brief A Sequential Probability Ratio Test
 *
 * The Sprt class implements a Sequential Probability Ratio Test (SPRT) that
 * can be used as a termination criterion for stopping a match between two
 * players when the Elo difference is known to be outside of the specified
 * interval.
 *
 * \sa http://en.wikipedia.org/wiki/Sequential_probability_ratio_test
 */
class LIB_EXPORT Sprt
{
	public:
		/*! The result of the test. */
		enum Result
		{
			Continue,	//!< Continue monitoring
			AcceptH0,	//!< Accept null hypothesis H0
			AcceptH1,	//!< Accept alternative hypothesis H1
			AcceptH2	//!< Accept H2, H1 with the players swapped (two-sided test only)
		};

		/*! What the Elo differences of the test stand for. */
		enum Model
		{
			BayesianModel,	//!< Elo, from the BayesElo model of a game
			NormalizedModel	//!< Normalized Elo
		};

		/*! The result of a chess game. */
		enum GameResult
		{
			NoResult,	//!< Game ended with no result
			Win,		//!< First player won
			Loss,		//!< First player lost
			Draw		//!< Game was drawn
		};

		/*! The status of the test. */
		struct Status
		{
			Result result;	//!< Test result
			double llr;	//!< Log-likelihood ratio of H1 to H0
			double llr2;	//!< Log-likelihood ratio of H2 to its H0 (two-sided test only)
			double lBound;	//!< Lower bound
			double uBound;	//!< Upper bound
		};

		/*! Creates a new uninitialized Sprt object. */
		Sprt();

		/*!
		 * Returns true if the SPRT is uninitialized; otherwise
		 * returns false.
		 */
		bool isNull() const;
		/*! Returns true if the test is two-sided. */
		bool isTwoSided() const;
		/*! Returns true if the test is over pairs of games. */
		bool isOverPairs() const;

		/*!
		 * Initializes the SPRT.
		 *
		 * \a elo0 is the Elo difference between player A and
		 * player B for H0 and \a elo1 for H1.
		 *
		 * \a alpha is the maximum probability for a type I error and
		 * \a beta for a type II error outside interval [elo0, elo1].
		 *
		 * If \a twoSided is true, the test finds out which of the
		 * players is stronger, if any. It runs the one-sided test in
		 * both directions, each with half of \a alpha, so that \a alpha
		 * is the maximum probability for finding a difference when
		 * there is none. The result is:
		 * - AcceptH1 if player A is stronger than player B
		 * - AcceptH2 if player B is stronger than player A
		 * - AcceptH0 if H0 was accepted in both directions
		 *
		 * A two-sided test needs 0 <= \a elo0 < \a elo1.
		 *
		 * If \a pairs is true, the test is over pairs of games with
		 * the same opening and reversed colors instead of over single
		 * games. That needs NormalizedModel as the \a model.
		 *
		 * \sa NormalizedElo
		 */
		void initialize(double elo0, double elo1,
				double alpha, double beta,
				bool twoSided = false,
				Model model = BayesianModel,
				bool pairs = false);
		/*! Returns the current status of the test. */
		Status status() const;
		/*!
		 * Updates the test with \a result.
		 *
		 * After calling this function, status() should be called to
		 * check if H0 or H1 can be accepted.
		 */
		void addGameResult(GameResult result);
		/*!
		 * Updates a test over pairs with the results of two games.
		 *
		 * A pair doesn't count if one of its games has no result.
		 */
		void addPairResult(GameResult first, GameResult second);

	private:
		double llr(bool playersSwapped) const;
		double bayesianLlr(int wins, int losses) const;
		void decide();
		double lowerBound() const;
		double upperBound() const;
		Result decision(double llr) const;

		double m_elo0;
		double m_elo1;
		double m_alpha;
		double m_beta;
		int m_wins;
		int m_losses;
		int m_draws;
		// Pairs by the first player's score in half points
		QVector<int> m_pairs;
		bool m_twoSided;
		Model m_model;
		bool m_overPairs;
		// The decisions of a two-sided test in each direction. A
		// decision is final, even if the other direction needs more
		// games.
		Result m_decision;
		Result m_decision2;
};

#endif // SPRT_H
