#!/usr/bin/env python3
"""Read cpi_3ds's results from the console (TCP port 5000) once it has finished, save them in
build/arm-probe/cpi/3ds.tsv and print cycles per instruction and per element by kernel and size.

    python tools/profile/cpi/fetch.py CONSOLE_IP [--wait SECONDS]"""
import argparse
import socket
import sys
import time
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
OUT = ROOT / "build" / "arm-probe" / "cpi"
PORT = 5000
ELEMENT = {"be_vertex": 24, "vertex": 24, "matrix": 48, "delay": 2, "chase": 4, "stream": 4, "objects": 32}


def read(address):
    with socket.create_connection((address, PORT), timeout=10) as connection:
        chunks = []
        while True:
            chunk = connection.recv(65536)
            if not chunk:
                return b"".join(chunks).decode("ascii", "replace")
            chunks.append(chunk)


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("address")
    parser.add_argument("--wait", type=float, default=300, help="seconds to keep trying (default 300)")
    args = parser.parse_args()
    deadline = time.monotonic() + args.wait
    while True:
        try:
            text = read(args.address)
            if "# done" in text:
                break
        except OSError:
            pass
        if time.monotonic() > deadline:
            sys.exit("no finished results from %s:%d" % (args.address, PORT))
        time.sleep(3)
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / "3ds.tsv").write_text(text, encoding="ascii")
    print(text.splitlines()[0])
    print("%-10s %9s %7s %8s %14s %s" % ("kernel", "bytes", "clock", "CPI", "cycles/element", "checksum"))
    for line in text.splitlines():
        if line.startswith("#"):
            continue
        kernel, size, iterations, insns, clock, ticks, cpi, checksum = line.split("\t")
        size, iterations, insns, cpi = int(size), int(iterations), int(insns), float(cpi)
        elements = (size - 48 if kernel in ("be_vertex", "vertex") else size) // ELEMENT[kernel]
        per_element = cpi * insns / iterations / elements
        print("%-10s %9d %7s %8.3f %14.2f %s" % (kernel, size, clock, cpi, per_element, checksum))
    print("saved %s" % (OUT / "3ds.tsv"))


if __name__ == "__main__":
    main()
