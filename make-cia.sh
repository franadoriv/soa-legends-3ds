#!/bin/sh
# make-cia.sh DISC_IMAGE: your own disc of Skies of Arcadia Legends (USA; ISO, RVZ, GCM, CISO...) made into the
# installable program and data for the New 3DS in build/cia. Linux and macOS; on Windows, make-cia.cmd.
#
# Needs Docker (or Podman) and nothing else: the tools are an image of their own (tools/docker/Dockerfile), built at
# the first run, and the program is built in a volume of its own (soal-3ds-work), kept for later runs, which make
# again only what changed. tools/3ds/make_cia.sh does the work; README.md says more.
set -e
usage() {
    [ -z "$1" ] || echo "make-cia.sh: $1" >&2
    echo "usage: $0 DISC_IMAGE [--single]" >&2
    echo "for example: sh make-cia.sh ~/games/skies-of-arcadia-legends.rvz" >&2
    exit 1
}
[ $# -ge 1 ] || usage
single=0
if [ $# -eq 2 ] && [ "$2" = --single ]; then
    single=1
elif [ $# -ne 1 ]; then
    usage "put the disc image's path in quotes: without them a path with spaces is cut at each one"
fi
[ ! -d "$1" ] || usage "$1 is a folder: give the disc image in it"
[ -f "$1" ] || usage "there is no file $1"
case "$1" in
*.[zZ][iI][pP]|*.7[zZ]|*.[rR][aA][rR]) usage "$1 is an archive: unpack it first and give the disc image in it (.rvz, .iso...)" ;;
esac
repo=$(cd "$(dirname "$0")" && pwd)
disc=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
engine=$(command -v docker || command -v podman || true)
if [ -z "$engine" ]; then
    echo "make-cia.sh needs Docker (docker.com) or Podman" >&2
    exit 1
fi
"$engine" build --platform linux/amd64 -t soal-3ds-tools "$repo/tools/docker"
exec "$engine" run --rm --platform linux/amd64 -e SOAL_SINGLE="$single" -v "$repo:/repo" -v "$disc:/disc/image:ro" -v soal-3ds-work:/work \
    soal-3ds-tools
