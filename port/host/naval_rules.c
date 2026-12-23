/* The rules of a battle between two captains: naval_rules.h. No floating point, no static state, no order of evaluation
 * that a compiler may choose: the two consoles must agree. */
#include <string.h>

#include "naval_rules.h"

/* -- SHA-256 (FIPS 180-4) ----------------------------------------------------------------------------- */

static uint32_t turned(uint32_t value, int by) { return value >> by | value << (32 - by); }

static void sha256_block(uint32_t state[8], const uint8_t *block)
{
    static const uint32_t k[64] = {
        0x428A2F98, 0x71374491, 0xB5C0FBCF, 0xE9B5DBA5, 0x3956C25B, 0x59F111F1, 0x923F82A4, 0xAB1C5ED5,
        0xD807AA98, 0x12835B01, 0x243185BE, 0x550C7DC3, 0x72BE5D74, 0x80DEB1FE, 0x9BDC06A7, 0xC19BF174,
        0xE49B69C1, 0xEFBE4786, 0x0FC19DC6, 0x240CA1CC, 0x2DE92C6F, 0x4A7484AA, 0x5CB0A9DC, 0x76F988DA,
        0x983E5152, 0xA831C66D, 0xB00327C8, 0xBF597FC7, 0xC6E00BF3, 0xD5A79147, 0x06CA6351, 0x14292967,
        0x27B70A85, 0x2E1B2138, 0x4D2C6DFC, 0x53380D13, 0x650A7354, 0x766A0ABB, 0x81C2C92E, 0x92722C85,
        0xA2BFE8A1, 0xA81A664B, 0xC24B8B70, 0xC76C51A3, 0xD192E819, 0xD6990624, 0xF40E3585, 0x106AA070,
        0x19A4C116, 0x1E376C08, 0x2748774C, 0x34B0BCB5, 0x391C0CB3, 0x4ED8AA4A, 0x5B9CCA4F, 0x682E6FF3,
        0x748F82EE, 0x78A5636F, 0x84C87814, 0x8CC70208, 0x90BEFFFA, 0xA4506CEB, 0xBEF9A3F7, 0xC67178F2};
    uint32_t w[64], v[8];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (uint32_t)block[4 * i] << 24 | (uint32_t)block[4 * i + 1] << 16 | (uint32_t)block[4 * i + 2] << 8 |
               block[4 * i + 3];
    }
    for (; i < 64; i++) {
        uint32_t a = w[i - 15], b = w[i - 2];
        w[i] = w[i - 16] + (turned(a, 7) ^ turned(a, 18) ^ a >> 3) + w[i - 7] + (turned(b, 17) ^ turned(b, 19) ^ b >> 10);
    }
    memcpy(v, state, sizeof v);
    for (i = 0; i < 64; i++) {
        uint32_t e = v[4], a = v[0];
        uint32_t one = v[7] + (turned(e, 6) ^ turned(e, 11) ^ turned(e, 25)) + ((e & v[5]) ^ (~e & v[6])) + k[i] + w[i];
        uint32_t two = (turned(a, 2) ^ turned(a, 13) ^ turned(a, 22)) + ((a & v[1]) ^ (a & v[2]) ^ (v[1] & v[2]));
        memmove(v + 1, v, 7 * sizeof v[0]);
        v[4] += one;
        v[0] = one + two;
    }
    for (i = 0; i < 8; i++) state[i] += v[i];
}

