/* The rules of a battle between two captains (docs/naval-battles.md, "What a match is"). Host code without anything of
 * the game's: whole numbers only and no state of its own, so that two consoles given the same seed, ships and orders
 * come to the same turn, byte for byte. Side 0 is the host's on both. What a ship carries is put on it by naval_gear.c;
 * here it is only figures. */
#ifndef NAVAL_RULES_H
#define NAVAL_RULES_H

#include <stdint.h>

#define NAVAL_RULES_VERSION 4
#define NAVAL_PHASES 4
#define NAVAL_MOUNTS 4     /* guns a captain chooses */
#define NAVAL_WEAPONS 5    /* those and the ship's great cannon, the last */
#define NAVAL_TURNS 12     /* a match's most */
#define NAVAL_LATE_TURN 8  /* from this one every hit does a fifth more, and more each turn */
#define NAVAL_REACH 3      /* phases a torpedo may travel or a battery go on firing, at most: the weapon says */
#define NAVAL_SEED 16      /* bytes */
#define NAVAL_SHOTS 8      /* a side's in a phase, at most: its own, the batteries' and the torpedoes that arrive */

typedef enum NavalWeaponKind { NAVAL_CANNON, NAVAL_BATTERY, NAVAL_TORPEDO, NAVAL_GREAT, NAVAL_NO_WEAPON } NavalWeaponKind;

/* The moons' colours, in the game's order; a gun or a bomb without one meets no resistance and no ward. */
typedef enum NavalElement { NAVAL_GREEN, NAVAL_RED, NAVAL_PURPLE, NAVAL_BLUE, NAVAL_YELLOW, NAVAL_SILVER, NAVAL_ELEMENTS, NAVAL_PLAIN = NAVAL_ELEMENTS } NavalElement;

typedef struct NavalWeapon {
    uint8_t kind;     /* NavalWeaponKind */
    uint8_t cost;     /* spirit: a battery's, for each phase it fires in */
    uint8_t accuracy; /* percent; 255 never misses */
    uint8_t slot;     /* the game's own number of it on its ship */
    uint8_t reach;    /* a torpedo: phases it may travel; a battery: phases it may go on after its own */
    uint8_t element;  /* NavalElement */
    uint8_t piece;    /* naval_gear.h's, for its name; 0 the ship's own great cannon */
    int16_t power;
} NavalWeapon;

/* What lasts on a ship, in turns left, this one counted. */
typedef enum NavalState {
    NAVAL_BOOSTED,  /* its hits do more, it takes less */
    NAVAL_WEAKENED, /* the reverse; one takes the other's place */
    NAVAL_SILENCED, /* no spells */
    NAVAL_QUICK,    /* acts first in every phase, and is harder to hit */
    NAVAL_PRIMED,   /* all of it better: hits, armour, aim */
    NAVAL_SHARP,    /* many critical hits */
    NAVAL_THRIFTY,  /* spends half the spirit */
    NAVAL_RECOVERS, /* twice the spirit at the turn's end */
    NAVAL_SHELLED,  /* the guns do nothing to it */
    NAVAL_WARDED,   /* spells and the moons' bombs do nothing to it */
    NAVAL_STATES
} NavalState;

typedef enum NavalEffect {
    NAVAL_NO_EFFECT,
    NAVAL_HARM,        /* amount: its power. It never misses */
    NAVAL_MEND,        /* amount: percent of the hull */
    NAVAL_GIVE_SPIRIT, /* amount; NAVAL_ALL fills it */
    NAVAL_GIVE_MAGIC,  /* amount, to each officer */
    NAVAL_SET_STATE    /* `state` for `turns`: on the other ship when it is a bad one */
} NavalEffect;
#define NAVAL_ALL 999

/* What an order can use besides guns: things of the locker, spells and the crew's abilities. */
#define NAVAL_PLACES 4
#define NAVAL_THINGS (3 * NAVAL_PLACES)
enum { NAVAL_LOCKER = 0, NAVAL_SPELL_BOOK = NAVAL_PLACES, NAVAL_BERTHS = 2 * NAVAL_PLACES }; /* the first thing of each */
#define NAVAL_IS_SPELL(thing) ((thing) >= NAVAL_SPELL_BOOK && (thing) < NAVAL_BERTHS)

typedef struct NavalThing {
    uint8_t piece;  /* naval_gear.h's; 0 none */
    uint8_t effect; /* NavalEffect; NAVAL_NO_EFFECT: one of the crew whose work is not an order */
    uint8_t state, turns;
    uint8_t element;
    uint8_t cost;   /* spirit */
    uint8_t uses;   /* in a match; 255 no end (a spell: its officer's magic points say) */
    int16_t amount;
} NavalThing;

