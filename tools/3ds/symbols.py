#!/usr/bin/env python3
"""symbols.py ELF OUT: the program's functions as a text table for the RomFS (romfs:/symbols.txt), one line each,
sorted by address: "ADDRESS SIZE NAME" in hexadecimal. The program reads it only to name the addresses of a crash
report (port/3ds/crash_3ds.c), so that a report names functions without the ELF of the build at hand.

Reads the ELF's symbol table itself (32-bit little-endian ARM), so it runs wherever Python does."""
import struct
import sys
from pathlib import Path


def functions(elf):
    data = Path(elf).read_bytes()
    if data[:4] != b"\x7fELF" or data[4] != 1 or data[5] != 1:
        raise ValueError("%s is not a 32-bit little-endian ELF" % elf)
    shoff, = struct.unpack_from("<I", data, 0x20)
    shentsize, shnum = struct.unpack_from("<HH", data, 0x2E)
    sections = [struct.unpack_from("<IIIIIIIIII", data, shoff + i * shentsize) for i in range(shnum)]
    found = {}
    for section in sections:
        if section[1] != 2:  # SHT_SYMTAB
            continue
        strings = sections[section[6]]  # sh_link: its string table
        start, size, entsize = section[4], section[5], section[9]
        for at in range(start, start + size, entsize):
            name, value, length, info, _, index = struct.unpack_from("<IIIBBH", data, at)
            if info & 0xF != 2 or not index or not value:  # STT_FUNC, defined
                continue
            end = data.index(b"\0", strings[4] + name)
            text = data[strings[4] + name:end].decode("ascii", "replace")
            if text.startswith("$"):
                continue
            address = value & ~1  # Thumb functions have bit 0 set
            if address not in found or (length and not found[address][0]):
                found[address] = (length, text)
    return sorted((address, length, name) for address, (length, name) in found.items())


def write(elf, out):
    table = functions(elf)
    lines = "".join("%08x %x %s\n" % entry for entry in table)
    out = Path(out)
    data = lines.encode("ascii", "replace")
    if not out.is_file() or out.read_bytes() != data:
        out.write_bytes(data)  # line feeds only, wherever this runs
    return len(table), len(lines)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    count, size = write(sys.argv[1], sys.argv[2])
    print("%d functions, %d KB" % (count, size // 1024))
