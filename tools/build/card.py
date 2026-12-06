#!/usr/bin/env python3
"""Memory card images for the PC port: look inside, create, move saves in and out.

    python tools/build/card.py list CARD.raw
    python tools/build/card.py check CARD.raw
    python tools/build/card.py create CARD.raw [--megabits N]
    python tools/build/card.py import CARD.raw SAVE.gci
    python tools/build/card.py export CARD.raw NAME_OR_NUMBER SAVE.gci
    python tools/build/card.py add-empty CARD.raw GAME MAKER NAME BLOCKS

An image is a card's flash memory from its first byte (docs/port.md, "The memory card"): 8 KB blocks,
of which the first five are the card's own: a header, two copies of the directory (127 entries of 64
bytes) and two copies of the block map (a 16-bit word per block: the next block of the file, 0xFFFF at
its end, 0 when free). The port's default card is saves/card-a.raw; the Dolphin emulator calls
the same layout a raw memory card (MemoryCardA.USA.raw), so cards go both ways.

A .gci file is one save as tools pass it around: its directory entry (64 bytes) and its blocks. `import`
puts one on a card, `export` takes one off (by its file name or its number in `list`), so a save from a
console or an emulator can be played on, and the other way round.

`check` verifies what the console's library verifies when it mounts a card (the three kinds of
checksum, the count of free blocks) and each file's chain of blocks. `add-empty` creates a file of
zero bytes under a game code, maker code and name: for tests, which may not carry a real save.

Nothing here belongs in the repository: cards and saves are the user's.
"""
import struct
import sys
import time
from pathlib import Path

BLOCK = 0x2000
SYSTEM_BLOCKS = 5
MEGABIT = 0x20000
ENTRIES = 127
ENTRY = 0x40
FREE_BLOCKS, LAST_SLOT = 3, 4  # words of a block map; a block's own word is at its number


