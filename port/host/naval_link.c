/* The link between two captains (naval_link.h; docs/naval-battles.md, "Meeting"). Host code without anything of the
 * game's; the only thing of the port it looks for is port_log, and it does without (tools/naval/test_link.sh builds it
 * alone).
 *
 * Three layers:
 *   - the session: packets of its own that make messages arrive once and in order. The same for all three ways.
 *   - what carries the packets: UDP for the direct and the local way (naval_carrier.h), the relay for the harbour room.
 *   - the meeting: how the two find each other, different in each way; it ends when both have heard each other.
 *
 * PACKETS (little-endian). "NV", version, kind, a check of 8 bytes, then by kind:
 *   HELLO     my id 8, your id as I heard it 8 (0: not yet), what I am looking for 8, host 0 or guest 1, the way, 0 0
 *   REFUSED   your id 8: this host has its rival already (or, in another version, "I speak version N")
 *   ANNOUNCE  a host near: its id 8, what a guest must be looking for 8, the way, 0 0 0, the name 24
 *   ALIVE     the next message number I wait for 4, which of the 16 after it are here 2, how many more I can take 1, 0,
 *             my clock 4, your clock as last heard 4, how long ago that was 2, 0 0
 *   DATA      the same, then the message's number 4 and its bytes
 *   BYE       as ALIVE
 * An id is 64 random bits made for each link. "What I am looking for" is a digest of the code that was entered (local:
 * the host's id), so that a host does not take a packet meant for another room. The check is SipHash-2-4 of the packet:
 * for the first three with a key that everybody has, which only weeds out stray packets; for the rest with the two ids
 * as the key and the sender's side in it, so that somebody who does not see the packets cannot make one that is taken,
 * and one's own packets sent back are not taken either. It is no protection from somebody on the way, who sees the ids.
 *
 * Meeting: the guest says HELLO again and again to every address where the host could be; the host answers each with a
 * HELLO that holds the guest's id, and keeps nothing; a guest who sends the host's id back has heard the host from the
 * address it says it is at, and is the rival. No answer is longer than what it answers.
 *
 * THE RELAY (tools/naval/relay.py) speaks WebSocket over plain TCP, one binary frame a message: its version (1), a
 * letter, the rest by letter:
 *   to it:    H captains                        a room, please, for so many (2 to 4)
 *             J code[6]                         let me into that room
 *             B slot captains code[6] room[16] token[16]    here I am again, after the connection dropped
 *             S slot bytes...                   to that captain
 *             L                                 I leave
 *   from it:  R slot code[6] room[16] token[16] who      you are in, as captain `slot`; `who`: bits 0 to 3 the captains
 *                                                       connected now, bits 4 to 7 those who left for good
 *             h slot / a slot                   that captain came (or came back) / is not connected now
 *             g slot why                        that captain is gone: 0 left, 1 did not come back in time
 *             f slot bytes...                   from that captain
 *             n why                             no (RELAY_NO_... below)
 * Inside S and f travel the session's packets, so message numbers go from end to end: what was on its way through a
 * connection that dropped is sent again when the captain is back, and nothing twice. `room` and `token` are secrets:
 * with them a captain gets the same place back, also from a relay that was started again and knows nothing any more. */
#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif
#include "naval_link.h"

#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <unistd.h>
#ifdef __3DS__
#include <3ds.h>
#else
#include <pthread.h>
#include <time.h>
#endif

#include "naval_carrier.h"

/* The port's log, when the program has one. No address, code or name goes into it: players publish their logs. */
void port_log(const char *format, ...) __attribute__((weak, format(printf, 1, 2)));
#define SAY(...)                                               \
    do {                                                       \
        if (port_log) port_log("naval link: " __VA_ARGS__);    \
    } while (0)

#define LINK_VERSION 1  /* of the packets between captains */
#define RELAY_VERSION 1 /* of what is said to the relay */
#define NEAR_PORT 7466  /* where a searching console hears the hosts near */
#define SERVICE_HOST 128

/* All times in milliseconds. LONG: those the test program shortens (NAVAL_LINK_TEST). */
#ifdef NAVAL_LINK_TEST
static unsigned test_percent = 100;
#define LONG(ms) ((uint32_t)(ms) * test_percent / 100)
#else
#define LONG(ms) ((uint32_t)(ms))
#endif
#define HELLO_EVERY 150
#define HELLO_EVERY_ROOM 500       /* nothing gets lost there */
#define CROSS_AFTER 4000           /* joining directly, unheard for so long: the host needs the guest's code too */
#define UNREACHED_DIRECT 60000
#define UNREACHED_ROOM 120000      /* the relay keeps an absent host's place for so long */
#define UNREACHED_LOCAL 10000
#define REPEAT_FIRST 200           /* a message not acknowledged goes again after this, then ever slower */
#define REPEAT_FIRST_ROOM 3000     /* TCP repeats by itself; this is for what a dropped connection swallowed */
#define REPEAT_MOST 2000
#define ALIVE_EVERY 1000           /* also keeps the routers' doors open */
#define ALIVE_EVERY_ROOM 4000
#define AWAY_AFTER 5000
#define AWAY_AFTER_ROOM 12000
#define LOST_AFTER 120000
#define STUN_EVERY 500
#define STUN_GIVE_UP 5000
#define STUN_KEEP 15000            /* routers forget a UDP port after 30 seconds or more of silence */
#define LOOKUP_GIVE_UP 8000
#define CONNECT_GIVE_UP 10000
#define PING_AFTER 5000            /* the relay unheard for so long: a WebSocket ping */
#define RELAY_SILENT 15000         /* and for so long: the connection is taken as dead */
#define ANNOUNCE_EVERY 500
#define NEAR_FORGET 3000
#define BYE_EVERY 100
#define BYE_TIMES 5
#define LEAVE_WAIT 2000

enum { KIND_HELLO = 1, KIND_REFUSED, KIND_ANNOUNCE, KIND_ALIVE, KIND_DATA, KIND_BYE };
enum { HEAD_BYTES = 12, REFUSED_BYTES = 20, HELLO_BYTES = 40, ANNOUNCE_BYTES = 56, ALIVE_BYTES = 32, DATA_HEAD = 36 };
enum { RELAY_NO_ROOM = 1, RELAY_NO_FULL, RELAY_NO_VERSION, RELAY_NO_BUSY, RELAY_NO_PLACE, RELAY_NO_TIME };

#define WINDOW 16       /* messages kept each way; also the bits of an acknowledgement */
#define ROOM_CAPTAINS 2 /* this link is between two; the relay's rooms take four */

/* -- bytes ------------------------------------------------------------------------------------------------ */

