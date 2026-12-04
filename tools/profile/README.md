# ARM probe

Measures what a frame of the PC port costs on a 32-bit ARM11 (ARMv6K, VFPv2: the 3DS's CPU). The port's
headless Linux program is built for ARM from the same sources, unchanged; it runs under QEMU's user-mode
emulator, where a plugin counts the instructions every function executes, retrace by retrace. An x86 copy
built beside it runs the same input natively, and the two must read the same files from the disc and dump
the same frames. The method, the figures and their limits are in docs/port.md, "On a 32-bit ARM11".

Everything runs in WSL (Ubuntu 24.04) and writes into `build/arm-probe/`; nothing here changes the port's
own build.

## Needs
- QEMU 9.2.0 built with `--enable-plugins --target-list=arm-linux-user`. The scripts look for it in
  `~/qemu-plugins/qemu-9.2.0`; set `QEMU_DIR` for another folder. Its build needs `libglib2.0-dev`,
  `ninja-build`, `pkg-config`, `flex` and `bison`.
- `clang-18`, `lld-18`, `llvm-18`, and `gcc-arm-linux-gnueabihf` (for the armhf C library).
- The disc's files where the port reads them (`build/disc-extract/files`, or `SOAL_DISC`), as for the port's
  own tests.

## Run
```
bash tools/profile/build.sh       # the plugin, the ARM program, its function table, the x86 copy
bash tools/profile/quick.sh       # 1,200 retraces of the attract mode: a check of the counting
bash tools/profile/compare.sh     # a new game to the first room on both (about 15 minutes)
bash tools/profile/report.sh      # the figures by scene and the windows' heaviest functions
python3 tools/profile/estimate.py newgame 11400-11600 16000-16400
```
`compare.sh` ends with the disc reads of both programs (the number of lines that differ must be 0) and a
comparison of every dumped frame. `quick.sh` prints the instructions run in transparent code and those
charged to callers: the two must be equal.

## Cycles per instruction on a 3DS (`cpi/`)
The counts above become time only through an assumed number of cycles per instruction. `cpi/` measures it
on a console: `kernels.c` holds small kernels like the heavy work of a frame (a vertex as the port
transforms it and as a native build would, matrix products, a delay line, loads through pointers, reads
in order, objects updated with branches), on data they make themselves. clang compiles it once into
`kernels.o`, which calls nothing, and the same object is linked into a Linux program that QEMU counts and
into a 3DS program that times it, so both run the same machine code.
```
python3 tools/profile/cpi/count.py                        # WSL: instructions of every case, plan.h
python tools/profile/cpi/build_3ds.py --send CONSOLE_IP   # Windows, Docker: build, send to 3dslink
python tools/profile/cpi/fetch.py CONSOLE_IP              # read the results once they are done
```
The console must be on the same network, with the Homebrew Launcher waiting for 3dslink (Y). The program
runs every case at the normal clock and, on a New 3DS, at the fast one with the L2 cache, then serves its
results on TCP port 5000; the PC connects to it. `build_3ds.py` needs devkitPro's `devkitpro/devkitarm`
image.

## Files
| File | What |
|---|---|
| `count.c` | the QEMU plugin: instructions, pointer accesses, byte swaps and calls per function; library code charged to its caller |
| `build_arm.py` | runs `tools/build/build.py` with its output in `build/arm-probe/port` (or `x86` with `--x86`) and `clang_arm.py` as the compiler; patches two host sources for ARM |
| `clang_arm.py` | compiles the i386 IR the port's build makes for ARM, keeping the i386 layout of 64-bit integers in structures; links statically, with a map |
| `funcs.py` | the function table the plugin reads (`port/funcs.txt`), each function with a category from the object it came from |
| `build.sh`, `quick.sh`, `compare.sh`, `run.sh` | build; a short check; the measured run; a run with any input (`run.sh NAME FRAMES PAD [WINDOWS]`) |
| `analyze.py`, `window.py`, `estimate.py`, `report.sh` | the figures by retrace range, the heaviest functions of a window, the estimate for a native build |
| `where.sh`, `trace.sh`, `calls.py` | for a fault of the ARM program: the function at an address, a CPU trace of address ranges, the arguments and results of calls in that trace |
