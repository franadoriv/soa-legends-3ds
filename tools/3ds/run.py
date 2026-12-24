#!/usr/bin/env python3
"""Run the port headless on a New 3DS and read how long each retrace took.

The console reads the user's DOL, the disc header and the disc files the scripted new game of compare.sh
reads (the list is that run's disc trace, build/arm-probe/runs/x86/dvd.txt) from its SD card, in
sdmc:/3ds/soal/disc, put there once through the console's FTP server (ftpd) with --ftp; or, with
--disc romfs, from the 3dsx's RomFS, sent every time (31.7 MB). Packs build/arm-probe/3ds/soal
(build_arm.py --3ds) into a 3dsx with settings for compare.sh's pad input (and the port's own pictures for game
textures: tools/3ds/texture.py --pack); sends it to the Homebrew
Launcher, which must be waiting for 3dslink (Y); then reads the report the program serves on TCP port 5000
when it ends, into build/arm-probe/3ds/report.tsv. Game files stay under the ignored build/ and on the
user's SD card (3dslink saves the 3dsx in sdmc:/3ds/).

    python tools/3ds/run.py - --ftp CONSOLE_IP:PORT    # the disc files to the SD, once
    python tools/3ds/run.py CONSOLE_IP [--frames N] [--no-send] [--wait SECONDS]
    python tools/3ds/run.py CONSOLE_IP --live        # to play: picture, sound, buttons

Run on Windows (it starts WSL for the toolchain) or in WSL."""
import argparse
import os
import shlex
import shutil
import socket
import subprocess
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "naval"))
import harbour  # noqa: E402
import portraits  # noqa: E402
import symbols  # noqa: E402
import texture  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "build" / "arm-probe" / "3ds"
DISC = ROOT / "build" / "disc-extract"
LANG = ROOT / "build" / "lang" / "files"  # the language pack (lang_pack.py), if made
TRACE = ROOT / "build" / "arm-probe" / "runs" / "x86" / "dvd.txt"
TOOLS = "$HOME/devkitpro-20260610/tools/bin"
PORT = 5000
# compare.sh's input: through the title menu into a new game, A every 40 retraces, then up.
PAD = "952-957:START,1224-1229:START,1524-1529:START,2124-17300/40:A,17500-17700:STICK_UP"
TICKS_PER_SECOND = 268111856


def in_linux(command):
    """Run a shell command in WSL (or here, on Linux) from the repository's root."""
    if os.name == "nt":
        root = "/mnt/%s/%s" % (ROOT.drive[0].lower(), "/".join(ROOT.parts[1:]))
        return subprocess.run(["wsl", "-d", "Ubuntu-24.04", "--", "bash", "-lc",
                               "cd %s && %s" % (shlex.quote(root), command)])
    return subprocess.run(["bash", "-lc", command], cwd=ROOT)


def copy_if_changed(source, target):
    if source.is_dir():  # the game opened a folder
        target.mkdir(parents=True, exist_ok=True)
        return
    if target.is_file() and target.stat().st_size == source.stat().st_size:
        return
    target.parent.mkdir(parents=True, exist_ok=True)
    shutil.copyfile(source, target)


def disc_files():
    """The DOL, the disc header and the files compare.sh's run read, relative to build/disc-extract."""
    if not TRACE.is_file():
        sys.exit("no disc trace: run bash tools/profile/compare.sh (WSL) once")
    names = sorted({line.split(": ", 2)[2].rsplit(" (", 1)[0] for line in TRACE.read_text().splitlines()})
    return {Path("sys/main.dol"), Path("sys/boot.bin"), *(Path("files") / name for name in names)}


def all_disc_files():
    """Every file of the extracted disc, relative to build/disc-extract: what a game played by hand reads."""
    return {path.relative_to(DISC) for path in (DISC / "files").rglob("*") if path.is_file()} |         {Path("sys/main.dol"), Path("sys/boot.bin")}


SPLIT_BUCKETS, SPLIT_LARGE = 64, 128  # as sys_3ds.c


def split_bucket(name):
    """sys_3ds.c's split_bucket: FNV-1a of the name in lower case."""
    value = 2166136261
    for byte in name.lower().encode():
        value = ((value ^ byte) * 16777619) & 0xFFFFFFFF
    return value % SPLIT_BUCKETS


def sd_path(path):
    """Where a disc file goes on the SD card: the files of the disc's large folders (more than SPLIT_LARGE
    entries) in files-split/FOLDER/NN, as the program looks for them (sys_3ds.c, SOAL_DISC_SPLIT)."""
    parts = path.parts
    if len(parts) == 3 and parts[0] == "files" and len(list((DISC / "files" / parts[1]).iterdir())) > SPLIT_LARGE:
        return "files-split/%s/%02d/%s" % (parts[1].lower(), split_bucket(parts[2]), parts[2])
    return path.as_posix()