/* Who gives the orders of a phase, and what it adds to them. */
typedef struct NavalOfficer {
    uint8_t who;   /* naval_gear.h's */
    uint8_t guns;  /* percent more for the cannon or the great cannon fired in the phase */
    uint8_t magic; /* percent more for the spell cast in it */
    uint8_t sharp; /* points of critical hits, for what it fires */
    uint8_t cover; /* percent less of what hits in it */
    uint8_t points; /* magic points: spells in a match */
} NavalOfficer;

typedef struct NavalShip {
    int16_t id; /* naval_ships.h's */
    int16_t defence, dodge;
    int16_t shield; /* its defence against spells and the moons' bombs */
    uint8_t spirit_most, spirit_gain; /* and what a turn gives */
    uint8_t focus;  /* more than others from an order to focus */
    uint8_t sharp;  /* points of critical hits, more than others */
    uint8_t magic;  /* percent more for its spells */
    uint8_t quick;  /* turns it begins quick */
    uint8_t resist[NAVAL_ELEMENTS]; /* percent of each element's harm it takes */
    int32_t hull;
    NavalWeapon weapon[NAVAL_WEAPONS];
    NavalThing thing[NAVAL_THINGS];
    NavalOfficer officer[NAVAL_PHASES];
} NavalShip;

typedef enum NavalOrderKind { NAVAL_FOCUS, NAVAL_GUARD, NAVAL_FIRE, NAVAL_USE, NAVAL_ORDER_KINDS } NavalOrderKind;

typedef struct NavalOrder {
    uint8_t kind;  /* NavalOrderKind; NAVAL_FOCUS is 0: a phase left empty */
    uint8_t what;  /* NAVAL_FIRE: the weapon; NAVAL_USE: the thing */
    uint8_t phase; /* a torpedo: the phase it hits in, after this one; a battery: the last it fires in, this one or after.
                    * From NAVAL_PHASES on, the next turn's */
} NavalOrder;

typedef struct NavalOrders {
    NavalOrder phase[NAVAL_PHASES];
} NavalOrders;

/* A phase's wind, for each side as the one that fires. */
typedef struct NavalWind {
    uint8_t aim[2];   /* percent of its weapon's accuracy */
    uint8_t harm[2];  /* percent of the damage */
    uint8_t great[2]; /* its great cannon may fire */
    uint8_t first;    /* the side that acts first, unless one of them is quick */
} NavalWind;

typedef enum NavalResult { NAVAL_MISS, NAVAL_HIT, NAVAL_CRITICAL, NAVAL_STOPPED /* by a shell or a ward */ } NavalResult;

typedef struct NavalShot {
    uint8_t weapon; /* or NAVAL_WEAPONS and the thing used */
    uint8_t result;
    uint8_t from; /* the phase it was ordered in: before this one for a battery's repeats and a torpedo; NAVAL_PHASES
                   * and that phase for one of the turn before */
    int32_t damage;
} NavalShot;

/* What one side does in one phase. */
typedef struct NavalAct {
    uint8_t done;     /* 0 when its ship sank before its turn to act */
    uint8_t kind;     /* NavalOrderKind */
    uint8_t what;     /* NAVAL_FIRE, NAVAL_USE */
    uint8_t failed;   /* a spell of a ship silenced meanwhile: nothing happens and nothing is spent */
    uint8_t launched; /* a torpedo leaves in this phase, for launched - 1 (NavalOrder.phase) */
    uint8_t shots;
    NavalShot shot[NAVAL_SHOTS];
    int16_t spirit;   /* given or spent (negative) */
    int32_t mended;
    int32_t hull[2];  /* both ships' after this act */
    uint8_t state[2][NAVAL_STATES]; /* and what lasts on them */
} NavalAct;

/* What a turn leaves for the next one: a torpedo on its way, or a battery that goes on firing. Both captains know of it. */
typedef struct NavalComing {
    uint8_t weapon; /* 1 and its number on its ship; 0 none */
    uint8_t phase;  /* the torpedo's, or the battery's last */
} NavalComing;

typedef struct NavalSide {
    NavalShip ship;
    int32_t hull;
    int16_t spirit;
    int32_t dealt; /* damage, over the match */
    NavalComing coming[NAVAL_PHASES]; /* this side's, by the phase each was ordered in */
    uint8_t state[NAVAL_STATES];
    uint8_t left[NAVAL_THINGS]; /* uses */
    uint8_t points[NAVAL_PHASES]; /* each officer's magic points */
} NavalSide;

