/* A match between two captains: naval_session.h. */
#include <stdio.h>
#include <string.h>

#include "naval_link.h"
#include "naval_session.h"

#define PROTOCOL 2

enum { HELLO = 1, ROOM, SHIP, START, SEED_HASH, SEED, ORDERS_HASH, ORDERS, STATE, PHRASE, AGAIN, SURRENDER, DOCK };

typedef struct Promise { /* what the other captain promised, and what kept it */
    uint8_t hash[32], secret[16];
    uint8_t have_hash, have_open, sent_hash, sent_open;
} Promise;

typedef struct Session {
    NavalStage stage;
    NavalTrouble trouble;
    int practice, skill, host;
    uint32_t now, since, luck;
    char name[NAVAL_NAME], their_name[NAVAL_NAME];
    int greeted;
    NavalRules rules;
    uint8_t edition; /* of the rules: a "ready" said to an earlier one does not count */
    int ship[2], ready[2]; /* mine, theirs */
    NavalFit fit[2], chosen[NAVAL_SHIPS]; /* what this captain last put on each ship: the host may start with one already changed for another */
    int rival_fitted; /* practice: fit[1] was given */
    uint32_t offered; /* bit i: chosen[i] is there */
    Promise mine, theirs;
    uint8_t seed[NAVAL_SEED];
    NavalOrders draft, orders[2]; /* mine, theirs */
    NavalMatch match, before;
    NavalTurn turn;
    uint8_t state[32];          /* after the last turn played here */
    int state_turn, their_state_turn; /* how many each console has told */
    uint8_t their_state[32];
    int again[2];
    int docked; /* the other captain went back to the dock */
    int table;  /* this turn's order table is on the screen: its clock runs */
    int heard;
} Session;

static Session s;

/* Random bytes for promises: the system's, stirred with the time in case a system has none to give. */
int naval_random(void *out, unsigned size); /* naval_random.c */

uint32_t naval_session_test_seed;
int (*naval_session_test_rival)(NavalOrders *orders);

static void fresh_bytes(uint8_t *out, unsigned size)
{
    static uint8_t pool[32];
    static uint32_t count;
    uint8_t mixed[72];
    unsigned at, i;

    for (at = 0; at < size; at += 32) {
        memcpy(mixed, pool, 32);
        memset(mixed + 32, 0, 32);
        if (!s.practice || !naval_session_test_seed) (void)naval_random(mixed + 32, 32);
        else memcpy(mixed + 32, &naval_session_test_seed, sizeof naval_session_test_seed);
        count++;
        for (i = 0; i < 4; i++) mixed[64 + i] = (uint8_t)(count >> (8 * i)), mixed[68 + i] = (uint8_t)(s.now >> (8 * i));
        naval_sha256(mixed, sizeof mixed, pool);
        naval_sha256(pool, sizeof pool, mixed);
        memcpy(out + at, mixed, size - at < 32 ? size - at : 32);
    }
}

static void broken(NavalTrouble trouble)
{
    if (s.stage == NAVAL_STAGE_BROKEN || s.stage == NAVAL_STAGE_NONE) return;
    s.stage = NAVAL_STAGE_BROKEN;
    s.trouble = trouble;
}

static void send(uint8_t kind, const void *body, unsigned size)
{
    uint8_t message[1 + 80];

    if (s.practice || size > sizeof message - 1) return;
    message[0] = kind;
    if (size) memcpy(message + 1, body, size);
    if (!naval_link_send(message, size + 1)) broken(NAVAL_TROUBLE_LINK);
}

static void send_ship(void)
{
    uint8_t body[3] = {(uint8_t)s.ship[0], (uint8_t)s.ready[0], s.edition};
    if (s.ship[0] < 0) return; /* none chosen yet */
    send(SHIP, body, sizeof body);
}

static void send_rules(void)
{
    uint8_t body[2] = {s.rules.all_ships, s.edition};
    send(ROOM, body, sizeof body);
}

