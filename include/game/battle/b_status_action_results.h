#ifndef GAME_BATTLE_B_STATUS_ACTION_RESULTS_H
#define GAME_BATTLE_B_STATUS_ACTION_RESULTS_H

#include "game/battle/b_status_effect_results.h"
#include "game/battle/b_spirit_effects.h"

typedef bStatusEffectResultActorView bStatusActionActorView;
typedef bStatusEffectResultWorkView bStatusActionWorkView;
typedef bSpiritEffectSelectionView bStatusActionSelectionView;
typedef bSpiritEffectStateView bStatusActionResultStateView;

void bQueueStatusEffectWithDamage(s32, s32, s32, s32);
void bQueueRestrictedStatusEffect(s32, s32, s32, s32);
void bQueueFullHpRecovery(s16, s16, s32, s8);

#endif
