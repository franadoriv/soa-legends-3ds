# Skies of Arcadia Legends for the New Nintendo 3DS

A native port of *Skies of Arcadia Legends* (GameCube, USA, `GEAE8P`) to the New Nintendo 3DS, built from
decompiled C source: no emulator. The aim is the whole game, playable, at 30 frames a second, with what the 3DS adds:
stereoscopic 3D, a second screen, and ship battles between two people.

<p align="center">
  <img src="docs/intro-3d.gif" width="400" alt="The opening's title on the console, where the port's 3D comes in under the logo">
  <img src="docs/title-menu.png" width="400" alt="The title menu: New Game, Continue and the new Naval Battles"><br>
  <sub>Actual title menu scene. Every picture on this page was taken from a New 3DS.</sub>
</p>

**No game content is included**, but for the pictures on this page. You need your own copy of the game. The build
reads the executable and the game's files from your disc image, on your own computer.

## What is in it
- **The game, native**: its graphics, sound, buttons and saves, on the whole width of the top screen (the 3D scenes
  are seen wider, nothing is stretched), with letters redrawn for the 3DS's screen so that the text reads sharp.
- **Naval Battles, new in 0.9.0**: a third option in the title menu. Two captains, two consoles, one sky: prepare a
  ship of the story, plan each turn in secret on the bottom screen, and watch both plans collide above. Over the
  internet, from console to console, or alone against the harbour's captain. [See it below](#naval-battles).
- **First person, new in 0.9.1**: press Y on foot to see through the party's eyes, and walk like that. The Circle Pad
  walks, the C stick looks, A talks, opens and climbs. Y again goes back.
- **Stereoscopic 3D**, with the 3D slider.
- **A useful bottom screen**: the minimap in towns and dungeons, a live world map in flight with a compass and a
  magnifier to drag with the stylus.
- **Five languages of text**: American and European English, French, German and Spanish (the last four from your
  European disc).
- **The Captain's Quarters**, a menu of the port's own (L, R and START together): the language, the resolution
  (400x240, or 800x240 without 3D), the letters, the picture's width, the bottom maps, a frame counter, and how often
  random battles come, from never to three times as often, apart for dungeons and the sky.
- **Cheats**, on a second page of that menu and all off until you choose them: endless health and magic, full spirit,
  9999 damage, battle rewards up to 10x, and gold, levels, spells, items and equipment given at once.

## Getting started
You need:
- a New Nintendo 3DS (the New 3DS XL and New 2DS XL are the same machine; tested on a New 3DS) with custom
  firmware (Luma3DS) and FBI, and `sdmc:/3ds/dspfirm.cdc` on its SD card for sound (DSP1 writes it);
- an image of your own disc of the game for the USA (`GEAE8P`), in any of the usual formats: ISO, GCM, RVZ, CISO,
  WIA...;
- Docker: Docker Desktop on Windows and macOS, Docker or Podman on Linux. Docker Desktop is free for personal use:
  when it asks you to sign in, you can go on without an account (and skip its survey). On Windows it may install
  WSL 2 and ask for a restart. Start it before the command. It needs the processor's hardware virtualization: if it
  says that virtualization is disabled in firmware, turn on "Intel Virtualization Technology" (VT-x) or "SVM Mode"
  (AMD-V) in the computer's UEFI or BIOS settings (on Windows: Settings, System, Recovery, Advanced startup, then
  Troubleshoot, Advanced options, UEFI Firmware Settings) and start again; Task Manager's CPU page then says
  "Virtualization: Enabled".

Then:
1. Get this repository (`git clone https://github.com/franadoriv/soa-legends-3ds`, or Code, Download ZIP on GitHub)
   and open a terminal in its folder: the one that holds `make-cia.cmd` and `README.md`. A ZIP often unpacks into a
   folder inside a folder (`soa-legends-3ds-main\soa-legends-3ds-main`): take the inner one. On Windows, right-click
   an empty spot in that folder and choose "Open in Terminal".
2. Build the program and its data from your disc image with one command.
   ```
   .\make-cia.cmd "D:\Games\Skies of Arcadia Legends (USA).rvz"    (Windows: PowerShell or cmd)
   sh make-cia.sh ~/games/skies-of-arcadia-legends.rvz            (Linux and macOS)
   ```
   Look in `build/cia/` for `soal-data.cia` (about 1.4 GB) and `soal.cia` (about 9 MB). The first run also downloads
   the build tools and compiles the whole program. If PowerShell says that the term `.\make-cia.cmd` is not
   recognized, the terminal is in another folder, or your copy is older than the command: get the latest (`git pull`,
   or the ZIP again).
3. **First installation**, including the switch from an older all-in-one release. Copy both files to the SD card (for
   example, into `cias/`). In FBI, open the SD card and choose "Install CIA" for `soal-data.cia`, then for `soal.cia`.
   The data is add-on content with no separate HOME Menu icon. Allow about 2.9 GB of free space for the files and the
   installation together. You can delete the CIA files from the SD card afterwards. If FBI says "out of resources",
   the SD card is full: delete the old Skies of Arcadia Legends title (your saves stay: they are in
   `sdmc:/3ds/soal/play.raw`) or other files first. FBI's Remote Install needs no copy on the SD card.
