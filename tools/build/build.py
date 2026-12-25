#!/usr/bin/env python3
"""Build the PC port (docs/port.md). Run from the repository root, after the matching build:

    python tools/build/build.py [--jobs N] [--clean]

On Windows it builds build/port-win/soal.exe with the LLVM installer's clang (32-bit, MSVC libraries);
in WSL or Linux, build/port/soal with clang-18 and gcc-multilib (32-bit libc). Both need the matching
build's outputs in build/GEAE8P (dtk's split objects give the relocations). Nothing from the disc is
read here: the program loads the DOL and the disc files when it runs.

What it does:
  1. writes the address of every data symbol (config/GEAE8P/symbols.txt) as a linker script, so the
     game's globals resolve into the loaded DOL image at their original addresses;
  2. lists every word of the image that holds a function's address (from dtk's objects), for the
     loader to replace with the PC function;
  3. compiles the game, Ninja, the chosen SDK sources and port/guest with tools/build/becc.py
     (big-endian memory), and port/host normally. In two stages: first every source to LLVM IR, which
     gives the types of every function defined; then the IR to objects, with each call checked against
     its callee's types (the sources call functions that take floats without a prototype);
  4. writes a stub for every function still missing, and links the program.

A unit that fails to compile is reported and left out; its functions become stubs.
"""

import argparse
import concurrent.futures
import json
import os
import re
import shutil
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WINDOWS = os.name == "nt"
CLANG = os.environ.get("BECC_CLANG", r"C:\Program Files\LLVM\bin\clang.exe" if WINDOWS else "clang-18")
TRIPLE = os.environ.get("BECC_TARGET", "i686-pc-windows-msvc" if WINDOWS else "i386-linux-gnu")
os.environ["BECC_CLANG"], os.environ["BECC_TARGET"] = CLANG, TRIPLE  # for the compiler wrapper
sys.path.insert(0, str(Path(__file__).resolve().parent))
import becc  # noqa: E402  (the compiler wrapper, for its signature reader)
VERSION = "GEAE8P"
OUT = ROOT / "build" / ("port-win" if WINDOWS else "port")
GEN, OBJ, LOG, FILTERED = OUT / "gen", OUT / "obj", OUT / "log", OUT / "filtered"
PROGRAM = OUT / ("soal.exe" if WINDOWS else "soal")
TARGET = "--target=" + TRIPLE
NM = str(Path(CLANG).with_name("llvm-nm.exe")) if WINDOWS else "nm"
# Data symbols of the DOL that host code names itself (port/host/os.c).
HOST_DOL_NAMES = {"__OSArenaLo", "__OSArenaHi"}
SHIM = ["-include", "port/include/port_shim.h"]
SDK_INCLUDES = ["-I", "port/include/sdk", "-I", "extern/include", "-I", "extern/sdk/include",
                "-I", "extern/sdk/libc", "-I", f"build/{VERSION}/include"]

# Groups compiled normally (no becc) are "host" and those marked --native. -fcommon: the SDK's headers
# declare variables without `extern` (port_gx_host.h renames those of the console's fixed addresses).
GX_HOST = ["--native", "--library", "-O2", "-w", "-fcommon", "-fno-strict-aliasing", "-fwrapv", "-ffp-contract=off",
           "-fno-omit-frame-pointer", "-include", "port/include/port_gx_host.h"]