void naval_session_start(const char *name, const char *rival, int skill, uint32_t now_ms)
{
    int practice = rival != NULL;
    unsigned i;

    memset(&s, 0, sizeof s);
    s.now = s.since = now_ms;
    s.luck = now_ms * 2654435761u | 1;
    s.practice = practice, s.skill = skill;
    s.host = practice || naval_link_is_host();
    s.ship[0] = s.ship[1] = -1;
    s.heard = -1;
    for (i = 0; name && name[i] && i < NAVAL_NAME - 1; i++) s.name[i] = name[i];
    s.stage = practice ? NAVAL_STAGE_DOCK : NAVAL_STAGE_MEETING;
    if (practice) snprintf(s.their_name, sizeof s.their_name, "%s", rival);
}

static void to_dock(void)
{
    s.stage = NAVAL_STAGE_DOCK;
    s.ready[0] = s.ready[1] = 0;
    s.again[0] = s.again[1] = s.docked = 0;
    memset(&s.mine, 0, sizeof s.mine), memset(&s.theirs, 0, sizeof s.theirs);
}

/* -- the seed, made by both, and what is on both ships ---------------------------------------------------- */

/* A captain's half of the seed and the ship's fit, promised together and opened together: neither chooses a gun knowing
 * the other's. */
#define OPENING (16 + NAVAL_FIT_PLACES)

static void opening_text(uint8_t text[OPENING])
{
    memcpy(text, s.mine.secret, 16);
    memcpy(text + 16, s.fit[0].place, NAVAL_FIT_PLACES);
}

static void cast(void)
{
    uint8_t text[OPENING];

    s.stage = NAVAL_STAGE_CASTING;
    memset(&s.mine, 0, sizeof s.mine), memset(&s.theirs, 0, sizeof s.theirs);
    fresh_bytes(s.mine.secret, sizeof s.mine.secret);
    opening_text(text);
    naval_sha256(text, sizeof text, s.mine.hash);
    send(SEED_HASH, s.mine.hash, 32);
    s.mine.sent_hash = 1;
}

static void next_turn(void)
{
    memset(&s.mine, 0, sizeof s.mine), memset(&s.theirs, 0, sizeof s.theirs);
    memset(&s.draft, 0, sizeof s.draft);
    s.table = 0;
    s.stage = NAVAL_STAGE_PLANNING;
}

static void begin_match(void)
{
    uint8_t both[32], digest[32];
    NavalShip ship[2];
    int me = naval_session_side();

    memcpy(both + 16 * me, s.mine.secret, 16);
    memcpy(both + 16 * (me ^ 1), s.theirs.secret, 16);
    naval_sha256(both, sizeof both, digest);
    memcpy(s.seed, digest, NAVAL_SEED);
    naval_fit_ship(s.ship[0], &s.fit[0], &ship[me]);
    naval_fit_ship(s.ship[1], &s.fit[1], &ship[me ^ 1]);
    naval_match_start(&s.match, s.seed, &ship[0], &ship[1]);
    s.again[0] = s.again[1] = 0;
    s.state_turn = s.their_state_turn = 0;
    next_turn();
}

/* Both said ready: the host says so, once, with what was chosen. A guest who takes "ready" back while this is on its way
 * has said it too late. */
static void host_starts(void)
{
    uint8_t body[3] = {(uint8_t)s.ship[0], (uint8_t)s.ship[1], s.rules.all_ships};

    if (!s.host || s.stage != NAVAL_STAGE_DOCK || !s.ready[0] || !s.ready[1] || s.ship[1] < 0) return;
    send(START, body, sizeof body);
    cast();
}

static void open_seed(void)
{
    uint8_t text[OPENING];

    if (s.stage != NAVAL_STAGE_CASTING) return;
    if (s.theirs.have_hash && !s.mine.sent_open) opening_text(text), send(SEED, text, sizeof text), s.mine.sent_open = 1;
    if (s.mine.sent_open && s.theirs.have_open) begin_match();
}

/* -- a turn --------------------------------------------------------------------------------------------- */

