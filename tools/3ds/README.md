# The port on a New 3DS

Runs the PC port's own program on a New 3DS: headless through compare.sh's scripted new game, reporting
how long every retrace took, or live, drawn by the console's GPU, with sound and buttons, and driven from
the PC with `remote.py`. Results and limits: docs/port.md, "The port itself on a
New 3DS".

## Needs
- What `../README.md` needs (WSL, clang-18, lld-18, llvm-18), the extracted disc in
  `build/disc-extract/`, and one run of `bash tools/profile/compare.sh` (its disc trace,
  `build/arm-probe/runs/x86/dvd.txt`, says which files go on the console; `cpi.py` reads its counts).
- devkitARM, unpacked from devkitPro's container (the image `cpi/build_3ds.py` pins) into WSL's
  `~/devkitpro-20260610` (`DEVKITPRO_DIR` for another folder). From Windows, in the repository:
  ```
  docker run --rm --mount "type=bind,source=$PWD\build\arm-probe\3ds,target=/out" --entrypoint /bin/sh devkitpro/devkitarm@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5 -c "tar czf /out/devkitpro.tgz -C /opt devkitpro"
  ```
  then in WSL: `mkdir -p ~/devkitpro-20260610 && tar xzf build/arm-probe/3ds/devkitpro.tgz -C ~/devkitpro-20260610 --strip-components=1`.
- A New 3DS with the Homebrew Launcher waiting for 3dslink (Y), on the same network.