void naval_sha256(const void *data, unsigned size, uint8_t digest[32])
{
    uint32_t state[8] = {0x6A09E667, 0xBB67AE85, 0x3C6EF372, 0xA54FF53A, 0x510E527F, 0x9B05688C, 0x1F83D9AB, 0x5BE0CD19};
    const uint8_t *bytes = data;
    uint8_t last[128];
    unsigned at = 0, left, blocks, i;

    for (; size - at >= 64; at += 64) sha256_block(state, bytes + at);
    left = size - at;
    memset(last, 0, sizeof last);
    if (left) memcpy(last, bytes + at, left);
    last[left] = 0x80;
    blocks = left < 56 ? 1 : 2;
    for (i = 0; i < 4; i++) last[64 * blocks - 1 - i] = (uint8_t)((size << 3) >> (8 * i));
    last[64 * blocks - 5] = (uint8_t)(size >> 29);
    for (i = 0; i < blocks; i++) sha256_block(state, last + 64 * i);
    for (i = 0; i < 32; i++) digest[i] = (uint8_t)(state[i / 4] >> (24 - 8 * (i & 3)));
}

/* -- luck: a stream for each turn and use, all from the match's seed ------------------------------------ */

typedef struct Luck { uint32_t a, b, c, d; } Luck;

static Luck luck_of(const uint8_t seed[NAVAL_SEED], int turn, char use)
{
    uint8_t text[NAVAL_SEED + 2], digest[32];
    uint32_t word[4];
    Luck luck;
    int i;

    memcpy(text, seed, NAVAL_SEED);
    text[NAVAL_SEED] = (uint8_t)turn, text[NAVAL_SEED + 1] = (uint8_t)use;
    naval_sha256(text, sizeof text, digest);
    for (i = 0; i < 4; i++) {
        word[i] = digest[4 * i] | (uint32_t)digest[4 * i + 1] << 8 | (uint32_t)digest[4 * i + 2] << 16 |
                  (uint32_t)digest[4 * i + 3] << 24;
    }
    luck.a = word[0], luck.b = word[1], luck.c = word[2], luck.d = word[3] | 1;
    return luck;
}

/* xoshiro128++'s step. */
static uint32_t draw(Luck *s)
{
    uint32_t result = turned(s->a + s->d, 25) + s->a, t = s->b << 9;
    s->c ^= s->a, s->d ^= s->b, s->b ^= s->c, s->a ^= s->d, s->c ^= t, s->d = turned(s->d, 21);
    return result;
}

static int below(Luck *s, int most) { return (int)((uint64_t)draw(s) * (uint32_t)most >> 32); }

/* -- the wind ------------------------------------------------------------------------------------------- */

/* The phases are paired and what one side has in a phase the other has in its twin, so a turn's wind favours nobody. */
static void make_wind(const NavalMatch *match, int turn, NavalWind *wind)
{
    static const uint8_t aims[6] = {40, 60, 75, 90, 100, 100}, harms[6] = {80, 100, 100, 100, 130, 150};
    Luck luck = luck_of(match->seed, turn, 'w');
    int order[NAVAL_PHASES] = {0, 1, 2, 3}, i;

    for (i = NAVAL_PHASES - 1; i > 0; i--) {
        int k = below(&luck, i + 1), kept = order[i];
        order[i] = order[k], order[k] = kept;
    }
    for (i = 0; i < NAVAL_PHASES; i += 2) {
        NavalWind *one = &wind[order[i]], *two = &wind[order[i + 1]];
        int great = turn > 1 && below(&luck, 100) < 35;
        one->aim[0] = two->aim[1] = aims[below(&luck, 6)];
        one->aim[1] = two->aim[0] = aims[below(&luck, 6)];
        one->harm[0] = two->harm[1] = harms[below(&luck, 6)];
        one->harm[1] = two->harm[0] = harms[below(&luck, 6)];
        one->great[0] = two->great[1] = (uint8_t)great;
        one->great[1] = two->great[0] = 0;
        one->first = (uint8_t)below(&luck, 2);
        two->first = one->first ^ 1;
    }
}

/* -- the match ------------------------------------------------------------------------------------------ */

