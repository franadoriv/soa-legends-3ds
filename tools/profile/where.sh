#!/bin/bash
# Name the function at an address of the ARM program and show its code around it.
#   bash tools/profile/where.sh HEXADDRESS [LINES]
cd "$(dirname "$0")/../.." || exit 1
a=$((16#${1#0x}))
awk -v a="$a" '{ s = strtonum("0x" $1); e = strtonum("0x" $2); if (a >= s && a < e) print }' build/arm-probe/port/funcs.txt
llvm-objdump-18 -d --no-show-raw-insn --start-address=$((a - ${3:-40})) --stop-address=$((a + 16)) \
    build/arm-probe/port/soal | tail -n +7
