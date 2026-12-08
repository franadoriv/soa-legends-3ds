#!/usr/bin/env python3
"""The HOME Menu's animated banner, made from the user's disc when the CIA is built (cia.py): the title's logo, and
the Little Jack going round it, out of the screen in front of it and behind it at the back. The ship's wings and fins
move with the game's own motion.

    python tools/3ds/banner.py [--disc FOLDER] [--out FOLDER]   # FOLDER/banner.gltf, .bin, pictures, banner.json

Nothing of the scene is in the repository: the ship, its motion and textures and the logo are read from the disc; this
file holds only the layout and the timing. The scene is written as glTF 2.0, which cgfx_banner.py turns into the CGFX
model that bannertool packs (pycgfx's rules: one model, its nodes as bones, one material per glTF material, textures at
most 256 a side, the animation's times in seconds at 60 frames a second). banner.json beside it tells cgfx_banner.py
what glTF cannot: each picture's texture format, which materials are lit, which nodes are billboards.

The HOME Menu's camera for banners is at (0, 1, 44.786) looking down -z, 30 degrees high, 5:3, its near plane at 26.5:
the plane z = 0 is the screen's (about x -20..20, y -11..13); in stereo what is nearer comes out of the screen, and
nothing may come nearer than z = 18. A CGFX file must stay under 512 KB: the ship's ~60 textures are packed into four
small atlases by the wrap they need, at the density the ship's size on screen asks for.

What the console showed (2026-12-08): the HOME Menu turns the whole model about its vertical axis (y, through the
origin) as it likes, and draws it only inside an oval in the middle of the top screen (what reaches past it, at the
sides or above the logo, is cut). So the logo is a billboard (a bone that turns to face the camera) on that axis, and
the ship goes round a level circle about the axis: turned, it is the same circle, the ship only further along it; all
of it stays inside the oval. A first banner that hid the ship by a scale of 0, its textures not at multiples of 128
bytes, froze the HOME Menu: nothing is scaled to 0 here, and cgfx_banner.py places the textures on 128 bytes.
"""
import argparse
import json
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "build"))
import disc_art  # noqa: E402
import ninja_model  # noqa: E402
import png  # noqa: E402

FPS = 60
LOOP = 404  # HOME frames: two cycles of the ship's motion (101 frames at the game's 30 a second)
STEP = 4  # HOME frames between the keys made (cgfx_banner.py drops those a straight line between others gives)

# The Little Jack (field/a201aa02b.mld record 4: 120 objects, 3,700 triangles) and its motion 0, whose wings, fins
# and tail blades move; two cycles of it a loop.
SHIP_FILE, SHIP_RECORD, SHIP_CYCLES = "field/a201aa02b.mld", 4, 2
DENSITY = 3.0  # texels per unit of the model, at most (the ship is ~180 pixels long at its nearest)
GRID_MAX = (256, 128)  # the atlas of the textures clamped both ways: DENSITY falls until they fit
ROLL = 14.0  # degrees of roll for each degree a frame the heading turns
# The ship's light (the HOME Menu's one light): the way it shines, from the upper left and the front, and the share
# of each colour left where it does not reach.
LIGHT = (0.4, -0.5, -0.77)
AMBIENT = 0.45

# The logo alone on the vertical axis and the ship going round it on a level circle about that axis, out of the screen
# in front of the logo and behind its lower half at the back. Once round a loop, from the right.
ORBIT_Y, ORBIT_RADIUS = -3.0, 11.0  # the circle's height and radius: its nearest point with the ship ~17 (< 18)
ORBIT_LOGO = (0.0, 4.0, 0.0, 25.0)  # the logo's centre and width
ORBIT_SCALE = 0.2  # the model is ~68 units from stern to bowsprit: 13.6 in the banner
# The turning node's frame: its z axis is the scene's up, so that the ship's heading, which goes all the way round,
# is the outer angle of the Euler angles pycgfx makes (z, y, x), not the middle one, which cannot pass 90 degrees.
UP_Z = ((1.0, 0.0, 0.0), (0.0, 0.0, 1.0), (0.0, -1.0, 0.0))  # columns: x, y, z of the node in the scene
LOGO_TEXTURE = (256, 128)
LOGO_BOB = 0.25  # units up and down, twice a loop


