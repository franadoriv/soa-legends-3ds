#!/usr/bin/env python3
"""What the game's own work over a window of count.so would cost a native ARM11 build. [I]

The game's own work (analyze.py's GAME_SIDE groups, with the library code it calls) is split into
Ninja's vertex transform on the CPU (port/guest/ninja_asm.c, where every float goes through memcpy, a
byte swap and a software fused multiply-add) and the rest. The vertex count is ninja_position's calls
over three (one call per coordinate). Two estimates:

  GPU:  the rest without its byte swaps; the vertices transformed by the GPU's vertex shader;
  CPU:  the rest as measured; each vertex VERTEX_INSNS instructions on VFP, each call of a transform
        routine (ninja_load_matrix's calls) CALL_INSNS more.

    python3 tools/profile/estimate.py RUN FROM-TO [FROM-TO ...]
"""
import sys

from analyze import CLOCKS, CPI, FRAME_MS, GAME_SIDE, RUNS, TRANSPARENT, group_of

VERTEX = {"ninja_store_ps_float", "fn_802A21C4", "ninja_transform_pairs", "fn_802A5A58",
          "ninja_transform_words", "fn_802A5AD0", "fn_802A5B48", "fn_802A5D20", "fn_802A5F2C",
          "ninja_load_matrix", "ninja_load_float", "ninja_position", "ninja_load_word", "ninja_normal",
          "ninja_store_word"}
# Six loads, 18 multiplies and adds for the position and 9 for the normal, six stores, the loop:
# about 45 on VFP; rounded up for the skinned path's weights and the stalls of a single-issue core.
VERTEX_INSNS = 60
# A call of a transform routine: the call, loading the 3x4 matrix, the loop's setup.
CALL_INSNS = 40


def load(run, span):
    rows = []
    for line in (RUNS / run / ("counts.tsv.%s" % span)).read_text().splitlines()[1:]:
        insns, ptrmem, owned, rev, calls, cat, name = line.split("\t")
        rows.append((int(insns), int(owned), int(rev), int(calls), cat, name))
    return rows


def ms_cells(insns):
    return "; ".join("%s %s" % (name, "/".join("%.0f" % (insns * cpi / clock * 1e3) for cpi in CPI))
                     for name, clock in CLOCKS.items())


def main():
    run = sys.argv[1]
    print("millions of ARM instructions per game frame; ms at CPI %s (a frame is %.1f ms)"
          % ("/".join("%.1f" % c for c in CPI), FRAME_MS))
    for span in sys.argv[2:]:
        first, last = (int(x) for x in span.split("-"))
        frames = (last - first) / 2
        rows = load(run, span)
        side = [r for r in rows if r[4] not in TRANSPARENT and group_of(r[4]) in GAME_SIDE]
        everything = sum(r[0] + r[1] for r in rows if r[4] not in TRANSPARENT) / frames
        own_work = sum(r[0] + r[1] for r in side) / frames
        vertex = sum(r[0] + r[1] for r in side if r[5] in VERTEX) / frames
        rest = [r for r in side if r[5] not in VERTEX]
        rest_insns = sum(r[0] + r[1] for r in rest) / frames
        rest_library = sum(r[1] for r in rest) / frames
        rest_swaps = sum(r[2] for r in rest) / frames
        vertices = sum(r[3] for r in side if r[5] == "ninja_position") / 3 / frames
        transforms = sum(r[3] for r in side if r[5] == "ninja_load_matrix") / frames
        gpu = rest_insns - rest_swaps
        cpu = rest_insns + vertices * VERTEX_INSNS + transforms * CALL_INSNS
        print("\n== window %s (%d game frames)" % (span, frames))
        print("   as the port runs            %6.2f   %s" % (everything / 1e6, ms_cells(everything)))
        print("   the game's own work         %6.2f   %s" % (own_work / 1e6, ms_cells(own_work)))
        print("     Ninja's vertex transform  %6.2f   (%.0f vertices in %.0f calls, %.0f instructions a vertex)"
              % (vertex / 1e6, vertices, transforms, vertex / vertices if vertices else 0))
        print("     the rest                  %6.2f   (library calls %.2f, byte swaps %.2f)"
              % (rest_insns / 1e6, rest_library / 1e6, rest_swaps / 1e6))
        print("   native, vertices on GPU     %6.2f   %s" % (gpu / 1e6, ms_cells(gpu)))
        print("   native, vertices on CPU     %6.2f   %s" % (cpu / 1e6, ms_cells(cpu)))
        top = sorted(rest, key=lambda r: -(r[0] + r[1]))[:8]
        print("   the rest's largest: " + ", ".join("%s %.2f" % (r[5], (r[0] + r[1]) / frames / 1e6) for r in top))


if __name__ == "__main__":
    main()