void naval_match_start(NavalMatch *match, const uint8_t seed[NAVAL_SEED], const NavalShip *a, const NavalShip *b)
{
    int i;

    memset(match, 0, sizeof *match);
    memcpy(match->seed, seed, NAVAL_SEED);
    match->turn = 1;
    match->side[0].ship = *a, match->side[1].ship = *b;
    for (i = 0; i < 2; i++) {
        NavalSide *side = &match->side[i];
        side->hull = side->ship.hull;
        side->spirit = side->ship.spirit_most / 2;
        side->repairs = NAVAL_REPAIRS;
    }
    make_wind(match, 1, match->wind);
    make_wind(match, 2, match->wind + NAVAL_PHASES);
}

static const NavalWeapon *weapon_of(const NavalMatch *match, int side, int weapon)
{
    const NavalWeapon *found;
    if (weapon < 0 || weapon >= NAVAL_WEAPONS) return NULL;
    found = &match->side[side].ship.weapon[weapon];
    return found->kind < NAVAL_NO_WEAPON ? found : NULL;
}

static int focus_gives(const NavalShip *ship) { return (ship->spirit_gain * 5 + 4) / 8; }
static int repair_costs(const NavalShip *ship) { return ship->spirit_gain / 2; }
static int32_t repair_gives(const NavalShip *ship) { return ship->hull * 14 / 100; }

static int order_spirit(const NavalMatch *match, int side, const NavalOrder *order)
{
    const NavalShip *ship = &match->side[side].ship;
    const NavalWeapon *weapon;

    switch (order->kind) {
    case NAVAL_FOCUS: return focus_gives(ship);
    case NAVAL_REPAIR: return -repair_costs(ship);
    case NAVAL_FIRE: weapon = weapon_of(match, side, order->weapon); return weapon ? -weapon->cost : 0;
    default: return 0;
    }
}

int naval_spirit_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase)
{
    int spirit = match->side[side].spirit, most = match->side[side].ship.spirit_most, i;

    for (i = 0; i < phase; i++) {
        spirit += order_spirit(match, side, &orders->phase[i]);
        if (spirit > most) spirit = most;
    }
    return spirit;
}

int naval_reach(const NavalMatch *match, int phase)
{
    int last = match->turn < NAVAL_TURNS ? 2 * NAVAL_PHASES - 1 : NAVAL_PHASES - 1;
    return phase + NAVAL_REACH < last ? phase + NAVAL_REACH : last;
}

NavalRefusal naval_order_refused(const NavalMatch *match, int side, const NavalOrders *orders, int phase,
                                 const NavalOrder *order)
{
    const NavalWeapon *weapon;
    int repairs = match->side[side].repairs, i;

    if (order->kind == NAVAL_FIRE) {
        weapon = weapon_of(match, side, order->weapon);
        if (!weapon) return NAVAL_NOT_ARMED;
        if (weapon->kind == NAVAL_GREAT && !match->wind[phase].great[side]) return NAVAL_NO_WIND;
        if (weapon->kind == NAVAL_TORPEDO && (order->phase <= phase || order->phase > naval_reach(match, phase))) return NAVAL_NO_ROOM;
    } else if (order->kind == NAVAL_REPAIR) {
        for (i = 0; i < phase; i++) repairs -= orders->phase[i].kind == NAVAL_REPAIR;
        if (repairs <= 0) return NAVAL_NO_REPAIRS;
    } else if (order->kind > NAVAL_FIRE) {
        return NAVAL_NOT_ARMED;
    }
    if (naval_spirit_before(match, side, orders, phase) + order_spirit(match, side, order) < 0) return NAVAL_NO_SPIRIT;
    return NAVAL_ALLOWED;
}

void naval_orders_mend(const NavalMatch *match, int side, NavalOrders *orders)
{
    static const NavalOrder empty;
    int i;

    for (i = 0; i < NAVAL_PHASES; i++) {
        NavalOrder *order = &orders->phase[i];
        const NavalWeapon *weapon;
        if (naval_order_refused(match, side, orders, i, order) != NAVAL_ALLOWED) *order = empty;
        weapon = order->kind == NAVAL_FIRE ? weapon_of(match, side, order->weapon) : NULL;
        if (!weapon) order->weapon = 0;
        if (!weapon || weapon->kind != NAVAL_TORPEDO) order->phase = 0;
    }
}

