#!/usr/bin/env python3
"""The game's own art read from the user's extracted disc, for the pictures of the installable title (cia.py): its
files' compression (AKLZ), the model files' (MLD) texture directory and the textures (GVR) decoded to RGBA.

Nothing read here is kept in the repository: the pictures made from it go into the build folder.

    python tools/3ds/disc_art.py FILE [--out FOLDER]   # every texture of a disc file (title/ts900000.mld...) as PNG
"""
import argparse
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "build"))
import png  # noqa: E402

DISC = ROOT / "build" / "disc-extract"

# -- AKLZ (src/game/system/akFIO.c) ---------------------------------------------------------------------------


def is_aklz(data):
    return len(data) >= 16 and data[:4] == b"AKLZ" and data[4:8] == b"\x7e\x3f\x51\x64"


def aklz(data):
    """A 16-byte header (AKLZ, a constant, 0.1, the output's size) and LZSS: a flag byte for each eight tokens, read
    from its lowest bit; a set bit is a literal byte, a clear one a reference of two bytes to a 4 KB window that starts
    zeroed with its write position at 0xFEE: 12 bits of position, 4 of length - 3."""
    size = struct.unpack_from(">I", data, 12)[0]
    out = bytearray()
    window = bytearray(0x1000)
    write = 0xFEE
    at, end = 16, len(data)
    flags = 0
    while len(out) < size and at < end:
        flags >>= 1
        if not flags & 0x100:
            flags = data[at] | 0xFF00
            at += 1
            if at >= end:
                break
        if flags & 1:
            value = data[at]
            at += 1
            out.append(value)
            window[write] = value
            write = (write + 1) & 0xFFF
        else:
            if at + 1 >= end:
                break
            low, high = data[at], data[at + 1]
            at += 2
            read = low | (high & 0xF0) << 4
            for i in range((high & 0xF) + 3):
                value = window[(read + i) & 0xFFF]
                out.append(value)
                window[write] = value
                write = (write + 1) & 0xFFF
    if len(out) < size:
        raise ValueError("AKLZ data ends early: %d of %d bytes" % (len(out), size))
    return bytes(out[:size])


def disc_path(name, disc=DISC):
    """Where a file of the disc (a path under files/) is, whatever the case of its folders and name: the disc's names
    are in upper or lower case, and Linux's file systems tell them apart."""
    path = Path(disc) / "files"
    for part in Path(name).parts:
        if not (path / part).exists():
            matches = [p for p in path.iterdir() if p.name.lower() == part.lower()] if path.is_dir() else []
            if not matches:
                raise FileNotFoundError("%s: not on the extracted disc (%s)" % (name, disc))
            part = matches[0].name
        path = path / part
    return path


def load(name, disc=DISC):
    """A file of the disc (a path under files/, any case), decompressed if it is AKLZ."""
    data = disc_path(name, disc).read_bytes()
    return aklz(data) if is_aklz(data) else data


# -- MLD texture directory ---------------------------------------------------------------------------------------


def u32(data, at):
    return struct.unpack_from(">I", data, at)[0]


def mld_textures(data):
    """The textures of a model file: its word at 16 points to a count and 44-byte records, the last word of each the
    texture's size; the textures follow the records (after zero padding), one after the other. Gives the offset of each
    texture's GVRT chunk."""
    table = u32(data, 16)
    count = u32(data, table)
    at = table + 4 + count * 44
    while at < len(data) and data[at] == 0:
        at += 1
    found = []
    for i in range(count):
        size = u32(data, table + 4 + i * 44 + 40)
        chunk = data.find(b"GVRT", at, at + size)
        if chunk < 0:
            raise ValueError("texture %d at 0x%X: no GVRT chunk" % (i, at))
        found.append(chunk)
        at += size
    return found


# -- GVR textures ----------------------------------------------------------------------------------------------

I4, I8, IA4, IA8, RGB565, RGB5A3, RGBA8, CI4, CI8, CMPR = 0, 1, 2, 3, 4, 5, 6, 8, 9, 14
TILES = {I4: (8, 8, 4), I8: (8, 4, 8), IA4: (8, 4, 8), IA8: (4, 4, 16), RGB565: (4, 4, 16), RGB5A3: (4, 4, 16),
         RGBA8: (4, 4, 32), CI4: (8, 8, 4), CI8: (8, 4, 8), CMPR: (8, 8, 4)}


