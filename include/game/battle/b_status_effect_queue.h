#ifndef GAME_BATTLE_B_STATUS_EFFECT_QUEUE_H
#define GAME_BATTLE_B_STATUS_EFFECT_QUEUE_H

#include "game/battle/b_stat_modifier_effects.h"

/* [V] Partial actor fields follow all four complete callback bodies. */
typedef struct bStatusEffectQueueActorView {
    u8 unk0[0xC]; s16 unkC; u8 unkE[0xE]; u32 statusFlags;
    u8 unk20[0x62]; s16 magicAttack;
} bStatusEffectQueueActorView;
typedef bStatModifierWorkView bStatusEffectQueueWorkView;

void bQueueStatusEffect14(s32, s32, s32, s32);
void bQueueStatusEffects12And13(s32, s32, s32, s32);
void bQueueStatusEffect11(s32, s32, s32, s32);
void bQueueStatusEffect10(s32, s32, s32, s32);

#endif
