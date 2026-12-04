#ifndef GAME_BATTLE_B_MP_RECOVERY_H
#define GAME_BATTLE_B_MP_RECOVERY_H

#include "game/battle/b_hp_mp_recovery.h"

typedef bQueuedActionEffectWorkView bMpRecoveryWorkView;
typedef bActionEffectSelectionView bMpRecoverySelectionView;
/* [V] Signed halfword loads, offsets and strides checked against the
 * complete172-byte body. [I] These are partial shared-data views. */
typedef struct bMpRecoveryAbilityView { u8 unk0[0x1C]; s16 mpRecovery; u8 unk1E[18]; } bMpRecoveryAbilityView;
typedef struct bMpRecoveryItemView { u8 unk0[0x1C]; s16 mpRecovery; u8 unk1E[6]; } bMpRecoveryItemView;

typedef char bMpRecoveryAbilitySizeCheck[sizeof(bMpRecoveryAbilityView) == 48 ? 1 : -1];
typedef char bMpRecoveryItemSizeCheck[sizeof(bMpRecoveryItemView) == 36 ? 1 : -1];

void bQueueMpRecovery(s32, s32, s32, s32);

#endif
