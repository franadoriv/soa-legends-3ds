#ifndef GAME_BATTLE_B_COMBAT_STATUS_H
#define GAME_BATTLE_B_COMBAT_STATUS_H

#include "game/battle/b_escape_check.h"
#include "game/task.h"

/* [V] Halfword +2 and signed status byte +8/0x10 stride checked in
 * 80010474-80010584. [I] These are partial access layouts. */
typedef struct bActorIdentityView { s16 slotId, actorId; } bActorIdentityView;
typedef struct bActorHitResultView {
    u8 unk0[8]; s8 hitResult; u8 unk9[7];
} bActorHitResultView;

void bUpdateLowHpFlag(s16);
void bAccumulateCounterattackChance(s16);

#endif