int naval_chance(const NavalMatch *match, int side, int weapon, int phase)
{
    const NavalWeapon *fired = weapon_of(match, side, weapon);
    int chance;

    if (!fired) return 0;
    if (fired->accuracy == 255) return 100;
    chance = (fired->accuracy + 10 - match->side[side ^ 1].ship.dodge) * match->wind[phase].aim[side] / 100;
    return chance < 5 ? 5 : chance > 98 ? 98 : chance;
}

/* Before luck, guard and a battery's wear: the game's own shape, twice the power less the other's defence. */
static int32_t plain_damage(const NavalMatch *match, int side, const NavalWeapon *weapon, int phase)
{
    int32_t attack = 2 * weapon->power - match->side[side ^ 1].ship.defence, least = weapon->power / 2;
    int turn = match->turn + (phase >= NAVAL_PHASES), late = turn < NAVAL_LATE_TURN ? 0 : turn - NAVAL_LATE_TURN + 1;

    if (attack < least) attack = least;
    return attack * 10 * match->wind[phase].harm[side] / 100 * (100 + 20 * late) / 100;
}

int32_t naval_damage(const NavalMatch *match, int side, int weapon, int phase)
{
    const NavalWeapon *fired = weapon_of(match, side, weapon);
    return fired ? plain_damage(match, side, fired, phase) : 0;
}

static const uint8_t battery_wear[NAVAL_PHASES] = {100, 70, 50, 40}; /* percent, by the phases since its order */

static void fire(NavalMatch *match, int side, int phase, int from, int weapon, int guarded, Luck *luck, NavalAct *act)
{
    const NavalWeapon *fired = weapon_of(match, side, weapon);
    NavalSide *target = &match->side[side ^ 1];
    /* The same draws whatever happens, so that a shot's luck does not hang on another's. */
    int aim = below(luck, 100), spread = below(luck, 101), edge = below(luck, 100);
    NavalShot *shot;

    if (!fired || act->shots >= NAVAL_SHOTS) return;
    shot = &act->shot[act->shots++];
    shot->weapon = (uint8_t)weapon, shot->from = (uint8_t)from;
    if (aim >= naval_chance(match, side, weapon, phase)) return; /* NAVAL_MISS */
    shot->result = edge < 6 ? NAVAL_CRITICAL : NAVAL_HIT;
    shot->damage = plain_damage(match, side, fired, phase) * (950 + spread) / 1000;
    if (fired->kind == NAVAL_BATTERY) shot->damage = shot->damage * battery_wear[phase - from] / 100;
    if (shot->result == NAVAL_CRITICAL) shot->damage = shot->damage * 3 / 2;
    if (guarded) shot->damage /= 2;
    if (shot->damage < 1) shot->damage = 1;
    target->hull -= shot->damage;
    match->side[side].dealt += shot->damage;
    if (target->hull < 0) target->hull = 0;
}

