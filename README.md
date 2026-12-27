# Cute Chess

![GitHub CI](https://github.com/cutechess/cutechess/workflows/build%20cutechess/badge.svg)

Cute Chess is a graphical user interface, command-line interface and a library
for playing chess. Cute Chess is written in C++ using the [Qt
framework](https://www.qt.io/).

## Draughts

This branch also referees draughts and checkers, in 15 variants, between engines
that speak the Hub protocol. The rules are in a library of their own,
[ludi-dref](https://github.com/rhalbersma/ludi-dref), which has to be in the same
folder as the program: `ludi_dref.dll` on Windows and `libludi_dref.so` on Linux.
Cute Chess is built as always, and without the library it is the ordinary one.

    cutechess-cli -variant checkers \
        -engine name=A cmd=./a proto=hub -engine name=B cmd=./b proto=hub \
        -each tc=10+0.1 -openings file=3-move.epd format=epd -games 2 -repeat -rounds 156

## Installation

### Binaries

See the [Releases](https://github.com/cutechess/cutechess/releases) page.

### Building from source

Cute Chess requires Qt 6.8 or greater, a compiler with C++17 support and `cmake`.
Cute Chess depends on the following Qt modules:

* qt-widgets
* qt-svg
* qt-concurrent
* qt-printsupport
* qt5-compat
* qt-testlib (optional: unit tests)

Run these commands:

    cmake -S . -B build
    cmake --build build

Documentation is available as plain-text, HTML and Unix manual pages in the
`docs/` directory.

For detailed build instruction for various operating systems, see the
[Building from source](https://github.com/cutechess/cutechess/wiki/Building-from-source)
wiki page.

## Running

The `cutechess` program is the graphical user interface of Cute Chess.
It can be run either from command-line or from your desktop environment's
application launcher.

The `cutechess-cli` program is the command-line interface for playing
games between chess engines. For example, to play ten games between two Sloppy
engines (assuming `sloppy` is in PATH) with a time control of 40 moves in 60
seconds:

    $ cutechess-cli -engine cmd=sloppy -engine cmd=sloppy -each proto=xboard tc=40/60 -rounds 10

See `cutechess-cli -help` for descriptions of the supported options or manuals
for full documentation.

## License

Cute Chess is released under the GPLv3+ license except for the components in
the `projects/lib/components` and `projects/gui/components` directories which
are released under the MIT License.

## Credits

Cute Chess was written by Ilari Pihlajisto, Arto Jonsson and [contributors](https://github.com/cutechess/cutechess/graphs/contributors)
