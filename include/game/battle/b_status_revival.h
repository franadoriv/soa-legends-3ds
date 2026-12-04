#ifndef GAME_BATTLE_B_STATUS_REVIVAL_H
#define GAME_BATTLE_B_STATUS_REVIVAL_H

#include "game/battle/b_spirit_effects.h"

/* [V] Fullword maximumHp/statusFlags accesses and status row strides follow both bodies. */
typedef struct bStatusRevivalActorView { u8 unk0[0x18]; u32 maximumHp, statusFlags; } bStatusRevivalActorView;
typedef bSpiritEffectWorkView bStatusRevivalWorkView;
typedef bSpiritEffectSelectionView bStatusRevivalSelectionView;
typedef bSpiritEffectStateView bStatusRevivalStateView;

void bQueueFullHpRevivalWithStatusClear(s16, s16, s32, s8);
void bQueueHalfHpRevivalWithStatusClear(s32, s32, s32, s32);

#endif
