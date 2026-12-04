#!/bin/bash
# The ARM program built with the console's memory low (build_arm.py --low, as a 3DS needs it) plays
# compare.sh's new game under qemu, without counting; its disc reads and frames must be the x86 copy's.
# Uses the x86 run compare.sh left in build/arm-probe/runs/x86 (or makes it). Run in WSL:
#   bash tools/profile/compare_low.sh [FRAMES]
cd "$(dirname "$0")/../.." || exit 1
QEMU=${QEMU_DIR:-$HOME/qemu-plugins/qemu-9.2.0}  # QEMU 9.2 built with --enable-plugins
frames=${1:-17800}
menu="952-957:START,1224-1229:START,1524-1529:START"
pad="$menu,2124-17300/40:A,17500-17700:STICK_UP"
x86=build/arm-probe/runs/x86 low=build/arm-probe/runs/low
[ -f build/arm-probe/empty.raw ] || python3 tools/build/card.py create build/arm-probe/empty.raw > /dev/null
common="SOAL_FRAMES=$frames SOAL_LATE=0 SOAL_TRACE=dvd SOAL_DUMP_FROM=1200 SOAL_DUMP_EVERY=300"
if [ ! -f "$x86/dvd.txt" ] || [ "$frames" != 17800 ]; then
    x86=build/arm-probe/runs/x86-$frames
    rm -rf "$x86" && mkdir -p "$x86/frames"
    cp build/arm-probe/empty.raw "$x86/card.raw"
    env $common SOAL_PAD="$pad" SOAL_CARD="$x86/card.raw" SOAL_DUMP="$x86/frames" \
        build/arm-probe/x86/soal > "$x86/run.log" 2>&1
    grep -o 'DVD: frame [0-9]*: [^ ]*' "$x86/run.log" > "$x86/dvd.txt"
fi
rm -rf "$low" && mkdir -p "$low/frames"
cp build/arm-probe/empty.raw "$low/card.raw"
start=$(date +%s)
env $common SOAL_PAD="$pad" SOAL_CARD="$low/card.raw" SOAL_DUMP="$low/frames" \
    "$QEMU/build/qemu-arm" build/arm-probe/low/soal > "$low/run.log" 2>&1
echo "low: exit $? after $(( $(date +%s) - start )) s"
grep -m3 "FATAL\|loaded" "$low/run.log" | cut -c1-200
grep -o 'DVD: frame [0-9]*: [^ ]*' "$low/run.log" > "$low/dvd.txt"
echo "disc reads: x86 $(wc -l < "$x86/dvd.txt"), low $(wc -l < "$low/dvd.txt"); differing lines: $(diff "$x86/dvd.txt" "$low/dvd.txt" | grep -c '^[<>]')"
same=0 total=0
for f in "$x86"/frames/*.png; do
    n=$(basename "$f")
    total=$((total + 1))
    [ -f "$low/frames/$n" ] || { echo "$n: missing"; continue; }
    if cmp -s "$f" "$low/frames/$n"; then same=$((same + 1)); else
        printf '%s ' "$n"; python3 (the decomp's port tests) frame_diff.py "$f" "$low/frames/$n" --limit 3 | tail -n 1; fi
done
echo "frames identical: $same of $total"
