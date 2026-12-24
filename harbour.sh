#!/bin/sh
# harbour.sh [--port N]: a harbour of your own for the naval battles, on this computer, open while this runs. Two
# captains whose games know its address meet in it over the internet (README.md, "Your own harbour").
# harbour.sh --cloud: the same harbour on your own free Cloudflare account instead, always open, nothing to keep running.
#
# The first needs Python 3.8 or later, or else Docker or Podman; the second Node.js. Linux and macOS; on Windows, harbour.cmd.
set -e
repo=$(cd "$(dirname "$0")" && pwd)
port=7465
usage() {
    echo "usage: $0 [--port N]      a harbour on this computer" >&2
    echo "       $0 --cloud         a harbour on your free Cloudflare account" >&2
    exit 1
}
case "${1:-}" in
"") ;;
--port) case "${2:-}" in ""|*[!0-9]*) usage ;; esac; port=$2 ;;
--cloud)
    command -v npx >/dev/null || { echo "harbour.sh --cloud needs Node.js (nodejs.org)" >&2; exit 1; }
    cd "$repo/tools/naval/worker"
    echo "Your browser may open, to sign in to Cloudflare. The free plan is enough and asks for no card."
    WRANGLER_SEND_METRICS=false npx --yes wrangler@4 deploy
    echo
    echo "That https://...workers.dev address is your harbour: give it to make-cia with --server (README.md)."
    exit ;;
*) usage ;;
esac
if python3 -c 'import sys; sys.exit(sys.version_info < (3, 8))' 2>/dev/null; then
    exec python3 "$repo/tools/naval/relay.py" --port "$port" --stun-port 0 --where
fi
engine=$(command -v docker || command -v podman || true)
[ -n "$engine" ] || { echo "harbour.sh needs Python 3.8 or later (python.org), or Docker" >&2; exit 1; }
lan=$( (hostname -I 2>/dev/null || ipconfig getifaddr en0 2>/dev/null || true) | awk '{print $1; exit}')
exec "$engine" run --rm --init -it -p "$port:$port" -v "$repo/tools/naval:/harbour:ro" python:3-alpine \
    python -u /harbour/relay.py --port "$port" --stun-port 0 --where --lan "$lan"
