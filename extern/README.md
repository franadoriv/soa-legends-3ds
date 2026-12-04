# Borrowed library source

Skies of Arcadia Legends links Nintendo's Dolphin SDK (Sep 5 2002 build, `0x2301`), the Metrowerks
runtime and MSL C library, MetroTRK, and Factor 5's MusyX 2.0.0 sound system. Other projects have
already decompiled and matched that code, so it is reused here instead of being decompiled again.

The SDK, runtime, MusyX and Ninja trees were imported on 2026-11-06 from
[vetusmagnus/Skies-of-Arcadia-Legends_Decomp](https://github.com/vetusmagnus/Skies-of-Arcadia-Legends_Decomp)
(CC0-1.0, commit `8604dec`), which adapted it to this DOL. `tools/import_libs.py` repeats the import.
What was checked here, and what was changed, is in [docs/sdk.md](../docs/sdk.md).

`lua/` is separate: unmodified Lua 5.2.4 source from Lua.org under the MIT license. Its
[README](lua/README.md) records the archive hash and license notice. It is for authored scripts and is not
linked into the retail matching build.

## Sources and licenses

`musyx/` comes from [AxioDL/musyx](https://github.com/AxioDL/musyx) (MIT, see `musyx/LICENSE`, commit
`ec4697520f70bf1a5f361413c1b3d4292ecf7b90`). The rest came through
[mitsevox/tw2004](https://github.com/mitsevox/tw2004) (CC0-1.0, commit
`e90a46609ba8ec4d2e656aa1dc4d6c858d246ca3`), which links the same SDK build:

| Directory | Upstream | License |
|---|---|---|
| `sdk/` | [PrimeDecomp/prime](https://github.com/PrimeDecomp/prime) | CC0-1.0 |
| `ffcc/` | [zcanann/FFCC-Decomp](https://github.com/zcanann/FFCC-Decomp) | CC0-1.0 |
| `trk/` | [projectPiki/pikmin2](https://github.com/projectPiki/pikmin2) (MetroTRK) | CC0-1.0 |
| `tww/` | [zeldaret/tww](https://github.com/zeldaret/tww) | CC0-1.0 |

`ninja/` is different in kind: it is vetusmagnus's own decompilation of library B, which it identifies as Sega's
Ninja graphics library (CC0-1.0, commit `6330adb`, imported on 2026-11-10 with `tools/import_libs.py --ninja`).
About two thirds of the library's functions match there; see `ninja/README.md` and
[docs/sdk.md](../docs/sdk.md) for what links from C here.

These licenses are as the importing projects state them; each tree's `README.md` or `CREDITS.md` gives
its upstream commit. Only files some object used in the build are kept (`tools/import_libs.py --prune`).

`include/` holds small glue headers these trees expect: `types.h`, `asm_types.h` and `GameVersions.h`
from tw2004 (CC0-1.0), and `compat/dolphin/base/PPCArch.h` from vetusmagnus (CC0-1.0). They are separate
from the repository's `include/` so library flags never see the game's headers.

## No binaries

DSP microcode is not kept in source. `sdk/dolphin/card/CARDUnlock.c` and `sdk/dolphin/os/OSAudioSystem.c`
include `sdk/CardData.inc` and `sdk/DSPInitCode.inc`, which dtk writes under `build/GEAE8P/include/` from
your own DOL (`extract` in `config/GEAE8P/config.yml`). MusyX's DSP image (`dspSlave`) stays in generated
assembly: `dsp_import.c` was never vendored.

## Local modifications

Made here, on top of vetusmagnus's tree:

- `sdk/dolphin/card/CARDUnlock.c`, `sdk/dolphin/os/OSAudioSystem.c`: the two microcode arrays, see above.

Keep this list current when editing a file under `extern/`.

Made by vetusmagnus, from its `extern/README.md`. Everything else is byte-identical to tw2004 (or, for
`musyx/`, to AxioDL/musyx):

- `tww/include/dolphin/dvd/dvd.h`: `DVDCancelAsync` is non-static, because Skies' game code calls it.
- `sdk/dolphin/gx/GXFifo.c`, `sdk/include/dolphin/gx/GXFifo.h`: added `GXGetOverflowCount` after
  `GXGetGPFifo`. Skies' revision of the file has it (`0x8024CC34`), and game code calls it.
- `sdk/runtime/FILE_POS.c`, `ffcc/src/MSL_C/PPCEABI/bare/H/direct_io.c`: removed the
  `__begin/__end_critical_region` calls from `ftell`, `fseek` and `fwrite`.
- `ffcc/src/MSL_C/PPCEABI/bare/H/file_io.c`: `#pragma auto_inline off` around `fflush`.
- Reworked from the original asm to match Skies' SDK build: `sdk/dolphin/ai.c`, `ar/ar.c`, `ar/arq.c`,
  `vi.c`, `dvd/dvd.c`, `dvd/dvdfs.c`, `card/CARDMount.c`, `exi/EXIBios.c`, `gx/GXMisc.c`, `GXFrameBuf.c`,
  `GXLight.c`, `GXTexture.c`, `GXBump.c`, `mtx/vec.c`, `mtx/mtxvec.c`, and under `sdk/runtime/`:
  `sys_alloc.c`, `s_ceil.c`, `strtoul.c`, `string.c`, `printf.c`, `uart_console_io.c`, `mathf.c`.
  `libc/errno.h` has the full errno list.
- `trk/MetroTRK/mainloop.c`, `nubevent.c`, `msghndlr.c`, `notify.c`, `targimpl.c`, `dolphin_trk.c`,
  `main_TRK.c`: rewritten for Skies' older MetroTRK (v0.10). `dolphin_trk.c` exports `lc_base`.
- Each tree's `README.md` or `CREDITS.md` lists further changes made upstream of vetusmagnus.

Build settings that differ from tw2004's are in the generated block of `configure.py`: the SDK is
compiled with `-DCARD_PATCH_2003=0`, because Skies' memory card library predates that patch.