## Run
```
python3 tools/build/build_arm.py --3ds                    # WSL: build/arm-probe/3ds/soal
python tools/3ds/run.py - --ftp CONSOLE_IP:5000   # once, with ftpd open on the console
python tools/3ds/run.py CONSOLE_IP [--frames N] [--trace dvd,rand]   # pack, send, wait, read the report
python tools/3ds/cpi.py                           # cycles per instruction by window
```
`--ftp` puts the user's DOL and the disc files of compare.sh's run (31.7 MB) in `sdmc:/3ds/soal/disc`
through the console's FTP server (ftpd), skipping files already there with their size; the 3dsx then holds
only the program and its settings. `--disc romfs` packs the files into the 3dsx instead (sent every time;
it stays in the ignored `build/` and on the user's SD card, where 3dslink saves it). `run.py --no-send`
reads the report of a run already sent: the program serves it on TCP port 5000 until START is pressed.

The files of the disc's large folders (more than 128 entries: battle, bchara, beff, field, sound) go into
`sdmc:/3ds/soal/disc/files-split/FOLDER/NN/` (NN one of 64 buckets, from a hash of the name: `sys_3ds.c`
`port_3ds_split_bucket`, `run.py` split_bucket). The console's file service reads a folder from its start up to the file
at every open, about 0.18 ms an entry: up to 340 ms an open in a folder of 1,900 files, a few ms in a bucket.
A disc put there the flat way before is moved into that layout on the console by one start with
`--set SOAL_DISC_SPLIT=1` (`remote.py send`; the moves come before the game, the log follows them; 30
minutes for the whole disc on 2026-12-06, then send again with `SOAL_DISC_SPLIT=0`); `-1` moves the files back. The
program reads either layout, and both at once after a move stopped half way. The program's log is `sdmc:/3ds/soal/log.txt`, its memory card `sdmc:/3ds/soal/card.raw`: every run starts
from a copy of the empty card the PC's runs use (`build/arm-probe/empty.raw`, in the RomFS), because a card
the port formats itself reads the clock once more and the first room's random numbers come out otherwise.
`--trace` sets `SOAL_TRACE` (default `dvd`; `rand` logs the state of `rand`, to compare with the PC's).

## Play on the console
```
python tools/3ds/run.py - --ftp CONSOLE_IP:5000 --all   # once: the whole disc (1.4 GB)
python tools/3ds/run.py CONSOLE_IP --live [--set NAME=VALUE]
```
`--live` runs no script: the picture is drawn on the top screen by the GPU (`gfx_pica.c`, citro3d), the
sound goes through the DSP (`live_3ds.c`; it needs `sdmc:/3ds/dspfirm.cdc`), the console's buttons are the
controller's, and the retraces keep the console's pace when the game keeps up. Its card is
`sdmc:/3ds/soal/play.raw`, kept between runs. SELECT and START together end the run. `--set` adds a
setting to the RomFS's: `SOAL_PICA_TEX=0` draws without textures, `SOAL_PICA_CULL=0` culls nothing and
`-1` the other side, `SOAL_PICA_FLIP` turns the picture (1 upside down, 2 mirrored), `SOAL_PICA_TEXFLIP`
the textures' rows (1) or columns (2), `SOAL_PICA_TRANSFORM=0` transforms and lights every vertex on the CPU
(by default the GPU's vertex shader does it where it can, "How" below). `SOAL_PICA_SPLIT` sets the number
of command-list bytes between submissions (32768 by default, 0 submits at the end of the frame).
`SOAL_PICA_GROUPS` and `SOAL_PICA_FASTDRAW` are on by default. Set them to zero to rebuild the whole
state or use the generic vertex path, respectively. `SOAL_NINJA_STRIPS=0` has the game's code write the
models' triangle strips to the pipe store by store, as it does on the PC, instead of host code writing
each strip whole straight into the drawing thread's ring (on by default).
`SOAL_NINJA_JOIN` draws the pieces the screen breaks into before a battle a few hundred at a time instead of
one by one, across the whole picture.
`SOAL_FIXED_STRIPS` writes the two-point lighting drawer's fixed-normal strips whole and skips the
hardware flush strip between them. `SOAL_SKY_CULL` tests static scenery on the sky map before recording
a queued pass, so trees entirely outside the view need no display list. `SOAL_SKY_SCRATCH` leaves the
two-point drawer's temporary vertex transforms to the last of its repeated passes on that map. These
three settings default to 1 on the 3DS and 0 on the PC. Set any one to 0 to use its original path.
`SOAL_PICA_LIT_STRIPS` (3DS only, default 1) decodes short fixed-normal strips with a single UV
generator directly when the CPU lights them. It reuses the packed vertices of neighbouring triangles
and keeps their order in the vertex buffer. Set it to 0 for the generic decoder and triangle path.
`SOAL_PICA_HEAPFLUSH=1` flushes the whole linear heap at the end of the frame (default 0, forced to 1
when splitting is off). `SOAL_STEREO=1` (default 0; needs `SOAL_PICA_HALF`, on by default) draws the top screen in
stereoscopic 3D while the 3D slider is up: each draw twice, once for each eye (400x240 each), the eye's
picture moved by k (1 - D / w), 2D and clears on the screen's plane; with the slider down, one picture as
without it. `SOAL_STEREO_PIXELS` (default 6) is each eye's shift for what is far away at full slider, in
the screen's pixels; `SOAL_STEREO_DEPTH` (default 40, the game's view-space units: the characters of a
close shot) the depth that stays on the screen's plane; `SOAL_STEREO_OUT` (default 100) how far anything
nearer comes out of the screen, in hundredths of that shift; `SOAL_STEREO_SLIDER` (a testing aid, in
hundredths) the slider's place whatever the slider says. `SOAL_PICA_MIPS=0` (default 1) uploads only
the first level of each texture: by default a texture the game samples with mipmaps gets its smaller levels
too (down to 8x8, as many as the game's largest level of detail names), and the GPU filters between them
with the game's filter, bias and levels of detail. While the ship flies on the sky map (not in its battles) and in the ship battles the GPU stores
distant depths near zero to keep the islands' translucent layers from flickering against the rock, and the clouds at
the horizon from vanishing in some frames. `SOAL_PICA_SKY_DEPTH=0`
(default 1) restores the old depth mapping for comparison. This works with either bottom screen setting.
`SOAL_PICA_COPIES=0` (default 1) leaves the game's copies of
the frame into textures (the change to a battle) as a constant texture: by default the GPU copies its own frame where
the game asks, and the draws that read that texture read the copy (`SOAL_PICA_COPY_CHECK=1`, a measuring aid, logs what
each copy wrote into its texture). `SOAL_PICA_FOG=0` (default 1) leaves out the game's fog. It is drawn with a ramp texture of the fog's curve on the
third texture unit, its coordinate made per vertex from the depth, and a combiner stage after the game's that mixes in
the fog's colour. When a draw's combiners take all three units, the amount goes in the vertices' alpha instead, and the
draw's triangles are cut where the fog's curve bends (`SOAL_PICA_FOG_CUTS=0`, default 1, leaves them whole: the sky map's
sheets of cloud then end in a line at the horizon); draws whose combiners also read that alpha, or take all six stages,
go without fog. `SOAL_PICA_SETTLE` (default 8, at most 32) is how many writes that do nothing go between a new texture's
registers and the draw that uses it: with 0 the GPU at times loses such a draw (islands blinked for a frame). `SOAL_SOUND_THREAD` (default 1) runs the sound
processor's work (AX's mixing, MusyX's reverb and chorus) on a thread of its own on the second core, in the share of its
time `SOAL_CORE1_SHARE` gives (percent, default 40); `SOAL_SOUND_CORE=2` puts that thread on the New 3DS's third core
instead, below the drawing thread, where it runs while that thread waits for work. `SOAL_AX_CHECK=1` (a testing aid)
mixes each voice's millisecond also the way the mixer did before and logs how many differ. The sound keeps the
speakers' time (`SOAL_SOUND_CLOCK`, default 1): each retrace asks for as many 5 ms blocks as keep `SOAL_SOUND_AHEAD`
milliseconds (default 80) on their way out, whatever the frame rate, and mixed blocks are handed to the game where it
passes often and while it waits for the disc or the drawing thread; `=0` makes a video frame's worth of sound a retrace,
as the GameCube does (the x86 build always does, so its runs repeat exactly). The output goes to the DSP in buffers of
`SOAL_SOUND_FRAMES` frames (default 320, 10 ms); the log counts the times it ran dry and the silence in all
(`SOAL_SOUND_LOG=0` leaves out the line for each). `SOAL_PICA_CMPR_CHECK=1` (a testing aid) converts each CMPR texture
also the general way and logs any difference from the direct conversion. The faster ways below are on
by default, and each `=0` takes the slower way, closer to the GameCube's: `SOAL_PICA_HALF` draws into a 400x240 target,
the console's picture halved as it is drawn (0: twice that, halved by the display transfer); `SOAL_NM_WALK` walks the
poly lists of Ninja's models in host code; `SOAL_NINJA_NATIVE` draws their strips from meshes the port keeps;
`SOAL_NM_PICA` hands the walk's state to the drawing thread without the GX library; `SOAL_NM_TREE` draws the models of
Ninja's other drawer (object trees) from meshes too (it needs the two before it). `SOAL_NM_CULL` (default 1;
with `SOAL_NM_WALK` and `SOAL_NINJA_NATIVE`) leaves out the models' batches the screen shows nothing of: each batch has a
box for each of its bones, and it is not drawn when every box is beyond one same edge of the picture or of the depth
range (the log counts them every 600 retraces). `SOAL_NJ_MOTION=0` (default 1) leaves the motion of a model's nodes
(linear keys) to the game's code instead of host code; `SOAL_NM_CHUNK_MEMO=0` (default 1; with `SOAL_NM_PICA`) has the
walk make each texture and strip material again instead of taking it from what the same inputs gave before. `SOAL_PICTURE_WIDTH` (default 400) is the picture's width on the top
screen, 320 (the console's 4:3, black at the sides) to 400 (all of it): the 3D scene is seen wider at the same scale, as
by a wider camera, not stretched; what the game draws in 2D stays 4:3 in the middle, but flat draws across its whole
width without a picture on them (backgrounds, fades, bars; no texture or textures of at most 16x16) and clears of its
whole width are stretched across, so the logos' white and the fades cover the screen. Flat draws with a picture that
reach the wider picture's edges too (layers larger than the screen: clouds) are shown across it at their scale, and so
are the copies of the frame that scene changes draw across the console's width (the copy holds the wider picture). A
picture of the console's width whose first and last columns are plain (one colour, or colours that change only down the
screen, for 16 of the console's pixels inward; the emblem of the new game's opening) gets bands of those columns out to
the screen's edges; one that goes on a little past the console's width (the spyglass's mask) is drawn whole, its bands
starting from its own edges. A rectangle of the console's width whose picture repeats both ways and shows more than one
repeat across it (a pattern that scrolls over the screen: Bleigock's bile in battle) is stretched across at its scale,
showing more of the pattern. Any other picture shown whole across the console's width is an effect laid over the screen
(the sepia of a memory, fog, fire, rays of light) or a picture that fills it, and is drawn wider, out to the screen's
edges; one that only adds light and does nothing at its edges (a fighter's outline) stays as it is, shown past the 4:3
too. `port/host/gfx_span.c` has these rules. Other flat draws are cut at the 4:3 edges, as on the console (menus park
panels and icons just outside it). `SOAL_SPAN_EXTEND=0` (default 1) leaves layers, copies and plain pictures at 4:3 too,
for comparisons; `SOAL_SPAN_FILL=0` (default 1) only the effects and pictures drawn wider; `SOAL_SPAN_MORE=0` (default 1)
only the repeated patterns and the draws a little wider than the console's.
The log names the first pictures these two rules take.
`SOAL_SPAN_CENSUS=1` (a measuring aid) logs each texture larger than 16x16 that a flat draw of the console's width
reads, once, with its size, format, blend and the draw's extent, and every 600 retraces how many such draws there
were; on the PC `SOAL_SPAN_DUMP=FOLDER` writes those textures' colours and alpha there as PNG files.
On the PC `SOAL_WIDE_VIEW=1` shows the wider picture squeezed into 640 pixels, and `SOAL_SPAN_CUT=1` with it logs what is
still cut at the 4:3 edges. `SOAL_BATTLE=ENEMY@RETRACE` starts a battle against one enemy and `SOAL_BATTLE_ORDERS` gives
the party's moves, so that each move of each fighter can be looked at (`port/host/debug.c`).

L, R and START together open the **Captain's Quarters**, the port's menu (`port/3ds/menu_3ds.c`), a panel over the top
screen's last picture darkened, in the language of the game's text: the game waits while it is open (its retraces
stop, the sound is paused) and goes on where it was when B, or L, R and START again, closes it. Up and down pick an
item, left and right (or A) change it: the top screen's resolution, the letters, the picture's width (by 10 pixels),
the counter of frames a second, the two bottom maps and the random encounters' multipliers; the last item opens the
cheats (below). Past eight items the list scrolls with the selection; a small triangle above or below it says that
more items lie there. That counter (`SOAL_FPS=1` shows it from the start) is the number of frames the top screen
showed in the last second, in its top left corner; the game's full speed is 30.

**Encounters (field)** and **Encounters (sky)** set how often random battles come in dungeons and towns and on the sky
map: 0.0x (none) to 3.0x by quarters, 1.0x the game's own. 2.0x gives battles twice as often for the same walk, 0.5x
half as often: the multiplier scales the walk the game counts, not its chance at each step, which would hardly
show (port/host/debug.c). Battles of the story are not random encounters and always come. The values act at once
and are kept in `sdmc:/3ds/soal/choices.txt`; `SOAL_ENCOUNTERS_FIELD` and `SOAL_ENCOUNTERS_SKY` set them too. Each
random encounter started is logged with the frames moved before it. While the menu is open the game
gets no buttons, and none after until every button is let go; `remote.py press L+R+START` opens it from the PC (presses
from the PC count the retraces the menu waits too). The menu's foot shows the remote server's address.

The resolution is 400x240 (the default) or the top screen's 800x240 mode (`SOAL_WIDE=1` starts in it; not on the Old
2DS, and not with stereo: a frame in that mode has one eye). The console's picture is drawn 1:1 across and halved down,
and the screen's pixels are then half as wide, so the picture keeps its shape: the 2D, the game's letters above all,
come out sharper, for about the GPU work of stereo. Without stereo the target is made again when the mode changes, so
that the 400-pixel mode keeps the VRAM the larger target takes for textures. The letters are the port's own (the
default on the 3DS, `SOAL_FONT=1`; `port/host/font_port.c`) or the game's (`SOAL_FONT=0`). The game draws its ASCII
letters on a grid of 12x24 of the console's pixels, which the 400-pixel mode halves to 6x12: the game's letters, whose
upright strokes are one of the console's pixels wide, come out blurred there. The port's are drawn for that grid,
one pixel to a texel, without filtering, and look the same in the 800-pixel mode (two columns to a texel); the game's
other signs (Japanese brackets, symbols) stay its own.

In the opening, a quarter of a second after the title has come in and settled from its white glow, the port's "3D"
(`port/3ds/textures/title-3d.png`, the letters the title screen shows) comes in under the ribbon's tail the same way:
the screen flashes, the letters appear as a white glow grown large with cyan rays behind them, shrink into place and
settle into their colours; in stereo they come out of the screen and settle as far out as the title stands. They fade
with the title over the flag that comes up behind it. A sound of their own comes with them, mixed into the game's on its
way to the speakers (`live_3ds.c`): a swell, a low hit with a crash at the flash, then a chime and twinkles.
`SOAL_INTRO_3DS_SOUND=0` (default 1) leaves it out; `SOAL_INTRO_3DS_SOUND_LEAD` (default 15) starts it that many
retraces before the flash, so that its hit, after the swell and the sound's way to the speakers, comes with it. The
program knows the title by its texture and keeps the game's time from the first frame drawn with it; the CPU draws the
letters into the top screen's buffers before each frame is shown (`port/3ds/intro_3ds.c`), on a thread of their own on
the third core, so that the game's thread and the sound go on meanwhile. `SOAL_INTRO_3DS=0` (default 1) leaves them out; `SOAL_INTRO_3DS_AT` (default 110) is when
they come, in retraces after the title's glow begins.

During free flight the bottom screen shows the game's whole map screen at half size. The magnifier follows
the ship and shows the name of a nearby discovered place. Drag the magnifier with the stylus to explore
the chart. It returns to the ship about two seconds after the last touch. The compass turns with the ship
on the bottom screen. The altitude meter on the top screen sits nine pixels in from the left and bottom
edges of the sky picture. The chart uses the disc's files and the current game's exploration flags. Menus, battles and other scenes show parchment.

On foot, in the scenes that have one (towns and dungeons: some 87 of them), the game's own minimap goes to the bottom
screen instead of the top screen's bottom right corner: the square scaled 7/4 on the parchment, its translucent blue
fill drawn opaque there, the paths found so far (only those: the game writes the cells the party has seen into its
texture), the party's arrow, the marker the scripts may set and the trail's dots (`port/host/bottom_minimap.c`; the
game's `kmap` in `src/game/field/minimap.c` tells it what it would have drawn and draws none of it). It stays while a
dialogue or an event hides the game's map, and goes when the scene does. START hides and shows it, as the game's
toggle does. The menu's **Bottom map (field)** turns it off or on, kept in `sdmc:/3ds/soal/choices.txt`;
`SOAL_BOTTOM_MINIMAP=0` (default 1 on the 3DS) starts with it off. Off, the game draws its minimap on the top screen as
before, but at the right edge of the port's wider picture, as far in from it as the console put it from its own.
In battles both bottom maps give way to the parchment. On the PC, `SOAL_BOTTOM_MINIMAP=1` with `SOAL_BOTTOM_DUMP` writes it into the
dumps (the top screen then without it). `SOAL_MINIMAP_LOG=N` (a measuring aid) logs the minimap's parameters, textures
and the party's place every N retraces.

While the bottom map is on, the sky pause menu omits Map and the Y shortcut is disabled. Save and the bridge
option remain available as usual. Choose **Bottom map (sky)** in the port's menu to switch it off or on; the choice is
kept in `sdmc:/3ds/soal/choices.txt`. With it off the original map and the top compass are available again.
`SOAL_BOTTOM_MAP=0` starts with it off. The two bottom maps are switched apart.

At the splash screens, the title and in the attract demo the bottom screen has nothing to show: it stays dark, its
backlight off, until a new game begins or a save is loaded, and goes dark again when the title comes back. The HOME
Menu, sleep and the program's end light it again. `SOAL_BOTTOM_EARLY=1` lights it from the start.

### First person

On foot, Y looks through the party's eyes. In the original it holds the party still, for looking around and for the
Moonfish; here the party walks too: the Circle Pad walks and steps sideways, the C stick looks (up and down to nearly
straight; slower the less it is pushed), and L and R turn as they turn the camera in third person. A talks, opens and
climbs what is looked at, and the status menu opens. The options' **Camera: Reverse** turns up and down round, as it did.
Conversations, ladders and scenes with a camera of their own are shown from outside as always; the view comes back by
itself when the party is free, also after a battle or in the next place, until Y is pressed again. While a Moonfish is
aimed at the party stands still, as before. Where the game allows no first person there is none.

The menu's **First person (Y)** chooses between *walking* and *original*, kept in `sdmc:/3ds/soal/choices.txt`;
`SOAL_FIRST_PERSON=0` (default 1) starts with the original. `port/guest/game/first_person.c` is the way it works.

### The cheats

The last item of the menu, **Cheats**, opens a page of its own; B goes back to the first one. None is on until it is chosen,
and with none on the game's code goes its own way.

Five stay as they are set, in every battle, also after the program is started again (`sdmc:/3ds/soal/choices.txt`):

| Cheat | What it does |
| --- | --- |
| Endless health | the party and its ship lose no health, by poison neither; an instant defeat does not take |
| Endless magic | spells take no magic points, in battle or out of it |
| Full spirit | the spirit is full at each turn, on foot and on a ship |
| 9999 damage | each blow of the party that lands does 9999, the ship's 9990 |
| Battle rewards | experience, magic experience and gold of each battle 2, 5 or 10 times |

The others are given when A is pressed, and the next save keeps them: everyone healed, the ship too; 100,000 gold (up to
99,999,999); a level for each of the party (up to 99); all the spells; 99 Moonberries, which teach the special moves; 99
of each thing that is used up; one of each weapon, armour and accessory not owned, and of the ship's guns and parts; the
captain's rank at its highest. They are given while walking or flying, with none of the game's menus or shops open: at
other times they are dimmed. Key items, the Chams and what belongs to one ship are not given, since the story counts
them, and nothing marks a discovery or a chest as found. In a naval match (`docs/naval-battles.md`) no cheat acts.

`SOAL_CHEATS=health,magic,spirit,damage,rewards=10` (any of them) sets the first five from the start.
`SOAL_GIFTS=RETRACE:NAME[*TIMES],...` (heal, gold, level, spells, berries, items, gear, rank) gives the others by script,
a testing aid, and `SOAL_SHIP=N` gives the party ship N with its guns (2 the Delphinus). `port/host/cheats.c` keeps what
is chosen, `port/guest/game/cheats.c` gives the gifts with the game's own functions, and the game's code asks
`port_cheat` (`port/include/port_cheats.h`) where a blow, a spell's cost or a reward is worked out.

### The bottom screen's picture

The parchment is `build/art/bottom.png` when that file exists, else `port/3ds/bottom.png` (320x240).
Keep pictures made from game art in the ignored `build/art/`. A run that ends by itself (`SOAL_FRAMES`) shows its
last lines on the bottom screen.

On the PC, `SOAL_BOTTOM_DUMP=FOLDER` enables the same compositor and writes `bottom-NNNNNN.png` every 60 retraces.
Set `SOAL_BOTTOM_EVERY=N` for another interval in retraces. `SOAL_BOTTOM_MAP=0` still gives parchment in these dumps.
Dumps request the exact picture at each capture time. Use `SOAL_BOTTOM_MAP=1` alone to measure the
normal update schedule. At 60 retraces per second, the chart updates up to 15 times a second in straight
flight or while dragging, ten while turning and five for the idle pulse. Changes of scene, exploration
flags, stylus pickup and return bypass the interval. The worker can skip intermediate pictures under load.
On PC, `SOAL_TOUCH='1800-1859:80,160;1860-1920:101,109'` supplies two consecutive stylus positions.
Intervals are inclusive retraces in ascending order and coordinates are pixels from the top left.

The 3DS status reports milliseconds per retrace. `bottom-hook` covers the game thread's sample and
submission. `bottom-wait` measures waiting for the worker at shutdown and should stay zero in flight.
`bottom-work` is elapsed time on the worker for active requests, including loading and display waits.
The worker keeps a 320x240 chart and tracks changed regions for each bottom display buffer separately.
With the default disc reader, map files are read in steps of at most 16 KiB between game requests.

Pictures of the port's own can go over game textures or in their place (`gfx_tex.c`): when the texture cache meets
a texture whose bytes sum to a picture's, the picture is written over the texture in the game's memory, so every draw
after uses it; it is written again before the GPU reads a texture of that size and format (the game may have loaded its
own bytes again where the cache's quick check does not look). Two kinds:
- layers over part of a texture, listed in `port/3ds/textures/list.txt` (the picture, a PNG with alpha in that folder;
  the texture's format, size and sum; where the picture goes in it): the "3D" under the title logo is one. The
  program lays them over the game's own texels, so only the port's picture is in the repository. Only for RGB565,
  RGB5A3 and RGBA8 textures. A seventh word `whole` makes the picture replace its whole rectangle, its transparent
  texels too (written `=.rgba`), so nothing of the game's picture is left at its edges: the save screens' microSD
  cards (in place of the memory cards: the slots and the end of the save's progress bar) and the 3DS (in place of
  the GameCube at the bar's start), made by an image generator and fitted by `build/art/sources/card3ds/`. A last word
  `en`, `fr`, `es` or `de` keeps the picture for that language of the game's text (`en` is the American text's too).
- whole textures: `python tools/3ds/texture.py DUMP PICTURE.png` makes one from a PNG of the texture's size, in the
  texture's own encoding, into `build/art/textures/` (I4, I8, IA4, IA8, RGB565, RGB5A3 and RGBA8; not CMPR or the
  formats with a palette). DUMP names the texture: a file the PC build writes for each texture it meets with
  `SOAL_TRACE=textures SOAL_DUMP=FOLDER` (`texture-RETRACE-ADDRESS-WxH-fF-sSUM.rgba`, its RGBA bytes), or the name's
  last part, `WxH-fF-sSUM`. These are made from the game's textures: they stay in `build/`, never in the repository.

`python tools/3ds/texture.py --pack FOLDER` writes both into FOLDER as the program reads them (a layer as
`F-WxH-SUM+X+Y+LWxLH.rgba`, a whole one `F-WxH-SUM+X+Y+LWxLH=.rgba`, one for a language with its two letters before
`.rgba`); run.py and `remote.py send` do that into the RomFS's `textures/`, which the program reads
(the log names each picture's first uses). The PC build reads a folder given by `SOAL_TEXTURES=FOLDER` (none by
default).

## The European disc's languages

The port runs the American disc, in English. The European disc (GEAP8P) has English, French, Spanish and German:
its scripts hold the four languages' dialogues, picked by a byte variable of the scripts (0x57: 0 English, 1 French,
2 Spanish, 3 German), its font (`FontData.EU`) has one byte a letter (Windows-1252), and its program reads its own text
(menus, items, battle words, the logbook) from one table file a language (`english.sot`...). From the player's own
European disc, extracted as the American one is (`files/`, `sys/`):

    python tools/3ds/lang_pack.py PAL_DISC [--us build/disc-extract] [--out build/lang]

writes `build/lang/files`: the scripts, the font, the tables, the scene models that differ from the American disc's
(their pictures with text), `text/LANGUAGE.bin`, the program's text in each language as the port writes it into the
American program's memory, and last a `stamp` with the pack's format (`SOAL_LANG_VERSION` in `port/3ds/data_title.h`):
the program reads only a pack of its own format (`port/host/lang.c`), so bump it when what the program expects of a
pack changes. `make-cia` does this when given the European image after the American one (`make_cia.sh`: the disc
extracted to `build/disc-europe`, the pack made again when `lang_pack.py` changed), and `cia.py --languages
build/lang/files` makes the pack the add-on title `soal-lang.cia` (`0004008C0F5A1C01`: the data title's ID with
`SOAL_LANG_VARIATION`, `data.rsf`); with `--single` it goes into `soal.cia`'s RomFS (`romfs:/lang`).

`SOAL_LANG` picks the language: `system` (the default), `us` (the American text), `en`, `fr`, `es` or `de`. `system` is
the console's language when it is French, Spanish or German and the pack holds it (`port_sys_language`,
`CFGU_GetSystemLanguage`; the PC has none), else the American text; a language the pack lacks is the American text too.
`SOAL_LANG_DIR` says where the pack is: `build/lang/files` on the PC, `lang:` in the installed title (`sys_3ds.c`
mounts `soal-lang.cia` there when it is installed; without it, the American text), `sdmc:/3ds/soal/lang` for the 3dsx
(`run.py --ftp` puts the pack there when it has been made). The menu's Language item cycles through the console's,
the American text and the pack's languages, keeps the choice in `sdmc:/3ds/soal/choices.txt` (read after the RomFS's
settings, before a restart's), and X starts the program again in it (`aptSetChainloaderToSelf` for the title, the
loader as for `remote.py restart` for a 3dsx): the language is taken once, at the start, since the scripts, the font
and the program's text follow it.

The program's text: a translation that fits where the American string is goes there; a longer one goes to the end of
the console's memory (where the console keeps the disc's file table, which the port does not use; the arena ends lower
if it does not fit) and the pointers to it are changed, or, for a string the code names by its address, the program
reads it from there where text is drawn or formatted (`port_text`, `port/host/lang.c`).

Text drawn as pictures comes from the European disc's files of the language, which the European program names by a
letter or a digit after the English one's (`pcwindowf.mld`, `sr1.mll`...): `lang_pack.py` puts each language's
files that differ from the American disc's under the American names in a folder of the language (`english/`,
`french/`...: the battle's windows, commands and status icons, the menus' atlas `ts000110.gvr` and sprite sheets, the
ship battle's, save and shop screens, the title, the warning, the ending), looked in first (`port_language_folder`);
the world map's pages get the language's place names put into the American pages (the European ones have every
language's); and files the European disc changed for all its languages alike (the enemies' names over their models,
in Latin words, the status and world map menus' layouts) go beside them for every language. Each language's
`aliases.txt` pairs the sums of its pictures with the American ones they replace, so that what the port adds to a
picture (the title's "3D", the results screen's sides) goes on the language's too (`gfx_texture_alias`). The port's
own 3DS letters (`font_port.c`) draw the European letters too (0x80 to 0xFF: accents, `« »`, `¡ ¿`, quotes, the
ellipsis), the capitals under an accent smaller, as the European font has them.

## Install it as a title (CIA)
`make-cia.cmd` / `make-cia.sh` (README.md) do all of it from a disc image in a container
(`tools/docker/Dockerfile`, `make_cia.sh`); by hand, after the build:
```
python tools/3ds/cia.py                                  # build/cia/soal-data.cia and build/cia/soal.cia
python tools/3ds/cia.py --single                         # self-contained build/cia/soal.cia, 1.4 GB
python tools/3ds/cia.py --sd-disc sdmc:/3ds/soal/disc    # build/cia/soal-sd.cia, 5 MB: the disc read from the SD card
python tools/3ds/cia.py --languages build/lang/files     # also build/cia/soal-lang.cia, the European languages
python tools/3ds/cia.py --server HOST[:PORT]             # with a harbour for the naval battles (docs/naval-battles.md)
python tools/3ds/remote.py CONSOLE_IP upload build/cia/soal-sd.cia sdmc:/cias/soal-sd.cia
```
Install both files with FBI the first time, including when switching from the old single CIA.
Install `soal-data.cia` (about 1.4 GB) first, then `soal.cia` (about 9 MB). **For later releases install only
`soal.cia`.** If the game reports missing or out-of-date data, install the matching `soal-data.cia` from the
same build and restart. The data has no HOME Menu icon. Use FBI's remote install if the SD card has room for
the installed titles but not a second copy of the data.

The program (`000400000F5A1C00`) mounts the add-on title (`0004008C0F5A1C00`, content zero, `data.rsf`) as
`disc:` and checks `disc:/stamp` before opening the card. Its own `romfs:` holds the settings, empty card,
pictures and symbols. The split build enables `CategoryFileSystemTool` for title access in `cia.rsf`.
The disc ID, unique ID and format version live in `port/3ds/data_title.h`. Bump the version when a new layout
requires reinstalling the data. Rebuild the ARM program after changing the header. The packer reads the data
CIA's title ID, version and size before reusing it. Keep that file beside the program CIA between builds.
If you suspect corruption, remove the local `soal-data.cia` and build it again.

Both the split and `--single` programs use the animated banner. The remote server is off by default
(`--set SOAL_REMOTE=1` enables it). Append `--single` after the disc image path with either make-cia
command to install only the self-contained `soal.cia`. The development build `soal-sd.cia` reads the disc
from the SD card like the 3dsx and has a still banner and the server enabled. All three program variants
replace one another and use `sdmc:/3ds/soal/play.raw` for saves. The 3D slider controls stereo.
Use `--set NAME=VALUE` to override a setting in `romfs:/settings.txt`. The log is `sdmc:/3ds/soal/log.txt`
and `remote.py log --before` reads it from the next run of the 3dsx. The title allows 80% of the second
core for the sound thread. makerom, bannertool and pycgfx (with gltflib and Pillow)
are fetched into `build/tools-ext/` at the first run, each checked against its digest, and run in WSL (or in
make-cia's container). The disc's file names are looked up whatever their case (`disc_art.disc_path`).

The icon, the banner and the banner's tune are made from the disc when the CIA is built, so none of them is in the
repository: the icon is the skull and bones of the logo's ribbon, the tune the title theme's first three seconds, the
banner a 3D scene (`banner.py` writes it as glTF, `cgfx_banner.py` makes the CGFX file the HOME Menu draws, under
512 KB): the title's logo, and the Little Jack with the game's own model, textures and motion going round it, out of
the screen in front of it in stereo. `--still-banner` makes the banner one picture instead (the logo over a sky).
**[V]** What the HOME Menu did with 3D banners on the console (2026-12-08, test titles): it turns the whole model
about the vertical axis through its origin, so the logo is a billboard (a bone that turns to face the camera) on that
axis and the ship goes round a level circle about it; it draws the banner only inside an oval in the middle of the
top screen, so nothing reaches the sides or high above the logo; and a banner that hid the ship by a scale of 0, its
textures at 48 bytes past a multiple of 128, froze it (the textures are now placed on 128 bytes, nothing is scaled to
0, and which of the two did it was not found).

## From the PC: remote.py
The program runs a server on TCP port 5001 (`remote_3ds.c`, a thread of its own; `SOAL_REMOTE=0` leaves
it out). The port's menu shows its address.
```
python tools/3ds/remote.py CONSOLE_IP status              # retrace, ms a retrace, time by kind, build
python tools/3ds/remote.py CONSOLE_IP shot [--bottom]     # PNG in build/arm-probe/3ds/shots/
python tools/3ds/remote.py CONSOLE_IP press A+UP 30       # held for 30 retraces, with the console's own
python tools/3ds/remote.py CONSOLE_IP log --follow
python tools/3ds/remote.py CONSOLE_IP send [--set NAME=VALUE]   # pack, save, restart into it
python tools/3ds/remote.py CONSOLE_IP restart [NAME=VALUE...]
python tools/3ds/remote.py CONSOLE_IP measure 2510 3068 [--shots 3080,3200] [--tag NAME]
python tools/3ds/remote.py CONSOLE_IP upload FILE sdmc:/cias/NAME.cia   # a file onto the SD card
python tools/3ds/remote.py CONSOLE_IP list sdmc:/FOLDER                 # get sdmc:/PATH reads one back
```
`send` packs the build as `--live` does, saves it as `sdmc:/3ds/soal/soal-NNNNNNNN.3dsx`, a name not used
before, and restarts the program from that file through Luma3DS's loader (`hb:ldr`, as the Homebrew
Launcher starts a program). **[V]** The loader started a file of a name it had loaded before as that file
was then (the old program ran), and the arguments given to it did not reach the program: hence the new
name each time, and `restart`'s settings go through `sdmc:/3ds/soal/restart.txt`, which the program reads
after the RomFS's settings and deletes, so they hold for that start only. The program deletes the older
`soal-*.3dsx` files when it starts. The Homebrew Launcher lists the saved file, so after the first `send`
the program can be started from its menu without 3dslink. `status` ends with the time `remote_3ds.c` was
compiled, which says which build runs only when that file was rebuilt; the `PICA:` lines of the log say
more. `status` also gives the milliseconds a retrace by kind since the status before: the game, drawing
(decoding and sending vertices), state (the GX state turned into the GPU's), texture, waiting for the GPU,
presenting, sound and pacing (`port_time_push` in the host code); and, for each frame the GPU drew, the
counts of `port_host.h`: state changes, citro3d draw calls, vertices, the GPU's time from citro3d's
`C3D_FrameEnd` to queue completion (the whole GPU frame when splitting is off), the command buffer's use,
mid-frame splits, the bytes that went through the byte pipe, the commands executed and those that went the
typed way (`gfx_fifo.c`). Each `status` starts the counts again, so a script that
polls it measures only its last interval: `measure FROM TO` takes one status at retrace FROM and one at TO,
and in between asks only `retrace`, which leaves the counts alone (the attract demo's 3D scene: 2510 to
3068); `--shots` takes screenshots at those retraces, after the measured interval when they are past it.
`send --set` puts its settings in the RomFS, so they hold for later restarts too; `restart`'s hold for one
start. `--set SOAL_PMU=E0,E1` (a measuring aid) adds to each status the ARM11's performance counters of core 0
(the game's thread, the disc's reads, the remote server): cycles and two events a retrace, in thousands
(libctru's PerfCounterEvent numbers: 0 instruction cache misses, 1 cycles waiting for instructions, 2 cycles
stalled on a data dependency, 8 instructions, 10 and 11 data cache reads and read misses...); `SOAL_PMU=off` stops them. A screenshot is the top screen's buffer as
libctru keeps it; it holds the game's picture and stays in the ignored `build/`. `measure`'s shots are
exact: `shot top RETRACE` has the drawing thread copy the first frame the game made at that retrace or
later, so runs of one build give the same pictures (the game is deterministic on the console; builds of
different speeds can still differ by an animation's phase). With stereo drawn, the right eye's picture is
written beside the left's, as NAME-right.png. `status` also gives the C heap and the linear memory left, to follow memory while the game runs.
After the game ends or stops on an error the server keeps answering while the report is served on port
5000, so `send` still works. A program that hangs in the game's thread still answers `shot`, `status` and
`log`; its restart is made by the game's thread at a retrace, so when none comes for 4 seconds after `send` or
`restart`, the server's thread ends the program itself, its other threads as they are, and the loader starts the next
one (tried with `SOAL_STUCK_AT=N`, a testing aid that stops the game's thread for good at retrace N; a hang of the GPU
itself was not tried: if the console stays stuck, it is reset by hand). When the whole console went down (no answer
to a ping: a fault, which Luma3DS shows on its exception screen), the next start keeps what the run said last:
the program renames its log to `log-before.txt` when it starts (`remote.py log --before`), `remote.py list
sdmc:/luma/dumps/arm11` and `remote.py get sdmc:/luma/dumps/arm11/NAME.dmp` fetch Luma3DS's dump of the fault, and
`tools/3ds/crash.py DUMP` names its registers and the code addresses on its stack with the build's symbols (the ELF
must be the build that ran). `tools/3ds/profile.py` samples the running program through Rosalina's debugger (its own
help says how; `--main` with a long `--interval` reads only the game's thread and lets it run at its own speed between
samples). All of it was tried on the user's New 3DS on
2026-12-03: status, log, both screens, START pressed from the PC (the attract demo gave way to the title)
and `send` with its restart.

`build_arm.py --fz` (with `--low` or alone, for QEMU) starts the program with the VFP's flush-to-zero and
default-NaN modes on, as a 3DS runs it (`fz.c`), into a folder of its own.

## How
- `build_arm.py --3ds` sets `PORT_LOW_MEMORY=1` (the console's memory at `0x08000000`), compiles with
  `clang_arm.py` for `arm-none-eabi` against newlib and libctru, and links with devkitARM's gcc
  (`3dsx.specs`). It patches copies of three host files: `main.c`'s `main` becomes `port_main`, `vi.c` calls
  `port_console_retrace` every retrace, and `sys_posix.c` is left out.
- `sys_3ds.c` replaces libctru's `__system_allocateHeaps`: the RAM at `0x08000000`, the C library's heap
  after it up to `0x0C000000`, the hardware area at `0x0C000000`, a 32 MB linear heap (screens, the GPU's
  commands, vertices, textures, sound). It reads `romfs:/settings.txt` (the port's `SOAL_*` settings) and
  `NAME=VALUE` arguments, times retraces with the system tick, catches faults (`threadOnException`), starts
  the remote server and serves the report when the program exits.
- `live_3ds.c` and `gfx_pica.c` take the place of `live.c` and `gfx_gl.c`: `gfx_pica.c` turns the port's
  GX state into citro3d's (the TEV stages into up to six PICA combiner stages, the textures into 8×8 tiles,
  the vertices through `pica.v.pica`), into a 480×800 target shown halved on the top screen.
  The GX queue starts with the target clear, and completed batches go to the GPU in command lists while
  the drawing thread builds the rest of the frame. Each submission flushes the vertices and indices it adds.
  State is compared by group before ending a batch. The `states` counter counts preparations that emit
  state, excluding palette allocation. Supported triangle draws fill the PICA vertex buffer directly
  and use indices to share vertices.
  Measured on 2026-12-04 in the attract demo (retraces 2510 to 3068, same build): 23.3 retraces a second
  with the default (12 lists a frame), 19.9 with `SOAL_PICA_SPLIT=0`, 23.1 with 131072 bytes (2 lists).
  The drawing thread's wait for the GPU went from 12.6 ms a retrace to 1.6, and presenting from 1.0 to
  0.1 without the flush of the whole linear heap; drawing and state took about 3 ms a retrace more, and
  the game's thread about 2 ms more, while the GPU runs beside them. The screenshots at 3080 and 3200
  were the same as before, pixel for pixel.
  With the state by groups and the direct vertices (same window, -O2 build): 25.3 retraces a second;
  the drawing thread's draw 9.1 ms a retrace (17.7 before), state 6.6 (9.5), display lists 4.2 (7.1),
  idle 12.8 (2.8); a frame 15,159 vertices (31,219), 395 draw calls (454), command buffer 8.7% (37%). The
  game's thread is then the limit (38.4 ms a retrace, no wait). The screenshots differ from the same
  frames before by at most 2 levels in about 1% of the pixels (rounding); none is visible.
- The drawing thread: `gfx_fifo.c` executes the graphics commands on a thread on the third core
  (`port_sys_thread` in `sys_3ds.c`, `SOAL_GX_THREAD`, on by default here), the game's thread only framing
  them; `status` then adds the drawing thread's time after `drawing thread:` (parsing, draw, state, GPU
  wait, present, idle), and the game's `gx-wait` is its waiting for that thread. Without a third core (an
  original 3DS) the commands run on the game's thread as before. The game builds the next frame while
  that thread draws one (`SOAL_GX_AHEAD`, on; 0 makes it wait for each frame). With `SOAL_GX_DIRECT` (on
  here; 0 for the byte pipe alone, to compare) the commands other than draws take the typed way: their
  bytes are gathered apart from the pipe and framed by the write that completes them, and the ring goes to
  the drawing thread a kilobyte at a time rather than after every command. Measured on 2026-12-04 in the
  attract demo (retraces 2510 to 3068, same build): the game's thread 45.1 ms a retrace with 0, 37.8 with
  the typed way (43.3 before this change); the pace stays near 19.8 retraces a second, since the drawing
  thread is then busy all the time (its idle 2.5 ms a retrace, the game waiting 11.3 for it).
- The transform on the GPU: `gfx_draw.c` asks `gfx_gl_gpu_draw` before a draw's vertices. For triangles
  and quads whose state the shader can do, the CPU only decodes them (and makes the texture coordinates
  the units read) and sends them untransformed, with their matrix index; `pica.v.pica` does the position
  and normal matrices, the console's projection and the lighting of the one colour channel the combiners
  read, with up to six lights. The matrices go into a palette of eight slots of uniforms, each kept while
  the transform unit's memory rows it came from are unchanged (`xf_row_stamp` in `gfx.h`); a full palette
  ends the batch. Lines and points, more than six lights, coordinates made from a lit colour, and an alpha
  lit with other lights than the colour stay on the CPU. The log's `PICA:` lines count the draws of each.
