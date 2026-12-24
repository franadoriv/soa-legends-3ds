/* The link between two captains (docs/naval-battles.md, "Meeting"): messages in order, none lost, whatever carries
 * them.
 * Host code without anything of the game's: the test program (tools/naval/) builds it alone.
 *
 * One link at a time. Nothing here blocks: naval_link_poll does the work and is called once a retrace by the game's
 * thread, which also makes every other call. */
#ifndef NAVAL_LINK_H
#define NAVAL_LINK_H

#include <stdint.h>

#define NAVAL_MESSAGE_MOST 1000 /* bytes */
#define NAVAL_ROOM_STONES 6     /* a harbour room's code: digits 0 to 5, one a moon (red, green, blue, yellow, purple,
                                 * silver) */
#define NAVAL_DIRECT_CODE 12    /* a direct code: characters of 0123456789ABCDEFGHJKMNPQRSTVWXYZ */
#define NAVAL_NEAR_MOST 8       /* rooms near, listed at most */

typedef enum NavalWay { NAVAL_WAY_ROOM, NAVAL_WAY_DIRECT, NAVAL_WAY_LOCAL } NavalWay;

typedef enum NavalLinkState {
    NAVAL_LINK_CLOSED,  /* nothing open */
    NAVAL_LINK_OPENING, /* on the way to the relay, or asking for the own address */
    NAVAL_LINK_WAITING, /* the code is known (naval_link_code), nobody has come yet; joining: looking for the host;
                         * also while searching for rooms near */
    NAVAL_LINK_LINKED,  /* the other captain is there */
    NAVAL_LINK_AWAY,    /* the other captain was there and is not heard now; may come back (LINKED again) */
    NAVAL_LINK_FAILED   /* over: naval_link_problem says why */
} NavalLinkState;

typedef enum NavalProblem {
    NAVAL_PROBLEM_NONE,
    NAVAL_PROBLEM_NO_NETWORK,  /* no Wi-Fi, no route */
    NAVAL_PROBLEM_NO_SERVICE,  /* the relay or the STUN server does not answer */
    NAVAL_PROBLEM_NO_ROOM,     /* no room with that code (or its two hours are over) */
    NAVAL_PROBLEM_FULL,        /* the room has its captains already */
    NAVAL_PROBLEM_BAD_CODE,    /* mistyped: the check does not fit */
    NAVAL_PROBLEM_NOT_REACHED, /* the two never heard each other */
    NAVAL_PROBLEM_LEFT,        /* the other captain closed the link */
    NAVAL_PROBLEM_LOST,        /* the other captain has not been heard for too long */
    NAVAL_PROBLEM_VERSION      /* the relay, or the other captain's program, speaks another version */
} NavalProblem;

typedef struct NavalNear { /* a room near (local) */
    char name[24];         /* the host's name, as given to naval_link_host */
    uint32_t id;           /* for naval_link_join_near */
} NavalNear;

/* Where the services are, "HOST:PORT"; NULL, "" or a text that is not that: the default (127.0.0.1:7465 and
 * stun.l.google.com:19302). Without a port: 7465 (relay.py's) and 3478, but 80 for a web address, one with a scheme or
 * at workers.dev. A scheme before it ("https://") and a path after it are otherwise ignored: the relay's path is always
 * /room, over plain TCP. Call before opening; it holds for every link opened after. */
void naval_link_services(const char *relay, const char *stun);
int naval_link_has_relay(void); /* a relay was given, not the default */

int naval_link_host(NavalWay way, const char *name, uint32_t now_ms);
/* `code`: digits '0' to '5' for a room, the characters of a direct code (small letters, spaces and dashes are taken; I
 * and L read as 1, O as 0). 0 at once when it cannot be a code (NAVAL_PROBLEM_BAD_CODE). */
int naval_link_join(NavalWay way, const char *code, const char *name, uint32_t now_ms);

/* Direct, hosting: the guest's code, when the guest's console says it is needed (the state stays WAITING). 0 for a
 * mistyped one: naval_link_problem is NAVAL_PROBLEM_BAD_CODE then, and the link goes on. */
int naval_link_other_code(const char *code, uint32_t now_ms);

/* Local: listen for rooms near, list them, join one. */
int naval_link_search(uint32_t now_ms);
int naval_link_near(NavalNear out[NAVAL_NEAR_MOST]);
int naval_link_join_near(uint32_t id, const char *name, uint32_t now_ms);

void naval_link_poll(uint32_t now_ms);
NavalLinkState naval_link_state(void);
NavalProblem naval_link_problem(void);
const char *naval_link_code(void); /* what to say to the other captain: stones, or a direct code; "" when not known */
int naval_link_is_host(void);
int naval_link_wants_other_code(void); /* direct, joining: a few seconds without hearing the host: naval_link_code is
                                        * to be said to the host's captain, for naval_link_other_code there */
unsigned naval_link_round_trip(void);  /* milliseconds, 0 when not known */

/* A message to the other captain; kept and sent again until it has arrived. 0 when there is no link or no room for it
 * (16 wait at most). */
int naval_link_send(const void *message, unsigned size);
/* The next message from the other captain: its size, or 0 when there is none. `room`: NAVAL_MESSAGE_MOST, since a
 * message longer than it stays where it is. What came before the link was over can still be read until it is closed. */
unsigned naval_link_receive(void *message, unsigned room);

/* Tells the other captain (NAVAL_PROBLEM_LEFT there). Messages on their way may be lost with it. The goodbye is said
 * several times over half a second by naval_link_poll, so go on calling that; opening another link at once works
 * too. */
void naval_link_close(void);

/* The local way's packets are UDP broadcasts on the local network; naval_carrier.h says how the 3DS's local wireless
 * takes their place. */

#endif
