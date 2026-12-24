#!/usr/bin/env python3
"""Build the program (soal.cia) and its add-on data (soal-data.cia) from the user's own disc.

    python tools/3ds/cia.py                      # install both once, then only the program
    python tools/3ds/cia.py --single             # put the disc inside soal.cia instead
    python tools/3ds/cia.py --disc FOLDER --out FILE.cia
    python tools/3ds/cia.py --sd-disc sdmc:/3ds/soal/disc   # build/cia/soal-sd.cia, a few MB, for development: the
                                                            # disc read from the SD card, where run.py --ftp puts it
    python tools/3ds/cia.py --languages build/lang/files    # also soal-lang.cia: the European disc's languages

Needs the program built (python3 tools/build/build_arm.py --3ds, in WSL) and the disc extracted (README.md, Building).
The data title holds the disc's executable, header and files. The program holds the settings (settings.txt:
the memory card in sdmc:/3ds/soal/play.raw, stereo by the 3D slider, no remote control server: it is
the title to play; --set SOAL_REMOTE=1 for one to drive from the PC) and the port's own pictures. Its icon, banner and
banner tune are made from the disc's own art (disc_art.py), so they too stay out of the repository: the banner is the
animated 3D scene of banner.py (the logo, and the Little Jack going round it and out of the screen), or with
--still-banner one picture of the logo over a sky. The --sd-disc title, for development, has the remote control server
and the still banner.

The title's description is tools/3ds/cia.rsf. makerom (Project_CTR), bannertool and pycgfx (the banner's converter,
with the Python packages it needs in build/tools-ext/venv) are fetched into build/tools-ext/ at the first run, each
checked against the digest below; they run in WSL on Windows (or here, on Linux).

With --languages (the pack tools/3ds/lang_pack.py makes from the player's European disc), the languages go into an
add-on title of their own, soal-lang.cia, installed once beside the data (with --single, into soal.cia). The program
always looks for it (lang:, port/host/lang.c), so it can be installed later without building the program again.

The 3dsx of run.py and remote.py stays the way for development; the CIA is the way to play.
"""
import argparse
import hashlib
import io
import os
import re
import shlex
import shutil
import struct
import subprocess
import sys
import urllib.request
import wave
import zipfile
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tools" / "build"))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "naval"))
import banner  # noqa: E402
import disc_art  # noqa: E402
import harbour  # noqa: E402
import portraits  # noqa: E402
import png  # noqa: E402
import symbols  # noqa: E402
import texture  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "build" / "tools-ext"
WORK = ROOT / "build" / "cia"
RSF = ROOT / "tools" / "3ds" / "cia.rsf"

TITLE = "Skies of Arcadia Legends 3D" # the HOME Menu's, its short and its long name alike
PUBLISHER = "Unofficial, from your own disc" # at most 32 letters: the tool cuts the rest
PRODUCT_CODE = "CTR-H-SOAL"
HEADER = ROOT / "port" / "3ds" / "data_title.h"
DEFINES = dict(re.findall(r'^#define (SOAL_\w+) "?(\w+)"?$', HEADER.read_text(), re.MULTILINE))
UNIQUE_ID = DEFINES["SOAL_UNIQUE_ID"]
DATA_TITLE_ID = 0x0004008C00000000 | (int(UNIQUE_ID, 0) << 8)
DATA_VERSION = DEFINES["SOAL_DATA_VERSION"]
DISC_ID = DEFINES["SOAL_DISC_ID"]
LANG_VERSION = DEFINES["SOAL_LANG_VERSION"]
LANG_TITLE_ID = DATA_TITLE_ID | int(DEFINES["SOAL_LANG_VARIATION"], 0)

