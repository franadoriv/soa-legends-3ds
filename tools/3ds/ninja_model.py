#!/usr/bin/env python3
"""The game's Ninja chunk models (NJCM in MLD files), read from the user's disc for the port's own pictures (the HOME
Menu banner): the object tree, its rest pose, the strips as triangles with their texture coordinates and textures.

    python tools/3ds/ninja_model.py FILE                 # the file's records: objects, models, triangles, textures
    python tools/3ds/ninja_model.py FILE RECORD [MODEL]  # one model's objects and textures

The rules are those of the game's Ninja library: an MLD holds records (0x68 bytes: the model list at +0x14, the motion
list at +0x1C, a name at +0x24) and a texture directory (its offset at +0x10); a model block holds the NJCM chunk (its
offset at +0, the block's size at +4) and the NJTL texture list (offset at +8). Pointers inside a chunk count from its
payload, 0 is none. An object is 0x34 bytes: flags, model, position, angles (65536 a turn), scale, child, sibling (a
quaternion's w at +0x34 when flags & 0x400). Its matrix is the parent's times translate, rotate (Z, Y, X; with flag
0x20 Y, X, Z) and scale; flags 1, 2 and 4 leave each of those out, 8 does not draw the model, 0x10 skips the children.
The models of a tree write one shared vertex buffer in walk order (rigid chunks overwrite their slots with the
transformed vertex, weighted ones add with their weight); the strips then read it.
"""
import argparse
import math
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import disc_art  # noqa: E402

ANGLE = 2 * math.pi / 65536
IDENTITY = ((1.0, 0.0, 0.0, 0.0), (0.0, 1.0, 0.0, 0.0), (0.0, 0.0, 1.0, 0.0))
WORDS = {0x20: 4, 0x21: 8, 0x22: 3, 0x23: 4, 0x24: 4, 0x25: 4, 0x26: 4, 0x27: 4, 0x28: 4, 0x29: 6, 0x2A: 7, 0x2B: 7,
         0x2C: 7, 0x2D: 7, 0x2E: 7, 0x2F: 7, 0x30: 4, 0x31: 5, 0x32: 5}


def be32(d, o):
    return struct.unpack_from(">I", d, o)[0]


def be16(d, o):
    return struct.unpack_from(">H", d, o)[0]


def s16(d, o):
    return struct.unpack_from(">h", d, o)[0]


def f32(d, o):
    return struct.unpack_from(">f", d, o)[0]


def vec3(d, o):
    return struct.unpack_from(">3f", d, o)


def cstr(b):
    return b.split(b"\0", 1)[0].decode("latin-1")


def chunk(data, at):
    """A Ninja chunk: its tag and payload (the length after the tag is big endian here)."""
    length = be32(data, at + 4)
    return data[at:at + 4], data[at + 8:at + 8 + length]


# -- the MLD container ------------------------------------------------------------------------------------------


