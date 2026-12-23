/* The ships captains choose from (docs/naval-battles.md): the port's own figures for a fair duel, and where the disc
 * keeps each ship. Its name, its own figures and its model are read from the disc's data when they are needed. What a
 * captain puts on it is naval_gear.h's. */
#ifndef NAVAL_SHIPS_H
#define NAVAL_SHIPS_H

#include "naval_rules.h"

#define NAVAL_SHIPS 22
#define NAVAL_RIVAL 100 /* added to `definition` for a rival ship's */

/* A gun as the class has it, by its kind: what each piece a captain mounts is measured from. */
typedef struct NavalGun {
    int16_t power; /* before the handicap; 0: the class bears none of the kind */
    uint8_t accuracy, cost, slot;
} NavalGun;

typedef struct NavalClass {
    int16_t definition;  /* the game's definition: 0 to 4 the captain's own ships, NAVAL_RIVAL + n a rival's */
    char scene[6];       /* the scene that has its model, field/aNNNa.mld */
    uint8_t rival_there; /* it is the rival in that scene (number 9000), not the captain's ship (number 0) */
    uint8_t guest;       /* a guest may take it: among the first ships of the story */
    uint8_t great;       /* as long as the Delphinus: its captain's cameras stand farther, and it bears the larger guns */
    int32_t hull;
    int16_t defence, dodge, shield;
    uint8_t spirit_most, spirit_gain, magic;
    uint8_t resist[4];   /* percent it takes of what is red, purple, blue and yellow */
    NavalGun gun[4];     /* by NavalWeaponKind */
    uint8_t handicap;    /* percent of its guns' power, found by tools/naval/rules_test --balance: great ships stand more,
                          * small ones hit harder */
} NavalClass;

extern const NavalClass naval_classes[NAVAL_SHIPS];

#define NAVAL_SKIES 3
int naval_arena(int sky, int great); /* the number of the scene to fight in */

#endif