static void orders_text(const NavalOrders *orders, const uint8_t secret[16], int turn, uint8_t text[3 * NAVAL_PHASES + 17])
{
    int i;

    for (i = 0; i < NAVAL_PHASES; i++) {
        text[3 * i] = orders->phase[i].kind, text[3 * i + 1] = orders->phase[i].what, text[3 * i + 2] = orders->phase[i].phase;
    }
    memcpy(text + 3 * NAVAL_PHASES, secret, 16);
    text[3 * NAVAL_PHASES + 16] = (uint8_t)turn; /* the promise of one turn is worth nothing in another */
}

static void play(void)
{
    NavalOrders orders[2];
    int me = naval_session_side();

    orders[me] = s.orders[0], orders[me ^ 1] = s.orders[1];
    s.before = s.match;
    naval_play(&s.match, orders, &s.turn);
    naval_match_digest(&s.match, s.state);
    s.state_turn++;
    send(STATE, s.state, 32);
    memset(&s.theirs, 0, sizeof s.theirs); /* what comes from now on is for the next turn */
    s.stage = NAVAL_STAGE_SHOWING;
}

static void open_orders(void)
{
    uint8_t text[3 * NAVAL_PHASES + 17];

    if (s.stage != NAVAL_STAGE_SEALED) return;
    if (!s.mine.sent_open && s.theirs.have_hash) {
        orders_text(&s.orders[0], s.mine.secret, s.match.turn, text);
        send(ORDERS, text, 3 * NAVAL_PHASES + 16);
        s.mine.sent_open = 1;
    }
    if (s.mine.sent_open && s.theirs.have_open) play();
}

void naval_session_draft(const NavalOrders *orders) { s.draft = *orders; }

void naval_session_open_table(void)
{
    if (s.stage != NAVAL_STAGE_PLANNING || s.table) return;
    s.table = 1;
    s.since = s.now;
}

int naval_session_table_open(void) { return s.stage == NAVAL_STAGE_PLANNING && s.table; }

void naval_session_practice_skill(int skill)
{
    s.skill = skill;
}

void naval_session_practice_rival(int ship, const NavalFit *fit)
{
    if (!s.practice || s.stage != NAVAL_STAGE_DOCK || ship < 0 || ship >= NAVAL_SHIPS) return;
    s.ship[1] = ship;
    s.rival_fitted = fit != NULL;
    if (fit) s.fit[1] = *fit;
}

void naval_session_order(const NavalOrders *orders)
{
    uint8_t text[3 * NAVAL_PHASES + 17];

    if (s.stage != NAVAL_STAGE_PLANNING) return;
    s.orders[0] = *orders;
    naval_orders_mend(&s.match, naval_session_side(), &s.orders[0]);
    fresh_bytes(s.mine.secret, sizeof s.mine.secret);
    orders_text(&s.orders[0], s.mine.secret, s.match.turn, text);
    naval_sha256(text, sizeof text, s.mine.hash);
    send(ORDERS_HASH, s.mine.hash, 32);
    s.mine.sent_hash = 1;
    s.stage = NAVAL_STAGE_SEALED;
    s.since = s.now;
    if (s.practice) {
        if (!naval_session_test_rival || !naval_session_test_rival(&s.orders[1]))
            naval_plan(&s.match, naval_session_side() ^ 1, s.skill, &s.luck, &s.orders[1]);
        s.theirs.have_hash = s.theirs.have_open = 1;
    }
    open_orders();
}

void naval_session_shown(void)
{
    if (s.stage != NAVAL_STAGE_SHOWING) return;
    if (s.match.end) s.stage = NAVAL_STAGE_OVER;
    else {
        /* What the other captain has sent for the next turn came while this one was shown: kept. */
        Promise kept = s.theirs;
        next_turn();
        s.theirs = kept;
    }
}

/* The other console's result for the same turn; they may come in either order. */
static void compare_states(void)
{
    if (s.their_state_turn == s.state_turn && s.state_turn > 0 && memcmp(s.state, s.their_state, 32) != 0)
        broken(NAVAL_TROUBLE_STATE);
}

/* -- messages ------------------------------------------------------------------------------------------- */

