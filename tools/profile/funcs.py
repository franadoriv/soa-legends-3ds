#!/usr/bin/env python3
"""Write build/arm-probe/port/funcs.txt for count.so from the linker's map: every function of the ARM
program as "start end category name", the category from the object it came from."""
import re
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
OUT = ROOT / "build" / "arm-probe"  # everything made here
MAP = OUT / "port" / "soal.map"
LINE = re.compile(r"^\s*([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+(\d+)\s(.*)$")
FOLDER = {path.stem: path.parent.name for path in (ROOT / "src" / "game").rglob("*.c")}
HOST = {"gfx_fifo": "host_fifo", "gfx_draw": "host_draw", "gfx_raster": "host_raster", "gfx_tex": "host_tex",
        "becc_rt": "host_becc", "sound": "host_sound", "ax": "host_sound", "audio": "host_sound",
        "ppc": "host_ppc"}  # ppc.c: the PowerPC intrinsics the game's C calls (__fmadds, __rlwinm, ...)


def category(source):
    """The category of an input section's file."""
    match = re.search(r"/obj/(\w+)/([^/]+)\.o$", source)
    if match:
        group, stem = match.groups()
        if group == "game":
            return "game/" + FOLDER.get(stem, "?")
        if group in ("ninja", "musyx", "guest"):
            return group
        if group == "ffcc" or (group == "sdk" and stem.startswith("GX")):
            return "sdk_gx"
        if group == "sdk":
            return "sdk"
        if group == "host":
            if stem in HOST:
                return HOST[stem]
            if stem.startswith("l") and stem not in ("live",) or stem in ("no_parser", "lua_scene"):
                return "host_lua"
            return "host_other"
    if "libgcc" in source:
        return "libgcc"
    return "libc"


def main():
    sections, current = [], None  # [(start, end, category, [(address, name)])]
    in_text = False
    for raw in MAP.read_text(encoding="utf-8", errors="replace").splitlines():
        match = LINE.match(raw)
        if not match:
            continue
        address, size, rest = int(match[1], 16), int(match[3], 16), match[5]
        if not rest.startswith(" "):  # an output section
            in_text = rest.strip() == ".text"
            current = None
            continue
        if not in_text:
            continue
        text = rest.strip()
        source = re.match(r"(.*):\((\.text[^)]*)\)$", text)
        if source:
            current = (address, address + size, category(source[1]), [])
            sections.append(current)
        elif current and text and not text.startswith("$"):  # a symbol, not an ARM mapping symbol
            current[3].append((address & ~1, text))
    rows = []
    for start, end, cat, symbols in sections:
        if start == end:
            continue
        symbols = sorted(set(s for s in symbols if start <= s[0] < end))
        if not symbols or symbols[0][0] != start:
            symbols.insert(0, (start, "(%s)" % cat))
        for i, (address, name) in enumerate(symbols):
            # Up to the next symbol: a function's size would leave its literal pool to nobody.
            stop = symbols[i + 1][0] if i + 1 < len(symbols) else end
            if stop > address:
                rows.append((address, stop, cat, name))
    rows.sort()
    out = OUT / "port" / "funcs.txt"
    out.write_text("".join("%x %x %s %s\n" % row for row in rows), encoding="utf-8")
    marker = [row[0] for row in rows if row[3] == "port_debug_frame"]
    print("%d functions in %d sections; port_debug_frame at %s" % (len(rows), len(sections), hex(marker[0]) if marker else "?"))


if __name__ == "__main__":
    main()
