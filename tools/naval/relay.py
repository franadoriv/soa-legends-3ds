#!/usr/bin/env python3
"""The harbour: the small relay through which two captains of a naval battle meet (docs/naval-battles.md, "Meeting").

    python3 tools/naval/relay.py [--host ADDRESS] [--port 7465] [--stun-port 7467] [--where] [--quiet]

Python 3.8 or later, nothing else (harbour.cmd and harbour.sh start it, with Docker where there is no Python). Without
--host it listens on every address of the machine. On the consoles the relay is given as HOST:PORT; both captains must
give the same one; --where says which. The connection is plain (ws://), at the path /room.

A captain asks for a room and gets a code of six digits from 0 to 5; the other captain comes in with that code; after
that the relay passes on what one sends to the other. It does not know what the bytes mean, and nothing of the game is
in it. It asks for no names, writes nothing to the disk and logs no addresses and no codes. A room ends when nobody is
in it, and after two hours at most. A captain whose connection drops has two minutes to come back to the same place with
the secret the relay gave out at the start; a relay that was just started again takes such captains back too, although
it remembers nothing.

It also answers STUN binding requests (UDP, --stun-port, 0 for none): "you are at this address and port", which is all
that a direct meeting needs of a service. With it direct meetings can be tried on one machine or in one house.

The messages are described at the top of port/host/naval_link.c. The WebSocket part (RFC 6455) is written out here, so
that the file runs anywhere as it is."""
import argparse
import asyncio
import base64
import collections
import hashlib
import hmac
import secrets
import socket
import struct
import sys
import time

VERSION = 1
STONES = 6            # a code's digits, each 0 to 5
CAPTAINS = 4          # in a room, at most
MESSAGE_MOST = 1100   # bytes
HEADERS_MOST = 4096   # bytes of the WebSocket handshake
GRACE = 120.0         # seconds a captain's place is kept after the connection dropped
LIFE = 2 * 3600.0     # seconds a room lasts
HELLO_WAIT = 10.0     # seconds for the handshake, and again for the first message
SILENCE = 30.0        # seconds without a byte (the consoles say something every five): the connection is dead
CONNECTIONS = 2000    # in all
FROM_ONE_ADDRESS = 32 # connections; some providers put many homes behind one address
ROOMS = 500           # in all. There are 46,656 codes: the more rooms, the easier one is found by guessing
ROOMS_OF_ONE = 32     # opened from one address, so that one alone cannot take them all
WRONG_A_MINUTE = 10   # wrong codes from one address; past that no code is looked at, right or wrong
WRONG_AN_HOUR = 60
RATE, BURST = 300.0, 1000.0                # messages a second from one connection, and how many at once
BYTE_RATE, BYTE_BURST = 256e3, 1024e3      # the same in bytes
BACKLOG = 256 * 1024  # bytes waiting for a captain who does not read: past that the connection is dropped

NO_ROOM, NO_FULL, NO_VERSION, NO_BUSY, NO_PLACE, NO_TIME = 1, 2, 3, 4, 5, 6
LEFT, LOST = 0, 1
ACCEPT = b"258EAFA5-E914-47DA-95CA-C5AB0DC85B11"


class Gone(Exception):
    """The connection is over, or broke the rules."""


class Purse:
    """So many a second, some more at once."""

    def __init__(self, rate, most):
        self.rate, self.most, self.left, self.at = rate, most, most, time.monotonic()

    def take(self, amount):
        """Seconds to wait before going on."""
        now = time.monotonic()
        self.left = min(self.most, self.left + (now - self.at) * self.rate) - amount
        self.at = now
        return -self.left / self.rate if self.left < 0 else 0.0


