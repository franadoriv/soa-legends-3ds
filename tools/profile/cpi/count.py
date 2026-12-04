#!/usr/bin/env python3
"""Compile kernels.o once, link it into cpi_linux, and count under QEMU the instructions of every kernel's
run at each working-set size. Writes build/arm-probe/cpi/counts.tsv and plan.h, the table the 3DS
program (cpi_3ds.c) is built with: for each case the iterations to run and the instructions they take.
Run in WSL: python3 tools/profile/cpi/count.py"""
import os
import re
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
OUT = HERE.parents[2] / "build" / "arm-probe" / "cpi"
QEMU = Path(os.environ.get("QEMU_DIR", Path.home() / "qemu-plugins" / "qemu-9.2.0")) / "build"
CLANG = "clang-18"
# The 3DS's CPU (ARM11 MPCore: ARMv6K, VFPv2), ARM state. kernels.o is bare-metal EABI code that calls
# nothing, so the same object links into a Linux program and into a 3DS one.
CPU = ["-mcpu=mpcore", "-mfpu=vfpv2", "-mfloat-abi=hard", "-marm"]
SIZES = (8 << 10, 256 << 10, 4 << 20)  # inside the L1 data cache, inside a New 3DS's L2, in main memory
TARGET = 60_000_000  # instructions a timed run should take
KERNELS = ("be_vertex", "vertex", "matrix", "delay", "chase", "stream", "objects")
ELEMENT = {"be_vertex": 24, "vertex": 24, "matrix": 48, "delay": 2, "chase": 4, "stream": 4, "objects": 32}


def run(cmd):
    result = subprocess.run(cmd, capture_output=True, text=True)
    if result.returncode:
        sys.exit("%s failed:\n%s%s" % (cmd[0], result.stdout, result.stderr))
    return result


def build():
    OUT.mkdir(parents=True, exist_ok=True)
    kernels = OUT / "kernels.o"
    run([CLANG, "--target=arm-none-eabi", *CPU, "-O2", "-ffreestanding", "-Wall", "-c",
         str(HERE / "kernels.c"), "-o", str(kernels)])
    undefined = run(["llvm-nm-18", "-u", str(kernels)]).stdout.split()
    if undefined:
        sys.exit("kernels.o calls outside itself: %s" % " ".join(undefined))
    program = OUT / "cpi_linux"
    run([CLANG, "--target=arm-linux-gnueabihf", *CPU, "-O2", "-Wall", "-fuse-ld=lld", "-static",
         str(HERE / "cpi_linux.c"), str(kernels), "-o", str(program)])
    return program


def count(program, kernel, size, iterations):
    result = run([str(QEMU / "qemu-arm"), "-plugin", str(QEMU / "tests/tcg/plugins/libinsn.so"), "-d", "plugin",
                  str(program), kernel, str(size), str(iterations)])
    totals = re.findall(r"insns: (\d+)", result.stderr)
    if not totals:
        sys.exit("no count from qemu:\n" + result.stderr)
    return int(totals[-1]), result.stdout.split()[-1]


def main():
    program = build()
    rows = []
    print("%-10s %9s %10s %14s %12s" % ("kernel", "bytes", "iterations", "instructions", "per element"))
    for kernel in KERNELS:
        for size in SIZES:
            base, _ = count(program, kernel, size, 0)
            one, _ = count(program, kernel, size, 1)
            iterations = max(1, round(TARGET / (one - base)))
            total, checksum = count(program, kernel, size, iterations)
            insns = total - base
            elements = (size - 48 if kernel in ("be_vertex", "vertex") else size) // ELEMENT[kernel]
            per = insns / iterations / elements
            rows.append((kernel, size, iterations, insns, checksum))
            print("%-10s %9d %10d %14d %12.2f" % (kernel, size, iterations, insns, per))
    with open(OUT / "counts.tsv", "w") as f:
        f.write("kernel\tbytes\titerations\tinstructions\tchecksum\n")
        f.writelines("%s\t%d\t%d\t%d\t%s\n" % row for row in rows)
    with open(OUT / "plan.h", "w") as f:
        f.write("/* Made by count.py: kernel, bytes, iterations, instructions counted under QEMU, checksum. */\n")
        f.writelines('{"%s", %du, %du, %dull, 0x%su},\n' % row for row in rows)
    print("wrote %s and plan.h" % (OUT / "counts.tsv"))


if __name__ == "__main__":
    main()
