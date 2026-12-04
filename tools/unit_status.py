"""Source-owned game unit status shared by configure and the phase 4 checker."""

import re
from pathlib import Path

MATCHING_MARKER = "/* UNIT_STATUS: Matching */"
NON_MATCHING_RE = re.compile(
    r"/\*\s*NON_MATCHING:\s*([A-Za-z_]\w*)\s*-\s*([^*]+?)\s*\*/"
)


def game_units(splits: Path) -> list[str]:
    """Read explicit game declarations, independent of dtk's generated config."""
    return re.findall(r"^(game/[A-Za-z0-9_/]+\.c):\s*$", splits.read_text(), re.M)


def is_matching(source: Path) -> bool:
    return source.is_file() and MATCHING_MARKER in source.read_text(encoding="utf-8").splitlines()


def non_matching_reasons(source: str) -> dict[str, str]:
    return {name: reason.strip() for name, reason in NON_MATCHING_RE.findall(source) if reason.strip()}
