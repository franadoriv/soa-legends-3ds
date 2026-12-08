"""A PNG reader and writer with no libraries: 8-bit greyscale, grey and alpha, RGB, RGBA or palette images, not
interlaced.

read(path) gives (width, height, pixels), the pixels as bytes of R, G, B, A, row by row from the top.
write(path, width, height, pixels) writes such pixels as an RGBA PNG.
"""
import struct
import zlib


def _paeth(a, b, c):
    p = a + b - c
    pa, pb, pc = abs(p - a), abs(p - b), abs(p - c)
    if pa <= pb and pa <= pc:
        return a
    return b if pb <= pc else c


def read(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError("%s: not a PNG file" % path)
    at, chunks, palette, alpha = 8, [], None, None
    width = height = depth = kind = interlace = None
    while at < len(data):
        size, name = struct.unpack(">I4s", data[at:at + 8])
        body = data[at + 8:at + 8 + size]
        at += 12 + size
        if name == b"IHDR":
            width, height, depth, kind, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif name == b"PLTE":
            palette = body
        elif name == b"tRNS":
            alpha = body
        elif name == b"IDAT":
            chunks.append(body)
        elif name == b"IEND":
            break
    channels = {0: 1, 2: 3, 3: 1, 4: 2, 6: 4}.get(kind)
    if depth != 8 or channels is None or interlace:
        raise ValueError("%s: only 8-bit images that are not interlaced are read" % path)
    raw = zlib.decompress(b"".join(chunks))
    stride = width * channels
    rows, previous = [], bytearray(stride)
    for y in range(height):
        start = y * (stride + 1)
        method, row = raw[start], bytearray(raw[start + 1:start + 1 + stride])
        for x in range(stride):
            left = row[x - channels] if x >= channels else 0
            up = previous[x]
            corner = previous[x - channels] if x >= channels else 0
            if method == 1:
                row[x] = (row[x] + left) & 255
            elif method == 2:
                row[x] = (row[x] + up) & 255
            elif method == 3:
                row[x] = (row[x] + ((left + up) >> 1)) & 255
            elif method == 4:
                row[x] = (row[x] + _paeth(left, up, corner)) & 255
        rows.append(row)
        previous = row
    out = bytearray()
    for row in rows:
        if kind == 6:
            out += row
        elif kind == 2:
            for x in range(0, stride, 3):
                out += row[x:x + 3] + b"\xff"
        elif kind == 0:
            for v in row:
                out += bytes((v, v, v, 255))
        elif kind == 4:
            for x in range(0, stride, 2):
                out += bytes((row[x], row[x], row[x], row[x + 1]))
        else:
            for v in row:
                a = alpha[v] if alpha and v < len(alpha) else 255
                out += palette[3 * v:3 * v + 3] + bytes((a,))
    return width, height, bytes(out)


def write(path, width, height, pixels):
    """An RGBA PNG of width x height pixels (bytes of R, G, B, A, row by row from the top), no filter."""
    stride = width * 4
    raw = b"".join(b"\0" + bytes(pixels[y * stride:(y + 1) * stride]) for y in range(height))

    def chunk(name, body):
        return struct.pack(">I", len(body)) + name + body + struct.pack(">I", zlib.crc32(name + body) & 0xFFFFFFFF)

    with open(path, "wb") as out:
        out.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)) +
                  chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))
