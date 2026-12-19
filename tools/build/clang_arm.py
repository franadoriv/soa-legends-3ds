#!/usr/bin/env python3
"""clang for the ARM probe (BECC_CLANG). LLVM IR stays i386, as becc's rewrite expects and as the
x86 build makes it; objects and the link are 32-bit ARM for an ARM11 MPCore (the 3DS's CPU: ARMv6K,
VFPv2, ARM state). The i386 IR has its x86 target attributes and data layout removed before ARM code
generation, and ARM's layout then applies. The two differ in one way that matters: i386 aligns a 64-bit
integer to 4 bytes, ARM to 8. With -malign-double clang already pads every double to 8 in the IR, but
not a long long, so a structure with an i64 at a multiple of 4 would grow on ARM while the constants
the front end computed (sizes, offsets) keep the i386 layout. Inside structure types and the constants
of globals, an i64 becomes { i32, i32 }: the same 8 bytes, aligned to 4."""
import os
import re
import subprocess
import sys
from pathlib import Path

CLANG = "clang-18"
OUT = Path(__file__).resolve().parents[2] / "build" / "arm-probe"  # everything made here
# -munaligned-access: clang takes bare-metal ARMv6 (and Linux before ARMv7) as strict-alignment, so every word host
# code reads through memcpy from the game's memory (big-endian values) was four byte loads and three ORs. An ARM11
# loads unaligned words when the system allows it, as the 3DS's does (devkitARM's gcc, which built libctru and newlib,
# assumes it for ARMv6K; sys_3ds.c checks it at start) and Linux under QEMU.
ARM = ["--target=arm-linux-gnueabihf", "-mcpu=mpcore", "-mfpu=vfpv2", "-mfloat-abi=hard", "-marm",
       "-munaligned-access",
       "-fsigned-char"]  # x86's char, which the host code was written against
PAIR = "{ i32, i32 }"
I64_VALUE = re.compile(r"\bi64 (-?\d+|undef|poison|zeroinitializer)\b")
I64 = re.compile(r"\bi64\b")
SCALAR_GLOBAL = re.compile(r"^@\S+ = [^=]*?\b(?:global|constant) i64 ")


def signed32(value):
    return value - (1 << 32) if value >= 1 << 31 else value


def pair_value(match):
    value = match.group(1)
    if not value[0].isdigit() and value[0] != "-":
        return "%s %s" % (PAIR, value)
    value = int(value) & ((1 << 64) - 1)
    return "%s { i32 %d, i32 %d }" % (PAIR, signed32(value & 0xFFFFFFFF), signed32(value >> 32))


def i386_layout(text):
    """Keep i386's 4-byte alignment of i64 inside aggregates (see the header)."""
    lines = text.split("\n")
    for index, line in enumerate(lines):
        if "i64" not in line:
            continue
        if re.match(r"%\S+ = type ", line):
            lines[index] = I64.sub(PAIR, line)
        elif line.startswith("@") and not SCALAR_GLOBAL.match(line) and re.search(r"\b(?:global|constant)\b", line):
            lines[index] = I64.sub(PAIR, I64_VALUE.sub(pair_value, line))
    return "\n".join(lines)
X86_ONLY = {"-msse2", "-mfpmath=sse", "-malign-double"}
FOLDER = os.environ.get("ARM_PROBE_FOLDER", "port")  # build_arm.py's output folder
PATCHED = {"port/host/" + name: OUT / "patched" / FOLDER / name for name in ("sys_posix.c", "varargs.c")}
# build_arm.py --3ds: a New 3DS. Bare-metal ARM with devkitARM's C library (newlib) and libctru, from the
# toolchain unpacked from devkitPro's container (tools/3ds/README.md); the link is devkitARM's, as a 3dsx wants.
N3DS = os.environ.get("ARM_PROBE_3DS") == "1"
DEVKITPRO = Path(os.environ.get("DEVKITPRO_DIR", Path.home() / "devkitpro-20260610"))
if N3DS:
    ARM = ["--target=arm-none-eabi", *ARM[1:], "-Wno-unused-command-line-argument"]
    HOST_3DS = ["-D__3DS__", "--sysroot=%s" % (DEVKITPRO / "devkitARM" / "arm-none-eabi"),
                "-isystem", str(DEVKITPRO / "libctru" / "include")]
    PATCHED.update({"port/host/" + name: OUT / "patched" / FOLDER / name for name in ("main.c", "vi.c", "live.c", "gfx_gl.c")})
