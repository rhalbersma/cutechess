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

#include "draughtsreferee.h"

#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QLibrary>
#include <QtDebug>

namespace {

/*! The functions of the library, which this program isn't linked with. */
class Library
{
	public:
		Library();
		bool isLoaded() const { return m_isLoaded; }

#define DREF_FUNCTION(Name) decltype(&dref_ ## Name) Name = nullptr
		// Not interface, which is a macro on Windows
		decltype(&dref_interface) interfaceNumber = nullptr;
		DREF_FUNCTION(num_variants);
		DREF_FUNCTION(variant_name);
		DREF_FUNCTION(find_variant);
		DREF_FUNCTION(hub_name);
		DREF_FUNCTION(game_type);
		DREF_FUNCTION(width);
		DREF_FUNCTION(height);
		DREF_FUNCTION(num_squares);
		DREF_FUNCTION(locate);
		DREF_FUNCTION(create);
		DREF_FUNCTION(clone);
		DREF_FUNCTION(destroy);
		DREF_FUNCTION(set_fen);
		DREF_FUNCTION(fen);
		DREF_FUNCTION(squares);
		DREF_FUNCTION(hub_position);
		DREF_FUNCTION(num_moves);
		DREF_FUNCTION(move_from);
		DREF_FUNCTION(move_to);
		DREF_FUNCTION(move_text);
		DREF_FUNCTION(find_move);
		DREF_FUNCTION(make);
		DREF_FUNCTION(undo);
		DREF_FUNCTION(judge);
#undef DREF_FUNCTION

	private:
		template<class Function>
		void resolve(Function& function, const char* name)
		{
			function = reinterpret_cast<Function>(m_library.resolve(name));
			if (function == nullptr)
				m_isLoaded = false;
		}

		QLibrary m_library;
		bool m_isLoaded;
};

Library::Library()
	: m_library(QDir(QCoreApplication::applicationDirPath()).filePath("ludi_dref")),
	  m_isLoaded(false)
{
	m_isLoaded = m_library.load();
#ifndef Q_OS_WIN
	// An installed one, which Windows would look for in unsafe places
	if (!m_isLoaded)
	{
		m_library.setFileName("ludi_dref");
		m_isLoaded = m_library.load();
	}
#endif
	if (!m_isLoaded)
		return;

	resolve(interfaceNumber, "dref_interface");
	if (m_isLoaded && interfaceNumber() != DREF_INTERFACE)
		m_isLoaded = false;

#define DREF_RESOLVE(Name) resolve(Name, "dref_" #Name)
	DREF_RESOLVE(num_variants);
	DREF_RESOLVE(variant_name);
	DREF_RESOLVE(find_variant);
	DREF_RESOLVE(hub_name);
	DREF_RESOLVE(game_type);
	DREF_RESOLVE(width);
	DREF_RESOLVE(height);
	DREF_RESOLVE(num_squares);
	DREF_RESOLVE(locate);
	DREF_RESOLVE(create);
	DREF_RESOLVE(clone);
	DREF_RESOLVE(destroy);
	DREF_RESOLVE(set_fen);
	DREF_RESOLVE(fen);
	DREF_RESOLVE(squares);
	DREF_RESOLVE(hub_position);
	DREF_RESOLVE(num_moves);
	DREF_RESOLVE(move_from);
	DREF_RESOLVE(move_to);
	DREF_RESOLVE(move_text);
	DREF_RESOLVE(find_move);
	DREF_RESOLVE(make);
	DREF_RESOLVE(undo);
	DREF_RESOLVE(judge);
#undef DREF_RESOLVE

	if (!m_isLoaded)
		qWarning("There are no draughts variants: %s is of another version than this program needs",
			 qUtf8Printable(m_library.fileName()));
}

const Library& library()
{
	// Never destroyed, because boards may be at exit
	static const Library* library = new Library;
	return *library;
}

/*! Returns the text that \a function writes to a buffer of any size. */
template<class Function>
QString textOf(const Function& function)
{
	const int size = function(nullptr, 0);
	if (size <= 0)
		return QString();
	QByteArray text(size + 1, '\0');
	function(text.data(), text.size());
	return QString::fromLatin1(text.constData());
}

} // anonymous namespace

QStringList DraughtsReferee::variants()
{
	QStringList list;
	if (library().isLoaded())
	{
		for (int i = 0; i < library().num_variants(); i++)
			list << library().variant_name(i);
	}
	return list;
}

DraughtsReferee::DraughtsReferee(const QString& variant)
	: m_variant(library().find_variant(variant.toLatin1().constData())),
	  m_game(library().create(m_variant))
{
	Q_CHECK_PTR(m_game);
}

DraughtsReferee::DraughtsReferee(const DraughtsReferee& other)
	: m_variant(other.m_variant),
	  m_game(library().clone(other.m_game))
{
	Q_CHECK_PTR(m_game);
}

DraughtsReferee::~DraughtsReferee()
{
	library().destroy(m_game);
}

QString DraughtsReferee::variant() const
{
	return library().variant_name(m_variant);
}

QString DraughtsReferee::hubVariant() const
{
	return library().hub_name(m_variant);
}

QString DraughtsReferee::gameType() const
{
	return textOf([=](char* text, int size) { return library().game_type(m_variant, text, size); });
}

int DraughtsReferee::width() const
{
	return library().width(m_variant);
}

int DraughtsReferee::height() const
{
	return library().height(m_variant);
}

int DraughtsReferee::squareCount() const
{
	return library().num_squares(m_variant);
}

void DraughtsReferee::locate(int square, int* file, int* rank) const
{
	const int ok = library().locate(m_variant, square, file, rank);
	Q_ASSERT(ok == 1);
	Q_UNUSED(ok);
}

bool DraughtsReferee::setFen(const QString& fen)
{
	return library().set_fen(m_game, fen.toLatin1().constData()) == 1;
}

QString DraughtsReferee::fen() const
{
	return textOf([=](char* text, int size) { return library().fen(m_game, text, size); });
}

QString DraughtsReferee::squares() const
{
	return textOf([=](char* text, int size) { return library().squares(m_game, text, size); });
}

QString DraughtsReferee::hubPosition() const
{
	return textOf([=](char* text, int size) { return library().hub_position(m_game, text, size); });
}

int DraughtsReferee::moveCount() const
{
	return library().num_moves(m_game);
}

int DraughtsReferee::moveSource(int move) const
{
	return library().move_from(m_game, move);
}

int DraughtsReferee::moveTarget(int move) const
{
	return library().move_to(m_game, move);
}

QString DraughtsReferee::moveString(int move, dref_notation notation) const
{
	return textOf([=](char* text, int size) { return library().move_text(m_game, move, notation, text, size); });
}

int DraughtsReferee::findMove(const QString& str) const
{
	return library().find_move(m_game, str.toLatin1().constData());
}

void DraughtsReferee::makeMove(int move)
{
	const int ok = library().make(m_game, move);
	Q_ASSERT(ok == 1);
	Q_UNUSED(ok);
}

void DraughtsReferee::undoMove()
{
	const int ok = library().undo(m_game);
	Q_ASSERT(ok == 1);
	Q_UNUSED(ok);
}

dref_verdict DraughtsReferee::verdict(QString* reason) const
{
	char text[128] = "";
	const int verdict = library().judge(m_game, text, sizeof(text));
	Q_ASSERT(verdict != -1);
	*reason = QString::fromLatin1(text);
	return dref_verdict(verdict);
}
