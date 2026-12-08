#!/bin/sh
# make-cia.sh DISC_IMAGE: your own disc of Skies of Arcadia Legends (USA; ISO, RVZ, GCM, CISO...) made into the
# installable title for the New 3DS, build/cia/soal.cia. Linux and macOS; on Windows, make-cia.cmd.
#
# Needs Docker (or Podman) and nothing else: the tools are an image of their own (tools/docker/Dockerfile), built at
# the first run, and the program is built in a volume of its own (soal-3ds-work), kept for later runs, which make
# again only what changed. tools/3ds/make_cia.sh does the work; README.md says more.
set -e
if [ $# -ne 1 ] || [ ! -f "$1" ]; then
    echo "usage: $0 DISC_IMAGE" >&2
    exit 1
fi
repo=$(cd "$(dirname "$0")" && pwd)
disc=$(cd "$(dirname "$1")" && pwd)/$(basename "$1")
engine=$(command -v docker || command -v podman || true)
if [ -z "$engine" ]; then
    echo "make-cia.sh needs Docker (docker.com) or Podman" >&2
    exit 1
fi
"$engine" build --platform linux/amd64 -t soal-3ds-tools "$repo/tools/docker"
exec "$engine" run --rm --platform linux/amd64 -v "$repo:/repo" -v "$disc:/disc/image:ro" -v soal-3ds-work:/work \
    soal-3ds-tools
