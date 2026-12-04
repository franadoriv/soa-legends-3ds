#ifndef GAME_BATTLE_B_TARGET_SELECTION_H
#define GAME_BATTLE_B_TARGET_SELECTION_H

#include "game/task.h"

/* [V] Access widths and 0x20-byte stride checked in all three reference
 * functions. [I] These storage views do not recover historical type names. */
typedef struct bTargetSelectionActionView {
    s32 actionKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    u8 unk8[5];
    u8 reservedCost;
    u8 unkE[6];
    s8 previousActionTargetSlot;
    u8 unk15[3];
    s8 abilityTargetSlot;
    u8 unk19[3];
    s8 previousItemTargetSlot;
    u8 unk1D[3];
} bTargetSelectionActionView;

typedef struct bTargetSelectionWork {
    u8 targetCount;
    u8 unk1[2];
    u8 selectedTargetIndex;
    u8 unk4[0x84];
} bTargetSelectionWork;

typedef struct bTargetSelectionItemView {
    u8 unk0[0x14];
    s8 consumesOnUse;
    u8 unk15[0xF];
} bTargetSelectionItemView;

typedef struct bTargetSelectionPartyView {
    u8 unk0[0x328];
    s8 partyMembers[4];
} bTargetSelectionPartyView;

typedef struct bTargetSelectionResourceView {
    u8 unk0[0xA];
    s16 availableSpirit;
} bTargetSelectionResourceView;

typedef char bTargetSelectionActionSizeCheck[sizeof(bTargetSelectionActionView) == 0x20 ? 1 : -1];
typedef char bTargetSelectionWorkSizeCheck[sizeof(bTargetSelectionWork) == 0x88 ? 1 : -1];
typedef char bTargetSelectionItemSizeCheck[sizeof(bTargetSelectionItemView) == 0x24 ? 1 : -1];

extern s8 bPartyTargetSlots[4];
extern s8 bEnemyTargetSlots[8];

s8 bGetInitialPartyTargetIndex(s32);
void bSelectPartyTargetTask(UnkTask *);
void bSelectEnemyTargetTask(UnkTask *);

#endif
