#!/bin/bash
# Log the CPU state at every instruction inside the given ranges (qemu's own -dfilter syntax,
# e.g. 0x305a8c+0x178) during the first FRAMES retraces: build/arm-probe/runs/trace.log
#   bash tools/profile/trace.sh FRAMES RANGES
cd "$(dirname "$0")/../.." || exit 1
QEMU=${QEMU_DIR:-$HOME/qemu-plugins/qemu-9.2.0}  # QEMU 9.2 built with --enable-plugins
mkdir -p build/arm-probe/runs
[ -f build/arm-probe/empty.raw ] || python3 tools/build/card.py create build/arm-probe/empty.raw > /dev/null
SOAL_CARD=build/arm-probe/empty.raw SOAL_FRAMES=$1 "$QEMU/build/qemu-arm" \
    -one-insn-per-tb -d nochain,cpu -dfilter "$2" -D build/arm-probe/runs/trace.log \
    build/arm-probe/port/soal > build/arm-probe/runs/trace.out 2>&1
echo "exit $?; $(grep -c '^R00' build/arm-probe/runs/trace.log) instructions logged"
