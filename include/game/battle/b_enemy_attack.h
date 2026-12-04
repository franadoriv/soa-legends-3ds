#ifndef GAME_BATTLE_B_ENEMY_ATTACK_H
#define GAME_BATTLE_B_ENEMY_ATTACK_H

#include "game/task.h"

/* [V] Access widths and array strides checked in 80087844-80088ABC.
 * [I] Names describe the observed uses, not historical declarations. */
typedef struct bEnemyAttackGridPoint {
    u8 gridX, gridY;
} bEnemyAttackGridPoint;

typedef struct bEnemyAttackWorkView {
    s16 actorSlot;
    s16 actorId;
    u32 actionFlags;
    u8 pad8[4];
    u8 gridX, gridY;
    u8 padE[6];
    /* [V] The route window at +0x17 overlaps the action fields.
     * [I] Its extent up to the +0x53 grid is not a proven path limit. */
    union {
        struct {
            u8 length;
            u8 waypointIndex;
            u8 pad16;
            bEnemyAttackGridPoint points[30];
            u8 distanceGrid[11 * 11];
        } route;
        struct {
            u8 pad14[0x28];
            s32 resultAmount;
            u8 pad40[0x10];
            u8 resolutionState;
            u8 pad51[0x7B];
            s16 retryTimer;
        } action;
    } data;
} bEnemyAttackWorkView;

typedef struct bEnemyAttackPlanView {
    u8 pad0[4];
    u8 targetSlot;
    u8 pad5[3];
    u8 hitResult;
    u8 inflictedEffect;
    u8 counterattackPending;
    u8 padB[0x15];
} bEnemyAttackPlanView;

typedef struct bEnemyAttackStateView {
    u8 pad0[4];
    u8 targetSlot;
    u8 pad5[4];
    u8 ready;
    u8 counterattackPending;
    u8 padB[2];
    u8 idleTargetSlot;
    u8 padE[2];
} bEnemyAttackStateView;

typedef struct bEnemyAttackStatsView {
    u8 pad0[0x1C];
    u32 statusFlags;
} bEnemyAttackStatsView;

typedef struct bEnemyAttackEffectSnapshot {
    s32 effectKind;
    u8 unused[4];
} bEnemyAttackEffectSnapshot;

typedef char bEnemyAttackPlanSizeCheck[sizeof(bEnemyAttackPlanView) == 0x20 ? 1 : -1];
typedef char bEnemyAttackStateSizeCheck[sizeof(bEnemyAttackStateView) == 0x10 ? 1 : -1];
typedef char bEnemyAttackEffectSnapshotSizeCheck[sizeof(bEnemyAttackEffectSnapshot) == 8 ? 1 : -1];

extern bEnemyAttackPlanView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bEnemyAttackStateView lbl_80309730[12];
extern s16 lbl_80309DCC[12];
extern bEnemyAttackStatsView *lbl_80309DE4[12];
extern s32 lbl_80347348;
extern s16 lbl_80347374;
extern s16 lbl_80347376;

void bApplyActorCommand(s16, s16, s16);
s32 bDispatchActionEffect(s32, s32, s32, s32);
s32 bTryDispatchActorAction(s32, s32);
void bAdvanceActorPathWaypoint(bEnemyAttackWorkView *);
s32 bPollActorActionReady(s32, u32);
void bClearActorGridFootprint(s32);
void bStartActorGridMove(s16);
void bChangeActorActionState(s16, s32);
void bSetActorIdleState(s16, s32);
void bClearActorGridMoveTrail(bEnemyAttackWorkView *, s16);
/* [V] These callees narrow coordinates themselves (817B8/817C8,
 * 82B04/82B08); the path callers pass zero-extended bytes in r3-r5. */
s32 bTryReserveActorGridPosition(bEnemyAttackWorkView *, s32, s32, s16);
u8 bBuildActorRouteFromDistanceGrid(bEnemyAttackWorkView *);
s32 bCanActorTraverseGridAt(s32, s32, u8 *, s16);
void bEnemyActorAcquireResumeTarget(UnkTask *);
void bEnemyActorAttackWithoutApproach(UnkTask *);
void bEnemyActorApproachAndAttack(UnkTask *);

#endif
