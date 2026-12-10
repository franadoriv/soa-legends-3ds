#!/usr/bin/env python3
"""Look at and drive the port running on a New 3DS from the PC, through the server the program runs on TCP
port 5001 (port/3ds/remote_3ds.c): screenshots, buttons, the log, the run's pace, a new build and a restart.

    python tools/3ds/remote.py CONSOLE_IP status
    python tools/3ds/remote.py CONSOLE_IP shot [--bottom] [--out FILE.png]
    python tools/3ds/remote.py CONSOLE_IP press A [FRAMES]       # A+UP, STICK_LEFT, C_UP ...
    python tools/3ds/remote.py CONSOLE_IP log [--from BYTE] [--follow] [--before]
    python tools/3ds/remote.py CONSOLE_IP get SD_PATH [--out FILE]   # sdmc:/luma/dumps/arm11/NAME.dmp ...
    python tools/3ds/remote.py CONSOLE_IP list SD_FOLDER
    python tools/3ds/remote.py CONSOLE_IP upload FILE SD_PATH       # sdmc:/cias/soal.cia ...
    python tools/3ds/remote.py CONSOLE_IP send [--set NAME=VALUE ...] [--no-pack] [--no-restart]
    python tools/3ds/remote.py CONSOLE_IP burst FROM TO [STEP] [--tag TAG]
    python tools/3ds/remote.py CONSOLE_IP restart [NAME=VALUE ...]
    python tools/3ds/remote.py CONSOLE_IP wait [--timeout SECONDS]
    python tools/3ds/remote.py CONSOLE_IP measure FROM TO [--shots R,R] [--tag NAME]

send packs build/arm-probe/3ds/soal (build_arm.py --3ds) as run.py --live does, saves the 3dsx on the
console under a name of its own (sdmc:/3ds/soal/soal-NNNNNNNN.3dsx: Luma's loader started a file of the
name it had loaded before as it was then) and restarts the program from it; the first run is started with
run.py --live, or from the Homebrew Launcher's menu, which lists those files. Screenshots go to the ignored
build/arm-probe/3ds/shots/: they hold the game's pictures and stay out of the repository. log --before
gives the log of the run before this one (kept at each start): what a run that took the console down said
last. get reads any file of the SD card into build/arm-probe/3ds/files/ (crash.py reads Luma3DS's exception
dumps)."""
import argparse
import socket
import struct
import sys
import time
import zlib
from datetime import datetime
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import run  # noqa: E402  (pack, OUT)

PORT = 5001
SHOTS = run.OUT / "shots"


def connect(address, timeout=10):
    return socket.create_connection((address, PORT), timeout=timeout)


def read_line(connection):
    data = bytearray()
    while True:
        byte = connection.recv(1)
        if not byte:
            break
        if byte == b"\n":
            break
        data += byte
    return data.decode("utf-8", "replace")


def read_exactly(connection, size):
    data = bytearray()
    while len(data) < size:
        chunk = connection.recv(min(65536, size - len(data)))
        if not chunk:
            raise OSError("connection closed after %d of %d bytes" % (len(data), size))
        data += chunk
    return bytes(data)


def ask(address, line, payload=None, timeout=10):
    """One command; the answer's first line, and the connection for what follows it."""
    connection = connect(address, timeout)
    connection.sendall(line.encode("ascii") + b"\n")
    if payload is not None:
        connection.sendall(payload)
    return read_line(connection), connection


def simple(address, line, payload=None, timeout=10):
    answer, connection = ask(address, line, payload, timeout)
    connection.close()
    print(answer)
    return not answer.startswith("error")


def write_png(path, width, height, rows):
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)
    raw = b"".join(b"\0" + row for row in rows)
    path.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)) +
                     chunk(b"IDAT", zlib.compress(raw, 6)) + chunk(b"IEND", b""))


