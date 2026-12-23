/* The naval battles' code for the console's memory (docs/naval-battles.md): shared declarations. */
#ifndef GUEST_NAVAL_H
#define GUEST_NAVAL_H

#include "types.h"
#include "../../include/port_naval.h"
#include "../../include/naval_battle.h"
#include "../../host/naval_rules.h" /* its numbers only: its structures are the program's, not the console's memory */
#include "../../host/naval_gear.h"

void navalLeaveBattle(void); /* to the title, whose menu shows the match's result */

/* naval_models.c */
f32 navalShipReach(s32 own);
/* naval_special.c */
struct mldGroup;
void navalLoadSpecials(void);
void navalSortSpecial(struct mldGroup *group);
/* naval_ending.c */
void navalSink(s32 loser);
s32 navalSinking(void);
void navalForgetEnding(void);

/* naval_battle.c */
struct MenuActor;
void navalLoadNames(struct MenuActor *actor, s32 definition);

/* naval_names.c: the game's names */
enum { NAVAL_TEXT = 40 };
void navalOwnShipName(s32 definition, char name[0x11]);
const char *navalOwnGreat(s32 definition);
void navalPieceName(s32 sort, s32 number, char name[NAVAL_TEXT]);
s32 navalAttribute(s32 sort, s32 number);

#endif
