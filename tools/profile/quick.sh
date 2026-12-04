#!/bin/bash
# Build count.so and count the first FRAMES retraces of the attract mode; check that the instructions
# charged to callers add up to those executed in transparent code.
#   bash tools/profile/quick.sh [FRAMES]
cd "$(dirname "$0")/../.." || exit 1
QEMU=${QEMU_DIR:-$HOME/qemu-plugins/qemu-9.2.0}  # QEMU 9.2 built with --enable-plugins
frames=${1:-1200}
gcc -O2 -shared -fPIC -Wall -I "$QEMU/include/qemu" $(pkg-config --cflags glib-2.0) \
    -o build/arm-probe/count.so tools/profile/count.c || exit 1
run=build/arm-probe/runs/quick
rm -rf "$run" && mkdir -p "$run"
[ -f build/arm-probe/empty.raw ] || python3 tools/build/card.py create build/arm-probe/empty.raw > /dev/null
cp build/arm-probe/empty.raw "$run/card.raw"
marker=$(awk '$4 == "port_debug_frame" { print $1 }' build/arm-probe/port/funcs.txt)
start=$(date +%s)
env SOAL_FRAMES=$frames SOAL_LATE=0 SOAL_CARD="$run/card.raw" \
    "$QEMU/build/qemu-arm" \
    -plugin "build/arm-probe/count.so,funcs=build/arm-probe/port/funcs.txt,marker=$marker,out=$run/counts.tsv,windows=800-1000" \
    build/arm-probe/port/soal > "$run/run.log" 2>&1
echo "exit $? after $(( $(date +%s) - start )) s; $(wc -l < "$run/counts.tsv") retraces"
python3 - "$run" <<'EOF'
import sys
from pathlib import Path
run = Path(sys.argv[1])
cats = (run / "counts.tsv.categories").read_text().split()
n = len(cats)
cols = [[0] * n for _ in range(4)]
for line in (run / "counts.tsv").read_text().splitlines():
    w = [int(x) for x in line.split()]
    if len(w) != 1 + 4 * n:
        print("bad line length", len(w)); break
    for k in range(4):
        for c in range(n):
            cols[k][c] += w[1 + k * n + c]
transparent = sum(cols[0][c] for c in range(n) if cats[c] in ("libc", "libgcc", "host_ppc", "other"))
print("transparent insns %d, owned %d" % (transparent, sum(cols[2])))
for c in sorted(range(n), key=lambda c: -cols[0][c])[:14]:
    print("%-16s insns %12d owned %12d rev %10d" % (cats[c], cols[0][c], cols[2][c], cols[3][c]))
EOF
sort -t$'\t' -k3,3nr "$run/counts.tsv.800-1000" | head -n 12
