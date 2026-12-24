/* The harbour as a Cloudflare Worker: tools/naval/relay.py's rooms, message for message, on a free account, with no
 * machine to keep running (docs/naval-battles.md, "The harbour"). The messages are described at the top of
 * port/host/naval_link.c; what the bytes that go through mean, it does not know.
 *
 * One Durable Object holds every room, in memory only: nothing is stored, and no address, code or name is logged. When
 * Cloudflare starts it again (a new version, a machine of theirs going down) the captains bring their rooms back
 * themselves, as with relay.py. One object awake all day takes 10,800 GB-s of the 13,000 a free account has each day;
 * when nobody is in it, it sleeps. Past a free account's day (100,000 requests, 20 messages counting as one) Cloudflare
 * answers with an error until midnight UTC, and charges nothing.
 *
 * What differs from relay.py: Cloudflare answers a captain's pings itself and they are not seen here, so silence only
 * counts while somebody else is in the room (two who are linked say something every four seconds); and a captain who
 * sends too fast is dropped, since a Worker cannot make the sender wait. */

const VERSION = 1;
const STONES = 6;               // a code's digits, each 0 to 5
const CAPTAINS = 4;             // in a room, at most
const MESSAGE_MOST = 1100;      // bytes
const GRACE = 120e3;            // milliseconds a captain's place is kept after the connection dropped
const LIFE = 2 * 3600e3;        // a room lasts
const HELLO_WAIT = 10e3;        // for the first message
const SILENCE = 30e3;
const SETTLED = 1e3;            // a captain connected for so long has had the answer
const SWEEP = 1e3;              // between two looks at what has run out
const CONNECTIONS = 1000;       // in all
const FROM_ONE_ADDRESS = 32;    // connections; some providers put many homes behind one address
const ROOMS = 500;              // in all
const ROOMS_OF_ONE = 32;        // opened from one address
const WRONG_A_MINUTE = 10;      // wrong codes from one address
const WRONG_AN_HOUR = 60;
const RATE = 60, BURST = 1000;  // messages a second from one connection, and how many at once

const NO_ROOM = 1, NO_FULL = 2, NO_VERSION = 3, NO_BUSY = 4, NO_PLACE = 5, NO_TIME = 6;
const LEFT = 0, LOST = 1;

const letter = (text) => text.charCodeAt(0);
const text = (bytes) => String.fromCharCode(...bytes);
const random = (count) => crypto.getRandomValues(new Uint8Array(count));

/** Whether two secrets are the same, in a time that does not say where they differ. */
function same(a, b) {
  let other = a.length ^ b.length;
  for (let i = 0; i < a.length; i++) other |= a[i] ^ b[i];
  return other === 0;
}

function newCode() {
  let code = "";
  while (code.length < STONES) {
    const [byte] = random(1);
    if (byte < 252) code += byte % 6;  // 252: the last whole six
  }
  return code;
}

/** An address as the limits count it: a home has a whole /64 of the long ones. */
function home(request) {
  const address = request.headers.get("CF-Connecting-IP") || "?";
  return address.includes(":") ? address.split(":").slice(0, 4).join(":") : address;
}

export default {
  async fetch(request, env) {
    const path = new URL(request.url).pathname;
    if (path === "/") return new Response("The harbour is open.\n");
    if (path !== "/room") return new Response(null, { status: 404 });
    // a page in somebody's browser, which would search for codes from their address
    if (request.headers.has("Origin")) return new Response(null, { status: 403 });
    if ((request.headers.get("Upgrade") || "").toLowerCase() !== "websocket") return new Response(null, { status: 400 });
    return env.HARBOUR.get(env.HARBOUR.idFromName("harbour")).fetch(request);
  },
};

export class Harbour {
  constructor(state, env) {
    this.grace = Number(env.GRACE) || GRACE;  // set only by the tests
    this.life = Number(env.LIFE) || LIFE;
    this.rooms = new Map();        // by code
    this.connections = new Set();
    this.wrong = new Map();        // by address: when each wrong code of the last hour came
    this.started = Date.now();
    this.sweeping = null;
  }