# The tools, each a zip of a release, with the file taken from it and its digest.
DOWNLOADS = {
    "makerom": ("https://github.com/3DSGuy/Project_CTR/releases/download/makerom-v0.19.0/"
                "makerom-v0.19.0-ubuntu_x86_64.zip", "makerom",
                "287b809dec064e0ad597e3d272c49ecb7eed41693d5ee6fef9d8a8aa24c2497e"),
    "bannertool": ("https://github.com/Epicpkmn11/bannertool/releases/download/v1.2.2/bannertool.zip",
                   "linux-x86_64/bannertool",
                   "e4259c08fe8944ebadd5f4b96f9a8603e5427338074cfc46323fbbc3410d51ed"),
}
# pycgfx (glTF to CGFX for HOME Menu banners) at a known commit, and the packages it needs.
PYCGFX = ("https://github.com/skyfloogle/pycgfx/archive/6c2e0cd53a5f4c3265b9aa9a1f30806f8291116e.zip",
          "d16c384bc06c442c928d43c7322684bbb8c6254d6eda7d68fb59932d5c90439e")
PACKAGES = ("gltflib==1.0.13", "pillow==13.0.0")

# Where the title screen's atlas (title/ts900000.mld, 1024x512) has the logo, and the port's "3D" laid under it
# (port/3ds/textures/list.txt).
LOGO_FILE = "title/ts900000.mld"
LOGO_BOX = (35, 57, 614, 266)
EMBLEM_BOX = (133, 143, 80, 66)  # around the skull on the logo's ribbon: left, top, width, height
LAYER_3D = ("title-3d.png", 513, 199)
# The banner's tune: the start of the title theme.
TUNE = ("sound/m02_L.dsp", "sound/m02_R.dsp", 3.0, 0.6)  # left, right, seconds, fade-out seconds


def linux_path(path):
    path = Path(path).resolve()
    if os.name == "nt":
        return "/mnt/%s/%s" % (path.drive[0].lower(), "/".join(path.parts[1:]))
    return str(path)


def in_linux(command):
    """A shell command in WSL (or here, on Linux) from the repository's root; stops on failure."""
    if os.name == "nt":
        done = subprocess.run(["wsl", "-d", "Ubuntu-24.04", "--", "bash", "-lc",
                               "cd %s && %s" % (shlex.quote(linux_path(ROOT)), command)])
    else:
        done = subprocess.run(["bash", "-lc", command], cwd=ROOT)
    if done.returncode:
        sys.exit("failed: %s" % command)


def fetch(url, digest):
    print("fetching %s" % url)
    data = urllib.request.urlopen(url, timeout=120).read()
    if hashlib.sha256(data).hexdigest() != digest:
        sys.exit("%s: the download does not match its digest" % url)
    return data


def tool(name):
    """build/tools-ext/bin/NAME, fetched and checked if it is not there yet."""
    target = TOOLS / "bin" / name
    if target.is_file():
        return target
    url, member, digest = DOWNLOADS[name]
    data = fetch(url, digest)
    target.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(io.BytesIO(data)) as archive:
        target.write_bytes(archive.read(member))
    target.chmod(0o755)
    return target


def converter():
    """pycgfx's folder (fetched into build/tools-ext/pycgfx if it is not there) and the Python of the environment
    that has its packages (build/tools-ext/venv, made in WSL at the first run)."""
    folder = TOOLS / "pycgfx"
    if not (folder / "main.py").is_file():
        url, digest = PYCGFX
        with zipfile.ZipFile(io.BytesIO(fetch(url, digest))) as archive:
            for member in archive.namelist():
                inner = member.split("/", 1)[1] if "/" in member else ""
                if inner and not member.endswith("/"):
                    (folder / inner).parent.mkdir(parents=True, exist_ok=True)
                    (folder / inner).write_bytes(archive.read(member))
    venv = TOOLS / "venv"
    python = shlex.quote(linux_path(venv) + "/bin/python")
    in_linux("test -x %s || { python3 -m venv %s && %s -m pip install -q %s; }" % (
        python, shlex.quote(linux_path(venv)), python, " ".join(PACKAGES)))
    return folder, python


# -- art from the disc ------------------------------------------------------------------------------------------


