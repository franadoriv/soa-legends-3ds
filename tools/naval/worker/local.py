#!/usr/bin/env python3
"""The Cloudflare harbour (relay.js) on this machine, with Cloudflare's own engine, for the link's tests of rooms:

    export WORKERD=.../workerd NAVAL_TEST_RELAY=tools/naval/worker/local.py
    tools/naval/test_link.sh room room-doors room-cut room-restart room-lost room-limits again fuzz-relay

`npm install workerd` brings the engine (node_modules/.bin/workerd). Takes relay.py's options; no STUN. HARBOUR_LOG=1
shows what the engine says. Linux: it becomes the engine itself, so that ending it ends everything."""
import argparse
import ctypes
import os
import shutil
import signal
import socket
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
CONFIG = """using Workerd = import "/workerd/workerd.capnp";
const config :Workerd.Config = (
  services = [(name = "main", worker = .harbour)],
  sockets = [(name = "http", address = "%s:%d", http = (), service = "main")]
);
const harbour :Workerd.Worker = (
  modules = [(name = "local.js", esModule = embed "local.js"), (name = "relay.js", esModule = embed "relay.js")],
  compatibilityDate = "2026-01-01",
  durableObjectNamespaces = [(className = "Harbour", uniqueKey = "harbour", enableSql = true)],
  durableObjectStorage = (inMemory = void),
  bindings = [(name = "HARBOUR", durableObjectNamespace = "Harbour"),
              (name = "GRACE", text = "%d"), (name = "LIFE", text = "%d")]
);
"""

# Cloudflare says from which address a request comes in a header; its engine alone says it elsewhere.
LOCAL = """import harbour from "relay.js";
export { Harbour } from "relay.js";
export default {
  fetch(request, env) {
    const from = new Request(request);
    from.headers.set("CF-Connecting-IP", String(request.cf?.clientIp).replace(/:\\d+$/, ""));
    return harbour.fetch(from, env);
  },
};
"""


def beside(options, folder):
    """The other process: the word that the harbour is open."""
    ctypes.CDLL(None).prctl(1, signal.SIGKILL)  # it ends with the engine
    for _ in range(200):
        try:
            socket.create_connection((options.host, options.port), 1).close()
            break
        except OSError:
            time.sleep(0.05)
    shutil.rmtree(folder, ignore_errors=True)
    print(time.strftime("%H:%M:%S ") + "the harbour is open", flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--host", default="127.0.0.1")
    parser.add_argument("--port", type=int, default=7465)
    parser.add_argument("--stun-port", help="not used")
    parser.add_argument("--quiet", action="store_true", help="as it is")
    parser.add_argument("--grace", type=float, default=0)
    parser.add_argument("--life", type=float, default=0)
    options = parser.parse_args()
    engine = os.environ.get("WORKERD") or shutil.which("workerd")
    if not engine:
        sys.exit("WORKERD must name Cloudflare's engine (npm install workerd)")
    folder = Path(tempfile.mkdtemp(prefix="harbour-"))
    shutil.copy(HERE / "relay.js", folder)
    (folder / "local.js").write_text(LOCAL)
    (folder / "config.capnp").write_text(CONFIG % (options.host, options.port, options.grace * 1000, options.life * 1000))
    if os.fork() == 0:
        beside(options, folder)
        os._exit(0)
    if not os.environ.get("HARBOUR_LOG"):  # its own lines, "Listening on..."
        nowhere = os.open(os.devnull, os.O_WRONLY)
        os.dup2(nowhere, 1)
        os.dup2(nowhere, 2)
    os.execv(engine, [engine, "serve", str(folder / "config.capnp")])


if __name__ == "__main__":
    main()
