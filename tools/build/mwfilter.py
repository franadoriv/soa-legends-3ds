#!/usr/bin/env python3
"""Translate the few CodeWarrior-only constructs in game and library C for the PC build.

    python3 tools/build/mwfilter.py IN.c OUT.c      (exit 0; notes on stderr)

The matching build keeps the sources as they are. The PC build compiles a filtered copy when a source
contains inline PowerPC assembly, which no other compiler accepts:

- `asm { psq_l dst, off(base), 1, n }` and `asm { psq_st src, off(base), 1, n }`, the quantized loads and
  stores behind the SDK's fast integer/float casts, become calls to port_psq_l / port_psq_st;
- `asm { li r3, type; oris r3, r3, type; mtspr reg, r3 }`, which programs a quantization register,
  becomes port_set_gqr(reg, type);
- a block that only loads registers and stores them again (how the SDK copies a matrix into the graphics
  FIFO) becomes the same copy in C;
- any other `asm { ... }` block becomes port_unsupported_asm(), which stops the program if reached, and is
  reported;
- a whole `asm` function is removed and reported: the port supplies a C definition (port/guest/);
- `#line 0x69` becomes `#line 105`.

Everything else passes through, with a #line directive so diagnostics name the original file.
"""

import re
import sys

BLOCK = re.compile(r"\basm\s*\{([^{}]*)\}")
FUNCTION = re.compile(r"^(?:static\s+)?asm\s+[\w\s\*]+?\b(\w+)\s*\([^;{]*\)\s*\{", re.M)
HEX_LINE = re.compile(r"^(\s*#\s*line\s+)(0x[0-9A-Fa-f]+)", re.M)
ZERO = re.compile(r"xor (\w+) ?, ?\1 ?, ?\1$")
COPY = re.compile(r"(psq_l|psq_st|lfs|stfs|lwz|stw) (\w+) ?, ?(-?(?:0x[0-9A-Fa-f]+|\d+)) ?\( ?(\w+) ?\)(?: ?, ?0 ?, ?\w+)?$")
PSQ = re.compile(r"(psq_l|psq_st)\s+(\w+)\s*,\s*(-?(?:0x[0-9A-Fa-f]+|\d+))\s*\(\s*(\w+)\s*\)\s*,\s*1\s*,\s*(\d)$")
GQR = re.compile(r"li\s+r3\s*,\s*(\w+)\s*;?\s*oris\s+r3\s*,\s*r3\s*,\s*(\w+)\s*;?\s*mtspr\s+(\w+)\s*,\s*r3$")


def strip_comments(text):
    """Blank out comments, keeping every newline and column."""
    def blank(match):
        return re.sub(r"[^\n]", " ", match.group(0))
    return re.sub(r"/\*.*?\*/|//[^\n]*", blank, text, flags=re.S)


def translate_copy(instructions):
    """A block that only loads registers from memory and then stores them: a copy, word by word.

    psq_l/psq_st with W=0 move a pair of floats, lfs/stfs one float, lwz/stw one word. The SDK writes
    matrices into the graphics FIFO this way, so every store is volatile (port/host/becc_rt.c)."""
    loaded, out = {}, []
    for instruction in instructions:
        match = ZERO.match(instruction)
        if match:  # `xor r, r, r`: a zero word
            loaded[match.group(1)] = (None, 0, 1, "u32")
            continue
        match = COPY.match(instruction)
        if not match:
            return None
        mnemonic, register, offset, base = match.group(1), match.group(2), int(match.group(3), 0), match.group(4)
        if mnemonic in ("psq_l", "lfs", "lwz"):
            loaded[register] = (base, offset, 2 if mnemonic == "psq_l" else 1, "u32" if mnemonic == "lwz" else "f32")
            continue
        if register not in loaded:
            return None
        source, at, count, kind = loaded[register]
        if (mnemonic == "stw") != (kind == "u32") or (mnemonic == "psq_st" and count != 2):
            return None
        if source is None:
            out.append("*(volatile u32 *)((char *)(%s) + %d) = 0;" % (base, offset))
            continue
        for index in range(2 if mnemonic == "psq_st" else 1):
            out.append("*(volatile %s *)((char *)(%s) + %d) = *(const %s *)((const char *)(%s) + %d);" % (
                kind, base, offset + 4 * index, kind, source, at + 4 * index))
    return " ".join(out) if out else None


def translate_block(body, notes, where):
    flat = " ".join(body.replace("\\\n", " ").split())
    match = GQR.match(flat)
    if match and match.group(1) == match.group(2):
        return "port_set_gqr(%s, %s);" % (match.group(3), match.group(1))
    instructions = [" ".join(part.split()) for part in re.split(r";|\n", body.replace("\\\n", "\n")) if part.strip()]
    out = []
    for instruction in instructions:
        match = PSQ.match(instruction)
        if not match:
            copy = translate_copy(instructions)
            if copy:
                return copy
            notes.append("%s: unsupported asm block: %s" % (where, flat[:80]))
            return "port_unsupported_asm();"
        mnemonic, value, offset, base, gqr = match.groups()
        if mnemonic == "psq_l":
            out.append("%s = port_psq_l((const void *)(%s), %s, %s);" % (value, base, offset, gqr))
        else:
            out.append("port_psq_st((double)(%s), (void *)(%s), %s, %s);" % (value, base, offset, gqr))
    return " ".join(out)


def filter_source(text, name):
    notes = []
    code = strip_comments(text)
    pieces, last = [], 0
    # Whole asm functions first: their bodies contain braces the block pattern must not see.
    spans = []
    for match in FUNCTION.finditer(code):
        depth, i = 0, match.end() - 1
        while True:
            if code[i] == "{":
                depth += 1
            elif code[i] == "}":
                depth -= 1
                if depth == 0:
                    break
            i += 1
        spans.append((match.start(), i + 1, "", match.group(1)))
        notes.append("%s: asm function %s removed" % (name, match.group(1)))
    for match in BLOCK.finditer(code):
        if any(start <= match.start() < end for start, end, _, _ in spans):
            continue
        line = code.count("\n", 0, match.start()) + 1
        replacement = translate_block(match.group(1), notes, "%s:%d" % (name, line))
        # Keep the line count: a block inside a macro continues with backslashes.
        continuation = "\\\n" if "\\\n" in match.group(1) else "\n"
        replacement += continuation * match.group(0).count("\n")
        spans.append((match.start(), match.end(), replacement, None))
    for start, end, replacement, removed in sorted(spans):
        pieces.append(text[last:start])
        pieces.append(replacement if removed is None else "\n" * text.count("\n", start, end))
        last = end
    pieces.append(text[last:])
    # The original compiler takes `#line 0x69`; the standard wants decimal digits.
    body = HEX_LINE.sub(lambda match: match.group(1) + str(int(match.group(2), 16)), "".join(pieces))
    return '#line 1 "%s"\n' % name.replace("\\", "/") + body, notes


def main():
    source, output = sys.argv[1], sys.argv[2]
    with open(source, encoding="latin-1") as handle:
        text = handle.read()
    text, notes = filter_source(text, source)
    with open(output, "w", encoding="latin-1") as handle:
        handle.write(text)
    for note in notes:
        print("mwfilter: " + note, file=sys.stderr)


if __name__ == "__main__":
    main()
