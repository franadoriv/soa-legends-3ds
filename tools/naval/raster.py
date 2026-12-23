"""A small rasterizer for the ships' portraits (portraits.py), with no libraries: textured triangles with a light at each
vertex, a depth buffer, textures read at the level their size on the screen asks for, and every pixel of the picture the
average of SAMPLES x SAMPLES samples, their coverage its alpha.

A vertex is (x, y, w, u, v, r, g, b): the place in samples from the top left, one over its depth, the texture's
coordinates (0 to 1 across it), and the light, which multiplies the texture's colour.
"""
import math

SAMPLES = 4


class Texture:
    """A texture with its levels, decoded when they are first asked for: decode(level) gives (width, height, RGBA)."""

    def __init__(self, width, height, levels, decode):
        self.width, self.height, self.last, self.decode = width, height, levels - 1, decode
        self.ready = {}

    def level(self, n):
        """(width, height, texels): each texel r | g << 8 | b << 16 | a << 24."""
        n = max(0, min(self.last, n))
        if n not in self.ready:
            width, height, data = self.decode(n)
            self.ready[n] = width, height, list(memoryview(bytes(data)).cast("I")) if LITTLE else [
                data[i] | data[i + 1] << 8 | data[i + 2] << 16 | data[i + 3] << 24 for i in range(0, len(data), 4)]
        return self.ready[n]


LITTLE = memoryview(b"\1\0\0\0").cast("I")[0] == 1
WHITE = Texture(1, 1, 1, lambda level: (1, 1, b"\xff" * 4))
CLAMP, REPEAT, MIRROR = 0, 1, 2


def _wrap(i, size, mode):
    if mode == CLAMP:
        return 0 if i < 0 else size - 1
    i %= 2 * size
    if mode == MIRROR:
        return i if i < size else 2 * size - 1 - i
    return i % size