def upload(server, everything=False):
    """Put the disc files on the console's SD card, in sdmc:/3ds/soal/disc, through an FTP server running
    there (ftpd); a file already there with the same size is left alone."""
    import ftplib
    host, _, port = server.partition(":")
    ftp = ftplib.FTP()
    ftp.connect(host, int(port or 5000), timeout=30)
    ftp.login()
    sent = skipped = 0
    for path in sorted(all_disc_files() if everything else disc_files()):
        source = DISC / path
        target = "/3ds/soal/disc/" + (path.as_posix() if source.is_dir() else sd_path(path))
        if source.is_dir():
            parts = target.strip("/").split("/")
        else:
            try:
                if ftp.size(target) == source.stat().st_size:
                    skipped += 1
                    continue
            except ftplib.error_perm:
                pass
            parts = target.strip("/").split("/")[:-1]
        for depth in range(1, len(parts) + 1):
            try:
                ftp.mkd("/" + "/".join(parts[:depth]))
            except ftplib.error_perm:
                pass  # it exists
        if source.is_file():
            with open(source, "rb") as handle:
                ftp.storbinary("STOR " + target, handle, blocksize=65536)
            sent += 1
            print("  %s (%.1f MB)" % (path.as_posix(), source.stat().st_size / 1048576), flush=True)
    print("disc files on the SD: %d sent, %d already there" % (sent, skipped))
    if (LANG / "stamp").is_file():
        upload_languages(ftp)
    ftp.quit()


def upload_languages(ftp):
    """The language pack into sdmc:/3ds/soal/lang (where the 3dsx looks for it, SOAL_LANG_DIR); a file already there
    with the same size is left alone unless it is small (the text, the aliases); the stamp goes last, so a pack cut
    short has none and the program leaves it alone."""
    import ftplib
    files = sorted(p for p in LANG.rglob("*") if p.is_file() and p.name != "stamp") + [LANG / "stamp"]
    sent = skipped = 0
    try:
        ftp.delete("/3ds/soal/lang/stamp")
    except ftplib.error_perm:
        pass
    for source in files:
        target = "/3ds/soal/lang/" + source.relative_to(LANG).as_posix()
        size = source.stat().st_size
        if size >= 262144:
            try:
                if ftp.size(target) == size:
                    skipped += 1
                    continue
            except ftplib.error_perm:
                pass
        parts = target.strip("/").split("/")[:-1]
        for depth in range(1, len(parts) + 1):
            try:
                ftp.mkd("/" + "/".join(parts[:depth]))
            except ftplib.error_perm:
                pass
        with open(source, "rb") as handle:
            ftp.storbinary("STOR " + target, handle, blocksize=65536)
        sent += 1
    print("language pack on the SD: %d sent, %d already there" % (sent, skipped))


def pack(frames, disc, trace="dvd", live=False, extra=(), server=None):
    if not (OUT / "soal").is_file():
        sys.exit("build the program first: python3 tools/build/build_arm.py --3ds (WSL)")
    romfs = OUT / "romfs"
    romfs.mkdir(parents=True, exist_ok=True)
    wanted = disc_files() if disc == "romfs" else set()
    for path in wanted:
        copy_if_changed(DISC / path, romfs / path)
    # The port's own pictures for game textures (gfx_tex.c, romfs:/textures): the layers of port/3ds/textures and
    # build/art/textures (texture.py), written when their bytes changed.
    own = {Path("textures") / name for name in texture.pack(romfs / "textures")}
    own.add(Path("naval") / portraits.pack(DISC / "files", romfs / "naval"))  # the ships as the naval battles' menus show them
    for path in sorted(romfs.rglob("*"), reverse=True):  # what an earlier list had and this one does not
        relative = path.relative_to(romfs)
        if (path.is_file() and relative not in wanted and relative not in own
                and relative not in (Path("settings.txt"), Path("card.raw"), Path("symbols.txt"))):
            path.unlink()
        elif path.is_dir() and not any(path.iterdir()):
            path.rmdir()
    root = "romfs:" if disc == "romfs" else "sdmc:/3ds/soal/disc"
    settings = {"SOAL_DOL": root + "/sys/main.dol", "SOAL_DISC": root + "/files",
                "SOAL_LANG_DIR": "sdmc:/3ds/soal/lang"}  # the language pack, if --ftp put one there
    if live:  # played on the console: its own card, kept from one run to the next
        settings.update({"SOAL_CARD": "sdmc:/3ds/soal/play.raw", "SOAL_TRACE": trace})
    else:
        settings.update({"SOAL_CARD": "sdmc:/3ds/soal/card.raw", "SOAL_3DS_NEW_CARD": "1", "SOAL_FRAMES": str(frames),
                         "SOAL_LATE": "0", "SOAL_TRACE": trace, "SOAL_PAD": PAD})
    settings.update(harbour.settings(server))
    for item in extra:
        name, _, value = item.partition("=")
        settings[name] = value
    (romfs / "settings.txt").write_text("".join("%s=%s\n" % item for item in settings.items()), encoding="ascii")
    # The empty card the PC's runs start from (tools/build/card.py create), copied to SOAL_CARD at the
    # start: a card the port formats itself takes one more reading of the clock, and the random numbers
    # of the new game's first room are seeded from it.
    empty = ROOT / "build/arm-probe/empty.raw"
    if not empty.is_file():
        subprocess.run([sys.executable, str(ROOT / "tools/build/card.py"), "create", str(empty)], check=True,
                       stdout=subprocess.DEVNULL)
    copy_if_changed(empty, romfs / "card.raw")
    # the program's functions, to name the addresses of a crash report (crash_3ds.c)
    symbols.write(OUT / "soal", romfs / "symbols.txt")
    size = sum(path.stat().st_size for path in romfs.rglob("*") if path.is_file())
    print("RomFS: %d files, %.1f MB" % (len(wanted) + len(own) + 3, size / 1048576))
    # A 3dsx with a RomFS needs the extended header, and that a title and an icon (libctru's own).
    done = in_linux("%s/smdhtool --create 'Skies of Arcadia Legends 3D' 'Native port for the New Nintendo 3DS' 'soal' "
                    "$HOME/devkitpro-20260610/libctru/default_icon.png build/arm-probe/3ds/soal.smdh && "
                    "%s/3dsxtool build/arm-probe/3ds/soal build/arm-probe/3ds/soal.3dsx "
                    "--smdh=build/arm-probe/3ds/soal.smdh --romfs=build/arm-probe/3ds/romfs" % (TOOLS, TOOLS))
    if done.returncode:
        sys.exit("3dsxtool failed")


