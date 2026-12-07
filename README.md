# Skies of Arcadia Legends for the New Nintendo 3DS

A native port of *Skies of Arcadia Legends* (GameCube, USA, `GEAE8P`) to the New Nintendo 3DS, built from
decompiled C source. The aim is the whole game, playable, at 30 frames a second. The code is free to change
wherever that aim needs it: it was written for the GameCube and is being reworked for the 3DS.

**No game content is included.** You need your own copy of the game. The build reads the executable and
the game's files from your disc image, and the console reads them from its SD card.

## Status
Work in progress. The game boots on a New 3DS and draws on its GPU, with sound and buttons. In the attract
demo's 3D scenes it runs at about 20 retraces a second, about 10 game frames a second. The title and 2D
screens are faster. It has not been played through.

## How it works
- **The game** (`src/`, `include/`) and the **libraries it was built with** (`extern/`: Nintendo's SDK,
  Sega's Ninja graphics library, MusyX sound, the runtime) are C, compiled for the 3DS's ARM11.
- **The console's memory is kept as the game expects it**, big-endian at the GameCube's layout, placed
  where a 3DS process can map it. The compiler wrapper `tools/build/becc.py` swaps every load and store.
- **The GameCube's hardware is provided by the port** (`port/host/`):
  - the graphics pipe (GX's FIFO, display lists, textures);
  - the sound DSP;
  - the disc, the memory card and the controller.
- **The 3DS back end** (`port/3ds/`) draws on the PICA200 with citro3d. GX's TEV stages become PICA
  combiner stages, and the vertex shader (`pica.v.pica`) does the transform and lighting. Sound goes out
  through `ndsp`. It also runs a remote control server for development.
- **The original executable supplies the data.** The game's data and the addresses of its functions come
  from your `main.dol`, loaded at run time. The build needs the decompilation's split of that executable,
  made by decomp-toolkit (`configure.py`, `ninja`), only to know where everything is.

## Layout
| Path | What |
|---|---|
| `src/`, `include/` | the game's code, by subsystem (`src/game/battle`, `field`, `model`, ...) |
| `extern/` | the libraries: SDK, Ninja, MusyX, runtime and others; `extern/README.md` |
| `config/GEAE8P/` | the executable's symbols and splits, for the decomp-toolkit split |
| `port/host/` | the GameCube hardware and OS as the game uses it: graphics pipe, sound, disc, card, pad |
| `port/guest/` | replacements for hand-written PowerPC routines |
| `port/include/` | headers shared by the game and the port |
| `port/3ds/` | the 3DS back end: system, GPU, sound, the vertex shader, the remote control server |
| `tools/build/` | the build: `build_arm.py` (the 3DS program), `build.py`, `becc.py`, `clang_arm.py` |
| `tools/3ds/` | putting the disc on the console, running and driving it: `run.py`, `remote.py` |
| `tools/profile/` | instruction counts of the same program under QEMU, to find what costs |

## Building
Requirements:
- Windows with WSL (Ubuntu 24.04) or Linux, and Python 3.
- clang 18, lld 18 and llvm 18 in WSL or Linux.
- devkitARM with libctru and citro3d; `tools/3ds/README.md` says how to unpack it from devkitPro's
  container image.

Steps:
1. Put your disc image in `orig/GEAE8P/` (see `orig/README.md`).
2. Run `python configure.py`, then `ninja`. This downloads decomp-toolkit and the compilers it uses,
   splits your executable and builds the decompilation once.
3. Extract the disc's files once:
   `tools/bin/nodtool-windows-x86_64.exe extract <image> build/disc-extract` on Windows, or the Linux
   `nodtool` likewise.
4. In WSL, run `python3 tools/build/build_arm.py --3ds`. This builds the 3DS program into
   `build/arm-probe/3ds/`.

## Running on a New 3DS
The console needs the Homebrew Launcher, ftpd (once, to copy the disc files) and the network.
```
python tools/3ds/run.py - --ftp CONSOLE_IP:5000 --all   # once: the disc's files to the SD card
python tools/3ds/run.py CONSOLE_IP --live               # pack the program and start it with 3dslink
python tools/3ds/remote.py CONSOLE_IP status            # then, from the PC: status, shot, press, log, send
```
`tools/3ds/README.md` has the details: settings, the remote control commands, and restarting into a new
build over the network.

## Credits
The decompilation this port is built from, and the libraries' sources, are described in
`extern/README.md`. Comments and notes that cite `docs/port.md`, `docs/ninja.md`, `docs/engine.md`,
`docs/recon.md`, `docs/sdk.md` or `docs/phase4.md` refer to that decompilation's documents, which are not
part of this repository; `docs/` here holds only this port's own. *Skies of Arcadia Legends* is © SEGA. This project is not affiliated with SEGA or
Nintendo.