class Mld:
    def __init__(self, data):
        self.data = data
        count, table = be32(data, 0), be32(data, 4)
        if table < 0x14 or count > 65535 or table + count * 0x68 > len(data):
            raise ValueError("not an MLD file")
        self.records = []
        for i in range(count):
            at = table + i * 0x68
            self.records.append(dict(name=cstr(data[at + 0x24:at + 0x44]), models=self._list(be32(data, at + 0x14)),
                                     motions=self._list(be32(data, at + 0x1C))))
        self.textures = {}  # name -> offset of its GVRT chunk
        directory = be32(data, 0x10)
        if directory and directory < len(data):
            n = be32(data, directory)
            at = directory + 4 + n * 0x2C
            while at < len(data) and data[at] == 0:
                at += 1
            for i in range(n):
                record = directory + 4 + i * 0x2C
                size = be32(data, record + 0x28)
                found = data.find(b"GVRT", at, at + size)
                if found >= 0:
                    self.textures.setdefault(cstr(data[record:record + 0x1C]), found)
                at += size

    def _list(self, at):
        if not at:
            return []
        return [be32(self.data, at + 4 + 4 * i) or None for i in range(be32(self.data, at))]

    def model(self, record, index=0):
        """A record's model block as a Tree, with the names of its textures."""
        at = self.records[record]["models"][index]
        if at is None:
            raise ValueError("record %d has no model %d" % (record, index))
        njcm, tex = be32(self.data, at), be32(self.data, at + 8)
        tag, payload = chunk(self.data, at + njcm)
        if tag != b"NJCM":
            raise ValueError("record %d model %d: %r, not NJCM" % (record, index, tag))
        names = []
        if tex:
            tag, njtl = chunk(self.data, at + tex)
            entries, n = be32(njtl, 0), be32(njtl, 4)
            names = [cstr(njtl[be32(njtl, entries + 12 * i):][:64]) for i in range(n)]
        return Tree(payload, names)

    def motion(self, record, index=0):
        at = self.records[record]["motions"][index]
        if at is None:
            raise ValueError("record %d has no motion %d" % (record, index))
        tag, payload = chunk(self.data, at)
        if tag != b"NMDM":
            raise ValueError("record %d motion %d: %r, not NMDM" % (record, index, tag))
        return Motion(payload)

    def texture(self, name):
        """A texture of the file's directory by name: (width, height, RGBA bytes), or None."""
        at = self.textures.get(name)
        if at is None:
            return None
        return disc_art.decode(self.data, disc_art.gvr(self.data, at))


# -- the NJCM tree ----------------------------------------------------------------------------------------------


class Node:
    pass


