#ifndef GAME_BATTLE_B_ACTOR_BEHAVIOR_H
#define GAME_BATTLE_B_ACTOR_BEHAVIOR_H

#include "game/task.h"

/* [V] Widths and strides checked in 8008B9E0-8008C98C.
 * [I] Field names describe these uses, not historical declarations. */
typedef struct bActorBehaviorGridPoint {
    u8 x, y;
} bActorBehaviorGridPoint;

typedef struct bActorBehaviorStatsView {
    u8 pad0[0x1C];
    u32 statusFlags;
    u8 pad20[0x8E];
    s16 traitFlags;
} bActorBehaviorStatsView;

typedef struct bActorBehaviorWork {
    s16 actorSlot;
    s16 actorId;
    u32 flags;
    bActorBehaviorStatsView *actorData;
    bActorBehaviorGridPoint position;
    bActorBehaviorGridPoint previousGridPosition;
    UnkTaskCallback savedCallback;
    /* [V] The route overlaps the savedIdleState and behaviorState fields.
     * [I] The grid boundary is not a proven maximum route length. */
    union {
        struct {
            u8 length, index;
            s8 mode;
            bActorBehaviorGridPoint points[30];
            s8 grid[11 * 11];
        } route;
        struct {
            u8 pad14[0x38];
            s32 savedIdleState;
            u8 behaviorState;
        } action;
    } data;
} bActorBehaviorWork;

typedef struct bActorBehaviorCommandView {
    s32 commandKind;
    s8 target;
    u8 pad5;
    s16 selection;
    u8 pad8[0x18];
} bActorBehaviorCommandView;

typedef struct bActorBehaviorStatusView {
    s32 actionState;
    u8 pad4[4];
    u8 hitResult, ready;
    u8 padA[3];
    s8 target;
    u8 padE[2];
} bActorBehaviorStatusView;

typedef struct bActorBehaviorDistanceCandidate {
    s8 actorSlot;
    u8 pad1[3];
    s32 gridDistance;
    s32 separationScore;
} bActorBehaviorDistanceCandidate;

typedef char bActorBehaviorWorkSizeCheck[sizeof(bActorBehaviorWork) == 0xCC ? 1 : -1];
typedef char bActorBehaviorCommandSizeCheck[sizeof(bActorBehaviorCommandView) == 0x20 ? 1 : -1];
typedef char bActorBehaviorStatusSizeCheck[sizeof(bActorBehaviorStatusView) == 0x10 ? 1 : -1];
typedef char bActorBehaviorDistanceCandidateSizeCheck[sizeof(bActorBehaviorDistanceCandidate) == 12 ? 1 : -1];

void bEnemyActorDispatchSelectedCommand(UnkTask *);
void bActorRestoreActiveSlot(UnkTask *);
void bActorIdleTrackNearestOpponent(UnkTask *);
void bActorWaitInTargetingIdleState(UnkTask *);
void bActorSelectAndApproachOpponent(UnkTask *);
s32 bActorStartTargetApproach(s16, bActorBehaviorWork *, UnkTask *);
void bActorWaitInSavedIdleState(UnkTask *);
void bActorStepAwayFromOpponents(UnkTask *);

#endif
