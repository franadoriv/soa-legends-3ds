#!/usr/bin/env python3
"""The portraits of the ships captains choose from (naval_ships.c), drawn from the models of the player's own disc, so
that no picture of the game is kept in the repository.

    python tools/naval/portraits.py DISC_FILES_FOLDER OUT.bin [--png FOLDER] [--only N,N]

OUT.bin, little-endian: "NSHP", u16 version (1), u16 count, then for each class u16 large width, large height, small
width, small height, u32 offset of the large picture, u32 offset of the small one; the pictures are RGBA, 8 bits each,
the alpha not multiplied into the colour, rows from the top.

A ship is the pieces of its scene's model file whose numbers are 0 to 99 (a captain's own ship) or 9000 to 9099 (the
scene's rival): the hull and what stands on it, each placed as the game places it (sb_ship_actors.c), in the first frame
of its idle motion where the game plays one.
"""
import argparse
import math
import multiprocessing
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "tools" / "3ds"), str(ROOT / "tools" / "build"), str(Path(__file__).resolve().parent)]
import disc_art  # noqa: E402
import ninja_model as ninja  # noqa: E402
import png  # noqa: E402
import raster  # noqa: E402

SHIPS = ROOT / "port" / "host" / "naval_ships.c"
LARGE = 152, 96
MARGIN = 3
TURN, RISE = 30.0, 12.0  # the eye: degrees round from the ship's side towards its bow, and up
DISTANCE = 4.0           # from the ship's middle, in radii of the ship
KEY = -0.45, 0.75, 0.62  # where the warm light comes from: right, up and towards the eye
KEY_LIGHT = 0.84, 0.78, 0.68
SKY, GROUND = (0.54, 0.57, 0.63), (0.36, 0.33, 0.32)  # the light from all round, from above and from below
PANE = 0.01              # how much deeper than it is a window's pane is taken to be, in radii of the ship
GAMMA = 1.35             # above 1: brighter, for the 3DS's screen

HULL = "sb_ship00"
ANIMATED = {HULL, "sb_gun", "sb_lgun", "sb_wing", "sb_rudder"}
FIXED = {"sb_other", "sb_window", "sb_fun"}


def classes():
    """(scene, whether the ship is the scene's rival) of each class, in naval_ships.c's order."""
    source = SHIPS.read_text(encoding="utf-8")
    table = source[source.index("naval_classes[NAVAL_SHIPS] = {"):]
    found = re.findall(r'^ {4}\{[^",{}]+, "(\w+)", ([01]),', table[:table.index("\n};")], re.M)
    count = re.search(r"NAVAL_SHIPS\s*=?\s*(\d+)", (ROOT / "port" / "host" / "naval_ships.h").read_text(encoding="utf-8"))
    if not found or (count and int(count.group(1)) != len(found)):
        raise ValueError("naval_ships.c: %d classes read" % len(found))
    return [(scene, rival == "1") for scene, rival in found]


def load(folder, name):
    """A file of the disc's files/ folder, whatever the case of its name, decompressed."""
    path = Path(folder)
    for part in name.split("/"):
        path = next((p for p in path.iterdir() if p.name.lower() == part.lower()), None) if path.is_dir() else None
        if path is None:
            raise FileNotFoundError("%s: not in %s" % (name, folder))
    data = path.read_bytes()
    return disc_art.aklz(data) if disc_art.is_aklz(data) else data


def matrix(position, degrees, scale=(1.0, 1.0, 1.0)):
    angles = [int(182.04445 * a) for a in degrees]
    return ninja.scale(ninja.rotate(ninja.translate(ninja.IDENTITY, position), angles, True), scale)


