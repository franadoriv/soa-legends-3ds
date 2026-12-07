#!/usr/bin/env python3
"""Where the program's threads spend their time on the console: samples taken through Luma3DS's debugger
(Rosalina's GDB server), with no special build.

    python tools/3ds/profile.py CONSOLE_IP [--seconds 30] [--interval 0.02] [--depth 12] [--pid PID] [--main]
    python tools/3ds/profile.py CONSOLE_IP --list        # the processes the debugger sees

The debugger must be on: Rosalina's menu (L, Down, Select), "Debugger options...", "Enable debugger". The
script attaches to the program's process (the one named "3dsx_app", as Luma's loader starts it, or --pid),
then stops it every --interval seconds, reads every thread's registers and the frames on its stack, lets it
go on, and at the end detaches. Each stop holds all threads for a few milliseconds, so the program runs
slower while it is sampled; where each thread is when it is stopped is what counts. Each thread read at a stop
costs a few exchanges with the console (tens of milliseconds each over Wi-Fi): --main reads only the process's
first thread (the game's), and a longer --interval lets the program run at its own speed between stops. The
report gives, by thread, the functions the samples were in (self) and those on the stack (including callers, through the
frame pointers the build keeps), named from the ELF's symbols (llvm-nm, or devkitARM's nm in WSL).
Samples go to build/arm-probe/3ds/profile-TIME.txt as well."""
import argparse
import bisect
import collections
import os
import re
import select
import shutil
import socket
import struct
import subprocess
import sys
import time
from datetime import datetime
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ELF = ROOT / "build" / "arm-probe" / "3ds" / "soal"
PORTS = (4003, 4000)  # the extended-remote server that can attach, in the Luma3DS versions known


class Gdb:
    """The GDB remote serial protocol, as much of it as sampling needs."""

    def __init__(self, address, port):
        self.sock = socket.create_connection((address, port), timeout=10)
        self.buffer = b""
        self.ack = True

    def _byte(self):
        while not self.buffer:
            data = self.sock.recv(65536)
            if not data:
                raise OSError("the debugger closed the connection")
            self.buffer += data
        byte, self.buffer = self.buffer[:1], self.buffer[1:]
        return byte

    def send(self, payload):
        data = payload.encode("latin-1") if isinstance(payload, str) else payload
        packet = b"$" + data + b"#%02x" % (sum(data) & 0xFF)
        for _ in range(5):
            self.sock.sendall(packet)
            if not self.ack:
                return
            byte = self._byte()
            while byte not in (b"+", b"-"):  # a stray reply byte: skip it
                byte = self._byte()
            if byte == b"+":
                return
        raise OSError("the debugger kept refusing a packet")

    def receive(self, timeout=10):
        self.sock.settimeout(timeout)
        byte = self._byte()
        while byte != b"$":
            byte = self._byte()
        data = bytearray()
        byte = self._byte()
        while byte != b"#":
            data += byte
            byte = self._byte()
        self._byte(), self._byte()  # the checksum
        if self.ack:
            self.sock.sendall(b"+")
        return self._decode(bytes(data))

    @staticmethod
    def _decode(data):
        """Run lengths ("*" and a count) and escapes ("}" and a byte xor 0x20)."""
        out = bytearray()
        i = 0
        while i < len(data):
            c = data[i]
            if c == 0x7D and i + 1 < len(data):
                out.append(data[i + 1] ^ 0x20)
                i += 2
            elif c == 0x2A and out and i + 1 < len(data):
                out += out[-1:] * (data[i + 1] - 29)
                i += 2
            else:
                out.append(c)
                i += 1
        return bytes(out)

    def ask(self, payload, timeout=10):
        self.send(payload)
        return self.receive(timeout)

    def interrupt(self):
        self.sock.sendall(b"\x03")

    def pending(self, wait=0.0):
        """Whether a packet has arrived (or arrives within `wait` seconds)."""
        if b"$" in self.buffer:
            return True
        ready, _, _ = select.select([self.sock], [], [], wait)
        if ready:
            data = self.sock.recv(65536)
            if not data:
                raise OSError("the debugger closed the connection")
            self.buffer += data
        return b"$" in self.buffer

    def osdata_processes(self):
        text, offset = b"", 0
        while True:
            reply = self.ask("qXfer:osdata:read:processes:%x,%x" % (offset, 0x400))
            if not reply or reply[:1] not in (b"m", b"l"):
                raise OSError("no process list: %r" % reply[:60])
            text += reply[1:]
            offset += len(reply) - 1
            if reply[:1] == b"l":
                break
        items = []
        for item in re.findall(rb"<item>(.*?)</item>", text, re.S):
            fields = dict(re.findall(rb'<column name="([^"]+)">([^<]*)</column>', item))
            items.append((int(fields.get(b"pid", b"0")), fields.get(b"command", b"").decode("latin-1")))
        return items

    def threads(self):
        found = []
        reply = self.ask("qfThreadInfo")
        while reply[:1] == b"m":
            found += [t.decode("ascii") for t in reply[1:].split(b",") if t]  # "p<pid>.<tid>" or "<tid>"
            reply = self.ask("qsThreadInfo")
        return found

    def registers(self, thread):
        if self.ask("Hg" + thread) != b"OK":
            return None
        reply = self.ask("g")
        if len(reply) < 16 * 8:
            return None
        return struct.unpack("<16I", bytes.fromhex(reply[:16 * 8].decode("ascii")))

    def memory(self, address, size):
        reply = self.ask("m%x,%x" % (address, size))
        if not reply or reply[:1] == b"E":
            return b""
        try:
            return bytes.fromhex(reply.decode("ascii"))
        except ValueError:
            return b""