class Tree:
    def __init__(self, d, texture_names=()):
        self.d, self.texture_names = d, list(texture_names)
        self.nodes, self.models, model_at, node_at = [], [], {}, {}
        work = [(0, None)]
        while work:  # pre-order: an object, its child's subtree, then its sibling
            at, parent = work.pop()
            if at in node_at:
                raise ValueError("object 0x%X met twice" % at)
            n = Node()
            n.flags = be32(d, at)
            n.pos, n.scl = vec3(d, at + 8), vec3(d, at + 0x20)
            n.ang = struct.unpack_from(">3i", d, at + 0x14)
            n.quat = struct.unpack_from(">3f", d, at + 0x14) + ((f32(d, at + 0x34) if n.flags & 0x400 else 1.0),)
            n.child = n.sibling = None
            model = be32(d, at + 4)
            if model:
                if model not in model_at:
                    model_at[model] = len(self.models)
                    vlist, plist = be32(d, model), be32(d, model + 4)
                    self.models.append(dict(vertex=self._vertex_list(vlist) if vlist else [],
                                            poly=self._poly_list(plist) if plist else []))
                n.model = model_at[model]
            else:
                n.model = None
            n.index = len(self.nodes)
            node_at[at] = n.index
            self.nodes.append(n)
            if parent is not None:
                p, is_child = parent
                if is_child:
                    self.nodes[p].child = n.index
                else:
                    self.nodes[p].sibling = n.index
            if be32(d, at + 0x30):
                work.append((be32(d, at + 0x30), (n.index, False)))
            if be32(d, at + 0x2C):
                work.append((be32(d, at + 0x2C), (n.index, True)))
        self.parents = [None] * len(self.nodes)
        for n in self.nodes:
            if n.child is not None:
                self.parents[n.child] = n.index
            if n.sibling is not None:
                self.parents[n.sibling] = self.parents[n.index]

    def _vertex_list(self, at):
        d, out = self.d, []
        while True:
            w = be32(d, at)
            if w & 0xFF == 0xFF:
                return out
            h = be32(d, at + 4)
            kind, size, count, index = w & 0xFF, w >> 16, h >> 16, h & 0xFFFF
            per = WORDS.get(kind)
            if per is None or size - 1 != count * per:
                raise ValueError("vertex chunk 0x%02X at 0x%X does not fit" % (kind, at))
            verts = []
            for i in range(count):
                b = at + 8 + i * per * 4
                v = dict(pos=vec3(d, b), nrm=None, color=None, nf=None)
                if kind == 0x21:
                    v["nrm"] = vec3(d, b + 16)
                elif kind == 0x23:
                    v["color"] = be32(d, b + 12)
                elif kind == 0x25:
                    v["nf"] = be32(d, b + 12)
                elif kind == 0x29 or kind == 0x2B or 0x2D <= kind <= 0x2F:
                    v["nrm"] = vec3(d, b + 12)
                elif kind == 0x2A:
                    v["nrm"], v["color"] = vec3(d, b + 12), be32(d, b + 24)
                elif kind == 0x2C:
                    v["nrm"], v["nf"] = vec3(d, b + 12), be32(d, b + 24)
                verts.append(v)
            out.append(dict(kind=kind, flags=(w >> 8) & 0x7F, index=index, verts=verts))
            at += 4 * (size + 1)

    def _poly_list(self, at):
        d, out = self.d, []
        while True:
            c = be16(d, at)
            at += 2
            if c == 0xFF:
                return out
            kind = c & 0xFF
            if kind < 8:
                if kind in (1, 4, 5):
                    out.append(dict(type={1: "blend", 4: "store", 5: "draw"}[kind], value=c >> 8))
            elif kind < 0x10:
                out.append(dict(type="texture", attr=c, tex=be16(d, at)))
                at += 2
                if be16(d, at) & 0x18:  # fn_80287610 skips 8 halfwords then
                    at += 16
            elif kind < 0x40:
                length, flags, p, colours = s16(d, at), kind - 0x10, at + 2, {}
                for bit, name in ((1, "diffuse"), (2, "ambient"), (4, "specular")):
                    if flags & bit:
                        a, b = be16(d, p), be16(d, p + 2)
                        colours[name] = (b >> 8, a & 255, a >> 8, b & 255)
                        p += 4
                out.append(dict(type="material", attr=c, **colours))
                at += 2 + 2 * length
            else:
                size, head = be16(d, at), be16(d, at + 2)
                end = at + 2 * (size + 1)
                if kind <= 0x42:
                    uvs = head >> 14
                    per = (1 if kind == 0x40 else 3) + uvs
                    p, strips = at + 4, []
                    for _ in range(head & 0x3FFF):
                        length = s16(d, p)
                        p += 2
                        verts = []
                        for _ in range(abs(length)):
                            uv = (0, 0) if kind == 0x40 else (s16(d, p + 2), s16(d, p + 4))
                            verts.append((be16(d, p),) + uv)
                            p += 2 * per
                        strips.append((length < 0, verts))
                    out.append(dict(type="strip", kind=kind, flags=c >> 8, strips=strips))
                at = end

    # -- the rest pose and the triangles ---------------------------------------------------------------------

    def local(self, n):
        """An object's own matrix in the walk without a motion (fn_80288DE4)."""
        m, f = IDENTITY, n.flags
        if f & 7 != 7:
            if not f & 1:
                m = translate(m, n.pos)
            if not f & 2:
                m = quaternion(m, n.quat) if f & 0x400 else rotate(m, n.ang, bool(f & 0x20))
            if not f & 4:
                m = scale(m, n.scl)
        return m

    def motion_records(self):
        """Each object's record in a motion: walk order, objects with flag 0x40 having none."""
        out, count = [None] * len(self.nodes), 0

        def walk(i):
            nonlocal count
            while i is not None:
                n = self.nodes[i]
                if not n.flags & 0x40:
                    out[i] = count
                    count += 1
                if n.child is not None:
                    walk(n.child)
                i = n.sibling

        walk(0)
        return out

    def motion_local(self, n, keys):
        """An object's matrix in the motion walk (fn_802954EC): the keys where the motion has them, the object's
        own values elsewhere, flags 1, 2 and 4 not looked at."""
        m = translate(IDENTITY, keys.get("pos", n.pos))
        if "quat" in keys:
            m = quaternion(m, keys["quat"])
        elif "ang" in keys:
            m = rotate(m, keys["ang"], bool(n.flags & 0x20))
        else:
            m = quaternion(m, n.quat) if n.flags & 0x400 else rotate(m, n.ang, bool(n.flags & 0x20))
        return scale(m, keys.get("scl", n.scl))

    def world(self, motion=None, frame=0.0):
        """Every object's matrix in the rest pose, or at a frame of a motion (objects whose parent skips its
        children get none)."""
        out = [None] * len(self.nodes)
        records = self.motion_records() if motion else None

        def walk(i, parent):
            while i is not None:
                n = self.nodes[i]
                if motion:
                    r = records[i]
                    local = self.motion_local(n, motion.sample(r, frame) if r is not None else {})
                else:
                    local = self.local(n)
                out[i] = mul(parent, local)
                if not n.flags & 0x10 and n.child is not None:
                    walk(n.child, out[i])
                i = n.sibling

        walk(0, IDENTITY)
        return out

    def triangles(self, matrices=None):
        """The strips of the drawn models as triangles, in world space: dicts of owner (the object whose model drew
        it), pos, nrm, uv and color (three each), writers (the objects whose vertex chunks wrote the three
        vertices; -1 for a blend of several), tex (the texture's index, or None), attr (the texture chunk's wrap
        bits), diffuse, flags (the strip chunk's: 8 alpha, 0x10 both sides) and alpha (strip flag 8)."""
        matrices = matrices or self.world()
        buf, cache, tris, state = {}, {}, [], dict(tex=None, attr=0)

        def polys(owner, chunks):
            diffuse = (255, 255, 255, 255)
            for i, c in enumerate(chunks):
                t = c["type"]
                if t == "store":
                    cache[c["value"]] = chunks[i + 1:]
                    return
                if t == "draw" and c["value"] in cache:
                    polys(owner, cache[c["value"]])
                elif t == "texture":
                    state["tex"], state["attr"] = c["tex"] & 0x1FFF, c["attr"]
                elif t == "material" and "diffuse" in c:
                    diffuse = c["diffuse"]
                elif t == "strip":
                    scale_uv = 1024.0 if c["kind"] == 0x42 else 256.0
                    for reversed_, verts in c["strips"]:
                        vs = []
                        for index, u, v in verts:
                            e = buf.get(index, ((0.0, 0.0, 0.0), (0.0, 1.0, 0.0), None, None))
                            vs.append((e[0], e[1], e[2], (u / scale_uv, v / scale_uv), e[3]))
                        for k in range(2, len(vs)):
                            a, b = (k - 2, k - 1) if (k % 2 == 0) != reversed_ else (k - 1, k - 2)
                            tri = (vs[a], vs[b], vs[k])
                            tris.append(dict(owner=owner, pos=[x[0] for x in tri], nrm=[x[1] for x in tri],
                                             color=[x[2] for x in tri], uv=[x[3] for x in tri],
                                             writers=[x[4] for x in tri],
                                             tex=state["tex"] if c["kind"] != 0x40 else None, attr=state["attr"],
                                             diffuse=diffuse, flags=c["flags"], alpha=bool(c["flags"] & 8)))

        def model(owner, index, m):
            md = self.models[index]
            for vc in md["vertex"]:
                for i, v in enumerate(vc["verts"]):
                    p = point(m, v["pos"])
                    nrm = normalize(vector(m, v["nrm"])) if v["nrm"] else (0.0, 1.0, 0.0)
                    color = argb(v["color"]) if v["color"] is not None else None
                    if v["nf"] is not None and vc["kind"] in (0x25, 0x2C):
                        slot, w = vc["index"] + (v["nf"] & 0xFFFF), (v["nf"] >> 16) / 255.0
                        if vc["flags"] == 0 or slot not in buf:
                            buf[slot] = (tuple(c * w for c in p), tuple(c * w for c in nrm), None, owner)
                        else:
                            old = buf[slot]
                            buf[slot] = (tuple(old[0][k] + p[k] * w for k in range(3)),
                                         tuple(old[1][k] + nrm[k] * w for k in range(3)), None, -1)
                    else:
                        buf[vc["index"] + i] = (p, nrm, color, owner)
            polys(owner, md["poly"])

        def walk(i):
            while i is not None:
                n = self.nodes[i]
                if not n.flags & 8 and n.model is not None and matrices[i] is not None:
                    model(i, n.model, matrices[i])
                if not n.flags & 0x10 and n.child is not None:
                    walk(n.child)
                i = n.sibling

        walk(0)
        return tris


