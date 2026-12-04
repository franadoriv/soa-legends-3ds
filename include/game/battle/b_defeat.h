#ifndef GAME_BATTLE_B_DEFEAT_H
#define GAME_BATTLE_B_DEFEAT_H

#include "game/battle/b_escape_result.h"

extern u32 lbl_80346A90;
extern u32 lbl_80347364;

/* [I] The dispatch caller ignores the callback return register. */
void bBeginDefeatTransition(void);

#endif
