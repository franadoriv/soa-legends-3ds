#!/usr/bin/env python3
"""The words of the naval battles' screens in the languages of the game's text.

The sources say them in English: in a call of naval_word() or in NAVAL_SAYS() (port/host/naval_ui.h). Their translations
are port/3ds/naval/words.txt. This makes the table the program looks them up in (build.py) and refuses the file when a
text of the sources is missing from it or one of its own is no longer used, when a translation asks for other figures than
the English, has a letter the screens' fonts lack, or does not fit its room.

    python tools/naval/words.py            check, and list what is wrong
    python tools/naval/words.py --list     the texts found in the sources
"""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
WORDS = ROOT / "port" / "3ds" / "naval" / "words.txt"
LANGUAGES = ("fr", "es", "de")  # as lang.c numbers them, from 1
LITERAL = re.compile(r'"((?:[^"\\]|\\.)*)"')
FIGURE = re.compile(r"%(?:[-+0 ]*\d*(?:\.\d+)?[a-z]|%)")


def spoken():
    """The English texts of the sources, as C writes them, and where each is first said."""
    found = {}
    for source in sorted((ROOT / "port" / "host").glob("naval_*.c")):
        text = source.read_text(encoding="utf-8")
        for call in re.finditer(r"\b(?:naval_word|NAVAL_SAYS)\(", text):
            if text[max(0, call.start() - 12):call.start()].endswith("char *"):
                continue  # its definition
            at, depth, parts, joined = call.end(), 1, [], False
            while depth:
                literal = LITERAL.match(text, at)
                if literal:
                    if joined:
                        parts[-1] += literal.group(1)
                    else:
                        parts.append(literal.group(1))
                    at, joined = literal.end(), True
                    continue
                depth += (text[at] == "(") - (text[at] == ")")
                joined = joined and text[at].isspace()
                at += 1
            for part in parts:
                if part:
                    found.setdefault(part, "%s:%d" % (source.name, text.count("\n", 0, call.start()) + 1))
    return found


def read():
    """The file's entries: (line, room, {language: text})."""
    entries, entry = [], None
    for number, line in enumerate(WORDS.read_text(encoding="utf-8").splitlines(), 1):
        if not line.strip() or line.startswith("#"):
            continue
        if line.startswith("@"):
            room = line[1:].strip()
            entry = None
            continue
        language, _, text = line.partition(" ")
        if language == "en":
            entry = {}
            entries.append((number, room, entry))
        if entry is None or language not in ("en",) + LANGUAGES or language in entry or not text.strip():
            raise ValueError("words.txt:%d: not understood: %s" % (number, line))
        entry[language] = text.rstrip()
        if language == "fr":  # the spaces its signs ask for stay with them
            entry[language] = re.sub(r"(?<=«) | (?=[»!?:;])", "\u00a0", entry[language])
    return entries


def shown(text):
    """A text as long as it is on the screen, about: a figure two digits, a name a phase's."""
    longest = {"%d": "88", "%02d": "88", "%+d": "+88", "%s": "III", "%%": "%"}
    return FIGURE.sub(lambda m: longest.get(m.group(0), "88"), text)


def lines(text, width):
    """How many lines naval_paragraph() makes of it."""
    count = 0
    for part in text.split("\\n"):
        used, count = 0, count + 1
        for word in part.split(" "):
            if used and used + 1 + len(word) > width:
                used, count = 0, count + 1
            used += len(word) + (used > 0)
            if len(word) > width:
                return 999
    return count


def drawable():
    """The codes of the port's letters: a cell of font_port.c's art that begins with '?' has none."""
    source = (ROOT / "port" / "host" / "font_port.c").read_text(encoding="utf-8")
    rows = re.findall(r'^ +"([.#? ]{55})",?$', source, re.M)
    return {0x20 + i // 12 * 8 + k for i in range(0, len(rows), 12) for k in range(8) if rows[i][k * 7] != "?"} | {0xA0}


def problems(entries):
    said, letters, out, seen = spoken(), drawable(), [], set()
    for number, room, entry in entries:
        where = "words.txt:%d" % number
        english = entry["en"]
        if english in seen:
            out.append("%s: twice: %s" % (where, english))
        seen.add(english)
        if english not in said:
            out.append("%s: no source says it: %s" % (where, english))
        for language in ("en",) + LANGUAGES:
            text = entry.get(language)
            if text is None:
                out.append("%s: no %s: %s" % (where, language, english))
                continue
            if FIGURE.findall(text) != FIGURE.findall(english):
                out.append("%s: %s has other figures: %s" % (where, language, text))
            try:
                codes = text.replace("\\n", "").replace('\\"', '"').encode("cp1252")
                missing = [c for c in codes if c not in letters]
            except UnicodeEncodeError as error:
                missing = [text[error.start]]
            if missing:
                out.append("%s: %s has letters the font lacks (%s): %s" % (where, language, missing, text))
            if "x" in room:
                width, most = map(int, room.split("x"))
                if lines(shown(text), width) > most:
                    out.append("%s: %s takes %d lines of %d, not %d: %s" % (where, language, lines(shown(text), width), width, most, text))
            elif len(shown(text)) > int(room):
                out.append("%s: %s is %d letters, not %s: %s" % (where, language, len(shown(text)), room, text))
    for english, where in said.items():
        if english not in seen:
            out.append("%s: not in words.txt: %s" % (where, english))
    return out


def table():
    """The C table of naval_ui.c's naval_word(), by the English's bytes; stops when the file is wrong."""
    entries = read()
    wrong = problems(entries)
    if wrong:
        sys.exit("the naval battles' words:\n  " + "\n  ".join(wrong))

    def c(text):
        raw = text.encode("cp1252")
        return '"%s"' % "".join(chr(b) if b < 0x80 else "\\%03o" % b for b in raw)

    def key(entry):
        return entry["en"].replace("\\n", "\n").replace('\\"', '"').encode("cp1252")

    rows = ["    {%s,\n     {%s}}" % (c(e["en"]), ", ".join(c(e[l]) for l in LANGUAGES)) for e in sorted((e for _, _, e in entries), key=key)]
    return ("/* port/3ds/naval/words.txt, made by tools/naval/words.py */\n"
            "typedef struct NavalWord { const char *english, *other[3]; } NavalWord;\n"
            "const NavalWord naval_words[] = {\n%s\n};\nconst int naval_words_count = %d;\n" % (",\n".join(rows), len(rows)))


if __name__ == "__main__":
    if "--list" in sys.argv:
        for english, where in spoken().items():
            print("%-24s %s" % (where, english))
        sys.exit()
    wrong = problems(read())
    print("\n".join(wrong) if wrong else "%d texts in %d languages, all in their place" % (len(read()), 1 + len(LANGUAGES)))
    sys.exit(bool(wrong))