static void take(const uint8_t *message, unsigned size)
{
    const uint8_t *body = message + 1;
    uint8_t text[3 * NAVAL_PHASES + 17], digest[32];
    unsigned length = size - 1, i;

    /* Every change of stage a message brings is made here, before the next message is looked at: the other captain's next
     * one counts on it. */
    if (!s.greeted && message[0] != HELLO) { broken(NAVAL_TROUBLE_CHEAT); return; }
    switch (message[0]) {
    case HELLO:
        if (length < 3) { broken(NAVAL_TROUBLE_CHEAT); return; }
        if (body[0] != PROTOCOL || body[1] != NAVAL_RULES_VERSION || body[2] != NAVAL_SHIPS) { broken(NAVAL_TROUBLE_VERSION); return; }
        for (i = 0; i < NAVAL_NAME - 1 && i + 3 < length && body[i + 3]; i++)
            s.their_name[i] = (char)(body[i + 3] < 32 || body[i + 3] == 127 ? ' ' : body[i + 3]);
        s.their_name[i] = '\0';
        s.greeted = 1;
        break;
    case ROOM:
        if (length != 2 || s.host || s.stage == NAVAL_STAGE_CASTING) break;
        s.rules.all_ships = body[0] != 0, s.edition = body[1];
        s.ready[0] = s.ready[1] = 0;
        break;
    case SHIP:
        if (length != 3 || body[0] >= NAVAL_SHIPS) { broken(NAVAL_TROUBLE_CHEAT); return; }
        if (s.stage > NAVAL_STAGE_DOCK) break;
        s.ship[1] = body[0], s.ready[1] = body[1] != 0 && body[2] == s.edition;
        host_starts();
        break;
    case START:
        if (length != 3 || s.host || body[0] >= NAVAL_SHIPS || body[1] >= NAVAL_SHIPS || !(s.offered >> body[1] & 1) || s.stage != NAVAL_STAGE_DOCK) {
            broken(NAVAL_TROUBLE_CHEAT);
            return;
        }
        s.ship[1] = body[0], s.ship[0] = body[1];
        s.fit[0] = s.chosen[s.ship[0]];
        s.rules.all_ships = body[2] != 0;
        cast();
        break;
    case SEED_HASH:
        if (s.stage != NAVAL_STAGE_CASTING) break; /* from a match one of the two no longer wants */
        if (length != 32 || s.theirs.have_hash) { broken(NAVAL_TROUBLE_CHEAT); return; }
        memcpy(s.theirs.hash, body, 32), s.theirs.have_hash = 1;
        open_seed();
        break;
    case SEED:
        if (s.stage != NAVAL_STAGE_CASTING) break;
        if (length != OPENING || !s.theirs.have_hash || s.theirs.have_open) { broken(NAVAL_TROUBLE_CHEAT); return; }
        memcpy(s.theirs.secret, body, 16);
        memcpy(s.fit[1].place, body + 16, NAVAL_FIT_PLACES);
        naval_sha256(body, OPENING, digest);
        if (memcmp(digest, s.theirs.hash, 32) || !naval_fit_right(s.ship[1], &s.fit[1])) { broken(NAVAL_TROUBLE_CHEAT); return; }
        s.theirs.have_open = 1;
        open_seed();
        break;
    case ORDERS_HASH:
        if (s.stage < NAVAL_STAGE_PLANNING || s.stage > NAVAL_STAGE_SHOWING) break; /* after a surrender */
        /* While this console still shows the turn before, the other may be at the next: the promise is for that one. */
        if (length != 32 || s.theirs.have_hash) { broken(NAVAL_TROUBLE_CHEAT); return; }
        memcpy(s.theirs.hash, body, 32), s.theirs.have_hash = 1;
        open_orders();
        break;
    case ORDERS:
        if (s.stage < NAVAL_STAGE_PLANNING || s.stage > NAVAL_STAGE_SHOWING) break;
        if (length != 3 * NAVAL_PHASES + 16 || !s.theirs.have_hash || s.theirs.have_open || !s.mine.sent_open ||
            s.stage != NAVAL_STAGE_SEALED) {
            broken(NAVAL_TROUBLE_CHEAT);
            return;
        }
        memcpy(text, body, length);
        text[length] = s.match.turn;
        naval_sha256(text, sizeof text, digest);
        if (memcmp(digest, s.theirs.hash, 32)) { broken(NAVAL_TROUBLE_CHEAT); return; }
        for (i = 0; i < NAVAL_PHASES; i++) s.orders[1].phase[i] = (NavalOrder){body[3 * i], body[3 * i + 1], body[3 * i + 2]};
        s.theirs.have_open = 1;
        open_orders();
        break;
    case STATE:
        if (length != 32) { broken(NAVAL_TROUBLE_CHEAT); return; }
        memcpy(s.their_state, body, 32);
        s.their_state_turn++;
        compare_states();
        break;
    case PHRASE:
        if (length == 1 && body[0] < NAVAL_PHRASES) s.heard = body[0];
        break;
    case AGAIN:
        if (s.stage != NAVAL_STAGE_SHOWING && s.stage != NAVAL_STAGE_OVER) break;
        s.again[1] = 1;
        if (s.stage == NAVAL_STAGE_OVER && s.again[0]) cast();
        break;
    case SURRENDER:
        if (s.stage < NAVAL_STAGE_PLANNING || s.stage > NAVAL_STAGE_SHOWING || s.match.end) break;
        s.match.end = NAVAL_SUNK, s.match.winner = (uint8_t)naval_session_side();
        s.stage = NAVAL_STAGE_OVER;
        break;
    case DOCK:
        if (s.stage == NAVAL_STAGE_CASTING) to_dock(); /* no other match after all */
        else if (s.stage != NAVAL_STAGE_DOCK) { s.docked = 1; break; } /* this captain still looks at the result */
        s.ready[1] = 0;
        send_ship();
        break;
    default: break; /* a later version's: this one's rules do not need it */
    }
}

