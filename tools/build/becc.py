#!/usr/bin/env python3
"""Compile C for the PC port so that memory keeps the GameCube's byte order (docs/port.md).

    python3 tools/build/becc.py [--externs FILE] [--keep-ir] [--opt -O1] -o OUT.o [clang options] FILE.c

The game's C reads the DOL's data and the disc's files through structs, casts and pointer arithmetic that
assume big-endian memory. Instead of converting every table and file format, this compiles the same C for
32-bit x86 with the byte order moved into the compiler:

  1. clang turns FILE.c into unoptimized LLVM IR for i386, where every access to memory is an explicit
     `load` or `store`;
  2. this script rewrites the IR: each load or store of a 16, 32 or 64-bit integer, a float, a double or a
     pointer goes through a byte swap, and constant initializers are stored swapped;
  3. clang optimizes and compiles the rewritten IR (swaps of values that never leave a register cancel).

So values in registers are native and memory is byte for byte what the console's memory would be. Not
swapped: single bytes, memcpy/memset (they move bytes), and the argument area a variadic function walks
with va_arg (the caller writes it natively). A volatile store becomes a call to __becc_vstoreN(address,
value): the original writes hardware that way, above all the graphics FIFO, and the port decides there.

--externs FILE lists data symbols that live in the loaded DOL image (one name per line). A definition of
one of them in C becomes a declaration: its storage and initial bytes come from the image.
--owners FILE with --unit NAME: FILE lists, for every function more than one unit defines, the unit
whose definition the program uses (one line each: function, unit). A library source the port overrides
in part is compiled whole; the definitions another unit owns are made local to the object and left
unused, and the unit's own calls of such a function go to the owner's. (Weak symbols would say the
same, but only ELF has them.)

The target is 32-bit x86 Linux; BECC_TARGET names another triple (i686-pc-windows-msvc) and BECC_CLANG
the compiler.

Calls without a prototype. The original compiler passes a float argument in a floating-point register
whether or not the callee was declared, so the sources call functions through implicit or empty
declarations freely; on x86 such a call pushes doubles where the callee reads floats, and expects an int
where the callee may return a float. --signatures FILE gives the parameter and return types of every
function the program defines (one line each: name, return type, comma-separated parameter types, as
--stage ir writes them to OUT.sig); a direct call whose floating-point arguments or return type disagree
with the callee's definition is rewritten to the definition's types. A structure passed by value, and
the place for a returned one, are addresses in a register there, so a declaration may say `Color *` where
the definition says `Color`: the call is rewritten to pass the bytes, or a copy's address the other way
round. The console also passes integers
and floats in separate registers, so a declaration may list them in another order than the definition
(f(p, x, n) for f(p, n, x)) and still be the same call there; such a call gets its arguments matched to
the parameters kind by kind, in order. An argument the definition needs and the call does not pass is a
real error of the source (the console's callee would read a stale register): it is passed as zero and
counted; tools/build/check_calls.py lists those calls.

Small integers. Each of the original compiler's functions widens the 8 and 16-bit values it is given itself, and the ones
that a call gives back: a caller that declares an s8 parameter as an s32 or a u8 may leave 255 in the register where the
callee reads -1. clang, for ARM (and in part for x86), leaves that to the other side and trusts it. See widen_own_side.

--stage ir stops after step 1 and leaves OUT.ll and OUT.sig; --stage obj starts from that OUT.ll. The
build uses the two stages to collect every signature before any call is rewritten.

Unsupported, reported as errors: loads and stores of whole aggregates or vectors, integers of other
widths, an existing @llvm.global_ctors. Bit-fields compile but keep x86's bit order, which differs from
the original compiler's; game code must not rely on them.
"""

import os
import re
import struct
import subprocess
import sys

CLANG = os.environ.get("BECC_CLANG", "clang-18")
TARGET = ["--target=" + os.environ.get("BECC_TARGET", "i386-linux-gnu")]
# IR generation. No optimization here: the rewrite needs every memory access to be explicit.
IRGEN = [
    "-S", "-emit-llvm", "-O0", "-Xclang", "-disable-O0-optnone", "-fno-discard-value-names",
    "-fno-pic", "-malign-double", "-msse2", "-mfpmath=sse", "-ffp-contract=off",
    "-fwrapv", "-fno-strict-aliasing", "-fno-delete-null-pointer-checks",
    "-ftrivial-auto-var-init=zero", "-fno-builtin", "-fsigned-char",
]
if "windows" in TARGET[0]:
    # Microsoft's compilers make every volatile access atomic; the rewrite wants plain loads and stores.
    # And the sources are not written for their dialect: the SDK's headers define size_t themselves.
    IRGEN += ["-fno-ms-volatile", "-fno-ms-compatibility"]
OPEN, CLOSE = "([{<", ")]}>"
SWAP_BITS = (16, 32, 64)


class Unsupported(Exception):
    pass


# ---------------------------------------------------------------------------------------------------------
# Scanning helpers


def skip_spaces(s, i):
    while i < len(s) and s[i] == " ":
        i += 1
    return i


def find_top(s, needle, start=0):
    """Index of `needle` outside brackets and quotes, or -1."""
    depth, i = 0, start
    while i < len(s):
        c = s[i]
        if c == '"':
            i = s.index('"', i + 1) + 1
            continue
        if depth == 0 and s.startswith(needle, i):
            return i
        if c in OPEN:
            depth += 1
        elif c in CLOSE:
            depth -= 1
        i += 1
    return -1


def balanced_end(s, i):
    """s[i] opens a bracket: return the index after its matching close."""
    depth = 0
    while i < len(s):
        c = s[i]
        if c == '"':
            i = s.index('"', i + 1) + 1
            continue
        if c in OPEN:
            depth += 1
        elif c in CLOSE:
            depth -= 1
            if depth == 0:
                return i + 1
        i += 1
    raise Unsupported("unbalanced brackets: " + s[:80])


# ---------------------------------------------------------------------------------------------------------
# Types: ('int', bits) ('fp', name) ('ptr',) ('array', n, T) ('vector', n, T) ('struct', [T], packed)
#        ('named', name) ('other', word)

