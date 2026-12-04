#ifndef GAME_BATTLE_B_ACTOR_RESULT_H
#define GAME_BATTLE_B_ACTOR_RESULT_H

#include "game/task.h"

/* [V] Access widths, three effect slots and state stride checked throughout
 * 8002ECA4-8002EEB0. [I] Partial views, not historical declarations. */
typedef struct bActorResultFeedbackView {
    s8 slotId; u8 unk1[5]; s16 actionKind; u8 unk8[0x2A]; s16 actionEffectKind, receivedEffectKind;
    u8 unk36[2]; s32 feedbackAmount; s16 pendingEffectKinds[3]; u8 unk42[0xE]; u32 flags;
    u8 unk54[0x9C]; u32 motionFlags; u8 unkF4[0xE8]; UnkTask *actionTask;
} bActorResultFeedbackView;
typedef struct bActorResultWorkView {
    u8 unk0[0x44]; s16 effectKind0, effectKind1, effectKind2; u8 unk4A[2];
    bActorResultFeedbackView *actor;
} bActorResultWorkView;
typedef struct bActorHitResultStateView {
    u8 unk0[8]; s8 hitResult; u8 unk9; s8 counterattackPending; u8 unkB[5];
} bActorHitResultStateView;

void bActorRecordTargetResult(bActorResultFeedbackView *, s8);

#endif
