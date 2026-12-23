/* What a captain puts on a ship before a battle (docs/naval-battles.md, "Preparing the ship"): guns, parts, the locker's
 * things, spells, crew and the order of the officers. Every piece has a load and every ship bears the same, so that a
 * captain far into the story has more to choose from, not more to fight with. The names are read from the disc's data by
 * the numbers given here; the figures are the port's own. */
#ifndef NAVAL_GEAR_H
#define NAVAL_GEAR_H

#include "naval_ships.h"

#define NAVAL_LOAD 20 /* what a ship bears */

typedef enum NavalSort {
    NAVAL_NOTHING, NAVAL_GUN_PIECE, NAVAL_FIGUREHEAD, NAVAL_ENGINE, NAVAL_DECK, NAVAL_ITEM, NAVAL_SPELL, NAVAL_MATE, NAVAL_OFFICER_PIECE
} NavalSort;

/* What one of the crew does by being there. */
typedef enum NavalHelp {
    NAVAL_NO_HELP, NAVAL_HELPS_DEFENCE, NAVAL_HELPS_SHIELD, NAVAL_HELPS_DODGE, NAVAL_HELPS_QUICK /* turns */, NAVAL_HELPS_FOCUS,
    NAVAL_HELPS_SHARP, NAVAL_HELPS_CANNONS /* percent */, NAVAL_HELPS_BATTERIES, NAVAL_HELPS_TORPEDOES /* points of aim */,
    NAVAL_HELPS_GREAT, NAVAL_HELPS_LOCKER /* uses of each thing in it */
} NavalHelp;

typedef struct NavalPiece {
    uint8_t sort;     /* NavalSort */
    uint8_t load;
    uint8_t common;   /* a guest has it too */
    uint8_t step;     /* its place in a line of like things, from 1: who owns one knows those before it. 0: in no line */
    int16_t small, great; /* the game's number of it on a small ship and on a great one; -1 not for it. Spells, crew and
                           * officers have the same in both */
    uint8_t kind;     /* a gun's NavalWeaponKind; one of the crew: the post, one mate each */
    uint8_t reach, element; /* a gun's */
    int8_t accuracy, cost;  /* added to the class's gun */
    int16_t power;    /* a gun: percent of the class's; a part: what it adds */
    uint8_t help;     /* NavalHelp, by `power` */
    NavalThing thing; /* what an order can do with it */
    NavalOfficer officer;
} NavalPiece;

#define NAVAL_PIECES 118 /* the first is nothing */
extern const NavalPiece naval_pieces[NAVAL_PIECES];

/* What is on a ship: a piece's number for each place, 0 an empty one. These bytes go to the other console. */
#define NAVAL_FIT_PLACES 23
enum {
    NAVAL_FIT_GUNS = 0, NAVAL_FIT_FIGUREHEAD = 4, NAVAL_FIT_ENGINE, NAVAL_FIT_DECK, NAVAL_FIT_LOCKER, NAVAL_FIT_SPELLS = 11, NAVAL_FIT_CREW = 15,
    NAVAL_FIT_OFFICERS = 19 /* by phase; always four different ones */
};
typedef struct NavalFit {
    uint8_t place[NAVAL_FIT_PLACES];
} NavalFit;

int naval_place_sort(int place); /* NavalSort */
int naval_piece_number(const NavalPiece *piece, int ship); /* the game's number of it on this ship, -1 not for it */
/* May this piece be in this place of this ship, the load apart? Twice the same, or two mates of one post, are refused with
 * the rest of the fit in mind; `fit` may be NULL. */
int naval_piece_goes(int ship, const NavalFit *fit, int place, int piece);
int naval_fit_load(const NavalFit *fit);
int naval_fit_right(int ship, const NavalFit *fit); /* 1: it can sail */
void naval_fit_mend(int ship, NavalFit *fit); /* what the ship cannot bear is taken off, the last places first */
/* The ship as it sails with a fit that is right. */
void naval_fit_ship(int ship, const NavalFit *fit, NavalShip *out);

/* The pieces a captain knows of. */
typedef struct NavalKnown {
    uint8_t bits[(NAVAL_PIECES + 7) / 8];
} NavalKnown;
void naval_known_common(NavalKnown *known); /* a guest's, and nobody has fewer */
void naval_known_add(NavalKnown *known, int sort, int number); /* the piece of the game's number, and those before it in its line */
int naval_knows(const NavalKnown *known, int piece);

/* Fits of the harbour, of common pieces only and of the whole load: for who does not want to prepare a ship. */
typedef enum NavalStyle_ { NAVAL_FIT_STEADY, NAVAL_FIT_GUNNER, NAVAL_FIT_MAGE, NAVAL_FITS } NavalFitStyle;
void naval_harbour_fit(int ship, int style, NavalFit *fit);

#endif
