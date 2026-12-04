#ifndef GAME_BATTLE_B_ACTION_FEEDBACK_DISPATCH_H
#define GAME_BATTLE_B_ACTION_FEEDBACK_DISPATCH_H

#include "game/task.h"

/* [V] Access widths and three-slot layout checked in 8002DF0C-8002E5D0.
 * [I] These partial views do not recover historical declarations. */
typedef struct bPendingActionFeedbackActorView {
    s8 slotId; u8 unk1[0x33]; s16 receivedEffectKind; u8 unk36[2]; s32 feedbackAmount;
    s16 pendingEffectKinds[3]; s8 feedbackMode; u8 unk43[0xA9]; u32 actionFlags, motionFlags, targetStatusFlags;
    u8 unkF8[0xE4]; UnkTask *actionTask;
} bPendingActionFeedbackActorView;
typedef struct bPendingActionFeedbackActorWorkView {
    u8 unk0[0x4C]; bPendingActionFeedbackActorView *actor;
} bPendingActionFeedbackActorWorkView;

void bActorApplyPendingStatusPanelFeedback(UnkTask *, s32, s16);
void bActorStartResultFeedback(UnkTask *, s8);
void bActorDispatchPendingActionFeedback(UnkTask *);

#endif
