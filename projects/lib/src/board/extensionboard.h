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

#ifndef EXTENSIONBOARD_H
#define EXTENSIONBOARD_H

#include "board.h"
#include "referee.h"

namespace Chess {

/*!
 * \brief A board for a game that only its Referee knows.
 *
 * The board has no pieces on it, because Cute Chess can't know what they are.
 * It has the FEN string of the position, the legal moves and the result of the
 * game, which is enough to play games between engines.
 *
 * A Move holds the number of the move among the legal ones in place of the
 * promotion. Its squares have no meaning.
 */
class LIB_EXPORT ExtensionBoard : public Board
{
	public:
		/*!
		 * Creates a board for \a variant, with the rules of the referee
		 * that is \a program with \a arguments.
		 */
		ExtensionBoard(const Referee::Variant& variant,
			    const QString& program,
			    const QStringList& arguments);

		// Inherited from Board
		virtual Board* copy() const;
		virtual QString variant() const;
		virtual int width() const;
		virtual int height() const;
		virtual QString defaultFenString() const;
		virtual int epdFieldCount() const;
		virtual QList< QPair<QString, QString> > pgnTags() const;
		virtual QString fenString(FenNotation notation = XFen) const;
		virtual bool setFenString(const QString& fen);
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
		virtual void generateMoves(QVarLengthArray<Move>& moves,
					   int pieceType = Piece::NoPiece) const;
		virtual bool moveExists(const Move& move) const;
		virtual void generateMovesForPiece(QVarLengthArray<Move>& moves,
						   int pieceType,
						   int square) const;
		virtual bool isLegalPosition();
		virtual bool vIsLegalMove(const Move& move);

	private:
		Move moveAt(int index) const;
		Referee* referee() const;

		Referee::Variant m_variant;
		QString m_program;
		QStringList m_arguments;
		QString m_fen;
		QStringList m_moves;
		// The current position, and those before it
		QVector<Referee::Position> m_positions;
};

} // namespace Chess
#endif // EXTENSIONBOARD_H
