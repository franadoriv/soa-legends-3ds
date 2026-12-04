#ifndef GAME_BATTLE_B_TURN_COMPLETION_H
#define GAME_BATTLE_B_TURN_COMPLETION_H

#include "game/battle/b_escape_result.h"
#include "game/task.h"

/* [V] Complete8007050C accesses and adjacent state/task services
 * establish widths/strides. [I] Historical declarations/padding unknown. */
typedef struct bTurnCompletionActorStateView {
    s32 actionState;
    u8 targetSlot;
    u8 unk5[3];
    s8 hitResult;
    u8 ready;
    u8 unkA[3];
    u8 idleTargetSlot;
    u8 unkE[2];
} bTurnCompletionActorStateView;

typedef struct bTurnCompletionCommandView {
    s32 commandKind;
    u8 targetSlot;
    u8 unk5;
    s16 actionId;
    s8 hitResult;
    u8 unk9[4];
    u8 unkD;
    u8 unkE;
    u8 unkF[0x11];
} bTurnCompletionCommandView;

typedef struct bTurnCompletionActorStatsView {
    u8 unk0[0x1C];
    u32 statusFlags;
    u8 unk20[0xDE];
    s8 currentMp;
    s8 maximumMp;
} bTurnCompletionActorStatsView;

typedef struct bTurnCompletionWorkView {
    u8 unk0[4];
    u32 flags;
} bTurnCompletionWorkView;

extern bTurnCompletionActorStateView lbl_80309730[12];
extern bTurnCompletionCommandView lbl_80309174[12];
extern s8 lbl_803092F4[12];
extern UnkTask *lbl_80309700[12];
extern s8 lbl_80347334;
extern s8 lbl_80347335;
extern s32 lbl_80347338;
extern s32 lbl_8034733C;
extern s16 lbl_80347374;
extern s16 lbl_80347376;
extern s16 lbl_80347378;

void bUpdateTurnCompletionPhase(void);

#endif
