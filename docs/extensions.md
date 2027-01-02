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
that is installed. `arguments` is optional. So are `referee`, `protocols` and `engines`.

## The referee

Cute Chess sends a question in one line, and the referee answers it in one or more:

| Question | Answer, line by line |
| :------- | :------------------- |
| `referee` | `id name NAME`, a line `variant NAME OTHER...` for each variant, with its other names if it has any, and `refereeok` |
| `variant NAME` | `board WIDTH HEIGHT`, a line `tag NAME VALUE` for each extra PGN tag, and `startpos FEN` |
| `position startpos moves MOVE...` | `position FEN`, `turn white` or `turn black`, `moves MOVE...` with all the legal ones, and `result` |
| `position fen FEN moves MOVE...` | the same, from another position |
| `quit` | none: the referee ends |

For example, here with the draughts variant Frisian:

    > variant frisian
    board 10 10
    tag GameType 40,W,10,10,N2,0
    startpos W:B1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20:W31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50
    > position startpos moves 32-28 19-23
    position W:B1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,20,23:W28,31,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50
    turn white
    moves 28x19x23=28x19
    result none

- The last line is `result none`, or `result white`, `result black` or `result draw` with the reason after it. In place of
  the last line there may be `illegal MOVE` or `error TEXT`.
- `position` always has the whole game, as in UCI. Apart from the variant a referee has nothing to remember, and one
  process can serve any number of games. Cute Chess starts one for each thread that plays games.
- A move has no spaces or `=` in it. `MOVE=RECORD` is a move that has another notation in PGN.
- A FEN is anything that the game needs. It may have spaces, but then always as many as the starting position, so that
  Cute Chess can find the end of it in an EPD file.
- The sides take turns.
- Cute Chess ignores lines that it doesn't know. It waits 10 seconds for an answer.

## Bridges

An engine that speaks UCI needs no bridge. It names the variants that it plays in its option `UCI_Variant`, and the moves
and the FEN are those of the referee.

A bridge is a program that speaks UCI to Cute Chess, and the protocol of the engine to the engine. It gets the command and
the arguments of the engine after its own arguments, starts it, and ends when Cute Chess says `quit`. Its working directory
is that of the engine.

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
