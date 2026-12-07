#!/usr/bin/env python3
"""Read an exception dump Luma3DS wrote when the program faulted (sdmc:/luma/dumps/arm11/crash_dump_N.dmp;
fetch it with remote.py get), and name its addresses with the ELF's symbols.

    python tools/3ds/crash.py DUMP [--elf build/arm-probe/3ds/soal]

Prints the kind of exception, the process, the registers, the fault's address and status for an abort, the
function each code address belongs to (pc, lr and every word of the dumped stack that points into the
program's code, in stack order: the callers, with stale words among them). The ELF must be the build that
ran."""
import argparse
import bisect
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import profile as sampler  # noqa: E402  (symbols)

KINDS = ("FIQ", "undefined instruction", "prefetch abort", "data abort")
NAMES = ["r%d" % i for i in range(13)] + ["sp", "lr", "pc", "cpsr", "dfsr", "ifsr", "far", "fpexc", "fpinst", "fpinst2"]
STATUS = {0b1: "alignment", 0b100: "instruction cache maintenance", 0b1100: "external abort on translation (1st level)",
          0b1110: "external abort on translation (2nd level)", 0b101: "translation (section)", 0b111: "translation (page)",
          0b11: "access bit (section)", 0b110: "access bit (page)", 0b1001: "domain (section)", 0b1011: "domain (page)",
          0b1101: "permission (section)", 0b1111: "permission (page)", 0b1000: "precise external abort",
          0b10110: "imprecise external abort", 0b10: "debug event"}


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("dump")
    parser.add_argument("--elf", default=str(sampler.ELF))
    args = parser.parse_args()
    data = Path(args.dump).read_bytes()
    if len(data) < 40 or struct.unpack_from("<2I", data) != (0xDEADC0DE, 0xDEADCAFE):
        sys.exit("%s is not a Luma3DS exception dump" % args.dump)
    version, processor, kind, _, registers_size, code_size, stack_size, more_size = struct.unpack_from("<8I", data, 8)
    count = registers_size // 4
    regs = dict(zip(NAMES, struct.unpack_from("<%dI" % count, data, 40)))
    code_at = 40 + registers_size
    stack_at = code_at + code_size
    more = data[stack_at + stack_size:stack_at + stack_size + more_size]
    stack = data[stack_at:stack_at + stack_size]

    sampler.ELF = Path(args.elf)
    starts, names = sampler.symbols()

    def name(address):
        i = bisect.bisect_right(starts, address) - 1
        if i < 0 or not starts or address >= starts[-1] + 0x10000:
            return None
        return "%s+0x%x" % (names[i], address - starts[i])

    print("ARM%d core %d, format %d.%d: %s" % (processor & 0xFFFF, processor >> 16, version >> 16, version & 0xFFFF,
                                              KINDS[kind] if kind < len(KINDS) else "exception %d" % kind))
    if (processor & 0xFFFF) == 11 and len(more) >= 16:
        print("process %s (%016x)" % (more[:8].rstrip(b"\0").decode("ascii", "replace"), struct.unpack_from("<Q", more, 8)[0]))
    for i in range(0, len(NAMES), 4):
        print("  " + "  ".join("%-7s %08x" % (n, regs[n]) for n in NAMES[i:i + 4] if n in regs))
    if kind == 3 and "dfsr" in regs:
        status = (regs["dfsr"] & 0xF) | ((regs["dfsr"] >> 6) & 0x10)
        print("data abort %s address %08x: %s" % ("writing" if regs["dfsr"] & 0x800 else "reading", regs.get("far", 0),
                                                    STATUS.get(status, "status %x" % status)))
    if kind == 2 and "ifsr" in regs:
        status = (regs["ifsr"] & 0xF) | ((regs["ifsr"] >> 6) & 0x10)
        print("prefetch abort: %s" % STATUS.get(status, "status %x" % status))
    thumb = regs.get("cpsr", 0) & 0x20
    pc = regs.get("pc", 0) - (0 if kind == 2 else (4 if thumb else 8) if kind == 3 else (2 if thumb else 4))
    print("pc  %08x  %s" % (pc, name(pc) or "not in the program's code"))
    print("lr  %08x  %s" % (regs.get("lr", 0), name(regs.get("lr", 0)) or "not in the program's code"))
    for i in range(0, 13):
        named = name(regs["r%d" % i])
        if named:
            print("r%-2d %08x  %s" % (i, regs["r%d" % i], named))
    if code_size:
        words = struct.unpack_from("<%dI" % (code_size // 4), data, code_at)
        print("code before the pc: " + " ".join("%08x" % w for w in words[-8:]))
    print("stack from sp (%d bytes), the words that point into code:" % len(stack))
    for i in range(0, len(stack) - 3, 4):
        word = struct.unpack_from("<I", stack, i)[0]
        named = name(word)
        if named:
            print("  sp+%03x  %08x  %s" % (i, word, named))


if __name__ == "__main__":
    main()