typedef enum NavalEnd { NAVAL_GOES_ON, NAVAL_SUNK, NAVAL_ON_POINTS, NAVAL_DRAW } NavalEnd;

typedef struct NavalMatch {
    uint8_t seed[NAVAL_SEED];
    uint8_t turn;   /* from 1 */
    uint8_t end;    /* NavalEnd */
    uint8_t winner; /* the side, when end is NAVAL_SUNK or NAVAL_ON_POINTS */
    NavalSide side[2];
    NavalWind wind[2 * NAVAL_PHASES]; /* this turn's, then the next one's */
} NavalMatch;

typedef struct NavalTurn {
    uint8_t phases; /* played: fewer when a ship sank */
    uint8_t first[NAVAL_PHASES]; /* the side that acted first */
    NavalWind wind[NAVAL_PHASES];
    NavalAct act[NAVAL_PHASES][2]; /* by phase and side, whichever acted first */
} NavalTurn;

void naval_match_start(NavalMatch *match, const uint8_t seed[NAVAL_SEED], const NavalShip *a, const NavalShip *b);

/* May this order be given in this phase, with what the phases before it leave? 0 when it may, else why. */
typedef enum NavalRefusal {
    NAVAL_ALLOWED, NAVAL_NO_SPIRIT, NAVAL_NO_WIND, NAVAL_NONE_LEFT /* its uses are over */,
    NAVAL_NO_ROOM /* a torpedo in the last phase */, NAVAL_NOT_ARMED, NAVAL_BUSY /* the gun has its order this turn, or fires still */,
    NAVAL_NO_POINTS /* the officer's magic */, NAVAL_NO_VOICE /* silenced */
} NavalRefusal;
NavalRefusal naval_order_refused(const NavalMatch *match, int side, const NavalOrders *orders, int phase,
                                 const NavalOrder *order);
/* Orders as they come from the other console, or left unfinished: what cannot be done becomes NAVAL_FOCUS. */
void naval_orders_mend(const NavalMatch *match, int side, NavalOrders *orders);
/* The spirit a side has left before `phase` acts (4: after the turn), with these orders and no misfortune. */
int naval_spirit_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase);
/* What the batteries of this turn and the last will still take in the next one, if its captain orders nothing. */
int naval_spirit_owed(const NavalMatch *match, int side, const NavalOrders *orders);
/* The batteries of the phases and of the turn before that go on firing in `phase`: a bit for each weapon. */
unsigned naval_goes_on(const NavalMatch *match, int side, const NavalOrders *orders, int phase);
/* The magic points the phase's officer has left when it comes. */
int naval_points_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase);
/* Uses left of a thing before `phase` acts; 255 endless. */
int naval_uses_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase, int thing);

/* The last phase (as NavalOrder.phase) a torpedo ordered in this one may hit in, or a battery fire in; `phase` itself
 * when there is no later one. */
int naval_reach(const NavalMatch *match, int side, int weapon, int phase);

/* The match as this side's own orders of the phases before `phase` leave it, if nothing hinders them: for the figures of
 * a shot after a boost, say. */
void naval_foresee(const NavalMatch *match, int side, const NavalOrders *orders, int phase, NavalMatch *then);

/* The figures of a shot, for the table: its chance in percent and its damage in the middle of its range, unguarded. In a
 * phase of this turn or, from NAVAL_PHASES on, of the next. `own`: it is that phase's order, with its officer's help, not
 * a battery's repeat or a torpedo. */
int naval_chance(const NavalMatch *match, int side, int weapon, int phase);
int32_t naval_damage(const NavalMatch *match, int side, int weapon, int phase, int own);
int32_t naval_thing_damage(const NavalMatch *match, int side, int thing, int phase); /* 0 when it does none */
int32_t naval_thing_mends(const NavalShip *ship, int thing);
int naval_focus_gives(const NavalShip *ship);
int naval_acts_first(const NavalMatch *match, int side, int phase); /* 1 it does, as things stand */
int naval_state_is_bad(int state); /* it is put on the other ship */

/* The whole turn, and the match moved on to the next one. The orders are mended first. */
void naval_play(NavalMatch *match, const NavalOrders orders[2], NavalTurn *turn);

/* A planner: practice alone, and the matches the handicaps come from. skill 0 to 3. `luck` changes at each call. */
void naval_plan(const NavalMatch *match, int side, int skill, uint32_t *luck, NavalOrders *orders);

/* SHA-256, for the promises of the match over the link; of the match's state, the same on every machine. */
void naval_sha256(const void *data, unsigned size, uint8_t digest[32]);
void naval_match_digest(const NavalMatch *match, uint8_t digest[32]);

#endif
