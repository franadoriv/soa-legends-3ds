/* A match between two captains from the greeting to the result (docs/naval-battles.md, "The match over the link"): over
 * a link (naval_link.h) or against a planner. Host code without anything of the game's.
 *
 * The screens ask naval_session_stage each retrace and show what it says; what the captain does goes through the calls
 * below. "Mine" and "theirs" are this console's words; the rules' sides are 0 for the host and 1 for the guest. */
#ifndef NAVAL_SESSION_H
#define NAVAL_SESSION_H

#include "naval_gear.h"

#define NAVAL_NAME 16      /* a captain's name, its end included */
#define NAVAL_PHRASES 8
#define NAVAL_PLAN_MS 90000u
#define NAVAL_SILENCE_MS 120000u /* the other captain's orders are waited for this long after one's own */

typedef enum NavalStage {
    NAVAL_STAGE_NONE,
    NAVAL_STAGE_MEETING,  /* linked, the greetings on their way */
    NAVAL_STAGE_DOCK,     /* both choose a ship and say ready */
    NAVAL_STAGE_CASTING,  /* both ready: the seed is made */
    NAVAL_STAGE_PLANNING, /* naval_session_match is at a new turn: my orders are wanted */
    NAVAL_STAGE_SEALED,   /* mine are given; the other captain still plans */
    NAVAL_STAGE_SHOWING,  /* naval_session_turn holds the turn; naval_session_shown goes on */
    NAVAL_STAGE_OVER,     /* the match has ended: again, another ship, or leave */
    NAVAL_STAGE_BROKEN    /* naval_session_trouble says why */
} NavalStage;

typedef enum NavalTrouble {
    NAVAL_TROUBLE_NONE,
    NAVAL_TROUBLE_LINK,    /* naval_link_problem says more */
    NAVAL_TROUBLE_VERSION, /* the two programs do not share the rules */
    NAVAL_TROUBLE_STATE,   /* the two consoles came to different results */
    NAVAL_TROUBLE_CHEAT,   /* orders or a fit that do not keep their promise, a ship over its load, or nonsense */
    NAVAL_TROUBLE_LEFT     /* the other captain left */
} NavalTrouble;

typedef struct NavalRules { /* the host's to set */
    uint8_t all_ships;      /* ships neither captain need have met */
} NavalRules;

/* `rival`: the name of the planner to practise against; NULL: a match over the link. */
void naval_session_start(const char *name, const char *rival, int skill, uint32_t now_ms);
void naval_session_poll(uint32_t now_ms); /* polls the link too */
void naval_session_leave(void);

NavalStage naval_session_stage(void);
NavalTrouble naval_session_trouble(void);
int naval_session_is_host(void);
int naval_session_away(void); /* the other captain is not heard now */
int naval_session_side(void); /* mine: 0 the host */

/* The dock */
const char *naval_session_my_name(void);
const char *naval_session_their_name(void);
void naval_session_choose(int ship, const NavalFit *fit); /* the ship and what is on it; takes back "ready". A fit that is not right is
                                                          * mended first. The other captain learns the ship, not the fit */
void naval_session_ready(int ready);
int naval_session_my_ship(void);
int naval_session_their_ship(void); /* -1 not chosen yet */
int naval_session_am_ready(void);
int naval_session_they_ready(void);
const NavalFit *naval_session_my_fit(void);
const NavalFit *naval_session_their_fit(void); /* from the first turn on: both lie open then */
NavalRules naval_session_rules(void);
void naval_session_practice_rival(int ship, const NavalFit *fit); /* practice: the planner's ship, else one drawn; and its fit, NULL one of the
                                                                  * harbour's */
void naval_session_practice_skill(int skill); /* practice: how well it plans, 0 to 3 */
void naval_session_set_rules(NavalRules rules); /* the host; takes back both captains' "ready" */

/* The battle */
const NavalMatch *naval_session_match(void);
void naval_session_open_table(void); /* the captain sees the table: this turn's clock starts (a console may load longer) */
int naval_session_table_open(void);
void naval_session_order(const NavalOrders *orders); /* PLANNING -> SEALED; mended first */
int naval_session_they_sealed(void);
uint32_t naval_session_left_ms(void); /* of this turn's clock; at 0 the orders last given to naval_session_draft go */
void naval_session_draft(const NavalOrders *orders);
const NavalTurn *naval_session_turn(void); /* the turn to show; the match as it stood before it: naval_session_before */
const NavalMatch *naval_session_before(void);
void naval_session_shown(void); /* SHOWING -> PLANNING or OVER */
void naval_session_surrender(void);

/* After it */
void naval_session_again(void); /* both must ask: a new match with the same ships */
void naval_session_to_dock(void);
int naval_session_they_again(void);

extern uint32_t naval_session_test_seed; /* practice only: the same luck every time, for tests; 0 the system's */
extern int (*naval_session_test_rival)(NavalOrders *orders); /* practice only: the rival's orders, for tests; 0 it plans its own */

void naval_session_say(int phrase);
int naval_session_heard(void); /* the phrase just come, once; -1 none */

#endif
