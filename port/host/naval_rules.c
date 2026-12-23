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

/* Percent, by what lasts on the one that fires and on the one that is hit. */
enum {
    BOOST_DEALS = 125, BOOST_TAKES = 90, WEAK_DEALS = 85, WEAK_TAKES = 115, PRIME_DEALS = 130, PRIME_TAKES = 80,
    QUICK_DODGE = 12, PRIME_AIM = 8, WEAK_AIM = 6, CRITICAL = 6, SHARP_CRITICAL = 50
};

void naval_match_start(NavalMatch *match, const uint8_t seed[NAVAL_SEED], const NavalShip *a, const NavalShip *b)
{
    int i, k;

    memset(match, 0, sizeof *match);
    memcpy(match->seed, seed, NAVAL_SEED);
    match->turn = 1;
    match->side[0].ship = *a, match->side[1].ship = *b;
    for (i = 0; i < 2; i++) {
        NavalSide *side = &match->side[i];
        side->hull = side->ship.hull;
        side->spirit = side->ship.spirit_most / 2;
        side->state[NAVAL_QUICK] = side->ship.quick;
        for (k = 0; k < NAVAL_THINGS; k++) side->left[k] = side->ship.thing[k].uses;
        for (k = 0; k < NAVAL_PHASES; k++) side->points[k] = side->ship.officer[k].points;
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

static const NavalThing *thing_of(const NavalMatch *match, int side, int thing)
{
    const NavalThing *found;
    if (thing < 0 || thing >= NAVAL_THINGS) return NULL;
    found = &match->side[side].ship.thing[thing];
    return found->piece && found->effect != NAVAL_NO_EFFECT ? found : NULL;
}

/* In a phase of this turn or, from NAVAL_PHASES on, of the next. */
static int lasts(const NavalMatch *match, int side, int state, int phase)
{
    return match->side[side].state[state] > (phase >= NAVAL_PHASES);
}

int naval_state_is_bad(int state) { return state == NAVAL_WEAKENED || state == NAVAL_SILENCED; }

static void set_state(NavalSide *side, int state, int turns)
{
    if (state == NAVAL_BOOSTED) side->state[NAVAL_WEAKENED] = 0;
    if (state == NAVAL_WEAKENED) side->state[NAVAL_BOOSTED] = 0;
    if (side->state[state] < turns) side->state[state] = (uint8_t)turns;
}

int naval_acts_first(const NavalMatch *match, int side, int phase)
{
    int mine = lasts(match, side, NAVAL_QUICK, phase), theirs = lasts(match, side ^ 1, NAVAL_QUICK, phase);
    return mine != theirs ? mine : match->wind[phase].first == side;
}

int naval_focus_gives(const NavalShip *ship) { return (ship->spirit_gain * 5 + 4) / 8 + ship->focus; }

int32_t naval_thing_mends(const NavalShip *ship, int thing)
{
    return ship->thing[thing].effect == NAVAL_MEND ? ship->hull * ship->thing[thing].amount / 100 : 0;
}

/* -- spirit */

typedef struct Purse { int spirit, most, thrifty; } Purse;

static int price(const Purse *purse, int cost) { return purse->thrifty ? (cost + 1) / 2 : cost; }

static int order_costs(const NavalMatch *match, int side, const NavalOrder *order)
{
    const NavalWeapon *weapon = order->kind == NAVAL_FIRE ? weapon_of(match, side, order->what) : NULL;
    const NavalThing *thing = order->kind == NAVAL_USE ? thing_of(match, side, order->what) : NULL;
    return weapon ? weapon->cost : thing ? thing->cost : 0;
}

static void pay_battery(const NavalMatch *match, int side, int weapon, Purse *purse, unsigned *fires)
{
    int cost = price(purse, match->side[side].ship.weapon[weapon].cost);
    if (purse->spirit < cost) return;
    purse->spirit -= cost;
    *fires |= 1u << weapon;
}

/* What a phase does to a side's spirit: its own order (`fails`: it comes to nothing), then the batteries of the phases and
 * of the turn before that go on firing, each if there is enough for it. `fires`: a bit for each weapon that does. */
static void pay_phase(const NavalMatch *match, int side, const NavalOrders *orders, int phase, int fails, Purse *purse, unsigned *fires)
{
    const NavalOrder *order = &orders->phase[phase];
    const NavalSide *self = &match->side[side];
    int i;

    *fires = 0;
    if (!fails) {
        const NavalThing *thing = order->kind == NAVAL_USE ? thing_of(match, side, order->what) : NULL;
        purse->spirit -= price(purse, order_costs(match, side, order));
        if (order->kind == NAVAL_FOCUS) purse->spirit += naval_focus_gives(&self->ship);
        if (thing && thing->effect == NAVAL_GIVE_SPIRIT) purse->spirit += thing->amount;
        if (thing && thing->effect == NAVAL_SET_STATE && thing->state == NAVAL_THRIFTY) purse->thrifty = 1;
    }
    if (purse->spirit > purse->most) purse->spirit = purse->most;
    if (purse->spirit < 0) purse->spirit = 0;
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalComing *before = &self->coming[i];
        if (before->weapon && before->phase >= phase && self->ship.weapon[before->weapon - 1].kind == NAVAL_BATTERY)
            pay_battery(match, side, before->weapon - 1, purse, fires);
    }
    for (i = 0; i < phase; i++) {
        const NavalOrder *earlier = &orders->phase[i];
        const NavalWeapon *weapon = earlier->kind == NAVAL_FIRE ? weapon_of(match, side, earlier->what) : NULL;
        if (weapon && weapon->kind == NAVAL_BATTERY && earlier->phase >= phase) pay_battery(match, side, earlier->what, purse, fires);
    }
}

static Purse purse_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase)
{
    Purse purse;
    unsigned fires;
    int i;

    purse.spirit = match->side[side].spirit, purse.most = match->side[side].ship.spirit_most;
    purse.thrifty = lasts(match, side, NAVAL_THRIFTY, 0);
    for (i = 0; i < phase; i++) pay_phase(match, side, orders, i, 0, &purse, &fires);
    return purse;
}