# -- the scene --------------------------------------------------------------------------------------------------


class Mesh:
    """One material's triangles of a node: vertices shared where position, normal and coordinate are the same."""

    def __init__(self, material):
        self.material, self.vertices, self.indices, self.known = material, [], [], {}

    def add(self, p, n, uv):
        key = tuple(round(c, 5) for c in p) + tuple(round(c, 4) for c in n) + tuple(round(c, 6) for c in uv)
        index = self.known.get(key)
        if index is None:
            index = self.known[key] = len(self.vertices)
            self.vertices.append((p, n, uv))
        self.indices.append(index)

    def quad(self, x0, y0, x1, y1, z=0.0, uv=(0.0, 0.0, 1.0, 1.0)):
        """A rectangle facing the camera, its picture upright (u0, v0 at its top left)."""
        u0, v0, u1, v1 = uv
        n = (0.0, 0.0, 1.0)
        corners = [((x0, y1, z), (u0, v0)), ((x0, y0, z), (u0, v1)), ((x1, y0, z), (u1, v1)), ((x1, y1, z), (u1, v0))]
        for i in (0, 1, 2, 0, 2, 3):
            self.add(corners[i][0], n, corners[i][1])


class Node:
    def __init__(self, name, parent=None, t=(0.0, 0.0, 0.0), r=(0.0, 0.0, 0.0, 1.0), s=(1.0, 1.0, 1.0),
                 billboard=False):
        self.name, self.parent, self.t, self.r, self.s, self.billboard = name, parent, t, r, s, billboard
        self.meshes, self.keys = {}, {}  # material -> Mesh; "translation"/"rotation"/"scale" -> [(frame, value)]

    def mesh(self, material):
        if material not in self.meshes:
            self.meshes[material] = Mesh(material)
        return self.meshes[material]


class Scene:
    def __init__(self):
        self.images = {}  # name -> (width, height, RGBA, texture format)
        self.materials = {}  # name -> dict(image, wrap=(s, t), alpha=OPAQUE/MASK/BLEND, lit)
        self.nodes = []  # in drawing order among the same kind (opaque, blended); a parent before its children

    def node(self, *args, **kwargs):
        self.nodes.append(Node(*args, **kwargs))
        return self.nodes[-1]


# -- pictures ---------------------------------------------------------------------------------------------------

BAYER = (0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5)