# -- NMDM motions -----------------------------------------------------------------------------------------------


class Motion:
    """A Ninja motion (NJS_MOTION): its data at +0, the frame count at +4, the type at +8 (channels: 1 position,
    2 angles, 0x20 16-bit angles, 0x2000 quaternion, 4 scale) and at +0x0A the channels a record has (0xC0: splines for
    vectors). One record per object in walk order, objects with flag 0x40 having none: the channels' key tables, then
    their key counts. Angle keys go by their whole 32-bit difference (the game sets fn_802947CC(1))."""

    def __init__(self, payload):
        d = self.d = payload
        self.mdata, self.frames = be32(d, 0), be32(d, 4)
        self.kind, inp = be16(d, 8), be16(d, 10)
        self.channels, self.spline = inp & ~0xC0 & 0xFFFF, bool(inp & 0xC0)
        if not 0 < self.channels <= 16:
            raise ValueError("motion with %d channels" % self.channels)

    def _table(self, record, ch):
        base = self.mdata + record * self.channels * 8
        keys, count = be32(self.d, base + 4 * ch), be32(self.d, base + 4 * self.channels + 4 * ch)
        return (keys, count) if keys and count else None

    def _search(self, table, stride, count, t, frame16=False):
        d = self.d

        def frame(i):
            return be16(d, table + i * stride) if frame16 else be32(d, table + i * stride)

        key = 0 if t <= 0 else int(t)
        lo, hi = 0, count
        while hi - lo > 1:
            mid = (lo + hi) >> 1
            if key >= frame(mid):
                lo = mid
            else:
                hi = mid
        nxt = lo + 1 if lo + 1 < count else 0
        fa = frame(lo)
        if frame16:
            delta = ((frame(nxt) + 0x8000) & 0xFFFF) - ((fa + 0x8000) & 0xFFFF)
        else:
            delta = ((frame(nxt) - fa + 0x80000000) & 0xFFFFFFFF) - 0x80000000
        frac = (t - fa) / delta if delta > 0 else t - fa
        return table + lo * stride, table + nxt * stride, frac, lo

    def _vector(self, table, count, t):
        d = self.d
        if self.spline:  # fn_80293F20: cyclic Catmull-Rom over the keys i-1, i, i+1, i+2
            lo_at, _, _, i = self._search(table, 16, count, t)
            k = [table + ((i + j) % count) * 16 for j in (count - 1, 0, 1, 2)]
            kf = be32(d, k[1])
            delta = ((be32(d, k[2]) - kf + 0x80000000) & 0xFFFFFFFF) - 0x80000000
            u = (t - kf) / (delta if delta > 0 else 1.0)
            u2, u3 = u * u, u * u * u
            b = (0.5 * ((-u3 + 2 * u2) - u), 1 + (1.5 * u3 - 2.5 * u2), 0.5 * u + (-1.5 * u3 + 2 * u2), 0.5 * (u3 - u2))
            return tuple(sum(b[j] * f32(d, k[j] + 4 + 4 * c) for j in range(4)) for c in range(3))
        lo, hi, frac, _ = self._search(table, 16, count, t)
        return tuple(f32(d, lo + 4 + 4 * c) + frac * (f32(d, hi + 4 + 4 * c) - f32(d, lo + 4 + 4 * c))
                     for c in range(3))

    def animated(self, record):
        """Which of a record's channels have keys: a set of 'pos', 'rot', 'scl'."""
        out, ch = set(), 0
        for bit, name in ((1, "pos"), (2 | 0x20 | 0x2000, "rot"), (4, "scl")):
            if self.kind & bit:
                if self._table(record, ch):
                    out.add(name)
                ch += 1
        return out

    def sample(self, record, t):
        """A record's keys at frame t: dict of pos (3 floats), ang (3 ints) or quat (x, y, z, w), scl."""
        d, out, ch = self.d, {}, 0
        if self.kind & 1:
            found = self._table(record, ch)
            ch += 1
            if found:
                out["pos"] = self._vector(found[0], found[1], t)
        if self.kind & 2:
            found = self._table(record, ch)
            ch += 1
            if found:  # fn_80294360
                lo, hi, frac, _ = self._search(found[0], 16, found[1], t)
                ang = []
                for c in range(3):
                    a, b = (struct.unpack_from(">i", d, at + 4 + 4 * c)[0] for at in (lo, hi))
                    diff = ((b - a + 0x80000000) & 0xFFFFFFFF) - 0x80000000
                    ang.append(int(frac * diff + a))
                out["ang"] = tuple(ang)
        elif self.kind & 0x20:
            found = self._table(record, ch)
            ch += 1
            if found:  # fn_80294210: a 16-bit frame and three 16-bit angles
                lo, hi, frac, _ = self._search(found[0], 8, found[1], t, True)
                ang = []
                for c in range(3):
                    a, b = s16(d, lo + 2 + 2 * c), s16(d, hi + 2 + 2 * c)
                    diff = ((b - a + 0x8000) & 0xFFFF) - 0x8000
                    v = int(frac * diff + a)
                    ang.append(((v + 0x8000) & 0xFFFF) - 0x8000)
                out["ang"] = tuple(ang)
        elif self.kind & 0x2000:
            found = self._table(record, ch)
            ch += 1
            if found:
                lo, hi, frac, _ = self._search(found[0], 20, found[1], t)
                out["quat"] = slerp(struct.unpack_from(">4f", d, lo + 4), struct.unpack_from(">4f", d, hi + 4), frac)
        if self.kind & 4:
            found = self._table(record, ch)
            if found:
                out["scl"] = self._vector(found[0], found[1], t)
        return out


