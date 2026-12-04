#!/usr/bin/env python3
"""Read a qemu `-d cpu` log (one instruction per block) and print r0-r3 and lr at each entry of the
given addresses, and r0 where the function returns (pc = the entry's lr).
    python3 tools/profile/calls.py LOG HEX[=name] ..."""
import re
import sys

entries = {}
for arg in sys.argv[2:]:
    address, _, name = arg.partition("=")
    entries[int(address, 16)] = name or address
state, pending = {}, []
for line in open(sys.argv[1], errors="replace"):
    for reg, value in re.findall(r"R(\d\d)=([0-9a-f]{8})", line):
        state[int(reg)] = int(value, 16)
    if line.startswith("R12") and 15 in state:
        pc = state[15]
        for entry in list(pending):
            if pc == entry[1]:
                print("    %s returned %08x" % (entry[0], state[0]))
                pending.remove(entry)
        if pc in entries:
            print("%s(%08x, %08x, %08x, %08x) lr=%08x" % (entries[pc], state[0], state[1], state[2], state[3], state[14]))
            pending.append((entries[pc], state[14]))
