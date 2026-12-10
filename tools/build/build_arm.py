#!/usr/bin/env python3
"""Build the PC port's headless Linux program for 32-bit ARM (ARM11 MPCore), into build/arm-probe/port,
with tools/build/build.py unchanged: its output folder is redirected and its compiler is clang_arm.py.
Run in WSL from anywhere:  python3 tools/build/build_arm.py [--jobs N]"""
import importlib.util
import os
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build" / "arm-probe"  # everything made here
# --x86: the same program for x86, from the same sources, into build/arm-probe/x86 (for comparison).
X86 = "--x86" in sys.argv
if X86:
    sys.argv.remove("--x86")
else:
    os.environ["BECC_CLANG"] = str(HERE / "clang_arm.py")
# --low: the console's memory low, as a 3DS needs it (PORT_LOW_MEMORY), into build/arm-probe/low.
# --3ds: the program for a New 3DS (devkitARM's C library and libctru), with the memory low, into
# build/arm-probe/3ds: port/3ds/sys_3ds.c replaces port/host/sys_posix.c (tools/3ds/README.md).
N3DS = "--3ds" in sys.argv
if N3DS:
    sys.argv.remove("--3ds")
    os.environ["ARM_PROBE_3DS"] = "1"
    # The game's code at -O2 on the console (becc's own default is -O1, as the PC builds keep it).
    os.environ.setdefault("BECC_OPT", "-O2")
LOW = "--low" in sys.argv or N3DS
if "--low" in sys.argv:
    sys.argv.remove("--low")
if LOW:
    os.environ["PORT_LOW_MEMORY"] = "1"
# --fz: with the VFP's flush-to-zero and default-NaN modes on from the start, as on a 3DS (fz.c); into a
# folder of its own, "-fz" after the other's name.
FZ = "--fz" in sys.argv
if FZ:
    sys.argv.remove("--fz")
# --swaps3 / --vmov3 / --split: a measuring aid (clang_arm.py, BECC_EXTRA_SWAPS), into a folder of its own.
EXTRAS = {"--swaps3": "rev", "--vmov3": "vmov", "--split": "split"}
EXTRA = next((mode for flag, mode in EXTRAS.items() if flag in sys.argv), "")
for flag in EXTRAS:
    if flag in sys.argv:
        sys.argv.remove(flag)
if EXTRA:
    os.environ["BECC_EXTRA_SWAPS"] = EXTRA
FOLDER = ("x86" if X86 else "3ds" if N3DS else "low" if LOW else "port") + ("-fz" if FZ else "") + \
    {"rev": "-swaps3", "vmov": "-vmov3", "split": "-split", "": ""}[EXTRA]
os.environ["ARM_PROBE_FOLDER"] = FOLDER  # for clang_arm.py's map
os.environ["BECC_TARGET"] = "i386-linux-gnu"

# Two host sources say x86 or the x86 va_list; their ARM copies.
patched = OUT / "patched" / FOLDER
patched.mkdir(parents=True, exist_ok=True)


def put(name, text):
    """A patched copy, written only when it changes. build.py compares an object's time with its
    source's in port/host, which does not change, so the object of a changed copy is removed."""
    path = patched / name
    if path.is_file() and path.read_text(encoding="utf-8") == text:
        return
    path.write_text(text, encoding="utf-8")
    (OUT / FOLDER / "obj" / "host" / (path.stem + ".o")).unlink(missing_ok=True)


text = (ROOT / "port/host/sys_posix.c").read_text(encoding="utf-8")
old = "uc->uc_mcontext.gregs[REG_EIP]"
assert old in text
text = text.replace(old, "uc->uc_mcontext.arm_pc")
# backtrace() finds nothing in a static program: print lr and walk the frame pointers (clang's ARM
# frames: r11 points at the saved r11, the return address above it).
old = "    port_sys_backtrace();\n    _exit(3);"
assert old in text
text = text.replace(old, """    fprintf(stderr, "[port] lr %08lx\\n", (unsigned long)uc->uc_mcontext.arm_lr);
    {
        unsigned long *fp = (unsigned long *)uc->uc_mcontext.arm_fp;
        int i;
        for (i = 0; i < 24 && fp; i++) {
            fprintf(stderr, "[port]   return %08lx\\n", fp[1]);
            fp = (unsigned long *)fp[0];
        }
    }
    _exit(3);""")
put("sys_posix.c", text)
text = (ROOT / "port/host/varargs.c").read_text(encoding="utf-8")
for name, call in (("vsprintf", "vsprintf(buffer, format, list)"), ("vprintf", "vprintf(format, list)")):
    old = "return %s;" % call.replace("list", "(va_list)take(record)")
    assert old in text, old
    text = text.replace(old, "va_list list; char *at = take(record); memcpy(&list, &at, sizeof at); return %s;" % call)
