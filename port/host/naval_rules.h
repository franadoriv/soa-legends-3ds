/* The rules of a battle between two captains (docs/naval-battles.md, "What a match is"). Host code without anything of
 * the game's: whole numbers only and no state of its own, so that two consoles given the same seed, ships and orders
 * come to the same turn, byte for byte. Side 0 is the host's on both. */
#ifndef NAVAL_RULES_H
#define NAVAL_RULES_H

#include <stdint.h>

#define NAVAL_RULES_VERSION 2
#define NAVAL_PHASES 4
#define NAVAL_WEAPONS 4
#define NAVAL_TURNS 12     /* a match's most */
#define NAVAL_LATE_TURN 8  /* from this one every hit does a fifth more, and more each turn */
#define NAVAL_REPAIRS 3
#define NAVAL_REACH 3      /* phases a torpedo may travel, into the next turn too: the story's go two or three */
#define NAVAL_SEED 16      /* bytes */
#define NAVAL_SHOTS 8      /* a side's in a phase, at most: its own, the batteries' and the torpedoes that arrive */

typedef enum NavalWeaponKind { NAVAL_CANNON, NAVAL_BATTERY, NAVAL_TORPEDO, NAVAL_GREAT, NAVAL_NO_WEAPON } NavalWeaponKind;

typedef struct NavalWeapon {
    uint8_t kind;     /* NavalWeaponKind */
    uint8_t cost;     /* spirit */
    uint8_t accuracy; /* percent; 255 never misses */
    uint8_t slot;     /* the game's own number of it on its ship */
    int16_t power;
} NavalWeapon;

typedef struct NavalShip {
    int16_t id; /* naval_ships.h's */
    int16_t defence, dodge;
    uint8_t spirit_most, spirit_gain; /* and what a turn gives */
    int32_t hull;
    NavalWeapon weapon[NAVAL_WEAPONS];
} NavalShip;

typedef enum NavalOrderKind { NAVAL_FOCUS, NAVAL_GUARD, NAVAL_REPAIR, NAVAL_FIRE } NavalOrderKind;

typedef struct NavalOrder {
    uint8_t kind;   /* NavalOrderKind; NAVAL_FOCUS is 0: a phase left empty */
    uint8_t weapon; /* NAVAL_FIRE: which */
    uint8_t phase;  /* a torpedo: the phase it hits in, after this one; from NAVAL_PHASES on, the next turn's */
} NavalOrder;

typedef struct NavalOrders {
    NavalOrder phase[NAVAL_PHASES];
} NavalOrders;

/* A phase's wind, for each side as the one that fires. */
typedef struct NavalWind {
    uint8_t aim[2];   /* percent of its weapon's accuracy */
    uint8_t harm[2];  /* percent of the damage */
    uint8_t great[2]; /* its great cannon may fire */
    uint8_t first;    /* the side that acts first */
} NavalWind;

typedef enum NavalResult { NAVAL_MISS, NAVAL_HIT, NAVAL_CRITICAL } NavalResult;

typedef struct NavalShot {
    uint8_t weapon, result;
    uint8_t from; /* the phase it was ordered in: before this one for a battery's repeats and a torpedo; NAVAL_PHASES
                   * and that phase for a torpedo of the turn before */
    int32_t damage;
} NavalShot;

/* What one side does in one phase. */
typedef struct NavalAct {
    uint8_t done;     /* 0 when its ship sank before its turn to act */
    uint8_t kind;     /* NavalOrderKind */
    uint8_t weapon;   /* NAVAL_FIRE */
    uint8_t launched; /* a torpedo leaves in this phase, for launched - 1 (NavalOrder.phase) */
    uint8_t shots;
    NavalShot shot[NAVAL_SHOTS];
    int16_t spirit;   /* given (focus) or spent (negative) */
    int32_t repaired;
    int32_t hull[2];  /* both ships' after this act */
} NavalAct;

/* A torpedo launched in the turn before that hits in this one. Both captains know of it. */
typedef struct NavalComing {
    uint8_t weapon; /* 1 and its number on its ship; 0 none */
    uint8_t phase;
} NavalComing;

typedef struct NavalSide {
    NavalShip ship;
    int32_t hull;
    int16_t spirit;
    uint8_t repairs;
    int32_t dealt; /* damage, over the match */
    NavalComing coming[NAVAL_PHASES]; /* this side's, by the phase each left in */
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
    NavalWind wind[NAVAL_PHASES];
    NavalAct act[NAVAL_PHASES][2]; /* by phase and side, whichever acted first */
} NavalTurn;

void naval_match_start(NavalMatch *match, const uint8_t seed[NAVAL_SEED], const NavalShip *a, const NavalShip *b);

/* May this order be given in this phase, with what the phases before it leave? 0 when it may, else why. */
typedef enum NavalRefusal {
    NAVAL_ALLOWED, NAVAL_NO_SPIRIT, NAVAL_NO_WIND, NAVAL_NO_REPAIRS, NAVAL_NO_ROOM /* a torpedo in the last phase */,
    NAVAL_NOT_ARMED
} NavalRefusal;
NavalRefusal naval_order_refused(const NavalMatch *match, int side, const NavalOrders *orders, int phase,
                                 const NavalOrder *order);
/* Orders as they come from the other console, or left unfinished: what cannot be done becomes NAVAL_FOCUS. */
void naval_orders_mend(const NavalMatch *match, int side, NavalOrders *orders);
/* The spirit a side has left before `phase` acts (4: after the turn), with these orders and no misfortune. */
int naval_spirit_before(const NavalMatch *match, int side, const NavalOrders *orders, int phase);

/* The last phase a torpedo ordered in this one may hit in (as NavalOrder.phase); `phase` itself when there is none. */
int naval_reach(const NavalMatch *match, int phase);

/* The figures of a shot, for the table: its chance in percent and its damage in the middle of its range, unguarded. In a
 * phase of this turn or, from NAVAL_PHASES on, of the next. */
int naval_chance(const NavalMatch *match, int side, int weapon, int phase);
int32_t naval_damage(const NavalMatch *match, int side, int weapon, int phase);

/* The whole turn, and the match moved on to the next one. The orders are mended first. */
void naval_play(NavalMatch *match, const NavalOrders orders[2], NavalTurn *turn);

/* A planner: practice alone, and the matches the handicaps come from. skill 0 to 3. `luck` changes at each call. */
void naval_plan(const NavalMatch *match, int side, int skill, uint32_t *luck, NavalOrders *orders);

/* SHA-256, for the promises of the match over the link; of the match's state, the same on every machine. */
void naval_sha256(const void *data, unsigned size, uint8_t digest[32]);
void naval_match_digest(const NavalMatch *match, uint8_t digest[32]);

#endif
