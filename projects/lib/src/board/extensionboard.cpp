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

#include "extensionboard.h"

namespace Chess {

ExtensionBoard::ExtensionBoard(const Referee::Variant& variant,
			 const QString& program,
			 const QStringList& arguments)
	: Board(new Zobrist()),
	  m_variant(variant),
	  m_program(program),
	  m_arguments(arguments),
	  m_positions(1)
{
	// Never on the board, but the base class needs a type
	setPieceType(1, QCoreApplication::translate("ExtensionBoard", "piece"), "P");
}

Board* ExtensionBoard::copy() const
{
	return new ExtensionBoard(*this);
}

Referee* ExtensionBoard::referee() const
{
	// A board may move to another thread, but a process can't.
	return Referee::instance(m_program, m_arguments);
}

QString ExtensionBoard::variant() const
{
	return m_variant.name;
}

int ExtensionBoard::width() const
{
	return m_variant.width;
}

int ExtensionBoard::height() const
{
	return m_variant.height;
}

QString ExtensionBoard::defaultFenString() const
{
	return m_variant.startingFen;
}

int ExtensionBoard::epdFieldCount() const
{
	return m_variant.startingFen.split(' ', Qt::SkipEmptyParts).size();
}

QList< QPair<QString, QString> > ExtensionBoard::pgnTags() const
{
	return m_variant.tags;
}

QString ExtensionBoard::fenString(FenNotation) const
{
	return m_positions.last().fen;
}

bool ExtensionBoard::setFenString(const QString& fen)
{
	Referee::Position position;
	if (fen.isEmpty() || !referee()->position(variant(), fen, QStringList(), &position))
		return false;

	// The base class gets an empty board. It doesn't accept a rank that
	// takes less than two characters.
	const QString rank(QString("%1").arg(width(), 2, 10, QChar('0')));
	const QString ranks(QStringList(QList<QString>(height(), rank)).join('/'));
	if (!Board::setFenString(ranks + ' ' + position.side.symbol()))
		return false;

	setStartingFenString(position.fen);
	m_fen = fen;
	m_moves.clear();
	m_positions = { position };
	return true;
}

QString ExtensionBoard::vFenString(FenNotation) const
{
	return QString();
}

bool ExtensionBoard::vSetFenString(const QStringList&)
{
	return true;
}

void ExtensionBoard::vInitialize()
{
}

Move ExtensionBoard::moveAt(int index) const
{
	const int square = squareIndex(Square(0, 0));
	return Move(square, square, index);
}

void ExtensionBoard::vMakeMove(const Move& move, BoardTransition*)
{
	m_moves.append(m_positions.last().moves.at(move.promotion()).engine);

	Referee::Position position;
	if (!referee()->position(variant(), m_fen, m_moves, &position))
	{
		qWarning("%s", qUtf8Printable(referee()->errorString()));
		position.fen = fenString();
		position.result = Result(Result::ResultError);
	}
	xorKey(qHash(fenString()) ^ qHash(position.fen));
	m_positions.append(position);
}

void ExtensionBoard::vUndoMove(const Move&)
{
	m_moves.removeLast();
	m_positions.removeLast();
}

void ExtensionBoard::generateMoves(QVarLengthArray<Move>& moves, int) const
{
	moves.clear();
	for (int i = 0; i < m_positions.last().moves.size(); i++)
		moves.append(moveAt(i));
}

bool ExtensionBoard::moveExists(const Move& move) const
{
	return move.promotion() < m_positions.last().moves.size()
	    && move == moveAt(move.promotion());
}

void ExtensionBoard::generateMovesForPiece(QVarLengthArray<Move>&, int, int) const
{
}

bool ExtensionBoard::isLegalPosition()
{
	return true;
}

bool ExtensionBoard::vIsLegalMove(const Move&)
{
	return true;
}

QString ExtensionBoard::lanMoveString(const Move& move)
{
	return m_positions.last().moves.at(move.promotion()).engine;
}

QString ExtensionBoard::sanMoveString(const Move& move)
{
	return m_positions.last().moves.at(move.promotion()).record;
}

Move ExtensionBoard::moveFromLanString(const QString& str)
{
	const auto& moves = m_positions.last().moves;
	for (int i = 0; i < moves.size(); i++)
	{
		if (moves.at(i).engine == str)
			return moveAt(i);
	}
	return Move();
}

Move ExtensionBoard::moveFromSanString(const QString& str)
{
	const auto& moves = m_positions.last().moves;
	for (int i = 0; i < moves.size(); i++)
	{
		if (moves.at(i).record == str)
			return moveAt(i);
	}
	return Move();
}

Result ExtensionBoard::result()
{
	return m_positions.last().result;
}

} // namespace Chess