/* One side's part of a phase: what arrives from the turn before and from its earlier phases, then its own order. */
static void act_phase(NavalMatch *match, int side, int phase, const NavalOrders orders[2], Luck *luck, NavalAct *act)
{
    NavalSide *self = &match->side[side];
    const NavalOrder *order = &orders[side].phase[phase];
    int guarded = orders[side ^ 1].phase[phase].kind == NAVAL_GUARD, spirit = self->spirit, i;

    act->done = 1;
    act->kind = order->kind, act->weapon = order->weapon;
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalComing *torpedo = &self->coming[i];
        if (torpedo->weapon && torpedo->phase == phase) fire(match, side, phase, NAVAL_PHASES + i, torpedo->weapon - 1, guarded, luck, act);
    }
    for (i = 0; i < phase; i++) {
        const NavalOrder *earlier = &orders[side].phase[i];
        const NavalWeapon *weapon = earlier->kind == NAVAL_FIRE ? weapon_of(match, side, earlier->weapon) : NULL;
        if (!weapon) continue;
        if (weapon->kind == NAVAL_BATTERY || (weapon->kind == NAVAL_TORPEDO && earlier->phase == phase))
            fire(match, side, phase, i, earlier->weapon, guarded, luck, act);
    }
    self->spirit = (int16_t)(self->spirit + order_spirit(match, side, order));
    if (self->spirit > self->ship.spirit_most) self->spirit = self->ship.spirit_most;
    if (self->spirit < 0) self->spirit = 0;
    act->spirit = (int16_t)(self->spirit - spirit);
    if (order->kind == NAVAL_REPAIR && self->repairs) {
        int32_t missing = self->ship.hull - self->hull, gives = repair_gives(&self->ship);
        act->repaired = gives < missing ? gives : missing;
        self->hull += act->repaired;
        self->repairs--;
    } else if (order->kind == NAVAL_FIRE) {
        if (weapon_of(match, side, order->weapon)->kind == NAVAL_TORPEDO) act->launched = (uint8_t)(order->phase + 1);
        else fire(match, side, phase, phase, order->weapon, guarded, luck, act);
    }
    act->hull[0] = match->side[0].hull, act->hull[1] = match->side[1].hull;
}

static void finish(NavalMatch *match)
{
    const NavalSide *a = &match->side[0], *b = &match->side[1];
    int64_t left = (int64_t)a->hull * b->ship.hull, right = (int64_t)b->hull * a->ship.hull;

    if (!a->hull || !b->hull) {
        match->end = NAVAL_SUNK;
        match->winner = a->hull ? 0 : 1;
    } else if (match->turn >= NAVAL_TURNS) {
        match->end = left == right ? NAVAL_DRAW : NAVAL_ON_POINTS;
        match->winner = left > right ? 0 : 1;
    }
}

void naval_play(NavalMatch *match, const NavalOrders given[2], NavalTurn *turn)
{
    NavalOrders orders[2];
    Luck luck[2];
    int phase, i;

    memset(turn, 0, sizeof *turn);
    if (match->end) return;
    for (i = 0; i < 2; i++) {
        orders[i] = given[i];
        naval_orders_mend(match, i, &orders[i]);
        luck[i] = luck_of(match->seed, match->turn, i ? 'b' : 'a');
    }
    memcpy(turn->wind, match->wind, sizeof turn->wind);
    for (phase = 0; phase < NAVAL_PHASES && !match->end; phase++) {
        int first = match->wind[phase].first;
        for (i = 0; i < 2 && !match->end; i++) {
            int side = first ^ i;
            act_phase(match, side, phase, orders, &luck[side], &turn->act[phase][side]);
            if (!match->side[0].hull || !match->side[1].hull) finish(match);
        }
        turn->phases++;
    }
    if (!match->end) finish(match);
    if (match->end) return;
    for (i = 0; i < 2; i++) {
        NavalSide *side = &match->side[i];
        side->spirit = (int16_t)(side->spirit + side->ship.spirit_gain);
        if (side->spirit > side->ship.spirit_most) side->spirit = side->ship.spirit_most;
        for (phase = 0; phase < NAVAL_PHASES; phase++) {
            const NavalOrder *order = &orders[i].phase[phase];
            NavalComing *torpedo = &side->coming[phase];
            memset(torpedo, 0, sizeof *torpedo);
            if (order->kind == NAVAL_FIRE && order->phase >= NAVAL_PHASES) { /* mended: only a torpedo has a phase */
                torpedo->weapon = (uint8_t)(order->weapon + 1);
                torpedo->phase = (uint8_t)(order->phase - NAVAL_PHASES);
            }
        }
    }
    match->turn++;
    memcpy(match->wind, match->wind + NAVAL_PHASES, NAVAL_PHASES * sizeof match->wind[0]);
    make_wind(match, match->turn + 1, match->wind + NAVAL_PHASES);
}

