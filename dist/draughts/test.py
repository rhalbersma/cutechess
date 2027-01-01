#!/usr/bin/env python3
"""
Plays short matches with the package as people get it, over each protocol.

usage: test.py PACKAGE TOOLS

PACKAGE is the folder of the package, in which the engines are installed. TOOLS
has the examples dxp and dxp_line of ludi-dctl, and the engine ludi_checkers.dll
of 32 bits for CheckerBoard.
"""

import os
import pathlib
import re
import shutil
import subprocess
import sys
import time

package = pathlib.Path(sys.argv[1]).resolve()
tools = pathlib.Path(sys.argv[2]).resolve()
windows = os.name == "nt"
suffix = ".exe" if windows else ""

# How no game should end, whatever the engines play
bad = re.compile(r"stall|disconnect|illegal|loses on time|warning|terminating|error|invalid|doesn't have", re.IGNORECASE)


def run(*arguments, timeout=900):
    print("\n>", *arguments, flush=True)
    done = subprocess.run([package / f"cutechess-draughts-cli{suffix}", *map(str, arguments)], cwd=package,
                          stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, errors="replace", timeout=timeout)
    if done.returncode:
        sys.exit(f"{done.stdout}\nended with {done.returncode}")
    return done.stdout


def match(games, *arguments, **keywords):
    output = run(*arguments, "-pgnout", "test.pdn", **keywords)
    lines = [line for line in output.splitlines() if not line.startswith(("<", ">")) and not re.match(r"\d+ [<>]", line)]
    print("\n".join(lines), flush=True)
    finished = sum(line.startswith("Finished game") for line in lines)
    wrong = [line for line in lines if bad.search(line)]
    if finished != games or wrong:
        sys.exit(f"{finished} of {games} games; " + "; ".join(wrong))
    return output


def install(*names):
    print(run("-install", *names), flush=True)


def hub():
    install("scan", "anadam", *(["tavola", "kingsrow-international"] if windows else []))
    others = ["-engine", "conf=Tavola 22", "-engine", "conf=KingsRow International 1.63"] if windows else []
    match(12 if windows else 2, "-engine", "conf=Scan 3.1", "-engine", "conf=AnaDam 2026-12-29", *others,
          "-each", "tc=3+0.1", "-variant", "international", "-maxmoves", 30, "-games", 2, "-repeat",
          "-openings", "file=ballots/international/3-move.epd", "format=epd", "order=random")
    if windows:
        install("run-fryske")
        match(2, "-engine", "conf=Run Fryske 0.2", "-engine", "conf=Scan 3.1", "-each", "tc=3+0.1",
              "-variant", "frisian", "-maxmoves", 30, "-games", 2)


def checkerboard():
    names = ["Cake 1.89f", "KingsRow 1.21", "GuiNN 2.4", "Dark Horse 1.2"]
    install("cake", "kingsrow", "guinn", "darkhorse")
    engines = [word for name in names for word in ("-engine", f"conf={name}")]
    match(12, *engines, "-each", "tc=3+0.1", "option.hashsize=64", "-variant", "checkers", "-maxmoves", 30,
          "-games", 2, "-repeat", "-openings", "file=ballots/checkers/3-move.epd", "format=epd", "order=random")

    # An engine that doesn't start says why.
    alone = package / "alone"
    alone.mkdir(exist_ok=True)
    shutil.copy(next(package.glob("engines/darkhorse-*/DarkHorse*.dll")), alone / "alone.dll")
    output = run("-engine", "name=Alone", "proto=cb", "cmd=alone/alone.dll", "-engine", "conf=Cake 1.89f",
                 "-each", "tc=3+0.1", "-variant", "checkers", "-debug")
    print(output, flush=True)
    if "cannot load" not in output.split("Could not initialize")[-1]:
        sys.exit("an engine that cannot be loaded doesn't say so")

    # Of 32 bits, which takes the other bridge
    match(2, "-engine", "name=Ludi", "proto=cb", f"cmd={tools / 'ludi_checkers.dll'}", "-engine", "conf=GuiNN 2.4",
          "-each", "tc=3+0.1", "-variant", "checkers", "-maxmoves", 30, "-games", 2)

    # The hash size of one KingsRow is not that of another, nor of the next match.
    for _ in range(2):
        output = match(2, "-engine", "conf=KingsRow 1.21", "name=Small", "option.hashsize=64",
                       "-engine", "conf=KingsRow 1.21", "name=Usual", "-each", "tc=1+0.1", "-variant", "checkers",
                       "-maxmoves", 10, "-games", 2, "-debug")
        sizes = re.findall(r"param name=hashsize value=(\d+)", output)
        print("the hash sizes at the start:", sizes)
        if len(sizes) != 2 or sizes[0] != sizes[1] or sizes[0] == "64":
            sys.exit("an engine has the settings of another")


def damexchange():
    # One program that waits for a game: the engine, and its line to the network.
    down, up = os.pipe(), os.pipe()
    engine = subprocess.Popen([tools / f"dxp{suffix}", "follow"], stdin=down[0], stdout=up[1])
    line = subprocess.Popen([tools / f"dxp_line{suffix}", "follow"], stdin=up[0], stdout=down[1])
    for end in (*down, *up):
        os.close(end)
    time.sleep(3)
    try:
        match(1, "-engine", "name=Waiting", "proto=dxp", "cmd=localhost:27531", "-engine", "conf=Scan 3.1",
              "-each", "tc=1:00", "-variant", "international", "-maxmoves", 15)
    finally:
        for process in (engine, line):
            process.kill()


def dam():
    install("dam")
    openings = ("-openings", "file=ballots/international/2-move.epd", "format=epd", "order=random")
    match(2, "-engine", "conf=Dam 2.2", "-engine", "conf=Scan 3.1", "-each", "tc=1:00", "-variant", "international",
          "-maxmoves", 8, "-games", 2, "-repeat", *openings)
    # Two at the same time, each with a port of its own
    match(2, "-engine", "conf=Dam 2.2", "name=One", "-engine", "conf=Dam 2.2", "name=Other", "-each", "tc=1:00",
          "-variant", "international", "-maxmoves", 8, "-games", 2, "-repeat", *openings)


print(run("-version"))
# Each of them, so that one run shows all that is wrong
failures = []
for part in (hub, *((checkerboard, dam) if windows else ()), damexchange):
    try:
        part()
    except (SystemExit, Exception) as failure:
        failures.append(f"{part.__name__}: {failure!r}")
        print("FAILED", failures[-1], flush=True)
sys.exit("\n".join(failures) or print("\nall is well"))
