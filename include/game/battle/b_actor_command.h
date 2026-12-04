#ifndef GAME_BATTLE_B_ACTOR_COMMAND_H
#define GAME_BATTLE_B_ACTOR_COMMAND_H

#include "game/battle/b_actor_effects.h"

/* [V] Both word accesses checked in the complete 8002DD8C-8002DF0C body.
 * [I] Partial work view; historical declarations remain unknown. */
typedef struct bBattleTaskWorkView {
    u8 unk0[0x3C]; s32 unk3C, secondaryAmount;
} bBattleTaskWorkView;

void bApplyActorCommand(s16, s16, s16);

#endif
