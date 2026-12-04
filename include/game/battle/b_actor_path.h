#ifndef GAME_BATTLE_B_ACTOR_PATH_H
#define GAME_BATTLE_B_ACTOR_PATH_H

#include "game/task.h"
#include "game/battle/battle_setup.h"

/* [V] Widths and offsets checked against every assembly body in this unit.
 * [I] Names describe the observed grid operations, not historical types. */
typedef union bPathGridPosition {
    u16 packed;
    struct { u8 x, y; } cell;
} bPathGridPosition;

typedef struct bActorPathWorkView {
    s16 actorIndex;
    u8 pad2[6];
    battleActorStats *actorStats;
    bPathGridPosition gridPosition;
    bPathGridPosition previousPosition;
    u8 pad10[4];
    u8 routeLength;
    u8 pad15;
    u8 routeMode;
    u8 pad17[0x3C];
    u8 distanceGrid[0x79];
} bActorPathWorkView;

typedef struct bActorPathStateView {
    s32 actionState;
    u8 pad4[12];
} bActorPathStateView;

typedef struct bActorGridDistanceResult {
    s8 actorIndex;
    u8 pad1[3];
    s32 gridDistance;
    s32 separationScore;
} bActorGridDistanceResult;

typedef struct bPathQueuePoint { u8 x, y; } bPathQueuePoint;

typedef char bActorPathWorkViewSizeCheck[sizeof(bActorPathWorkView) == 0xCC ? 1 : -1];
typedef char bActorGridDistanceResultSizeCheck[sizeof(bActorGridDistanceResult) == 12 ? 1 : -1];
typedef char bActorPathStateViewSizeCheck[sizeof(bActorPathStateView) == 16 ? 1 : -1];

extern UnkTask *lbl_80309700[12];
extern battleActorStats *lbl_80309DE4[12];
extern bActorPathStateView lbl_80309730[12];
extern bActorGridDistanceResult lbl_80302C08[12];
/* These private queue symbols must remain external to avoid link-order cycles. */
extern bPathQueuePoint lbl_80309300[0x200];
extern s16 lbl_8034734C, lbl_8034734E;
extern u8 *lbl_80347350, *lbl_80347354;

s32 bPathVisitGridCell(s8, s8, s8, u8 *, s32);
void bPathExpandGridNeighbors(s8, s8, u8 *, s32, s32);
s32 bCanActorTraverseGridAt(s8, s8, u8 *, s32);
void bPathEnqueueTargetBorderCell(s8, s8, u8 *, s32, s32);
s32 bSearchActorPathToTarget(s32, s32);
s32 bCanActorOccupyGridAt(bActorPathWorkView *, bActorPathWorkView *, s8, s8);
s32 bCanActorFitBesideTarget(s32, s32);
s32 bIsActorAdjacentToTarget(s32, s32);
s32 bEvaluateActorTargetApproach(s32, s32);
void bMeasureActorGridDistance(s32, bActorGridDistanceResult *, s32, battleActorStats *, s8, s8);
void bBuildActorDistanceSortedList(s32, bActorGridDistanceResult *, s32);
s32 bFindFarthestActor(s32, s32);
s32 bFindNearestActor(s32, s32);
s32 bFindNearestReachableTarget(s32, s32);

#endif