def quantize(pixels, width, bits):
    """RGBA pixels put on the grid of a texture format (bits of red, green, blue, alpha; 0 alpha bits: opaque), with
    an ordered dither, so that the format's truncation keeps them as they are."""
    out = bytearray(pixels)
    for i in range(0, len(out), 4):
        x, y = (i // 4) % width, (i // 4) // width
        d = (BAYER[(y & 3) * 4 + (x & 3)] + 0.5) / 16
        for c in range(4):
            b = bits[c]
            if b == 0:
                out[i + c] = 255
                continue
            if b == 1:
                out[i + c] = 255 if out[i + c] >= 128 else 0
                continue
            levels = (1 << b) - 1
            q = min(levels, int(out[i + c] / 255 * levels + d))
            v = q << (8 - b)
            out[i + c] = v | (v >> b)
    return bytes(out)


BITS = {"RGB565": (5, 6, 5, 0), "RGBA4": (4, 4, 4, 4), "RGBA5551": (5, 5, 5, 1)}


def bleed(pixels, width, height, rounds=4):
    """Transparent pixels take the colour of their visible neighbours, so that filtering at the edges of what is seen
    does not bring in black."""
    px = bytearray(pixels)
    for _ in range(rounds):
        out = bytearray(px)
        for y in range(height):
            for x in range(width):
                i = (y * width + x) * 4
                if px[i + 3]:
                    continue
                r = g = b = n = 0
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    xx, yy = x + dx, y + dy
                    if 0 <= xx < width and 0 <= yy < height:
                        j = (yy * width + xx) * 4
                        if px[j + 3] or px[j] or px[j + 1] or px[j + 2]:
                            r, g, b, n = r + px[j], g + px[j + 1], b + px[j + 2], n + 1
                if n:
                    out[i:i + 3] = bytes((r // n, g // n, b // n))
        px = out
    return bytes(px)


def blank(width, height):
    return bytearray(width * height * 4)


def blit(atlas, aw, pixels, w, h, x0, y0, gutter=(1, 1)):
    """A picture into an atlas at (x0, y0), its edge pixels repeated into the gutter around it."""
    gx, gy = gutter
    for y in range(-gy, h + gy):
        sy = min(h - 1, max(0, y))
        for x in range(-gx, w + gx):
            sx = min(w - 1, max(0, x))
            s, d = (sy * w + sx) * 4, ((y0 + y) * aw + x0 + x) * 4
            atlas[d:d + 4] = pixels[s:s + 4]


def mirror_double(pixels, w, h):
    """A picture and its mirror image side by side (a texture mirrored in s, read as twice its width)."""
    out = bytearray()
    for y in range(h):
        row = pixels[y * w * 4:(y + 1) * w * 4]
        out += row + b"".join(row[(w - 1 - x) * 4:(w - x) * 4] for x in range(w))
    return bytes(out)


def pow2(n, least=8):
    v = least
    while v < n:
        v *= 2
    return v


# -- the ship ---------------------------------------------------------------------------------------------------


def clamp01(v):
    return min(1.0, max(0.0, v))


def area(a, b, c):
    ab = [b[i] - a[i] for i in range(len(a))]
    ac = [c[i] - a[i] for i in range(len(a))]
    if len(a) == 2:
        return abs(ab[0] * ac[1] - ab[1] * ac[0]) / 2
    x = ab[1] * ac[2] - ab[2] * ac[1]
    y = ab[2] * ac[0] - ab[0] * ac[2]
    z = ab[0] * ac[1] - ab[1] * ac[0]
    return math.sqrt(x * x + y * y + z * z) / 2


def kind_of(attr, alpha, us, vs):
    """Which of the ship's atlases a texture goes to, by its wrap bits and the coordinates its strips use: grid
    (clamped both ways), columns (repeats down), rows (repeats across), cut (with alpha: rows); and whether it is
    mirrored across."""
    eps = 0.01
    s_wraps = not attr & 0x2000 and (min(us) < -eps or max(us) > 1 + eps)
    t_wraps = not attr & 0x1000 and (min(vs) < -eps or max(vs) > 1 + eps)
    mirrored = bool(attr & 0x8000) and s_wraps
    if t_wraps and (attr & 0x4000):
        raise ValueError("a texture mirrored down")
    if alpha:
        if t_wraps:
            raise ValueError("a texture with alpha that repeats down")
        return "cut", mirrored
    if s_wraps and t_wraps:
        raise ValueError("a texture that repeats both ways")
    if mirrored:
        raise ValueError("an opaque mirrored texture")
    return ("rows" if s_wraps else "columns" if t_wraps else "grid"), False


def shelf(items, width, gutter=1):
    """Places (key, w, h) rectangles in rows of an atlas WIDTH wide, tallest first: {key: (x, y)} and the height."""
    places, x, y, row = {}, 0, 0, 0
    for key, w, h in sorted(items, key=lambda item: (-item[2], -item[1], str(item[0]))):
        cw, ch = w + 2 * gutter, h + 2 * gutter
        if x + cw > width:
            x, y, row = 0, y + row, 0
        places[key] = (x + gutter, y + gutter)
        x, row = x + cw, max(row, ch)
    return places, y + row


def ship(scene, disc):
    mld = ninja_model.Mld(disc_art.load(SHIP_FILE, disc))
    tree, motion = mld.model(SHIP_RECORD), mld.motion(SHIP_RECORD)
    records, parents = tree.motion_records(), tree.parents
    speed = SHIP_CYCLES * motion.frames / LOOP
    frames = list(range(0, LOOP + 1, STEP))
    worlds = {f: tree.world(motion, (f * speed) % motion.frames) for f in frames}
    # the objects whose own matrix changes (most have keys that stay the same)
    moving = set()
    for i, r in enumerate(records):
        if r is None or not motion.animated(r):
            continue
        first = tree.motion_local(tree.nodes[i], motion.sample(r, 0.0))
        for f in frames:
            m = tree.motion_local(tree.nodes[i], motion.sample(r, (f * speed) % motion.frames))
            if max(abs(m[a][b] - first[a][b]) for a in range(3) for b in range(4)) > 1e-4:
                moving.add(i)
                break

    def group(i):
        while i is not None and i not in moving:
            i = parents[i]
        return i

    world0 = worlds[0]
    tris = tree.triangles(world0)

    # each triangle to the moving object its vertices move with
    mixed = 0
    for t in tris:
        groups = {group(w) if w is not None and w >= 0 else group(t["owner"]) for w in t["writers"]}
        if len(groups) > 1:
            mixed += 1
        t["group"] = group(t["owner"]) if len(groups) != 1 else groups.pop()

    # the textures: where they go and how large
    by_use = {}
    for t in tris:
        if t["tex"] is None:
            continue
        by_use.setdefault((t["tex"], t["attr"], t["alpha"]), []).append(t)
    uses = {}  # (tex, kind, mirrored) -> dict(model, uv)
    for (tex, attr, alpha), group_tris in by_use.items():
        us = [uv[0] for t in group_tris for uv in t["uv"]]
        vs = [uv[1] for t in group_tris for uv in t["uv"]]
        kind, mirrored = kind_of(attr, alpha, us, vs)
        use = uses.setdefault((tex, kind, mirrored), dict(model=0.0, uv=0.0))
        for t in group_tris:
            t["use"] = (tex, kind, mirrored)
            use["model"] += area(*t["pos"])
            use["uv"] += area(*t["uv"])
    pictures = {}
    for tex, _, mirrored in uses:
        if (tex, mirrored) not in pictures:
            found = mld.texture(tree.texture_names[tex])
            if found is None:
                raise ValueError("texture %s is not in %s" % (tree.texture_names[tex], SHIP_FILE))
            w, h, px = found
            pictures[(tex, mirrored)] = (2 * w, h, mirror_double(px, w, h)) if mirrored else (w, h, px)

    def side(use, density, largest=64):
        need = density * math.sqrt(use["model"] / max(use["uv"], 1e-6))
        return max(8, min(largest, int(round(need / 4)) * 4))

    layouts = {}
    density = DENSITY
    while True:  # the grid atlas: square cells
        items = [(key, side(use, density), side(use, density)) for key, use in uses.items() if key[1] == "grid"]
        places, height = shelf(items, GRID_MAX[0])
        if height <= GRID_MAX[1]:
            break
        density *= 0.92
    layouts["grid"] = (GRID_MAX[0], pow2(height), {k: (x, y, w, h) for (k, w, h) in items for x, y in [places[k]]})
    for kind in ("columns", "rows", "cut"):
        keys = [key for key in uses if key[1] == kind]
        if not keys:
            continue
        sizes = {key: side(uses[key], density) for key in keys}
        common = pow2(max(sizes.values()))
        x = 0
        cells = {}
        for key in sorted(keys, key=str):
            cells[key] = x + 1
            x += sizes[key] + 2
        if kind == "columns":
            layouts[kind] = (pow2(x), common, {k: (cells[k], 0, sizes[k], common) for k in keys})
        else:
            layouts[kind] = (common, pow2(x), {k: (0, cells[k], common, sizes[k]) for k in keys})
    for kind, (aw, ah, cells) in layouts.items():
        atlas = blank(aw, ah)
        for (tex, _, mirrored), (x, y, w, h) in cells.items():
            pw, ph, px = pictures[(tex, mirrored)]
            gutter = (1, 1) if kind == "grid" else (1, 0) if kind == "columns" else (0, 1)
            blit(atlas, aw, disc_art.resize(px, pw, ph, w, h), w, h, x, y, gutter)
        name = "ship_" + kind
        fmt = "RGBA5551" if kind == "cut" else "RGB565"
        pixels = bytes(atlas)
        if kind == "cut":
            pixels = bleed(bytes(p if i % 4 != 3 else (255 if p >= 128 else 0) for i, p in enumerate(pixels)), aw, ah)
        scene.images[name] = (aw, ah, quantize(pixels, aw, BITS[fmt]), fmt)
        wrap = {"grid": ("clamp", "clamp"), "columns": ("clamp", "repeat"), "rows": ("repeat", "clamp"),
                "cut": ("repeat", "clamp")}[kind]
        scene.materials[name] = dict(image=name, wrap=wrap, alpha="MASK" if kind == "cut" else "OPAQUE", lit=True)

    def remap(t, uv):
        tex, kind, mirrored = t["use"]
        aw, ah, cells = layouts[kind]
        x, y, w, h = cells[t["use"]]
        u, v = uv
        if kind == "grid":
            return (x + clamp01(u) * w) / aw, (y + clamp01(v) * h) / ah
        if kind == "columns":
            return (x + clamp01(u) * w) / aw, v
        return (u / 2 if mirrored else u), (y + clamp01(v) * h) / ah

    # the nodes: the ship (its place), the ship's turn, its body (UP_Z undone, the scale), and under the body the moving
    # objects (each under the nearest moving one above it)
    carrier = scene.node("ship", r=quaternion_of(UP_Z))
    turner = scene.node("ship_turn", parent=carrier)
    root = scene.node("ship_body", parent=turner, r=quaternion_of(transpose3(UP_Z)), s=(ORBIT_SCALE,) * 3)
    bones = {None: root}
    for a in sorted(moving):
        bones[a] = scene.node("ship_%d" % a, parent=bones[group(parents[a])])
    inverse0 = {g: ninja_model.inverse(world0[g]) if g is not None else ninja_model.IDENTITY for g in bones}
    untextured = both = 0
    for t in tris:
        if t["tex"] is None:
            untextured += 1
            continue
        inv = inverse0[t["group"]]
        p = [ninja_model.point(inv, q) for q in t["pos"]]
        n = [ninja_model.normalize(ninja_model.vector(inv, q)) for q in t["nrm"]]
        uv = [remap(t, q) for q in t["uv"]]
        # front faces counter-clockwise, by the vertices' normals
        e1 = [p[1][i] - p[0][i] for i in range(3)]
        e2 = [p[2][i] - p[0][i] for i in range(3)]
        g = (e1[1] * e2[2] - e1[2] * e2[1], e1[2] * e2[0] - e1[0] * e2[2], e1[0] * e2[1] - e1[1] * e2[0])
        if sum(g[i] * (n[0][i] + n[1][i] + n[2][i]) for i in range(3)) < 0:
            p, n, uv = [p[0], p[2], p[1]], [n[0], n[2], n[1]], [uv[0], uv[2], uv[1]]
        mesh = bones[t["group"]].mesh("ship_" + t["use"][1])
        for k in range(3):
            mesh.add(p[k], n[k], uv[k])
        if t["flags"] & 0x10:  # both sides
            both += 1
            for k in (0, 2, 1):
                mesh.add(p[k], tuple(-c for c in n[k]), uv[k])

    # the moving objects' keys, each relative to the moving object above it
    for a in sorted(moving):
        p = group(parents[a])
        keys = []
        for f in frames:
            parent = worlds[f][p] if p is not None else ninja_model.IDENTITY
            keys.append((f, decompose(ninja_model.mul(ninja_model.inverse(parent), worlds[f][a]))))
        node = bones[a]
        node.t, node.r, node.s = keys[0][1]
        for i, path in enumerate(("translation", "rotation", "scale")):
            values = [(f, trs[i]) for f, trs in keys]
            if any(max(abs(x - y) for x, y in zip(v, values[0][1])) > 1e-4 for _, v in values):
                node.keys[path] = values

    orbit(carrier, turner)
    print("ship: %d triangles (%d both sides, %d untextured left out, %d across moving parts), %d moving parts, "
          "texel density %.2f, atlases %s" % (
              len(tris), both, untextured, mixed, len(moving), density,
              ", ".join("%s %dx%d" % (k, aw, ah) for k, (aw, ah, _) in layouts.items())))


def decompose(m):
    """An affine matrix as translation, rotation (a quaternion x, y, z, w) and scale."""
    t = (m[0][3], m[1][3], m[2][3])
    s = [math.sqrt(sum(m[r][c] ** 2 for r in range(3))) for c in range(3)]
    r = [[m[i][j] / s[j] for j in range(3)] for i in range(3)]
    det = (r[0][0] * (r[1][1] * r[2][2] - r[1][2] * r[2][1]) - r[0][1] * (r[1][0] * r[2][2] - r[1][2] * r[2][0])
           + r[0][2] * (r[1][0] * r[2][1] - r[1][1] * r[2][0]))
    if det < 0:
        s[0] = -s[0]
        for i in range(3):
            r[i][0] = -r[i][0]
    return t, quaternion_of(r), tuple(s)


def quaternion_of(r):
    trace = r[0][0] + r[1][1] + r[2][2]
    if trace > 0:
        k = 0.5 / math.sqrt(trace + 1)
        q = ((r[2][1] - r[1][2]) * k, (r[0][2] - r[2][0]) * k, (r[1][0] - r[0][1]) * k, 0.25 / k)
    elif r[0][0] > r[1][1] and r[0][0] > r[2][2]:
        k = 2 * math.sqrt(1 + r[0][0] - r[1][1] - r[2][2])
        q = (0.25 * k, (r[0][1] + r[1][0]) / k, (r[0][2] + r[2][0]) / k, (r[2][1] - r[1][2]) / k)
    elif r[1][1] > r[2][2]:
        k = 2 * math.sqrt(1 + r[1][1] - r[0][0] - r[2][2])
        q = ((r[0][1] + r[1][0]) / k, 0.25 * k, (r[1][2] + r[2][1]) / k, (r[0][2] - r[2][0]) / k)
    else:
        k = 2 * math.sqrt(1 + r[2][2] - r[0][0] - r[1][1])
        q = ((r[0][2] + r[2][0]) / k, (r[1][2] + r[2][1]) / k, 0.25 * k, (r[1][0] - r[0][1]) / k)
    if q[3] < 0:
        q = tuple(-c for c in q)
    length = math.sqrt(sum(c * c for c in q))
    return tuple(c / length for c in q)


def euler_matrix(yaw, pitch, roll):
    """Turned about y by yaw, then x by pitch, then z by roll, in the ship's own axes (radians)."""
    cy, sy, cp, sp, cr, sr = (math.cos(yaw), math.sin(yaw), math.cos(pitch), math.sin(pitch), math.cos(roll),
                              math.sin(roll))
    ry = ((cy, 0, sy), (0, 1, 0), (-sy, 0, cy))
    rx = ((1, 0, 0), (0, cp, -sp), (0, sp, cp))
    rz = ((cr, -sr, 0), (sr, cr, 0), (0, 0, 1))
    return mul3(mul3(ry, rx), rz)


def heading(f):
    """The ship's yaw and pitch at frame f, along its way."""
    a, b = orbit_point(f - 1), orbit_point(f + 1)
    d = [b[c] - a[c] for c in range(3)]
    flat = math.hypot(d[0], d[2])
    return math.atan2(d[0], d[2]), 0.6 * math.atan2(-d[1], flat)


def transpose3(m):
    return tuple(tuple(m[j][i] for j in range(3)) for i in range(3))


def mul3(a, b):
    return tuple(tuple(sum(a[i][k] * b[k][j] for k in range(3)) for j in range(3)) for i in range(3))


def orbit_point(f):
    a = 2 * math.pi * f / LOOP
    return ORBIT_RADIUS * math.cos(a), ORBIT_Y, ORBIT_RADIUS * math.sin(a)


def orbit(carrier, turner):
    """The ship's keys: CARRIER (turned by UP_Z) goes round the logo, TURNER turns the ship along its way, banked into
    the turn; the ship's world turn is UP_Z x TURNER x UP_Z' (the body node under TURNER undoes UP_Z)."""
    frames = list(range(0, LOOP + 1, STEP))
    carrier.keys["translation"] = [(f, orbit_point(f)) for f in frames]
    rotations = []
    for f in frames:
        yaw, pitch = heading(f)
        turn = math.degrees(math.remainder(heading(f + 2)[0] - heading(f - 2)[0], 2 * math.pi)) / 4
        roll = math.radians(max(-20.0, min(20.0, -ROLL * turn)))
        world = euler_matrix(yaw, pitch, roll)
        rotations.append((f, quaternion_of(mul3(transpose3(UP_Z), mul3(world, UP_Z)))))
    turner.keys["rotation"] = rotations
    carrier.t = carrier.keys["translation"][0][1]
    turner.r = rotations[0][1]


# -- the logo ---------------------------------------------------------------------------------------------------


def logo_node(scene, logo):
    """The title's logo at ORBIT_LOGO, a billboard, bobbing up and down."""
    width, height, pixels = logo
    x, y, z, lw = ORBIT_LOGO
    tw, th = LOGO_TEXTURE
    px = bleed(disc_art.resize(pixels, width, height, tw, th), tw, th, rounds=3)
    scene.images["logo"] = (tw, th, quantize(px, tw, BITS["RGBA4"]), "RGBA4")
    scene.materials["logo"] = dict(image="logo", wrap=("clamp", "clamp"), alpha="BLEND", lit=False)
    node = scene.node("logo", t=(x, y, z), billboard=True)
    lh = lw * height / width
    node.mesh("logo").quad(-lw / 2, -lh / 2, lw / 2, lh / 2)
    node.keys["translation"] = [(f, (x, y + LOGO_BOB * math.sin(4 * math.pi * f / LOOP), z))
                                for f in range(0, LOOP + 1, STEP)]


def build(disc, logo):
    """The banner's scene from the disc; LOGO is the title's logo (width, height, RGBA)."""
    scene = Scene()
    ship(scene, disc)
    logo_node(scene, logo)
    return scene


# -- glTF -------------------------------------------------------------------------------------------------------

WRAP = {"clamp": 33071, "repeat": 10497, "mirror": 33648}


def write(scene, folder):
    """FOLDER/banner.gltf with banner.bin and a PNG file a picture, and banner.json for cgfx_banner.py."""
    folder.mkdir(parents=True, exist_ok=True)
    data = bytearray()
    views, accessors = [], []

    def accessor(blob, component, kind, count, target=None, bounds=None):
        while len(data) % 4:
            data.append(0)
        views.append(dict(buffer=0, byteOffset=len(data), byteLength=len(blob)))
        if target:
            views[-1]["target"] = target
        data.extend(blob)
        a = dict(bufferView=len(views) - 1, componentType=component, count=count, type=kind)
        if bounds:
            a["min"], a["max"] = bounds
        accessors.append(a)
        return len(accessors) - 1

    def floats(values, kind, target=None, bounds=False):
        flat = [c for v in values for c in v]
        b = None
        if bounds:
            n = len(values[0])
            b = ([min(v[i] for v in values) for i in range(n)], [max(v[i] for v in values) for i in range(n)])
        return accessor(struct.pack("<%df" % len(flat), *flat), 5126, kind, len(values), target, b)

    images = sorted(scene.images)
    for name in images:
        w, h, px, _ = scene.images[name]
        png.write(folder / ("%s.png" % name), w, h, px)
    materials = sorted(scene.materials)
    samplers, gl_materials = [], []
    for name in materials:
        m = scene.materials[name]
        samplers.append(dict(magFilter=9729, minFilter=9729, wrapS=WRAP[m["wrap"][0]], wrapT=WRAP[m["wrap"][1]]))
        g = dict(name=name, alphaMode=m["alpha"],
                 pbrMetallicRoughness=dict(baseColorTexture=dict(index=len(gl_materials)), metallicFactor=0.0,
                                           roughnessFactor=1.0))
        if m["alpha"] == "MASK":
            g["alphaCutoff"] = 0.5
        gl_materials.append(g)
    textures = [dict(source=images.index(scene.materials[name]["image"]), sampler=i)
                for i, name in enumerate(materials)]

    nodes, meshes, roots = [], [], []
    index_of = {id(n): i for i, n in enumerate(scene.nodes)}
    for node in scene.nodes:
        g = dict(name=node.name, translation=list(node.t), rotation=list(node.r), scale=list(node.s))
        if node.meshes:
            primitives = []
            for material, mesh in sorted(node.meshes.items()):
                vs = mesh.vertices
                attributes = dict(POSITION=floats([v[0] for v in vs], "VEC3", 34962, True),
                                  NORMAL=floats([v[1] for v in vs], "VEC3", 34962),
                                  TEXCOORD_0=floats([v[2] for v in vs], "VEC2", 34962))
                if len(vs) > 65535:
                    raise ValueError("%s: too many vertices" % node.name)
                indices = accessor(struct.pack("<%dH" % len(mesh.indices), *mesh.indices), 5123, "SCALAR",
                                   len(mesh.indices), 34963)
                primitives.append(dict(attributes=attributes, indices=indices, material=materials.index(material),
                                       mode=4))
            meshes.append(dict(name=node.name, primitives=primitives))
            g["mesh"] = len(meshes) - 1
        nodes.append(g)
        if node.parent is None:
            roots.append(index_of[id(node)])
        else:
            nodes[index_of[id(node.parent)]].setdefault("children", []).append(index_of[id(node)])

    channels, gl_samplers = [], []
    for i, node in enumerate(scene.nodes):
        for path, keys in sorted(node.keys.items()):
            times = accessor(struct.pack("<%df" % len(keys), *(f / FPS for f, _ in keys)), 5126, "SCALAR", len(keys),
                             bounds=([keys[0][0] / FPS], [keys[-1][0] / FPS]))
            values = floats([v for _, v in keys], "VEC4" if path == "rotation" else "VEC3")
            gl_samplers.append(dict(input=times, output=values, interpolation="LINEAR"))
            channels.append(dict(sampler=len(gl_samplers) - 1, target=dict(node=i, path=path)))

    gltf = dict(asset=dict(version="2.0", generator="soa-legends-3ds banner.py"), scene=0,
                scenes=[dict(nodes=roots)], nodes=nodes, meshes=meshes, materials=gl_materials, textures=textures,
                samplers=samplers, images=[dict(name=name, uri="%s.png" % name) for name in images],
                accessors=accessors, bufferViews=views,
                buffers=[dict(byteLength=len(data), uri="banner.bin")])
    if channels:
        gltf["animations"] = [dict(name="loop", channels=channels, samplers=gl_samplers)]
    (folder / "banner.bin").write_bytes(bytes(data))
    (folder / "banner.gltf").write_text(json.dumps(gltf, indent=1), encoding="ascii")
    length = math.sqrt(sum(c * c for c in LIGHT))
    side = dict(formats={name: scene.images[name][3] for name in images},
                lit=[name for name in materials if scene.materials[name]["lit"]],
                light=[c / length for c in LIGHT], ambient=AMBIENT,
                billboards=[node.name for node in scene.nodes if node.billboard])
    (folder / "banner.json").write_text(json.dumps(side, indent=1), encoding="ascii")
    vertices = sum(len(m.vertices) for n in scene.nodes for m in n.meshes.values())
    print("banner scene: %d nodes, %d vertices, %d materials, %d pictures, %d animated channels, %d KB of data" % (
        len(nodes), vertices, len(materials), len(images), len(channels), len(data) // 1024))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--disc", default=str(disc_art.DISC), help="the extracted disc (default build/disc-extract)")
    parser.add_argument("--out", default=str(Path(__file__).resolve().parents[2] / "build" / "cia" / "art" / "banner"))
    args = parser.parse_args()
    import cia  # the logo is cut the way the CIA's still pictures have it
    width, height, pixels, _ = cia.logo(args.disc)
    write(build(args.disc, (width, height, pixels)), Path(args.out))


if __name__ == "__main__":
    main()