old = "    for (i = 0; i < size; i++) copy[i]"
assert old in text
# AAPCS puts a 64-bit variadic argument at an 8-byte boundary of the argument area.
text = text.replace(old, "    if (size == 8) arguments = (char *)(((uintptr_t)arguments + 7) & ~(uintptr_t)7);\n" + old)
put("varargs.c", text)
if N3DS:
    # sys_3ds.c has the program's main, which calls main.c's under another name, and times each retrace.
    text = (ROOT / "port/host/main.c").read_text(encoding="utf-8")
    old = "int main(void)\n"
    assert old in text
    put("main.c", text.replace(old, "int port_main(void)\n"))
    text = (ROOT / "port/host/vi.c").read_text(encoding="utf-8")
    old = "    poke();\n    port_debug_frame();\n"
    assert old in text
    text = text.replace(old, "    port_console_retrace(retrace_count);\n" + old)
    text = text.replace("static void retrace(void)\n", "void port_console_retrace(uint32_t count);\n\nstatic void retrace(void)\n")
    put("vi.c", text)
    put("sys_posix.c", "/* not on a 3DS: port/3ds/sys_3ds.c */\n")
    # The live run: port/3ds/live_3ds.c and port/3ds/gfx_pica.c take the place of live.c and gfx_gl.c.
    put("live.c", "/* not on a 3DS: port/3ds/live_3ds.c */\n")
    put("gfx_gl.c", "/* not on a 3DS: port/3ds/gfx_pica.c */\n")
    # gfx_pica.c's vertex shader, assembled by devkitPro's picasso into an array of C.
    devkitpro = Path(os.environ.get("DEVKITPRO_DIR", Path.home() / "devkitpro-20260610"))
    shbin = patched / "pica.shbin"
    subprocess.run([str(devkitpro / "tools" / "bin" / "picasso"), "-o", str(shbin), str(ROOT / "port" / "3ds" / "pica.v.pica")],
                   check=True)
    data = shbin.read_bytes()
    rows = ",\n".join("    " + ", ".join("0x%02X" % byte for byte in data[i:i + 16]) for i in range(0, len(data), 16))
    text = ("/* port/3ds/pica.v.pica, assembled by picasso (build_arm.py) */\n#include <stdint.h>\n\n"
            "const uint8_t port_pica_shader[] __attribute__((aligned(4))) = {\n%s\n};\n"
            "const uint32_t port_pica_shader_size = %d;\n" % (rows, len(data)))
    put("pica_shader.c", text)
    # The bottom screen's picture (screens_3ds.c): build/art/bottom.png when there is one (made from the game's own
    # art, so never in the repository), else port/3ds/bottom.png (the parchment alone). 320x240, as the screen's buffer
    # holds it: BGR8, column by column from the left, each column from the bottom up.
    sys.path.insert(0, str(ROOT / "tools" / "build"))
    import png  # noqa: E402

    source = ROOT / "build" / "art" / "bottom.png"
    if not source.is_file():
        source = ROOT / "port" / "3ds" / "bottom.png"
    width, height, pixels = png.read(source)
    assert (width, height) == (320, 240), "%s is %dx%d, not 320x240" % (source, width, height)
    data = bytearray()
    for x in range(320):
        for y in range(239, -1, -1):
            at = (y * 320 + x) * 4
            data += bytes((pixels[at + 2], pixels[at + 1], pixels[at]))
    rows = ",\n".join(",".join("%d" % byte for byte in data[i:i + 48]) for i in range(0, len(data), 48))
    text = ("/* %s for the bottom screen, made by build_arm.py */\n#include <stdint.h>\n\n"
            "const uint8_t port_bottom_picture[320 * 240 * 3] __attribute__((aligned(4))) = {\n%s\n};\n"
            % (source.relative_to(ROOT).as_posix(), rows))
    put("bottom_picture.c", text)
    # The opening title's "3DS" (intro_3ds.c): the letters of port/3ds/textures/title-3ds.png as RGBA8, rows from the top.
    source = ROOT / "port" / "3ds" / "textures" / "title-3ds.png"
    width, height, pixels = png.read(source)
    rows = ",\n".join(",".join("%d" % byte for byte in pixels[i:i + 48]) for i in range(0, len(pixels), 48))
    text = ("/* %s for the opening's title, made by build_arm.py */\n#include <stdint.h>\n\n"
            "const int port_intro_letters_width = %d, port_intro_letters_height = %d;\n"
            "const uint8_t port_intro_letters[%d * %d * 4] __attribute__((aligned(4))) = {\n%s\n};\n"
            % (source.relative_to(ROOT).as_posix(), width, height, width, height, rows))
    put("intro_letters.c", text)

sys.path.insert(0, str(ROOT / "tools" / "build"))
spec = importlib.util.spec_from_file_location("port_build", ROOT / "tools" / "build" / "build.py")
build = importlib.util.module_from_spec(spec)
spec.loader.exec_module(build)
build.OUT = OUT / FOLDER
build.GEN, build.OBJ, build.LOG, build.FILTERED = (build.OUT / name for name in ("gen", "obj", "log", "filtered"))
build.PROGRAM = build.OUT / "soal"
if not X86:
    build.NM = "llvm-nm-18"
if N3DS:
    build.GROUPS["host"][0].extend(["port/3ds/sys_3ds.c", "port/3ds/live_3ds.c",
                                    "port/3ds/gfx_pica.c", "port/3ds/remote_3ds.c", "port/3ds/screens_3ds.c",
                                    "port/3ds/intro_3ds.c", "port/3ds/crash_3ds.c",
                                    (patched / "pica_shader.c").relative_to(ROOT).as_posix(),
                                    (patched / "bottom_picture.c").relative_to(ROOT).as_posix(),
                                    (patched / "intro_letters.c").relative_to(ROOT).as_posix()])
if FZ:
    build.GROUPS["host"][0].append("tools/build/fz.c")
sys.exit(build.main())