# name -> (sources, clang options); every group but "host" and the --native ones goes through becc.
GROUPS = {
    # The game's own `main` is the console's entry point; the PC program has its own. Game code hands
    # the original compiler's va_list record to vsprintf and vprintf (port/host/varargs.c); its sprintf is
    # the C library's, through port_sprintf (port/host/varargs.c: a format moved for its translation).
    # The game's files are in folders by subsystem; their stems are unique (tools/move_units.py).
    "game": (["src/game/**/*.c"], ["-std=gnu89", "-w", "-Dmain=game_main", "-Dvsprintf=port_vsprintf",
                                "-Dvprintf=port_vprintf", "-Dsprintf=port_sprintf", "-I", "include",
                                "-I", "port/include", "-I", f"build/{VERSION}/include", *SHIM]),
    # The port's own screens and hooks that live among the game's code (docs/naval-battles.md; game/: the cheats'
    # gifts): with its headers.
    "naval": (["port/guest/naval/*.c", "port/guest/game/*.c"], ["-std=gnu99", "-Wall", "-Wno-unknown-pragmas", "-Dsprintf=port_sprintf",
                                         "-I", "include", "-I", "port/include", "-I", f"build/{VERSION}/include",
                                         *SHIM]),
    "ninja": (["extern/ninja/src/ninja/*.c"], ["-std=gnu89", "-w", "-I", "extern/ninja/include", "-I", "port/include",
                                               *SDK_INCLUDES, *SHIM]),
    # SDK sources that run as they are: they compute on memory, or (GX) write the graphics FIFO, which
    # the port receives. They are libraries: where port/guest or port/host defines one of their
    # functions (the ones that touch other hardware), the port's is used (collect_signatures).
    "sdk": (["extern/sdk/dolphin/os/OSAlloc.c", "extern/sdk/dolphin/os/OSArena.c",
             "extern/sdk/dolphin/os/OSTime.c",
             "extern/sdk/dolphin/mtx/*.c", "extern/sdk/dolphin/pad/PadClamp.c",
             "extern/sdk/dolphin/tpl/tpl.c",
             # The memory card library, without the files that talk to the card as a device
             # (CARDMount.c, CARDUnlock.c, and CARDRdwr.c of the other tree): port/guest/card_io.c.
             *("extern/sdk/dolphin/card/CARD%s.c" % name for name in (
                 "Bios", "Block", "Check", "Create", "Delete", "Dir", "Format", "Open", "Read", "Stat",
                 "StatEx", "Write"))],
            ["--library", "-std=gnu89", "-w", "-DVERSION=0", "-DCARD_PATCH_2003=0", *SDK_INCLUDES, *SHIM]),
    # The console's C library where its answer can differ between C libraries, so that every system gives
    # the console's: the trigonometry and pow (fdlibm; another library's last bits differ) and qsort (a
    # heap sort: elements that compare equal end in an order of its own). In big-endian memory, as the
    # console's library expects (`__option(little_endian)` is 0, and the library's math.h reads the byte
    # order from __BIG_ENDIAN__). Ceil, floor, fabs, fmod, sqrt and scalbn
    # are exact in every library and stay the host's. docs/port.md, "Conversions and random numbers".
    "msl": (["extern/sdk/runtime/%s.c" % name for name in (
                "qsort", "e_acos", "e_atan2", "e_pow", "e_rem_pio2", "k_cos", "k_rem_pio2", "k_sin", "k_tan",
                "s_atan", "s_cos", "s_sin", "s_tan", "w_acos", "w_atan2", "w_pow")],
            ["--library", "-std=gnu89", "-w", "-D__option(x)=0", "-U__LITTLE_ENDIAN__", "-D__BIG_ENDIAN__",
             "-Derrno=port_msl_errno", *SDK_INCLUDES, *SHIM]),  # port/guest/msl_errno.c
    # The GX library as host code (port/include/port_gx_host.h): compiled normally, its state in host memory;
    # the pipe, the hardware registers and the guest memory it reads or writes keep the console's byte order.
    # A library: port/host/gfx_fifo.c defines the functions that wait for the graphics processor or read it
    # back (the sources leave them out under PORT_GX_HOST). Two of its files come from another project's
    # tree, with its own headers; C99's inline there, so that its os.h's inline helpers stay inline.
    "gx": (["extern/sdk/dolphin/gx/*.c"], [*GX_HOST, "-std=gnu89", "-DVERSION=0", *SDK_INCLUDES, *SHIM]),
    "gxffcc": (["extern/ffcc/src/gx/GXTransform.c", "extern/ffcc/src/gx/GXDisplayList.c"],
               [*GX_HOST, "-std=gnu99", "-DNDEBUG=1", "-D__GEKKO__", "-DBUILD_VERSION=0", "-DVERSION_GCCE6W",
                "-I", "extern/ffcc/include", "-I", "extern/ffcc/include/dolphin", "-I", "extern/ffcc/src",
                "-I", "extern/ffcc/include/TRK_MINNOW_DOLPHIN", *SHIM]),
    # MusyX, the sound library, as it is: its hardware layer talks to the audio interface and the sound
    # processor, which port/host/sound.c provides.
    "musyx": (["extern/musyx/src/musyx/runtime/*.c", "extern/musyx/src/musyx/runtime/*/*.c"],
              ["-std=gnu99", "-w", "-DMUSY_TARGET=MUSY_TARGET_DOLPHIN", "-DMUSY_VERSION_MAJOR=2",
               "-DMUSY_VERSION_MINOR=0", "-DMUSY_VERSION_PATCH=0", "-I", "extern/musyx/include",
               "-I", "extern/include/compat", *SDK_INCLUDES, *SHIM]),
    "guest": (["port/guest/*.c"], ["-std=gnu99", "-Wall", "-I", "port/include", *SDK_INCLUDES, *SHIM]),
    # Linux: 64-bit file offsets and inode numbers, since a 32-bit stat fails on the Windows drive under
    # WSL. Windows: the C library's names without its deprecation warnings. Frame pointers are kept, as
    # the game's code keeps them, so that a backtrace (a fault, SOAL_TRACE=caller) reaches the callers. HOST_OPT
    # replaces "-O2 -fno-omit-frame-pointer" (a measuring aid: remove the host objects when changing it).
    "host": (["port/host/*.c"],
             ["-std=gnu99", "-Wall", *os.environ.get("HOST_OPT", "-O2 -fno-omit-frame-pointer").split(), "-I", "port/include",
                                 *(["-D_CRT_SECURE_NO_WARNINGS"] if WINDOWS else ["-g", "-D_FILE_OFFSET_BITS=64"])]),
}
# PORT_GX_GUEST=1: the GX library as guest code again (becc, big-endian), as before, for comparison. The
# objects of the two ways share a folder: remove obj/gx and obj/gxffcc when switching.
if os.environ.get("PORT_GX_GUEST") == "1":
    GROUPS["gx"] = (GROUPS["gx"][0], ["--library", "-std=gnu89", "-w", "-DVERSION=0", *SDK_INCLUDES, *SHIM])
    GROUPS["gxffcc"] = (GROUPS["gxffcc"][0], ["--library", "-std=gnu89", "-w", *(
        GROUPS["gxffcc"][1][GROUPS["gxffcc"][1].index("-DNDEBUG=1"):])])