def triangles(mld, rival):
    """The ship's triangles (ninja_model.py's, in the hull's space), each with its texture's name."""
    data, first = mld.data, 9000 if rival else 0
    pieces, base = [], None
    for i, record in enumerate(mld.records):
        at = ninja.be32(data, 4) + i * 0x68
        kind = record["name"]
        if first <= ninja.be32(data, at + 4) < first + 100 and kind in ANIMATED | FIXED and record["models"]:
            place = struct.unpack_from(">9f", data, at + 0x44)
            motion = mld.motion(i) if kind in ANIMATED and record["motions"][:1] not in ([], [None]) else None
            pieces.append((i, kind, matrix(place[:3], place[3:6], place[6:]), motion))
            if kind == HULL:  # what stands on it follows its first object
                keys = motion.sample(0, 0.0) if motion else {}
                base = ninja.rotate(ninja.translate(ninja.IDENTITY, keys.get("pos", (0.0, 0.0, 0.0))),
                                    keys.get("ang", (0, 0, 0)), True)
    if base is None:
        raise ValueError("no hull")
    out = []
    for i, kind, place, motion in pieces:
        if mld.records[i]["models"][0] is None:
            continue
        tree = mld.model(i)
        world = ninja.IDENTITY if kind == HULL else ninja.mul(base, place)
        for t in tree.triangles([m and ninja.mul(world, m) for m in tree.world(motion, 0.0)]):
            if t["tex"] is not None:
                t["name"] = tree.texture_names[t["tex"]]
            out.append(t)
    if not out:
        raise ValueError("no triangles")
    return out


def textures(mld, names):
    out = {}
    for name in sorted(names):
        if name not in mld.textures:
            raise ValueError("texture %s: not in the file" % name)
        found = disc_art.gvr(mld.data, mld.textures[name])
        out[name] = raster.Texture(found["width"], found["height"], len(found["levels"]),
                                   lambda level, found=found: disc_art.decode(mld.data, found, level))
    return out


def dot(a, b):
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def camera():
    """The eye's axes in the ship's space (right, up, back): the bow, +z, to the right."""
    turn, rise = math.radians(TURN), math.radians(RISE)
    back = (-math.cos(turn) * math.cos(rise), math.sin(rise), math.sin(turn) * math.cos(rise))
    right = ninja.normalize((back[2], 0.0, -back[0]))
    up = (back[1] * right[2] - back[2] * right[1], back[2] * right[0] - back[0] * right[2],
          back[0] * right[1] - back[1] * right[0])
    return right, up, back


def draw(tris, images):
    """The ship on a canvas, filling it but for the margin."""
    right, up, back = camera()
    key = ninja.normalize(tuple(KEY[0] * right[i] + KEY[1] * up[i] + KEY[2] * back[i] for i in range(3)))
    points = {p for t in tris for p in t["pos"]}
    middle = [(min(p[i] for p in points) + max(p[i] for p in points)) / 2 for i in range(3)]
    away = DISTANCE * max(math.dist(p, middle) for p in points)
    seen = {}
    for p in points:
        q = tuple(p[i] - middle[i] for i in range(3))
        w = 1 / (away - dot(q, back))
        seen[p] = dot(q, right) * w, -dot(q, up) * w, w
    lights = {}
    faces, clear, panes = [], [], []
    for t in tris:
        a, b, c = (seen[p] for p in t["pos"])
        # The game draws both sides of everything here (its culling is off): a sail is one sheet.
        away_side = (b[0] - a[0]) * (c[1] - a[1]) - (c[0] - a[0]) * (b[1] - a[1]) >= 0
        verts = []
        for p, n, uv in zip((a, b, c), t["nrm"], t["uv"]):
            if away_side:
                n = tuple(-v for v in n)
            if n not in lights:
                lit, high = max(0.0, dot(n, key)), 0.5 + 0.5 * n[1]
                lights[n] = tuple(GROUND[i] + (SKY[i] - GROUND[i]) * high + KEY_LIGHT[i] * lit for i in range(3))
            light = (1.0, 1.0, 1.0) if t["flags"] & 1 else lights[n]
            verts.append((p, uv, tuple(light[i] * t["diffuse"][i] / 255 for i in range(3))))
        attr = t["attr"]
        wrap = (raster.CLAMP if attr & 0x2000 else raster.MIRROR if attr & 0x8000 else raster.REPEAT,
                raster.CLAMP if attr & 0x1000 else raster.MIRROR if attr & 0x4000 else raster.REPEAT)
        image = images[t["name"]] if t["tex"] is not None else raster.WHITE
        near = a[2] + b[2] + c[2]
        if not t["alpha"]:
            faces.append((-near, len(faces), verts, image, wrap, None))
        elif t["diffuse"][3] == 255:
            clear.append((near, len(clear), verts, image, wrap, 1.0))
        else:  # a pane, just behind the holes of a wall, which it cuts through here and there
            panes.append((near, len(panes), verts, image, wrap, t["diffuse"][3] / 255, PANE / DISTANCE))
    # What is opaque from the nearest, so that what it hides is not shaded; the rest from the farthest.
    order = [f for group in (faces, clear, panes) for f in sorted(group, key=lambda f: f[:2])]

    def paint(zoom, x, y):
        canvas = raster.Canvas(*LARGE)
        for _, _, verts, *paint_with in order:
            canvas.triangle(*((p[0] * zoom + x, p[1] * zoom + y, p[2]) + uv + light for p, uv, light in verts),
                            *paint_with)
        return canvas

    # First by the corners of its triangles, then by what shows, for a sail's corners may be clear.
    n = raster.SAMPLES
    room = [(size - 2 * MARGIN) * n for size in LARGE]
    centre = [size * n / 2 for size in LARGE]
    box = [f(seen[p][i] for t in tris for p in t["pos"]) for f, i in ((min, 0), (min, 1), (max, 0), (max, 1))]
    zoom, x, y = 1.0, 0.0, 0.0
    for _ in range(8):
        grow = min((room[0] - 1) / (box[2] - box[0]), (room[1] - 1) / (box[3] - box[1]))
        x, y = (x - (box[0] + box[2]) / 2) * grow + centre[0], (y - (box[1] + box[3]) / 2) * grow + centre[1]
        zoom *= grow
        canvas = paint(zoom, x, y)
        box = canvas.bounds()
        inside = all(box[i] >= centre[i] - room[i] / 2 and box[i + 2] <= centre[i] + room[i] / 2 for i in (0, 1))
        if inside and min(room[0] - (box[2] - box[0]), room[1] - (box[3] - box[1])) < n:
            break
    return canvas


