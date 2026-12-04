#ifndef GAME_BATTLE_B_ACTOR_REACTION_TASKS_H
#define GAME_BATTLE_B_ACTOR_REACTION_TASKS_H

#include "game/task.h"

/* [V] Access widths and array strides checked against 8008C98C-8008D3B0.
 * [I] Field names and padding describe the observed layout. */
typedef struct bActorReactionTraitsView {
    u8 pad0[0xAE];
    s16 traitFlags;
} bActorReactionTraitsView;

typedef struct bActorReactionWork {
    s16 actorSlot;
    s16 actorId;
    u32 flags;
    bActorReactionTraitsView *actorTraits;
    u8 padC[0x40];
    s32 savedIdleState;
    u8 resolutionState;
} bActorReactionWork;

typedef struct bActorReactionStatsView {
    u8 pad0[0x1C];
    u32 statusFlags;
} bActorReactionStatsView;

typedef struct bActorReactionPlanView {
    u8 pad0[0xA];
    u8 counterattackPending;
    u8 responseTargetSlot;
    u8 responseMode;
    u8 padD[0x13];
} bActorReactionPlanView;

typedef struct bActorReactionStatusRecordView {
    s32 actionState;
    s8 targetSlot;
    u8 pad5[4];
    u8 ready;
    u8 counterattackPending;
    u8 responseTargetSlot;
    u8 responseMode;
    s8 idleTargetSlot;
    u8 padE[2];
} bActorReactionStatusRecordView;

typedef char bActorReactionWorkSizeCheck[sizeof(bActorReactionWork) == 0x54 ? 1 : -1];
typedef char bActorReactionPlanSizeCheck[sizeof(bActorReactionPlanView) == 0x20 ? 1 : -1];
typedef char bActorReactionStateSizeCheck[sizeof(bActorReactionStatusRecordView) == 0x10 ? 1 : -1];

extern bActorReactionPlanView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bActorReactionStatusRecordView lbl_80309730[12];
extern s16 lbl_80309DCC[12];
extern bActorReactionStatsView *lbl_80309DE4[12];
extern s8 lbl_80347334;
extern s32 lbl_8034733C;
extern UnkTask *lbl_8034736C;
extern s16 lbl_80347374;

void bUpdateLowHpFlag(s16);
/* [V] 8003146C truncates its incoming word with extsb. */
s32 bActionEffectUsesDamageFeedback(s32);
s32 bIsPresentationWorkIdle(void);
s32 battleGetActionTargetMode(s32);
s32 bTryMarkActorReady(s32);
s32 bPollActorActionReady(s32, u32);
s32 bTryResetActorActionTask(UnkTask *);
void bClearActorGridFootprint(s32);
void bChangeActorActionState(s16, s32);
void bSetActorIdleState(s16, s32);
s32 bGetCurrentActorSelectedActionEffect(void);
s32 bFindNearestActor(s32, s32);
void bActorRestoreActiveSlot(UnkTask *);
void bActorWaitInSavedIdleState(UnkTask *);

void bActorEnterIdleWait(UnkTask *);
void bActorAwaitResultAndRestoreIdle(UnkTask *);
void bActorPrepareIdleResultWait(UnkTask *);
void bActorFinishTargetReaction(UnkTask *);

#endif
