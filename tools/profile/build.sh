#!/bin/bash
# Build the counting plugin, the ARM program, its function table, and the x86 copy compare.sh runs
# beside it. Run in WSL.
cd "$(dirname "$0")/../.." || exit 1
QEMU=${QEMU_DIR:-$HOME/qemu-plugins/qemu-9.2.0}  # QEMU 9.2 built with --enable-plugins
mkdir -p build/arm-probe
gcc -O2 -shared -fPIC -Wall -I "$QEMU/include/qemu" $(pkg-config --cflags glib-2.0) \
    tools/profile/count.c -o build/arm-probe/count.so || exit 1
echo "plugin built"
chmod +x tools/build/clang_arm.py
time python3 tools/build/build_arm.py || exit 1
python3 tools/profile/funcs.py || exit 1
time python3 tools/build/build_arm.py --x86