GCC_3DS = ["-specs=3dsx.specs", "-march=armv6k", "-mtune=mpcore", "-mfloat-abi=hard", "-mtp=soft"]


def link_3ds(args):
    """devkitARM's gcc links the objects with newlib and libctru into an ELF that 3dsxtool converts."""
    args = [arg for arg in args if arg not in ("-no-pie", "-fno-pic", "-lm")]
    output = Path(args[args.index("-o") + 1])
    command = [str(DEVKITPRO / "devkitARM" / "bin" / "arm-none-eabi-gcc"), *GCC_3DS, *args,
               "-L", str(DEVKITPRO / "libctru" / "lib"), "-lcitro3d", "-lctru", "-lm", "-Wl,--allow-multiple-definition",
               "-Wl,--no-enum-size-warning", "-Wl,--no-wchar-size-warning", "-Wl,-Map=%s" % output.with_suffix(".map")]
    return subprocess.call(command)


# BECC_EXTRA_SWAPS (a measuring aid, build_arm.py --swaps3 / --split): the game's code (becc's IR)
# optimized as usual, then every byte swap left in it (llvm.bswap of 16 and 32 bits) followed by two more
# that undo and redo it ("rev"), as inline assembly the compiler cannot fold away, and compiled without
# optimizing again. "split" takes the same two steps with nothing added (the control). The values stay the
# same; the swaps' instructions are there three times. The time that adds, halved, is what the swaps
# themselves cost in the normal build (not the loads and stores around them). "vmov" (--vmov3) instead
# sends each float that a swap gives or takes (a bitcast between i32 and float next to it) from the VFP to
# the core and back once more: two transfers more where the normal build has one, or none when the float
# stayed in the core's registers.
EXTRA_SWAPS = os.environ.get("BECC_EXTRA_SWAPS", "")
BSWAP = re.compile(r"^(\s*)%([-a-zA-Z$._0-9]+) = (.*call (i16|i32) @llvm\.bswap\.i(?:16|32)\((?:i16|i32) %?([-a-zA-Z$._0-9]+)\).*)$")
TWICE = {"i32": "rev $0, $0\\0A\\09rev $0, $0", "i16": "rev16 $0, $0\\0A\\09rev16 $0, $0"}
TO_FLOAT = re.compile(r"^(\s*)%([-a-zA-Z$._0-9]+) = bitcast i32 %([-a-zA-Z$._0-9]+) to float\s*$")
FROM_FLOAT = re.compile(r"^(\s*)%([-a-zA-Z$._0-9]+) = bitcast float (%?[-a-zA-Z$._0-9]+) to i32\s*$")
ROUND_TRIP = 'call float asm "vmov r12, $0\\0A\\09vmov $0, r12", "=t,0,~{r12}"(float %s)'


def extra_swaps(text, mode):
    """The optimized IR with each swap, or each float a swap gives or takes, three times (see EXTRA_SWAPS);
    the counts of what was met."""
    out, counts = [], {"i16": 0, "i32": 0, "other": len(re.findall(r"@llvm\.bswap\.(?:i64|v)", text))}
    swapped, floats = set(), {}  # in the function being read: swaps' results; bitcasts of floats, by line
    for line in text.split("\n"):
        if line.startswith("define "):
            swapped, floats = set(), {}
        match = BSWAP.match(line)
        if match and "declare" not in line:
            indent, name, call, kind, operand = match.groups()
            if mode == "rev":
                counts[kind] += 1
                out.append("%s%%bswap.%s = %s" % (indent, name, call))
                out.append('%s%%%s = call %s asm "%s", "=r,0"(%s %%bswap.%s)' % (
                    indent, name, kind, TWICE[kind], kind, name))
                continue
            if mode == "vmov":
                swapped.add(name)
                if kind == "i32" and operand in floats:  # a float to be stored swapped: through the core again
                    at, (cast_indent, cast_name, value) = floats.pop(operand)
                    out[at] = "%s%%vmov.%s = %s\n%s%%%s = bitcast float %%vmov.%s to i32" % (
                        cast_indent, cast_name, ROUND_TRIP % value, cast_indent, cast_name, cast_name)
                    counts["i32"] += 1
        if mode == "vmov":
            match = TO_FLOAT.match(line)
            if match and match.group(3) in swapped:  # a float loaded swapped
                indent, name, source = match.groups()
                out.append("%s%%vmov.%s = bitcast i32 %%%s to float" % (indent, name, source))
                out.append("%s%%%s = %s" % (indent, name, ROUND_TRIP % ("%vmov." + name)))
                counts["i16"] += 1
                continue
            match = FROM_FLOAT.match(line)
            if match:
                floats[match.group(2)] = (len(out), match.groups())
        out.append(line)
    return "\n".join(out), counts


