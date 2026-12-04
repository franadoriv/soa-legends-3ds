#ifndef GAME_BATTLE_B_SPIRIT_EFFECTS_H
#define GAME_BATTLE_B_SPIRIT_EFFECTS_H

#include "game/battle/b_full_hp_revival.h"

/* [V] Fields, widths and shared row strides follow all four complete bodies. */
typedef struct bSpiritEffectActorView { u8 unk0[0x1C]; u32 statusFlags; } bSpiritEffectActorView;
typedef struct bSpiritEffectEncounterView { u8 unk0[6]; s16 maximumSpirit, currentSpirit; } bSpiritEffectEncounterView;
typedef bFullHpRevivalWorkView bSpiritEffectWorkView;
typedef struct bSpiritEffectSelectionView { u8 unk0[6]; s16 actionId; u8 hitResult; u8 unk9[23]; } bSpiritEffectSelectionView;
typedef bFullHpRevivalStateView bSpiritEffectStateView;
typedef bItemEffectAmountsView bSpiritEffectItemView;

void bQueueGuardAndSpiritRecovery(s16, s16, s32, s8);
void bQueueRestrictedActionEffect(s16, s16, s32, s8);
void bQueueFullSpiritRecovery(s16, s16, s32, s8);
void bQueueSpiritRecovery(s32, s32, s32, s32);

#endif