def slerp(a, b, t):
    cos = sum(a[i] * b[i] for i in range(4))
    if cos < 0:
        cos, b = -cos, tuple(-v for v in b)
    if cos > 0.9999:
        wa, wb = 1 - t, t
    else:
        theta = math.acos(min(1.0, cos))
        s = math.sin(theta)
        wa, wb = math.sin((1 - t) * theta) / s, math.sin(t * theta) / s
    return tuple(wa * a[i] + wb * b[i] for i in range(4))


def argb(c):
    return (c >> 16 & 255, c >> 8 & 255, c & 255, c >> 24 & 255)


def mul(a, b):
    return tuple(tuple(a[r][0] * b[0][c] + a[r][1] * b[1][c] + a[r][2] * b[2][c] + (a[r][3] if c == 3 else 0.0)
                       for c in range(4)) for r in range(3))


def point(m, p):
    return tuple(m[r][0] * p[0] + m[r][1] * p[1] + m[r][2] * p[2] + m[r][3] for r in range(3))


def vector(m, p):
    return tuple(m[r][0] * p[0] + m[r][1] * p[1] + m[r][2] * p[2] for r in range(3))


def normalize(v):
    length = math.sqrt(sum(c * c for c in v)) or 1.0
    return tuple(c / length for c in v)


