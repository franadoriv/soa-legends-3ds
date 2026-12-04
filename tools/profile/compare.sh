#!/bin/bash
# A new game to the first room ((the decomp's port tests) newgame.sh's input, without the save) on the x86
# copy, natively, and on the ARM program under qemu with count.so; frames dumped every 300 retraces.
# Run in WSL: bash tools/profile/compare.sh
cd "$(dirname "$0")/../.." || exit 1
QEMU=${QEMU_DIR:-$HOME/qemu-plugins/qemu-9.2.0}  # QEMU 9.2 built with --enable-plugins
frames=17800
menu="952-957:START,1224-1229:START,1524-1529:START"
pad="$menu,2124-17300/40:A,17500-17700:STICK_UP"
windows="1300-1500:4000-4400:11400-11600:12600-13400:16000-16400:17400-17800"
x86=build/arm-probe/runs/x86 arm=build/arm-probe/runs/newgame
rm -rf "$x86" "$arm" && mkdir -p "$x86/frames" "$arm/frames"
[ -f build/arm-probe/empty.raw ] || python3 tools/build/card.py create build/arm-probe/empty.raw > /dev/null
cp build/arm-probe/empty.raw "$x86/card.raw"
cp build/arm-probe/empty.raw "$arm/card.raw"
common="SOAL_FRAMES=$frames SOAL_LATE=0 SOAL_TRACE=dvd SOAL_DUMP_FROM=1200 SOAL_DUMP_EVERY=300"
start=$(date +%s)
env $common SOAL_PAD="$pad" SOAL_CARD="$x86/card.raw" SOAL_DUMP="$x86/frames" \
    build/arm-probe/x86/soal > "$x86/run.log" 2>&1 &
marker=$(awk '$4 == "port_debug_frame" { print $1 }' build/arm-probe/port/funcs.txt)
plugin="build/arm-probe/count.so,funcs=build/arm-probe/port/funcs.txt,marker=$marker,out=$arm/counts.tsv,windows=$windows"
env $common SOAL_PAD="$pad" SOAL_CARD="$arm/card.raw" SOAL_DUMP="$arm/frames" \
    "$QEMU/build/qemu-arm" -plugin "$plugin" build/arm-probe/port/soal > "$arm/run.log" 2>&1
echo "arm: exit $? after $(( $(date +%s) - start )) s; $(wc -l < "$arm/counts.tsv") retraces counted"
wait
echo "x86: $(tail -n 1 "$x86/run.log")"
grep -o 'DVD: frame [0-9]*: [^ ]*' "$x86/run.log" > "$x86/dvd.txt"
grep -o 'DVD: frame [0-9]*: [^ ]*' "$arm/run.log" > "$arm/dvd.txt"
echo "disc reads: x86 $(wc -l < "$x86/dvd.txt"), arm $(wc -l < "$arm/dvd.txt"); differing lines: $(diff "$x86/dvd.txt" "$arm/dvd.txt" | grep -c '^[<>]')"
for f in "$x86"/frames/*.png; do
    n=$(basename "$f")
    [ -f "$arm/frames/$n" ] || { echo "$n: missing on arm"; continue; }
    printf '%s ' "$n"; python3 (the decomp's port tests) frame_diff.py "$f" "$arm/frames/$n" --limit 3 | tail -n 1
done
