#!/usr/bin/env python3
"""Cycles per instruction of the whole port on the New 3DS: each retrace's time on the console (run.py's
report, build/arm-probe/3ds/report.tsv) over the ARM instructions QEMU counted for the same retrace of the
same input (compare.sh's run, build/arm-probe/runs/newgame/counts.tsv). Left out: retraces the counted
run drew for its frame dumps (software rasterizer; the console run dumps nothing) and retraces that read
the disc (time on the SD card, not instructions). The two programs are built from the same sources;
they differ in the C library (glibc for the count, newlib on the console) and in where the console's
memory lies (PORT_LOW_MEMORY on the console), so the instruction counts are close, not equal.

    python3 tools/3ds/cpi.py [--step 500] [--clock 804]"""
import argparse
import re
import statistics
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
REPORT = ROOT / "build" / "arm-probe" / "3ds" / "report.tsv"
RUN = ROOT / "build" / "arm-probe" / "runs" / "newgame"
TICKS_PER_SECOND = 268111856


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--step", type=int, default=500, help="retraces per line (default 500)")
    parser.add_argument("--clock", type=float, default=804, help="CPU clock in MHz (default 804, the fast mode)")
    args = parser.parse_args()
    ticks, reads = {}, set()
    for line in REPORT.read_text(encoding="utf-8").splitlines():
        match = re.match(r"(\d+)\t(\d+)$", line)
        if match:
            ticks[int(match.group(1))] = int(match.group(2))
        match = re.search(r"DVD: frame (\d+):", line)
        if match:
            reads.add(int(match.group(1)))
    cats = (RUN / "counts.tsv.categories").read_text().split()
    raster = cats.index("host_raster")
    counts = {}
    for line in (RUN / "counts.tsv").read_text().splitlines():
        words = [int(word) for word in line.split()]
        if len(words) == 1 + 4 * len(cats):
            insns = words[1:1 + len(cats)]
            if insns[raster] == 0:
                counts[words[0]] = sum(insns)
    cycles_per_tick = args.clock * 1e6 / TICKS_PER_SECOND
    print("%-13s %6s %9s %9s %8s %7s" % ("retraces", "used", "M insns", "ms", "CPI", "p90 CPI"))
    last = max(ticks) if ticks else 0
    total_i = total_c = 0
    for start in range(1, last + 1, args.step):
        used = [r for r in range(start, min(start + args.step, last + 1))
                if r in ticks and r in counts and counts[r] > 0 and r not in reads and r - 1 not in reads]
        if not used:
            continue
        insns = sum(counts[r] for r in used)
        cycles = sum(ticks[r] for r in used) * cycles_per_tick
        each = sorted(ticks[r] * cycles_per_tick / counts[r] for r in used)
        total_i += insns
        total_c += cycles
        print("%6d-%-6d %6d %9.2f %9.2f %8.2f %7.2f" % (
            start, min(start + args.step - 1, last), len(used), insns / len(used) / 1e6,
            cycles / len(used) / args.clock / 1e3, cycles / insns, each[int(0.9 * (len(each) - 1))]))
    if total_i:
        print("all: CPI %.2f" % (total_c / total_i))


if __name__ == "__main__":
    sys.exit(main())
