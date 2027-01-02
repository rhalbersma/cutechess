# Extensions

An extension lets Cute Chess play a game that it doesn't know. It brings a program with the rules of the game, the
*referee*, and programs that let engines play which speak neither UCI nor Xboard, the *bridges*. Cute Chess does
the rest as it does for chess: tournaments, clocks, openings, adjudication by score, game records, Elo and SPRT.

The programs talk to Cute Chess in text on their standard input and output, as engines do. So they can be written in any
language, and a mistake in one of them can't bring down Cute Chess.

For now `cutechess-cli` loads extensions, and the graphical program doesn't, because it can't show their boards.

## Installing one

Put the folder of the extension in the folder `extensions` beside `cutechess-cli`, or in the folder `extensions` beside the
`engines.json` of your user account (`~/.config/cutechess` on Linux, `%APPDATA%\cutechess` on Windows). Its variants and
protocols can then be used like any other:

    cutechess-cli -variant frisian -engine cmd=first proto=hub -engine cmd=second proto=uci -each tc=10+0.1

An extension contains programs that Cute Chess starts, so install only those that you trust.

## extension.json

This file is in the folder of the extension:

```json
{
  "name": "Draughts",
  "referee": { "command": "referee/dref" },
  "protocols": {
    "hub": { "command": "protocols/hub_bridge", "arguments": [] }
  },
  "engines": "engines/catalog.json"
}
```

A command is a path from this folder, in which `.exe` may be left out, or if there is no such file the name of a program
that is installed. `arguments` is optional, and so is `trust`, which is about [bridges](#bridges). So are `referee`,
`protocols` and `engines`.

## The referee

The referee is a program that knows the rules. Cute Chess asks it for the variants of the game, the legal moves and the
result, in lines of text. [referee.txt](referee.txt) describes the protocol, with an example.

## Bridges

An engine that speaks UCI needs no bridge. It names the variants that it plays in its option `UCI_Variant`, and the moves
and the FEN are those of the referee.

A bridge is a program that speaks UCI to Cute Chess, and the protocol of the engine to the engine. It gets the command and
the arguments of the engine after its own arguments, starts it, and ends when Cute Chess says `quit`. Its working directory
is that of the engine.

An engine can also end the game. Then the bridge answers `bestmove resign`, `bestmove draw` or `bestmove win`, as in the USI
protocol of shogi, instead of a move. Cute Chess doesn't believe a claim of a draw or a win, and the engine that makes one loses,
unless the protocol has `"trust": true` in `extension.json`. That's for protocols in which an engine can end the game without
asking, and the other one has to accept it.

## The engines

`engines` names a file with engines that `cutechess-cli -install` can install from the websites of their authors,
each by its `id`, or all of them by the name of the file:

```json
[
  {
    "id": "scan",
    "version": "3.1",
    "platform": "linux",
    "website": "https://example.com/scan",
    "variants": ["international", "frisian"],
    "url": "https://example.com/scan_31.zip",
    "sha256": "0123...",
    "kind": "archive",
    "engine": { "name": "Scan 3.1", "command": "scan_31/scan_linux", "workingDirectory": "scan_31", "protocol": "hub" }
  }
]
```

- `platform` is `windows`, `linux` or `macos`. An engine for more of them is there more than once.
- `sha256` is the checksum of the download. Another file than that is refused.
- `kind` is `archive`, `file` for a download that is the engine, `setup` for a program made with Inno Setup, or `other`.
  For `other` there is an `"installer": { "command": "...", "arguments": [] }` in the extension, which gets the download and
  the folder of the engine after its arguments.
- `engine` goes to `engines.json`, with the paths in it completed.
- `needs` is optional, and says what not every computer has. `uses` too: with `{ "a.dll": "other" }` the engine gets the
  file `a.dll` of the engine `other`, which is then installed too.
