#!/bin/bash
# make_cia.sh IMAGE [EUROPEAN_IMAGE]: the user's disc image to the installable titles in build/cia in the repository.
# Runs in the tools' container (tools/docker/Dockerfile), which make-cia.sh and make-cia.cmd start with the repository
# at /repo, the disc image at /disc/image (and the European one, if given, at /disc/europe) and a volume of its own at
# /work, where the build is made and kept: later runs make again only what changed. Each step is left out when its
# result is there:
#   1. the repository's sources copied to /work (the build, the disc and git's files left out);
#   2. the disc checked (Skies of Arcadia Legends, USA: GEAE8P, the executable this repository was made from) and its
#      files extracted to build/disc-extract (as they are on the disc: compressed files stay compressed);
#   3. the executable split by decomp-toolkit into build/GEAE8P (the addresses and relocations the build needs);
#   4. the program built: tools/build/build_arm.py --3ds;
#   5. the titles written into the repository's build/cia by tools/3ds/cia.py;
# and with the European disc (GEAP8P), between 2 and 3, its files extracted to build/disc-europe and the language
# pack made from them by tools/3ds/lang_pack.py (French, German, Spanish and the European English), which step 5 makes
# into soal-lang.cia. SOAL_SINGLE=1 is --single, SOAL_SERVER the harbour given with --server.
set -euo pipefail
IMAGE=${1:-/disc/image}
EUROPE=${2:-/disc/europe}
REPO=/repo
WORK=/work
VERSION=GEAE8P

step() { printf '\n== %s\n' "$*"; }
fail() { printf '\nmake_cia: %s\n' "$*" >&2; exit 1; }

[ -f "$IMAGE" ] || fail "no disc image at $IMAGE"
[ -f "$REPO/configure.py" ] || fail "no repository at $REPO"
[ -d "$WORK" ] || fail "no work folder at $WORK"

step "1/5 sources"
rsync -a --delete --exclude=/build/ --exclude=/orig/ --exclude=/.git/ --exclude=/tools/bin/ "$REPO/" "$WORK/"
cd "$WORK"

step "2/5 the disc"
DISC=build/disc-extract
if [ ! -f "$DISC/sys/main.dol" ] || [ ! -d "$DISC/files" ]; then
    rm -rf "$DISC.part"
    mkdir -p "$DISC.part/sys" "$DISC.part/files"
    dtk vfs cp --no-decompress "$IMAGE:sys" "$DISC.part/sys/" >/dev/null || fail "dtk could not read the disc image"
    id=$(head -c 6 "$DISC.part/sys/boot.bin" 2>/dev/null || true)
    [ "$id" = "$VERSION" ] || fail "this image is $id, not Skies of Arcadia Legends for the USA ($VERSION)"
    want=$(tr -d '\r' < config/$VERSION/config.yml | sed -n 's/^hash: *//p')
    have=$(sha1sum "$DISC.part/sys/main.dol" | cut -d' ' -f1)
    [ "$have" = "$want" ] || fail "the disc's executable is not the one this port was made from (sha1 $have)"
    dtk vfs cp --no-decompress "$IMAGE:files" "$DISC.part/files/" >/dev/null || fail "dtk could not extract the disc's files"
    mv "$DISC.part" "$DISC"
fi
echo "$(find "$DISC/files" -type f | wc -l) files"

if [ -f "$EUROPE" ]; then
    step "2/5 the European disc's languages"
    EU=build/disc-europe
    if [ ! -f "$EU/sys/boot.bin" ] || [ ! -d "$EU/files" ]; then
        rm -rf "$EU.part"
        mkdir -p "$EU.part/sys" "$EU.part/files"
        dtk vfs cp --no-decompress "$EUROPE:sys" "$EU.part/sys/" >/dev/null || fail "dtk could not read the European disc image"
        id=$(head -c 6 "$EU.part/sys/boot.bin" 2>/dev/null || true)
        [ "$id" = GEAP8P ] || fail "the second image is $id, not Skies of Arcadia Legends for Europe (GEAP8P)"
        dtk vfs cp --no-decompress "$EUROPE:files" "$EU.part/files/" >/dev/null || fail "dtk could not extract the European disc's files"
        mv "$EU.part" "$EU"
    fi
    # the pack again when the tools that make it changed, or it is not whole (no stamp)
    if [ ! -f build/lang/files/stamp ] || [ -n "$(find tools/3ds/lang_pack.py tools/3ds/disc_art.py port/3ds/data_title.h \
            -newer build/lang/files/stamp)" ]; then
        python3 tools/3ds/lang_pack.py "$EU" --us "$DISC" --out build/lang
    else
        echo "up to date"
    fi
fi

step "3/5 the executable split"
mkdir -p "orig/$VERSION/sys"
cp -p "$DISC/sys/main.dol" "orig/$VERSION/sys/main.dol"
if [ ! -f "build/$VERSION/config.json" ] || [ -n "$(find config/$VERSION -newer "build/$VERSION/config.json")" ]; then
    dtk dol split "config/$VERSION/config.yml" "build/$VERSION"
else
    echo "up to date"
fi

step "4/5 the program (the first time takes a while)"
# Some ZIP extractors drop the executable bit. The build runs this compiler wrapper directly.
chmod u+x tools/build/clang_arm.py
python3 tools/build/build_arm.py --3ds
[ -f build/arm-probe/3ds/soal ] || fail "the program was not built"

step "5/5 the install files"
out="$REPO/build/cia"
mkdir -p "$out"
args=()
files=("$out/soal.cia")
if [ "${SOAL_SINGLE:-0}" = 1 ]; then
    args+=(--single)
else
    files+=("$out/soal-data.cia")
fi
if [ -f "$EUROPE" ]; then
    args+=(--languages build/lang/files)
    [ "${SOAL_SINGLE:-0}" = 1 ] || files+=("$out/soal-lang.cia")
fi
[ -z "${SOAL_SERVER:-}" ] || args+=(--server "$SOAL_SERVER")
python3 tools/3ds/cia.py --out "$out/soal.cia" "${args[@]}"
# the files written into the repository belong to its owner, not to the container's root
chown "$(stat -c %u:%g "$REPO")" "$REPO/build" "$out" "${files[@]}" 2>/dev/null || true

printf '\nDone. The install files are in build/cia/.\n'
