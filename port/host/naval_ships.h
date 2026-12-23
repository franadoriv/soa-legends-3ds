/* The ships captains choose from (docs/naval-battles.md): the port's own figures for a fair duel, and where the disc
 * keeps each ship. Its name, its own figures and its model are read from the disc's data when they are needed. */
#ifndef NAVAL_SHIPS_H
#define NAVAL_SHIPS_H

#include "naval_rules.h"

#define NAVAL_SHIPS 22
#define NAVAL_RIVAL 100 /* added to `definition` for a rival ship's */

typedef struct NavalClass {
    int16_t definition;  /* the game's definition: 0 to 4 the captain's own ships, NAVAL_RIVAL + n a rival's */
    char scene[6];       /* the scene that has its model, field/aNNNa.mld */
    uint8_t rival_there; /* it is the rival in that scene (number 9000), not the captain's ship (number 0) */
    uint8_t guest;       /* a guest may take it: among the first ships of the story */
    uint8_t great;       /* as long as the Delphinus: its captain's cameras stand farther */
    NavalShip fair;      /* its guns' power before the handicap */
    uint8_t handicap;    /* percent of that power, found by tools/naval/rules_test --balance: great ships stand more,
                          * small ones hit harder */
} NavalClass;

extern const NavalClass naval_classes[NAVAL_SHIPS];

#define NAVAL_SKIES 3
int naval_arena(int sky, int great); /* the number of the scene to fight in */

/* The ship as it sails in a fair duel. */
void naval_fair_ship(int id, NavalShip *ship);

#endif
