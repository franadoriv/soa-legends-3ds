"""The harbour of the naval battles (docs/naval-battles.md, "The harbour") that goes into a build: cia.py and run.py.

Given with --server HOST[:PORT]; else the first line of port/3ds/naval/server.txt that is not a comment; else none, and
the game shows its harbour room closed."""
import re
import sys
from pathlib import Path

DEFAULT = Path(__file__).resolve().parents[2] / "port" / "3ds" / "naval" / "server.txt"
HELP = "the harbour of the naval battles, HOST[:PORT]; \"none\" for no harbour (default: port/3ds/naval/server.txt's)"
RIGHT = re.compile(r"^(?:(?:https?|wss?)://)?([A-Za-z0-9](?:[A-Za-z0-9.-]*[A-Za-z0-9])?)(?::([0-9]{1,5}))?/?$")


def add_argument(parser):
    parser.add_argument("--server", metavar="HOST[:PORT]", help=HELP)


def settings(given):
    """The program's setting for the harbour given on the command line (None: not given), and a word on it."""
    if given is None:
        lines = [line.strip() for line in DEFAULT.read_text(encoding="utf-8").splitlines()]
        given = next((line for line in lines if line and not line.startswith("#")), "none")
    given = given.strip()
    if given.lower() in ("", "none"):
        print("Naval Battles: no harbour in this build: its room is closed, the other ways are open (--server)")
        return {}
    right = RIGHT.match(given)
    if not right or len(given) > 100 or right.group(2) and not 0 < int(right.group(2)) < 65536:
        sys.exit("--server: %s is not an address: HOST or HOST:PORT, such as 203.0.113.7:7465 or "
                 "soal-harbour.NAME.workers.dev" % given)
    if right.group(1).lower() == "localhost" or right.group(1).startswith("127."):
        sys.exit("--server: %s is each console itself: give this computer's address on the network" % given)
    print("Naval Battles: the harbour room meets at %s" % given)
    return {"SOAL_NAVAL_RELAY": given}
