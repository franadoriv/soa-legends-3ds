#!/usr/bin/env python3
"""Build the 3DS program that times the kernels (cpi_3ds.c) with devkitPro's devkitARM container, and
optionally send it to the console's Homebrew Launcher, which must be waiting for 3dslink (Y).
kernels.o and plan.h come from count.py (WSL), which this runs first when they are missing.

    python tools/profile/cpi/build_3ds.py [--send CONSOLE_IP]"""
import argparse
import os
import shlex
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
OUT = "build/arm-probe/cpi"  # relative to ROOT, the same inside the container
# devkitPro's own image, tag 20260610, pinned by digest
IMAGE = os.environ.get("DEVKITARM_IMAGE", "devkitpro/devkitarm@sha256:"
                       "116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5")
ARCH = "-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft"  # devkitPro's 3ds_rules
STEPS = f"""set -e
export PATH=$DEVKITARM/bin:$DEVKITPRO/tools/bin:$PATH
ctru=$DEVKITPRO/libctru
arm-none-eabi-gcc {ARCH} -O2 -Wall -D__3DS__ -I$ctru/include -Itools/profile/cpi -I{OUT} \\
    -c tools/profile/cpi/cpi_3ds.c -o {OUT}/cpi_3ds.o
arm-none-eabi-gcc -specs=3dsx.specs {ARCH} {OUT}/cpi_3ds.o {OUT}/kernels.o -L$ctru/lib -lctru -lm \\
    -o {OUT}/cpi.elf
3dsxtool {OUT}/cpi.elf {OUT}/cpi.3dsx
ls -l {OUT}/cpi.3dsx
"""


def counted():
    if (ROOT / OUT / "kernels.o").exists() and (ROOT / OUT / "plan.h").exists():
        return
    command = "python3 tools/profile/cpi/count.py"
    if os.name == "nt":
        linux_root = "/mnt/%s/%s" % (ROOT.drive[0].lower(), "/".join(ROOT.parts[1:]))
        subprocess.run(["wsl", "-d", "Ubuntu-24.04", "--", "bash", "-lc",
                        "cd %s && %s" % (shlex.quote(linux_root), command)], check=True)
    else:
        subprocess.run(command.split(), cwd=ROOT, check=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--send", metavar="CONSOLE_IP", help="send cpi.3dsx with 3dslink to this console")
    args = parser.parse_args()
    if not shutil.which("docker"):
        sys.exit("Docker is required for devkitARM")
    counted()
    steps = STEPS
    if args.send:
        steps += f"$DEVKITPRO/tools/bin/3dslink -a {shlex.quote(args.send)} {OUT}/cpi.3dsx\n"
    subprocess.run(["docker", "run", "--rm", "--mount", f"type=bind,source={ROOT},target=/work", "-w", "/work",
                    "--entrypoint", "/bin/sh", IMAGE, "-c", steps], cwd=ROOT, check=True)


if __name__ == "__main__":
    main()