def inverse(m):
    """The inverse of an affine matrix."""
    a = [list(row) for row in m]
    c00 = a[1][1] * a[2][2] - a[1][2] * a[2][1]
    c01 = a[1][2] * a[2][0] - a[1][0] * a[2][2]
    c02 = a[1][0] * a[2][1] - a[1][1] * a[2][0]
    det = a[0][0] * c00 + a[0][1] * c01 + a[0][2] * c02
    inv = [[c00, a[0][2] * a[2][1] - a[0][1] * a[2][2], a[0][1] * a[1][2] - a[0][2] * a[1][1]],
           [c01, a[0][0] * a[2][2] - a[0][2] * a[2][0], a[0][2] * a[1][0] - a[0][0] * a[1][2]],
           [c02, a[0][1] * a[2][0] - a[0][0] * a[2][1], a[0][0] * a[1][1] - a[0][1] * a[1][0]]]
    out = []
    for r in range(3):
        row = [inv[r][c] / det for c in range(3)]
        out.append(tuple(row) + (-(row[0] * a[0][3] + row[1] * a[1][3] + row[2] * a[2][3]),))
    return tuple(out)


def rot(axis, a):
    s, c = math.sin(a * ANGLE), math.cos(a * ANGLE)
    if axis == 0:
        return ((1.0, 0.0, 0.0, 0.0), (0.0, c, -s, 0.0), (0.0, s, c, 0.0))
    if axis == 1:
        return ((c, 0.0, s, 0.0), (0.0, 1.0, 0.0, 0.0), (-s, 0.0, c, 0.0))
    return ((c, -s, 0.0, 0.0), (s, c, 0.0, 0.0), (0.0, 0.0, 1.0, 0.0))