# PORT_LOW_MEMORY=1: the console's memory lives low, for systems that cannot map 0x80000000 (a 3DS): RAM at
# 0x08000000, the hardware area at 0x0C000000, no uncached mirror (port/include/port_host.h). The DOL's
# data symbols get those addresses, and the loader moves every address the DOL's data holds (pointer
# slots below). Off by default: the PC builds keep the console's addresses.
LOW_MEMORY = os.environ.get("PORT_LOW_MEMORY") == "1"
if LOW_MEMORY:
    for _, flags in GROUPS.values():
        flags.append("-DPORT_LOW_MEMORY")


def low(address):
    """Where a console address is in the program: itself, or with PORT_LOW_MEMORY its low copy."""
    if LOW_MEMORY and address >= 0x80000000:
        return (address & 0x07FFFFFF) | 0x08000000
    return address


# Port-only source substitutions. The port compiles a filtered copy under build/port*/filtered;
# the original file stays as the matching build needs it.
PATCHES = {
    # The header declares `bool salInitDsp(u32)` and a non-static salStartDsp.
    "extern/musyx/src/musyx/runtime/hw_dolphin.c": [
        ("u32 salInitDsp() {", "bool salInitDsp(u32 unused) {"),
        ("static void salStartDsp(u16 *cmdList) {", "void salStartDsp(u16 *cmdList) {"),
    ],
    # Declared `BOOL OnReset(BOOL f);` at the top and defined static at the end (an error to clang
    # outside its Microsoft mode).
    "extern/sdk/dolphin/card/CARDBios.c": [
        ("static BOOL OnReset(BOOL f) {", "BOOL OnReset(BOOL f) {"),
    ],
}
DATA_SECTIONS = {".rodata", ".data", ".bss", ".sdata", ".sbss", ".sdata2", ".sbss2", ".ctors", ".dtors"}
# Variables the SDK headers pin to hardware or low-memory addresses (AT_ADDRESS).
FIXED = {"__OSBusClock": 0x800000F8, "__OSCoreClock": 0x800000FC,
         "__GXWGFifo": 0xCC008000, "GXWGFifo": 0xCC008000,
         "__OSPhysicalMemSize": 0x80000028, "__OSTVMode": 0x800000CC, "__OSActiveThreadQueue": 0x800000DC,
         "__OSCurrentThread": 0x800000E4, "__OSSimulatedMemSize": 0x800000F0, "__gUnkThread1": 0x800000D8,
         "__EXIProbeStartTime": 0x800030C0, "__OSWirelessPadFixMode": 0x800030E0,
         "__gUnknown800030E3": 0x800030E3, "__OSDeviceCode": 0x800030E6,
         "__OSExecParams": 0x800030F0, "__OSAppLoaderOffset": 0x800030F4}
IDENT = re.compile(r"[A-Za-z_]\w*$")
SYMBOL = re.compile(r"^(\S+)\s*=\s*(\.\w+):0x([0-9A-Fa-f]+);(.*)$")


def read_symbols():
    """Return ({data name: address}, {function name}) from symbols.txt."""
    data, functions, clash = {}, set(), set()
    for line in (ROOT / "config" / VERSION / "symbols.txt").read_text(encoding="latin-1").splitlines():
        match = SYMBOL.match(line)
        if not match or not IDENT.match(match[1]):
            continue
        name, section, address = match[1], match[2], int(match[3], 16)
        if section in DATA_SECTIONS:
            if data.get(name, address) != address:
                clash.add(name)
            data[name] = address
        elif "type:function" in match[4]:
            functions.add(name)
    for name in clash:  # the same local name in two units: no single address to give it
        del data[name]
    data.update(FIXED)
    return data, functions