def logo(disc):
    """The title's logo with the port's "3D" under it, cropped: (width, height, RGBA)."""
    data = disc_art.load(LOGO_FILE, disc)
    atlas = disc_art.gvr(data, disc_art.mld_textures(data)[0])
    width, height, pixels = disc_art.decode(data, atlas)
    picture, x, y = LAYER_3D
    lw, lh, layer = png.read(texture.LAYERS / picture)
    pixels = disc_art.over(pixels, width, height, layer, lw, lh, x, y)
    x0, y0, x1, y1 = LOGO_BOX
    return x1 - x0, y1 - y0, disc_art.crop(pixels, width, x0, y0, x1 - x0, y1 - y0), (width, pixels)


def sky(width, height):
    """The banner's backdrop: a sky from deep blue to pale at the horizon, and a bank of cloud along the bottom."""
    import math
    out = bytearray()
    for y in range(height):
        t = y / (height - 1)
        top, low = (22, 52, 128), (150, 196, 240)
        base = [round(top[c] + (low[c] - top[c]) * t ** 1.4) for c in range(3)]
        for x in range(width):
            # clouds: a sum of soft bumps along the bottom
            edge = height * 0.78 - 9 * math.sin(x * 0.045) - 5 * math.sin(x * 0.11 + 1.3) - 3 * math.sin(x * 0.27)
            cloud = max(0.0, min(1.0, (y - edge) / 7))
            out += bytes(round(base[c] + (248 - base[c]) * cloud * 0.9) for c in range(3)) + b"\xff"
    return bytes(out)