int naval_spirit_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase)
{
    return purse_before(match, side, orders, phase).spirit;
}

int naval_spirit_owed(const NavalMatch *match, int side, const NavalOrders *orders)
{
    int i, owed = 0;
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalOrder *order = &orders->phase[i];
        const NavalWeapon *weapon = order->kind == NAVAL_FIRE ? weapon_of(match, side, order->what) : NULL;
        if (weapon && weapon->kind == NAVAL_BATTERY && order->phase >= NAVAL_PHASES) owed += weapon->cost * (order->phase - NAVAL_PHASES + 1);
    }
    return owed;
}

unsigned naval_goes_on(const NavalMatch *match, int side, const NavalOrders *orders, int phase)
{
    Purse purse = purse_before(match, side, orders, phase);
    unsigned fires;
    pay_phase(match, side, orders, phase, 0, &purse, &fires);
    return fires;
}

/* -- what may be ordered */

int naval_reach(const NavalMatch *match, int side, int weapon, int phase)
{
    const NavalWeapon *fired = weapon_of(match, side, weapon);
    int last = match->turn < NAVAL_TURNS ? 2 * NAVAL_PHASES - 1 : NAVAL_PHASES - 1, reach = phase + (fired ? fired->reach : 0);
    return reach < last ? reach : last;
}

int naval_uses_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase, int thing)
{
    int left = match->side[side].left[thing], i;
    if (left == 255) return left;
    for (i = 0; i < phase; i++) left -= orders->phase[i].kind == NAVAL_USE && orders->phase[i].what == thing;
    return left > 0 ? left : 0;
}

int naval_points_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase)
{
    int points = match->side[side].points[phase], most = match->side[side].ship.officer[phase].points, i;
    for (i = 0; i < phase; i++) {
        const NavalThing *thing = orders->phase[i].kind == NAVAL_USE ? thing_of(match, side, orders->phase[i].what) : NULL;
        if (thing && thing->effect == NAVAL_GIVE_MAGIC) points += thing->amount;
    }
    return points < most ? points : most;
}

NavalRefusal naval_order_refused(const NavalMatch *match, int side, const NavalOrders *orders, int phase,
                                 const NavalOrder *order)
{
    const NavalSide *self = &match->side[side];
    Purse purse;
    int i;

    if (order->kind == NAVAL_FIRE) {
        const NavalWeapon *weapon = weapon_of(match, side, order->what);
        if (!weapon) return NAVAL_NOT_ARMED;
        for (i = 0; i < phase; i++)
            if (orders->phase[i].kind == NAVAL_FIRE && orders->phase[i].what == order->what) return NAVAL_BUSY;
        if (weapon->kind == NAVAL_GREAT && !match->wind[phase].great[side]) return NAVAL_NO_WIND;
        if (weapon->kind == NAVAL_TORPEDO && (order->phase <= phase || order->phase > naval_reach(match, side, order->what, phase))) return NAVAL_NO_ROOM;
        if (weapon->kind == NAVAL_BATTERY) {
            for (i = 0; i < NAVAL_PHASES; i++)
                if (self->coming[i].weapon == order->what + 1 && self->coming[i].phase >= phase) return NAVAL_BUSY;
            if (order->phase < phase || order->phase > naval_reach(match, side, order->what, phase)) return NAVAL_NO_ROOM;
        }
    } else if (order->kind == NAVAL_USE) {
        const NavalThing *thing = thing_of(match, side, order->what);
        if (!thing) return NAVAL_NOT_ARMED;
        if (!naval_uses_before(match, side, orders, phase, order->what)) return NAVAL_NONE_LEFT;
        if (NAVAL_IS_SPELL(order->what)) {
            if (lasts(match, side, NAVAL_SILENCED, phase)) return NAVAL_NO_VOICE;
            if (naval_points_before(match, side, orders, phase) < 1) return NAVAL_NO_POINTS;
        }
    } else if (order->kind >= NAVAL_ORDER_KINDS) return NAVAL_NOT_ARMED;
    purse = purse_before(match, side, orders, phase);
    return purse.spirit < price(&purse, order_costs(match, side, order)) ? NAVAL_NO_SPIRIT : NAVAL_ALLOWED;
}

