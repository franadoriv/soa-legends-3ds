#!/usr/bin/env python3
"""A picture of the port's own in place of one of the game's textures (port/host/gfx_tex.c, SOAL_TEXTURES).

    python tools/3ds/texture.py DUMP PICTURE.png

DUMP names the game's texture: a file the PC build dumped with SOAL_TRACE=textures and SOAL_DUMP=FOLDER
(texture-RETRACE-ADDRESS-WxH-fF-sSUM.rgba), or just its last part, WxH-fF-sSUM. PICTURE is a PNG of the same width
and height (with alpha where the format has it). The picture is encoded in the texture's own format (I4, I8, IA4,
IA8, RGB565, RGB5A3 or RGBA8; not CMPR and not the formats with a palette) into build/art/textures/F-WxH-SUM.bin,
which run.py packs into the console program's RomFS (textures/). The PC build reads such a folder with
SOAL_TEXTURES=FOLDER.

These pictures are made from the game's own textures: they stay in build/, never in the repository.
"""
import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "build"))
import png  # noqa: E402

OUT = ROOT / "build" / "art" / "textures"
TILES = {0: (8, 8), 1: (8, 4), 2: (8, 4), 3: (4, 4), 4: (4, 4), 5: (4, 4), 6: (4, 4)}


def texel(pixels, width, x, y):
    at = (y * width + x) * 4
    return pixels[at:at + 4]


def grey(r, g, b):
    return (r * 299 + g * 587 + b * 114 + 500) // 1000


def encode(pixels, width, height, fmt):
    tw, th = TILES[fmt]
    out = bytearray()
    for ty in range(0, height, th):
        for tx in range(0, width, tw):
            tile = []
            for y in range(th):
                for x in range(tw):
                    inside = tx + x < width and ty + y < height
                    tile.append(texel(pixels, width, tx + x, ty + y) if inside else b"\0\0\0\0")
            if fmt == 0:  # I4: two texels a byte, the first in the high half
                values = [grey(*t[:3]) >> 4 for t in tile]
                out += bytes(values[i] << 4 | values[i + 1] for i in range(0, len(values), 2))
            elif fmt == 1:  # I8
                out += bytes(grey(*t[:3]) for t in tile)
            elif fmt == 2:  # IA4: alpha in the high half
                out += bytes((t[3] >> 4) << 4 | grey(*t[:3]) >> 4 for t in tile)
            elif fmt == 3:  # IA8: alpha first
                for t in tile:
                    out += bytes((t[3], grey(*t[:3])))
            elif fmt == 4:  # RGB565, big-endian
                for r, g, b, _ in tile:
                    v = (r >> 3) << 11 | (g >> 2) << 5 | b >> 3
                    out += bytes((v >> 8, v & 255))
            elif fmt == 5:  # RGB5A3: opaque 1RRRRRGGGGGBBBBB, else 0AAARRRRGGGGBBBB
                for r, g, b, a in tile:
                    if a >= 0xE0:
                        v = 0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | b >> 3
                    else:
                        v = (a >> 5) << 12 | (r >> 4) << 8 | (g >> 4) << 4 | b >> 4
                    out += bytes((v >> 8, v & 255))
            else:  # RGBA8: 16 alpha-red pairs, then 16 green-blue pairs
                out += b"".join(bytes((t[3], t[0])) for t in tile) + b"".join(bytes((t[1], t[2])) for t in tile)
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dump", help="the dumped texture's file name, or WxH-fF-sSUM")
    parser.add_argument("picture", help="a PNG of the texture's size")
    args = parser.parse_args()
    match = re.search(r"(\d+)x(\d+)-f([0-9A-Fa-f]+)-s([0-9A-Fa-f]{8})", Path(args.dump).name)
    if not match:
        sys.exit("%s: no WxH-fF-sSUM in the name" % args.dump)
    width, height, fmt, total = int(match[1]), int(match[2]), int(match[3], 16), match[4].upper()
    if fmt not in TILES:
        sys.exit("format %X is not done (CMPR and the formats with a palette are not)" % fmt)
    got_width, got_height, pixels = png.read(args.picture)
    if (got_width, got_height) != (width, height):
        sys.exit("%s is %dx%d, the texture %dx%d" % (args.picture, got_width, got_height, width, height))
    OUT.mkdir(parents=True, exist_ok=True)
    path = OUT / ("%X-%dx%d-%s.bin" % (fmt, width, height, total))
    path.write_bytes(encode(pixels, width, height, fmt))
    print("%s: %d bytes" % (path.relative_to(ROOT).as_posix(), path.stat().st_size))


if __name__ == "__main__":
    main()