4. Start *Skies of Arcadia Legends 3D* from the HOME Menu. Saves go to `sdmc:/3ds/soal/play.raw`; the 3D slider turns
   stereo on; L, R and START together open the port's own menu, the Captain's Quarters.

**French, German and Spanish**. If you also own the European disc (`GEAP8P`, English, French, German and Spanish),
give its image after the American one:
```
.\make-cia.cmd "D:\Games\Skies of Arcadia Legends (USA).rvz" "D:\Games\Skies of Arcadia Legends (Europe).rvz"
sh make-cia.sh ~/games/skies-usa.rvz ~/games/skies-europe.rvz
```
`build/cia/` then also holds `soal-lang.cia` (about 120 MB): install it once, like `soal-data.cia` (it too has no
HOME Menu icon). The game takes its language from the console's (French, German or Spanish; any other gives the
American English); in the port's menu, Language picks another one (the European English too), kept for later starts,
and X restarts the game in it. The European disc gives the dialogues, the menus, the items and the pictures with text;
the game itself stays the American one. Like the data, install it again only when a release says so (an older one
is left alone: the menu's Language then says "American (old pack)").

**Naval battles over the internet**. Nothing to set up: the command above gives the game the project's public harbour,
where two captains meet with a code. To use another one, add `--server` and its address; [Your own
harbour](#your-own-harbour) says how to open one, free. `--server none` leaves the harbour room closed.

**Updating the game**. Get the new release and run the same command. Install **only `soal.cia`** over the
existing game. Keep `build/cia/soal-data.cia` on your computer to skip rebuilding it. If the game reports
missing or out-of-date data, install `soal-data.cia` built with that release and start the game again.
You can still append `--single` to the command to make one self-contained `soal.cia` (about 1.4 GB).

The command builds an image of the tools (`tools/docker/Dockerfile`: Ubuntu with clang 18 and devkitARM, about 2 GB)
and runs `tools/3ds/make_cia.sh` in it, which checks your image (another release or a different executable is refused
with a message), extracts the disc, splits its executable, builds the program and packs the install files. The work is
kept in a Docker volume of its own, `soal-3ds-work` (1.6 GB), so a later run, after a `git pull`, makes again only
what changed; `docker volume rm soal-3ds-work` frees it. On a Mac with Apple silicon the tools run as x86-64 under
emulation, more slowly. Neither the tools' image nor the repository holds any part of the game: the title is made from
your disc on your computer.

## Status
Work in progress, played on New 3DS consoles. Players' reports have come from as far as the deserts of Nasr, and each
release says what they helped to fix. It has not yet been followed from its start to its end: when you meet something
wrong, please open an issue with `sdmc:/3ds/soal/log.txt`.

Speed on a New 3DS, in retraces a second (the display's 60 is the game's full 30 frames a second):

| Scene | Retraces a second |
|---|---|
| title, first battle, flight over the sky map | 60 |
| the ship's first rooms | 59 to 60 |
| the opening's story scenes | 59 |
| the attract demo's busiest scene | 57 |
| naval battles | 46 to 60, by the size of the ships |

Known gaps: effects that copy the frame's depth or intensity into a texture get a constant one; fog is made per
vertex, not per pixel. The faster ways that give these speeds can each be turned off for a comparison with the slower
way, closer to the GameCube's (`--set NAME=0`; `tools/3ds/README.md` lists them).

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
- **What costs the most is being rebuilt natively**, behind settings, with the pictures checked against
  the faithful way:
  - Ninja's models are walked by host code, kept as meshes in the GPU's memory and drawn there, and their
    batches off the screen are left out;
  - the sound processor's mixer and MusyX's reverb are host code;
  - the work is spread over the New 3DS's cores: the game on the first, sound on part of the second,
    drawing on the third.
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
| `port/3ds/` | the 3DS back end: system, GPU, sound, the vertex shader, the remote control server, the port's own pictures |
| `tools/build/` | the build: `build_arm.py` (the 3DS program), `build.py`, `becc.py`, `clang_arm.py` |
| `tools/3ds/` | putting the disc on the console, running and driving it: `run.py`, `remote.py`; the installable title: `cia.py` |
| `make-cia.cmd`, `make-cia.sh`, `tools/docker/` | your disc image to the installable title, in one command |
| `harbour.cmd`, `harbour.sh`, `tools/naval/` | the server of the naval battles' harbour room, and the tests of their rules and link |
| `tools/profile/` | instruction counts of the same program under QEMU, to find what costs |

## Building by hand
For working on the port. Requirements:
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

## Running from the PC
For development the program runs as a 3dsx, started over the network. The console needs the Homebrew
Launcher, ftpd (once, to copy the disc files) and the network.
```
python tools/3ds/run.py - --ftp CONSOLE_IP:5000 --all   # once: the disc's files to the SD card
python tools/3ds/run.py CONSOLE_IP --live               # pack the program and start it with 3dslink
python tools/3ds/remote.py CONSOLE_IP status            # then, from the PC: status, shot, press, log, send
```
`tools/3ds/README.md` has the details: settings, the remote control commands, restarting into a new
build over the network, and the CIA's options.

## Naval Battles
<p align="center">
  <img src="docs/naval-harpoon.gif" width="600" alt="The Little Jack fires its Harpoon Cannon in a naval battle"><br>
  <sub>The Little Jack keeps its Harpoon Cannon for a phase whose wind allows it.</sub>
</p>

The story's ship battles were always the best table game nobody could play with a friend. Now they can: **two
captains, one ship each, at most twelve turns, five to ten minutes.**

<img align="right" src="docs/naval-turn.gif" width="318" alt="Both screens: a room, its code of moon stones, the dock, a turn's orders and the first shots">

- **Plan in secret, watch it together.** A turn has four phases. Both captains fill them at the same time on the
  bottom screen: cannons, batteries that go on firing, torpedoes that hit phases later, spells, things of the locker,
  one thing each of the crew can do once. Then both see the same turn happen, each from the deck of their own ship.
- **Read the winds.** Each phase says how well each of you will hit and be hit. Fire into a good one, guard in a bad
  one, or do the opposite because your friend knows it too.
- **22 ships of the story, 117 pieces to put on them.** Every ship is balanced for a fair duel and keeps its
  character. Six have a great cannon with its own scene, and only they can fire it.
- **No spoilers.** A ship is yours once you have sailed it or beaten it in your own saved game, which is only read.
  One you have not met is a black shape with no name. Without a saved game you sail as a guest, with five ships of the
  first hours.
- **Your name is your console's user name**, and your friend hears from you in eight set phrases, each read in their
  own language.
- **The harbour captain**, calm, able or fierce, is there to practise against without a network.

<br clear="right">

### Ways to meet
| | What you tell your friend | What it needs |
|---|---|---|
| **Harbour room** | a code of six moon stones | nothing: the public harbour is in every build. Works behind any router |
| **Direct course** | twelve letters and digits | nothing. From console to console; works in about 7 or 8 of 10 homes |
| **Side by side** | nothing: each console lists the captains near | both on the same Wi-Fi network |
| **Practice** | | nothing |

Both games must be of the same version, and for a harbour room both must use the same harbour.

### The public harbour
A harbour is a small server that passes the orders from one console to the other. It sees both captains' names, orders and
internet addresses as they pass, which are not encrypted, and it keeps none of them.

The project has one, open to everybody, at `soal-harbour.soa-legends-3ds.workers.dev`, and every build uses it unless
told otherwise. It runs on a free plan with room for some thousands of matches a day; when a day's share is used up it
closes until midnight (UTC), and the other ways to meet stay open.

### Your own harbour
You do not need one to play. For a harbour that only you and your friends use there are two ways, both free.

**On your computer**, open while you play:
```
.\harbour.cmd        (Windows)
sh harbour.sh        (Linux and macOS)
```
It needs Python 3.8 or later, or else Docker, and says which address to give the games:
```
  two consoles on this network:  192.168.1.20:7465
  over the internet:             203.0.113.7:7465
      once your router forwards TCP port 7465 to 192.168.1.20
```
When Windows asks, let it take connections. Forwarding a port is done on your router's own page, under a name such as
"port forwarding" or "virtual server". Some providers share one address among many homes, and then no port can be
opened: use the other way.

**On Cloudflare**, always open, with no computer of yours running and nothing to look after:
```
.\harbour.cmd --cloud        (Windows)
sh harbour.sh --cloud        (Linux and macOS)
```
It needs [Node.js](https://nodejs.org) and an account of your own at Cloudflare, whose free plan is enough: it has
room for some thousands of matches a day, and past that it closes until midnight (UTC) instead of charging. Your
browser opens to sign in, and at the end you get an address such as `soal-harbour.NAME.workers.dev`.

**Then tell the games.** Both captains build with the harbour's address, and install only `soal.cia`:
```
.\make-cia.cmd "D:\Games\Skies of Arcadia Legends (USA).rvz" --server soal-harbour.NAME.workers.dev
sh make-cia.sh ~/games/skies-usa.rvz --server 203.0.113.7:7465
```
Without building again, the same can be written on the SD card, as a line of its own in `sdmc:/3ds/soal/choices.txt`
(make the file if it is not there), with the game closed:
```
SOAL_NAVAL_RELAY=soal-harbour.NAME.workers.dev
```
A game built without `--server` takes the address in `port/3ds/naval/server.txt`, the public harbour's. One built with
`--server none` shows the harbour room closed, and the other ways stay open.

How the battles work, their rules and what has been checked: [docs/naval-battles.md](docs/naval-battles.md).

## Credits
The decompilation this port is built from, and the libraries' sources, are described in `extern/README.md`. Comments
and notes that cite `docs/port.md`, `docs/ninja.md`, `docs/engine.md`, `docs/recon.md`, `docs/sdk.md` or
`docs/phase4.md` refer to that decompilation's documents, which are not part of this repository; `docs/` here holds
only this port's own. *Skies of Arcadia Legends* is © SEGA. This project is not affiliated with SEGA or Nintendo.