void naval_orders_mend(const NavalMatch *match, int side, NavalOrders *orders)
{
    static const NavalOrder empty;
    int i;

    for (i = 0; i < NAVAL_PHASES; i++) {
        NavalOrder *order = &orders->phase[i];
        const NavalWeapon *weapon;
        if (naval_order_refused(match, side, orders, i, order) != NAVAL_ALLOWED) *order = empty;
        weapon = order->kind == NAVAL_FIRE ? weapon_of(match, side, order->what) : NULL;
        if (order->kind != NAVAL_FIRE && order->kind != NAVAL_USE) order->what = 0;
        if (!weapon || (weapon->kind != NAVAL_TORPEDO && weapon->kind != NAVAL_BATTERY)) order->phase = 0;
    }
}

/* -- hits */

int naval_chance(const NavalMatch *match, int side, int weapon, int phase)
{
    const NavalWeapon *fired = weapon_of(match, side, weapon);
    int chance;

    if (!fired) return 0;
    if (fired->accuracy == 255) return 100;
    chance = fired->accuracy + 10 - match->side[side ^ 1].ship.dodge;
    if (lasts(match, side, NAVAL_PRIMED, phase)) chance += PRIME_AIM;
    if (lasts(match, side, NAVAL_WEAKENED, phase)) chance -= WEAK_AIM;
    if (lasts(match, side ^ 1, NAVAL_QUICK, phase)) chance -= QUICK_DODGE;
    chance = chance * match->wind[phase].aim[side] / 100;
    return chance < 5 ? 5 : chance > 98 ? 98 : chance;
}

/* Before luck and guard: the game's own shape, twice the power less the other's defence, then what the wind, the turn and
 * what lasts on both ships make of it. */
static int32_t plain_harm(const NavalMatch *match, int side, int power, int magic, int element, int phase)
{
    const NavalShip *other = &match->side[side ^ 1].ship;
    int32_t attack = 2 * power - (magic ? other->shield : other->defence), least = power / 2, harm;
    int turn = match->turn + (phase >= NAVAL_PHASES), late = turn < NAVAL_LATE_TURN ? 0 : turn - NAVAL_LATE_TURN + 1;

    if (attack < least) attack = least;
    harm = attack * 10 * match->wind[phase].harm[side] / 100 * (100 + 20 * late) / 100;
    if (lasts(match, side, NAVAL_BOOSTED, phase)) harm = harm * BOOST_DEALS / 100;
    if (lasts(match, side, NAVAL_WEAKENED, phase)) harm = harm * WEAK_DEALS / 100;
    if (lasts(match, side, NAVAL_PRIMED, phase)) harm = harm * PRIME_DEALS / 100;
    if (lasts(match, side ^ 1, NAVAL_BOOSTED, phase)) harm = harm * BOOST_TAKES / 100;
    if (lasts(match, side ^ 1, NAVAL_WEAKENED, phase)) harm = harm * WEAK_TAKES / 100;
    if (lasts(match, side ^ 1, NAVAL_PRIMED, phase)) harm = harm * PRIME_TAKES / 100;
    if (element < NAVAL_ELEMENTS) harm = harm * other->resist[element] / 100;
    return harm * (100 - other->officer[phase % NAVAL_PHASES].cover) / 100;
}

int32_t naval_damage(const NavalMatch *match, int side, int weapon, int phase, int own)
{
    const NavalWeapon *fired = weapon_of(match, side, weapon);
    int helped;

    if (!fired) return 0;
    helped = own && (fired->kind == NAVAL_CANNON || fired->kind == NAVAL_GREAT);
    return plain_harm(match, side, fired->power * (100 + (helped ? match->side[side].ship.officer[phase % NAVAL_PHASES].guns : 0)) / 100,
                      0, fired->element, phase);
}

int32_t naval_thing_damage(const NavalMatch *match, int side, int thing, int phase)
{
    const NavalThing *used = thing_of(match, side, thing);
    const NavalShip *ship = &match->side[side].ship;
    int power;

    if (!used || used->effect != NAVAL_HARM) return 0;
    power = used->amount;
    if (NAVAL_IS_SPELL(thing)) power = power * (100 + ship->magic + ship->officer[phase % NAVAL_PHASES].magic) / 100;
    return plain_harm(match, side, power, used->element < NAVAL_ELEMENTS, used->element, phase);
}

enum { COVER_GUARD = 1, COVER_SHELL = 2, COVER_WARD = 4 }; /* what a ship has against a phase's hits, from its beginning */