def fetch(address, wait):
    deadline = time.monotonic() + wait
    while True:
        try:
            with socket.create_connection((address, PORT), timeout=10) as connection:
                chunks = []
                while True:
                    chunk = connection.recv(65536)
                    if not chunk:
                        break
                    chunks.append(chunk)
            text = b"".join(chunks).decode("utf-8", "replace")
            if "# done" in text:
                return text
        except OSError:
            pass
        if time.monotonic() > deadline:
            sys.exit("no report from %s:%d" % (address, PORT))
        time.sleep(10)


def summarize(text):
    ticks = []
    log = []
    in_log = False
    for line in text.splitlines():
        if line == "# log":
            in_log = True
        elif in_log and line != "# done":
            log.append(line)
        elif not line.startswith("#") and "\t" in line:
            ticks.append(int(line.split("\t")[1]))
    print(text.splitlines()[0])
    for line in log:
        if "FATAL" in line or "memory:" in line or "stopp" in line or "return" in line:
            print("  " + line)
    print("%-13s %9s %9s %9s" % ("retraces", "mean ms", "max ms", "s"))
    step = 1000
    for start in range(0, len(ticks), step):
        part = ticks[start:start + step]
        print("%6d-%-6d %9.1f %9.1f %9.1f" % (start + 1, start + len(part), sum(part) / len(part) / TICKS_PER_SECOND * 1e3,
                                             max(part) / TICKS_PER_SECOND * 1e3, sum(part) / TICKS_PER_SECOND))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("address")
    parser.add_argument("--frames", type=int, default=17800, help="retraces to run (default 17800)")
    parser.add_argument("--no-send", action="store_true", help="only read the report of a run that was sent")
    parser.add_argument("--wait", type=float, default=7200, help="seconds to wait for the report (default 7200)")
    parser.add_argument("--disc", choices=("sd", "romfs"), default="sd",
                        help="where the console reads the disc files: the SD card (put there once with --ftp) "
                             "or the 3dsx's RomFS (sent every time); default sd")
    parser.add_argument("--ftp", metavar="HOST:PORT",
                        help="first put the disc files on the SD through ftpd (and the language pack, if made)")
    parser.add_argument("--all", action="store_true",
                        help="with --ftp, the whole disc (1.4 GB), as a game played by hand needs, not only the files of "
                             "compare.sh's run")
    parser.add_argument("--trace", help="SOAL_TRACE on the console (default dvd; time with --live)")
    parser.add_argument("--live", action="store_true",
                        help="a run to play on the console: picture, sound, buttons, no script, no report awaited")
    parser.add_argument("--set", action="append", default=[], metavar="NAME=VALUE",
                        help="one more setting for the console's run (SOAL_PICA_FLIP=1, ...); may be repeated")
    harbour.add_argument(parser)
    args = parser.parse_args()
    if args.ftp:
        upload(args.ftp, args.all)
        if args.address == "-":
            return
    if not args.no_send:
        pack(args.frames, args.disc, args.trace or ("time" if args.live else "dvd"), args.live, args.set, args.server)
        if in_linux("%s/3dslink -a %s build/arm-probe/3ds/soal.3dsx" % (TOOLS, shlex.quote(args.address))).returncode:
            sys.exit("3dslink failed: is the Homebrew Launcher waiting for 3dslink (Y)?")
    if args.live:
        print("sent: SELECT and START together end the run; then run.py %s --no-send reads its report" % args.address)
        return
    text = fetch(args.address, args.wait)
    (OUT / "report.tsv").write_text(text, encoding="utf-8")
    summarize(text)


if __name__ == "__main__":
    main()
