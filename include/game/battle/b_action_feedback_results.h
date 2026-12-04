#ifndef GAME_BATTLE_B_ACTION_FEEDBACK_RESULTS_H
#define GAME_BATTLE_B_ACTION_FEEDBACK_RESULTS_H

#include "game/battle/b_actor.h"

/* [V] Access widths, three effect slots, allocation extent and state fields
 * checked in 800316F8-800325B8. [I] Partial views, not historical declarations. */
typedef struct bActionFeedbackActorView {
    s8 slotId; u8 unk1[0x37]; s32 feedbackAmount; s16 pendingEffectKinds[3]; u8 unk42[6];
    s8 reactionSourceId; u8 unk49[7]; u32 flags; u8 unk54[0x1C]; s32 motionComplete;
    u8 unk74[0x78]; u32 actionFlags, motionFlags, targetStatusFlags; u8 unkF8[0xE4]; UnkTask *actionTask;
} bActionFeedbackActorView;

typedef struct bActionFeedbackActorWorkView {
    u8 unk0[0x4C]; bActionFeedbackActorView *actor;
} bActionFeedbackActorWorkView;

typedef struct bActionFeedbackWork {
    s8 feedbackMode, actorId; s16 effectKinds[3], delayFrames; u8 unkA[2]; UnkTask *actorTask;
} bActionFeedbackWork;

typedef struct bActionFeedbackContextView {
    u8 unk0[0xC]; bActorCommandEntry *sharedCommands, *reactionCommands; u8 unk14[0x58];
    u32 flags; u8 unk70[0x84]; u32 activeFeedbackActorMask; u8 unkF8[0x88];
    bActorCommandNode *sharedCommandNodes; u8 unk184[0x40]; s32 activeTaskCount;
} bActionFeedbackContextView;

typedef struct bActionFeedbackGateWorkView { u8 unk0[0x3C]; u32 flags; } bActionFeedbackGateWorkView;

typedef char bActionFeedbackActorSizeCheck[sizeof(bActionFeedbackActorView) == 0x1E0 ? 1 : -1];
typedef char bActionFeedbackWorkSizeCheck[sizeof(bActionFeedbackWork) == 0x10 ? 1 : -1];
typedef char bActionFeedbackContextSizeCheck[sizeof(bActionFeedbackContextView) == 0x1C8 ? 1 : -1];

void bActorStartActionFeedback(UnkTask *, s8);
void bActorClearBusyIfFeedbackIdle(s16);
void bActorRefreshChangedStatusIcons(void);
void bActorActionFeedbackTask(UnkTask *);
void bActorRestoreStatusPanel(s8, s16);

#endif
