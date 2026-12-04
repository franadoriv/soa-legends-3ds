#ifndef GAME_BATTLE_B_DAMAGE_STATUS_EFFECTS_H
#define GAME_BATTLE_B_DAMAGE_STATUS_EFFECTS_H

#include "game/task.h"

/* [V] Word/halfword accesses checked against all six complete wrappers. */
typedef struct bDamageStatusWorkView {
    u8 unk0[0x3C]; s32 damageAmount; u8 unk40[4]; s16 effectKind0, effectKind1, effectKind2, effectKind3;
} bDamageStatusWorkView;
typedef struct bDamageStatusActorView {
    u8 unk0[0x14]; u32 currentHp; u8 unk18[4]; u32 statusFlags;
} bDamageStatusActorView;

typedef char bDamageStatusWorkSizeCheck[sizeof(bDamageStatusWorkView) == 0x4C ? 1 : -1];
typedef char bDamageStatusActorSizeCheck[sizeof(bDamageStatusActorView) == 0x20 ? 1 : -1];

void bQueueDamageWithEffect73(s32, s32, s32, s32);
void bQueueDamageWithEffect72(s32, s32, s32, s32);
void bQueueDamageWithEffect71(s32, s32, s32, s32);
void bQueueDamageWithEffect70(s32, s32, s32, s32);
void bQueueDamageWithEffect69(s32, s32, s32, s32);
void bQueueDamageWithInstantDefeatAttempt(s32, s32, s32, s32);

#endif
