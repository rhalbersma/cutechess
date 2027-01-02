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

#ifndef REFEREE_H
#define REFEREE_H

#include <QCoreApplication>
#include <QHash>
#include <QPair>
#include <QProcess>
#include <QStringList>
#include <QVector>
#include "board/result.h"
#include "board/side.h"

/*!
 * \brief A program that knows the rules of a game.
 *
 * An extension can bring a referee for games that Cute Chess itself doesn't know.
 * It reads questions from its standard input, and writes the answers to its
 * standard output:
 *
 * \code
 * > referee
 * id name NAME
 * variant NAME OTHER...                 (for each variant, with other names)
 * refereeok
 * > variant NAME
 * board WIDTH HEIGHT
 * tag NAME VALUE                        (for each PGN tag of the variant)
 * startpos FEN
 * > position startpos|fen FEN moves MOVE...
 * position FEN
 * turn white|black
 * moves MOVE[=RECORD]...                (RECORD as in PGN, if it's not the same)
 * result none|white|black|draw REASON
 * > quit
 * \endcode
 *
 * In place of the last line of an answer there may be a line that starts with
 * "error", or for a position "illegal" and the move in question.
 *
 * Each question holds the whole game, so that one referee can serve any number
 * of games. A Referee object belongs to one thread, see instance().
 */
class LIB_EXPORT Referee
{
	Q_DECLARE_TR_FUNCTIONS(Referee)

	public:
		/*! A variant of the game. */
		struct Variant
		{
			QString name;
			/*! Other names for the same variant. */
			QStringList aliases;
			int width = 0;
			int height = 0;
			QString startingFen;
			QList< QPair<QString, QString> > tags;
		};
		/*! A legal move. */
		struct Move
		{
			/*! The notation of the engines. */
			QString engine;
			/*! The notation of PGN. */
			QString record;
		};
		/*! A position in a game. */
		struct Position
		{
			QString fen;
			Chess::Side side;
			QVector<Move> moves;
			Chess::Result result;
		};

		/*! Creates a referee that is \a program with \a arguments. */
		Referee(const QString& program, const QStringList& arguments);
		~Referee();
		Referee(const Referee&) = delete;
		Referee& operator=(const Referee&) = delete;

		/*! Returns the referee that the current thread has for \a program. */
		static Referee* instance(const QString& program,
					 const QStringList& arguments);

		/*! Gets all variants. Returns false if it fails. */
		bool variants(QList<Variant>* variants);
		/*!
		 * Gets the position in \a variant after \a moves from \a fen, or
		 * from the start if \a fen is empty. Returns false if the position
		 * or a move is not legal, or if the referee doesn't answer.
		 */
		bool position(const QString& variant,
			      const QString& fen,
			      const QStringList& moves,
			      Position* position);
		/*! Returns a description of the last error. */
		QString errorString() const;

	private:
		bool start();
		void stop();
		bool setVariant(const QString& name, QStringList* answer);
		bool ask(const QString& question,
			 const QString& lastWord,
			 QStringList* answer);
		bool tryToAsk(const QString& question, QStringList* answer);

		QString m_program;
		QStringList m_arguments;
		QString m_variant;
		QString m_error;
		QProcess* m_process;
};

#endif // REFEREE_H
