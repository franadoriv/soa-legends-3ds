#ifndef GAME_BATTLE_B_ABILITY_MP_RECOVERY_H
#define GAME_BATTLE_B_ABILITY_MP_RECOVERY_H

#include "game/task.h"

/* [V] Access widths/strides checked against the complete 180-byte body.
 * [I] Configuration halfword is a raw unsigned view; explicit signed16
 * conversion at its use reproduces the reference for every bit pattern. */
typedef struct bAbilityMpRecoveryWorkView {
    u8 unk0[0x3C]; s32 resultAmount; u8 unk40[4]; s16 effectKind;
} bAbilityMpRecoveryWorkView;
typedef struct bAbilityMpRecoveryActorView { u8 unk0[0x1C]; u32 statusFlags; } bAbilityMpRecoveryActorView;
typedef struct bAbilityMpRecoverySelectionView { u8 unk0[6]; s16 actionId; u8 unk8[24]; } bAbilityMpRecoverySelectionView;
typedef struct bAbilityMpRecoveryDefinitionView { u8 unk0[0x1C]; u16 mpRecoveryAmount; u8 unk1E[18]; } bAbilityMpRecoveryDefinitionView;

typedef char bAbilityMpRecoverySelectionSizeCheck[sizeof(bAbilityMpRecoverySelectionView) == 32 ? 1 : -1];
typedef char bAbilityMpRecoveryDefinitionSizeCheck[sizeof(bAbilityMpRecoveryDefinitionView) == 48 ? 1 : -1];
void bQueueRestrictedAbilityMpRecovery(s32, s32, s32, s32);

#endif