def symbols():
    """Function starts and names from the ELF, by address."""
    tool = shutil.which("llvm-nm") or next((str(p) for p in (Path(os.environ.get("ProgramFiles", "C:/Program Files")) /
                                                                "LLVM" / "bin" / "llvm-nm.exe",) if p.is_file()), None)
    if tool:
        out = subprocess.run([tool, "-n", "--defined-only", str(ELF)], capture_output=True, text=True).stdout
    else:
        path = "/mnt/" + str(ELF).replace("\\", "/").replace(":", "", 1).lower()[0] + str(ELF).replace("\\", "/")[2:]
        out = subprocess.run(["wsl", "-d", "Ubuntu-24.04", "--", "bash", "-lc",
                              "~/devkitpro-20260610/devkitARM/bin/arm-none-eabi-nm -n --defined-only '%s'" % path],
                             capture_output=True, text=True).stdout
    starts, names = [], []
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[1] in "tTwW" and not parts[2].startswith("$"):
            starts.append(int(parts[0], 16))
            names.append(parts[2])
    return starts, names


def name_of(address, table):
    starts, names = table
    i = bisect.bisect_right(starts, address) - 1
    return names[i] if i >= 0 else "?%08x" % address


def frames(gdb, regs, depth, text_range):
    """The return addresses on the stack, through the frame pointers (r11: the saved r11, then lr)."""
    out = []
    fp, sp = regs[11], regs[13]
    if not depth or not sp:
        return out
    stack = gdb.memory(sp & ~3, 0x800)
    base = sp & ~3
    for _ in range(depth):
        if fp < base or fp + 8 > base + len(stack):
            more = gdb.memory(fp, 8) if fp else b""
            if len(more) < 8:
                break
            saved_fp, lr = struct.unpack("<2I", more)
        else:
            saved_fp, lr = struct.unpack_from("<2I", stack, fp - base)
        if not text_range[0] <= lr < text_range[1]:
            break
        out.append(lr)
        if saved_fp <= fp:
            break
        fp = saved_fp
    return out


