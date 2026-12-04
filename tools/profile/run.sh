#!/bin/bash
# Run the ARM program under qemu-arm with count.so. Run in WSL.
#   bash tools/profile/run.sh NAME FRAMES PAD [WINDOWS]
# Output in build/arm-probe/runs/NAME: counts.tsv (one line per retrace), its .categories, a window's
# per-function table counts.tsv.A-B, and the program's log.
cd "$(dirname "$0")/../.." || exit 1
QEMU=${QEMU_DIR:-$HOME/qemu-plugins/qemu-9.2.0}  # QEMU 9.2 built with --enable-plugins
name=$1 frames=$2 pad=$3 windows=${4:-}
out=build/arm-probe/runs/$name
mkdir -p "$out"
[ -f build/arm-probe/empty.raw ] || python3 tools/build/card.py create build/arm-probe/empty.raw > /dev/null
cp build/arm-probe/empty.raw "$out/card.raw"
marker=$(awk '$4 == "port_debug_frame" { print $1 }' build/arm-probe/port/funcs.txt)
plugin="build/arm-probe/count.so,funcs=build/arm-probe/port/funcs.txt,marker=$marker,out=$out/counts.tsv"
[ -n "$windows" ] && plugin="$plugin,windows=$windows"
start=$(date +%s)
SOAL_CARD="$out/card.raw" SOAL_FRAMES=$frames SOAL_PAD="$pad" SOAL_LATE=0 SOAL_TRACE=dvd \
    "$QEMU/build/qemu-arm" -plugin "$plugin" build/arm-probe/port/soal > "$out/run.log" 2>&1
status=$?
echo "exit $status after $(( $(date +%s) - start )) s; $(wc -l < "$out/counts.tsv") retraces counted"
tail -n 3 "$out/run.log" | cut -c1-200