void naval_session_poll(uint32_t now_ms)
{
    uint8_t message[NAVAL_MESSAGE_MOST];
    unsigned size;

    s.now = now_ms;
    if (s.stage == NAVAL_STAGE_NONE) return;
    if (!s.practice) {
        NavalLinkState state;
        naval_link_poll(now_ms);
        while (s.stage != NAVAL_STAGE_BROKEN && (size = naval_link_receive(message, sizeof message)) > 0) take(message, size);
        state = naval_link_state();
        if (state == NAVAL_LINK_FAILED || state == NAVAL_LINK_CLOSED)
            broken(naval_link_problem() == NAVAL_PROBLEM_LEFT ? NAVAL_TROUBLE_LEFT : NAVAL_TROUBLE_LINK);
    }
    switch (s.stage) {
    case NAVAL_STAGE_MEETING:
        if (!s.mine.sent_hash) { /* the greeting, once */
            uint8_t body[3 + NAVAL_NAME] = {PROTOCOL, NAVAL_RULES_VERSION, NAVAL_SHIPS};
            memcpy(body + 3, s.name, NAVAL_NAME);
            send(HELLO, body, sizeof body);
            s.mine.sent_hash = 1;
        }
        if (s.greeted) {
            to_dock();
            if (s.host) send_rules();
            send_ship();
        }
        break;
    case NAVAL_STAGE_DOCK:
        if (s.practice && s.ship[1] < 0) s.ship[1] = (int)((s.luck >> 8) % NAVAL_SHIPS);
        if (s.practice) s.ready[1] = 1;
        host_starts();
        break;
    case NAVAL_STAGE_CASTING:
        if (!s.practice) break;
        fresh_bytes(s.theirs.secret, sizeof s.theirs.secret);
        if (!s.rival_fitted) naval_harbour_fit(s.ship[1], s.theirs.secret[0] % NAVAL_FITS, &s.fit[1]);
        begin_match();
        break;
    case NAVAL_STAGE_PLANNING:
        if (!naval_session_left_ms()) naval_session_order(&s.draft);
        break;
    default: break;
    }
}

void naval_session_leave(void)
{
    if (s.stage != NAVAL_STAGE_NONE && !s.practice) naval_link_close();
    memset(&s, 0, sizeof s);
}

/* -- what the screens ask ------------------------------------------------------------------------------- */