  async fetch(request) {
    const address = home(request);
    let from = 0;
    for (const other of this.connections) from += other.address === address;
    if (from >= FROM_ONE_ADDRESS || this.connections.size >= CONNECTIONS) return new Response(null, { status: 503 });
    const [theirs, ours] = Object.values(new WebSocketPair());
    const now = Date.now();
    const connection = { socket: ours, address, room: null, slot: 0, came: now, settled: now, heard: now, left: BURST, over: false };
    ours.binaryType = "arraybuffer";
    ours.accept();
    this.connections.add(connection);
    ours.addEventListener("message", (event) => {
      try {
        this.message(connection, event.data);
      } catch (error) {
        console.error(error.stack);
        this.drop(connection);
      }
    });
    ours.addEventListener("close", () => this.drop(connection));
    ours.addEventListener("error", () => this.drop(connection));
    this.sweeping ??= setInterval(() => this.sweep(), Math.min(SWEEP, this.grace / 4));
    return new Response(null, { status: 101, webSocket: theirs });
  }

  /* -- a connection */

  send(connection, ...parts) {
    if (connection.over) return;
    const bytes = new Uint8Array(parts.reduce((sum, part) => sum + (part.length ?? 1), 0));
    let at = 0;
    for (const part of parts) {
      if (part.length === undefined) bytes[at++] = part;
      else bytes.set(part, at), at += part.length;
    }
    try {
      connection.socket.send(bytes);
    } catch {
      this.drop(connection);
    }
  }

  /** The connection is over; the captain's place is kept for a while. */
  drop(connection) {
    if (connection.over) return;
    connection.over = true;
    this.connections.delete(connection);
    try {
      connection.socket.close(1000);
    } catch {
      // closed already
    }
    const { room, slot } = connection, captain = room?.captains.get(slot);
    if (captain?.connection !== connection) return;  // left, or here again on another connection
    captain.connection = null;
    // gone before it had the answer: nobody knows the secret, so there is no place to keep
    if (!captain.spoke && Date.now() - connection.settled < SETTLED) {
      this.leave(room, slot, LOST);
      return;
    }
    captain.away = Date.now();
    this.tell(room, slot, letter("a"));
  }

  refuse(connection, why) {
    this.send(connection, VERSION, letter("n"), why);
    this.drop(connection);
  }

  message(connection, data) {
    if (connection.over) return;
    if (typeof data === "string" || data.byteLength > MESSAGE_MOST) return this.drop(connection);
    const bytes = new Uint8Array(data), now = Date.now();
    connection.left = Math.min(BURST, connection.left + (now - connection.heard) * RATE / 1000) - 1;
    connection.heard = now;
    if (connection.left < 0) return this.drop(connection);
    if (!connection.room) return this.first(connection, bytes);
    const { room, slot } = connection;
    room.captains.get(slot).spoke = true;
    if (bytes[0] === VERSION && bytes[1] === letter("L")) {
      this.leave(room, slot, LEFT);
      return this.drop(connection);
    }
    if (bytes.length < 4 || bytes[0] !== VERSION || bytes[1] !== letter("S")) return this.drop(connection);
    const other = room.captains.get(bytes[2]);
    if (other?.connection && bytes[2] !== slot) {
      this.send(other.connection, VERSION, letter("f"), slot, bytes.subarray(3));
    }
  }

  /* -- what a captain says first: a place [room, slot], or the reason why not */

  first(connection, bytes) {
    const ask = { H: this.host, J: this.join, B: this.back }[text(bytes.subarray(1, 2))];
    const place = bytes[0] === VERSION && ask ? ask.call(this, bytes, connection.address) : NO_VERSION;
    if (typeof place === "number") return this.refuse(connection, place);
    const [room, slot] = place, captain = room.captains.get(slot);
    connection.room = room;
    connection.slot = slot;
    connection.settled = Date.now();
    captain.connection = connection;
    room.left &= ~(1 << slot);
    let here = 0;
    for (const [other, { connection: theirs }] of room.captains) here |= theirs ? 1 << other : 0;
    this.send(connection, VERSION, letter("R"), slot, Uint8Array.from(room.code, letter), room.key, captain.token,
              here | room.left << 4);
    this.tell(room, slot, letter("h"));
  }

  host(bytes, address) {
    if (bytes.length !== 3 || bytes[2] < 2 || bytes[2] > CAPTAINS) return NO_VERSION;
    if (this.crowded(address)) return NO_BUSY;
    let code;
    do code = newCode(); while (this.rooms.has(code));
    const room = this.open(code, random(16), bytes[2], address);
    room.captains.set(0, this.captain(random(16)));
    return [room, 0];
  }

