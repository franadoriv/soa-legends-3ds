#ifndef GAME_BATTLE_B_FULL_MP_RECOVERY_H
#define GAME_BATTLE_B_FULL_MP_RECOVERY_H

#include "game/battle/b_hp_mp_recovery.h"

typedef bQueuedActionEffectWorkView bFullMpRecoveryWorkView;
/* [V] The reference loads signed bytes at FE/FF. */
typedef struct bFullMpRecoveryActorView { u8 unk0[0xFE]; s8 currentMp, maximumMp; } bFullMpRecoveryActorView;

typedef char bFullMpRecoveryActorSizeCheck[sizeof(bFullMpRecoveryActorView) == 256 ? 1 : -1];

void bQueueFullMpRecovery(s32, s32, s32, s32);

#endif
