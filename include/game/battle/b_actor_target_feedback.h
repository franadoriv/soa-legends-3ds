#ifndef GAME_BATTLE_B_ACTOR_TARGET_FEEDBACK_H
#define GAME_BATTLE_B_ACTOR_TARGET_FEEDBACK_H

#include "game/task.h"

/* [V] Widths and offsets checked in the complete 8002E5D0-8002EB4C body.
 * [I] Partial views and field names do not recover original declarations. */
typedef struct bActionTargetFeedbackActorView {
    s8 slotId; u8 unk1[3]; s8 targetId; u8 unk5; s16 actionKind;
    u8 unk8[0x2A]; s16 actionEffectKind, receivedEffectKind; u8 unk36[2]; s32 feedbackAmount;
    s16 pendingEffectKinds[3]; u8 unk42[0xE]; u32 flags; u8 unk54[6]; s8 alternateTargetId;
    u8 unk5B[0x91]; u32 actionFlags, motionFlags, targetStatusFlags;
    u8 unkF8[0xE4]; UnkTask *actionTask;
} bActionTargetFeedbackActorView;
typedef struct bActionTargetFeedbackWorkView {
    u8 unk0[0x3C]; u32 overrideFlags; u8 unk40[0xC]; bActionTargetFeedbackActorView *actor;
} bActionTargetFeedbackWorkView;

s32 bActorApplyActionTargetFeedback(UnkTask *);

#endif
