#ifndef GAME_BATTLE_B_HP_MP_RECOVERY_H
#define GAME_BATTLE_B_HP_MP_RECOVERY_H

#include "game/task.h"

/* [V] Access widths/strides checked against the complete136-byte body.
 * [I] Raw secondaryEffectAmount is converted to signed16 at its use. */
typedef struct bQueuedActionEffectWorkView { u8 unk0[0x3C]; s32 resultAmount, secondaryResultAmount; s16 effectKind; } bQueuedActionEffectWorkView;
typedef struct bActionEffectSelectionView { u8 unk0[6]; s16 actionId; u8 unk8[24]; } bActionEffectSelectionView;
typedef struct bItemEffectAmountsView { u8 unk0[0x1C]; s16 effectAmount; u16 secondaryEffectAmount; u8 unk20[4]; } bItemEffectAmountsView;

typedef char bActionEffectSelectionSizeCheck[sizeof(bActionEffectSelectionView) == 32 ? 1 : -1];
typedef char bItemEffectAmountsSizeCheck[sizeof(bItemEffectAmountsView) == 36 ? 1 : -1];

void bQueueHpAndMpRecovery(s32, s32, s32, s32);

#endif