static uint8_t *put_bytes(uint8_t *at, uint32_t value, int size)
{
    for (; size > 0; size--, value >>= 8) *at++ = (uint8_t)value;
    return at;
}

/* The state as bytes, field by field: a structure's own bytes hold padding and the machine's order. The ships' figures
 * too: two consoles that read them differently must find out at the first turn. */
void naval_match_digest(const NavalMatch *match, uint8_t digest[32])
{
    uint8_t bytes[NAVAL_SEED + 4 + 2 * 64], *at = bytes;
    int i, k;

    memcpy(at, match->seed, NAVAL_SEED), at += NAVAL_SEED;
    *at++ = NAVAL_RULES_VERSION, *at++ = match->turn, *at++ = match->end, *at++ = match->winner;
    for (i = 0; i < 2; i++) {
        const NavalSide *side = &match->side[i];
        const NavalShip *ship = &side->ship;
        at = put_bytes(at, (uint32_t)side->hull, 4), at = put_bytes(at, (uint32_t)side->dealt, 4);
        at = put_bytes(at, (uint16_t)side->spirit, 2), at = put_bytes(at, side->repairs, 1);
        at = put_bytes(at, (uint16_t)ship->id, 2), at = put_bytes(at, (uint16_t)ship->defence, 2);
        at = put_bytes(at, (uint16_t)ship->dodge, 2), at = put_bytes(at, (uint32_t)ship->hull, 4);
        *at++ = ship->spirit_most, *at++ = ship->spirit_gain;
        for (k = 0; k < NAVAL_PHASES; k++) *at++ = side->coming[k].weapon, *at++ = side->coming[k].phase;
        for (k = 0; k < NAVAL_WEAPONS; k++) {
            const NavalWeapon *weapon = &ship->weapon[k];
            *at++ = weapon->kind, *at++ = weapon->cost, *at++ = weapon->accuracy, *at++ = weapon->slot;
            at = put_bytes(at, (uint16_t)weapon->power, 2);
        }
    }
    naval_sha256(bytes, (unsigned)(at - bytes), digest);
}

/* -- the planner ---------------------------------------------------------------------------------------- */

static uint32_t next_luck(uint32_t *luck)
{
    uint32_t x = *luck ? *luck : 0x9E3779B9;
    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
    return *luck = x;
}

/* What this side's torpedoes of the turn before may do in this phase. */
static int32_t coming_harm(const NavalMatch *match, int side, int phase)
{
    int32_t harm = 0;
    int i;

    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalComing *torpedo = &match->side[side].coming[i];
        if (torpedo->weapon && torpedo->phase == phase)
            harm += naval_damage(match, side, torpedo->weapon - 1, phase) * naval_chance(match, side, torpedo->weapon - 1, phase) / 100;
    }
    return harm;
}

/* What an order is worth in this phase, in hull points: damage by its chance, less what a likely guard takes, spirit at
 * what a cannon makes of it. */
