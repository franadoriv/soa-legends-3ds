#ifndef GAME_BATTLE_B_ACTION_FEEDBACK_DELAY_H
#define GAME_BATTLE_B_ACTION_FEEDBACK_DELAY_H

#include "game/task.h"

/* [V] Widths and offsets checked throughout 80030AE8-8003136C.
 * [I] Partial actor/transition views, not historical declarations. */
typedef struct bActionFeedbackActorView {
    u8 slotId, unk1[3], targetId, unk5; s16 actionKind, actionSubtype; u8 unkA[0x16];
    s16 actionCode; u8 unk22[0x10]; s16 actionEffectKind; u8 unk34[0x1C]; u32 flags;
    u8 unk54[0x98]; u32 actionFlags, motionFlags, targetStatusFlags; u8 unkF8[0x3C];
    s32 actionComplete; u8 unk138[0xA4]; UnkTask *actionTask;
} bActionFeedbackActorView;

typedef struct bActionFeedbackActorWorkView {
    u8 unk0[0x4C]; bActionFeedbackActorView *actor;
} bActionFeedbackActorWorkView;

typedef struct bDelayedActionFeedbackWork {
    UnkTask *sourceTask, *targetTask; s16 elapsedFrames, actionKind, actionSubtype; u8 unkE[2];
} bDelayedActionFeedbackWork;

typedef char bActionFeedbackActorSizeCheck[sizeof(bActionFeedbackActorView) == 0x1E0 ? 1 : -1];
typedef char bDelayedActionFeedbackWorkSizeCheck[sizeof(bDelayedActionFeedbackWork) == 0x10 ? 1 : -1];

s8 bActorGetSharedMotionReactionMode(u32, bActionFeedbackActorView *);
void bActorDelayedActionEffectsTask(UnkTask *);
void bActorDelayedSharedMotionReactionTask(UnkTask *);
void bActorApplyAction24TargetFeedback(UnkTask *);
void bActorCreateDelayedActionEffects(UnkTask *);
void bActorCreateDelayedSharedMotionReaction(UnkTask *, s16, s16);

#endif