static unsigned covers(const NavalMatch *match, int side, const NavalOrder *order)
{
    const NavalThing *thing = order->kind == NAVAL_USE ? thing_of(match, side, order->what) : NULL;
    unsigned cover = order->kind == NAVAL_GUARD ? COVER_GUARD : 0;

    if (thing && thing->effect != NAVAL_SET_STATE) thing = NULL;
    if (lasts(match, side, NAVAL_SHELLED, 0) || (thing && thing->state == NAVAL_SHELLED)) cover |= COVER_SHELL;
    if (lasts(match, side, NAVAL_WARDED, 0) || (thing && thing->state == NAVAL_WARDED)) cover |= COVER_WARD;
    return cover;
}

/* One shot of a gun, or of a thing that does harm (NAVAL_WEAPONS and its number). */
static void fire(NavalMatch *match, int side, int phase, int from, int weapon, unsigned cover, Luck *luck, NavalAct *act)
{
    int thing = weapon - NAVAL_WEAPONS, own = from == phase;
    const NavalWeapon *fired = thing < 0 ? weapon_of(match, side, weapon) : NULL;
    const NavalThing *used = thing < 0 ? NULL : thing_of(match, side, thing);
    NavalSide *self = &match->side[side], *target = &match->side[side ^ 1];
    /* The same draws whatever happens, so that a shot's luck does not hang on another's. */
    int aim = below(luck, 100), spread = below(luck, 101), edge = below(luck, 100), critical;
    NavalShot *shot;

    if ((!fired && !used) || act->shots >= NAVAL_SHOTS) return;
    shot = &act->shot[act->shots++];
    shot->weapon = (uint8_t)weapon, shot->from = (uint8_t)from;
    if (fired ? cover & COVER_SHELL : used->element < NAVAL_ELEMENTS && cover & COVER_WARD) {
        shot->result = NAVAL_STOPPED;
        return;
    }
    if (fired && aim >= naval_chance(match, side, weapon, phase)) return; /* NAVAL_MISS */
    critical = CRITICAL + self->ship.sharp + (own ? self->ship.officer[phase].sharp : 0) + (lasts(match, side, NAVAL_SHARP, 0) ? SHARP_CRITICAL : 0);
    shot->result = fired && edge < critical ? NAVAL_CRITICAL : NAVAL_HIT;
    shot->damage = fired ? naval_damage(match, side, weapon, phase, own) : naval_thing_damage(match, side, thing, phase);
    shot->damage = shot->damage * (950 + spread) / 1000;
    if (shot->result == NAVAL_CRITICAL) shot->damage = shot->damage * 3 / 2;
    if (cover & COVER_GUARD) shot->damage /= 2;
    if (shot->damage < 1) shot->damage = 1;
    target->hull -= shot->damage;
    self->dealt += shot->damage;
    if (target->hull < 0) target->hull = 0;
}

/* What a thing does besides harm; spirit is pay_phase's. Returns the hull given back. */
static int32_t use(NavalMatch *match, int side, int number)
{
    const NavalThing *thing = thing_of(match, side, number);
    NavalSide *self = &match->side[side];
    int32_t mended = 0;
    int i;

    if (self->left[number] && self->left[number] != 255) self->left[number]--;
    if (thing->effect == NAVAL_MEND) {
        int32_t missing = self->ship.hull - self->hull;
        mended = naval_thing_mends(&self->ship, number);
        if (mended > missing) mended = missing;
        self->hull += mended;
    } else if (thing->effect == NAVAL_GIVE_MAGIC) {
        for (i = 0; i < NAVAL_PHASES; i++) {
            int points = self->points[i] + thing->amount, most = self->ship.officer[i].points;
            self->points[i] = (uint8_t)(points < most ? points : most);
        }
    } else if (thing->effect == NAVAL_SET_STATE)
        set_state(naval_state_is_bad(thing->state) ? &match->side[side ^ 1] : self, thing->state, thing->turns);
    return mended;
}

void naval_foresee(const NavalMatch *match, int side, const NavalOrders *orders, int phase, NavalMatch *then)
{
    int i;

    *then = *match;
    for (i = 0; i < phase && i < NAVAL_PHASES; i++) {
        const NavalOrder *order = &orders->phase[i];
        if (order->kind != NAVAL_USE || !thing_of(match, side, order->what)) continue;
        if (NAVAL_IS_SPELL(order->what) && then->side[side].points[i]) then->side[side].points[i]--;
        use(then, side, order->what);
    }
}