def connect(address):
    last = None
    for port in PORTS:
        try:
            gdb = Gdb(address, port)
            reply = gdb.ask("qSupported:multiprocess+;swbreak+;hwbreak+;xmlRegisters=arm")
            if b"QStartNoAckMode+" in reply and gdb.ask("QStartNoAckMode") == b"OK":
                gdb.ack = False
            gdb.ask("!")  # extended mode, for vAttach
            return gdb
        except OSError as error:
            last = error
    sys.exit("no debugger at %s (%s): Rosalina's menu, Debugger options, Enable debugger" % (address, last))


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("address")
    parser.add_argument("--seconds", type=float, default=30)
    parser.add_argument("--interval", type=float, default=0.02, help="running time between two stops")
    parser.add_argument("--depth", type=int, default=12, help="frames read up the stack (0: none)")
    parser.add_argument("--pid", type=lambda s: int(s, 0))
    parser.add_argument("--list", action="store_true")
    parser.add_argument("--top", type=int, default=30)
    parser.add_argument("--main", action="store_true", help="only the process's first thread (the game's)")
    args = parser.parse_args()

    gdb = connect(args.address)
    processes = gdb.osdata_processes()
    if args.list:
        for pid, command in processes:
            print("%5d  %s" % (pid, command))
        return
    pid = args.pid
    if pid is None:
        named = [p for p, c in processes if "soal" in c.lower() or c == "3dsx_app"]  # hb:ldr's name
        pid = named[0] if named else max(p for p, _ in processes)
    print("attaching to process %d (%s)" % (pid, dict(processes).get(pid, "?")))
    reply = gdb.ask("vAttach;%x" % pid, timeout=20)
    if reply[:1] not in (b"T", b"S"):
        sys.exit("attach failed: %r" % reply[:80])
    table = symbols()
    text_range = (table[0][0], table[0][-1] + 0x10000) if table[0] else (0, 1 << 32)

    selfs = collections.defaultdict(collections.Counter)
    inclusive = collections.defaultdict(collections.Counter)
    totals = collections.Counter()
    lines = []
    deadline = time.monotonic() + args.seconds
    samples = 0
    watched = gdb.threads()
    if args.main:
        watched = watched[:1]
    try:
        while time.monotonic() < deadline:
            if samples == 3 and not args.main:  # from here on, only the threads that were not waiting in the kernel each time
                watched = [t for t in watched if any(not n.startswith("svc") for n in selfs[t])] or watched
            for thread in watched:
                regs = gdb.registers(thread)
                if not regs:
                    continue
                pc = regs[15]
                chain = frames(gdb, regs, args.depth, text_range)
                totals[thread] += 1
                here = name_of(pc, table)
                selfs[thread][here] += 1
                for name in {here, *(name_of(a - 4, table) for a in chain)}:
                    inclusive[thread][name] += 1
                lines.append("%d %s %08x %s" % (samples, thread, pc, " ".join("%08x" % a for a in chain)))
            samples += 1
            gdb.send("c")
            time.sleep(args.interval)
            if not gdb.pending():  # a debug event may have stopped it already
                gdb.interrupt()
            gdb.receive(timeout=10)
            while gdb.pending(0.005):  # a stop that crossed the interrupt
                gdb.receive(timeout=1)
    except KeyboardInterrupt:
        pass
    finally:
        try:
            gdb.ask("D", timeout=5)
        except OSError:
            pass
    out = ROOT / "build" / "arm-probe" / "3ds" / ("profile-%s.txt" % datetime.now().strftime("%Y%m%d-%H%M%S"))
    report = ["%d stops of process %d" % (samples, pid)]
    for thread in sorted(totals, key=lambda t: -totals[t]):
        n = totals[thread]
        report.append("\nthread %s: %d samples" % (thread, n))
        report.append("  self:")
        for name, count in selfs[thread].most_common(args.top):
            report.append("    %5.1f%%  %s" % (100.0 * count / n, name))
        report.append("  with callees:")
        for name, count in inclusive[thread].most_common(args.top):
            report.append("    %5.1f%%  %s" % (100.0 * count / n, name))
    text = "\n".join(report)
    print(text)
    out.write_text(text + "\n\nsamples (stop, thread, pc, return addresses):\n" + "\n".join(lines) + "\n", encoding="utf-8")
    print("\n%s" % out)


if __name__ == "__main__":
    main()