class Canvas:
    def __init__(self, width, height):
        self.width, self.height = width * SAMPLES, height * SAMPLES
        self.depth = [0.0] * (self.width * self.height)
        self.pixels = [0] * (self.width * self.height)  # as a Texture's texels, the colour multiplied by the alpha

    def triangle(self, a, b, c, texture, wrap, alpha=None, back=0.0):
        """Draws a triangle. alpha None: opaque, whatever the texture's alpha. Else the texture's alpha times it is laid
        over what is there, and hides what comes later only where it covers more than half. back: how much farther than
        it is it is taken to be, a part of its distance; it then hides nothing."""
        a, b, c = sorted((a, b, c), key=lambda v: v[1])
        ax, ay, bx, by, cx, cy = a[0], a[1], b[0], b[1], c[0], c[1]
        width = self.width
        top, bottom = max(0, math.ceil(ay - 0.5)), min(self.height, math.ceil(cy - 0.5))
        area = (bx - ax) * (cy - ay) - (cx - ax) * (by - ay)
        if top >= bottom or abs(area) < 1e-9:
            return
        # The level: texels to a sample, from the areas of the triangle in the texture and on the screen.
        texels = abs((b[3] - a[3]) * (c[4] - a[4]) - (c[3] - a[3]) * (b[4] - a[4])) * texture.width * texture.height
        ratio = texels / abs(area)
        level = int(0.5 * math.log2(ratio) + 0.35) if ratio > 1 else 0
        tw, th, texel = texture.level(level)
        umode, vmode = wrap
        # Values that go straight across the screen: u and v over the depth, the depth and the light.
        ku = 0 if umode == CLAMP else -2 * math.floor(min(a[3], b[3], c[3]) / 2)
        kv = 0 if vmode == CLAMP else -2 * math.floor(min(a[4], b[4], c[4]) / 2)
        va, vb, vc = ((p[2], (p[3] + ku) * tw * p[2], (p[4] + kv) * th * p[2], p[5], p[6], p[7]) for p in (a, b, c))
        dx = [((q - p) * (cy - ay) - (r - p) * (by - ay)) / area for p, q, r in zip(va, vb, vc)]
        dy = [((r - p) * (bx - ax) - (q - p) * (cx - ax)) / area for p, q, r in zip(va, vb, vc)]
        wx, ux, vx, rx, gx, bx_ = dx
        slope_ac = (cx - ax) / (cy - ay)
        slope_ab = (bx - ax) / (by - ay) if by > ay else 0.0
        slope_bc = (cx - bx) / (cy - by) if cy > by else 0.0
        depth, pixels, near = self.depth, self.pixels, 1 - back
        for y in range(top, bottom):
            yc = y + 0.5
            x0 = ax + (yc - ay) * slope_ac
            x1 = ax + (yc - ay) * slope_ab if yc < by else bx + (yc - by) * slope_bc
            if x0 > x1:
                x0, x1 = x1, x0
            left, right = max(0, math.ceil(x0 - 0.5)), min(width, math.ceil(x1 - 0.5))
            if left >= right:
                continue
            ox, oy = left + 0.5 - ax, yc - ay
            w, u, v, r, g, l = (p + ox * i + oy * j for p, i, j in zip(va, dx, dy))
            for at in range(y * width + left, y * width + right):
                if w * near > depth[at]:
                    i, j = int(u / w), int(v / w)
                    if not 0 <= i < tw:
                        i = _wrap(i, tw, umode)
                    if not 0 <= j < th:
                        j = _wrap(j, th, vmode)
                    t = texel[j * tw + i]
                    red, green, blue = (t & 255) * r, (t >> 8 & 255) * g, (t >> 16 & 255) * l
                    if red > 255:
                        red = 255
                    if green > 255:
                        green = 255
                    if blue > 255:
                        blue = 255
                    if alpha is None:
                        depth[at] = w
                        pixels[at] = int(red) | int(green) << 8 | int(blue) << 16 | 0xFF000000
                    else:
                        k = (t >> 24) * alpha / 255
                        if k > 0:
                            if k > 0.5 and not back:
                                depth[at] = w
                            t, m = pixels[at], 1 - k
                            pixels[at] = (int(red * k + (t & 255) * m) | int(green * k + (t >> 8 & 255) * m) << 8 |
                                          int(blue * k + (t >> 16 & 255) * m) << 16 |
                                          int(255 * k + (t >> 24) * m + 0.5) << 24)
                w += wx
                u += ux
                v += vx
                r += rx
                g += gx
                l += bx_

    def bounds(self):
        """The rectangle that holds everything drawn (left, top, right, bottom, in samples), or None."""
        width, pixels = self.width, self.pixels
        rows = [pixels[y * width:(y + 1) * width] for y in range(self.height)]
        ys = [y for y, row in enumerate(rows) if any(row)]
        if not ys:
            return None
        left = min(next(x for x, p in enumerate(rows[y]) if p) for y in ys)
        right = max(next(x for x in range(width - 1, -1, -1) if rows[y][x]) for y in ys)
        return left, ys[0], right + 1, ys[-1] + 1

    def picture(self, shrink=1, curve=None):
        """The picture `shrink` times smaller than the canvas: RGBA bytes, the colour not multiplied by the alpha. curve: a
        table of 256 values for the colours."""
        n = SAMPLES * shrink
        count, out = n * n, bytearray()
        pixels, width = self.pixels, self.width
        curve = curve or range(256)
        for y in range(0, self.height, n):
            rows = [pixels[(y + i) * width:(y + i + 1) * width] for i in range(n)]
            for x in range(0, width, n):
                r = g = b = a = 0
                for row in rows:
                    for p in row[x:x + n]:
                        if p:
                            r += p & 255
                            g += p >> 8 & 255
                            b += p >> 16 & 255
                            a += p >> 24
                if a * 2 < count:
                    out += b"\0\0\0\0"
                else:
                    out += bytes((curve[min(255, r * 255 // a)], curve[min(255, g * 255 // a)],
                                  curve[min(255, b * 255 // a)], (2 * a + count) // (2 * count)))
        return bytes(out)