def translate(m, v):
    return mul(m, ((1.0, 0.0, 0.0, v[0]), (0.0, 1.0, 0.0, v[1]), (0.0, 0.0, 1.0, v[2])))


def scale(m, v):
    return mul(m, ((v[0], 0.0, 0.0, 0.0), (0.0, v[1], 0.0, 0.0), (0.0, 0.0, v[2], 0.0)))


def rotate(m, a, zxy):
    """njRotateEx: Z, Y, X; with eval flag 0x20, Y, X, Z."""
    if not zxy and a[2]:
        m = mul(m, rot(2, a[2]))
    if a[1]:
        m = mul(m, rot(1, a[1]))
    if a[0]:
        m = mul(m, rot(0, a[0]))
    if zxy and a[2]:
        m = mul(m, rot(2, a[2]))
    return m


def quaternion(m, q):
    x, y, z, w = q
    return mul(m, ((1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y), 0.0),
                   (2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x), 0.0),
                   (2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y), 0.0)))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("file", help="an MLD file of the disc (a path under files/)")
    parser.add_argument("record", type=int, nargs="?")
    parser.add_argument("model", type=int, nargs="?", default=0)
    parser.add_argument("--disc", default=str(disc_art.DISC))
    args = parser.parse_args()
    mld = Mld(disc_art.load(args.file, args.disc))
    if args.record is None:
        for i, r in enumerate(mld.records):
            for j, at in enumerate(r["models"]):
                if at is None:
                    continue
                try:
                    tree = mld.model(i, j)
                    tris = tree.triangles()
                    print("%3d.%d %-24s objects %4d models %4d triangles %5d textures %s" % (
                        i, j, r["name"], len(tree.nodes), len(tree.models), len(tris),
                        ",".join(tree.texture_names)[:80]))
                except (ValueError, struct.error) as error:
                    print("%3d.%d %-24s %s" % (i, j, r["name"], error))
        print("texture directory: %d" % len(mld.textures))
        return
    tree = mld.model(args.record, args.model)
    world = tree.world()
    tris = tree.triangles(world)
    owned = {}
    for t in tris:
        owned[t["owner"]] = owned.get(t["owner"], 0) + 1
    for n in tree.nodes:
        m = world[n.index]
        print("%3d parent %4s flags %04X model %4s pos %8.2f %8.2f %8.2f ang %6d %6d %6d triangles %4d at %s" % (
            n.index, tree.parents[n.index], n.flags, n.model, *n.pos, *n.ang, owned.get(n.index, 0),
            "%.1f %.1f %.1f" % (m[0][3], m[1][3], m[2][3]) if m else "-"))
    for i, name in enumerate(tree.texture_names):
        found = mld.texture(name)
        print("texture %d %s %s" % (i, name, "%dx%d" % found[:2] if found else "not in this file"))


if __name__ == "__main__":
    main()