NavalStage naval_session_stage(void) { return s.stage; }
NavalTrouble naval_session_trouble(void) { return s.trouble; }
int naval_session_is_host(void) { return s.host; }
int naval_session_away(void) { return !s.practice && naval_link_state() == NAVAL_LINK_AWAY; }
int naval_session_side(void) { return s.host ? 0 : 1; }
const char *naval_session_my_name(void) { return s.name; }
const char *naval_session_their_name(void) { return s.their_name; }
int naval_session_my_ship(void) { return s.ship[0]; }
int naval_session_their_ship(void) { return s.ship[1]; }
int naval_session_am_ready(void) { return s.ready[0]; }
int naval_session_they_ready(void) { return s.ready[1]; }
const NavalFit *naval_session_my_fit(void) { return &s.fit[0]; }
const NavalFit *naval_session_their_fit(void) { return &s.fit[1]; }
NavalRules naval_session_rules(void) { return s.rules; }
const NavalMatch *naval_session_match(void) { return &s.match; }
const NavalMatch *naval_session_before(void) { return &s.before; }
const NavalTurn *naval_session_turn(void) { return &s.turn; }
int naval_session_they_sealed(void) { return s.theirs.have_hash; }
int naval_session_they_again(void) { return s.again[1]; }

uint32_t naval_session_left_ms(void)
{
    uint32_t gone = s.table ? s.now - s.since : 0;
    return s.stage != NAVAL_STAGE_PLANNING || gone >= NAVAL_PLAN_MS ? 0 : NAVAL_PLAN_MS - gone;
}

void naval_session_choose(int ship, const NavalFit *fit)
{
    if (s.stage != NAVAL_STAGE_DOCK || ship < 0 || ship >= NAVAL_SHIPS) return;
    s.fit[0] = *fit;
    if (!naval_fit_right(ship, &s.fit[0])) naval_fit_mend(ship, &s.fit[0]);
    s.chosen[ship] = s.fit[0], s.offered |= 1u << ship;
    if (ship == s.ship[0] && !s.ready[0]) return;
    s.ship[0] = ship, s.ready[0] = 0;
    send_ship();
}

void naval_session_ready(int ready)
{
    if (s.stage != NAVAL_STAGE_DOCK || s.ship[0] < 0 || s.ready[0] == (ready != 0)) return;
    s.ready[0] = ready != 0;
    send_ship();
    host_starts();
}

void naval_session_set_rules(NavalRules rules)
{
    if (!s.host || s.stage != NAVAL_STAGE_DOCK) return;
    s.rules = rules;
    s.edition++;
    s.ready[0] = s.ready[1] = 0;
    send_rules(), send_ship();
}

void naval_session_surrender(void)
{
    if (s.stage < NAVAL_STAGE_PLANNING || s.stage > NAVAL_STAGE_SHOWING || s.match.end) return;
    send(SURRENDER, NULL, 0);
    s.match.end = NAVAL_SUNK, s.match.winner = (uint8_t)(naval_session_side() ^ 1);
    s.stage = NAVAL_STAGE_OVER;
}

void naval_session_again(void)
{
    if (s.stage != NAVAL_STAGE_OVER || s.again[0]) return;
    if (s.docked) { naval_session_to_dock(); return; }
    s.again[0] = 1;
    send(AGAIN, NULL, 0);
    if (s.practice || s.again[1]) cast();
}

void naval_session_to_dock(void)
{
    if (s.stage != NAVAL_STAGE_OVER) return;
    send(DOCK, NULL, 0);
    to_dock();
    send_ship();
    if (s.practice) s.ship[1] = -1, s.luck = s.luck * 1103515245 + 12345;
}

void naval_session_say(int phrase)
{
    uint8_t body = (uint8_t)phrase;
    if (phrase >= 0 && phrase < NAVAL_PHRASES && s.stage > NAVAL_STAGE_MEETING && s.stage < NAVAL_STAGE_BROKEN) send(PHRASE, &body, 1);
}

int naval_session_heard(void)
{
    int heard = s.heard;
    s.heard = -1;
    return heard;
}
