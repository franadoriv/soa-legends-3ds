#!/usr/bin/env python3
"""Name the addresses of the port's backtraces (Windows build).

    python tools/build/callers.py LOG [--map build/port-win/soal.map] [--draw N] [--summary]

The port prints a backtrace as lines "  at ADDRESS": after a fault, and with SOAL_TRACE=draw,caller
under every draw of a drawn frame. This reads the linker's map (build/port-win/soal.map), and prints
the log with each address followed by the function it lies in and the object file.

--draw N: only the block of draw N (the first frame in the log that has one).
--summary: instead of the log, for every draw the chain of the game's functions that sent it, with
runs of draws that share a chain folded into one line.
"""
import bisect
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from unit_status import game_units  # noqa: E402

# The game's own object files, as the map names them: the stems of the units of splits.txt.
GAME_OBJECTS = {Path(unit).stem + ".o" for unit in game_units(ROOT / "config" / "GEAE8P" / "splits.txt")}
ENTRY = re.compile(r"^ [0-9a-f]{4}:[0-9a-f]{8}\s+(\S+)\s+([0-9a-f]{16})\s+(?:f\s+)?(?:i\s+)?(\S+)?")
AT = re.compile(r"^\s+at (?:0x)?([0-9A-Fa-f]{8})\s*$")
DRAW = re.compile(r"GX: draw (\d+):")


def read_map(path):
    symbols = []
    for line in Path(path).read_text(encoding="utf-8", errors="replace").splitlines():
        match = ENTRY.match(line)
        if match:
            name = match.group(1)
            symbols.append((int(match.group(2), 16), name[1:] if name.startswith("_") else name, match.group(3) or ""))
    symbols.sort()
    return symbols, [address for address, _, _ in symbols]


def main():
    arguments = sys.argv[1:]
    map_path, only, summary = ROOT / "build" / "port-win" / "soal.map", None, "--summary" in arguments
    if summary:
        arguments.remove("--summary")
    if "--map" in arguments:
        at = arguments.index("--map")
        map_path = arguments[at + 1]
        del arguments[at:at + 2]
    if "--draw" in arguments:
        at = arguments.index("--draw")
        only = int(arguments[at + 1])
        del arguments[at:at + 2]
    if len(arguments) != 1:
        sys.exit(__doc__)
    symbols, addresses = read_map(map_path)

    def name(address):
        at = bisect.bisect_right(addresses, address) - 1
        if at < 0:
            return "?", ""
        base, symbol, where = symbols[at]
        return "%s+0x%X" % (symbol, address - base), where

    current, chains, chain, inside = None, [], [], only is None
    for line in Path(arguments[0]).read_text(encoding="utf-8", errors="replace").splitlines():
        draw = DRAW.search(line)
        if draw:
            number = int(draw.group(1))
            if summary and current is not None:
                chains.append((current, tuple(chain)))
            if current is not None and number < current and (summary or only is not None):
                current = None
                break  # the next frame
            current, chain = number, []
            inside = only is None or number == only
        match = AT.match(line)
        if match:
            symbol, where = name(int(match.group(1), 16))
            if summary:
                plain = symbol.split("+")[0]
                if plain.startswith("fn_") or where in GAME_OBJECTS:
                    chain.append(plain)
            elif inside:
                print("  at %s  %s  (%s)" % (match.group(1), symbol, where))
        elif inside and not summary:
            print(line)
    if summary:
        if current is not None:
            chains.append((current, tuple(chain)))
        start = 0
        for i in range(1, len(chains) + 1):
            if i == len(chains) or chains[i][1] != chains[start][1]:
                print("draws %4d-%4d: %s" % (chains[start][0], chains[i - 1][0], " < ".join(chains[start][1]) or "(no game function)"))
                start = i
    return 0


if __name__ == "__main__":
    sys.exit(main())
