#ifndef GAME_BATTLE_B_ACTION_TARGET_DISPATCH_H
#define GAME_BATTLE_B_ACTION_TARGET_DISPATCH_H

#include "game/task.h"

/* [V] The unit's loads/stores establish the field widths and the 0x20-byte
 * plan and 0x10-byte metadata strides. [I] Historical types/names are unknown. */
typedef struct bTargetDispatchPlanView {
    s32 actionKind;
    u8 unk4[2];
    s16 actionId;
    u8 unk8[0x18];
} bTargetDispatchPlanView;

typedef struct bTargetDispatchStatusView {
    u8 unk0[9];
    u8 ready;
    u8 unkA[6];
} bTargetDispatchStatusView;

typedef struct bTargetDispatchActorView {
    u8 unk0[0x1C];
    u32 statusFlags;
} bTargetDispatchActorView;

typedef struct bTargetDispatchWorkView {
    u8 unk0[4];
    u32 flags;
    u8 unk8[0x34];
    s32 resultAmount;
    s32 secondaryResultAmount;
    s16 effectKind0;
    s16 effectKind1;
    s16 effectKind2;
    s16 effectKind3;
    u8 unk4C[4];
    s8 resolutionState;
} bTargetDispatchWorkView;

extern bTargetDispatchPlanView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bTargetDispatchStatusView lbl_80309730[12];
extern bTargetDispatchActorView *lbl_80309DE4[12];

s32 bTryDispatchNonMagicActionTargets(s32 sourceSlot, s32 targetSlot, s32 targetMode, s32 actionKind);
void bResolveNonMagicActionOnTarget(s32 sourceSlot, s32 targetSlot);
s32 bTryDispatchMagicTargets(s32 sourceSlot, s32 targetSlot, s32 targetMode, s32 actionKind);
void bResolveMagicOnTarget(s32 sourceSlot, s32 targetSlot);

#endif