def checksums(data):
    words = struct.unpack(">%dH" % (len(data) // 2), data)
    total = sum(words) & 0xFFFF
    inverse = sum(~word & 0xFFFF for word in words) & 0xFFFF
    return (0 if total == 0xFFFF else total), (0 if inverse == 0xFFFF else inverse)


class Card:
    def __init__(self, data):
        self.data = bytearray(data)
        megabits = len(self.data) // MEGABIT
        if len(self.data) % MEGABIT or megabits not in (4, 8, 16, 32, 64, 128):
            raise SystemExit("not a memory card image: %d bytes (4, 8, 16, 32, 64 or 128 megabits expected)" % len(self.data))
        self.blocks = len(self.data) // BLOCK

    # -- the five system blocks ----------------------------------------------------------------------
    def block(self, number):
        return memoryview(self.data)[number * BLOCK:(number + 1) * BLOCK]

    def header_ok(self):
        header = self.block(0)
        return checksums(bytes(header[:508])) == struct.unpack_from(">HH", header, 508)

    def directory_ok(self, copy):
        block = self.block(1 + copy)
        return checksums(bytes(block[:BLOCK - 4])) == struct.unpack_from(">HH", block, BLOCK - 4)

    def map_ok(self, copy):
        block = self.block(3 + copy)
        return checksums(bytes(block[4:])) == struct.unpack_from(">HH", block, 0)

    def newest(self, first, ok, code_at, signed):
        """Of two copies, the valid one with the higher check code (the one written last)."""
        valid = [copy for copy in (0, 1) if ok(copy)]
        if not valid:
            raise SystemExit("both copies of the %s are damaged" % ("directory" if first == 1 else "block map"))
        code = lambda copy: struct.unpack_from(">h" if signed else ">H", self.block(first + copy), code_at)[0]
        return max(valid, key=code)

    def directory(self):
        return self.block(1 + self.newest(1, self.directory_ok, BLOCK - 6, True))

    def map(self):
        return self.block(3 + self.newest(3, self.map_ok, 4, False))

    def map_word(self, index):
        return struct.unpack_from(">H", self.map(), index * 2)[0]

    def entries(self):
        directory = self.directory()
        for number in range(ENTRIES):
            entry = bytes(directory[number * ENTRY:(number + 1) * ENTRY])
            if entry[0] != 0xFF:
                yield number, entry

    @staticmethod
    def describe(entry):
        name = entry[8:40].split(b"\0")[0].decode("latin-1")
        start, length = struct.unpack_from(">HH", entry, 0x36)
        seconds = struct.unpack_from(">I", entry, 0x28)[0]
        return entry[0:4].decode("latin-1"), entry[4:6].decode("latin-1"), name, start, length, seconds

    def chain(self, start, length):
        """The blocks of a file, following the map; None if the chain is broken."""
        blocks, block = [], start
        for _ in range(length):
            if not SYSTEM_BLOCKS <= block < self.blocks:
                return None
            blocks.append(block)
            block = self.map_word(block)
        return blocks if block == 0xFFFF else None

    # -- changes: both copies get the new content, each keeps its check code -------------------------
    def write_directory(self, number, entry):
        for copy in (0, 1):
            block = self.block(1 + copy)
            block[number * ENTRY:(number + 1) * ENTRY] = entry
            struct.pack_into(">HH", block, BLOCK - 4, *checksums(bytes(block[:BLOCK - 4])))

    def write_map(self, words):
        for copy in (0, 1):
            block = self.block(3 + copy)
            for index, value in words.items():
                struct.pack_into(">H", block, index * 2, value)
            struct.pack_into(">HH", block, 0, *checksums(bytes(block[4:])))

    def add(self, entry, data):
        """A file: its directory entry (start block and length are set here) and its bytes."""
        game, maker, name, _, _, _ = self.describe(entry)
        length = len(data) // BLOCK
        if len(data) % BLOCK or length == 0:
            raise SystemExit("a file is a whole number of 8 KB blocks")
        for _, other in self.entries():
            if other[0:6] == entry[0:6] and other[8:40] == entry[8:40]:
                raise SystemExit("the card already has %s of %s%s" % (name, game, maker))
        if self.map_word(FREE_BLOCKS) < length:
            raise SystemExit("not enough free blocks: %d needed, %d free" % (length, self.map_word(FREE_BLOCKS)))
        directory = self.directory()
        free = [n for n in range(ENTRIES) if directory[n * ENTRY] == 0xFF]
        if not free:
            raise SystemExit("the directory is full")
        # CARDBlock.c, __CARDAllocBlock: free blocks in order, starting after the last one allocated.
        words, chosen, block = {}, [], self.map_word(LAST_SLOT)
        while len(chosen) < length:
            block += 1
            if block >= self.blocks:
                block = SYSTEM_BLOCKS
            if self.map_word(block) == 0 and block not in chosen:
                chosen.append(block)
        for index, block in enumerate(chosen):
            words[block] = chosen[index + 1] if index + 1 < length else 0xFFFF
            self.data[block * BLOCK:(block + 1) * BLOCK] = data[index * BLOCK:(index + 1) * BLOCK]
        words[FREE_BLOCKS] = self.map_word(FREE_BLOCKS) - length
        words[LAST_SLOT] = chosen[-1]
        entry = bytearray(entry)
        struct.pack_into(">HH", entry, 0x36, chosen[0], length)
        self.write_map(words)
        self.write_directory(free[0], bytes(entry))
        return free[0], chosen


def create(megabits, ticks):
    """A formatted, empty card: what the library's format writes (CARDFormat.c), for a flash ID of zero."""
    data = bytearray(b"\xFF" * (megabits * MEGABIT))
    blocks = len(data) // BLOCK
    value = ticks

    def step(v):  # 64-bit signed arithmetic, as the library's OSTime
        v = (v * 1103515245 + 12345) & 0xFFFFFFFFFFFFFFFF
        if v >> 63:
            v -= 1 << 64
        return v >> 16

    for i in range(12):
        value = step(value)
        data[i] = value & 0xFF
        value = step(value) & 0x7FFF
    struct.pack_into(">q", data, 12, ticks)
    data[20:32] = bytes(12)
    struct.pack_into(">HHH", data, 32, 0, megabits, 0)
    struct.pack_into(">HH", data, 508, *checksums(bytes(data[:508])))
    for copy in (0, 1):
        at = (1 + copy) * BLOCK
        struct.pack_into(">h", data, at + BLOCK - 6, copy)
        struct.pack_into(">HH", data, at + BLOCK - 4, *checksums(bytes(data[at:at + BLOCK - 4])))
    for copy in (0, 1):
        at = (3 + copy) * BLOCK
        data[at:at + BLOCK] = bytes(BLOCK)
        struct.pack_into(">HHH", data, at + 4, copy, blocks - SYSTEM_BLOCKS, SYSTEM_BLOCKS - 1)
        struct.pack_into(">HH", data, at, *checksums(bytes(data[at + 4:at + BLOCK])))
    return data


def check(card):
    problems = []
    if not card.header_ok():
        problems.append("the header's checksums are wrong")
    megabits = struct.unpack_from(">H", card.block(0), 34)[0]
    if megabits != len(card.data) // MEGABIT:
        problems.append("the header says %d megabits, the image has %d" % (megabits, len(card.data) // MEGABIT))
    for copy in (0, 1):
        if not card.directory_ok(copy):
            problems.append("directory copy %d: checksums are wrong" % copy)
        if not card.map_ok(copy):
            problems.append("block map copy %d: checksums are wrong" % copy)
    free = sum(1 for block in range(SYSTEM_BLOCKS, card.blocks) if card.map_word(block) == 0)
    if free != card.map_word(FREE_BLOCKS):
        problems.append("the block map counts %d free blocks and has %d" % (card.map_word(FREE_BLOCKS), free))
    used = {}
    for number, entry in card.entries():
        game, maker, name, start, length, _ = card.describe(entry)
        chain = card.chain(start, length)
        if chain is None:
            problems.append("file %d (%s): its chain of blocks is broken" % (number, name))
            continue
        for block in chain:
            if block in used:
                problems.append("block %d belongs to files %d and %d" % (block, used[block], number))
            used[block] = number
    if len(used) != card.blocks - SYSTEM_BLOCKS - free:
        problems.append("%d blocks are in files, %d are marked used" % (len(used), card.blocks - SYSTEM_BLOCKS - free))
    return problems


def main():
    arguments = sys.argv[1:]
    megabits = 16
    if "--megabits" in arguments:
        at = arguments.index("--megabits")
        megabits = int(arguments[at + 1])
        del arguments[at:at + 2]
    if len(arguments) < 2:
        sys.exit(__doc__)
    command, path = arguments[0], Path(arguments[1])
    if command == "create":
        if megabits not in (4, 8, 16, 32, 64, 128):
            sys.exit("--megabits: 4, 8, 16, 32, 64 or 128")
        # Ticks of the console's clock (40,500,000 a second) since 2000-01-01.
        ticks = int((time.time() - 946684800) * 40500000)
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(create(megabits, ticks))
        print("%s: %d megabits, %d free blocks" % (path, megabits, megabits * MEGABIT // BLOCK - SYSTEM_BLOCKS))
        return 0
    card = Card(path.read_bytes())
    if command == "list":
        print("%s: %d megabits, %d of %d blocks free" % (path, len(card.data) // MEGABIT, card.map_word(FREE_BLOCKS),
                                                         card.blocks - SYSTEM_BLOCKS))
        for number, entry in card.entries():
            game, maker, name, start, length, seconds = card.describe(entry)
            stamp = time.strftime("%Y-%m-%d %H:%M", time.gmtime(946684800 + seconds))
            print("%3d  %s %s  %-32s %3d blocks from %4d  %s" % (number, game, maker, name, length, start, stamp))
        return 0
    if command == "check":
        problems = check(card)
        for problem in problems:
            print(problem)
        print("%s: %s" % (path, "FAIL" if problems else "ok"))
        return 1 if problems else 0
    if command == "import" and len(arguments) == 3:
        save = Path(arguments[2]).read_bytes()
        number, blocks = card.add(save[:ENTRY], save[ENTRY:])
        path.write_bytes(card.data)
        print("%s: file %d, blocks %d to %d" % (path, number, blocks[0], blocks[-1]))
        return 0
    if command == "export" and len(arguments) == 4:
        for number, entry in card.entries():
            game, maker, name, start, length, _ = card.describe(entry)
            if arguments[2] in (name, str(number)):
                chain = card.chain(start, length)
                if chain is None:
                    sys.exit("the file's chain of blocks is broken")
                Path(arguments[3]).write_bytes(entry + b"".join(bytes(card.block(block)) for block in chain))
                print("%s: %s, %d blocks" % (arguments[3], name, length))
                return 0
        sys.exit("no file %s on the card" % arguments[2])
    if command == "add-empty" and len(arguments) == 6:
        game, maker, name, count = arguments[2].encode(), arguments[3].encode(), arguments[4].encode(), int(arguments[5])
        if len(game) != 4 or len(maker) != 2 or not 0 < len(name) < 32:
            sys.exit("a game code has 4 characters, a maker code 2, a name up to 31")
        entry = bytearray(ENTRY)
        entry[0:4], entry[4:6], entry[6], entry[7] = game, maker, 0xFF, 0
        entry[8:8 + len(name)] = name
        seconds = int(time.time() - 946684800)
        struct.pack_into(">IIHHBBHHHI", entry, 0x28, seconds, 0xFFFFFFFF, 0, 0, 4, 0, 0, count, 0xFFFF, 0xFFFFFFFF)
        number, blocks = card.add(bytes(entry), bytes(count * BLOCK))
        path.write_bytes(card.data)
        print("%s: file %d, blocks %d to %d" % (path, number, blocks[0], blocks[-1]))
        return 0
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main())