def icon(atlas, atlas_width):
    """The 48x48 icon: the white skull and bones of the logo's ribbon (its white taken as alpha, so the ribbon and the
    letters around it drop out) on a blue of our own, lighter at the top."""
    x0, y0, w, h = EMBLEM_BOX
    area = disc_art.crop(atlas, atlas_width, x0, y0, w, h)
    white = bytearray(len(area))
    left, top, right, bottom = w, h, 0, 0
    for i in range(0, len(area), 4):
        r, g, b, a = area[i:i + 4]
        level = max(0.0, min(1.0, (min(r, g, b) - 150) / 80)) * a / 255
        white[i:i + 4] = bytes((255, 255, 255, round(level * 255)))
        if level > 0.5:
            x, y = (i // 4) % w, (i // 4) // w
            left, top, right, bottom = min(left, x), min(top, y), max(right, x + 1), max(bottom, y + 1)
    side = min(max(right - left, bottom - top), w, h)
    sx = max(0, min(w - side, (left + right - side) // 2))
    sy = max(0, min(h - side, (top + bottom - side) // 2))
    square = disc_art.crop(white, w, sx, sy, side, side)
    inner = 40
    emblem = disc_art.resize(square, side, side, inner, inner)
    background = bytearray()
    for y in range(48):
        for x in range(48):
            t = y / 47
            edge = min(x, y, 47 - x, 47 - y)
            shade = 0.82 if edge < 2 else 1.0
            background += bytes(round(c * shade) for c in (40 + (18 - 40) * t, 112 + (60 - 112) * t,
                                                           226 + (170 - 226) * t)) + b"\xff"
    return disc_art.over(bytes(background), 48, 48, emblem, inner, inner, 4, 4)


def make_art(disc, folder):
    """icon.png (48x48), banner.png (256x128) and tune.wav from the disc's art, into FOLDER."""
    folder.mkdir(parents=True, exist_ok=True)
    width, height, pixels, (atlas_width, atlas) = logo(disc)
    # the banner: the logo over the sky, as large as fits
    scale = min(244 / width, 112 / height)
    w, h = round(width * scale), round(height * scale)
    banner = disc_art.over(sky(256, 128), 256, 128, disc_art.resize(pixels, width, height, w, h), w, h,
                           (256 - w) // 2, (128 - h) // 2 - 4)
    png.write(folder / "banner.png", 256, 128, banner)
    png.write(folder / "icon.png", 48, 48, icon(atlas, atlas_width))
    # the tune: the title theme's first seconds, faded out
    left_name, right_name, seconds, fade = TUNE
    rate, left = disc_art.dsp(left_name, disc, count=None if seconds is None else int(seconds * 22050) + 1)
    count = int(seconds * rate)
    _, right = disc_art.dsp(right_name, disc, count=count)
    frames = bytearray()
    for i in range(count):
        gain = min(1.0, (count - i) / (fade * rate))
        frames += struct.pack("<hh", round(left[i] * gain), round(right[i] * gain))
    with wave.open(str(folder / "tune.wav"), "wb") as out:
        out.setnchannels(2)
        out.setsampwidth(2)
        out.setframerate(rate)
        out.writeframes(bytes(frames))


# -- the RomFS --------------------------------------------------------------------------------------------------


def banner_model(disc, folder):
    """The animated banner: banner.py's scene from the disc, made into FOLDER/banner.cgfx by cgfx_banner.py."""
    width, height, pixels, _ = logo(disc)
    banner.write(banner.build(disc, (width, height, pixels)), folder / "banner")
    pycgfx, python = converter()
    in_linux("%s tools/3ds/cgfx_banner.py %s %s --pycgfx %s" % (
        python, shlex.quote(linux_path(folder / "banner" / "banner.gltf")),
        shlex.quote(linux_path(folder / "banner.cgfx")), shlex.quote(linux_path(pycgfx))))
    return folder / "banner.cgfx"


def link_tree(disc, romfs, copy):
    """The disc's executable, header and files under ROMFS, hard links to the extracted disc (copies with --copy or
    where a link cannot be made); what is there already with the same size is left."""
    disc = Path(disc)
    wanted = [Path("sys/main.dol"), Path("sys/boot.bin")]
    wanted += [p.relative_to(disc) for p in sorted((disc / "files").rglob("*")) if p.is_file()]
    total = 0
    for relative in wanted:
        source, target = disc / relative, romfs / relative
        total += source.stat().st_size
        if target.is_file() and target.stat().st_size == source.stat().st_size:
            continue
        target.parent.mkdir(parents=True, exist_ok=True)
        if target.exists():
            target.unlink()
        if copy:
            shutil.copyfile(source, target)
        else:
            try:
                os.link(source, target)
            except OSError:
                shutil.copyfile(source, target)
    return len(wanted), total


def current_data(path, title=DATA_TITLE_ID, version=DATA_VERSION):
    """Read only the CIA header and title metadata. A moved CIA needs no separate cache file."""
    if not path.is_file():
        return False
    with path.open("rb") as f:
        header = f.read(32)
        if len(header) != 32:
            return False
        size, _, _, cert, ticket, tmd, meta, content = struct.unpack("<IHHIIIIQ", header)
        # Each section starts on a 64-byte boundary. Our data title has one content and no meta.
        offset = sum((n + 63) & ~63 for n in (size, cert, ticket))
        if meta or not content or offset + ((tmd + 63) & ~63) + content != path.stat().st_size:
            return False
        f.seek(offset)
        info = f.read(0x1E0)
        # RSA-2048/SHA-256 TMD, including the 0x140-byte signature block.
        return (len(info) == 0x1E0 and info[:4] == b"\x00\x01\x00\x04"
                and int.from_bytes(info[0x18C:0x194], "big") == title
                and struct.unpack_from(">HH", info, 0x1DC) == (int(version), 1))


def add_on(makerom, romfs, out, name, variation, version):
    """An add-on title of one content, ROMFS as its RomFS (data.rsf), written whole or not at all."""
    part = out.with_suffix(".cia.part")
    in_linux("%s -f cia -o %s -rsf %s -target t -dlc -ver %s -DAPP_UNIQUE_ID=%s -DAPP_ROMFS=%s -DAPP_TITLE=%s "
             "-DAPP_VARIATION=%d" % (
                 shlex.quote(linux_path(makerom)), shlex.quote(linux_path(part)),
                 shlex.quote(linux_path(RSF.with_name("data.rsf"))), version, UNIQUE_ID,
                 shlex.quote(linux_path(romfs)), name, variation))
    return part


def make_data(makerom, disc, out, copy):
    if current_data(out):
        print("%s: reusing data format %s" % (out, DATA_VERSION))
        return
    romfs = WORK / "romfs-data"
    count, total = link_tree(disc, romfs, copy)
    (romfs / "stamp").write_bytes(("%s %s\n" % (DATA_VERSION, DISC_ID)).encode("ascii"))
    # Publish only complete builds. An interrupted rebuild leaves the previous CIA intact.
    part = add_on(makerom, romfs, out, "SOALDATA", 0, DATA_VERSION)
    if not current_data(part):
        sys.exit("%s: unexpected data title or incomplete CIA" % part)
    part.replace(out)
    print("%s: %d disc files (%.1f MB), format %s" % (out, count, total / 1048576, DATA_VERSION))


def check_languages(pack):
    """The language pack's folder (lang_pack.py's build/lang/files), of the format this program reads."""
    stamp = pack / "stamp"
    words = stamp.read_text(encoding="ascii").split() if stamp.is_file() else []
    if not words:
        sys.exit("%s: not a language pack (no stamp): python tools/3ds/lang_pack.py EUROPEAN_DISC" % pack)
    if words[0] != LANG_VERSION:
        sys.exit("%s: a language pack of format %s, this program reads format %s: make it again with lang_pack.py"
                 % (pack, words[0], LANG_VERSION))


def copy_tree(source, target, copy):
    """SOURCE's files under TARGET, hard links (copies with --copy or where a link cannot be made); TARGET's other
    files removed."""
    wanted = {p.relative_to(source) for p in source.rglob("*") if p.is_file()}
    if target.exists():
        for path in sorted(target.rglob("*"), reverse=True):
            if path.is_file() and path.relative_to(target) not in wanted:
                path.unlink()
            elif path.is_dir() and not any(path.iterdir()):
                path.rmdir()
    total = 0
    for relative in sorted(wanted):
        source_file, target_file = source / relative, target / relative
        total += source_file.stat().st_size
        if target_file.is_file():
            target_file.unlink()  # the pack is made anew each time: never trust a size
        target_file.parent.mkdir(parents=True, exist_ok=True)
        if copy:
            shutil.copyfile(source_file, target_file)
        else:
            try:
                os.link(source_file, target_file)
            except OSError:
                shutil.copyfile(source_file, target_file)
    return len(wanted), total


def make_languages(makerom, pack, out, copy):
    romfs = WORK / "romfs-lang"
    count, total = copy_tree(pack, romfs, copy)
    part = add_on(makerom, romfs, out, "SOALLANG", int(DEFINES["SOAL_LANG_VARIATION"], 0), LANG_VERSION)
    if not current_data(part, LANG_TITLE_ID, LANG_VERSION):
        sys.exit("%s: unexpected language title or incomplete CIA" % part)
    part.replace(out)
    print("%s: %d files of the languages (%.1f MB), format %s" % (out, count, total / 1048576, LANG_VERSION))


def make_romfs(disc, romfs, copy, extra, sd_disc=None, elf=None, single=False, languages=None, server=None):
    """The program's settings, empty card, pictures, symbols and, with --single, the disc and the languages."""
    romfs.mkdir(parents=True, exist_ok=True)
    if single:
        count, total = link_tree(disc, romfs, copy)
        root = "romfs:"
        if languages:
            copy_tree(languages, romfs / "lang", copy)
        elif (romfs / "lang").exists():
            shutil.rmtree(romfs / "lang")
    else:
        count = total = 0
        root = sd_disc.rstrip("/") if sd_disc else "disc:"
    # where the languages are looked for (lang.c): the add-on title soal-lang.cia, mounted as lang: (sys_3ds.c), or
    # beside the disc
    lang = "romfs:/lang" if single else root.rsplit("/", 1)[0] + "/lang" if sd_disc else "lang:"
    settings = {"SOAL_DOL": root + "/sys/main.dol", "SOAL_DISC": root + "/files", "SOAL_LANG_DIR": lang,
                "SOAL_CARD": "sdmc:/3ds/soal/play.raw", "SOAL_STEREO": "1"}
    if not sd_disc:
        settings["SOAL_REMOTE"] = "0"  # the title to play: no server on the network
    settings.update(server or {})
    for item in extra:
        name, _, value = item.partition("=")
        settings[name] = value
    (romfs / "settings.txt").write_text("".join("%s=%s\n" % item for item in settings.items()), encoding="ascii")
    # the empty card copied to SOAL_CARD when there is none yet (sys_3ds.c)
    empty = ROOT / "build" / "arm-probe" / "empty.raw"
    if not empty.is_file():
        subprocess.run([sys.executable, str(ROOT / "tools" / "build" / "card.py"), "create", str(empty)], check=True,
                       stdout=subprocess.DEVNULL)
    shutil.copyfile(empty, romfs / "card.raw")
    own = texture.pack(romfs / "textures")
    portraits.pack(disc / "files", romfs / "naval")  # the ships as the naval battles' menus show them (naval_canvas.c)
    if elf:
        symbols.write(elf, romfs / "symbols.txt")
    print("RomFS: %d disc files (%.1f MB), settings, the card, %d pictures" % (count, total / 1048576, len(own)))


def has_launch_logo(path):
    """Check makerom's -exefslogo output. HOME can report a removed SD card when the logo is missing."""
    with path.open("rb") as f:
        header = f.read(32)
        if len(header) != 32:
            return False
        size, _, _, cert, ticket, tmd, _, content = struct.unpack("<IHHIIIIQ", header)
        start = sum((n + 63) & ~63 for n in (size, cert, ticket, tmd))
        f.seek(start)
        ncch = f.read(0x200)
        if len(ncch) != 0x200 or ncch[0x100:0x104] != b"NCCH":
            return False
        # The program's ExeFS uses 512-byte blocks and has ten file entries.
        offset, blocks = struct.unpack_from("<II", ncch, 0x1A0)
        if not offset or not blocks or (offset + blocks) * 512 > content or start + content > path.stat().st_size:
            return False
        f.seek(start + offset * 512)
        entries = f.read(10 * 16)
        return len(entries) == 10 * 16 and any(
            name.rstrip(b"\0") == b"logo" and 0 < length <= (blocks - 1) * 512 - at
            for name, at, length in struct.iter_unpack("<8sII", entries))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--disc", default=str(ROOT / "build" / "disc-extract"),
                        help="the extracted disc: sys/ and files/ (default build/disc-extract)")
    parser.add_argument("--elf", default=str(ROOT / "build" / "arm-probe" / "3ds" / "soal"),
                        help="the program (default build/arm-probe/3ds/soal)")
    parser.add_argument("--out", help="program CIA (default build/cia/soal.cia), data CIA beside it")
    parser.add_argument("--copy", action="store_true", help="copy the disc's files into the RomFS folder, no links")
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--single", action="store_true", help="pack the disc into the program CIA")
    mode.add_argument("--sd-disc", metavar="sdmc:/FOLDER",
                        help="leave the disc out: the program reads it from this folder of the SD card (sys/, files/ "
                             "or files-split/); the CIA is then build/cia/soal-sd.cia, with the still banner")
    parser.add_argument("--languages", metavar="FOLDER",
                        help="the language pack (lang_pack.py's build/lang/files): also soal-lang.cia, or with "
                             "--single into soal.cia")
    harbour.add_argument(parser)
    parser.add_argument("--still-banner", action="store_true",
                        help="the HOME Menu's banner as one picture (the logo over a sky), not the animated scene")
    parser.add_argument("--set", action="append", default=[], metavar="NAME=VALUE",
                        help="one more setting for the program (SOAL_FPS=1, ...); may be repeated")
    args = parser.parse_args()
    if args.sd_disc is not None and not args.sd_disc.startswith("sdmc:/"):
        sys.exit("--sd-disc: a folder of the SD card, sdmc:/...")
    server = harbour.settings(args.server)
    split = not (args.sd_disc or args.single)
    disc, elf = Path(args.disc), Path(args.elf)
    out = Path(args.out) if args.out else WORK / ("soal-sd.cia" if args.sd_disc else "soal.cia")
    if out.name.lower() in ("soal-data.cia", "soal-lang.cia"):
        parser.error("%s is reserved for an add-on title" % out.name)
    languages = Path(args.languages) if args.languages else None
    if languages:
        if args.sd_disc:
            parser.error("--languages with --sd-disc: put the pack in the SD card's sdmc:/3ds/soal/lang instead")
        check_languages(languages)
    if not (disc / "sys" / "main.dol").is_file() or not (disc / "files").is_dir() or (
            not args.sd_disc and not (disc / "sys" / "boot.bin").is_file()):
        sys.exit("%s: incomplete disc extraction (sys/ and files/). See README.md, Building." % disc)
    if not elf.is_file():
        sys.exit("%s: build the program first: python3 tools/build/build_arm.py --3ds (WSL)" % elf)
    if split:
        with (disc / "sys" / "boot.bin").open("rb") as boot:
            if boot.read(6) != DISC_ID.encode("ascii"):
                sys.exit("%s: expected the %s disc" % (disc, DISC_ID))
    makerom, bannertool = tool("makerom"), tool("bannertool")

    art = WORK / "art"
    make_art(disc, art)
    in_linux("%s makesmdh -s %s -l %s -p %s -i %s -f visible,allow3d,recordusage -o %s" % (
        shlex.quote(linux_path(bannertool)), shlex.quote(TITLE), shlex.quote(TITLE),
        shlex.quote(PUBLISHER), shlex.quote(linux_path(art / "icon.png")), shlex.quote(linux_path(art / "icon.smdh"))))
    picture = ("-i %s" % shlex.quote(linux_path(art / "banner.png")) if args.still_banner or args.sd_disc else
               "-ci %s" % shlex.quote(linux_path(banner_model(disc, art))))
    in_linux("%s makebanner %s -a %s -o %s" % (
        shlex.quote(linux_path(bannertool)), picture, shlex.quote(linux_path(art / "tune.wav")),
        shlex.quote(linux_path(art / "banner.bnr"))))

    out.parent.mkdir(parents=True, exist_ok=True)
    if split:
        make_data(makerom, disc, out.with_name("soal-data.cia"), args.copy)
        if languages:
            make_languages(makerom, languages, out.with_name("soal-lang.cia"), args.copy)
    # Never reuse the all-in-one staging folder for the small program.
    romfs = WORK / ("romfs" if args.single else "romfs-sd" if args.sd_disc else "romfs-program")
    make_romfs(disc, romfs, args.copy, args.set, args.sd_disc, elf, args.single, languages, server)
    rsf = RSF
    if split:
        rsf = WORK / "program.rsf"
        rsf.write_text(RSF.read_text().replace("# - CategoryFileSystemTool", "- CategoryFileSystemTool"))
    defines = {"APP_TITLE": TITLE, "APP_PRODUCT_CODE": PRODUCT_CODE, "APP_UNIQUE_ID": UNIQUE_ID,
               "APP_ROMFS": linux_path(romfs)}
    part = out.with_name(out.name + ".part")
    in_linux("%s -f cia -o %s -rsf %s -target t -exefslogo -elf %s -icon %s -banner %s %s" % (
        shlex.quote(linux_path(makerom)), shlex.quote(linux_path(part)), shlex.quote(linux_path(rsf)),
        shlex.quote(linux_path(elf)), shlex.quote(linux_path(art / "icon.smdh")),
        shlex.quote(linux_path(art / "banner.bnr")),
        " ".join("-D%s=%s" % (name, shlex.quote(value)) for name, value in defines.items())))
    if not has_launch_logo(part):
        sys.exit("%s: missing launch logo. Check BasicInfo/Logo in cia.rsf." % part)
    part.replace(out)
    print("%s: %.1f MB" % (out, out.stat().st_size / 1048576))
    if split:
        print("Install soal-data.cia once, then %s. For updates install only %s unless the game asks for data."
              % (out.name, out.name))
        if languages:
            print("Install soal-lang.cia once too, for the European languages (again only when a release says so).")
    else:
        print("Install %s with FBI." % out.name)


if __name__ == "__main__":
    main()