def level_size(width, height, fmt):
    tw, th, bits = TILES[fmt]
    return ((width + tw - 1) // tw * tw) * ((height + th - 1) // th * th) * bits // 8


def gvr(data, at):
    """A GVRT chunk: its size (little endian) after the name, then flags (bit 0 mipmaps, bit 3 a palette, its encoding
    in the high half), the format and the size in big endian; the palette and the levels follow."""
    if data[at:at + 4] != b"GVRT":
        raise ValueError("no GVRT chunk at 0x%X" % at)
    flags, fmt = data[at + 10], data[at + 11]
    width, height = struct.unpack_from(">HH", data, at + 12)
    if fmt not in TILES:
        raise ValueError("GVR format %d is not read" % fmt)
    pos, palette = at + 16, None
    if flags & 8:
        count = 16 if fmt == CI4 else 256
        palette = (pos, count, flags >> 4)
        pos += count * 2
    levels, w, h = [], width, height
    while True:
        levels.append((w, h, pos))
        pos += level_size(w, h, fmt)
        if not flags & 1 or (w == 1 and h == 1):
            break
        w, h = max(1, w // 2), max(1, h // 2)
    return dict(width=width, height=height, format=fmt, levels=levels, palette=palette)


def rgb565(v):
    r, g, b = v >> 11 & 31, v >> 5 & 63, v & 31
    return (r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2, 255)


def rgb5a3(v):
    if v & 0x8000:
        r, g, b = v >> 10 & 31, v >> 5 & 31, v & 31
        return (r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2, 255)
    a, r, g, b = v >> 12 & 7, v >> 8 & 15, v >> 4 & 15, v & 15
    return (r * 17, g * 17, b * 17, a << 5 | a << 2 | a >> 1)


def ia8(v):
    return (v & 255, v & 255, v & 255, v >> 8)


def decode(data, texture, level=0):
    """One level as (width, height, RGBA bytes)."""
    width, height, at = texture["levels"][level]
    fmt = texture["format"]
    tw, th, bits = TILES[fmt]
    colours = None
    if texture["palette"]:
        start, count, kind = texture["palette"]
        entry = {0: ia8, 1: rgb565, 2: rgb5a3}[kind]
        colours = [entry(struct.unpack_from(">H", data, start + 2 * i)[0]) for i in range(count)]
    out = bytearray(width * height * 4)

    def put(x, y, rgba):
        if x < width and y < height:
            p = (y * width + x) * 4
            out[p:p + 4] = bytes(rgba)

    for ty in range(0, height, th):
        for tx in range(0, width, tw):
            if fmt == CMPR:  # four 4x4 blocks: two RGB565 colours and 2-bit indices
                for block in range(4):
                    bx, by = tx + (block & 1) * 4, ty + (block >> 1) * 4
                    c0, c1, bits32 = struct.unpack_from(">HHI", data, at)
                    at += 8
                    a, b = rgb565(c0), rgb565(c1)
                    if c0 > c1:
                        table = [a, b, tuple((2 * a[i] + b[i]) // 3 for i in range(3)) + (255,),
                                 tuple((a[i] + 2 * b[i]) // 3 for i in range(3)) + (255,)]
                    else:
                        table = [a, b, tuple((a[i] + b[i]) // 2 for i in range(3)) + (255,), (0, 0, 0, 0)]
                    for i in range(16):
                        put(bx + (i & 3), by + (i >> 2), table[bits32 >> (30 - 2 * i) & 3])
                continue
            if fmt == RGBA8:  # alpha and red, then green and blue, 32 bytes each
                for i in range(16):
                    ar, gb = data[at + 2 * i:at + 2 * i + 2], data[at + 32 + 2 * i:at + 32 + 2 * i + 2]
                    put(tx + (i & 3), ty + (i >> 2), (ar[1], gb[0], gb[1], ar[0]))
                at += 64
                continue
            for i in range(tw * th):
                x, y = tx + i % tw, ty + i // tw
                if bits == 4:
                    v = data[at + i // 2] >> (4 if i % 2 == 0 else 0) & 15
                elif bits == 8:
                    v = data[at + i]
                else:
                    v = struct.unpack_from(">H", data, at + 2 * i)[0]
                if fmt == I4:
                    put(x, y, (v * 17,) * 4)
                elif fmt == I8:
                    put(x, y, (v,) * 4)
                elif fmt == IA4:
                    put(x, y, ((v & 15) * 17,) * 3 + ((v >> 4) * 17,))
                elif fmt == IA8:
                    put(x, y, ia8(v))
                elif fmt == RGB565:
                    put(x, y, rgb565(v))
                elif fmt == RGB5A3:
                    put(x, y, rgb5a3(v))
                else:
                    put(x, y, colours[v])
            at += tw * th * bits // 8
    return width, height, bytes(out)


def dsp(name, disc=DISC, start=0, count=None):
    """A mono stream of the disc's sound folder (a .dsp file: the DSP's ADPCM with a 96-byte header) as 16-bit samples
    from sample START: frames of 8 bytes, a byte of predictor and scale, then 14 samples of 4 bits."""
    data = disc_path(name, disc).read_bytes()
    samples, rate = struct.unpack_from(">II", data, 0)[0], struct.unpack_from(">I", data, 8)[0]
    coef = struct.unpack_from(">16h", data, 0x1C)
    end = samples if count is None else min(samples, start + count)
    out, h1, h2 = [], 0, 0
    frame = 0
    while frame * 14 < end:
        at = 0x60 + frame * 8
        header = data[at]
        scale, c1, c2 = 1 << (header & 15), coef[(header >> 4) * 2], coef[(header >> 4) * 2 + 1]
        for i in range(14):
            nibble = data[at + 1 + i // 2] >> (4 if i % 2 == 0 else 0) & 15
            if nibble >= 8:
                nibble -= 16
            value = (nibble * scale * 2048 + c1 * h1 + c2 * h2 + 1024) >> 11
            value = max(-32768, min(32767, value))
            h2, h1 = h1, value
            if start <= frame * 14 + i < end:
                out.append(value)
        frame += 1
    return rate, out


def crop(pixels, width, x0, y0, w, h):
    """A rectangle of RGBA pixels."""
    return b"".join(pixels[((y0 + y) * width + x0) * 4:((y0 + y) * width + x0 + w) * 4] for y in range(h))


def resize(pixels, width, height, new_width, new_height):
    """RGBA pixels scaled by the area each new pixel covers, colours weighted by their alpha."""
    out = bytearray(new_width * new_height * 4)
    sx, sy = width / new_width, height / new_height
    for ny in range(new_height):
        y0, y1 = ny * sy, (ny + 1) * sy
        rows = [(y, min(y1, y + 1) - max(y0, y)) for y in range(int(y0), min(height, int(y1 + 0.999999)))]
        for nx in range(new_width):
            x0, x1 = nx * sx, (nx + 1) * sx
            cols = [(x, min(x1, x + 1) - max(x0, x)) for x in range(int(x0), min(width, int(x1 + 0.999999)))]
            r = g = b = a = area = 0.0
            for y, wy in rows:
                base = y * width
                for x, wx in cols:
                    w = wx * wy
                    p = (base + x) * 4
                    alpha = pixels[p + 3] * w
                    r += pixels[p] * alpha
                    g += pixels[p + 1] * alpha
                    b += pixels[p + 2] * alpha
                    a += alpha
                    area += w
            q = (ny * new_width + nx) * 4
            if a > 0:
                out[q:q + 4] = bytes((round(r / a), round(g / a), round(b / a), round(a / area)))
    return bytes(out)


def over(target, width, height, pixels, w, h, x0, y0):
    """RGBA pixels laid over a target picture at (x0, y0) by their alpha; gives the new target."""
    out = bytearray(target)
    for y in range(h):
        ty = y0 + y
        if not 0 <= ty < height:
            continue
        for x in range(w):
            tx = x0 + x
            if not 0 <= tx < width:
                continue
            p, q = (y * w + x) * 4, (ty * width + tx) * 4
            a = pixels[p + 3] / 255
            if a <= 0:
                continue
            da = out[q + 3] / 255
            na = a + da * (1 - a)
            for c in range(3):
                out[q + c] = round((pixels[p + c] * a + out[q + c] * da * (1 - a)) / na)
            out[q + 3] = round(na * 255)
    return bytes(out)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("file", help="a file under the disc's files/ folder")
    parser.add_argument("--disc", default=str(DISC), help="the extracted disc (default build/disc-extract)")
    parser.add_argument("--out", default=str(ROOT / "build" / "art" / "disc"), help="folder for the PNG files")
    args = parser.parse_args()
    data = load(args.file, args.disc)
    out = Path(args.out)
    out.mkdir(parents=True, exist_ok=True)
    stem = Path(args.file).stem
    for i, at in enumerate(mld_textures(data)):
        texture = gvr(data, at)
        width, height, pixels = decode(data, texture)
        name = out / ("%s-%02d-%dx%d-f%d.png" % (stem, i, width, height, texture["format"]))
        png.write(name, width, height, pixels)
        print(name)


if __name__ == "__main__":
    main()
