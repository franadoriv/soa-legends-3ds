#ifndef GAME_BATTLE_B_STAT_MODIFIER_EFFECTS_H
#define GAME_BATTLE_B_STAT_MODIFIER_EFFECTS_H

#include "game/task.h"

/* [V] Access widths and offsets follow all three complete bodies. */
typedef struct bStatModifierActorView {
    u8 unk0[0xE]; s16 statEffectFlags; u8 unk10[4]; u32 currentHp, maximumHp, statusFlags;
} bStatModifierActorView;
typedef struct bStatModifierWorkView {
    u8 unk0[0x3C]; s32 resultAmount; u8 unk40[4]; s16 effectKind0, effectKind1, effectKind2, effectKind3;
} bStatModifierWorkView;

void bQueueStatModifierEffect(s32, s32, s32, s32);
void bQueueDispelAndDamage(s32, s32, s32, s32);
void bQueueDispel(s16, s16, s32, s8);

#endif
