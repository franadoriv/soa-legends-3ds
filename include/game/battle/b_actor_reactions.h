#ifndef GAME_BATTLE_B_ACTOR_REACTIONS_H
#define GAME_BATTLE_B_ACTOR_REACTIONS_H

#include "types.h"
#include "game/task.h"

/* [V] Widths/offsets checked against 8008D3B0-8008DEEC; array strides
 * are 0x10 (meta), 0x20 (plan) and 0x0C (candidate).
 * [I] Names describe observed uses, not recovered source declarations. */
typedef struct bActorReactionStatsView {
    u8 pad0[0x1C];
    u32 statusFlags;
    u8 pad20[0x8E];
    s16 traitFlags;
} bActorReactionStatsView;

typedef struct bActorReactionActionView {
    u8 pad0[2];
    s16 actionKind;
} bActorReactionActionView;

typedef struct bActorReactionWork {
    s16 actorSlot;
    s16 actorId;
    u32 behaviorFlags;
    bActorReactionStatsView *actorStats;
    u8 gridX;
    u8 gridY;
    u8 padE[0x3E];
    bActorReactionActionView *action;
    u8 behaviorState;
    u8 exchangeDelay;
} bActorReactionWork;

typedef struct bActorReactionStatusView {
    bActorReactionActionView *action;
    s8 targetSlot;
    u8 pad5[4];
    u8 ready;
    u8 padA[3];
    s8 secondaryTargetSlot;
    u8 padE[2];
} bActorReactionStatusView;

typedef struct bActorReactionPlanView {
    s32 commandKind;
    u8 targetSlot;
    u8 pad5;
    s16 actionId;
    u8 pad8[0x18];
} bActorReactionPlanView;

typedef struct bActorReactionDistanceCandidate {
    s8 actorSlot;
    u8 pad1[3];
    s32 gridDistance;
    s32 separationScore;
} bActorReactionDistanceCandidate;

typedef char bActorReactionWorkSizeCheck[sizeof(bActorReactionWork) == 0x54 ? 1 : -1];
typedef char bActorReactionStatusSizeCheck[sizeof(bActorReactionStatusView) == 0x10 ? 1 : -1];
typedef char bActorReactionPlanSizeCheck[sizeof(bActorReactionPlanView) == 0x20 ? 1 : -1];
typedef char bActorReactionDistanceCandidateSizeCheck[sizeof(bActorReactionDistanceCandidate) == 0xC ? 1 : -1];

void bActorPrepareCurrentActionReaction(UnkTask *);
void bActorMoveToNextGridCorner(UnkTask *);
void bActorResumeNeutralIdle(UnkTask *);
void bActorRunAdjacentActionExchange(UnkTask *);
void bActorSelectAdjacentInteractionTarget(UnkTask *);
s32 bClassifyActorCurrentActionReaction(s16);

#endif
