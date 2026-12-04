#ifndef GAME_BATTLE_B_HP_REGENERATION_H
#define GAME_BATTLE_B_HP_REGENERATION_H

#include "game/battle/b_spirit_effects.h"

/* [V] Signed halfword fields and row strides follow the complete callback. */
typedef struct bHpRegenerationAbilityView { u8 unk0[0x1C]; s16 regenerationAmount; u8 unk1E[18]; } bHpRegenerationAbilityView;
typedef struct bHpRegenerationSkillView { u8 unk0[0x18]; s16 regenerationAmount; u8 unk1A[10]; } bHpRegenerationSkillView;
typedef bSpiritEffectItemView bHpRegenerationItemView;
typedef bSpiritEffectActorView bHpRegenerationActorView;
typedef bSpiritEffectWorkView bHpRegenerationWorkView;
typedef bSpiritEffectSelectionView bHpRegenerationSelectionView;
typedef bSpiritEffectStateView bHpRegenerationResultStateView;

typedef char bHpRegenerationAbilitySizeCheck[sizeof(bHpRegenerationAbilityView) == 48 ? 1 : -1];
typedef char bHpRegenerationSkillSizeCheck[sizeof(bHpRegenerationSkillView) == 36 ? 1 : -1];

void bQueueHpRegeneration(s16, s16, s32, s8);

#endif