def write_if_changed(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    if not path.is_file() or path.read_text(encoding="utf-8") != text:
        path.write_text(text, encoding="utf-8")


def bottom_picture():
    # The bottom screen's picture: build/art/bottom.png when there is one (made from the game's own
    # art, so never in the repository), else port/3ds/bottom.png (the parchment alone). 320x240, as the screen's buffer
    # holds it: BGR8, column by column from the left, each column from the bottom up.
    import png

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
    text = ("/* %s for the bottom screen, made by build.py */\n#include <stdint.h>\n\n"
            "const uint8_t port_bottom_picture[320 * 240 * 3] __attribute__((aligned(4))) = {\n%s\n};\n"
            % (source.relative_to(ROOT).as_posix(), rows))
    write_if_changed(GEN / "bottom_picture.c", text)


def naval_art():
    # The naval battles' pictures, port/3ds/naval/*.png, as one block the program holds (port/host/naval_canvas.c):
    # "NART", how many, then for each its name (20 bytes), width, height, channels (3: no alpha) and where its pixels are.
    import hashlib
    import png

    heads, pixels = bytearray(), bytearray()
    sources = sorted((ROOT / "port" / "3ds" / "naval").glob("*.png"))
    start = 8 + 32 * len(sources)
    for source in sources:
        width, height, data = png.read(source)
        channels = 4
        if min(data[3::4]) == 255:
            channels, plain = 3, bytearray(width * height * 3)
            for k in range(3):
                plain[k::3] = data[k::4]
            data = plain
        heads += struct.pack("<20sHHB3xI", source.stem.encode(), width, height, channels, start + len(pixels))
        pixels += data
        pixels += bytes(-len(pixels) % 4)
    block = b"NART" + struct.pack("<I", len(sources)) + bytes(heads) + bytes(pixels)
    path = GEN / "naval_art.bin"
    if not path.is_file() or path.read_bytes() != block:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(block)
    write_if_changed(GEN / "naval_art.c", "/* the pictures of port/3ds/naval, made by build.py; sum %s */\n"
                     "__asm__(\".section .rodata\\n.balign 4\\n.globl naval_art\\nnaval_art:\\n\"\n"
                     "        \".incbin \\\"%s\\\"\\n.previous\\n\");\n" % (hashlib.sha1(block).hexdigest(), path.as_posix()))


def naval_words():
    # The words of the naval battles' screens in the game's languages, port/3ds/naval/words.txt.
    sys.path.insert(0, str(ROOT / "tools" / "naval"))
    import words

    write_if_changed(GEN / "naval_words_table.c", words.table())


# -- function addresses stored in data ------------------------------------------------------------------


def split_bases():
    """{unit object stem: {section: start address}} from splits.txt."""
    bases, unit = {}, None
    for line in (ROOT / "config" / VERSION / "splits.txt").read_text(encoding="latin-1").splitlines():
        if line and not line[0].isspace() and line.endswith(":") and line != "Sections:":
            unit = bases.setdefault(line[:-1].rsplit(".", 1)[0], {})
        elif unit is not None:
            match = re.match(r"\s+(\.\w+)\s+start:0x([0-9A-Fa-f]+)", line)
            if match:
                unit[match[1]] = int(match[2], 16)
    return bases


def function_slots(functions, data):
    """[(address of the word, function name)] for every data word that holds a function's address, and
    [address of the word] for every other data word that holds an address (to data)."""
    bases, slots, pointers = split_bases(), {}, set()
    # dtk's list of the current units: the obj folder also keeps objects of earlier configurations.
    units = json.loads((ROOT / "build" / VERSION / "config.json").read_text())["units"]
    for entry in units:
        path, unit_name = ROOT / entry["object"], entry["name"].rsplit(".", 1)[0]
        blob = path.read_bytes()
        if blob[:6] != b"\x7fELF\x01\x02":
            continue
        shoff, = struct.unpack_from(">I", blob, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from(">HHH", blob, 0x2E)
        sections = [struct.unpack_from(">IIIIIIIIII", blob, shoff + i * shentsize) for i in range(shnum)]

        def string(table, offset):
            start = sections[table][4] + offset
            return blob[start:blob.index(b"\0", start)].decode("latin-1")

        names = [string(shstrndx, s[0]) for s in sections]
        symbols = {}  # symbol table section -> [(name, value, section index)]

        def symbol_table(index):
            if index not in symbols:
                table, strings = sections[index], sections[index][6]
                symbols[index] = [
                    (string(strings, name), value, shndx)
                    for name, value, _, _, _, shndx in (
                        struct.unpack_from(">IIIBBH", blob, table[4] + i * 16) for i in range(table[5] // 16))]
            return symbols[index]

        def base_of(target, symtab):
            """Where this object's section lies in the DOL."""
            # Data no named unit owns sits in dtk's automatic units, whose name carries the address.
            automatic = re.match(r"auto_\d+_([0-9A-Fa-f]{8})_", path.stem)
            if automatic:
                return int(automatic[1], 16)
            for name, value, shndx in symbol_table(symtab):
                if shndx == target and name in data:
                    return data[name] - value
            unit = bases.get(unit_name, {})
            if names[target] in unit:
                return unit[names[target]]
            raise SystemExit("%s: no address for section %s" % (path, names[target]))

        for section in sections:
            if section[1] != 4:  # SHT_RELA
                continue
            target, symtab = section[7], section[6]
            if sections[target][2] & 4:  # relocations of code
                continue
            base = None
            for i in range(section[5] // 12):
                offset, info, addend = struct.unpack_from(">IIi", blob, section[4] + i * 12)
                if info & 0xFF != 1:  # R_PPC_ADDR32
                    continue
                name = symbol_table(symtab)[info >> 8][0]
                if base is None:
                    base = base_of(target, symtab)
                if name in functions and addend == 0:  # to the start of a function
                    slots[base + offset] = name
                elif name not in functions:
                    pointers.add(base + offset)
    return sorted(slots.items()), sorted(pointers)


# -- compiling ------------------------------------------------------------------------------------------


def needs_filter(source):
    return re.search(rb"\basm\b", source.read_bytes()) is not None


def up_to_date(obj, stamp):
    dep = obj.with_suffix(".d")
    if not obj.is_file() or not dep.is_file() or obj.stat().st_mtime < stamp:
        return False
    newest = obj.stat().st_mtime
    # "target: file file ...", continued with a backslash at line ends; a space in a name is "\ ".
    text = dep.read_text(encoding="latin-1").replace("\\\r\n", " ").replace("\\\n", " ")
    names = [word.replace("\\ ", " ") for word in re.findall(r"(?:\\ |\S)+", text.partition(": ")[2])]
    return all(Path(name).is_file() and Path(name).stat().st_mtime <= newest for name in names)


def run_logged(command, log, notes=""):
    done = subprocess.run(command, cwd=ROOT, capture_output=True, text=True)
    text = notes + done.stdout + done.stderr
    log.unlink(missing_ok=True)
    if text.strip():
        log.parent.mkdir(parents=True, exist_ok=True)
        log.write_text(text, encoding="utf-8")
    return done.returncode == 0


def native(group, flags):
    """A group compiled normally, as host code."""
    return group == "host" or "--native" in flags


def stage_ir(job):
    """First stage: a host source becomes its object; any other becomes LLVM IR. Both leave the
    signatures of the functions they define (name.sig), which the second stage needs from every unit."""
    group, source, flags, stamp = job
    obj = OBJ / group / (source.stem + ".o")
    sig, ir = obj.with_suffix(".sig"), obj.with_suffix(".ll")
    log = LOG / group / (source.stem + ".log")
    target = obj if native(group, flags) else ir
    # The dependency file of a filtered source names the filtered copy, so compare the original too.
    if up_to_date(target, max(stamp, source.stat().st_mtime)) and sig.is_file():
        return source, "fresh"
    obj.parent.mkdir(parents=True, exist_ok=True)
    notes, compiled = "", source
    patches = PATCHES.get(source.relative_to(ROOT).as_posix(), []) if group != "host" else []
    if group != "host" and (patches or needs_filter(source)):
        compiled = FILTERED / group / source.name
        compiled.parent.mkdir(parents=True, exist_ok=True)
        if needs_filter(source):
            done = subprocess.run([sys.executable, "tools/build/mwfilter.py", str(source), str(compiled)],
                                  cwd=ROOT, capture_output=True, text=True)
            notes = done.stderr
        else:
            shutil.copyfile(source, compiled)
        text = compiled.read_text(encoding="latin-1")
        for old, new in patches:
            if old not in text:
                notes += "port patch does not apply: %s\n" % old
            text = text.replace(old, new)
        if patches:
            compiled.write_text(text, encoding="latin-1")
        flags = [*flags, "-I", str(source.parent.relative_to(ROOT))]
    dep = ["-MD", "-MF", str(obj.with_suffix(".d"))]
    if native(group, flags):
        (LOG / group / (source.stem + ".object.log")).unlink(missing_ok=True)  # of a becc build before (PORT_GX_GUEST)
        common = [CLANG, TARGET, "-fno-pic", "-msse2", "-mfpmath=sse",
                  *(flag for flag in flags if flag not in ("--native", "--library"))]
        ok = run_logged([*common, "-c", *dep, str(compiled), "-o", str(obj)], log, notes)
        if ok:  # the same source as IR, only for its signatures
            listing = subprocess.run([*common, "-S", "-emit-llvm", "-O0", "-g0", str(compiled), "-o", "-"],
                                     cwd=ROOT, capture_output=True, text=True)
            sig.write_text("".join(becc.signature_lines(listing.stdout)), encoding="utf-8")
    else:
        clang_flags = [flag for flag in flags if flag != "--library"]
        ok = run_logged([sys.executable, "tools/build/becc.py", "--stage", "ir", "-o", str(obj),
                         "-ferror-limit=8", *clang_flags, *dep, str(compiled)], log, notes)
    if not ok:
        for path in (obj, ir, sig):
            path.unlink(missing_ok=True)
        return source, "failed"
    return source, "built"


def stage_object(job):
    """Second stage: rewrite a unit's IR (byte order, call signatures) and compile it."""
    group, source, flags, stamp = job
    obj = OBJ / group / (source.stem + ".o")
    ir, log = obj.with_suffix(".ll"), LOG / group / (source.stem + ".object.log")
    if native(group, flags):
        return source, "fresh"
    if not ir.is_file():
        return source, "failed"
    if obj.is_file() and obj.stat().st_mtime >= max(stamp, ir.stat().st_mtime, (GEN / "signatures.txt").stat().st_mtime,
                                                    (GEN / "owners.txt").stat().st_mtime):
        return source, "fresh"
    ok = run_logged([sys.executable, "tools/build/becc.py", "--stage", "obj", "--externs", str(GEN / "externs.txt"),
                     "--signatures", str(GEN / "signatures.txt"), "--owners", str(GEN / "owners.txt"),
                     "--unit", "%s/%s" % (group, source.stem), "-o", str(obj)], log)
    if not ok:
        obj.unlink(missing_ok=True)
        return source, "failed"
    return source, "built"


def collect_signatures(jobs):
    """One table of every function's types, and the owner of every function defined more than once:
    the port's own definition before a library's (a group marked --library), which is how the port
    replaces single functions of the SDK."""
    table, definers, clashes = {}, {}, []
    ordered = [job for job in jobs if "--library" not in job[2]]
    ordered += sorted((job for job in jobs if "--library" in job[2]), key=lambda job: (job[0], job[1].stem))
    for group, source, flags, _ in ordered:
        sig = OBJ / group / (source.stem + ".sig")
        if not sig.is_file():
            continue
        for line in sig.read_text(encoding="utf-8").splitlines():
            name, _, rest = line.partition(" ")
            if name not in table:
                table[name] = rest
            elif table[name] != rest and "--library" not in flags:
                clashes.append(name)
            definers.setdefault(name, []).append("%s/%s" % (group, source.stem))
    write_if_changed(GEN / "signatures.txt", "".join("%s %s\n" % (name, table[name]) for name in sorted(table)))
    write_if_changed(GEN / "owners.txt", "".join(
        "%s %s\n" % (name, units[0]) for name, units in sorted(definers.items()) if len(units) > 1))
    if clashes:
        print("functions defined twice with different types: " + " ".join(sorted(set(clashes))[:20]))


def remove_orphans(jobs):
    """Outputs of sources that no longer exist would still be linked, and their logs still counted."""
    wanted = {(group, source.stem) for group, source, _, _ in jobs} | {("host", "stubs")}
    for folder in (OBJ, LOG):
        for path in folder.glob("*/*"):
            if (path.parent.name, path.name.split(".")[0]) not in wanted:
                path.unlink()


def nm(objects, flag):
    names = set()
    for start in range(0, len(objects), 200):
        out = subprocess.run([NM, flag, *map(str, objects[start:start + 200])],
                             capture_output=True, text=True).stdout
        for line in out.splitlines():
            parts = line.split()
            if flag == "-u" and len(parts) == 2 and parts[0] == "U":
                names.add(parts[1])
            elif flag != "-u" and len(parts) == 3 and parts[1] in "TDBRCGSVW":
                names.add(parts[2])
    if WINDOWS:  # 32-bit Windows objects spell a C name with an underscore before it
        names = {name[1:] if name.startswith("_") else name for name in names}
    return names


def link_windows(objects, log_name):
    """Link with lld-link. Returns (exit status, the names it could not resolve)."""
    response = OUT / "link.rsp"
    response.write_text("\n".join('"%s"' % path.relative_to(ROOT).as_posix() for path in objects) + "\n")
    link = subprocess.run([CLANG, TARGET, "-fuse-ld=lld", "@" + response.relative_to(ROOT).as_posix(),
                           "-o", str(PROGRAM), "-Wl,/LARGEADDRESSAWARE", "-Wl,/errorlimit:0", "-Wl,/SAFESEH:NO",
                           "-Wl,/DYNAMICBASE:NO",  # loaded where the map says, so that backtraces can be named
                           "-Wl,/MAP:" + str(PROGRAM.with_suffix(".map")), "-luser32", "-lgdi32", "-lwinmm", "-lxinput", "-lopengl32",
                           "-llegacy_stdio_definitions"],  # printf and its family as functions, for the game's calls
                          cwd=ROOT, capture_output=True, text=True)
    LOG.mkdir(parents=True, exist_ok=True)
    (LOG / log_name).write_text(link.stdout + link.stderr, encoding="utf-8")
    names = re.findall(r"undefined symbol: _?(\S+)", link.stdout + link.stderr)
    return link.returncode, sorted(set(names)), (link.stdout + link.stderr).splitlines()


def libc_names():
    names = set()
    for library in ("/usr/lib32/libc.so.6", "/usr/lib32/libm.so.6"):
        out = subprocess.run(["nm", "-D", "--defined-only", library], capture_output=True, text=True).stdout
        names.update(line.split()[-1].split("@")[0] for line in out.splitlines() if line.strip())
    return names


def main():
    parser = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    parser.add_argument("--jobs", type=int, default=os.cpu_count())
    parser.add_argument("--clean", action="store_true")
    args = parser.parse_args()
    os.chdir(ROOT)
    if args.clean and OUT.exists():
        shutil.rmtree(OUT)

    data, functions = read_symbols()
    write_if_changed(GEN / "externs.txt", "".join(name + "\n" for name in sorted(data)))
    slots, pointers = function_slots(functions, data)
    targets = sorted({name for _, name in slots})
    low_memory = "" if not LOW_MEMORY else "".join([
        "/* Data words of the DOL that hold the address of data, moved by the loader (PORT_LOW_MEMORY). */\n",
        "const uint32_t port_pointer_slots[] = {\n",
        "".join("    0x%08Xu,\n" % address for address in pointers),
        "};\nconst unsigned port_pointer_slot_count = %d;\n" % len(pointers)])
    write_if_changed(GEN / "funcptrs.c", "".join([
        "/* Generated by tools/build/build.py: data words of the DOL that hold a function's address. */\n",
        '#include "port_host.h"\n',
        "".join("extern void %s(void);\n" % ("game_main" if name == "main" else name) for name in targets),
        "const PortFunctionSlot port_function_slots[] = {\n",
        "".join("    {0x%08Xu, %s},\n" % (address, "game_main" if name == "main" else name)
                for address, name in slots),
        "};\nconst unsigned port_function_slot_count = %d;\n" % len(slots), low_memory]))

    # Rebuild everything when the compiler wrapper or the forced header changes.
    stamp = max(path.stat().st_mtime for path in (
        ROOT / "tools/build/becc.py", ROOT / "tools/build/mwfilter.py", ROOT / "tools/build/build.py",
        ROOT / "port/include/port_shim.h", GEN / "externs.txt"))
    jobs = []
    for group, (patterns, flags) in GROUPS.items():
        for pattern in patterns:
            jobs += [(group, source, flags, stamp) for source in sorted(ROOT.glob(pattern))]
    bottom_picture()
    naval_art()
    naval_words()
    for source in ("funcptrs.c", "bottom_picture.c", "naval_art.c", "naval_words_table.c"):
        jobs.append(("host", GEN / source, GROUPS["host"][1], stamp))
    remove_orphans(jobs)
    failed, built = [], 0
    with concurrent.futures.ThreadPoolExecutor(args.jobs) as pool:
        for source, result in pool.map(stage_ir, jobs):
            if result == "failed":
                failed.append(source)
        collect_signatures(jobs)
        for source, result in pool.map(stage_object, jobs):
            built += result == "built"
            if result == "failed" and source not in failed:
                failed.append(source)
    print("%d sources: %d compiled now, %d failed" % (len(jobs), built, len(failed)))
    adapted = sum(int(match[1]) for log in LOG.glob("*/*.log")
                  for match in re.finditer(r"becc: (\d+) calls adapted", log.read_text(encoding="utf-8")))
    print("calls rewritten to their callee's types: %d" % adapted)
    for source in failed:
        logs = "".join(log.read_text(encoding="utf-8") for log in LOG.glob("*/%s.*log" % source.stem))
        first = next((line for line in logs.splitlines() if "error" in line or "becc:" in line), "")
        print("  FAILED %s: %s" % (source.relative_to(ROOT), first[:150]))

    objects = sorted(path for path in OBJ.rglob("*.o") if path.stem != "stubs")
    status = link_program_windows(objects, data, functions, stamp) if WINDOWS else \
        link_program_linux(objects, data, functions, stamp)
    if failed:
        # The program links all the same, with stubs where the failed sources' functions were: good
        # for looking at what else works, wrong for anything else.
        print("BUILD FAILED: %d source(s) did not compile; their functions are stubs in this program" % len(failed))
        return 1
    return status


def write_stubs(names, stamp):
    write_if_changed(GEN / "stubs.c", "".join([
        "/* Generated by tools/build/build.py: functions of the original program with no PC code yet. */\n",
        '#include "port_host.h"\n',
        "".join("int %s(void) { return port_stub(\"%s\"); }\n" % (name, name) for name in names)]))
    stage_ir(("host", GEN / "stubs.c", GROUPS["host"][1], stamp))
    print("stubs: %d functions without PC code (%s)" % (len(names), (GEN / "stubs.c").relative_to(ROOT).as_posix()))


def link_program_linux(objects, data, functions, stamp):
    undefined, defined = nm(objects, "-u"), nm(objects, "--defined-only")
    library = libc_names()
    # Only the data symbols our own objects name get an address. Offering every symbol of the DOL would
    # also satisfy the C library's own references (errno is a DOL symbol too) and break the loader.
    wanted = sorted((undefined - defined) & set(data), key=lambda name: data[name])
    clashes = [name for name in wanted if name in library]
    if clashes:
        print("data symbols that are also C library symbols (rename them for the port): " + " ".join(clashes))
    write_if_changed(GEN / "symbols.ld", "".join(
        "%s = 0x%08X;\n" % (name, low(data[name])) for name in wanted if name not in library))
    missing = sorted(undefined - defined - set(data) - library)
    not_functions = [name for name in missing if name not in functions and name != "game_main"]
    write_stubs([name for name in missing if name not in not_functions], stamp)
    if not_functions:
        print("unresolved names that are not functions of the DOL: " + " ".join(not_functions[:40]))

    objects = sorted(OBJ.rglob("*.o"))
    response = OUT / "link.rsp"
    response.write_text("\n".join(str(path.relative_to(ROOT)) for path in objects) + "\n")
    link = subprocess.run([CLANG, TARGET, "-no-pie", "-fno-pic", "-g", "@" + str(response.relative_to(ROOT)),
                           str((GEN / "symbols.ld").relative_to(ROOT)), "-lm", "-o", str(PROGRAM)],
                          capture_output=True, text=True)
    LOG.mkdir(parents=True, exist_ok=True)
    (LOG / "link.log").write_text(link.stdout + link.stderr, encoding="utf-8")
    if link.returncode:
        lines = (link.stdout + link.stderr).splitlines()
        print("link FAILED (%d lines, build/port/log/link.log):" % len(lines))
        print("\n".join(line[:200] for line in lines[:25]))
        return 1
    print("linked " + PROGRAM.relative_to(ROOT).as_posix())
    return 0


def link_program_windows(objects, data, functions, stamp):
    """The same on Windows. There is no linker script: the data symbols' addresses are absolute
    symbols of an assembled file. And no list of the C library's names: a first link without stubs
    tells which names nothing defines."""
    natives = {name for name, (_, flags) in GROUPS.items() if native(name, flags)}
    guest = [path for path in objects if path.parent.name not in natives]
    host = [path for path in objects if path.parent.name in natives]
    by_guest, by_host, defined = nm(guest, "-u"), nm(host, "-u"), nm(objects, "--defined-only")
    wanted = (by_guest - defined) & set(data)
    # A name host code also uses is the C library's there (errno), and cannot be the DOL's as well.
    clashes = sorted(name for name in wanted if name in by_host and name not in HOST_DOL_NAMES)
    if clashes:
        print("data symbols that are also C library symbols (rename them for the port): " + " ".join(clashes))
    wanted = sorted((wanted | (by_host & HOST_DOL_NAMES & set(data))) - set(clashes), key=lambda name: data[name])
    write_if_changed(GEN / "symbols.s", "".join(
        "    .globl _%s\n    .set _%s, 0x%08X\n" % (name, name, low(data[name])) for name in wanted))
    symbols = GEN / "symbols.o"
    if not symbols.is_file() or symbols.stat().st_mtime < (GEN / "symbols.s").stat().st_mtime:
        subprocess.run([CLANG, TARGET, "-c", str(GEN / "symbols.s"), "-o", str(symbols)], check=True)
    status, unresolved, lines = link_windows([*objects, symbols], "link-first.log")
    stubs = [name for name in unresolved if name in functions]
    others = [name for name in unresolved if name not in functions]
    write_stubs(stubs, stamp)
    if others:
        print("unresolved names that are not functions of the DOL: " + " ".join(others[:40]))
    status, unresolved, lines = link_windows([*sorted(OBJ.rglob("*.o")), symbols], "link.log")
    if status:
        print("link FAILED (%d lines, %s):" % (len(lines), (LOG / "link.log").relative_to(ROOT).as_posix()))
        print("\n".join(line[:200] for line in lines[:25]))
        return 1
    print("linked " + PROGRAM.relative_to(ROOT).as_posix())
    return 0


if __name__ == "__main__":
    sys.exit(main())
