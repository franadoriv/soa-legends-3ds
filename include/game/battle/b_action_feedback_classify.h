#ifndef GAME_BATTLE_B_ACTION_FEEDBACK_CLASSIFY_H
#define GAME_BATTLE_B_ACTION_FEEDBACK_CLASSIFY_H

#include "types.h"

s32 bActionEffectUsesDamageFeedback(s8);
s32 bActionEffectIsHpRecovery(s8);
s32 bActionEffectUsesStatusReaction(s16);
void bActorRequestStatusPanelFade(s16, s8, s16, s16);

#endif