  join(bytes, address) {
    if (bytes.length !== 2 + STONES) return NO_VERSION;
    if (this.guessing(address)) return NO_BUSY;
    const room = this.rooms.get(text(bytes.subarray(2)));
    if (!room) {
      this.guessed(address);
      return NO_ROOM;
    }
    for (let slot = 0; slot < room.size; slot++) {
      if (room.captains.has(slot)) continue;
      room.captains.set(slot, this.captain(random(16)));
      return [room, slot];
    }
    return NO_FULL;
  }

  back(bytes, address) {
    const slot = bytes[2], size = bytes[3], code = text(bytes.subarray(4, 4 + STONES));
    if (bytes.length !== 4 + STONES + 32 || slot >= CAPTAINS || size < 2 || size > CAPTAINS) return NO_VERSION;
    const key = bytes.slice(4 + STONES, 20 + STONES), token = bytes.slice(20 + STONES);
    if (this.guessing(address)) return NO_BUSY;
    let room = this.rooms.get(code);
    if (!room) {
      // Started again: for as long as places are kept, the captains bring their rooms back themselves.
      if (Date.now() - this.started > this.grace + 30e3 || !/^[0-5]+$/.test(code)) return NO_PLACE;
      if (this.crowded(address)) return NO_BUSY;
      room = this.open(code, key, size, address);
      room.restored = true;
    }
    if (!same(room.key, key)) {
      this.guessed(address);
      return NO_PLACE;
    }
    let captain = room.captains.get(slot);
    if (!captain) {
      if (!room.restored || room.left >> slot & 1) return NO_PLACE;
      captain = this.captain(token);
      captain.spoke = true;
      room.captains.set(slot, captain);
    } else if (!same(captain.token, token)) {
      this.guessed(address);
      return NO_PLACE;
    }
    if (captain.connection) this.drop(captain.connection);  // it is dead and nobody has noticed
    return room.captains.has(slot) ? [room, slot] : NO_PLACE;
  }

  /* -- rooms */

  captain(token) {
    return { token, connection: null, away: Date.now(), spoke: false };
  }

  crowded(address) {
    let of = 0;
    for (const room of this.rooms.values()) of += room.address === address;
    return this.rooms.size >= ROOMS || of >= ROOMS_OF_ONE;
  }

  open(code, key, size, address) {
    const room = { code, key, size, address, captains: new Map(), left: 0, restored: false, opened: Date.now() };
    this.rooms.set(code, room);
    return room;
  }

  tell(room, slot, what, ...more) {
    for (const [other, captain] of room.captains) {
      if (other !== slot && captain.connection) this.send(captain.connection, VERSION, what, slot, ...more);
    }
  }

  leave(room, slot, why) {
    if (!room.captains.delete(slot)) return;
    room.left |= 1 << slot;
    this.tell(room, slot, letter("g"), why);
    if (!room.captains.size && this.rooms.get(room.code) === room) this.rooms.delete(room.code);
  }

  /* -- codes that do not fit */

  guessing(address) {
    const now = Date.now(), times = (this.wrong.get(address) || []).filter((at) => now - at < 3600e3);
    if (times.length) this.wrong.set(address, times);
    else this.wrong.delete(address);
    return times.length >= WRONG_AN_HOUR || times.filter((at) => now - at < 60e3).length >= WRONG_A_MINUTE;
  }

  guessed(address) {
    if (this.wrong.size > 10000) this.wrong.clear();
    this.wrong.set(address, [...(this.wrong.get(address) || []), Date.now()]);
  }

  /* -- what has run out */

  sweep() {
    const now = Date.now();
    for (const connection of [...this.connections]) {
      const { room, slot } = connection;
      const company = room && [...room.captains].some(([other, captain]) => other !== slot && captain.connection);
      if (room ? company && now - connection.heard > SILENCE : now - connection.came > HELLO_WAIT) this.drop(connection);
    }
    for (const room of [...this.rooms.values()]) {
      if (now - room.opened > this.life) {
        const captains = [...room.captains.values()];
        room.captains.clear();
        this.rooms.delete(room.code);
        for (const { connection } of captains) if (connection) this.refuse(connection, NO_TIME);
        continue;
      }
      for (const [slot, captain] of [...room.captains]) {
        if (!captain.connection && now - captain.away > this.grace) this.leave(room, slot, LOST);
      }
    }
    if (!this.connections.size && !this.rooms.size) {  // nothing to look after: it may sleep
      clearInterval(this.sweeping);
      this.sweeping = null;
    }
  }
}
