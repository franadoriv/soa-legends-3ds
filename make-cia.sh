#!/bin/sh
# make-cia.sh DISC_IMAGE [EUROPEAN_DISC_IMAGE] [--server HOST[:PORT]] [--single]: your own disc of Skies of Arcadia
# Legends (USA; ISO, RVZ, GCM, CISO...) made into the installable program and data for the New 3DS in build/cia; with
# your European disc too, also its languages (French, German, Spanish), in soal-lang.cia. --server is the harbour where
# captains meet for a naval battle over the internet (README.md, "Your own harbour"); without one the game shows its
# harbour room closed. Linux and macOS; on Windows, make-cia.cmd.
#
# Needs Docker (or Podman) and nothing else: the tools are an image of their own (tools/docker/Dockerfile), built at
# the first run, and the program is built in a volume of its own (soal-3ds-work), kept for later runs, which make
# again only what changed. tools/3ds/make_cia.sh does the work; README.md says more.
set -e
usage() {
    [ -z "$1" ] || echo "make-cia.sh: $1" >&2
    echo "usage: $0 DISC_IMAGE [EUROPEAN_DISC_IMAGE] [--server HOST[:PORT]] [--single]" >&2
    echo "for example: sh make-cia.sh ~/games/skies-of-arcadia-legends.rvz" >&2
    exit 1
}
check() {
    [ ! -d "$1" ] || usage "$1 is a folder: give the disc image in it"
    [ -f "$1" ] || usage "there is no file $1"
    case "$1" in
    *.[zZ][iI][pP]|*.7[zZ]|*.[rR][aA][rR]) usage "$1 is an archive: unpack it first and give the disc image in it (.rvz, .iso...)" ;;
    esac
}
[ $# -ge 1 ] || usage
single=0
image=
europe=
server=
while [ $# -gt 0 ]; do
    case "$1" in
    --single) single=1 ;;
    --server) [ $# -ge 2 ] || usage "--server needs an address: HOST or HOST:PORT"; server=$2; shift ;;
    --server=*) server=${1#--server=} ;;
    -*) usage "there is no option $1" ;;
    *)
        if [ -z "$image" ]; then
            image=$1
        elif [ -z "$europe" ]; then
            europe=$1
        else
            usage "put each disc image's path in quotes: without them a path with spaces is cut at each one"
        fi ;;
    esac
    shift
done
[ -n "$image" ] || usage
if [ -n "$europe" ] && [ ! -e "$europe" ]; then
    usage "there is no file $europe (if it is part of the first path, put that path in quotes)"
fi
check "$image"
[ -z "$europe" ] || check "$europe"
repo=$(cd "$(dirname "$0")" && pwd)
disc=$(cd "$(dirname "$image")" && pwd)/$(basename "$image")
engine=$(command -v docker || command -v podman || true)
if [ -z "$engine" ]; then
    echo "make-cia.sh needs Docker (docker.com) or Podman" >&2
    exit 1
fi
"$engine" build --platform linux/amd64 -t soal-3ds-tools "$repo/tools/docker"
set -- -e SOAL_SINGLE="$single" -e SOAL_SERVER="$server" -v "$repo:/repo" -v "$disc:/disc/image:ro"
if [ -n "$europe" ]; then
    set -- "$@" -v "$(cd "$(dirname "$europe")" && pwd)/$(basename "$europe"):/disc/europe:ro"
fi
exec "$engine" run --rm --platform linux/amd64 "$@" -v soal-3ds-work:/work soal-3ds-tools
