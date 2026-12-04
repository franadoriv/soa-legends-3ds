#ifndef GAME_BATTLE_B_DEFEAT_STATUS_EFFECTS_H
#define GAME_BATTLE_B_DEFEAT_STATUS_EFFECTS_H

#include "game/battle/b_stat_modifier_effects.h"
#include "game/battle/b_spirit_effects.h"

/* [V] Actor flag/halfword widths and sixteen-byte state rows follow all bodies. */
typedef struct bDefeatStatusEffectActorView { u8 unk0[0x1C]; u32 statusFlags; u8 unk20[0x22]; s16 instantDefeatMultiplier; } bDefeatStatusEffectActorView;
typedef bStatModifierWorkView bDefeatStatusEffectWorkView;
typedef bSpiritEffectStateView bDefeatStatusEffectStateView;

void bQueueStatusReset(s32, s32, s32, s32);
void bQueueInstantDefeatOrDamage(s32, s16, s32, s8);
void bQueueInstantDefeatAttempt(s32, s32, s32, s32);

#endif