/* One side's part of a phase: what arrives from the turn before and from its earlier phases, then its own order. */
static void act_phase(NavalMatch *match, int side, int phase, const NavalOrders *orders, unsigned cover, Luck *luck, NavalAct *act)
{
    NavalSide *self = &match->side[side];
    const NavalOrder *order = &orders->phase[phase];
    int spell = order->kind == NAVAL_USE && NAVAL_IS_SPELL(order->what), i;
    unsigned fires;
    Purse purse;

    act->done = 1;
    act->kind = order->kind, act->what = order->what;
    act->failed = (uint8_t)(spell && lasts(match, side, NAVAL_SILENCED, 0));
    purse.spirit = self->spirit, purse.most = self->ship.spirit_most, purse.thrifty = lasts(match, side, NAVAL_THRIFTY, 0);
    pay_phase(match, side, orders, phase, act->failed, &purse, &fires);
    act->spirit = (int16_t)(purse.spirit - self->spirit);
    self->spirit = (int16_t)purse.spirit;
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalComing *before = &self->coming[i];
        if (!before->weapon) continue;
        if (self->ship.weapon[before->weapon - 1].kind == NAVAL_BATTERY ? fires >> (before->weapon - 1) & 1 && before->phase >= phase : before->phase == phase)
            fire(match, side, phase, NAVAL_PHASES + i, before->weapon - 1, cover, luck, act);
    }
    for (i = 0; i < phase; i++) {
        const NavalOrder *earlier = &orders->phase[i];
        const NavalWeapon *weapon = earlier->kind == NAVAL_FIRE ? weapon_of(match, side, earlier->what) : NULL;
        if (!weapon) continue;
        if (weapon->kind == NAVAL_BATTERY ? fires >> earlier->what & 1 && earlier->phase >= phase : weapon->kind == NAVAL_TORPEDO && earlier->phase == phase)
            fire(match, side, phase, i, earlier->what, cover, luck, act);
    }
    if (order->kind == NAVAL_FIRE) {
        if (weapon_of(match, side, order->what)->kind == NAVAL_TORPEDO) act->launched = (uint8_t)(order->phase + 1);
        else fire(match, side, phase, phase, order->what, cover, luck, act);
    } else if (order->kind == NAVAL_USE && !act->failed) {
        if (spell && self->points[phase]) self->points[phase]--;
        act->mended = use(match, side, order->what);
        if (thing_of(match, side, order->what)->effect == NAVAL_HARM) fire(match, side, phase, phase, NAVAL_WEAPONS + order->what, cover, luck, act);
    }
    for (i = 0; i < 2; i++) {
        act->hull[i] = match->side[i].hull;
        memcpy(act->state[i], match->side[i].state, sizeof act->state[i]);
    }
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
    int phase, i, k;

    memset(turn, 0, sizeof *turn);
    if (match->end) return;
    for (i = 0; i < 2; i++) {
        orders[i] = given[i];
        naval_orders_mend(match, i, &orders[i]);
        luck[i] = luck_of(match->seed, match->turn, i ? 'b' : 'a');
    }
    memcpy(turn->wind, match->wind, sizeof turn->wind);
    for (phase = 0; phase < NAVAL_PHASES && !match->end; phase++) {
        int first = naval_acts_first(match, 0, phase) ? 0 : 1;
        unsigned cover[2];
        for (i = 0; i < 2; i++) cover[i] = covers(match, i, &orders[i].phase[phase]);
        turn->first[phase] = (uint8_t)first;
        for (i = 0; i < 2 && !match->end; i++) {
            int side = first ^ i;
            act_phase(match, side, phase, &orders[side], cover[side ^ 1], &luck[side], &turn->act[phase][side]);
            if (!match->side[0].hull || !match->side[1].hull) finish(match);
        }
        turn->phases++;
    }
    if (!match->end) finish(match);
    if (match->end) return;
    for (i = 0; i < 2; i++) {
        NavalSide *side = &match->side[i];
        side->spirit = (int16_t)(side->spirit + side->ship.spirit_gain * (side->state[NAVAL_RECOVERS] ? 2 : 1));
        if (side->spirit > side->ship.spirit_most) side->spirit = side->ship.spirit_most;
        for (k = 0; k < NAVAL_STATES; k++)
            if (side->state[k]) side->state[k]--;
        for (phase = 0; phase < NAVAL_PHASES; phase++) {
            const NavalOrder *order = &orders[i].phase[phase];
            NavalComing *next = &side->coming[phase];
            memset(next, 0, sizeof *next);
            if (order->kind == NAVAL_FIRE && order->phase >= NAVAL_PHASES) { /* mended: only a torpedo and a battery have a phase */
                next->weapon = (uint8_t)(order->what + 1);
                next->phase = (uint8_t)(order->phase - NAVAL_PHASES);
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
    uint8_t bytes[NAVAL_SEED + 4 + 2 * 320], *at = bytes;
    int i, k;

    memcpy(at, match->seed, NAVAL_SEED), at += NAVAL_SEED;
    *at++ = NAVAL_RULES_VERSION, *at++ = match->turn, *at++ = match->end, *at++ = match->winner;
    for (i = 0; i < 2; i++) {
        const NavalSide *side = &match->side[i];
        const NavalShip *ship = &side->ship;
        at = put_bytes(at, (uint32_t)side->hull, 4), at = put_bytes(at, (uint32_t)side->dealt, 4);
        at = put_bytes(at, (uint16_t)side->spirit, 2);
        for (k = 0; k < NAVAL_PHASES; k++) *at++ = side->coming[k].weapon, *at++ = side->coming[k].phase, *at++ = side->points[k];
        for (k = 0; k < NAVAL_STATES; k++) *at++ = side->state[k];
        for (k = 0; k < NAVAL_THINGS; k++) *at++ = side->left[k];
        at = put_bytes(at, (uint16_t)ship->id, 2), at = put_bytes(at, (uint16_t)ship->defence, 2);
        at = put_bytes(at, (uint16_t)ship->dodge, 2), at = put_bytes(at, (uint16_t)ship->shield, 2);
        at = put_bytes(at, (uint32_t)ship->hull, 4);
        *at++ = ship->spirit_most, *at++ = ship->spirit_gain, *at++ = ship->focus, *at++ = ship->sharp, *at++ = ship->magic, *at++ = ship->quick;
        for (k = 0; k < NAVAL_ELEMENTS; k++) *at++ = ship->resist[k];
        for (k = 0; k < NAVAL_WEAPONS; k++) {
            const NavalWeapon *w = &ship->weapon[k];
            *at++ = w->kind, *at++ = w->cost, *at++ = w->accuracy, *at++ = w->slot, *at++ = w->reach, *at++ = w->element, *at++ = w->piece;
            at = put_bytes(at, (uint16_t)w->power, 2);
        }
        for (k = 0; k < NAVAL_THINGS; k++) {
            const NavalThing *t = &ship->thing[k];
            *at++ = t->piece, *at++ = t->effect, *at++ = t->state, *at++ = t->turns, *at++ = t->element, *at++ = t->cost, *at++ = t->uses;
            at = put_bytes(at, (uint16_t)t->amount, 2);
        }
        for (k = 0; k < NAVAL_PHASES; k++) {
            const NavalOfficer *o = &ship->officer[k];
            *at++ = o->who, *at++ = o->guns, *at++ = o->magic, *at++ = o->sharp, *at++ = o->cover, *at++ = o->points;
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

/* What the planner makes of the match before it plans: what a point of spirit makes, what each side does in a phase. */
typedef struct Mind {
    int32_t spirit; /* hull points for one of its ship's */
    int32_t might[2]; /* a phase's harm, in the middle of its winds */
    int magic[2];   /* the ship has spells or moons' bombs left */
} Mind;

static int32_t expects(const NavalMatch *match, int side, int weapon, int phase, int own)
{
    return naval_damage(match, side, weapon, phase, own) * naval_chance(match, side, weapon, phase) / 100;
}

static void make_up_mind(const NavalMatch *match, int side, Mind *mind)
{
    int i, k, phase;

    memset(mind, 0, sizeof *mind);
    for (i = 0; i < NAVAL_WEAPONS; i++) { /* what spirit makes with the ship's best plain weapon in a middling wind */
        const NavalWeapon *weapon = weapon_of(match, side, i);
        int32_t each;
        if (!weapon || weapon->kind == NAVAL_GREAT || !weapon->cost) continue;
        each = (2 * weapon->power - match->side[side ^ 1].ship.defence) * 10 * 6 / 10 / weapon->cost / 2;
        if (each > mind->spirit) mind->spirit = each;
    }
    for (k = 0; k < 2; k++) {
        for (phase = 0; phase < NAVAL_PHASES; phase++) {
            int32_t best = 0;
            for (i = 0; i < NAVAL_MOUNTS; i++) {
                int32_t harm = weapon_of(match, k, i) ? expects(match, k, i, phase, 1) : 0;
                if (harm > best) best = harm;
            }
            mind->might[k] += best / NAVAL_PHASES * 3 / 4;
        }
        for (i = 0; i < NAVAL_BERTHS; i++) {
            const NavalThing *thing = thing_of(match, k, i);
            if (thing && match->side[k].left[i] && (NAVAL_IS_SPELL(i) || (thing->effect == NAVAL_HARM && thing->element < NAVAL_ELEMENTS)))
                mind->magic[k]++;
        }
    }
}

/* What this side's torpedoes and batteries of the turn before may do in this phase. */
static int32_t coming_harm(const NavalMatch *match, int side, int phase)
{
    int32_t harm = 0;
    int i;

    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalComing *before = &match->side[side].coming[i];
        const NavalWeapon *weapon = before->weapon ? weapon_of(match, side, before->weapon - 1) : NULL;
        if (weapon && (weapon->kind == NAVAL_BATTERY ? before->phase >= phase : before->phase == phase))
            harm += expects(match, side, before->weapon - 1, phase, 0);
    }
    return harm;
}

/* The worst the other captain is likely to do in a phase, with guns or with anything. */
static int32_t threat_in(const NavalMatch *match, int side, int phase, int guns)
{
    const NavalSide *other = &match->side[side ^ 1];
    int32_t threat = 0, harm;
    int i;

    for (i = 0; i < NAVAL_WEAPONS; i++) {
        const NavalWeapon *weapon = weapon_of(match, side ^ 1, i);
        if (!weapon || weapon->cost > other->spirit || (weapon->kind == NAVAL_GREAT && !match->wind[phase].great[side ^ 1])) continue;
        harm = expects(match, side ^ 1, i, phase, 1);
        if (harm > threat) threat = harm;
    }
    for (i = 0; !guns && i < NAVAL_BERTHS; i++) {
        const NavalThing *thing = thing_of(match, side ^ 1, i);
        if (!thing || !other->left[i] || thing->cost > other->spirit || (NAVAL_IS_SPELL(i) && !other->points[phase])) continue;
        harm = naval_thing_damage(match, side ^ 1, i, phase);
        if (harm > threat) threat = harm;
    }
    return threat;
}

/* What a state is worth for the phases it adds. */
static int32_t state_worth(const NavalMatch *match, int side, int phase, const NavalThing *thing, const Mind *mind)
{
    const NavalSide *self = &match->side[side], *on = &match->side[naval_state_is_bad(thing->state) ? side ^ 1 : side];
    int had = on->state[thing->state], turns = thing->turns, left = NAVAL_TURNS - match->turn + 1, phases, i;
    int32_t mine = mind->might[side], theirs = mind->might[side ^ 1], value = 0;

    if (turns > left) turns = left;
    if (turns <= had) return -1;
    phases = NAVAL_PHASES * (turns - 1) + NAVAL_PHASES - 1 - phase;
    if (had) phases -= NAVAL_PHASES * (had - 1) + NAVAL_PHASES - 1 - phase;
    switch (thing->state) {
    case NAVAL_BOOSTED: value = (mine * 25 + theirs * 10) / 100 * phases + (self->state[NAVAL_WEAKENED] ? (mine + theirs) * 15 / 100 * phases : 0); break;
    case NAVAL_WEAKENED: value = (mine + theirs) * 17 / 100 * phases + (on->state[NAVAL_BOOSTED] ? (mine * 10 + theirs * 20) / 100 * phases : 0); break;
    case NAVAL_SILENCED: value = mind->magic[side ^ 1] ? theirs * 2 * mind->magic[side ^ 1] / 100 * phases : -1; break;
    case NAVAL_QUICK: value = theirs * 13 / 100 * phases; break;
    case NAVAL_PRIMED: value = (mine * 38 + theirs * 20) / 100 * phases; break;
    case NAVAL_SHARP: value = mine * 24 / 100 * phases; break;
    case NAVAL_THRIFTY: value = 2 * mind->spirit * phases; break;
    case NAVAL_RECOVERS: value = self->ship.spirit_gain * mind->spirit * (turns - had) * 8 / 10; break;
    case NAVAL_SHELLED:
        for (i = phase; i < NAVAL_PHASES; i++) value += threat_in(match, side, i, 1) * 6 / 10 + coming_harm(match, side ^ 1, i);
        break;
    case NAVAL_WARDED: value = mind->magic[side ^ 1] ? theirs * 25 / 100 * phases : -1; break;
    default: break;
    }
    return value;
}

/* What an order is worth in this phase, in hull points: damage by its chance, less what a likely guard takes, spirit at
 * what a cannon makes of it. `match` is the one its orders of the phases before leave. */
static int32_t worth(const NavalMatch *match, int side, int phase, int before, const NavalOrder *order, const Mind *mind)
{
    const NavalSide *self = &match->side[side], *other = &match->side[side ^ 1];
    int32_t value = 0;
    int i;

    if (order->kind == NAVAL_FIRE) {
        const NavalWeapon *weapon = weapon_of(match, side, order->what);
        if (weapon->kind == NAVAL_BATTERY) {
            for (i = phase; i <= order->phase; i++) value += expects(match, side, order->what, i, i == phase) - weapon->cost * mind->spirit;
        } else {
            int at = weapon->kind == NAVAL_TORPEDO ? order->phase : phase;
            value = expects(match, side, order->what, at, at == phase);
            /* Where a torpedo is seen coming the other captain likely guards. */
            if (at >= NAVAL_PHASES || coming_harm(match, side, at)) value = value * 7 / 10;
            if (value >= other->hull) value += other->ship.hull / 4; /* it may end the match */
            value -= weapon->cost * mind->spirit;
        }
    } else if (order->kind == NAVAL_GUARD) {
        value = threat_in(match, side, phase, 0) * 45 / 100 + coming_harm(match, side ^ 1, phase) / 2;
    } else if (order->kind == NAVAL_USE) {
        const NavalThing *thing = thing_of(match, side, order->what);
        int32_t missing = self->ship.hull - self->hull, gives;
        int room = self->ship.spirit_most - before;
        switch (thing->effect) {
        case NAVAL_HARM:
            value = naval_thing_damage(match, side, order->what, phase);
            if (value >= other->hull) value += other->ship.hull / 4;
            break;
        case NAVAL_MEND:
            gives = naval_thing_mends(&self->ship, order->what);
            value = gives <= missing ? gives : missing - (gives - missing);
            value = value * 3 / 4;
            break;
        case NAVAL_GIVE_SPIRIT:
            gives = thing->amount == NAVAL_ALL ? self->ship.spirit_most : thing->amount;
            value = (gives < room ? gives : room) * mind->spirit;
            if (thing->amount == NAVAL_ALL && room < self->ship.spirit_most / 2) value = 0;
            break;
        case NAVAL_GIVE_MAGIC:
            for (i = 0; i < NAVAL_PHASES; i++) {
                int spent = self->ship.officer[i].points - self->points[i];
                value += (spent < thing->amount ? spent : thing->amount) * mind->spirit;
            }
            break;
        case NAVAL_SET_STATE: value = state_worth(match, side, phase, thing, mind); break;
        default: break;
        }
        value -= thing->cost * mind->spirit;
    } else {
        int room = self->ship.spirit_most - before, gives = naval_focus_gives(&self->ship);
        value = (gives < room ? gives : room) * mind->spirit;
    }
    return value;
}

/* One plan, phase by phase, each order the best there. `noise`: percent of an order's worth it may be taken for more or
 * less; `slips`: percent of the phases given to any order at all. */
static void plan_once(const NavalMatch *match, int side, int noise, int slips, uint32_t *luck, NavalOrders *orders)
{
    const NavalShip *ship = &match->side[side].ship;
    NavalMatch then;
    Mind mind;
    int phase, i, k;

    make_up_mind(match, side, &mind);
    memset(orders, 0, sizeof *orders);
    for (phase = 0; phase < NAVAL_PHASES; phase++) {
        NavalOrder tried[2 + NAVAL_WEAPONS * (NAVAL_REACH + 1) + NAVAL_THINGS], best = {NAVAL_FOCUS, 0, 0};
        int32_t most = INT32_MIN;
        int count = 0, before = naval_spirit_before(match, side, orders, phase);
        int slip = slips && next_luck(luck) % 100 < (uint32_t)slips;
        naval_foresee(match, side, orders, phase, &then);
        tried[count++] = (NavalOrder){NAVAL_FOCUS, 0, 0};
        tried[count++] = (NavalOrder){NAVAL_GUARD, 0, 0};
        for (i = 0; i < NAVAL_WEAPONS; i++) {
            int kind = ship->weapon[i].kind, last = naval_reach(match, side, i, phase);
            if (kind == NAVAL_CANNON || kind == NAVAL_GREAT) tried[count++] = (NavalOrder){NAVAL_FIRE, (uint8_t)i, 0};
            else if (kind != NAVAL_NO_WEAPON)
                for (k = phase + (kind == NAVAL_TORPEDO); k <= last && k <= phase + NAVAL_REACH; k++) tried[count++] = (NavalOrder){NAVAL_FIRE, (uint8_t)i, (uint8_t)k};
        }
        for (i = 0; i < NAVAL_THINGS; i++)
            if (thing_of(match, side, i)) tried[count++] = (NavalOrder){NAVAL_USE, (uint8_t)i, 0};
        for (i = 0; i < count; i++) {
            int32_t value, stray;
            if (naval_order_refused(match, side, orders, phase, &tried[i]) != NAVAL_ALLOWED) continue;
            value = slip ? 0 : worth(&then, side, phase, before, &tried[i], &mind);
            stray = (value < 0 ? -value : value) / 100 * noise + mind.spirit;
            value += (int32_t)(next_luck(luck) % (uint32_t)(stray + 1)) - stray / 2;
            if (value > most) most = value, best = tried[i];
        }
        orders->phase[phase] = best;
    }
}

/* How a turn left the match for a side: hulls, spirit at its worth, and the end. */
static int32_t stands(const NavalMatch *match, int side, const Mind *mind)
{
    const NavalSide *own = &match->side[side], *other = &match->side[side ^ 1];
    int32_t value = own->hull - other->hull + (own->spirit - other->spirit) * mind->spirit;
    if (match->end == NAVAL_SUNK) value += match->winner == side ? 100000 : -100000;
    return value;
}

/* The best planner thinks of what the other captain may do: plans of its own are played against plans the other might
 * make, with luck of its own making (the match's is not looked at), and the one that fares best is given. */
static void plan_against(const NavalMatch *match, int side, uint32_t *luck, NavalOrders *orders)
{
    enum { OWN = 10, OTHERS = 6 };
    NavalOrders own[OWN], other[OTHERS];
    NavalMatch guess;
    NavalTurn turn;
    Mind mind;
    int32_t most = INT32_MIN;
    int i, k;

    make_up_mind(match, side, &mind);
    for (i = 0; i < OWN; i++) plan_once(match, side, i ? 60 : 0, 0, luck, &own[i]);
    for (k = 0; k < OTHERS; k++) plan_once(match, side ^ 1, k ? 40 : 0, 0, luck, &other[k]);
    for (i = 0; i < OWN; i++) {
        int32_t value = 0;
        for (k = 0; k < OTHERS; k++) {
            NavalOrders both[2];
            uint32_t seed = next_luck(luck);
            guess = *match;
            memcpy(guess.seed, &seed, sizeof seed);
            both[side] = own[i], both[side ^ 1] = other[k];
            naval_play(&guess, both, &turn);
            value += stands(&guess, side, &mind) / OTHERS;
        }
        if (value > most) most = value, *orders = own[i];
    }
}

void naval_plan(const NavalMatch *match, int side, int skill, uint32_t *luck, NavalOrders *orders)
{
    if (skill >= 3) plan_against(match, side, luck, orders);
    else plan_once(match, side, skill == 2 ? 20 : 90, skill == 2 ? 0 : skill == 1 ? 38 : 65, luck, orders);
}