static int32_t worth(const NavalMatch *match, int side, const NavalOrders *orders, int phase, const NavalOrder *order,
                     int32_t spirit_worth)
{
    const NavalSide *self = &match->side[side], *other = &match->side[side ^ 1];
    int32_t value = 0, threat = 0;
    int i;

    if (order->kind == NAVAL_FIRE) {
        const NavalWeapon *weapon = weapon_of(match, side, order->weapon);
        int at = weapon->kind == NAVAL_TORPEDO ? order->phase : phase;
        value = naval_damage(match, side, order->weapon, at) * naval_chance(match, side, order->weapon, at) / 100;
        for (i = phase + 1; weapon->kind == NAVAL_BATTERY && i < NAVAL_PHASES; i++)
            value += naval_damage(match, side, order->weapon, i) * naval_chance(match, side, order->weapon, i) / 100 *
                     battery_wear[i - phase] / 100;
        /* Where a torpedo is seen coming the other captain likely guards. */
        if (at >= NAVAL_PHASES || coming_harm(match, side, at)) value = value * 7 / 10;
        if (value >= other->hull) value += other->ship.hull / 4; /* it may end the match */
        value -= weapon->cost * spirit_worth;
    } else if (order->kind == NAVAL_GUARD) {
        for (i = 0; i < NAVAL_WEAPONS; i++) {
            const NavalWeapon *weapon = weapon_of(match, side ^ 1, i);
            int32_t hurt;
            if (!weapon || weapon->cost > other->spirit || (weapon->kind == NAVAL_GREAT && !match->wind[phase].great[side ^ 1]))
                continue;
            hurt = naval_damage(match, side ^ 1, i, phase) * naval_chance(match, side ^ 1, i, phase) / 100;
            if (hurt > threat) threat = hurt;
        }
        value = threat * 45 / 100 + coming_harm(match, side ^ 1, phase) / 2;
    } else if (order->kind == NAVAL_REPAIR) {
        int32_t missing = self->ship.hull - self->hull, gives = repair_gives(&self->ship);
        value = (gives < missing ? gives : missing) - repair_costs(&self->ship) * spirit_worth;
        value = value * 3 / 4;
    } else {
        int before = naval_spirit_before(match, side, orders, phase), room = self->ship.spirit_most - before;
        int gives = focus_gives(&self->ship);
        value = (gives < room ? gives : room) * spirit_worth;
    }
    return value;
}

void naval_plan(const NavalMatch *match, int side, int skill, uint32_t *luck, NavalOrders *orders)
{
    static const uint8_t noise[4] = {120, 60, 30, 16}; /* percent of an order's worth */
    const NavalShip *ship = &match->side[side].ship;
    int32_t spirit_worth = 0;
    int phase, i, k;

    if (skill < 0) skill = 0;
    if (skill > 3) skill = 3;
    for (i = 0; i < NAVAL_WEAPONS; i++) { /* what spirit makes with the ship's best plain weapon in a middling wind */
        const NavalWeapon *weapon = weapon_of(match, side, i);
        int32_t each;
        if (!weapon || weapon->kind == NAVAL_GREAT || !weapon->cost) continue;
        each = (2 * weapon->power - match->side[side ^ 1].ship.defence) * 10 * 6 / 10 / weapon->cost / 2;
        if (each > spirit_worth) spirit_worth = each;
    }
    memset(orders, 0, sizeof *orders);
    for (phase = 0; phase < NAVAL_PHASES; phase++) {
        NavalOrder tried[4 + NAVAL_WEAPONS * NAVAL_PHASES], best = {NAVAL_FOCUS, 0, 0};
        int32_t most = INT32_MIN;
        int count = 0;
        tried[count++] = (NavalOrder){NAVAL_FOCUS, 0, 0};
        tried[count++] = (NavalOrder){NAVAL_GUARD, 0, 0};
        tried[count++] = (NavalOrder){NAVAL_REPAIR, 0, 0};
        for (i = 0; i < NAVAL_WEAPONS; i++) {
            if (ship->weapon[i].kind >= NAVAL_NO_WEAPON) continue;
            if (ship->weapon[i].kind != NAVAL_TORPEDO) tried[count++] = (NavalOrder){NAVAL_FIRE, (uint8_t)i, 0};
            else for (k = phase + 1; k <= naval_reach(match, phase); k++) tried[count++] = (NavalOrder){NAVAL_FIRE, (uint8_t)i, (uint8_t)k};
        }
        for (i = 0; i < count; i++) {
            int32_t value, stray;
            if (naval_order_refused(match, side, orders, phase, &tried[i]) != NAVAL_ALLOWED) continue;
            value = worth(match, side, orders, phase, &tried[i], spirit_worth);
            stray = (value < 0 ? -value : value) / 100 * noise[skill] + spirit_worth;
            value += (int32_t)(next_luck(luck) % (uint32_t)(stray + 1)) - stray / 2;
            if (value > most) most = value, best = tried[i];
        }
        orders->phase[phase] = best;
    }
}
