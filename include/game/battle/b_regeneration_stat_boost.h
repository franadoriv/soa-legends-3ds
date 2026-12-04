#ifndef GAME_BATTLE_B_REGENERATION_STAT_BOOST_H
#define GAME_BATTLE_B_REGENERATION_STAT_BOOST_H

#include "game/task.h"

/* [V] Partial views checked against the complete 152-byte reference. */
typedef struct bRegenBuffActorStatsView { u8 unk0[14]; s16 statEffectFlags; } bRegenBuffActorStatsView;
typedef struct bRegenBuffWorkView {
    u8 unk0[0x3C]; s32 resultAmount; u8 unk40[4]; s16 effectKind0, effectKind1, effectKind2;
} bRegenBuffWorkView;
typedef struct bRegenBuffActionPlanView { u8 unk0[8]; s8 hitResult; u8 unk9[23]; } bRegenBuffActionPlanView;
typedef struct bRegenBuffHitResultView { u8 unk0[8]; s8 hitResult; u8 unk9[7]; } bRegenBuffHitResultView;

typedef char bRegenBuffActorSizeCheck[sizeof(bRegenBuffActorStatsView) == 16 ? 1 : -1];
typedef char bRegenBuffActionPlanSizeCheck[sizeof(bRegenBuffActionPlanView) == 32 ? 1 : -1];
typedef char bRegenBuffHitResultSizeCheck[sizeof(bRegenBuffHitResultView) == 16 ? 1 : -1];

void bQueueRegenerationAndStatBoosts(s32, s32, s32, s32);

#endif
