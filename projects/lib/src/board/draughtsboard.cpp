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

#include "draughtsboard.h"
#include "westernzobrist.h"
#include "boardtransition.h"

namespace Chess {

DraughtsBoard::DraughtsBoard(const QString& variant)
	: Board(new Zobrist()),
	  m_referee(variant)
{
	setPieceType(Man, tr("man"), "M");
	setPieceType(King, tr("king"), "K");
}

Board* DraughtsBoard::copy() const
{
	return new DraughtsBoard(*this);
}

QString DraughtsBoard::variant() const
{
	return m_referee.variant();
}

QString DraughtsBoard::hubVariant() const
{
	return m_referee.hubVariant();
}

QString DraughtsBoard::hubPosition() const
{
	return m_referee.hubPosition();
}

QString DraughtsBoard::gameType() const
{
	return m_referee.gameType();
}

int DraughtsBoard::width() const
{
	return m_referee.width();
}

int DraughtsBoard::height() const
{
	return m_referee.height();
}

QString DraughtsBoard::defaultFenString() const
{
	return DraughtsReferee(variant()).fen();
}

QString DraughtsBoard::fenString(FenNotation) const
{
	return m_referee.fen();
}

bool DraughtsBoard::setFenString(const QString& fen)
{
	if (!m_referee.setFen(fen.section(' ', 0, 0)))
		return false;

	// The base class gets an empty board with the side to move in a FEN
	// string of its own kind, and then the pieces. It takes no board that
	// has less than two characters for a rank.
	const QString rank = QString("%1").arg(width(), 2, 10, QChar('0'));
	const QString side = m_referee.squares().at(0).toLower();
	if (!Board::setFenString(QStringList(QList<QString>(height(), rank)).join('/') + ' ' + side))
		return false;
	syncSquares();
	setStartingFenString(fenString());
	return true;
}

QString DraughtsBoard::vFenString(FenNotation) const
{
	return QString();
}

bool DraughtsBoard::vSetFenString(const QStringList&)
{
	return true;
}

void DraughtsBoard::vInitialize()
{
}

int DraughtsBoard::indexOf(int square) const
{
	int file = 0;
	int rank = 0;
	m_referee.locate(square, &file, &rank);
	return squareIndex(Square(file, rank));
}

Move DraughtsBoard::moveAt(int index) const
{
	return Move(indexOf(m_referee.moveSource(index)),
		    indexOf(m_referee.moveTarget(index)),
		    index);
}

void DraughtsBoard::syncSquares()
{
	const QString squares = m_referee.squares();
	for (int i = 1; i < squares.size(); i++)
	{
		Piece piece;
		switch (squares.at(i).toLatin1())
		{
		case 'w':
			piece = Piece(Side::White, Man);
			break;
		case 'b':
			piece = Piece(Side::Black, Man);
			break;
		case 'W':
			piece = Piece(Side::White, King);
			break;
		case 'B':
			piece = Piece(Side::Black, King);
			break;
		}
		if (pieceAt(indexOf(i)) != piece)
			setSquare(indexOf(i), piece);
	}
}

void DraughtsBoard::vMakeMove(const Move& move, BoardTransition* transition)
{
	if (transition != nullptr)
		transition->addMove(chessSquare(move.sourceSquare()), chessSquare(move.targetSquare()));
	m_referee.makeMove(move.promotion());
	syncSquares();
}

void DraughtsBoard::vUndoMove(const Move&)
{
	m_referee.undoMove();
	syncSquares();
}

void DraughtsBoard::generateMovesForPiece(QVarLengthArray<Move>& moves, int, int square) const
{
	for (int i = 0; i < m_referee.moveCount(); i++)
	{
		const Move move = moveAt(i);
		if (move.sourceSquare() == square)
			moves.append(move);
	}
}

bool DraughtsBoard::isLegalPosition()
{
	return true;
}

bool DraughtsBoard::vIsLegalMove(const Move&)
{
	return true;
}

int DraughtsBoard::reversibleMoveCount() const
{
	return -1;
}

QString DraughtsBoard::lanMoveString(const Move& move)
{
	return m_referee.moveString(move.promotion(), DREF_HUB);
}

QString DraughtsBoard::sanMoveString(const Move& move)
{
	return m_referee.moveString(move.promotion(), DREF_PDN);
}

Move DraughtsBoard::moveFromLanString(const QString& str)
{
	const int index = m_referee.findMove(str);
	return index != -1 ? moveAt(index) : Move();
}

Move DraughtsBoard::moveFromSanString(const QString& str)
{
	return moveFromLanString(str);
}

Result DraughtsBoard::result()
{
	QString reason;
	Side winner;

	switch (m_referee.verdict(&reason))
	{
	case DREF_ONGOING:
		return Result();
	case DREF_DRAW:
		return Result(Result::Draw, Side::NoSide, tr("Draw by %1").arg(reason));
	case DREF_WHITE_WINS:
		winner = Side::White;
		break;
	case DREF_BLACK_WINS:
		winner = Side::Black;
		break;
	}
	return Result(Result::Win, winner, tr("%1 wins: %2").arg(winner.toString(), reason));
}

} // namespace Chess
