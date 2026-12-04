#ifndef GAME_BATTLE_B_HP_RECOVERY_H
#define GAME_BATTLE_B_HP_RECOVERY_H

#include "game/battle/b_spirit_effects.h"

/* [V] Signed fields/strides and root6 follow the complete432-byte callback. */
typedef struct bHpRecoveryAbilityView { u8 unk0[0x1C]; s16 effectValue; u8 unk1E[18]; } bHpRecoveryAbilityView;
typedef struct bHpRecoverySkillView { u8 unk0[0x18]; s16 effectValue; u8 unk1A[10]; } bHpRecoverySkillView;
typedef bSpiritEffectItemView bHpRecoveryItemView;
typedef bSpiritEffectWorkView bHpRecoveryWorkView;
typedef bSpiritEffectSelectionView bHpRecoverySelectionView;
typedef bSpiritEffectStateView bHpRecoveryResultStateView;
typedef bSpiritEffectEncounterView bHpRecoveryEncounterView;

typedef char bHpRecoveryAbilitySizeCheck[sizeof(bHpRecoveryAbilityView) == 48 ? 1 : -1];
typedef char bHpRecoverySkillSizeCheck[sizeof(bHpRecoverySkillView) == 36 ? 1 : -1];

void bQueueHpRecovery(s32, s16, s32, s8);

#endif
