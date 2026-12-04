#!/usr/bin/env python3
"""The functions that cost most over one of count.so's windows, per game frame: their own instructions
plus the transparent ones (C library, libgcc, intrinsics) they caused; and the transparent functions
themselves, for which caller they ran is not recorded.

    python3 tools/profile/window.py RUN FROM-TO [TOP]
"""
import sys
from pathlib import Path

from analyze import RUNS, TRANSPARENT, group_of


def main():
    run, span = sys.argv[1], sys.argv[2]
    top = int(sys.argv[3]) if len(sys.argv) > 3 else 25
    first, last = (int(x) for x in span.split("-"))
    frames = (last - first) / 2
    rows = []
    for line in (RUNS / run / ("counts.tsv.%s" % span)).read_text().splitlines()[1:]:
        words = line.split("\t")
        if len(words) == 6:  # before calls were counted
            words[4:4] = ["0"]
        insns, ptrmem, owned, rev, calls, cat, name = words
        rows.append((int(insns), int(ptrmem), int(owned), int(rev), int(calls), cat, name))
    print("window %s: %d game frames; millions of instructions per game frame; calls per game frame"
          % (span, frames))
    print("  %-34s %-14s %8s %8s %8s %9s %9s" % ("function", "group", "total", "own", "library", "calls",
                                               "per call"))
    costed = sorted((r for r in rows if r[5] not in TRANSPARENT), key=lambda r: -(r[0] + r[2]))
    for insns, ptrmem, owned, rev, calls, cat, name in costed[:top]:
        print("  %-34s %-14s %8.2f %8.2f %8.2f %9.0f %9s" % (
            name[:34], group_of(cat), (insns + owned) / frames / 1e6, insns / frames / 1e6,
            owned / frames / 1e6, calls / frames, "%.0f" % ((insns + owned) / calls) if calls else "-"))
    print("  transparent functions:")
    for insns, ptrmem, owned, rev, calls, cat, name in sorted((r for r in rows if r[5] in TRANSPARENT),
                                                              key=lambda r: -r[0])[:12]:
        print("  %-34s %-14s %8.2f %26.0f %9s" % (name[:34], cat, insns / frames / 1e6, calls / frames,
                                                "%.0f" % (insns / calls) if calls else "-"))


if __name__ == "__main__":
    main()
