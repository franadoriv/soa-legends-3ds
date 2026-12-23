#!/bin/bash
# Two copies of the game in two windows on one computer, with a relay of their own: to play or try a naval battle without
# two consoles (docs/naval-battles.md). Needs the PC build (python3 tools/build/build.py) and the disc extracted.
#
#   bash tools/naval/two.sh [CARD [CARD]]    memory cards whose saved games the two captains may use (copies are played)
#
# SCALE=0.8 makes the windows smaller; LEFT and RIGHT name the captains. Closing both windows ends the relay too. The keys
# and the mouse, which is the stylus: the header of port/host/live_sdl.c. The first window opens the room (Harbour room,
# Open a room), the second enters its stones; "Side by side" finds the other without a code.
cd "$(dirname "$0")/../.." || exit 1
program=${SOAL_BIN:-build/arm-probe/x86/soal}
dol=${SOAL_DOL:-orig/GEAE8P/sys/main.dol}
[ -f "$dol" ] || dol=build/disc-extract/sys/main.dol
[ -x "$program" ] || { echo "build the PC program first: $program is not there"; exit 1; }
[ -f "$dol" ] || { echo "the disc is not extracted: $dol is not there (SOAL_DOL=FILE names another)"; exit 1; }
run=build/naval/two
port=${PORT:-7465}
scale=${SCALE:-0.8}
mkdir -p "$run"
empty=build/arm-probe/empty.raw
[ -f "$empty" ] || python3 tools/build/card.py create "$empty" > /dev/null
[ -d build/naval/textures ] || python3 tools/3ds/texture.py --pack build/naval/textures > /dev/null
[ -f build/naval/ships.bin ] || python3 tools/naval/portraits.py build/disc-extract/files build/naval/ships.bin
python3 tools/naval/relay.py --port "$port" --stun-port $((port + 2)) > "$run/relay.log" 2>&1 &
trap 'kill $(jobs -p) 2> /dev/null' EXIT

open() { # NAME X CARD
    mkdir -p "$run/$1" # a folder each: what a captain prepares is kept beside the card
    cp "${3:-$empty}" "$run/$1/card.raw"
    env SOAL_DOL="$dol" SOAL_CARD="$run/$1/card.raw" SOAL_NINJA_FAST=1 SOAL_WINDOW=1 SOAL_WIDE_VIEW=1 SOAL_SCALE="$scale" \
        SOAL_WINDOW_AT="$2,40" SOAL_WINDOW_TITLE="$1" SOAL_NAVAL_NAME="$1" SOAL_TEXTURES=build/naval/textures \
        SOAL_NAVAL_RELAY="127.0.0.1:$port" SOAL_NAVAL_STUN="127.0.0.1:$((port + 2))" \
        ${4:+SOAL_MUTE=1} "$program" > "$run/$1.log" 2>&1 &
}
open "${LEFT:-Vyse}" 20 "$1"; first=$!
open "${RIGHT:-Aika}" "$(python3 -c "print(int(40 + 800 * $scale))")" "${2:-$1}" quiet; second=$!
wait $first $second