def to_rgb(data, pixel_format):
    """The frame buffer's pixels as RGB triples, in its own order."""
    if pixel_format == "BGR8":
        out = bytearray(len(data))
        out[0::3], out[1::3], out[2::3] = data[2::3], data[1::3], data[0::3]
        return bytes(out)
    if pixel_format == "RGBA8":  # bytes A, B, G, R
        out = bytearray(len(data) // 4 * 3)
        out[0::3], out[1::3], out[2::3] = data[3::4], data[2::4], data[1::4]
        return bytes(out)
    if pixel_format == "RGB565":
        out = bytearray()
        for (value,) in struct.iter_unpack("<H", data):
            out += bytes(((value >> 11) * 255 // 31, (value >> 5 & 63) * 255 // 63, (value & 31) * 255 // 31))
        return bytes(out)
    sys.exit("no conversion for %s yet" % pixel_format)


def shot(address, bottom, out, at=None):
    """The screen's buffer as a PNG. With `at` (the top screen), the first frame shown that the game made at that
    retrace or later, copied by the program when it comes: exact whatever the network's delays."""
    if at is not None:
        answer, connection = ask(address, "shot top %d" % at, timeout=90)
    else:
        answer, connection = ask(address, "shot bottom" if bottom else "shot top", timeout=30)
    words = answer.split()
    if len(words) not in (6, 7) or words[0] != "shot":
        sys.exit(answer)
    data = read_exactly(connection, int(words[5]))
    connection.close()
    write_shot(words, data, out)


def write_shot(words, data, out):
    """A shot's header line (split into words) and bytes as a PNG (two, NAME and NAME-right, for both eyes)."""
    _, screen, columns, rows, pixel_format, size = words[:6]
    columns, rows, size = int(columns), int(rows), int(size)
    if out is None:
        out = SHOTS / ("%s-%s.png" % (screen, datetime.now().strftime("%Y%m%d-%H%M%S")))
    out = Path(out)
    out.parent.mkdir(parents=True, exist_ok=True)
    made = " (made at retrace %s)" % words[6] if len(words) == 7 else ""
    one = len(data)
    if len(words) == 7 and size == 2 * columns * rows * {"BGR8": 3, "RGBA8": 4}.get(pixel_format, 2):
        one = size // 2  # stereo: the left eye, then the right
    for eye, start in enumerate(range(0, len(data), one)):
        rgb = to_rgb(data[start:start + one], pixel_format)
        # The buffer is the screen turned: each of its lines of `columns` pixels is one column of the screen,
        # from the left, its pixels from the bottom up. On the screen: `rows` wide, `columns` high.
        width, height = rows, columns
        lines = []
        for y in range(height):
            source = height - 1 - y
            lines.append(b"".join(rgb[(x * columns + source) * 3:(x * columns + source) * 3 + 3] for x in range(width)))
        path = out if eye == 0 else out.with_name(out.stem + "-right" + out.suffix)
        write_png(path, width, height, lines)
        print("%s: %dx%d, %s%s" % (path, width, height, pixel_format, made))


def log(address, start, follow):
    at = start
    while True:
        answer, connection = ask(address, "log" if at is None else "log %d" % at)
        words = answer.split()
        if len(words) != 3 or words[0] != "log":
            connection.close()
            sys.exit(answer)
        at, size = int(words[1]), int(words[2])
        sys.stdout.write(read_exactly(connection, size).decode("utf-8", "replace"))
        sys.stdout.flush()
        connection.close()
        if not follow:
            print("\n(next: --from %d)" % at)
            return
        if size < 65536:
            time.sleep(1)


def get(address, path, out):
    """A file of the console's SD card, read in pieces of 64 KB at most."""
    data, at = b"", 0
    while True:
        answer, connection = ask(address, "get %s %d" % (path, at))
        words = answer.split()
        if len(words) != 3 or words[0] != "file":
            connection.close()
            sys.exit(answer)
        at, size = int(words[1]), int(words[2])
        data += read_exactly(connection, size)
        connection.close()
        if size < 65536:
            return data if out is None else Path(out).write_bytes(data)


def burst(address, start, end, step, tag, left=False):
    """Exact shots of the frames made at START, START + STEP... to END, which the program writes to its SD card
    (remote_3ds.c) and this then reads: SHOTS/TAG-RETRACE.png, by the retrace each frame was made at."""
    folder = "sdmc:/3ds/soal/burst"
    wait_for(address, start - 120)
    answer, connection = ask(address, "burst %d %d %d%s" % (start, end, step, " left" if left else ""), timeout=600)
    connection.close()
    print(answer.strip())
    answer, connection = ask(address, "list %s" % folder)
    words = answer.split()
    if len(words) != 2 or words[0] != "list":
        connection.close()
        sys.exit(answer)
    names = read_exactly(connection, int(words[1])).decode("utf-8", "replace").split()
    connection.close()
    for name in sorted(n for n in names if n.endswith(".bin")):  # the program left only this burst's there
        made = int(name[:-4])
        if made < start or made > end + 120:
            continue
        data = get(address, "%s/%s" % (folder, name), None)
        line, _, pixels = data.partition(b"\n")
        write_shot(line.decode().split(), pixels, SHOTS / ("%s-%05d.png" % (tag, made)))


def list_folder(address, path):
    answer, connection = ask(address, "list %s" % path)
    words = answer.split()
    if len(words) != 2 or words[0] != "list":
        connection.close()
        sys.exit(answer)
    sys.stdout.write(read_exactly(connection, int(words[1])).decode("utf-8", "replace"))
    connection.close()


def wait(address, timeout):
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            answer, connection = ask(address, "status", timeout=3)
            connection.close()
            if answer.startswith("retrace"):
                print(answer)
                return True
        except OSError:
            pass
        time.sleep(2)
    print("no answer from %s:%d in %d s" % (address, PORT, timeout))
    return False


def retrace_line(address, command):
    answer, connection = ask(address, command, timeout=70)
    connection.close()
    if not answer.startswith("retrace "):
        sys.exit(answer)
    return int(answer.split()[1].rstrip(";")), answer


def wait_for(address, wanted):
    """Ask the retrace (which leaves the counts alone) until it is `wanted` or later; the last one asked."""
    rate, last = 20.0, None
    while True:
        retrace = retrace_line(address, "retrace")[0]
        now = time.monotonic()
        if last and now - last[1] > 1 and retrace > last[0]:
            rate = (retrace - last[0]) / (now - last[1])
        last = (retrace, now)
        if retrace >= wanted:
            return retrace
        left = (wanted - retrace) / max(rate, 1.0)
        time.sleep(min(left * 0.5, 3) if left > 2 else 0.05)


def measure(address, start, end, shots, tag):
    """The pace between two retraces: a status at `start` (it starts the counts again) and one at `end`,
    each taken by the program when the game reaches that retrace; between them only the retrace is asked and
    screenshots taken, which leave the counts alone. Each status is asked well before its retrace (the
    program answers when the game reaches it): over a slow network a late question starts the counts late."""
    wait_for(address, start - 300)
    first, line = retrace_line(address, "status %d" % start)
    print(line)
    if first > start + 3:
        print("(started late, at %d)" % first)
    for wanted in sorted(r for r in shots if r < end):
        wait_for(address, wanted - 120)
        shot(address, False, SHOTS / ("%s-%05d.png" % (tag, wanted)), wanted)
    wait_for(address, max(end - 300, first + 1))
    last, line = retrace_line(address, "status %d" % end)
    print(line)
    print("covered retraces %d to %d" % (first, last))
    for wanted in sorted(r for r in shots if r >= end):
        wait_for(address, wanted - 120)
        shot(address, False, SHOTS / ("%s-%05d.png" % (tag, wanted)), wanted)
    return True


def upload(address, local, target):
    """A file of the PC onto the console's SD card (its folders made), streamed, with the progress."""
    size = local.stat().st_size
    connection = connect(address, 60)
    connection.sendall(("put %d %s\n" % (size, target)).encode("ascii"))
    start, sent = time.time(), 0
    with open(local, "rb") as source:
        while True:
            chunk = source.read(1 << 20)
            if not chunk:
                break
            connection.sendall(chunk)
            sent += len(chunk)
            seconds = max(time.time() - start, 0.001)
            sys.stdout.write("\r%.1f of %.1f MB, %.2f MB/s, %d s left   " % (
                sent / 1048576, size / 1048576, sent / 1048576 / seconds, (size - sent) / max(sent / seconds, 1)))
            sys.stdout.flush()
    print()
    connection.settimeout(300)
    answer = read_line(connection)
    connection.close()
    print(answer)
    return not answer.startswith("error") and answer != ""


def send(address, settings, do_pack, do_restart, trace):
    if do_pack:
        run.pack(0, "sd", trace, True, settings)
    program = (run.OUT / "soal.3dsx").read_bytes()
    print("sending %.1f MB" % (len(program) / 1048576))
    if not simple(address, "put %d" % len(program), program, timeout=120):
        sys.exit(1)
    if do_restart:
        if not simple(address, "restart"):
            sys.exit(1)
        time.sleep(3)
        wait(address, 60)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("address", help="the console's address (the debug menu shows it)")
    commands = parser.add_subparsers(dest="command", required=True)
    commands.add_parser("status", help="the retrace and the pace")
    one = commands.add_parser("shot", help="a screenshot, as a PNG")
    one.add_argument("--bottom", action="store_true", help="the bottom screen (its picture)")
    one.add_argument("--out", help="the PNG to write (default build/arm-probe/3ds/shots/SCREEN-TIME.png)")
    one = commands.add_parser("burst", help="exact shots of many frames, written on the SD card, then read")
    one.add_argument("start", type=int)
    one.add_argument("end", type=int)
    one.add_argument("step", type=int, nargs="?", default=2, help="retraces between shots (default 2: each frame)")
    one.add_argument("--tag", default="burst", help="the PNGs' names: SHOTS/TAG-RETRACE.png")
    one.add_argument("--left", action="store_true", help="in stereo, only the left eye (twice as many fit)")
    one = commands.add_parser("press", help="hold buttons for some retraces")
    one.add_argument("names", help="A, B, X, Y, START, L, R, Z, UP, DOWN, LEFT, RIGHT, STICK_*, C_*; joined by +")
    one.add_argument("frames", type=int, nargs="?", default=6, help="retraces to hold them (default 6)")
    one = commands.add_parser("log", help="the program's log")
    one.add_argument("--from", dest="start", type=int, help="from this byte (default: the last 4096)")
    one.add_argument("--follow", action="store_true", help="keep reading as it grows (Ctrl+C ends)")
    one.add_argument("--before", action="store_true", help="the log of the run before this one, whole")
    one = commands.add_parser("get", help="a file of the console's SD card")
    one.add_argument("path", help="sdmc:/...")
    one.add_argument("--out", help="where to write it (default build/arm-probe/3ds/files/NAME)")
    one = commands.add_parser("list", help="a folder of the console's SD card")
    one.add_argument("path", help="sdmc:/...")
    one = commands.add_parser("upload", help="a file of the PC onto the console's SD card")
    one.add_argument("file", help="the file on the PC")
    one.add_argument("path", help="sdmc:/... (its folders are made)")
    one = commands.add_parser("send", help="pack the build, save it on the console and restart into it")
    one.add_argument("--set", action="append", default=[], metavar="NAME=VALUE", help="a setting in the RomFS")
    one.add_argument("--trace", default="time", help="SOAL_TRACE (default time)")
    one.add_argument("--no-pack", action="store_true", help="send build/arm-probe/3ds/soal.3dsx as it is")
    one.add_argument("--no-restart", action="store_true", help="only save it")
    one = commands.add_parser("restart", help="end the program and start sdmc:/3ds/soal/soal.3dsx again")
    one.add_argument("settings", nargs="*", metavar="NAME=VALUE", help="settings for this start only")
    one = commands.add_parser("wait", help="wait until the program answers (after a restart)")
    one.add_argument("--timeout", type=float, default=60)
    one = commands.add_parser("measure", help="the pace between two retraces of a run (attract demo: 2510 3068)")
    one.add_argument("start", type=int)
    one.add_argument("end", type=int)
    one.add_argument("--shots", default="", metavar="R,R", help="screenshots at these retraces (top screen)")
    one.add_argument("--tag", default="measure", help="the screenshots' name: TAG-RETRACE.png")
    args = parser.parse_args()
    try:
        if args.command == "status":
            ok = simple(args.address, "status")
        elif args.command == "shot":
            shot(args.address, args.bottom, args.out)
            ok = True
        elif args.command == "burst":
            burst(args.address, args.start, args.end, args.step, args.tag, args.left)
            ok = True
        elif args.command == "press":
            ok = simple(args.address, "press %s %d" % (args.names, args.frames))
        elif args.command == "log" and args.before:
            sys.stdout.write(get(args.address, "sdmc:/3ds/soal/log-before.txt", None).decode("utf-8", "replace"))
            ok = True
        elif args.command == "log":
            log(args.address, args.start, args.follow)
            ok = True
        elif args.command == "get":
            out = Path(args.out) if args.out else run.OUT / "files" / args.path.replace("\\", "/").split("/")[-1]
            out.parent.mkdir(parents=True, exist_ok=True)
            get(args.address, args.path, out)
            print("%s: %d bytes" % (out, out.stat().st_size))
            ok = True
        elif args.command == "list":
            list_folder(args.address, args.path)
            ok = True
        elif args.command == "upload":
            ok = upload(args.address, Path(args.file), args.path)
        elif args.command == "send":
            send(args.address, args.set, not args.no_pack, not args.no_restart, args.trace)
            ok = True
        elif args.command == "restart":
            ok = simple(args.address, " ".join(["restart"] + args.settings))
        elif args.command == "measure":
            ok = measure(args.address, args.start, args.end,
                         [int(r) for r in args.shots.split(",") if r.strip()], args.tag)
        else:
            ok = wait(args.address, args.timeout)
    except KeyboardInterrupt:
        ok = True
    except OSError as error:
        sys.exit("%s:%d: %s (is the program running, with SOAL_REMOTE not 0?)" % (args.address, PORT, error))
    sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
