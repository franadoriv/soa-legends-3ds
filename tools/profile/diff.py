#!/usr/bin/env python3
"""Two count.so runs compared over one window: each function's own instructions per game frame (not the library
code charged to it, which the library functions' own lines already hold), its calls, and the difference.

    python3 tools/profile/diff.py RUN_A RUN_B FROM-TO [TOP]

The window must be one both runs counted (run.sh's WINDOWS)."""
import sys
from pathlib import Path

RUNS = Path(__file__).resolve().parents[2] / "build" / "arm-probe" / "runs"


def table(run, span):
    rows = {}
    for line in (RUNS / run / ("counts.tsv.%s" % span)).read_text().splitlines()[1:]:
        words = line.split("\t")
        if len(words) == 6:  # before calls were counted
            words[4:4] = ["0"]
        insns, _ptrmem, _owned, _rev, calls, cat, name = words
        rows[name] = (int(insns), int(calls), cat)
    return rows


def show(title, rows, frames):
    print(title)
    for diff, ia, ib, ca, cb, cat, name in rows:
        print("  %-40s %-12s %8.3f %8.3f %+8.3f  calls %8d %8d" % (
            name[:40], cat[:12], ia / frames / 1e6, ib / frames / 1e6, diff / frames / 1e6, ca / frames, cb / frames))


def main():
    a, b, span = sys.argv[1], sys.argv[2], sys.argv[3]
    top = int(sys.argv[4]) if len(sys.argv) > 4 else 40
    first, last = (int(x) for x in span.split("-"))
    frames = (last - first) / 2
    ta, tb = table(a, span), table(b, span)
    print("window %s: %s %.2f M instructions a game frame, %s %.2f M" % (
        span, a, sum(v[0] for v in ta.values()) / frames / 1e6, b, sum(v[0] for v in tb.values()) / frames / 1e6))
    rows = []
    for name in set(ta) | set(tb):
        ia, ca, cat = ta.get(name, (0, 0, ""))
        ib, cb, cat_b = tb.get(name, (0, 0, ""))
        rows.append((ib - ia, ia, ib, ca, cb, cat or cat_b, name))
    show("largest in %s (millions a game frame: %s, %s, difference; calls a game frame):" % (b, a, b),
         sorted(rows, key=lambda r: -r[2])[:top], frames)
    show("largest differences:", sorted(rows, key=lambda r: -abs(r[0]))[:top], frames)


if __name__ == "__main__":
    main()
