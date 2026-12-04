#!/usr/bin/env python3
"""Summarize a count.so run: ARM instructions per game frame (two retraces) over retrace ranges, by
group, and what that is in milliseconds on an ARM11 at a given number of cycles per instruction.

Instructions of transparent code (the C library, libgcc, the PowerPC intrinsics of port/host/ppc.c,
the ifunc stubs) are charged to the function that called them ("owned" in count.c). Frames the port
drew with its software rasterizer (dumps) are left out and reported apart.

    python3 tools/profile/analyze.py RUN NAME:FROM-TO [NAME:FROM-TO ...]
"""
import statistics
import sys
from pathlib import Path

RUNS = Path(__file__).resolve().parents[2] / "build" / "arm-probe" / "runs"
CLOCKS = {"New 3DS": 804e6, "3DS": 268e6}
CPI = (1.0, 1.5, 2.5)
FRAME_MS = 2000 / 59.94
TRANSPARENT = ("libc", "libgcc", "host_ppc", "other")
# The game's own work: what a port to any machine runs on its CPU, whatever it does about graphics
# and sound. The rest is how this port stands in for the console's GPU and DSP.
GAME_SIDE = ("game", "libraries", "sound driver", "GX calls")


def group_of(cat):
    if cat in TRANSPARENT:
        return None
    if cat.startswith("game/"):
        return "game"
    if cat in ("ninja", "sdk", "guest"):
        return "libraries"
    if cat == "musyx":
        return "sound driver"
    if cat == "sdk_gx":
        return "GX calls"
    if cat in ("host_fifo", "host_becc", "host_tex"):
        return "GX emulation"
    if cat == "host_sound":
        return "DSP emulation"
    if cat in ("host_draw", "host_raster"):
        return "CPU drawing"
    return "port, other"


def load(run):
    folder = RUNS / run
    cats = (folder / "counts.tsv.categories").read_text().split()
    n = len(cats)
    rows = {}
    for line in (folder / "counts.tsv").read_text().splitlines():
        words = [int(word) for word in line.split()]
        if len(words) == 1 + 4 * n:
            rows[words[0]] = [words[1 + k * n:1 + (k + 1) * n] for k in range(4)]  # insns, ptrmem, owned, rev
    return cats, rows


def ms(insns, cpi, clock):
    return insns * cpi / clock * 1e3


def frame(cats, a, b):
    """One game frame from two retraces: per category its own instructions (transparent ones moved to
    their callers), pointer accesses, byte swaps, and the transparent instructions it caused."""
    insns, ptrmem, owned, rev = ([x + y for x, y in zip(a[k], b[k])] for k in range(4))
    effective = [(0 if c in TRANSPARENT else i) + o for c, i, o in zip(cats, insns, owned)]
    return {"effective": effective, "insns": insns, "ptrmem": ptrmem, "owned": owned, "rev": rev}


def line_ms(label, values):
    mean = statistics.mean(values)
    p95 = sorted(values)[int(0.95 * (len(values) - 1))]
    cells = []
    for name, clock in CLOCKS.items():
        cells.append("%s %s" % (name, " / ".join("%.0f" % ms(mean, cpi, clock) for cpi in CPI)))
    print("   %-22s mean %6.2f M, p95 %6.2f M, max %6.2f M | ms at CPI %s: %s"
          % (label, mean / 1e6, p95 / 1e6, max(values) / 1e6, "/".join("%.1f" % c for c in CPI), "; ".join(cells)))


def summarize(cats, rows, name, first, last):
    raster = cats.index("host_raster")
    frames, drawn = [], []
    for r in range(first, last, 2):
        if r not in rows or r + 1 not in rows:
            continue
        f = frame(cats, rows[r], rows[r + 1])
        (drawn if f["insns"][raster] else frames).append(f)
    if not frames:
        print("%s: no data" % name)
        return
    print("\n== %s: retraces %d-%d, %d game frames (%d drawn by the CPU, left out); a frame is %.1f ms"
          % (name, first, last, len(frames), len(drawn), FRAME_MS))
    side = [i for i, c in enumerate(cats) if group_of(c) in GAME_SIDE]
    totals = [sum(f["effective"]) for f in frames]
    game = [sum(f["effective"][i] for i in side) for f in frames]
    line_ms("all, as the port runs", totals)
    line_ms("the game's own work", game)
    average = {c: statistics.mean(f["effective"][i] for f in frames) for i, c in enumerate(cats)}
    mean = statistics.mean(totals)
    groups = {}
    for c, v in average.items():
        if group_of(c):
            groups[group_of(c)] = groups.get(group_of(c), 0) + v
    for group, value in sorted(groups.items(), key=lambda item: -item[1]):
        members = sorted(((c, v) for c, v in average.items() if group_of(c) == group and v >= 0.005 * mean),
                         key=lambda item: -item[1])
        print("   %-14s %6.2f M %5.1f%%  %s%s" % (group, value / 1e6, 100 * value / mean,
                                               "*" if group in GAME_SIDE else " ",
                                               ", ".join("%s %.2f" % (c, v / 1e6) for c, v in members[:6])))
    owned = statistics.mean(sum(f["owned"][i] for i in side) for f in frames)
    pointers = statistics.mean(sum(f["ptrmem"][i] for i in side) for f in frames)
    swaps = statistics.mean(sum(f["rev"][i] for i in side) for f in frames)
    print("   (* the game's own work) of which C library and intrinsics %.2f M; byte swaps %.2f M;"
          " loads and stores through a pointer %.2f M (not counting the library's)"
          % (owned / 1e6, swaps / 1e6, pointers / 1e6))
    if drawn:
        draw = cats.index("host_draw")
        print("   a frame drawn by the CPU: vertex work %.2f M, rasterizer %.1f M"
              % (statistics.mean(f["effective"][draw] for f in drawn) / 1e6,
                 statistics.mean(f["effective"][raster] for f in drawn) / 1e6))


def main():
    run = sys.argv[1]
    cats, rows = load(run)
    for spec in sys.argv[2:]:
        name, _, span = spec.partition(":")
        first, last = (int(x) for x in span.split("-"))
        summarize(cats, rows, name, first, last)


if __name__ == "__main__":
    main()
