#ifndef GAME_BATTLE_B_ACTOR_ACTION_H
#define GAME_BATTLE_B_ACTOR_ACTION_H

#include "game/task.h"

/* [V] Widths and offsets follow the loads/stores in 8007FAB0-8008100C.
 * [I] These names and padding describe the observed layout, not original types. */
typedef struct bGridPosition {
    u8 x, y;
} bGridPosition;

typedef struct bActorAction {
    u8 pad0[6];
    s16 kind;
} bActorAction;

typedef struct bActorActionWork {
    s16 actor;
    u8 pad2[2];
    u32 flags;
    u8 pad8[4];
    bGridPosition position;
    u8 padE[2];
    UnkTaskCallback savedCallback;
    u8 pad14;
    s8 pathIndex;
    u8 pad16;
    bGridPosition path[12];
    u8 pad2F[0x1D];
    bActorAction *action;
    s8 state;
} bActorActionWork;

typedef struct bActorDefinitionView {
    u8 pad0[0x1C];
    u32 flags;
    u8 pad20[0x8C];
    s8 width, height;
} bActorDefinitionView;

typedef struct bActorActionPlan {
    u32 kind;
    u8 pad4[2];
    s16 action;
    u8 pad8[0x18];
} bActorActionPlan;

typedef struct bActorActionStatus {
    u8 pad0[9];
    s8 ready;
    u8 padA[3];
    s8 target;
    u8 padE[2];
} bActorActionStatus;

typedef struct bActorDistanceCandidate {
    s8 actor;
    u8 pad1[3];
    s32 gridDistance;
    s32 separationScore;
} bActorDistanceCandidate;

typedef char bActorActionWorkSizeCheck[sizeof(bActorActionWork) == 0x54 ? 1 : -1];
typedef char bActorActionPlanSizeCheck[sizeof(bActorActionPlan) == 0x20 ? 1 : -1];
typedef char bActorActionStatusSizeCheck[sizeof(bActorActionStatus) == 0x10 ? 1 : -1];
typedef char bActorDistanceCandidateSizeCheck[sizeof(bActorDistanceCandidate) == 0xC ? 1 : -1];

extern UnkTask *lbl_80309700[12];
extern bActorDefinitionView *lbl_80309DE4[12];
extern bActorActionPlan lbl_80309174[12];
extern bActorActionStatus lbl_80309730[12];
extern s16 lbl_80302BF0[12];
extern bActorDistanceCandidate lbl_80302C08[12];
extern s8 lbl_80347334;
extern s32 lbl_8034733C;
extern s32 lbl_80347348;
extern u8 *lbl_80347350;
extern u8 *lbl_80347354;
extern s16 lbl_80347374;

UnkTask *bActorGetTaskByIdOrDefault(s8);
s32 bIsPresentationWorkIdle(void);
s32 battleGetAbilityEffect(u32);
s32 battleGetActionTargetMode(s32);
s32 battleIsSlotActive(s8);
s32 bTryDispatchNonMagicActionTargets(s32, s32, u8, u32);
s32 bTryDispatchMagicTargets(s32, s32, u8, u32);
void bSetActorIdleState(s16, s32);
void bResolveCurrentActionOnActor(s16);
s32 bCanActorTraverseGridAt(s32, s32, u8 *, s16);
void bBuildActorDistanceSortedList(s16, bActorDistanceCandidate *, s32);

s32 bTryDispatchActorAction(s32, s32);
s16 actorGetActionKind(s32);
s32 bTryMarkActorReady(s32);
void bAdvanceActorPathWaypoint(bActorActionWork *);
s32 bPollActorActionReady(s32, u32);
void bActorResumeSavedCallback(UnkTask *);
s32 bTryAcquireActorResumeTarget(UnkTask *);
s32 bTryResetActorActionTask(UnkTask *);
void bActorAcquireResumeTarget(UnkTask *);
void bClearActorGridFootprint(s32);
void bPlanActorStepAway(bActorActionWork *, s32);

#endif