def portrait(job):
    folder, scene, rival = job
    try:
        mld = ninja.Mld(load(folder, "field/a%s.mld" % scene))
        tris = triangles(mld, rival)
        canvas = draw(tris, textures(mld, {t["name"] for t in tris if t["tex"] is not None}))
    except (ValueError, IndexError, KeyError, struct.error, OSError) as error:
        raise RuntimeError("the ship of scene %s (%s): %s" % (scene, "rival" if rival else "own", error))
    curve = [round(255 * (i / 255) ** (1 / GAMMA)) for i in range(256)]
    return canvas.picture(1, curve), canvas.picture(2, curve)


def write(disc, out, ships, jobs=None):
    """The file of these classes' pictures; returns the pictures."""
    small = LARGE[0] // 2, LARGE[1] // 2
    with multiprocessing.Pool(jobs) as pool:
        pictures = pool.map(portrait, [(str(disc), scene, rival) for _, (scene, rival) in ships], 1)
    at = 8 + 16 * len(pictures)
    head, body = struct.pack("<4sHH", b"NSHP", 1, len(pictures)), b""
    for large, little in pictures:
        head += struct.pack("<4H2I", *LARGE, *small, at + len(body), at + len(body) + len(large))
        body += large + little
    out = Path(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_bytes(head + body)
    print("%s: %d ships, %d bytes" % (out, len(pictures), len(head + body)))
    return pictures


def pack(disc, folder):
    """For the packagers (tools/3ds): FOLDER/ships.bin, made when it is missing or older than these tools. Returns its name."""
    out = Path(folder) / "ships.bin"
    sources = [Path(__file__), Path(__file__).with_name("raster.py"), SHIPS]
    if not out.is_file() or out.stat().st_mtime < max(source.stat().st_mtime for source in sources):
        write(disc, out, list(enumerate(classes())))
    return out.name


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("disc", help="the extracted disc's files/ folder")
    parser.add_argument("out", help="the file to write")
    parser.add_argument("--png", help="also write each picture there, to look at")
    parser.add_argument("--only", help="only these classes (numbers from 0): the file then holds just them")
    parser.add_argument("--jobs", type=int, default=None, help="ships drawn at once (default: one a processor)")
    args = parser.parse_args()
    ships = list(enumerate(classes()))
    if args.only:
        ships = [ships[int(n)] for n in args.only.split(",")]
    small = LARGE[0] // 2, LARGE[1] // 2
    try:
        pictures = write(args.disc, args.out, ships, args.jobs)
    except RuntimeError as error:
        sys.exit("portraits.py: %s" % error)
    if args.png:
        folder = Path(args.png)
        folder.mkdir(parents=True, exist_ok=True)
        for (n, _), (large, little) in zip(ships, pictures):
            png.write(folder / ("ship-%02d.png" % n), *LARGE, large)
            png.write(folder / ("ship-%02d-small.png" % n), *small, little)


if __name__ == "__main__":
    main()