NAME = re.compile(r'%(?:"[^"]*"|[-a-zA-Z$._0-9]+)')
WORD = re.compile(r"[a-z_0-9]+")


def parse_type(s, i):
    i = skip_spaces(s, i)
    if s.startswith("<{", i) or s[i] == "{":
        packed = s[i] == "<"
        i += 2 if packed else 1
        members = []
        i = skip_spaces(s, i)
        while s[i] != "}":
            member, i = parse_type(s, i)
            members.append(member)
            i = skip_spaces(s, i)
            if s[i] == ",":
                i += 1
            i = skip_spaces(s, i)
        i += 2 if packed else 1
        return ("struct", members, packed), i
    if s[i] in "[<":
        close = "]" if s[i] == "[" else ">"
        match = re.compile(r"\s*(\d+) x ").match(s, i + 1)
        if not match:
            raise Unsupported("type: " + s[i:i + 40])
        element, j = parse_type(s, match.end())
        j = skip_spaces(s, j)
        if s[j] != close:
            raise Unsupported("type: " + s[i:i + 40])
        return ("array" if close == "]" else "vector", int(match.group(1)), element), j + 1
    match = NAME.match(s, i)
    if match:
        return ("named", match.group(0)), match.end()
    match = WORD.match(s, i)
    if not match:
        raise Unsupported("type: " + s[i:i + 40])
    word = match.group(0)
    if word[0] == "i" and word[1:].isdigit():
        return ("int", int(word[1:])), match.end()
    if word in ("float", "double"):
        return ("fp", word), match.end()
    if word == "ptr":
        return ("ptr",), match.end()
    return ("other", word), match.end()


def type_text(t):
    kind = t[0]
    if kind == "int":
        return "i%d" % t[1]
    if kind in ("fp", "named", "other"):
        return t[1]
    if kind == "ptr":
        return "ptr"
    if kind in ("array", "vector"):
        text = "%d x %s" % (t[1], type_text(t[2]))
        return "[" + text + "]" if kind == "array" else "<" + text + ">"
    body = ", ".join(type_text(m) for m in t[1])
    body = "{ " + body + " }" if t[1] else "{}"
    return "<" + body + ">" if t[2] else body


class Types:
    """Named struct types of the module."""

    def __init__(self, lines):
        self.named = {}
        for line in lines:
            match = re.match(r'(%(?:"[^"]*"|[-a-zA-Z$._0-9]+)) = type (.*)$', line)
            if match and match.group(2) != "opaque":
                self.named[match.group(1)] = parse_type(match.group(2), 0)[0]

    def resolve(self, t):
        while t[0] == "named":
            if t[1] not in self.named:
                raise Unsupported("opaque type " + t[1])
            t = self.named[t[1]]
        return t

    def size_align(self, t):
        """Size and alignment in bytes, as clang lays the type out for this target (-malign-double)."""
        t = self.resolve(t) if t[0] == "named" else t
        if t[0] == "int":
            size = (t[1] + 7) // 8
            return size, min(size, 8)
        if t[0] == "fp":
            return (4, 4) if t[1] == "float" else (8, 8)
        if t[0] == "ptr":
            return 4, 4
        if t[0] == "array":
            size, align = self.size_align(t[2])
            return size * t[1], align
        if t[0] == "struct":
            offset, widest = 0, 1
            for member in t[1]:
                size, align = self.size_align(member)
                if not t[2]:
                    offset = (offset + align - 1) // align * align
                    widest = max(widest, align)
                offset += size
            return (offset + widest - 1) // widest * widest, widest
        raise Unsupported("size of " + type_text(t))

    def has_fp(self, t):
        t = self.resolve(t) if t[0] == "named" else t
        if t[0] == "fp":
            return True
        if t[0] in ("array", "vector"):
            return self.has_fp(t[2])
        if t[0] == "struct":
            return any(self.has_fp(m) for m in t[1])
        return False

    def stored(self, t):
        """The type as it is stored once float and double members are replaced by swapped integers."""
        if not self.has_fp(t):
            return t
        t = self.resolve(t)
        if t[0] == "fp":
            return ("int", 32 if t[1] == "float" else 64)
        if t[0] == "array":
            return ("array", t[1], self.stored(t[2]))
        if t[0] == "struct":
            return ("struct", [self.stored(m) for m in t[1]], t[2])
        raise Unsupported("floating-point vector constant")


# ---------------------------------------------------------------------------------------------------------
# Constants

SIMPLE = re.compile(r"zeroinitializer|undef|poison")
INT = re.compile(r"-?\d+|true|false")
FP = re.compile(r"[-+]?(?:0x[0-9A-Fa-f]+|\d+\.\d*(?:[eE][-+]?\d+)?)")
GLOBAL = re.compile(r'@(?:"[^"]*"|[-a-zA-Z$._0-9]+)')
EXPR = re.compile(r"[a-z_]+(?: [a-z_]+)* ?\(")


