#ifndef GAME_BATTLE_B_HP_DRAIN_H
#define GAME_BATTLE_B_HP_DRAIN_H

#include "game/task.h"

/* [V] Field widths and record strides follow the complete GEAE8P body.
 * [I] These partial views do not identify the original record names. */
typedef struct bHpDrainActorView {
    u8 unk0[0x84];
    s16 unk84;
} bHpDrainActorView;

typedef struct bHpDrainSelectionView {
    u8 unk0[6];
    s16 actionId;
    u8 unk8[0x18];
} bHpDrainSelectionView;

typedef struct bHpDrainSkillView {
    u8 unk0[0x1C];
    s8 element;
    u8 unk1D[7];
} bHpDrainSkillView;

typedef struct bHpDrainWorkView {
    u8 unk0[0x3C];
    s32 resultAmount;
    u8 unk40[4];
    s16 effectKind;
} bHpDrainWorkView;

typedef char bHpDrainSelectionSizeCheck[sizeof(bHpDrainSelectionView) == 0x20 ? 1 : -1];
typedef char bHpDrainSkillSizeCheck[sizeof(bHpDrainSkillView) == 0x24 ? 1 : -1];

void bQueueHpDrain(s16 sourceSlot, s16 targetSlot, s32 effectMode, s8 effectKind);

#endif