static uint16_t get16(const uint8_t *p) { return (uint16_t)(p[0] | p[1] << 8); }
static uint32_t get32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint64_t get64(const uint8_t *p) { return get32(p) | (uint64_t)get32(p + 4) << 32; }
static uint16_t net16(const uint8_t *p) { return (uint16_t)(p[0] << 8 | p[1]); }
static uint32_t net32(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static void put16(uint8_t *p, uint32_t value) { p[0] = (uint8_t)value, p[1] = (uint8_t)(value >> 8); }
static void put32(uint8_t *p, uint32_t value) { put16(p, value), put16(p + 2, value >> 16); }
static void put64(uint8_t *p, uint64_t value) { put32(p, (uint32_t)value), put32(p + 4, (uint32_t)(value >> 32)); }

/* -- hashes ----------------------------------------------------------------------------------------------- */

#define TURN64(x, n) ((x) << (n) | (x) >> (64 - (n)))

static void sip_round(uint64_t v[4])
{
    v[0] += v[1], v[1] = TURN64(v[1], 13) ^ v[0], v[0] = TURN64(v[0], 32);
    v[2] += v[3], v[3] = TURN64(v[3], 16) ^ v[2];
    v[0] += v[3], v[3] = TURN64(v[3], 21) ^ v[0];
    v[2] += v[1], v[1] = TURN64(v[1], 17) ^ v[2], v[2] = TURN64(v[2], 32);
}

/* SipHash-2-4 (Aumasson and Bernstein). */
static uint64_t siphash(uint64_t k0, uint64_t k1, const void *data, unsigned size)
{
    const uint8_t *p = data;
    uint64_t v[4] = {k0 ^ 0x736f6d6570736575ull, k1 ^ 0x646f72616e646f6dull, k0 ^ 0x6c7967656e657261ull,
                     k1 ^ 0x7465646279746573ull};
    uint64_t word = (uint64_t)size << 56;
    unsigned i;

    for (; size >= 8; p += 8, size -= 8) {
        uint64_t m = get64(p);
        v[3] ^= m;
        sip_round(v), sip_round(v);
        v[0] ^= m;
    }
    for (i = 0; i < size; i++) word |= (uint64_t)p[i] << (8 * i);
    v[3] ^= word;
    sip_round(v), sip_round(v);
    v[0] ^= word;
    v[2] ^= 0xFF;
    for (i = 0; i < 4; i++) sip_round(v);
    return v[0] ^ v[1] ^ v[2] ^ v[3];
}

#define TURN32(x, n) ((x) << (n) | (x) >> (32 - (n)))

/* SHA-1 of a short text (at most 119 bytes), which the WebSocket handshake asks for (RFC 6455, 4.2.2). */
static void sha1_short(const char *text, uint8_t out[20])
{
    uint32_t h[5] = {0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0};
    uint8_t blocks[128];
    unsigned size = (unsigned)strlen(text), bytes, at, i;

    if (size > 119) size = 119;
    bytes = size < 56 ? 64 : 128;
    memset(blocks, 0, sizeof blocks);
    memcpy(blocks, text, size);
    blocks[size] = 0x80;
    blocks[bytes - 2] = (uint8_t)(size * 8 >> 8), blocks[bytes - 1] = (uint8_t)(size * 8);
    for (at = 0; at < bytes; at += 64) {
        uint32_t w[80], a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
        for (i = 0; i < 16; i++) w[i] = net32(blocks + at + 4 * i);
        for (; i < 80; i++) w[i] = TURN32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
        for (i = 0; i < 80; i++) {
            uint32_t f = i < 20 ? (b & c) | (~b & d) : i >= 40 && i < 60 ? (b & c) | (b & d) | (c & d) : b ^ c ^ d;
            uint32_t k = i < 20 ? 0x5A827999 : i < 40 ? 0x6ED9EBA1 : i < 60 ? 0x8F1BBCDC : 0xCA62C1D6;
            uint32_t next = TURN32(a, 5) + f + e + k + w[i];
            e = d, d = c, c = TURN32(b, 30), b = a, a = next;
        }
        h[0] += a, h[1] += b, h[2] += c, h[3] += d, h[4] += e;
    }
    for (i = 0; i < 20; i++) out[i] = (uint8_t)(h[i / 4] >> (24 - 8 * (i % 4)));
}

/* `out` takes 4 characters for each 3 bytes begun, and the final 0. */
static void base64(const uint8_t *data, unsigned size, char *out)
{
    static const char letters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    unsigned i, k;
    for (i = 0; i < size; i += 3) {
        uint32_t three = (uint32_t)data[i] << 16;
        if (i + 1 < size) three |= (uint32_t)data[i + 1] << 8;
        if (i + 2 < size) three |= data[i + 2];
        for (k = 0; k < 4; k++) *out++ = i + k > size ? '=' : letters[three >> (18 - 6 * k) & 63];
    }
    *out = '\0';
}

/* -- luck ------------------------------------------------------------------------------------------------- */

static uint64_t random_key[2], random_count;

/* The ids are the only secret of a direct link, so they must not be guessed from the time the console was started. On
 * the 3DS the system's generator is behind ssl:C, which an installed title may only use when its rsf lists it; the
 * clock's low bits over a few short sleeps, the time and the console's address are mixed in either way. */
static void random_start(void)
{
    uint8_t pool[64];
    memset(pool, 0, sizeof pool);
#ifdef __3DS__
    {
        unsigned i;
        if (R_SUCCEEDED(sslcInit(0))) {
            if (R_FAILED(sslcGenerateRandomData(pool, 32))) SAY("no random numbers from the system: the clock's");
            sslcExit();
        } else {
            SAY("no random numbers from the system: the clock's");
        }
        put64(pool + 32, osGetTime());
        put64(pool + 40, (uint64_t)(uint32_t)gethostid() << 32 | (uint32_t)(uintptr_t)&pool);
        for (i = 0; i < 16; i++) {
            uint64_t tick = svcGetSystemTick();
            put64(pool + 48, siphash(get64(pool + 48), tick, pool, sizeof pool));
            put64(pool + 56, tick);
            random_key[0] = siphash(random_key[0], 1, pool, sizeof pool);
            svcSleepThread(50000);
        }
    }
#else
    {
        int file = open("/dev/urandom", O_RDONLY);
        struct timespec now;
        if (file < 0 || read(file, pool, 32) != 32) SAY("no random numbers from the system: the clock's");
        if (file >= 0) close(file);
        clock_gettime(CLOCK_REALTIME, &now);
        put64(pool + 32, (uint64_t)now.tv_sec << 30 ^ (uint64_t)now.tv_nsec);
        put32(pool + 40, (uint32_t)getpid());
    }
#endif
    random_key[0] = siphash(random_key[0], 2, pool, sizeof pool);
    random_key[1] = siphash(random_key[0], 3, pool, sizeof pool);
}

static uint64_t random64(void)
{
    uint8_t count[8];
    if (!random_count) random_start();
    put64(count, ++random_count);
    return siphash(random_key[0], random_key[1], count, sizeof count);
}

static void random_bytes(uint8_t *out, unsigned size)
{
    unsigned i;
    uint64_t value = 0;
    for (i = 0; i < size; i++, value >>= 8) {
        if (i % 8 == 0) value = random64();
        out[i] = (uint8_t)value;
    }
}

/* -- the network of this machine -------------------------------------------------------------------------- */

#ifdef __3DS__
int port_3ds_sockets(void); /* sys_3ds.c: socInit, once in the program whoever asks first (the debugging server does at
                             * the start; with SOAL_REMOTE=0, this file) */
#endif

/* Whether there is a network at all. On the 3DS gethostid is the console's address, 0 or all ones without Wi-Fi. */
static int network_up(void)
{
#ifdef __3DS__
    uint32_t address;
    if (!port_3ds_sockets()) return 0;
    address = ntohl((uint32_t)gethostid());
    return address != 0 && address != 0xFFFFFFFFu && address >> 24 != 127;
#else
    return 1;
#endif
}

static int not_blocking(int socket)
{
    int flags = fcntl(socket, F_GETFL, 0);
    return flags >= 0 && fcntl(socket, F_SETFL, flags | O_NONBLOCK) == 0;
}

static void address_of(struct sockaddr_in *address, uint32_t ip, uint16_t port)
{
    memset(address, 0, sizeof *address);
    address->sin_family = AF_INET;
    address->sin_port = htons(port);
    address->sin_addr.s_addr = htonl(ip);
}

/* "192.168.0.1", nothing else: a name goes to the lookup below. */
static int numeric_address(const char *text, uint32_t *ip)
{
    unsigned part, digits;
    *ip = 0;
    for (part = 0; part < 4; part++) {
        unsigned value = 0;
        for (digits = 0; *text >= '0' && *text <= '9'; text++) {
            value = value * 10 + (unsigned)(*text - '0');
            if (++digits > 3 || value > 255) return 0;
        }
        if (!digits || *text != (part < 3 ? '.' : '\0')) return 0;
        text++;
        *ip = *ip << 8 | value;
    }
    return 1;
}

/* A name's address. getaddrinfo blocks, for many seconds without an answer, so it has a thread of its own, which cannot
 * be stopped: the link may be closed long before it ends. The job belongs to both, and the last to let go frees it.
 *
 * While it runs the link makes no other socket call: on the 3DS every call of the program goes through one session with
 * the network service, and whether one that waits holds up the others was not measured. */
typedef struct Lookup {
    char host[SERVICE_HOST];
    uint32_t ip; /* 0: not found */
    int done, owners;
} Lookup;

static void lookup_let_go(Lookup *job)
{
    if (__atomic_sub_fetch(&job->owners, 1, __ATOMIC_ACQ_REL) == 0) free(job);
}

static void lookup_run(Lookup *job)
{
    struct addrinfo wanted, *found = NULL, *at;
    memset(&wanted, 0, sizeof wanted);
    wanted.ai_family = AF_INET;
    wanted.ai_socktype = SOCK_STREAM;
    if (getaddrinfo(job->host, NULL, &wanted, &found) == 0) {
        for (at = found; at && !job->ip; at = at->ai_next) {
            struct sockaddr_in address;
            if (at->ai_family != AF_INET || !at->ai_addr) continue;
            memcpy(&address, at->ai_addr, sizeof address);
            job->ip = ntohl(address.sin_addr.s_addr);
        }
        if (found) freeaddrinfo(found);
    }
    __atomic_store_n(&job->done, 1, __ATOMIC_RELEASE);
    lookup_let_go(job);
}

#ifdef __3DS__
static void lookup_main(void *job) { lookup_run(job); }
#else
static void *lookup_main(void *job)
{
    lookup_run(job);
    return NULL;
}
#endif

static Lookup *lookup_start(const char *host)
{
    Lookup *job = calloc(1, sizeof *job);
    int started;

    if (!job) return NULL;
    snprintf(job->host, sizeof job->host, "%s", host);
    job->owners = 2;
#ifdef __3DS__
    {
        s32 priority = 0x30;
        svcGetThreadPriority(&priority, CUR_THREAD_HANDLE);
        started = threadCreate(lookup_main, job, 0x8000, priority > 0x18 ? priority - 1 : priority, -2, true) != NULL;
    }
#else
    {
        pthread_t thread;
        started = pthread_create(&thread, NULL, lookup_main, job) == 0;
        if (started) pthread_detach(thread);
    }
#endif
    if (started) return job;
    free(job);
    return NULL;
}

/* -- UDP, the carrier of the direct and the local way ----------------------------------------------------- */

static struct {
    int own;  /* what is sent and answered goes through this one */
    int near; /* NEAR_PORT, while listening for hosts near; several programs of one PC can (SO_REUSEADDR), because an
               * announcement is a broadcast, which each of them gets: a packet to one address would reach only one */
} udp = {-1, -1};

static uint16_t near_port = NEAR_PORT;

static void udp_close(void)
{
    if (udp.own >= 0) close(udp.own);
    if (udp.near >= 0) close(udp.near);
    udp.own = udp.near = -1;
}

static int udp_socket(void)
{
    int one = 1, s = socket(AF_INET, SOCK_DGRAM, 0);
    if (s < 0) return -1;
    if (!not_blocking(s)) {
        close(s);
        return -1;
    }
    setsockopt(s, SOL_SOCKET, SO_BROADCAST, &one, sizeof one); /* not needed on the 3DS, which may refuse it */
    return s;
}

static int udp_bind(int s, uint16_t port)
{
    struct sockaddr_in address;
    address_of(&address, INADDR_ANY, port);
    return bind(s, (struct sockaddr *)&address, sizeof address) == 0;
}

static int udp_open(void)
{
    unsigned tries;

    udp_close();
    if (!network_up() || (udp.own = udp_socket()) < 0) return 0;
    /* a port of our own choice, from those no service has: then an address seen in an earlier match is worth nothing */
    for (tries = 0; tries < 16; tries++) {
        if (udp_bind(udp.own, (uint16_t)(49152 + random64() % 16384))) return 1;
    }
    if (udp_bind(udp.own, 0)) return 1;
    udp_close();
    return 0;
}

static int udp_listen_near(int on)
{
    int one = 1;
    if (udp.near >= 0) close(udp.near);
    udp.near = -1;
    if (!on) return 1;
    if ((udp.near = udp_socket()) < 0) return 0;
    setsockopt(udp.near, SOL_SOCKET, SO_REUSEADDR, &one, sizeof one);
    if (udp_bind(udp.near, near_port)) return 1;
    close(udp.near);
    udp.near = -1;
    return 0;
}

static int udp_send_now(const NavalPlace *to, const void *packet, unsigned size)
{
    struct sockaddr_in address;
    if (udp.own < 0) return 0;
    address_of(&address, to->ip, to->port);
    return sendto(udp.own, packet, size, 0, (struct sockaddr *)&address, sizeof address) == (ssize_t)size;
}

#ifdef NAVAL_LINK_TEST
/* Bad weather, for the test program: packets lost, doubled and held back for up to `test_delay` ms, so that they come
 * in another order. The clock is the one last given to naval_link_poll. */
static unsigned test_loss, test_double, test_delay;
/* With test_door, a router that lets a packet in only from where one was sent to before, as most at home do. */
static int test_door;
static NavalPlace test_known[16];
static unsigned test_known_count;
static uint32_t test_clock;
static struct Held {
    unsigned size;
    uint32_t due;
    NavalPlace to;
    uint8_t bytes[NAVAL_PACKET_MOST];
} test_held[128];
void (*naval_link_test_tap)(const uint8_t *packet, unsigned size); /* each packet of the session as it goes out */

static void weather_let_go(int all)
{
    unsigned i;
    for (i = 0; i < sizeof test_held / sizeof test_held[0]; i++) {
        struct Held *held = &test_held[i];
        if (!held->size || (!all && (int32_t)(test_clock - held->due) < 0)) continue;
        udp_send_now(&held->to, held->bytes, held->size);
        held->size = 0;
    }
}

static int known(const NavalPlace *place)
{
    unsigned i;
    for (i = 0; i < 16; i++) {
        if (test_known[i].port && test_known[i].ip == place->ip && test_known[i].port == place->port) return 1;
    }
    return 0;
}

static int udp_send(const NavalPlace *to, const void *packet, unsigned size)
{
    unsigned times = 1 + (random64() % 100 < test_double), i;
    if (!known(to)) test_known[test_known_count++ % 16] = *to;
    if (!test_loss && !test_double && !test_delay) return udp_send_now(to, packet, size);
    while (times--) {
        if (random64() % 100 < test_loss) continue;
        for (i = 0; i < sizeof test_held / sizeof test_held[0] && test_held[i].size; i++) {}
        if (i == sizeof test_held / sizeof test_held[0] || size > NAVAL_PACKET_MOST) continue; /* lost too */
        test_held[i].size = size;
        test_held[i].to = *to;
        test_held[i].due = test_clock + (test_delay ? (uint32_t)(random64() % test_delay) : 0);
        memcpy(test_held[i].bytes, packet, size);
    }
    return 1;
}
#else
static int udp_send(const NavalPlace *to, const void *packet, unsigned size)
{
    return udp_send_now(to, packet, size);
}
#endif

static int udp_announce(const void *packet, unsigned size)
{
    NavalPlace all = {0xFFFFFFFFu, near_port};
    int sent = udp_send_now(&all, packet, size);
#ifdef __3DS__
    {   /* the network's own broadcast address too: which of the two a router lets through varies */
        struct in_addr ip, mask, broadcast;
        if (SOCU_GetIPInfo(&ip, &mask, &broadcast) == 0) {
            all.ip = ntohl(ip.s_addr | ~mask.s_addr);
            sent |= udp_send_now(&all, packet, size);
        }
    }
#else
    all.ip = 0x7FFFFFFFu; /* 127.255.255.255: every program of this PC, also without any network */
    sent |= udp_send_now(&all, packet, size);
#endif
    return sent;
}

static unsigned udp_receive(NavalPlace *from, void *packet, unsigned room)
{
    int which, tries;
#ifdef NAVAL_LINK_TEST
    weather_let_go(0);
#endif
    for (which = 0; which < 2; which++) {
        int s = which ? udp.near : udp.own;
        for (tries = 0; s >= 0 && tries < 8; tries++) {
            struct sockaddr_in address;
            socklen_t length = sizeof address;
            ssize_t n = recvfrom(s, packet, room, 0, (struct sockaddr *)&address, &length);
            if (n < 0) break;
            /* empty, or not from an IPv4 address (the 3DS gives the 8 bytes that say something, a PC all 16): the next */
            if (n == 0 || length < 8 || address.sin_family != AF_INET) continue;
            from->ip = ntohl(address.sin_addr.s_addr);
            from->port = ntohs(address.sin_port);
#ifdef NAVAL_LINK_TEST
            if (test_door && !which && !known(from)) continue;
#endif
            return (unsigned)n;
        }
    }
    return 0;
}

static const NavalCarrier udp_carrier = {udp_open, udp_listen_near, udp_send, udp_announce, udp_receive, udp_close};

/* -- the link's state ------------------------------------------------------------------------------------- */

typedef struct Service {
    char host[SERVICE_HOST];
    uint16_t port;
} Service;

static const Service relay_default = {"127.0.0.1", 7465}, stun_default = {"stun.l.google.com", 19302};
static Service relay_service, stun_service; /* host "": the default */

typedef struct Outgoing {
    uint16_t size;
    uint8_t sent, arrived; /* sent: once at least */
    uint32_t sent_at, wait;
    uint8_t bytes[NAVAL_MESSAGE_MOST];
} Outgoing;

typedef struct Incoming {
    uint16_t size; /* 0: not here */
    uint8_t bytes[NAVAL_MESSAGE_MOST];
} Incoming;

typedef struct Near {
    NavalNear shown;
    NavalPlace place;
    uint64_t id; /* 0: free */
    uint32_t heard_at;
} Near;

#define AIMS 4

static struct {
    NavalLinkState state;
    NavalProblem problem;
    NavalWay way;
    int host, searching;
    uint32_t now;
    char code[NAVAL_DIRECT_CODE + 1];
    char name[sizeof ((NavalNear *)0)->name];

    const NavalCarrier *carrier; /* NULL: the relay */
    Lookup *lookup;
    uint32_t lookup_at;

    /* the meeting */
    uint64_t id, other;              /* the two ids; other 0: not known */
    int other_sure;                  /* guest: the host answered with our id, not only with our code */
    uint64_t sought_as, sought_before; /* what a packet for us is looking for; the same before our address changed */
    uint64_t aim;                    /* what we are looking for */
    NavalPlace aims[AIMS];           /* where a hello goes */
    unsigned aim_count;
    uint32_t hello_at, waiting_since, announce_at;
    int crossed;                     /* host: the guest's code was entered */
    int listening;                   /* direct guest behind the host's own router: hears announcements */
    Near near[NAVAL_NEAR_MOST];

    /* the session */
    NavalPlace place; /* where the other is */
    uint32_t heard_at, spoke_at, reopen_at;
    int ack_due, send_failed;
    uint32_t other_clock, other_clock_at; /* the clock in the other's latest packet, and ours when it came */
    int other_clock_known;
    unsigned round_trip8; /* eighths of a millisecond, 0: not known */
    uint32_t out_first, out_next, out_limit; /* numbers: the oldest not acknowledged, the next to give, the first the
                                              * other has no room for */
    uint32_t in_next, in_read;               /* the next that has not come, the next the game reads */
    unsigned in_told;                        /* the room last told */
    Outgoing out[WINDOW];
    Incoming in[WINDOW];
} line;

static struct {
    NavalPlace server; /* port 0: none */
    uint8_t transaction[12];
    uint32_t ask_at, since;
    int waiting, answered, sent_any;
    NavalPlace mine;
} stun;

enum { RELAY_OFF, RELAY_CONNECTING, RELAY_SHAKING, RELAY_OPEN };

static struct {
    NavalPlace server;
    int phase, socket;
    uint32_t phase_at, try_at, heard_at, sent_at, dropped_at;
    unsigned tries;
    int no_route;
    int has_room, settled;  /* a place in a room; that place taken on this connection */
    int slot, other_slot;   /* other_slot -1: nobody */
    uint8_t room_key[16], token[16];
    char accept[32];
    unsigned in_used, out_used, whole_used;
    int in_pieces; /* a message in several frames is under way */
} relay = {.socket = -1};
static uint8_t relay_in[4096], relay_out[24 * 1024], relay_whole[1200]; /* a message put together from its frames */

/* A goodbye goes on for a moment after the link is closed, while naval_link_poll is still called: over UDP it is said
 * several times, since nobody will say that it arrived; the relay's connection waits for the relay to close it, since
 * closing one with bytes still to read makes TCP throw away what the other side has not read yet, the goodbye too. */
static struct {
    const NavalCarrier *carrier;
    NavalPlace place;
    uint8_t packet[ALIVE_BYTES];
    unsigned times;
    uint32_t at;
    int socket;
    uint32_t socket_since;
} leaving = {.socket = -1};

static int past(uint32_t at) { return (int32_t)(line.now - at) >= 0; }
static uint32_t since(uint32_t at) { return line.now - at; }

static int same_place(const NavalPlace *a, const NavalPlace *b) { return a->ip == b->ip && a->port == b->port; }
static int linked(void) { return line.state == NAVAL_LINK_LINKED || line.state == NAVAL_LINK_AWAY; }
static int over(void) { return line.state == NAVAL_LINK_CLOSED || line.state == NAVAL_LINK_FAILED; }

static void fail(NavalProblem problem);
static void packet_in(const NavalPlace *from, uint8_t *packet, unsigned size);
static void hasten(void);
static void aim_at(const NavalPlace *place);

/* -- codes ------------------------------------------------------------------------------------------------ */

static const char code_letters[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ"; /* Crockford's: without I, L, O and U */

#define OPEN_KEY_0 0x6c61766e206c6c61ull /* the key everybody has */
#define OPEN_KEY_1 0x73656c7474616220ull

static uint64_t digest(const char *code)
{
    uint64_t value = siphash(OPEN_KEY_0, OPEN_KEY_1, code, (unsigned)strlen(code));
    return value ? value : 1;
}

static unsigned code_check(uint32_t ip, uint16_t port)
{
    uint8_t bytes[6];
    put32(bytes, ip), put16(bytes + 4, port);
    return (unsigned)siphash(OPEN_KEY_1, OPEN_KEY_0, bytes, sizeof bytes) & 0xFFF;
}

static void code_write(const NavalPlace *place, char out[NAVAL_DIRECT_CODE + 1])
{
    uint64_t value = (uint64_t)place->ip << 28 | (uint64_t)place->port << 12 | code_check(place->ip, place->port);
    unsigned i;
    for (i = 0; i < NAVAL_DIRECT_CODE; i++) out[i] = code_letters[value >> (55 - 5 * i) & 31];
    out[i] = '\0';
}

/* The code as naval_link_code writes it goes to `clean`. */
static int code_read(const char *text, NavalPlace *place, char clean[NAVAL_DIRECT_CODE + 1])
{
    uint64_t value = 0;
    unsigned count = 0;

    for (; text && *text; text++) {
        char c = *text;
        const char *found;
        if (c == ' ' || c == '-') continue;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c == 'I' || c == 'L') c = '1';
        if (c == 'O') c = '0';
        found = strchr(code_letters, c);
        if (!found || count == NAVAL_DIRECT_CODE) return 0;
        clean[count++] = c;
        value = value << 5 | (uint64_t)(found - code_letters);
    }
    clean[count] = '\0';
    if (count != NAVAL_DIRECT_CODE) return 0;
    place->ip = (uint32_t)(value >> 28);
    place->port = (uint16_t)(value >> 12);
    if ((value & 0xFFF) != code_check(place->ip, place->port)) return 0;
    return place->port && place->ip >> 24 != 0 && place->ip >> 28 < 14; /* nor a group of addresses, nor a broadcast */
}

static int stones_read(const char *text, char clean[NAVAL_ROOM_STONES + 1])
{
    unsigned count = 0;
    for (; text && *text; text++) {
        if (*text == ' ' || *text == '-') continue;
        if (*text < '0' || *text > '5' || count == NAVAL_ROOM_STONES) return 0;
        clean[count++] = *text;
    }
    clean[count] = '\0';
    return count == NAVAL_ROOM_STONES;
}

/* -- goodbyes --------------------------------------------------------------------------------------------- */

static void leaving_end(void)
{
    if (leaving.carrier) {
#ifdef NAVAL_LINK_TEST
        weather_let_go(1);
#endif
        leaving.carrier->close();
        leaving.carrier = NULL;
    }
    if (leaving.socket >= 0) close(leaving.socket);
    leaving.socket = -1;
}

static void leaving_poll(void)
{
    if (leaving.carrier && past(leaving.at)) {
        leaving.carrier->send(&leaving.place, leaving.packet, sizeof leaving.packet);
        leaving.at = line.now + BYE_EVERY;
        if (--leaving.times == 0) {
#ifdef NAVAL_LINK_TEST
            weather_let_go(1);
#endif
            leaving.carrier->close();
            leaving.carrier = NULL;
        }
    }
    if (leaving.socket >= 0) {
        uint8_t rest[512];
        unsigned i;
        ssize_t n = 1;
        for (i = 0; i < 16 && n > 0; i++) n = recv(leaving.socket, rest, sizeof rest, 0);
        if (n == 0 || (n < 0 && errno != EWOULDBLOCK && errno != EAGAIN) || since(leaving.socket_since) > LEAVE_WAIT) {
            close(leaving.socket);
            leaving.socket = -1;
        }
    }
}

/* -- the relay's connection ------------------------------------------------------------------------------- */

static void relay_hang_up(void)
{
    if (relay.socket >= 0) close(relay.socket);
    relay.socket = -1;
    relay.phase = RELAY_OFF;
    relay.in_used = relay.out_used = relay.whole_used = 0;
    relay.in_pieces = relay.settled = 0;
}

/* The connection is gone. With a place in a room it is made again, for as long as the relay keeps that place. */
static void relay_dropped(const char *why, int error)
{
    static const uint16_t waits[] = {100, 250, 500, 1000, 2000};
    int was_settled = relay.settled;

    relay_hang_up();
    if (!relay.has_room) {
        SAY("the relay: %s (%d)", why, error);
        fail(relay.no_route ? NAVAL_PROBLEM_NO_NETWORK : NAVAL_PROBLEM_NO_SERVICE);
        return;
    }
    if (was_settled) {
        SAY("the relay's connection dropped, %s (%d): coming back", why, error);
        relay.dropped_at = line.now;
        relay.tries = 0;
        if (line.state == NAVAL_LINK_LINKED) line.state = NAVAL_LINK_AWAY;
    }
    relay.try_at = line.now + waits[relay.tries < 4 ? relay.tries : 4];
    relay.tries++;
}

static void relay_flush(void)
{
    while (relay.out_used) {
        ssize_t n = send(relay.socket, relay_out, relay.out_used, MSG_NOSIGNAL);
        if (n < 0 && (errno == EWOULDBLOCK || errno == EAGAIN)) return;
        if (n <= 0) {
            relay_dropped("sending", errno);
            return;
        }
        relay.out_used -= (unsigned)n;
        memmove(relay_out, relay_out + n, relay.out_used);
        relay.sent_at = line.now;
    }
}

/* One frame, whole or not at all: 0 when the relay takes too little for it to fit now. Masked, as a client must. */
static int relay_frame(unsigned kind, const void *head, unsigned head_size, const void *body, unsigned body_size)
{
    unsigned size = head_size + body_size, i, at;
    uint8_t *out = relay_out + relay.out_used, mask[4];

    if (relay.phase != RELAY_OPEN || size > 0xFFFF || sizeof relay_out - relay.out_used < size + 8) return 0;
    out[0] = (uint8_t)(0x80 | kind);
    if (size < 126) {
        out[1] = (uint8_t)(0x80 | size);
        at = 2;
    } else {
        out[1] = 0x80 | 126, out[2] = (uint8_t)(size >> 8), out[3] = (uint8_t)size;
        at = 4;
    }
    random_bytes(mask, 4);
    memcpy(out + at, mask, 4);
    at += 4;
    if (head_size) memcpy(out + at, head, head_size);
    if (body_size) memcpy(out + at + head_size, body, body_size);
    for (i = 0; i < size; i++) out[at + i] ^= mask[i & 3];
    relay.out_used += at + size;
    relay_flush();
    return 1;
}

static int relay_forward(unsigned slot, const void *packet, unsigned size)
{
    uint8_t head[3] = {RELAY_VERSION, 'S', (uint8_t)slot};
    return relay.settled && relay_frame(2, head, sizeof head, packet, size);
}

/* Give the place in the room back, if there is one, and leave the connection to leaving_poll. */
static void relay_leave(void)
{
    if (relay.phase == RELAY_OPEN && relay.settled) {
        static const uint8_t leave[2] = {RELAY_VERSION, 'L'};
        relay_frame(2, leave, sizeof leave, NULL, 0);
        if (relay.phase == RELAY_OPEN) {
            shutdown(relay.socket, SHUT_WR);
            if (leaving.socket >= 0) close(leaving.socket);
            leaving.socket = relay.socket;
            leaving.socket_since = line.now;
            relay.socket = -1;
        }
    }
    relay.has_room = 0;
    relay_hang_up();
}

static void relay_connect(void)
{
    struct sockaddr_in address;
    int one = 1;

    relay.socket = socket(AF_INET, SOCK_STREAM, 0);
    if (relay.socket < 0 || !not_blocking(relay.socket)) {
        relay_dropped("no socket", errno);
        return;
    }
    setsockopt(relay.socket, IPPROTO_TCP, TCP_NODELAY, &one, sizeof one); /* a message is small and waited for */
    address_of(&address, relay.server.ip, relay.server.port);
    relay.phase = RELAY_CONNECTING;
    relay.phase_at = line.now;
    if (connect(relay.socket, (struct sockaddr *)&address, sizeof address) != 0 && errno != EINPROGRESS &&
        errno != EWOULDBLOCK && errno != EAGAIN) {
        relay.no_route = errno == ENETUNREACH || errno == ENETDOWN;
        relay_dropped("not connected", errno);
    }
}

/* Whether the connection stands: 1, 0 not yet, -1 refused, with the reason in *problem. */
static int relay_connected(int *problem)
{
    struct pollfd watch = {relay.socket, POLLOUT, 0};
    socklen_t length = sizeof *problem;

    *problem = 0;
    if (poll(&watch, 1, 0) == 0) return 0;
    if (getsockopt(relay.socket, SOL_SOCKET, SO_ERROR, problem, &length) != 0) *problem = errno ? errno : -1;
#ifdef __3DS__
    {   /* Its poll says "ready" while the connection is still on its way, and SO_ERROR is then the system's own number for
         * that, -26 (measured on a New 3DS). Asked to connect again it says how it stands. */
        struct sockaddr_in address;
        int option = *problem;
        address_of(&address, relay.server.ip, relay.server.port);
        *problem = connect(relay.socket, (struct sockaddr *)&address, sizeof address) == 0 ? 0 : errno;
        if (!*problem || *problem == EISCONN) return 1;
        if (*problem == EINPROGRESS || *problem == EALREADY || *problem == EWOULDBLOCK || *problem == EAGAIN) return 0;
        if (option == -26) return 0;
        return option ? -1 : 1;
    }
#endif
    return *problem || watch.revents & (POLLERR | POLLNVAL) || !(watch.revents & POLLOUT) ? -1 : 1;
}

static void relay_shake(void)
{
    const Service *service = relay_service.host[0] ? &relay_service : &relay_default;
    int problem, n, stands = relay_connected(&problem);
    uint8_t bytes[20];
    char key[32], text[96];

    if (!stands) return;
    if (stands < 0) {
        relay.no_route = problem == ENETUNREACH || problem == ENETDOWN;
        relay_dropped("refused", problem);
        return;
    }
    SAY("connected to the relay after %u ms (%d)", (unsigned)since(relay.phase_at), problem);
    random_bytes(bytes, 16);
    base64(bytes, 16, key);
    snprintf(text, sizeof text, "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
    sha1_short(text, bytes);
    base64(bytes, 20, relay.accept);
    n = snprintf((char *)relay_out, sizeof relay_out,
                 "GET /room HTTP/1.1\r\nHost: %s:%u\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                 "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\n\r\n",
                 service->host, service->port, key);
    relay.out_used = (unsigned)n;
    relay.phase = RELAY_SHAKING;
    relay_flush();
}

/* A header's value in the answer's lines (`text` ends in 0), or NULL. */
static const char *header_value(const char *text, const char *name)
{
    size_t length = strlen(name);
    while ((text = strstr(text, "\r\n"))) {
        text += 2;
        if (strncasecmp(text, name, length) == 0 && text[length] == ':') {
            text += length + 1;
            while (*text == ' ' || *text == '\t') text++;
            return text;
        }
    }
    return NULL;
}

static int value_is(const char *value, const char *wanted)
{
    size_t length = strlen(wanted);
    return value && strncasecmp(value, wanted, length) == 0 && strchr(" \t\r,", value[length]) != NULL;
}

/* The relay's answer to the handshake: 0 not whole yet, 1 taken (and out of relay_in), -1 not a WebSocket. */
static int relay_shaken(void)
{
    char text[sizeof relay_in + 1];
    const char *accept;
    unsigned end;

    for (end = 0; end + 4 <= relay.in_used && memcmp(relay_in + end, "\r\n\r\n", 4) != 0; end++) {
        if (!relay_in[end]) return -1;
    }
    if (end + 4 > relay.in_used) return relay.in_used == sizeof relay_in ? -1 : 0;
    memcpy(text, relay_in, end + 2); /* the last line with its end */
    text[end + 2] = '\0';
    if (strncmp(text, "HTTP/1.1 101", 12) != 0 || strchr(" \r", text[12]) == NULL) return -1;
    if (!value_is(header_value(text, "Upgrade"), "websocket")) return -1;
    if (!value_is(header_value(text, "Connection"), "upgrade")) return -1;
    accept = header_value(text, "Sec-WebSocket-Accept"); /* base64: its letters' case counts */
    if (!accept || strncmp(accept, relay.accept, strlen(relay.accept)) != 0) return -1;
    if (strchr(" \t\r", accept[strlen(relay.accept)]) == NULL) return -1;
    if (header_value(text, "Sec-WebSocket-Extensions")) return -1; /* none was offered */
    relay.in_used -= end + 4;
    memmove(relay_in, relay_in + end + 4, relay.in_used);
    return 1;
}

static void relay_ask(void)
{
    uint8_t ask[2 + 2 + NAVAL_ROOM_STONES + 32] = {RELAY_VERSION};

    if (relay.has_room) {
        ask[1] = 'B', ask[2] = (uint8_t)relay.slot, ask[3] = ROOM_CAPTAINS;
        memcpy(ask + 4, line.code, NAVAL_ROOM_STONES);
        memcpy(ask + 10, relay.room_key, 16);
        memcpy(ask + 26, relay.token, 16);
        relay_frame(2, ask, sizeof ask, NULL, 0);
    } else if (line.host) {
        ask[1] = 'H', ask[2] = ROOM_CAPTAINS;
        relay_frame(2, ask, 3, NULL, 0);
    } else {
        ask[1] = 'J';
        memcpy(ask + 2, line.code, NAVAL_ROOM_STONES);
        relay_frame(2, ask, 2 + NAVAL_ROOM_STONES, NULL, 0);
    }
}

static void relay_refused(unsigned why)
{
    if (relay.has_room && why == RELAY_NO_BUSY) {
        relay_dropped("busy", 0); /* the place is still ours: again in a moment */
    } else if (relay.has_room && why != RELAY_NO_VERSION) {
        relay.has_room = 0; /* the room is no more */
        fail(linked() ? NAVAL_PROBLEM_LOST : NAVAL_PROBLEM_NO_ROOM);
    } else {
        fail(why == RELAY_NO_ROOM || why == RELAY_NO_PLACE || why == RELAY_NO_TIME ? NAVAL_PROBLEM_NO_ROOM
             : why == RELAY_NO_FULL                                                ? NAVAL_PROBLEM_FULL
             : why == RELAY_NO_VERSION                                             ? NAVAL_PROBLEM_VERSION
                                                                                   : NAVAL_PROBLEM_NO_SERVICE);
    }
}

static int relay_in_room(const uint8_t *message, unsigned size)
{
    char code[NAVAL_ROOM_STONES + 1], clean[NAVAL_ROOM_STONES + 1];

    if (size != 42 || message[2] >= 4) return 0;
    memcpy(code, message + 3, NAVAL_ROOM_STONES);
    code[NAVAL_ROOM_STONES] = '\0';
    if (!stones_read(code, clean) || strcmp(code, clean) != 0) return 0;
    if ((relay.has_room || !line.host) && strcmp(code, line.code) != 0) return 0;
    if (relay.has_room && message[2] != relay.slot) return 0;
    if (!relay.has_room) {
        relay.slot = message[2];
        relay.other_slot = line.host ? -1 : 0;
        if (relay.slot == relay.other_slot) return 0;
        memcpy(line.code, code, sizeof code);
        memcpy(relay.room_key, message + 9, 16);
        memcpy(relay.token, message + 25, 16);
        relay.has_room = 1;
        line.sought_as = line.aim = digest(code);
        if (!line.host) {
            NavalPlace place = {0, 0};
            aim_at(&place);
        }
        line.state = NAVAL_LINK_WAITING;
        line.waiting_since = line.now;
        SAY("%s", line.host ? "a harbour room is open" : "in the harbour room");
    } else {
        SAY("back in the harbour room");
        hasten();
    }
    if (relay.other_slot >= 0 && message[41] >> 4 >> relay.other_slot & 1) { /* gone while we were not looking */
        fail(NAVAL_PROBLEM_LEFT);
        return 1;
    }
    relay.settled = 1;
    relay.tries = 0;
    relay_frame(9, NULL, 0, NULL, 0); /* the relay keeps the place of a captain who has said anything since */
    return 1;
}

/* A message from the relay: 0 when it makes no sense. */
static int relay_message(uint8_t *message, unsigned size)
{
    NavalPlace from = {0, 0};
    unsigned slot;

    if (size < 3) return 0;
    if (message[0] != RELAY_VERSION) {
        if (relay.settled) return 0;
        fail(NAVAL_PROBLEM_VERSION);
        return 1;
    }
    if (message[1] == 'n') {
        relay_refused(message[2]);
        return 1;
    }
    if (message[1] == 'R') return !relay.settled && relay_in_room(message, size);
    slot = message[2];
    if (!relay.settled || slot >= 4 || (int)slot == relay.slot) return 0;
    switch (message[1]) {
    case 'h':
        if (line.host && !linked()) relay.other_slot = (int)slot;
        if ((int)slot != relay.other_slot) break;
        line.hello_at = line.now;
        hasten();
        break;
    case 'a':
        if ((int)slot == relay.other_slot && line.state == NAVAL_LINK_LINKED) line.state = NAVAL_LINK_AWAY;
        break;
    case 'g':
        if ((int)slot != relay.other_slot) break;
        if (linked() || !line.host) {
            fail(size > 3 && message[3] ? NAVAL_PROBLEM_LOST : NAVAL_PROBLEM_LEFT);
        } else {
            relay.other_slot = -1;
        }
        break;
    case 'f':
        from.port = (uint16_t)slot;
        packet_in(&from, message + 3, size - 3);
        break;
    default:
        return 0;
    }
    return 1;
}

/* The frames in relay_in (RFC 6455, 5.2): 0 when the relay broke the rules. What a frame brings may close the
 * connection or the link, so after each the phase is looked at again. */
static int relay_frames(void)
{
    unsigned at = 0;

    while (relay.in_used - at >= 2) {
        uint8_t *frame = relay_in + at;
        unsigned kind = frame[0] & 15, last = frame[0] >> 7, left = relay.in_used - at;
        unsigned size = frame[1] & 0x7F, head = 2;
        if ((frame[0] & 0x70) || (frame[1] & 0x80) || size == 127) return 0;
        if (size == 126) {
            if (left < 4) break;
            size = net16(frame + 2), head = 4;
        }
        if (size > sizeof relay_whole || (kind >= 8 && (!last || size > 125))) return 0;
        if (left < head + size) break;
        if (kind == 9) {
            relay_frame(10, frame + head, size, NULL, 0);
        } else if (kind == 0 || kind == 2) {
            if ((kind == 0) != relay.in_pieces || size > sizeof relay_whole - relay.whole_used) return 0;
            memcpy(relay_whole + relay.whole_used, frame + head, size);
            relay.whole_used += size;
            relay.in_pieces = !last;
            if (last) {
                size_t whole = relay.whole_used;
                relay.whole_used = 0;
                if (!relay_message(relay_whole, (unsigned)whole)) return 0;
            }
        } else if (kind != 10) {
            return 0; /* a text, a goodbye (8), or nothing known */
        }
        if (relay.phase != RELAY_OPEN) return 1;
        at += head + size;
    }
    relay.in_used -= at;
    memmove(relay_in, relay_in + at, relay.in_used);
    return 1;
}

/* What has come on the connection: 0 when it is over. */
static int relay_read(void)
{
    unsigned reads;

    for (reads = 0; reads < 16 && relay.in_used < sizeof relay_in; reads++) {
        ssize_t n = recv(relay.socket, relay_in + relay.in_used, sizeof relay_in - relay.in_used, 0);
        if (n < 0 && (errno == EWOULDBLOCK || errno == EAGAIN)) return 1;
        if (n <= 0) return 0;
        relay.in_used += (unsigned)n;
        relay.heard_at = line.now;
        if (relay.phase == RELAY_SHAKING) {
            int shaken = relay_shaken();
            if (shaken < 0) return 0;
            if (shaken == 0) continue;
            relay.phase = RELAY_OPEN;
            relay.phase_at = relay.sent_at = line.now;
            relay_ask();
        }
        if (relay.phase == RELAY_OPEN && !relay_frames()) return 0;
        if (relay.phase != RELAY_OPEN) return 1; /* closed on the way, and all that belongs to it done */
    }
    return 1;
}

static void relay_poll(void)
{
    if (relay.has_room && !relay.settled && since(relay.dropped_at) > LONG(LOST_AFTER)) {
        fail(linked() ? NAVAL_PROBLEM_LOST : NAVAL_PROBLEM_NO_SERVICE);
        return;
    }
    switch (relay.phase) {
    case RELAY_OFF:
        if (past(relay.try_at)) relay_connect();
        return;
    case RELAY_CONNECTING:
        relay_shake();
        break;
    default:
        relay_flush();
        if (relay.phase != RELAY_OFF && !relay_read()) relay_dropped("closed, or not understood", errno);
        break;
    }
    if (over() || relay.phase == RELAY_OFF) return;
    if (!relay.settled) {
        if (since(relay.phase_at) > LONG(CONNECT_GIVE_UP)) relay_dropped("no answer in time, step", relay.phase);
    } else if (since(relay.heard_at) > LONG(RELAY_SILENT)) {
        relay_dropped("silent", 0);
    } else if ((since(relay.heard_at) > LONG(PING_AFTER) || since(relay.sent_at) > LONG(PING_AFTER)) &&
               since(relay.sent_at) > LONG(PING_AFTER) / 4) {
        relay_frame(9, NULL, 0, NULL, 0);
    }
}

/* -- packets ---------------------------------------------------------------------------------------------- */

/* The check stands at byte 4; while it is made, the side that sends stands there. */
static uint64_t packet_check(uint8_t *packet, unsigned size, int keyed, int from_host)
{
    uint64_t host = line.host ? line.id : line.other, guest = line.host ? line.other : line.id;
    put64(packet + 4, from_host ? 0x74736f68u : 0x74736575u);
    return keyed ? siphash(host, guest, packet, size) : siphash(OPEN_KEY_0, OPEN_KEY_1, packet, size);
}

static int packet_right(uint8_t *packet, unsigned size, int keyed, int from_host)
{
    uint64_t given = get64(packet + 4);
    return packet_check(packet, size, keyed, from_host) == given;
}

static void packet_start(uint8_t *packet, unsigned kind)
{
    packet[0] = 'N', packet[1] = 'V', packet[2] = LINK_VERSION, packet[3] = (uint8_t)kind;
}

static int packet_out(const NavalPlace *to, uint8_t *packet, unsigned size, int keyed)
{
    put64(packet + 4, packet_check(packet, size, keyed, line.host));
#ifdef NAVAL_LINK_TEST
    if (naval_link_test_tap) naval_link_test_tap(packet, size);
#endif
    return line.carrier ? line.carrier->send(to, packet, size) : relay_forward(to->port, packet, size);
}

static void say_hello(const NavalPlace *to, uint64_t echo)
{
    uint8_t packet[HELLO_BYTES];
    memset(packet, 0, sizeof packet);
    packet_start(packet, KIND_HELLO);
    put64(packet + 12, line.id);
    put64(packet + 20, echo);
    put64(packet + 28, line.aim);
    packet[36] = !line.host;
    packet[37] = (uint8_t)line.way;
    packet_out(to, packet, sizeof packet, 0);
}

static void refuse(const NavalPlace *to, uint64_t echo)
{
    uint8_t packet[REFUSED_BYTES];
    packet_start(packet, KIND_REFUSED);
    put64(packet + 12, echo);
    packet_out(to, packet, sizeof packet, 0);
}

static unsigned in_room(void) { return WINDOW - (line.in_next - line.in_read); }

/* ALIVE, DATA or BYE to the other captain. */
static int speak(unsigned kind, uint32_t number, const Outgoing *message)
{
    uint8_t packet[DATA_HEAD + NAVAL_MESSAGE_MOST];
    unsigned size = message ? DATA_HEAD + message->size : ALIVE_BYTES, i, here = 0;
    uint32_t held = line.other_clock_known ? since(line.other_clock_at) : 0xFFFF;

    for (i = 0; i < WINDOW - 1; i++) {
        uint32_t later = line.in_next + 1 + i;
        if (later - line.in_read < WINDOW && line.in[later % WINDOW].size) here |= 1u << i;
    }
    packet_start(packet, kind);
    put32(packet + 12, line.in_next);
    put16(packet + 16, here);
    packet[18] = (uint8_t)in_room(), packet[19] = 0;
    put32(packet + 20, line.now);
    put32(packet + 24, line.other_clock);
    put16(packet + 28, held < 0xFFFF ? held : 0xFFFF); /* 0xFFFF: too long ago to measure by */
    put16(packet + 30, 0);
    if (message) {
        put32(packet + 32, number);
        memcpy(packet + DATA_HEAD, message->bytes, message->size);
    }
    if (kind == KIND_BYE) { /* kept, to be said again */
        put64(packet + 4, packet_check(packet, size, 1, line.host));
        memcpy(leaving.packet, packet, sizeof leaving.packet);
    }
    if (!packet_out(&line.place, packet, size, 1)) {
        line.send_failed = 1;
        return 0;
    }
    line.send_failed = line.ack_due = 0;
    line.spoke_at = line.now;
    line.in_told = in_room();
    return 1;
}

/* -- the session ------------------------------------------------------------------------------------------ */

/* Everything not acknowledged goes again now: the way to the other is open again. */
static void hasten(void)
{
    uint32_t number;
    if (!linked()) return;
    for (number = line.out_first; number != line.out_next; number++) line.out[number % WINDOW].wait = 0;
    line.ack_due = 1;
}

static void link_up(uint64_t other, const NavalPlace *place)
{
    line.other = other;
    line.place = *place;
    line.state = NAVAL_LINK_LINKED;
    line.heard_at = line.spoke_at = line.now;
    line.out_limit = line.out_first + WINDOW;
    line.in_told = WINDOW;
    line.ack_due = 1;
    if (line.carrier && line.listening) line.carrier->listen_near(0);
    line.listening = 0;
    SAY("the other captain is here");
}

/* How long an unanswered message waits: the first time a little more than the way there and back. */
static uint32_t first_wait(void)
{
    uint32_t wait = line.round_trip8 / 8 + 100;
    if (!line.carrier) return REPEAT_FIRST_ROOM;
    return wait < REPEAT_FIRST ? REPEAT_FIRST : wait > REPEAT_MOST ? REPEAT_MOST : wait;
}

static void speak_messages(void)
{
    uint32_t number;

    for (number = line.out_first; number != line.out_next; number++) {
        Outgoing *message = &line.out[number % WINDOW];
        if ((int32_t)(number - line.out_limit) >= 0) return; /* no room there: it says when there is */
        if (line.state == NAVAL_LINK_AWAY && number != line.out_first) return; /* one, to knock */
        if (message->arrived || (message->sent && since(message->sent_at) < message->wait)) continue;
        if (!speak(KIND_DATA, number, message)) { /* the connection takes no more now */
            message->sent = 1, message->sent_at = line.now, message->wait = 50;
            return;
        }
        message->wait = message->sent && message->wait ? message->wait + message->wait / 2 : first_wait();
        if (message->wait > REPEAT_MOST && line.carrier) message->wait = REPEAT_MOST;
        message->sent = 1;
        message->sent_at = line.now;
    }
}

static void session_poll(void)
{
    uint32_t silence;

    if (!linked()) return;
    silence = since(line.heard_at);
    if (silence > LONG(LOST_AFTER)) {
        fail(NAVAL_PROBLEM_LOST);
        return;
    }
    if (line.state == NAVAL_LINK_LINKED && silence > LONG(line.carrier ? AWAY_AFTER : AWAY_AFTER_ROOM)) {
        SAY("the other captain is not heard");
        line.state = NAVAL_LINK_AWAY;
    }
    if (line.state == NAVAL_LINK_AWAY && line.carrier && line.send_failed && past(line.reopen_at)) {
        /* The console's network went and came back: its sockets of before are of no use. The other captain takes the
         * new address from the next packet with the right check. */
        line.reopen_at = line.now + 2000;
        line.carrier->close();
        line.carrier->open();
    }
    speak_messages();
    if (over()) return;
    if (line.ack_due || since(line.spoke_at) >= LONG(line.carrier ? ALIVE_EVERY : ALIVE_EVERY_ROOM)) {
        if (!speak(KIND_ALIVE, 0, NULL)) line.spoke_at = line.now; /* not again at every retrace */
    }
}

static void take_acknowledgement(uint32_t next, unsigned here, unsigned room)
{
    uint32_t number, highest = next;
    unsigned i;

    if (next - line.out_first > line.out_next - line.out_first || room > WINDOW) return; /* old, or nonsense */
    while (line.out_first != next) line.out[line.out_first++ % WINDOW].size = 0;
    for (i = 0; i < WINDOW - 1; i++) {
        number = next + 1 + i;
        if (!(here >> i & 1) || number - line.out_first >= line.out_next - line.out_first) continue;
        line.out[number % WINDOW].arrived = 1;
        highest = number;
    }
    if ((int32_t)(next + room - line.out_limit) > 0) line.out_limit = next + room;
    /* A later one is there and this one is not: it is lost, or a little late. No need to wait for its time. */
    for (number = line.out_first; line.carrier && number != highest && number != line.out_next; number++) {
        Outgoing *message = &line.out[number % WINDOW];
        if (message->sent && !message->arrived && since(message->sent_at) > line.round_trip8 / 8 + 40)
            message->wait = 0;
    }
}

static void take_message(uint32_t number, const uint8_t *bytes, unsigned size)
{
    Incoming *place = &line.in[number % WINDOW];

    line.ack_due = 1;
    if (number - line.in_next >= WINDOW || number - line.in_read >= WINDOW || place->size) return; /* had, or no room */
    memcpy(place->bytes, bytes, size);
    place->size = (uint16_t)size;
    while (line.in_next - line.in_read < WINDOW && line.in[line.in_next % WINDOW].size) line.in_next++;
}

static void session_in(const NavalPlace *from, uint8_t *packet, unsigned size)
{
    unsigned kind = packet[3], held;
    uint32_t clock;

    if (kind == KIND_DATA ? size <= DATA_HEAD || size > DATA_HEAD + NAVAL_MESSAGE_MOST : size != ALIVE_BYTES) return;
    if (!line.other || (line.host && !linked()) || !packet_right(packet, size, 1, !line.host)) return;
    if (!linked()) link_up(line.other, from);
    clock = get32(packet + 20);
    if (!line.other_clock_known || (int32_t)(clock - line.other_clock) > 0) {
        if (!same_place(&line.place, from)) {
            SAY("the other captain comes from another address now");
            line.place = *from;
        }
        line.other_clock = clock, line.other_clock_at = line.now, line.other_clock_known = 1;
    }
    line.heard_at = line.now;
    if (line.state == NAVAL_LINK_AWAY) {
        SAY("the other captain is back");
        line.state = NAVAL_LINK_LINKED;
        hasten();
    }
    held = get16(packet + 28);
    if (get32(packet + 24) && held != 0xFFFF) {
        uint32_t trip = line.now - get32(packet + 24) - held;
        if (trip <= 60000) {
            if (trip == 0) trip = 1;
            line.round_trip8 = line.round_trip8 ? line.round_trip8 - line.round_trip8 / 8 + trip : trip * 8;
        }
    }
    take_acknowledgement(get32(packet + 12), get16(packet + 16), packet[18]);
    if (kind == KIND_DATA) take_message(get32(packet + 32), packet + DATA_HEAD, size - DATA_HEAD);
    if (kind == KIND_BYE) fail(NAVAL_PROBLEM_LEFT);
}

/* -- the meeting ------------------------------------------------------------------------------------------ */

static void aim_at(const NavalPlace *place)
{
    unsigned i;
    for (i = 0; i < line.aim_count; i++) {
        if (same_place(&line.aims[i], place)) return;
    }
    if (line.aim_count == AIMS) line.aim_count--;
    line.aims[line.aim_count++] = *place;
    line.hello_at = line.now;
}

static void hello_in(const NavalPlace *from, const uint8_t *packet)
{
    uint64_t id = get64(packet + 12), echo = get64(packet + 20), sought = get64(packet + 28);
    int ours = sought && (sought == line.sought_as || sought == line.sought_before);

    if (!id || id == line.id || packet[36] != line.host || packet[37] != line.way || (echo != line.id && !ours)) return;
    if (linked()) {
        if (id == line.other) {
            line.ack_due = 1; /* a guest who has not heard us since: we are here */
        } else if (line.host) {
            refuse(from, id);
        }
        return;
    }
    if (line.host) {
        if (echo == line.id) {
            link_up(id, from);
        } else {
            say_hello(from, id);
        }
        return;
    }
    if (line.other && line.other_sure && id != line.other) return;
    if (echo != line.id && line.other && id != line.other) return;
    line.other = id;
    line.other_sure |= echo == line.id;
    aim_at(from);
    say_hello(from, id);
}

static void announce(void)
{
    uint8_t packet[ANNOUNCE_BYTES];
    memset(packet, 0, sizeof packet);
    packet_start(packet, KIND_ANNOUNCE);
    put64(packet + 12, line.id);
    put64(packet + 20, line.sought_as);
    packet[28] = (uint8_t)line.way;
    if (line.way == NAVAL_WAY_LOCAL) memcpy(packet + 32, line.name, sizeof line.name);
    put64(packet + 4, packet_check(packet, sizeof packet, 0, 1));
#ifdef NAVAL_LINK_TEST
    if (naval_link_test_tap) naval_link_test_tap(packet, sizeof packet);
#endif
    line.carrier->announce(packet, sizeof packet);
    line.announce_at = line.now + ANNOUNCE_EVERY;
}

/* A host near. Direct: a guest behind the same router as the host, where the host's public address often does not lead
 * back in. The code has no room for the address inside, and a hello that never arrives cannot tell it either; so the
 * host also announces itself on its own network, and the guest listens there when STUN says that both have one public
 * address. */
static void announce_in(const NavalPlace *from, const uint8_t *packet)
{
    uint64_t id = get64(packet + 12), sought = get64(packet + 20);
    Near *free_one = NULL, *near;
    unsigned i;

    if (!id || packet[28] != line.way) return;
    if (line.listening && sought == line.aim) aim_at(from);
    if (!line.searching || sought != id || !(uint32_t)id) return;
    for (i = 0; i < NAVAL_NEAR_MOST; i++) {
        near = &line.near[i];
        if (near->id == id) break;
        if (!near->id && !free_one) free_one = near;
    }
    if (i == NAVAL_NEAR_MOST) {
        if (!free_one) return;
        near = free_one;
        near->id = id;
        near->place = *from; /* the first it is heard from: on one PC it is heard from two */
        near->shown.id = (uint32_t)id;
        memcpy(near->shown.name, packet + 32, sizeof near->shown.name);
        near->shown.name[sizeof near->shown.name - 1] = '\0';
        for (i = 0; near->shown.name[i]; i++) {
            if ((uint8_t)near->shown.name[i] < 0x20 || near->shown.name[i] == 0x7F) near->shown.name[i] = '?';
        }
    }
    near->heard_at = line.now;
}

static void packet_in(const NavalPlace *from, uint8_t *packet, unsigned size)
{
    unsigned kind, i;

    if (size < REFUSED_BYTES || size > NAVAL_PACKET_MOST || packet[0] != 'N' || packet[1] != 'V') return;
    if (packet[2] != LINK_VERSION) {
        /* A host tells a guest of another version, whose hello it cannot read, by a packet with its own; the first
         * three bytes stay as they are in every version. */
        if (line.host && !linked()) refuse(from, 0);
        for (i = 0; !line.host && !linked() && i < line.aim_count; i++) {
            if (!same_place(&line.aims[i], from)) continue;
            fail(NAVAL_PROBLEM_VERSION);
            return;
        }
        return;
    }
    kind = packet[3];
    if (kind == KIND_HELLO) {
        if (size == HELLO_BYTES && !line.searching && packet_right(packet, size, 0, !packet[36]))
            hello_in(from, packet);
    } else if (kind == KIND_ANNOUNCE) {
        if (size == ANNOUNCE_BYTES && packet_right(packet, size, 0, 1)) announce_in(from, packet);
    } else if (kind == KIND_REFUSED) {
        if (size == REFUSED_BYTES && !line.host && !linked() && get64(packet + 12) == line.id &&
            packet_right(packet, size, 0, 1))
            fail(NAVAL_PROBLEM_FULL);
    } else if (kind >= KIND_ALIVE && kind <= KIND_BYE) {
        session_in(from, packet, size);
    }
}

/* STUN (RFC 5389): the address the internet sees this console's packets come from. Asked again now and then while
 * nobody has come, which keeps the router's door open and tells when the address changes. */
#define STUN_COOKIE 0x2112A442u

static void stun_poll(void)
{
    uint8_t ask[20];

    if (!stun.server.port || linked() || !past(stun.ask_at)) return;
    if (!stun.waiting) {
        random_bytes(stun.transaction, sizeof stun.transaction);
        stun.waiting = 1;
        stun.since = line.now;
    }
    if (since(stun.since) > LONG(STUN_GIVE_UP)) {
        stun.waiting = 0;
        stun.ask_at = line.now + STUN_KEEP;
        if (line.state == NAVAL_LINK_OPENING) fail(stun.sent_any ? NAVAL_PROBLEM_NO_SERVICE : NAVAL_PROBLEM_NO_NETWORK);
        return; /* a guest can do without; a host that has its code keeps it */
    }
    memset(ask, 0, sizeof ask);
    ask[1] = 1; /* a binding request, without attributes */
    ask[4] = 0x21, ask[5] = 0x12, ask[6] = 0xA4, ask[7] = 0x42;
    memcpy(ask + 8, stun.transaction, sizeof stun.transaction);
    stun.sent_any |= line.carrier->send(&stun.server, ask, sizeof ask);
    stun.ask_at = line.now + STUN_EVERY;
}

static void stun_in(const uint8_t *packet, unsigned size)
{
    NavalPlace mine = {0, 0};
    unsigned at, length, end, exact = 0;
    char code[NAVAL_DIRECT_CODE + 1];

    if (size < 20 || net16(packet) != 0x0101 || net32(packet + 4) != STUN_COOKIE || !stun.waiting ||
        memcmp(packet + 8, stun.transaction, sizeof stun.transaction) != 0)
        return;
    end = 20 + net16(packet + 2);
    if (end > size || end % 4) return;
    for (at = 20; at + 4 <= end; at += 4 + ((length + 3) & ~3u)) {
        unsigned type = net16(packet + at), masked = type == 0x0020 || type == 0x8020;
        length = net16(packet + at + 2);
        if (length > end - at - 4) return;
        if ((!masked && type != 0x0001) || length < 8 || packet[at + 5] != 1 || (exact && !masked)) continue;
        mine.port = (uint16_t)(net16(packet + at + 6) ^ (masked ? STUN_COOKIE >> 16 : 0));
        mine.ip = net32(packet + at + 8) ^ (masked ? STUN_COOKIE : 0);
        exact = masked; /* some routers rewrite an address they find in the clear */
    }
    if (!mine.ip || !mine.port) return;
    stun.waiting = 0;
    stun.ask_at = line.now + STUN_KEEP;
    if (stun.answered && same_place(&mine, &stun.mine)) return;
    SAY("%s", stun.answered ? "the own address changed: another code" : "the own address is known");
    stun.answered = 1;
    stun.mine = mine;
    code_write(&mine, code);
    memcpy(line.code, code, sizeof code);
    line.sought_before = line.sought_as;
    line.sought_as = digest(code);
    if (line.state == NAVAL_LINK_OPENING) {
        line.state = NAVAL_LINK_WAITING;
        line.waiting_since = line.now;
    }
    if (!line.host && !line.listening && line.aim_count && mine.ip == line.aims[0].ip) {
        line.listening = line.carrier->listen_near(1);
    }
}

static void meeting_poll(void)
{
    uint32_t limit = line.way == NAVAL_WAY_ROOM ? UNREACHED_ROOM
                   : line.way == NAVAL_WAY_LOCAL ? UNREACHED_LOCAL : UNREACHED_DIRECT;
    unsigned i;

    if (line.state != NAVAL_LINK_WAITING) return;
    if (line.searching) {
        for (i = 0; i < NAVAL_NEAR_MOST; i++) {
            if (line.near[i].id && since(line.near[i].heard_at) > NEAR_FORGET) line.near[i].id = 0;
        }
        return;
    }
    if ((!line.host || line.crossed) && since(line.waiting_since) > LONG(limit)) {
        fail(NAVAL_PROBLEM_NOT_REACHED);
        return;
    }
    if (line.host && line.carrier && past(line.announce_at)) announce();
    if (!line.aim_count || !past(line.hello_at)) return;
    line.hello_at = line.now + (line.carrier ? HELLO_EVERY : HELLO_EVERY_ROOM);
    for (i = 0; i < line.aim_count; i++) say_hello(&line.aims[i], line.other);
}

/* -- opening and closing ---------------------------------------------------------------------------------- */

static void lookup_forget(void)
{
    if (line.lookup) lookup_let_go(line.lookup);
    line.lookup = NULL;
}

static void shut(void)
{
    lookup_forget();
    if (line.carrier) {
        if (leaving.carrier != line.carrier) line.carrier->close();
    } else {
        relay_leave();
    }
    line.carrier = NULL;
}

/* The end, by itself. Messages that came before it can still be read. */
static void fail(NavalProblem problem)
{
    static const char *const names[] = {"no problem", "no network", "the service does not answer", "no such room",
                                        "the room is full", "not a code", "the two did not hear each other",
                                        "the other captain left", "the other captain is lost", "another version"};
    if (over()) return;
    SAY("over: %s", names[problem]);
    line.state = NAVAL_LINK_FAILED;
    line.problem = problem;
    shut();
}

static int refuse_code(NavalWay way)
{
    naval_link_close();
    line.way = way;
    line.state = NAVAL_LINK_FAILED;
    line.problem = NAVAL_PROBLEM_BAD_CODE;
    return 0;
}

static void start(NavalWay way, int host, const char *name, uint32_t now_ms)
{
    naval_link_close();
    leaving_end();
    memset(&stun, 0, sizeof stun);
    memset(&relay, 0, sizeof relay);
    relay.socket = -1;
    line.now = now_ms;
    line.way = way;
    line.host = host;
    line.id = random64();
    if (!(uint32_t)line.id) line.id |= 1; /* 0 stands for nobody, also in the 32 bits a room near is listed by */
    snprintf(line.name, sizeof line.name, "%s", name ? name : "");
    line.state = NAVAL_LINK_OPENING;
}

static int open_carrier(void)
{
#ifdef NAVAL_LINK_UDS
    const NavalCarrier *carrier = line.way == NAVAL_WAY_LOCAL ? &naval_carrier_uds : &udp_carrier;
#else
    const NavalCarrier *carrier = &udp_carrier;
#endif
    if (!carrier->open()) {
        fail(NAVAL_PROBLEM_NO_NETWORK);
        return 0;
    }
    line.carrier = carrier;
    return 1;
}

/* The service's address is known (or, `ip` 0, not to be had). */
static void service_found(uint32_t ip, uint16_t port)
{
    if (line.way == NAVAL_WAY_ROOM) {
        if (!ip) {
            fail(NAVAL_PROBLEM_NO_SERVICE);
            return;
        }
        relay.server.ip = ip, relay.server.port = port;
        relay.try_at = line.now;
        return;
    }
    if (!ip && line.host) {
        fail(NAVAL_PROBLEM_NO_SERVICE);
        return;
    }
    if (!open_carrier()) return;
    if (ip) stun.server.ip = ip, stun.server.port = port;
    stun.ask_at = line.now;
    if (!line.host) { /* the guest needs no address of its own to knock */
        line.state = NAVAL_LINK_WAITING;
        line.waiting_since = line.hello_at = line.now;
    }
}

static int find_service(void)
{
    const Service *service = line.way == NAVAL_WAY_ROOM ? (relay_service.host[0] ? &relay_service : &relay_default)
                                                        : (stun_service.host[0] ? &stun_service : &stun_default);
    uint32_t ip;

    if (!network_up()) {
        fail(NAVAL_PROBLEM_NO_NETWORK);
        return 0;
    }
    if (numeric_address(service->host, &ip)) {
        service_found(ip, service->port);
    } else {
        line.lookup = lookup_start(service->host);
        line.lookup_at = line.now;
        if (!line.lookup) service_found(0, 0);
    }
    return !over();
}

static void lookup_poll(void)
{
    const Service *service = line.way == NAVAL_WAY_ROOM ? (relay_service.host[0] ? &relay_service : &relay_default)
                                                        : (stun_service.host[0] ? &stun_service : &stun_default);
    uint32_t ip = 0;

    if (__atomic_load_n(&line.lookup->done, __ATOMIC_ACQUIRE)) {
        ip = line.lookup->ip;
    } else if (since(line.lookup_at) <= LONG(LOOKUP_GIVE_UP)) {
        return;
    }
    lookup_forget();
    service_found(ip, service->port);
}

static void service_set(Service *service, const char *text, unsigned long port)
{
    static const char web[] = ".workers.dev";
    const char *start, *end, *colon;
    char *stop;
    size_t length;

    memset(service, 0, sizeof *service);
    if (!text || !*text) return;
    start = strstr(text, "://");
    if (start) port = 80;
    start = start ? start + 3 : text;
    end = start + strcspn(start, "/");
    colon = memchr(start, ':', (size_t)(end - start));
    length = (size_t)((colon ? colon : end) - start);
    if (length >= sizeof web && strncasecmp(start + length - (sizeof web - 1), web, sizeof web - 1) == 0) port = 80;
    stop = (char *)end;
    if (colon) port = strtoul(colon + 1, &stop, 10);
    if (!length || length >= SERVICE_HOST || stop != end || port < 1 || port > 65535) {
        SAY("a service that is not HOST:PORT: the default instead");
        return;
    }
    memcpy(service->host, start, length);
    service->port = (uint16_t)port;
}

void naval_link_services(const char *relay_text, const char *stun_text)
{
    service_set(&relay_service, relay_text, relay_default.port);
    service_set(&stun_service, stun_text, 3478);
}

int naval_link_has_relay(void) { return relay_service.host[0] != 0; }

int naval_link_host(NavalWay way, const char *name, uint32_t now_ms)
{
    start(way, 1, name, now_ms);
    if (way != NAVAL_WAY_LOCAL) return find_service();
    if (!open_carrier()) return 0;
    line.sought_as = line.id;
    line.announce_at = line.now;
    line.state = NAVAL_LINK_WAITING;
    return 1;
}

int naval_link_join(NavalWay way, const char *code, const char *name, uint32_t now_ms)
{
    char clean[NAVAL_DIRECT_CODE + 1];
    NavalPlace place = {0, 0};

    if (way == NAVAL_WAY_LOCAL || !(way == NAVAL_WAY_ROOM ? stones_read(code, clean) : code_read(code, &place, clean)))
        return refuse_code(way);
    start(way, 0, name, now_ms);
    if (way == NAVAL_WAY_ROOM) {
        snprintf(line.code, sizeof line.code, "%s", clean);
    } else {
        line.aim = digest(clean);
        aim_at(&place);
    }
    return find_service();
}

int naval_link_other_code(const char *code, uint32_t now_ms)
{
    char clean[NAVAL_DIRECT_CODE + 1];
    NavalPlace place;

    if (line.way != NAVAL_WAY_DIRECT || !line.host || line.state != NAVAL_LINK_WAITING) return 0;
    if (!code_read(code, &place, clean) || strcmp(clean, line.code) == 0) {
        line.problem = NAVAL_PROBLEM_BAD_CODE;
        return 0;
    }
    line.problem = NAVAL_PROBLEM_NONE;
    line.now = now_ms;
    line.aim = digest(clean);
    line.aim_count = 0;
    aim_at(&place);
    line.crossed = 1;
    line.waiting_since = now_ms;
    return 1;
}

int naval_link_search(uint32_t now_ms)
{
    start(NAVAL_WAY_LOCAL, 0, NULL, now_ms);
    if (!open_carrier()) return 0;
    if (!line.carrier->listen_near(1)) {
        fail(NAVAL_PROBLEM_NO_NETWORK);
        return 0;
    }
    line.searching = 1;
    line.state = NAVAL_LINK_WAITING;
    return 1;
}

int naval_link_near(NavalNear out[NAVAL_NEAR_MOST])
{
    int count = 0;
    unsigned i;
    for (i = 0; line.searching && i < NAVAL_NEAR_MOST; i++) {
        if (line.near[i].id) out[count++] = line.near[i].shown;
    }
    return count;
}

int naval_link_join_near(uint32_t id, const char *name, uint32_t now_ms)
{
    unsigned i;
    for (i = 0; line.searching && i < NAVAL_NEAR_MOST; i++) {
        if (!line.near[i].id || line.near[i].shown.id != id) continue;
        line.now = now_ms;
        line.searching = 0;
        line.carrier->listen_near(0);
        snprintf(line.name, sizeof line.name, "%s", name ? name : "");
        line.aim = line.near[i].id;
        aim_at(&line.near[i].place);
        line.waiting_since = now_ms;
        return 1;
    }
    return 0;
}

void naval_link_poll(uint32_t now_ms)
{
    unsigned packets;

    line.now = now_ms;
#ifdef NAVAL_LINK_TEST
    test_clock = now_ms;
#endif
    if (leaving.carrier || leaving.socket >= 0) leaving_poll();
    if (over()) return;
    if (line.lookup) {
        lookup_poll();
        return;
    }
    if (line.way == NAVAL_WAY_ROOM) {
        relay_poll();
    } else {
        /* first what has come, then the time: after a long pause of the game (a scene loading, the HOME Menu) the other
         * captain's packets are there and nobody was silent */
        for (packets = 0; packets < 64 && line.carrier; packets++) {
            uint8_t packet[NAVAL_PACKET_MOST + 1]; /* one more: a longer packet is seen to be longer */
            NavalPlace from = {0, 0};
            unsigned size = line.carrier->receive(&from, packet, sizeof packet);
            if (!size) break;
            if (stun.server.port && same_place(&from, &stun.server)) {
                stun_in(packet, size);
            } else {
                packet_in(&from, packet, size);
            }
        }
        if (over()) return;
        stun_poll();
    }
    if (over()) return;
    meeting_poll();
    session_poll();
}

NavalLinkState naval_link_state(void) { return line.state; }
NavalProblem naval_link_problem(void) { return line.problem; }
const char *naval_link_code(void) { return line.code; }
int naval_link_is_host(void) { return line.host; }

int naval_link_wants_other_code(void)
{
    return line.way == NAVAL_WAY_DIRECT && !line.host && line.state == NAVAL_LINK_WAITING && line.code[0] &&
           since(line.waiting_since) > LONG(CROSS_AFTER);
}

unsigned naval_link_round_trip(void) { return (line.round_trip8 + 7) / 8; }

int naval_link_send(const void *message, unsigned size)
{
    Outgoing *place = &line.out[line.out_next % WINDOW];

    if (!linked() || !message || size < 1 || size > NAVAL_MESSAGE_MOST || line.out_next - line.out_first >= WINDOW)
        return 0;
    memset(place, 0, offsetof(Outgoing, bytes));
    place->size = (uint16_t)size;
    memcpy(place->bytes, message, size);
    line.out_next++;
    speak_messages(); /* at once: a retrace saved each way */
    return 1;
}

unsigned naval_link_receive(void *message, unsigned room)
{
    Incoming *place = &line.in[line.in_read % WINDOW];
    unsigned size = place->size;

    if (line.in_read == line.in_next || size > room) return 0;
    memcpy(message, place->bytes, size);
    place->size = 0;
    line.in_read++;
    if (line.in_told < WINDOW / 2) line.ack_due = 1; /* the other may be waiting for room */
    return size;
}

void naval_link_close(void)
{
    if (linked()) {
        speak(KIND_BYE, 0, NULL);
        if (line.carrier) {
            leaving.carrier = line.carrier;
            leaving.place = line.place;
            leaving.carrier->send(&leaving.place, leaving.packet, sizeof leaving.packet);
            leaving.times = BYE_TIMES;
            leaving.at = line.now + BYE_EVERY;
        }
    }
    if (line.state != NAVAL_LINK_CLOSED) shut();
    {
        uint32_t now = line.now; /* the goodbyes' clock */
        memset(&line, 0, sizeof line);
        line.now = now;
    }
}

#ifdef NAVAL_LINK_TEST
/* -- for the test program (tools/naval/link_test.c) -------------------------------------------------------- */

void naval_link_test_set(unsigned percent, unsigned loss, unsigned doubled, unsigned delay, int door, uint16_t port)
{
    test_percent = percent, test_loss = loss, test_double = doubled, test_delay = delay, test_door = door;
    if (port) near_port = port;
}

/* The connection cut without a word. */
void naval_link_test_cut(void)
{
    if (line.way == NAVAL_WAY_ROOM && relay.phase != RELAY_OFF) relay_dropped("cut by a test", 0);
}

/* A packet as if it had come from where the other is (or could be); with `sign`, its check made right first. */
void naval_link_test_packet(const uint8_t *bytes, unsigned size, int sign)
{
    uint8_t packet[NAVAL_PACKET_MOST + 1];
    NavalPlace from = linked() ? line.place : line.aim_count ? line.aims[0] : line.place;

    if (over() || size > sizeof packet) return;
    memcpy(packet, bytes, size);
    if (sign && size >= HEAD_BYTES) {
        int keyed = packet[3] >= KIND_ALIVE;
        int from_host = packet[3] == KIND_HELLO && size > 36 ? !packet[36] : packet[3] == KIND_ANNOUNCE || !line.host;
        put64(packet + 4, packet_check(packet, size, keyed, from_host));
    }
    packet_in(&from, packet, size);
}

/* An answer from the STUN server; with `right`, to the question asked. */
void naval_link_test_stun(const uint8_t *bytes, unsigned size, int right)
{
    uint8_t packet[NAVAL_PACKET_MOST];
    if (over() || !line.carrier || size > sizeof packet) return;
    memcpy(packet, bytes, size);
    stun.waiting = 1;
    if (right && size >= 20) memcpy(packet + 8, stun.transaction, sizeof stun.transaction);
    stun_in(packet, size);
}

/* Bytes as if the relay had sent them, in the handshake or after it. The connection's other end is here too, and what
 * the link says is thrown away. */
void naval_link_test_relay(const uint8_t *bytes, unsigned size, int shaking)
{
    static int other_end = -1;
    uint8_t said[4096];

    if (over() || line.way != NAVAL_WAY_ROOM) return;
    while (other_end >= 0 && recv(other_end, said, sizeof said, MSG_DONTWAIT) > 0) {}
    if (relay.phase != (shaking ? RELAY_SHAKING : RELAY_OPEN)) {
        int ends[2];
        relay_hang_up();
        if (other_end >= 0) close(other_end);
        other_end = -1;
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, ends) != 0) return;
        other_end = ends[1];
        relay.socket = ends[0];
        not_blocking(relay.socket);
        relay.phase = shaking ? RELAY_SHAKING : RELAY_OPEN;
        relay.settled = relay.has_room;
        snprintf(relay.accept, sizeof relay.accept, "s3pPLMBiTxaQ9kYGzzhZRbK+xOo=");
    }
    relay.phase_at = relay.heard_at = relay.sent_at = line.now;
    while (size && !over() && relay.phase != RELAY_OFF) {
        unsigned part = sizeof relay_in - relay.in_used;
        if (part > size) part = size;
        if (!part) {
            relay_dropped("too much", 0);
            return;
        }
        memcpy(relay_in + relay.in_used, bytes, part);
        relay.in_used += part, bytes += part, size -= part;
        if (relay.phase == RELAY_SHAKING) {
            int shaken = relay_shaken();
            if (shaken < 0) relay_dropped("not a relay", 0);
            if (shaken > 0) relay.phase = RELAY_OPEN;
        }
        if (relay.phase == RELAY_OPEN && !relay_frames()) relay_dropped("not understood", 0);
    }
}

uint64_t naval_link_test_siphash(uint64_t k0, uint64_t k1, const void *data, unsigned size)
{
    return siphash(k0, k1, data, size);
}

/* The Sec-WebSocket-Accept for a key. */
void naval_link_test_accept(const char *key, char out[32])
{
    char text[96];
    uint8_t hash[20];
    snprintf(text, sizeof text, "%s258EAFA5-E914-47DA-95CA-C5AB0DC85B11", key);
    sha1_short(text, hash);
    base64(hash, sizeof hash, out);
}
#endif