def byteswap(value, bits):
    value &= (1 << bits) - 1
    return int.from_bytes(value.to_bytes(bits // 8, "little"), "big")


def fp_bits(text, name):
    """Bit pattern of a float or double constant as LLVM prints it."""
    if text.lower().startswith(("0x", "-0x", "+0x")):
        if not re.fullmatch(r"0x[0-9A-Fa-f]{16}", text):
            raise Unsupported("floating-point constant " + text)
        bits = int(text, 16)  # always the double's bit pattern, also for a float
        if name == "double":
            return bits
        value = struct.unpack(">d", bits.to_bytes(8, "big"))[0]
    else:
        value = float(text)
        if name == "double":
            return int.from_bytes(struct.pack(">d", value), "big")
    return int.from_bytes(struct.pack(">f", value), "big")


class Constant:
    """Parses one initializer and prints it as it must be stored."""

    def __init__(self, types):
        self.types = types
        self.fixups = []  # index paths of 32-bit slots holding an address, to be swapped at startup

    def rewrite(self, t, s, i, path):
        """Return (text of the stored value, index after it). `t` is the declared type."""
        i = skip_spaces(s, i)
        match = SIMPLE.match(s, i)
        if match:
            return match.group(0), match.end()
        kind = t[0]
        if kind == "named":
            return self.rewrite(self.types.resolve(t), s, i, path)
        if kind == "int":
            match = INT.match(s, i)
            if match:
                word = match.group(0)
                value = {"true": 1, "false": 0}.get(word)
                value = int(word) if value is None else value
                if t[1] in SWAP_BITS:
                    return str(byteswap(value, t[1])), match.end()
                if t[1] <= 8:
                    return word, match.end()
                raise Unsupported("constant of type i%d" % t[1])
            end = self.expression_end(s, i)
            if t[1] != 32:
                raise Unsupported("address expression in an i%d constant" % t[1])
            self.fixups.append(path)
            return s[i:end], end
        if kind == "fp":
            match = FP.match(s, i)
            if not match:
                raise Unsupported("floating-point constant: " + s[i:i + 40])
            bits = 32 if t[1] == "float" else 64
            return str(byteswap(fp_bits(match.group(0), t[1]), bits)), match.end()
        if kind == "ptr":
            if s.startswith("null", i):
                return "null", i + 4
            match = GLOBAL.match(s, i)
            end = match.end() if match else self.expression_end(s, i)
            self.fixups.append(path)
            return s[i:end], end
        if kind == "array" and s.startswith('c"', i):
            end = s.index('"', i + 2) + 1
            if self.types.resolve(t[2]) != ("int", 8):
                raise Unsupported("string constant of wide characters")
            return s[i:end], end
        if kind in ("array", "struct"):
            opener = "<{" if kind == "struct" and t[2] else "[" if kind == "array" else "{"
            closer = {"<{": "}>", "[": "]", "{": "}"}[opener]
            if not s.startswith(opener, i):
                raise Unsupported("aggregate constant: " + s[i:i + 40])
            i = skip_spaces(s, i + len(opener))
            parts, index = [], 0
            while not s.startswith(closer, i):
                member, i = parse_type(s, i)
                text, i = self.rewrite(member, s, i, path + [index])
                parts.append(type_text(self.types.stored(member)) + " " + text)
                index += 1
                i = skip_spaces(s, i)
                if s[i] == ",":
                    i = skip_spaces(s, i + 1)
            body = ", ".join(parts)
            if kind == "array":
                return "[" + body + "]", i + 1
            body = "{ " + body + " }" if parts else "{}"
            return ("<" + body + ">" if t[2] else body), i + len(closer)
        raise Unsupported("constant of type " + type_text(t))

    @staticmethod
    def expression_end(s, i):
        match = EXPR.match(s, i)
        if not match:
            raise Unsupported("constant: " + s[i:i + 60])
        return balanced_end(s, match.end() - 1)


# ---------------------------------------------------------------------------------------------------------
# The module

GLOBAL_LINE = re.compile(r'(@(?:"[^"]*"|[-a-zA-Z$._0-9]+)) = (.*)$')
DEFINE = re.compile(r'define (.*?)(@(?:"[^"]*"|[-a-zA-Z$._0-9]+))\(')
CALL = re.compile(r"(\s*)(?:(%\S+) = )?((?:tail |musttail |notail )?call )(.*)$")
RETURN_ATTRIBUTES = {"noundef", "signext", "zeroext", "nonnull", "noalias", "inreg"}
SCALARS = re.compile(r"(?:void|float|double|ptr|i\d+)$")
FLOATING = {"float", "double"}
# The kind of register the console passes a value in: general or floating-point.
REGISTER = {"ptr": "g", "i1": "g", "i8": "g", "i16": "g", "i32": "g", "float": "f", "double": "f"}


def split_top(s):
    """Split at commas outside brackets."""
    parts, start = [], 0
    while True:
        comma = find_top(s, ",", start)
        if comma < 0:
            break
        parts.append(s[start:comma].strip())
        start = comma + 1
    last = s[start:].strip()
    return parts + [last] if last else parts


AGGREGATE = re.compile(r"\b(byval|sret)\(")


def aggregate_of(text, types):
    """('byval' or 'sret', size in bytes) when an argument or parameter is a structure in memory."""
    match = AGGREGATE.search(text)
    if not match:
        return None
    return match.group(1), types.size_align(parse_type(text, match.end())[0])[0]


def definition_signature(line, types):
    """(name, is internal, return type, [parameter types], variadic) of a `define` line, or None.

    A parameter type may carry a suffix: i8.s and i16.z say how a caller widens a small integer,
    ptr.vN is a structure of N bytes passed by value, ptr.rN the place for a returned structure."""
    match = DEFINE.match(line)
    if not match:
        return None
    words = match.group(1).split()
    result = words[-1] if words else ""
    if not SCALARS.match(result):
        return None  # returns an aggregate: nothing a caller could get wrong by promotion
    end = balanced_end(line, match.end() - 1)
    parameters, variadic = [], False
    for part in split_top(line[match.end():end - 1]):
        if part == "...":
            variadic = True
        else:
            kind, attributes = type_text(parse_type(part, 0)[0]), part.split()
            aggregate = aggregate_of(part, types)
            if kind in ("i8", "i16"):  # how the caller must widen it to a stack slot
                kind += ".s" if "signext" in attributes else ".z" if "zeroext" in attributes else ""
            elif aggregate:
                kind += ".%s%d" % ("v" if aggregate[0] == "byval" else "r", aggregate[1])
            parameters.append(kind)
    return match.group(2)[1:].strip('"'), "internal" in words, result, parameters, variadic


def read_signatures(path):
    table = {}
    with open(path, encoding="utf-8") as handle:
        for line in handle:
            words = line.split()
            if len(words) >= 2:
                parameters = words[2].split(",") if len(words) > 2 else []
                variadic = bool(parameters) and parameters[-1] == "..."
                table[words[0]] = (words[1], parameters[:-1] if variadic else parameters, variadic)
    return table


def signature_lines(text):
    """The lines --stage ir writes: the externally visible functions a module defines."""
    lines, types = [], Types(text.split("\n"))
    for line in text.split("\n"):
        if line.startswith("define "):
            found = definition_signature(line, types)
            if found and not found[1]:
                name, _, result, parameters, variadic = found
                lines.append("%s %s %s\n" % (name, result, ",".join(parameters + ["..."] * variadic)))
    return lines
LOAD = re.compile(r"(\s*)(%\S+) = load (atomic )?(volatile )?(.*)$")
STORE = re.compile(r"(\s*)store (atomic )?(volatile )?(.*)$")
VA_CALL = re.compile(r"call void @llvm\.va_(?:start|end|copy)[.\w]*\(([^)]*)\)")
DIVIDE = re.compile(r"(\s*)(%\S+) = ([su])(div|rem) i32 (\S+), (%\S+)\s*$")  # by a value, not a constant
FP_TO_INT = re.compile(r"(\s*)(%\S+) = fpto([su])i (float|double) (\S+) to i(\d+)\s*$")


class Module:
    def __init__(self, text, externs, replaced=frozenset(), signatures=None):
        self.lines = text.split("\n")
        self.externs = externs
        self.replaced = replaced  # functions this unit defines and another unit owns
        # What a call is checked against: the program's functions, then this module's own (also static).
        self.signatures = dict(signatures or {})
        self.adapted = self.missing = self.lost = 0
        self.copies = []  # stack slots for structures a callee takes by address: (name, size)
        self.uses_memcpy = False
        self.types = Types(self.lines)
        for line in self.lines:
            if line.startswith("define "):
                found = definition_signature(line, self.types)
                if found:
                    self.signatures[found[0]] = found[2:]
        self.counter = 0
        self.fixups = []  # (global name, declared type text, index path)
        self.used_bits = set()
        self.hooks = set()  # widths of volatile stores, which call __becc_vstoreN (port/host)
        self.intrinsics = set()  # declarations of the intrinsics the rewrite added

    def temp(self):
        self.counter += 1
        return "%%__be.%d" % self.counter

    def run(self):
        if any(line.startswith("@llvm.global_ctors") for line in self.lines):
            raise Unsupported("module already has @llvm.global_ctors")
        out, i, declarations = [], 0, []
        while i < len(self.lines):
            line = self.lines[i]
            if line.startswith("define "):
                end = i
                while self.lines[end] != "}":
                    end += 1
                body = self.function(self.lines[i:end + 1])
                match = DEFINE.match(body[0])
                if match and match.group(2)[1:].strip('"') in self.replaced:
                    declarations.append(self.disown(body, match))
                out.extend(body)
                i = end + 1
                continue
            match = GLOBAL_LINE.match(line)
            if match and not match.group(1).startswith("@llvm."):
                line = self.global_variable(match.group(1), match.group(2), line)
            out.append(line)
            i += 1
        text = "\n".join(out)
        tail = declarations
        if self.fixups:
            tail.append("define internal void @__becc_fixups() {")
            for index, (name, declared, path) in enumerate(self.fixups):
                slot = "getelementptr inbounds (%s, ptr %s, %s)" % (
                    declared, name, ", ".join("i32 %d" % n for n in [0] + path))
                tail.append("  %%a%d = load i32, ptr %s, align 1" % (index, slot))
                tail.append("  %%b%d = call i32 @llvm.bswap.i32(i32 %%a%d)" % (index, index))
                tail.append("  store i32 %%b%d, ptr %s, align 1" % (index, slot))
            tail += ["  ret void", "}",
                     "@llvm.global_ctors = appending global [1 x { i32, ptr, ptr }] "
                     "[{ i32, ptr, ptr } { i32 101, ptr @__becc_fixups, ptr null }]"]
            self.used_bits.add(32)
        for bits in sorted(self.used_bits):
            declaration = "declare i%d @llvm.bswap.i%d(i%d)" % (bits, bits, bits)
            if declaration not in text:
                tail.append(declaration)
        for bits in sorted(self.hooks):
            tail.append("declare void @__becc_vstore%d(ptr, i%d)" % (bits, bits))
        if self.uses_memcpy and "declare void @llvm.memcpy.p0.p0.i32(" not in text:
            tail.append("declare void @llvm.memcpy.p0.p0.i32(ptr, ptr, i32, i1)")
        tail += [declaration for declaration in sorted(self.intrinsics) if declaration not in text]
        return text + "\n" + "\n".join(tail) + "\n"

    @staticmethod
    def disown(body, match):
        """Make a definition another unit owns local; return the declaration of the owner's."""
        name = match.group(2)
        end = balanced_end(body[0], match.end() - 1)
        words = [word for word in match.group(1).split() if word not in ("dso_local", "weak", "hidden")]
        parameters = []
        for part in split_top(body[0][match.end():end - 1]):
            pieces = part.split()
            if len(pieces) > 1 and pieces[-1].startswith("%"):
                pieces.pop()  # a declaration does not name its parameters
            parameters.append(" ".join(pieces))
        local = '@"__replaced.%s"' % name[1:].strip('"')
        body[0] = "define internal %s %s(%s" % (" ".join(words), local, body[0][match.end():])
        return "declare %s %s(%s)" % (" ".join(words), name, ", ".join(parameters))

    # -- globals --------------------------------------------------------------------------------------

    def global_variable(self, name, rest, line):
        found = [p for p in (find_top(" " + rest, " global "), find_top(" " + rest, " constant ")) if p >= 0]
        if not found:
            return line  # an alias or something else that holds no data
        position = min(found)
        keyword = "global" if (" " + rest).startswith(" global ", position) else "constant"
        prefix = rest[:position].strip()
        after = position + len(keyword) + 1
        declared, i = parse_type(rest, after)
        declared_text = rest[after:i].strip()
        i = skip_spaces(rest, i)
        if i >= len(rest) or rest[i] == ",":
            return line  # a declaration
        if name[1:].strip('"') in self.externs:
            align = re.search(r", align \d+", rest[i:])
            return "%s = external dso_local global %s%s" % (name, declared_text, align.group(0) if align else "")
        constant = Constant(self.types)
        value, end = constant.rewrite(declared, rest, i, [])
        for path in constant.fixups:
            self.fixups.append((name, declared_text, path))
        if constant.fixups:
            keyword = "global"  # written once at startup
        stored = type_text(self.types.stored(declared))
        return "%s = %s %s %s %s%s" % (name, prefix, keyword, stored, value, rest[end:])

    # -- functions ------------------------------------------------------------------------------------

    def function(self, lines):
        native = set()  # va_list objects: va_start writes them natively
        for line in lines:
            match = VA_CALL.search(line)
            if match:
                native.update(re.findall(r"ptr (?:[a-z]+ )*(%\S+?)(?:,|$)", match.group(1)))
        out = []
        for line in lines:
            if " load " in line:
                match = LOAD.match(line)
                if match:
                    out.extend(self.load(match, native, line))
                    continue
            elif line.lstrip().startswith("store "):
                match = STORE.match(line)
                if match:
                    out.extend(self.store(match, native, line))
                    continue
            elif "call " in line and "@" in line:
                out.extend(self.call(line))
                continue
            elif "div i32 " in line or "rem i32 " in line:
                match = DIVIDE.match(line)
                if match:
                    out.extend(self.divide(match))
                    continue
            elif " = fpto" in line:
                match = FP_TO_INT.match(line)
                if match and int(match.group(6)) <= 32:
                    out.extend(self.fp_to_int(match))
                    continue
            out.append(line)
        if self.copies:  # after the entry block's label, if it has one
            at = 2 if len(out) > 1 and out[1].endswith(":") else 1
            out[at:at] = ["  %s = alloca [%d x i8], align 8" % copy for copy in self.copies]
            self.copies = []
        return out

    def divide(self, match):
        """A division by a number that may be 0, the way the console does it. There it does not fault: the
        quotient is 0, or -1 for a negative number divided as signed, and the original compiler's remainder,
        n - q * d, is then n itself. x86 faults, and the ARM's library gives other numbers. The game does it:
        a ship battle's first frames take a remainder by a count still 0."""
        indent, result, sign, kind, value, divisor = match.groups()
        zero, safe, whole = self.temp(), self.temp(), self.temp()
        out = ["%s%s = icmp eq i32 %s, 0" % (indent, zero, divisor),
               "%s%s = select i1 %s, i32 1, i32 %s" % (indent, safe, zero, divisor),
               "%s%s = %s%s i32 %s, %s" % (indent, whole, sign, kind, value, safe)]
        by_zero = value if kind == "rem" else "0"
        if kind == "div" and sign == "s":
            by_zero = self.temp()
            out.append("%s%s = ashr i32 %s, 31" % (indent, by_zero, value))
        out.append("%s%s = select i1 %s, i32 %s, i32 %s" % (indent, result, zero, by_zero, whole))
        return out

    def fp_to_int(self, match):
        """A conversion to an integer the way the console does it. Out of range, x86 gives 0x80000000
        and C leaves it undefined; PowerPC's fctiwz saturates (not-a-number becomes 0x80000000), and
        the original compiler used it for every integer type of up to 32 bits except unsigned int,
        cutting the result to the type's width. For unsigned int it calls the runtime's
        __cvt_fp2unsigned: 0 below zero, 0xFFFFFFFF from 2^32 up and for not-a-number."""
        indent, result, sign, kind, value, bits = match.groups()
        bits = int(bits)
        unsigned = sign == "u" and bits == 32
        name = "llvm.fpto%si.sat.i32.%s" % ("u" if unsigned else "s", "f32" if kind == "float" else "f64")
        self.intrinsics.add("declare i32 @%s(%s)" % (name, kind))
        clamped, unordered, wide = self.temp(), self.temp(), result if bits == 32 else self.temp()
        out = ["%s%s = call i32 @%s(%s %s)" % (indent, clamped, name, kind, value),
               "%s%s = fcmp uno %s %s, %s" % (indent, unordered, kind, value, value),
               "%s%s = select i1 %s, i32 %s, i32 %s" % (indent, wide, unordered, "-1" if unsigned else "-2147483648", clamped)]
        if bits < 32:
            out.append("%s%s = trunc i32 %s to i%d" % (indent, result, wide, bits))
        return out

    def call(self, line):
        """Give a direct call the argument and return types of the callee's definition (see the header)."""
        match = CALL.match(line)
        if not match:
            return [line]
        indent, result, word, rest = match.groups()
        at = find_top(rest, "@")
        name = GLOBAL.match(rest, at) if at >= 0 else None
        if not name or not rest.startswith("(", name.end()):
            return [line]  # an indirect call
        signature = self.signatures.get(name.group(0)[1:].strip('"'))
        if not signature:
            return [line]
        wanted, parameters, variadic = signature
        head = rest[:at].split()
        while head and head[0] in RETURN_ATTRIBUTES:
            head.pop(0)
        if not head or not SCALARS.match(head[0]):
            return [line]
        returned = head[0]
        end = balanced_end(rest, name.end())
        arguments, before = split_top(rest[name.end() + 1:end - 1]), []
        kinds = [type_text(parse_type(argument, 0)[0]) for argument in arguments]
        bases = [parameter.split(".")[0] for parameter in parameters]
        have, want = [REGISTER.get(kind) for kind in kinds], [REGISTER.get(base) for base in bases]
        changed = False
        if not variadic and None not in have and None not in want and have[:len(want)] != want:
            # The console passes integers and pointers in one set of registers and floats in another,
            # so only the order within each kind matters there. Hand each parameter the next argument
            # of its kind; an argument the callee has no parameter for is dropped, as it ignores it.
            queues = {"g": [i for i, kind in enumerate(have) if kind == "g"],
                      "f": [i for i, kind in enumerate(have) if kind == "f"]}
            matched = []
            for parameter, base in zip(parameters, bases):
                queue = queues[REGISTER[base]]
                if queue:
                    index = queue.pop(0)
                    matched.append(self.convert(arguments[index], kinds[index], parameter, indent, before))
                else:  # the console's callee would read a register nobody set
                    self.missing += 1
                    matched.append("%s %s" % (base, "null" if base == "ptr" else "0.0" if base in FLOATING else "0"))
            arguments, kinds, changed = matched, bases, True
        else:
            for index, argument in enumerate(arguments):
                if index >= len(bases):
                    break
                wanted_aggregate = parameters[index].partition(".")[2][:1] in ("v", "r")
                if ({kinds[index], bases[index]} == FLOATING
                        or bool(AGGREGATE.search(argument)) != wanted_aggregate):
                    arguments[index] = self.convert(argument, kinds[index], parameters[index], indent, before)
                    kinds[index], changed = bases[index], True
        fix_return = returned != wanted and (returned in FLOATING or wanted in FLOATING or "void" in (returned, wanted))
        if not changed and not fix_return:
            return [line]
        self.adapted += 1
        zero = "null" if returned == "ptr" else "0.0" if returned in FLOATING else "0"
        if variadic:  # the type names the fixed parameters only
            kinds = kinds[:len(parameters)] + ["..."]
        text = "%s%s (%s) %s(%s)%s" % (word, wanted if fix_return else returned, ", ".join(kinds),
                                       name.group(0), ", ".join(arguments), rest[end:])
        if not fix_return:
            return before + ["%s%s%s" % (indent, result + " = " if result else "", text)]
        if wanted == "void" or not result:
            out = before + ["%s%s%s" % (indent, "" if wanted == "void" else self.temp() + " = ", text)]
            if result:  # the caller named a value the callee never returns
                out.append("%s%s = select i1 true, %s %s, %s %s" % (indent, result, returned, zero, returned, zero))
            return out
        value = self.temp()
        out = before + ["%s%s = %s" % (indent, value, text)]
        if returned in FLOATING and wanted in FLOATING:
            out.append("%s%s = %s %s %s to %s" % (indent, result, "fpext" if returned == "double" else "fptrunc",
                                                  wanted, value, returned))
        else:  # an integer expected of a function that returns a float, or the reverse: no meaningful value
            self.lost += 1
            out.append("%s%s = select i1 true, %s %s, %s %s" % (indent, result, returned, zero, returned, zero))
        return out

    def convert(self, argument, kind, parameter, indent, before):
        """The argument as the parameter's type; conversions go to `before`. Returns the new argument."""
        base, _, extension = parameter.partition(".")
        words = argument.split()
        value = words[-1]
        given = aggregate_of(argument, self.types)
        if extension[:1] in ("v", "r"):
            # The definition takes a structure by value (or returns one into this place) and the call
            # passes its address, as the console's convention does for both: mark it, so that the
            # bytes are copied to the stack (or the callee pops the address, for a return).
            if given:
                return argument
            if kind != "ptr":
                converted = self.temp()
                before.append("%s%s = inttoptr %s %s to ptr" % (indent, converted, kind, value))
                value = converted
            return "ptr %s([%s x i8]) align 4 %s" % ("byval" if extension[0] == "v" else "sret", extension[1:], value)
        if given:
            # The call passes a structure by value and the definition takes its address: the console's
            # caller hands over a copy, so make one.
            if given[0] == "byval":
                copy = self.temp()
                self.copies.append((copy, given[1]))
                self.uses_memcpy = True
                before.append("%scall void @llvm.memcpy.p0.p0.i32(ptr align 1 %s, ptr align 1 %s, i32 %d, i1 false)"
                              % (indent, copy, value, given[1]))
                value = copy
            argument, kind = "ptr noundef " + value, "ptr"
            if base == "ptr":
                return argument

        def step(operation, source, target):
            nonlocal value
            converted = self.temp()
            before.append("%s%s = %s %s %s to %s" % (indent, converted, operation, source, value, target))
            value = converted

        if kind == base:
            return argument
        if kind in FLOATING:
            step("fptrunc" if kind == "double" else "fpext", kind, base)
        else:
            if kind == "ptr":
                step("ptrtoint", "ptr", "i32")
                kind = "i32"
            bits, target = int(kind[1:]), 32 if base == "ptr" else int(base[1:])
            if bits > target:
                step("trunc", kind, "i%d" % target)
            elif bits < target:
                step("sext" if "signext" in words else "zext", kind, "i%d" % target)
            if base == "ptr":
                step("inttoptr", "i32", "ptr")
        attribute = {"s": " signext", "z": " zeroext"}.get(extension, "")
        return "%s noundef%s %s" % (base, attribute, value)

    @staticmethod
    def is_native(pointer, native):
        # The argument area of a variadic function: va_arg reads what the caller pushed natively.
        return pointer in native or pointer.startswith("%argp.cur")

    def scalar(self, t, where):
        """('int', bits) to swap as, plus the conversion a value needs; None when no swap applies."""
        if t[0] == "int":
            if t[1] in SWAP_BITS:
                return t[1], None
            if t[1] <= 8:
                return None
        elif t[0] == "fp":
            return (32, "bitcast") if t[1] == "float" else (64, "bitcast")
        elif t[0] == "ptr":
            return 32, "ptr"
        raise Unsupported("%s of type %s" % (where, type_text(t)))

    def load(self, match, native, line):
        indent, result, atomic, volatile, rest = match.groups()
        t, i = parse_type(rest, 0)
        split = find_top(rest, ", align ", i)
        if atomic or not rest.startswith(", ptr ", i) or split < 0:
            raise Unsupported(line.strip())
        pointer = rest[i + 6:split]
        how = self.scalar(t, "load")
        if how is None or self.is_native(pointer, native):
            return [line]
        bits, conversion = how
        self.used_bits.add(bits)
        raw, swapped = self.temp(), self.temp()
        # Metadata is dropped: clang's refers to the original type (!nonnull on a pointer load, say).
        align = re.match(r", align \d+", rest[split:]).group(0)
        out = ["%s%s = load %si%d, ptr %s%s" % (indent, raw, volatile or "", bits, pointer, align)]
        target = result if conversion is None else swapped
        out.append("%s%s = call i%d @llvm.bswap.i%d(i%d %s)" % (indent, target, bits, bits, bits, raw))
        if conversion == "bitcast":
            out.append("%s%s = bitcast i%d %s to %s" % (indent, result, bits, swapped, type_text(t)))
        elif conversion == "ptr":
            out.append("%s%s = inttoptr i32 %s to ptr" % (indent, result, swapped))
        return out

    def store(self, match, native, line):
        indent, atomic, volatile, rest = match.groups()
        t, i = parse_type(rest, 0)
        split = find_top(rest, ", ptr ", i)
        end = find_top(rest, ", align ", split + 1) if split >= 0 else -1
        if atomic or split < 0 or end < 0:
            raise Unsupported(line.strip())
        value, pointer = rest[i:split].strip(), rest[split + 6:end]
        how = self.scalar(t, "store")
        if self.is_native(pointer, native):
            return [line]
        if volatile:
            return self.volatile_store(indent, t, how, value, pointer)
        if how is None:
            return [line]
        bits, conversion = how
        self.used_bits.add(bits)
        out = []
        if conversion == "bitcast":
            integer = self.temp()
            out.append("%s%s = bitcast %s %s to i%d" % (indent, integer, type_text(t), value, bits))
            value = integer
        elif conversion == "ptr":
            integer = self.temp()
            out.append("%s%s = ptrtoint ptr %s to i32" % (indent, integer, value))
            value = integer
        swapped = self.temp()
        out.append("%s%s = call i%d @llvm.bswap.i%d(i%d %s)" % (indent, swapped, bits, bits, bits, value))
        align = re.match(r", align \d+", rest[end:]).group(0)
        out.append("%sstore %si%d %s, ptr %s%s" % (indent, volatile or "", bits, swapped, pointer, align))
        return out


    def volatile_store(self, indent, t, how, value, pointer):
        """Volatile stores go through the port: the original writes hardware this way (the GX FIFO)."""
        bits, conversion = how if how else (t[1] if t[1] == 8 else None, None)
        if bits is None:
            raise Unsupported("volatile store of type " + type_text(t))
        out = []
        if conversion == "bitcast":
            integer = self.temp()
            out.append("%s%s = bitcast %s %s to i%d" % (indent, integer, type_text(t), value, bits))
            value = integer
        elif conversion == "ptr":
            integer = self.temp()
            out.append("%s%s = ptrtoint ptr %s to i32" % (indent, integer, value))
            value = integer
        self.hooks.add(bits)
        out.append("%scall void @__becc_vstore%d(ptr %s, i%d %s)" % (indent, bits, pointer, bits, value))
        return out


LOW_MEMORY = os.environ.get("PORT_LOW_MEMORY") == "1"
CONSTANT_POINTER = re.compile(r"inttoptr \(i32 (-?\d+) to ptr\)")


def low_pointer(match):
    """PORT_LOW_MEMORY (port/include/port_host.h): a console address written as a constant in the
    source, (u32 *)0x800000F8 or the graphics FIFO's 0xCC008000, moves where the port keeps it."""
    value = int(match.group(1)) & 0xFFFFFFFF
    if 0x80000000 <= value < 0x81800000 or 0xC0000000 <= value < 0xC1800000 or 0xCC000000 <= value < 0xCC010000:
        value = (value & 0x07FFFFFF) | 0x08000000
        return "inttoptr (i32 %d to ptr)" % value
    return match.group(0)


IMAGE_COPY = re.compile(r"^@(__const\.[-\w$.]+) = private unnamed_addr constant (.*?), align (\d+)$", re.M)
GLOBAL_DEFINITION = re.compile(r"^@(\"?[-\w$.]+\"?) = [^=\n]*?\b(?:constant|global) (.*?), align \d+$", re.M)


def image_copies(text, externs):
    """A local initialized from a constant table, `T local = table;`, is a copy of a private constant clang
    makes from the table's initializer in the source. A table that lives in the DOL image (externs) has its
    bytes there, not in the source: such copies are made from the image, as the original program does, so
    that what the port writes into the image (a language's text, port/host/lang.c) is what the code reads."""
    tables = {}
    for match in GLOBAL_DEFINITION.finditer(text):
        if match.group(1).strip('"') in externs:
            tables.setdefault(match.group(2), match.group(1))
    renamed = {match.group(1): tables[match.group(2)] for match in IMAGE_COPY.finditer(text)
               if match.group(2) in tables and int(match.group(3)) <= 4}
    if not renamed:
        return text
    print("becc: %d constant copies of the image's tables made from the image" % len(renamed))
    text = IMAGE_COPY.sub(lambda match: "" if match.group(1) in renamed else match.group(0), text)
    uses = re.compile(r"@(%s)(?![-\w$.])" % "|".join(re.escape(name) for name in renamed))
    return uses.sub(lambda match: "@" + renamed[match.group(1)], text)


def rewrite(text, externs=frozenset(), replaced=frozenset(), signatures=None, report=None):
    if "target triple = \"i386" not in text and "target triple = \"i686" not in text:
        raise Unsupported("the rewrite assumes 32-bit x86 IR")
    if LOW_MEMORY:
        text = CONSTANT_POINTER.sub(low_pointer, text)
    text = image_copies(text, externs)
    module = Module(text, externs, replaced, signatures)
    out, declared = match_declarations(module.run(), module.signatures)
    out = widen_own_side(out)
    if report is not None:
        report.extend([module.adapted, module.missing, module.lost, declared])
    return out


WIDENS = re.compile(r" (?:signext|zeroext)\b")
CALL_RETURN = re.compile(r"(= (?:tail |musttail |notail )?call (?:noundef )?)(?:signext|zeroext) ")


def widen_own_side(text):
    """No function trusts another to have widened a small integer: the parameters of the functions defined here and the
    values their calls give back lose the attribute that says so, and the code generator widens them where they are used.
    The arguments of the calls and the values returned keep it: they are still widened for the other side (the port's own
    code, compiled without this script, does trust it)."""
    lines = text.split("\n")
    for number, line in enumerate(lines):
        if line.startswith("define "):
            at = DEFINE.match(line)
            if at:
                end = balanced_end(line, at.end() - 1)
                lines[number] = line[:at.end()] + WIDENS.sub("", line[at.end():end]) + line[end:]
        elif line.startswith("declare "):
            at = DECLARE.match(line)
            if at:
                lines[number] = "declare " + WIDENS.sub("", " " + at.group(1))[1:] + line[at.end(1):]
        elif "call " in line:
            lines[number] = CALL_RETURN.sub(r"\1", line)
    return "\n".join(lines)


DECLARE = re.compile(r'declare ([^@]*)(@(?:"[^"]*"|[-\w.$]+))\(')


def match_declarations(text, signatures):
    """Each declaration of a function the program defines, given its definition's types, as Module.call gives
    every direct call. Left as the caller's source declared it (an extra or missing parameter, an int for a
    float), the optimizer would make the adapted calls fit the declaration again, casting the arguments by
    their place: what the console passes in a float register would then go in an integer one. Returns the
    text and how many declarations changed."""
    lines, changed = text.split("\n"), 0
    for number, line in enumerate(lines):
        match = DECLARE.match(line)
        if not match:
            continue
        signature = signatures.get(match.group(2)[1:].strip('"'))
        if not signature or signature[2]:
            continue
        wanted, parameters, _ = signature
        if any("." in parameter and parameter.split(".")[1][:1] in ("v", "r") for parameter in parameters):
            continue
        end = balanced_end(line, match.end() - 1)
        parts = split_top(line[match.end():end - 1])
        if "..." in parts:
            continue
        head = match.group(1).split()
        if not head or not SCALARS.match(head[-1]):
            continue
        bases = [parameter.split(".")[0] for parameter in parameters]
        declared = [type_text(parse_type(part, 0)[0]) for part in parts]
        # Only what Module.call adapts: another count, another kind of register, float for double (or the
        # reverse), another return the call fixes. Integers of other widths in the same places it leaves
        # alone, so their declaration must stay as the calls are.
        if len(declared) == len(bases) and all(
                had == base or (REGISTER.get(had) == REGISTER.get(base) and FLOATING.isdisjoint((had, base)))
                for had, base in zip(declared, bases)) and (
                head[-1] == wanted or not (head[-1] in FLOATING or wanted in FLOATING or "void" in (head[-1], wanted))):
            continue
        typed = []
        for parameter in parameters:
            base, _, extension = parameter.partition(".")
            typed.append(base + (" signext" if extension == "s" else " zeroext" if extension == "z" else ""))
        if head[-1] != wanted:
            head = [word for word in head[:-1] if word not in ("signext", "zeroext", "noundef")] + [wanted]
        lines[number] = "declare %s %s(%s)%s" % (" ".join(head), match.group(2), ", ".join(typed), line[end:])
        changed += 1
    return "\n".join(lines), changed


# ---------------------------------------------------------------------------------------------------------
# Driver


def main(argv):
    externs, keep, output, optimize, passthrough, source = frozenset(), False, None, os.environ.get("BECC_OPT", "-O1"), [], None
    stage, signatures, owners, unit = "all", None, {}, None
    i = 0
    while i < len(argv):
        arg = argv[i]
        if arg == "--owners":
            i += 1
            with open(argv[i], encoding="utf-8") as handle:
                owners = dict(line.split() for line in handle if line.strip())
        elif arg == "--unit":
            i += 1
            unit = argv[i]
        elif arg == "--stage":
            i += 1
            stage = argv[i]
        elif arg == "--signatures":
            i += 1
            signatures = read_signatures(argv[i])
        elif arg == "--externs":
            i += 1
            with open(argv[i], encoding="utf-8") as handle:
                externs = frozenset(line.strip() for line in handle if line.strip())
        elif arg == "--keep-ir":
            keep = True
        elif arg == "--opt":
            i += 1
            optimize = argv[i]
        elif arg == "-o":
            i += 1
            output = argv[i]
        elif arg.endswith(".c") and not arg.startswith("-"):
            source = arg
        else:
            passthrough.append(arg)
        i += 1
    if not output or (not source and stage != "obj"):
        sys.exit(__doc__)
    base = output[:-2] if output.endswith(".o") else output
    plain, swapped = base + ".ll", base + ".be.ll"
    if stage != "obj":
        subprocess.run([CLANG, *TARGET, *IRGEN, *passthrough, source, "-o", plain], check=True)
    with open(plain, encoding="utf-8") as handle:
        text = handle.read()
    if stage == "ir":
        with open(base + ".sig", "w", encoding="utf-8") as handle:
            handle.writelines(signature_lines(text))
        return
    report = []
    try:
        replaced = frozenset(name for name, owner in owners.items() if owner != unit)
        text = rewrite(text, externs, replaced, signatures, report)
    except Unsupported as error:
        sys.exit("becc: %s: %s" % (source or plain, error))
    if report[0]:
        print("becc: %d calls adapted to their callee's types" % report[0])
    if report[3]:
        print("becc: %d declarations given their definition's types" % report[3])
    if report[1]:
        print("becc: %d arguments missing in calls (tools/build/check_calls.py lists them)" % report[1])
    if report[2]:  # a declaration that says int for a float (or the reverse), whose value the caller uses
        print("becc: %d calls take an integer for a floating-point result, or the reverse: given 0" % report[2])
    with open(swapped, "w", encoding="utf-8") as handle:
        handle.write(text)
    subprocess.run([CLANG, *TARGET, "-c", optimize, "-fno-pic", "-msse2", "-mfpmath=sse",
                    "-Wno-override-module", swapped, "-o", output], check=True)
    if not keep:
        os.remove(swapped)
        if stage == "all":
            os.remove(plain)


if __name__ == "__main__":
    try:
        main(sys.argv[1:])
    except subprocess.CalledProcessError as error:
        sys.exit(error.returncode)
