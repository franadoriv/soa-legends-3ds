#ifndef GAME_BATTLE_B_SIMPLE_ACTION_EFFECTS_H
#define GAME_BATTLE_B_SIMPLE_ACTION_EFFECTS_H

#include "game/battle/b_regeneration_stat_boost.h"
#include "game/battle/b_ability_mp_recovery.h"

typedef bAbilityMpRecoveryWorkView bSimpleActionEffectWorkView;
typedef bAbilityMpRecoveryActorView bSimpleActionEffectActorView;
typedef bRegenBuffActionPlanView bSimpleActionEffectPlanView;
typedef bRegenBuffHitResultView bSimpleActionEffectHitResultView;

void bQueueUnconditionalActionEffect(s32, s32, s32, s32);
void bQueueStatusImmunity(s32, s32, s32, s32);
void bQueueActionEffectAndMarkHit(s32, s32, s32, s32);

#endif