class WebSocket:
    """One connection, after the handshake: whole binary messages in and out."""

    def __init__(self, reader, writer):
        self.reader, self.writer = reader, writer
        self.over = False

    async def handshake(self):
        try:
            head = await self.reader.readuntil(b"\r\n\r\n")
        except (asyncio.LimitOverrunError, asyncio.IncompleteReadError) as error:
            raise Gone from error
        if len(head) > HEADERS_MOST:
            raise Gone
        lines = head.split(b"\r\n")
        request = lines[0].split(b" ")
        fields = {}
        for line in lines[1:]:
            name, colon, value = line.partition(b":")
            if colon:
                fields[name.strip().lower()] = value.strip()
        if len(request) != 3 or request[0] != b"GET" or not request[2].startswith(b"HTTP/1.1"):
            await self.refuse(b"400 Bad Request")
        if request[1] == b"/":  # what services that host a program like this one look at
            await self.refuse(b"200 OK", b"The harbour is open.\n")
        if request[1] != b"/room":
            await self.refuse(b"404 Not Found")
        if b"origin" in fields:  # a page in somebody's browser, which would search for codes from their address
            await self.refuse(b"403 Forbidden")
        key = fields.get(b"sec-websocket-key", b"")
        if (fields.get(b"upgrade", b"").lower() != b"websocket" or len(key) != 24
                or b"upgrade" not in fields.get(b"connection", b"").lower()
                or fields.get(b"sec-websocket-version") != b"13"):
            await self.refuse(b"400 Bad Request")
        accept = base64.b64encode(hashlib.sha1(key + ACCEPT).digest())
        self.writer.write(b"HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                          b"Sec-WebSocket-Accept: " + accept + b"\r\n\r\n")

    async def refuse(self, status, text=b""):
        self.writer.write(b"HTTP/1.1 " + status + b"\r\nContent-Type: text/plain\r\nConnection: close\r\n"
                          b"Content-Length: " + str(len(text)).encode() + b"\r\n\r\n" + text)
        await self.writer.drain()
        raise Gone

    async def frame(self):
        first, second = await self.reader.readexactly(2)
        size = second & 0x7F
        if size == 126:
            size = struct.unpack(">H", await self.reader.readexactly(2))[0]
        elif size == 127:
            raise Gone
        if first & 0x70 or not second & 0x80 or size > MESSAGE_MOST:
            raise Gone
        mask = await self.reader.readexactly(4)
        data = await self.reader.readexactly(size)
        if size:
            key = (mask * (size // 4 + 1))[:size]
            data = (int.from_bytes(data, "big") ^ int.from_bytes(key, "big")).to_bytes(size, "big")
        return first >> 7, first & 15, data

    async def message(self):
        """The next message, or None for a ping or a pong."""
        whole, pieces = b"", False
        while True:
            last, kind, data = await self.frame()
            if kind >= 8:
                if not last or len(data) > 125 or kind > 10:
                    raise Gone
                if kind == 8:
                    self.send(b"", 8)
                    raise Gone
                if kind == 9:
                    self.send(data, 10)
                if not pieces:
                    return None
                continue
            if kind != (0 if pieces else 2) or len(whole) + len(data) > MESSAGE_MOST:
                raise Gone
            whole += data
            pieces = True
            if last:
                return whole

    def send(self, data, kind=2):
        if self.over or self.writer.transport.is_closing():
            return
        if self.writer.transport.get_write_buffer_size() > BACKLOG:
            self.drop()
            return
        head = bytes((0x80 | kind, len(data))) if len(data) < 126 else struct.pack(">BBH", 0x80 | kind, 126, len(data))
        self.writer.write(head + data)

    def drop(self):
        """At once, whatever is still waiting to go out."""
        self.over = True
        self.writer.transport.abort()


class Captain:
    def __init__(self, token):
        self.token = token
        self.connection = None  # None: away
        self.timer = None       # while away: when the place is given up
        self.spoke = False      # has said anything since coming in (else nobody knows the secret: no place to keep)


class Room:
    def __init__(self, number, code, key, size, address):
        self.number, self.code, self.key, self.size, self.address = number, code, key, size, address
        self.captains = {}  # by slot
        self.left = 0       # bits of the slots whose captain has left
        self.restored = False  # brought back by a captain after the relay was started again
        self.timer = None

    def others(self, slot):
        return [captain.connection for other, captain in self.captains.items() if other != slot and captain.connection]

    def tell(self, slot, letter, *more):
        for connection in self.others(slot):
            connection.send(bytes((VERSION, ord(letter), slot, *more)))

    def answer(self, slot):
        here = sum(1 << other for other, captain in self.captains.items() if captain.connection)
        return (bytes((VERSION, ord("R"), slot)) + self.code.encode() + self.key + self.captains[slot].token
                + bytes((here | self.left << 4,)))


class Harbour:
    def __init__(self, quiet=False, grace=GRACE, life=LIFE):
        self.quiet, self.grace, self.life = quiet, grace, life
        self.rooms = {}
        self.opened = 0
        self.connections = collections.Counter()
        self.wrong = {}  # by address: when each wrong code of the last hour came
        self.started = time.monotonic()

    def log(self, text):
        if not self.quiet:
            print(time.strftime("%H:%M:%S ") + text, flush=True)

    # -- rooms

    def crowded(self, address):
        return (len(self.rooms) >= ROOMS
                or sum(room.address == address for room in self.rooms.values()) >= ROOMS_OF_ONE)

    def open_room(self, code, key, size, address):
        self.opened += 1
        room = self.rooms[code] = Room(self.opened, code, key, size, address)
        room.timer = asyncio.get_running_loop().call_later(self.life, self.close_room, room)
        self.log("room %d is open (%d in all)" % (room.number, len(self.rooms)))
        return room

    def close_room(self, room):
        """Its time is over."""
        for captain in room.captains.values():
            if captain.timer:
                captain.timer.cancel()
            if captain.connection:
                captain.connection.send(bytes((VERSION, ord("n"), NO_TIME)))
                captain.connection.send(b"", 8)
                captain.connection.writer.close()
        room.captains.clear()
        self.forget(room)

    def forget(self, room):
        if self.rooms.get(room.code) is room:
            room.timer.cancel()
            del self.rooms[room.code]
            self.log("room %d is closed (%d left)" % (room.number, len(self.rooms)))

    def leave(self, room, slot, why):
        captain = room.captains.pop(slot)
        if captain.timer:
            captain.timer.cancel()
        room.left |= 1 << slot
        self.log("room %d: captain %d %s" % (room.number, slot, "is lost" if why else "left"))
        room.tell(slot, "g", why)
        if not room.captains:
            self.forget(room)

    def dropped(self, room, slot, connection):
        captain = room.captains.get(slot)
        if not captain or captain.connection is not connection:
            return  # left, or already here again on another connection
        captain.connection = None
        if not captain.spoke:
            self.leave(room, slot, LOST)
            return
        self.log("room %d: captain %d is away" % (room.number, slot))
        room.tell(slot, "a")
        captain.timer = asyncio.get_running_loop().call_later(self.grace, self.leave, room, slot, LOST)

    def enter(self, room, slot, captain, connection):
        captain.connection = connection
        room.left &= ~(1 << slot)
        connection.send(room.answer(slot))
        room.tell(slot, "h")

    # -- codes that do not fit

    def guessing(self, address):
        now = time.monotonic()
        times = self.wrong.get(address)
        while times and now - times[0] > 3600:
            times.popleft()
        if not times:
            self.wrong.pop(address, None)
            return False
        return len(times) >= WRONG_AN_HOUR or sum(now - at < 60 for at in times) >= WRONG_A_MINUTE

    def guessed(self, address):
        if len(self.wrong) > 10000:  # addresses that have not come again for an hour
            now = time.monotonic()
            self.wrong = {a: times for a, times in self.wrong.items() if now - times[-1] < 3600}
        self.wrong.setdefault(address, collections.deque(maxlen=WRONG_AN_HOUR)).append(time.monotonic())

    # -- what a captain says first: a place (room, slot), or the reason why not

    def host(self, message, address):
        if len(message) != 3 or not 2 <= message[2] <= CAPTAINS:
            return NO_VERSION
        if self.crowded(address):
            return NO_BUSY
        while True:
            code = "".join(str(secrets.randbelow(6)) for _ in range(STONES))
            if code not in self.rooms:
                break
        room = self.open_room(code, secrets.token_bytes(16), message[2], address)
        room.captains[0] = Captain(secrets.token_bytes(16))
        return room, 0

    def join(self, message, address):
        if len(message) != 2 + STONES:
            return NO_VERSION
        if self.guessing(address):
            return NO_BUSY
        room = self.rooms.get(message[2:].decode("latin-1"))
        if not room:
            self.guessed(address)
            return NO_ROOM
        for slot in range(room.size):
            if slot not in room.captains:
                room.captains[slot] = Captain(secrets.token_bytes(16))
                return room, slot
        return NO_FULL

    def back(self, message, address):
        if len(message) != 4 + STONES + 32 or message[2] >= CAPTAINS or not 2 <= message[3] <= CAPTAINS:
            return NO_VERSION
        slot, code = message[2], message[4:4 + STONES].decode("latin-1")
        key, token = message[4 + STONES:20 + STONES], message[20 + STONES:]
        if self.guessing(address):
            return NO_BUSY
        room = self.rooms.get(code)
        if not room:
            # A relay started again: for as long as places are kept, the captains bring their rooms back themselves.
            if time.monotonic() - self.started > self.grace + 30 or any(c not in "012345" for c in code):
                return NO_PLACE
            if self.crowded(address):
                return NO_BUSY
            room = self.open_room(code, key, message[3], address)
            room.restored = True
        if not hmac.compare_digest(room.key, key):
            self.guessed(address)
            return NO_PLACE
        captain = room.captains.get(slot)
        if not captain:
            if not room.restored or room.left >> slot & 1:
                return NO_PLACE
            captain = room.captains[slot] = Captain(token)
            captain.spoke = True
        elif not hmac.compare_digest(captain.token, token):
            self.guessed(address)
            return NO_PLACE
        if captain.timer:
            captain.timer.cancel()
            captain.timer = None
        if captain.connection:  # the old one is dead and the relay has not noticed
            old, captain.connection = captain.connection, None
            old.drop()
            room.tell(slot, "a")
        return room, slot

    # -- a connection

    async def first(self, connection):
        while True:
            message = await connection.message()
            if message is not None:
                return message

    async def captain(self, connection, address):
        await asyncio.wait_for(connection.handshake(), HELLO_WAIT)
        message = await asyncio.wait_for(self.first(connection), HELLO_WAIT)
        letter = message[1:2]
        if message[:1] != bytes((VERSION,)) or letter not in (b"H", b"J", b"B"):
            place = NO_VERSION
        else:
            place = {b"H": self.host, b"J": self.join, b"B": self.back}[letter](message, address)
        if isinstance(place, int):
            connection.send(bytes((VERSION, ord("n"), place)))
            connection.send(b"", 8)
            return
        room, slot = place
        captain = room.captains[slot]
        self.log("room %d: captain %d %s" % (room.number, slot, "is back" if letter == b"B" else "came"))
        self.enter(room, slot, captain, connection)
        count, size = Purse(RATE, BURST), Purse(BYTE_RATE, BYTE_BURST)
        try:
            while True:
                message = await asyncio.wait_for(connection.message(), SILENCE)
                if captain.connection is not connection:
                    return
                captain.spoke = True
                # Too fast: it is read later, and TCP makes the sender wait. Nothing is thrown away.
                wait = max(count.take(1), size.take(len(message or b"")))
                if wait > 0:
                    await asyncio.sleep(wait)
                    if captain.connection is not connection:
                        return
                if message is None:
                    continue
                if message[:2] == bytes((VERSION, ord("L"))):
                    self.leave(room, slot, LEFT)
                    return
                if len(message) < 4 or message[:2] != bytes((VERSION, ord("S"))):
                    raise Gone
                other = room.captains.get(message[2])
                if other and other.connection and message[2] != slot:
                    other.connection.send(bytes((VERSION, ord("f"), slot)) + message[3:])
        finally:
            self.dropped(room, slot, connection)

    async def connected(self, reader, writer):
        address = (writer.get_extra_info("peername") or ("?",))[0]
        if self.connections[address] >= FROM_ONE_ADDRESS or sum(self.connections.values()) >= CONNECTIONS:
            writer.transport.abort()
            return
        self.connections[address] += 1
        connection = WebSocket(reader, writer)
        try:
            raw = writer.get_extra_info("socket")
            if raw is not None:
                raw.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            await self.captain(connection, address)
        except (Gone, OSError, asyncio.IncompleteReadError, asyncio.TimeoutError):
            pass
        finally:
            self.connections[address] -= 1
            if not self.connections[address]:
                del self.connections[address]
            writer.close()


class Stun(asyncio.DatagramProtocol):
    """RFC 5389, the binding request only."""

    def connection_made(self, transport):
        self.transport = transport

    def datagram_received(self, data, address):
        if len(data) < 20 or len(data) > 600:
            return
        kind, size, cookie = struct.unpack(">HHI", data[:8])
        if kind != 0x0001 or cookie != 0x2112A442 or size != len(data) - 20:
            return
        ip = struct.unpack(">I", socket.inet_aton(address[0]))[0] ^ cookie
        mapped = struct.pack(">HHBBHI", 0x0020, 8, 0, 1, address[1] ^ (cookie >> 16), ip)
        self.transport.sendto(struct.pack(">HHI", 0x0101, len(mapped), cookie) + data[8:20] + mapped, address)


def own_address():
    """This machine's address on its network, or None. Nothing is sent: only the way there is asked of the system."""
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        try:
            s.connect(("192.0.2.1", 9))  # an address nobody has (RFC 5737)
            return s.getsockname()[0]
        except OSError:
            return None


def outer_address(server=("stun.l.google.com", 19302)):
    """The address this house has on the internet, or None: asked of the STUN server the consoles ask too."""
    ask = struct.pack(">HHI", 1, 0, 0x2112A442) + secrets.token_bytes(12)
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
        s.settimeout(1)
        for _ in range(3):
            try:
                s.sendto(ask, server)
                data = s.recv(600)
            except OSError:
                continue
            at = 20
            while data[:2] == b"\1\1" and data[8:20] == ask[8:] and at + 12 <= len(data):
                kind, size = struct.unpack(">HH", data[at:at + 4])
                if kind == 0x0020:
                    return socket.inet_ntoa(struct.pack(">I", struct.unpack(">I", data[at + 8:at + 12])[0] ^ 0x2112A442))
                at += 4 + (size + 3 & ~3)
    return None


def where(port, lan):
    """What to tell the two consoles."""
    lan, outside = lan or own_address(), outer_address()
    print("Both games need the same address of this harbour (README.md, \"Your own harbour\"):")
    if lan:
        print("  two consoles on this network:  %s:%d" % (lan, port))
    if outside and outside != lan:
        print("  over the internet:             %s:%d" % (outside, port))
        print("      once your router forwards TCP port %d to %s" % (port, lan or "this computer"))
    elif outside:
        print("  over the internet the same one: this computer has an address of its own there")
    else:
        print("  over the internet: not known, the internet did not answer")
    print("Keep this window open while you play. Ctrl+C closes the harbour.", flush=True)


async def serve(options):
    harbour = Harbour(options.quiet, options.grace, options.life)
    server = await asyncio.start_server(harbour.connected, options.host, options.port, family=socket.AF_INET,
                                        limit=HEADERS_MOST, reuse_address=True)
    if options.stun_port:
        await asyncio.get_running_loop().create_datagram_endpoint(
            Stun, local_addr=(options.host or "0.0.0.0", options.stun_port), family=socket.AF_INET)
    harbour.log("the harbour is open on TCP port %d%s" % (
        options.port, ", STUN on UDP port %d" % options.stun_port if options.stun_port else ""))
    if options.where:
        await asyncio.get_running_loop().run_in_executor(None, where, options.port, options.lan)
    async with server:
        await server.serve_forever()


def main():
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--host", help="the address to listen on (default: all of this machine's)")
    parser.add_argument("--port", type=int, default=7465, help="TCP, for the rooms (default: %(default)s)")
    parser.add_argument("--stun-port", type=int, default=7467, help="UDP, 0 for none (default: %(default)s)")
    parser.add_argument("--where", action="store_true", help="say at which addresses the consoles find it (asks a public "
                        "STUN server for the one on the internet)")
    parser.add_argument("--lan", help="this machine's address on its network, where it cannot see it (in a container)")
    parser.add_argument("--quiet", action="store_true", help="log nothing")
    parser.add_argument("--grace", type=float, default=GRACE, help=argparse.SUPPRESS)  # for the tests
    parser.add_argument("--life", type=float, default=LIFE, help=argparse.SUPPRESS)
    try:
        asyncio.run(serve(parser.parse_args()))
    except KeyboardInterrupt:
        pass
    except OSError as error:
        sys.exit("the harbour cannot open: %s" % error)


if __name__ == "__main__":
    main()