X86_ATTRIBUTES = re.compile(r' "(?:target-cpu|target-features|tune-cpu)"="[^"]*"')
TARGET_LINES = re.compile(r"^target (?:datalayout|triple) = .*$", re.M)


def main(argv):
    if "-emit-llvm" in argv:  # IR, for becc and for the signature tables: the x86 build's own
        return subprocess.call([CLANG, *argv])
    args, temporary = [], []
    for arg in argv:
        if arg.startswith("--target=") or arg in X86_ONLY:
            continue
        if arg.endswith(".be.ll"):
            text = Path(arg).read_text(encoding="utf-8")
            text = i386_layout(X86_ATTRIBUTES.sub("", TARGET_LINES.sub("", text)))
            arg = arg[:-len(".be.ll")] + ".arm.ll"
            Path(arg).write_text(text, encoding="utf-8")
            temporary.append(Path(arg))
        else:
            for key, path in PATCHED.items():
                if arg.replace("\\", "/").endswith(key):
                    arg = str(path)
            if N3DS and arg.endswith(".c"):
                # libctru's, citro3d's and newlib's own objects were compiled with variable-size enums
                args += HOST_3DS + (["-fshort-enums"] if "/port/3ds/" in arg.replace("\\", "/") else [])
        args.append(arg)
    if "-c" not in args and "-S" not in args and N3DS:
        status = link_3ds(args)
        for path in temporary:
            path.unlink(missing_ok=True)
        return status
    if "-c" not in args and "-S" not in args:  # the link
        # Static, so that the C library's code is in the map too. The port defines __fabs
        # (port/host/ppc.c), as glibc's static libm does: the port's, which comes first, is used.
        args += ["-fuse-ld=lld", "-static", "-Wl,--allow-multiple-definition",
                 "-Wl,-Map=" + str(OUT / os.environ.get("ARM_PROBE_FOLDER", "port") / "soal.map")]
    if EXTRA_SWAPS and "-c" in args and any(str(path) in args for path in temporary):
        output = args[args.index("-o") + 1]
        source = next(str(path) for path in temporary if str(path) in args)
        optimized = output + ".opt.ll"
        first = [optimized if arg == output else arg for arg in args if arg != "-c"] + ["-S", "-emit-llvm"]
        status = subprocess.call([CLANG, *ARM, *first])
        if status == 0:
            text, counts = extra_swaps(Path(optimized).read_text(encoding="utf-8"), EXTRA_SWAPS)
            Path(optimized).write_text(text, encoding="utf-8")
            second = [optimized if arg == source else arg for arg in args] + ["-Xclang", "-disable-llvm-passes"]
            status = subprocess.call([CLANG, *ARM, *second])
            with open(OUT / FOLDER / "extra_swaps.txt", "a", encoding="utf-8") as listing:
                listing.write("%s %d %d %d\n" % (Path(output).name, counts["i16"], counts["i32"], counts["other"]))
        Path(optimized).unlink(missing_ok=True)
        for path in temporary:
            path.unlink(missing_ok=True)
        return status
    status = subprocess.call([CLANG, *ARM, *args])
    for path in temporary:
        path.unlink(missing_ok=True)
    return status


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
