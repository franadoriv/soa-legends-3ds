/* The naval battles' code for the console's memory (docs/naval-battles.md): shared declarations. */
#ifndef GUEST_NAVAL_H
#define GUEST_NAVAL_H

#include "types.h"
#include "../../include/port_naval.h"
#include "../../include/naval_battle.h"
#include "../../host/naval_rules.h" /* its numbers only: its structures are the program's, not the console's memory */
#include "../../host/naval_ships.h"

void navalLeaveBattle(void); /* to the title, whose menu shows the match's result */

/* naval_models.c */
f32 navalShipReach(s32 own);
/* naval_ending.c */
void navalSink(s32 loser);
s32 navalSinking(void);
void navalForgetEnding(void);

/* naval_battle.c */
struct MenuActor;
void navalLoadNames(struct MenuActor *actor, s32 definition);

/* naval_names.c: the game's names */
void navalOwnShipName(s32 definition, char name[0x11]);
s32 navalOwnWeapon(s32 definition, s32 slot); /* the item, -1 none */

#endif
