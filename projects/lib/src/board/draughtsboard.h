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

#ifndef DRAUGHTSBOARD_H
#define DRAUGHTSBOARD_H

#include "board.h"
#include "draughtsreferee.h"

namespace Chess {

/*!
 * \brief A draughts board
 *
 * The rules are those of DraughtsReferee, for each of its variants.
 *
 * FEN strings have the form that draughts has for them, such as "W:WK46:B5".
 * Two captures can have the same first and last square, so that a Move holds
 * the referee's index of the move in place of the promotion.
 */
class LIB_EXPORT DraughtsBoard : public Board
{
	public:
		/*! Creates a board for \a variant, one of DraughtsReferee's. */
		explicit DraughtsBoard(const QString& variant);

		/*! Returns the name that the Hub protocol has for the variant. */
		QString hubVariant() const;
		/*! Returns the arguments of the Hub protocol's pos command. */
		QString hubPosition() const;
		/*! Returns the GameType tag of PDN, or an empty string. */
		QString gameType() const;

		// Inherited from Board
		virtual Board* copy() const;
		virtual QString variant() const;
		virtual int width() const;
		virtual int height() const;
		virtual QString defaultFenString() const;
		virtual QString fenString(FenNotation notation = XFen) const;
		virtual bool setFenString(const QString& fen);
		virtual int reversibleMoveCount() const;
		virtual Result result();

	protected:
		// Inherited from Board
		virtual void vInitialize();
		virtual void vMakeMove(const Move& move, BoardTransition* transition);
		virtual void vUndoMove(const Move& move);
		virtual QString lanMoveString(const Move& move);
		virtual QString sanMoveString(const Move& move);
		virtual Move moveFromLanString(const QString& str);
		virtual Move moveFromSanString(const QString& str);
		virtual QString vFenString(FenNotation notation) const;
		virtual bool vSetFenString(const QStringList& fen);
		virtual void generateMovesForPiece(QVarLengthArray<Move>& moves,
						   int pieceType,
						   int square) const;
		virtual bool isLegalPosition();
		virtual bool vIsLegalMove(const Move& move);

	private:
		enum PieceType { Man = 1, King };

		int indexOf(int square) const;
		Move moveAt(int index) const;
		void syncSquares();

		DraughtsReferee m_referee;
};

} // namespace Chess
#endif // DRAUGHTSBOARD_H
