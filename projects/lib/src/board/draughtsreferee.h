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

#ifndef DRAUGHTSREFEREE_H
#define DRAUGHTSREFEREE_H

#include <QString>
#include <QStringList>
#include <ludi/dref.h>

/*!
 * \brief A game of draughts, refereed by the library ludi_dref.
 *
 * The library knows the rules of draughts and checkers. It is optional, and
 * loaded at run time from the folder of the program. Without it there are no
 * variants, and no objects of this class.
 *
 * \sa https://github.com/rhalbersma/ludi-dref
 */
class LIB_EXPORT DraughtsReferee
{
	public:
		/*! Returns the names of the variants that the library has. */
		static QStringList variants();

		/*! Creates a game of \a variant, one of variants(). */
		explicit DraughtsReferee(const QString& variant);
		DraughtsReferee(const DraughtsReferee& other);
		~DraughtsReferee();
		DraughtsReferee& operator=(const DraughtsReferee&) = delete;

		QString variant() const;
		/*! Returns the name that the Hub protocol has for the variant. */
		QString hubVariant() const;
		/*! Returns the GameType tag of PDN, or an empty string. */
		QString gameType() const;
		int width() const;
		int height() const;
		/*! Returns the number of squares that are played on. */
		int squareCount() const;
		/*!
		 * Gets the file and rank of \a square, which is a number from
		 * 1 to squareCount(). Both start from 0 at white's left hand.
		 */
		void locate(int square, int* file, int* rank) const;

		/*!
		 * Starts the game from \a fen, such as "W:WK46:B5".
		 * Returns false if it's not a legal position.
		 */
		bool setFen(const QString& fen);
		QString fen() const;
		/*!
		 * Returns the side to move, W or B, and then a letter for each
		 * square: w, b, W or B for a man or king, or e if it's empty.
		 */
		QString squares() const;
		/*! Returns the arguments of the Hub protocol's pos command. */
		QString hubPosition() const;

		/*! Returns the number of legal moves. */
		int moveCount() const;
		int moveSource(int move) const;
		int moveTarget(int move) const;
		QString moveString(int move, dref_notation notation) const;
		/*!
		 * Returns the index of the legal move that \a str stands for in
		 * either notation, or -1 if there's no such move.
		 */
		int findMove(const QString& str) const;
		void makeMove(int move);
		void undoMove();
		/*! Returns whether the rules end the game here, and why. */
		dref_verdict verdict(QString* reason) const;

	private:
		int m_variant;
		dref_game* m_game;
};

#endif // DRAUGHTSREFEREE_H
