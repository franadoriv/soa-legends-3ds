#ifndef GAME_BATTLE_B_STATUS_EFFECT_RESULTS_H
#define GAME_BATTLE_B_STATUS_EFFECT_RESULTS_H

#include "game/battle/b_stat_modifier_effects.h"

/* [V] Partial actor fields follow both complete bodies and their access widths. */
typedef struct bStatusEffectResultActorView {
    u8 unk0[0xC]; s16 unkC; u8 unkE[6]; u32 currentHp, maximumHp, statusFlags;
    u8 unk20[0x62]; s16 magicAttack;
} bStatusEffectResultActorView;
typedef bStatModifierWorkView bStatusEffectResultWorkView;

void bQueueStatusEffect9(s32, s32, s32, s32);
void bQueueStatusResetAndDamage(s32, s32, s32, s32);

#endif
