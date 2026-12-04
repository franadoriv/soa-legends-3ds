# Ninja (library B)

A decompilation of the graphics library at `0x80286EE8-0x802AC75C` of Skies of Arcadia Legends (GEAE8P), which
its authors identify as the GameCube form of Sega's Ninja library. It is their reconstruction from the DOL, not
Sega's source.

- Origin: [vetusmagnus/Skies-of-Arcadia-Legends_Decomp](https://github.com/vetusmagnus/Skies-of-Arcadia-Legends_Decomp),
  `src/ninja/` and `include/ninja*.h`, commit `6330adb81366154bebbded119a944e7b0c05e93b` (2026-11-06).
- License: CC0-1.0, as that repository states.
- Imported on 2026-11-10 with `python tools/import_libs.py <checkout> --ninja`, which also takes the units'
  split ranges and symbol names.
- `src/ninja/osreport.c` is not Ninja: it is the game's own `OSReport`, which sits right after the library.

## Local additions

The imported files are unchanged apart from line endings and one kind of line: the last lines of a unit may
include files from `src/ninja/added/`. Those hold functions the imported source has no C for, written in this
repository (2026-11-10, 60 functions; each that differs has a `NON_MATCHING` marker and, where it applies, an
`ORIGINAL_BUG` marker; see [docs/phase4.md](../../docs/phase4.md)). The nine routines that are `asm` in the
imported source have C twins for the PC build only, in `port/guest/ninja_asm.c`. The import tool keeps `added/` and the
include lines when it runs again. The include path is spelled `"../src/ninja/added/NAME.inc"`, which the
original compiler finds through `-i extern/ninja/include`.

What was checked here, and how this build differs from theirs (stock compiler, objects linked from C), is in
[docs/sdk.md](../../docs/sdk.md).
