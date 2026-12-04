#ifndef GAME_BATTLE_B_PARTY_ATTACK_H
#define GAME_BATTLE_B_PARTY_ATTACK_H

#include "game/task.h"

/* [V] Widths/strides checked against 80085CE0-80086C48 and the called
 * path/action routines. [I] Local field names and padding are descriptive. */
typedef struct bPartyAttackGridPoint {
    u8 x, y;
} bPartyAttackGridPoint;

typedef struct bPartyAttackWorkView {
    s16 actorSlot;
    u8 pad2[2];
    u32 commandFlags;
    u8 pad8[4];
    bPartyAttackGridPoint position;
    bPartyAttackGridPoint previous;
    UnkTaskCallback savedCallback;
    u8 pathCount;
    u8 pathIndex;
    u8 pathMode;
    bPartyAttackGridPoint path[12];
    u8 pad2F[0xD];
    s32 pendingDamage;
    u8 pad40[0x10];
    u8 actionPhase;
} bPartyAttackWorkView;

typedef struct bPartyAttackResultPlanView {
    u8 pad0[4];
    s8 targetSlot;
    u8 pad5[3];
    u8 hitResult;
    u8 inflictedEffect;
    u8 counterattackPending;
    u8 padB[0x15];
} bPartyAttackResultPlanView;

typedef struct bPartyAttackStateView {
    u8 pad0[4];
    u8 targetSlot;
    u8 pad5[4];
    u8 ready;
    u8 counterattackPending;
    u8 padB[2];
    u8 secondaryTargetSlot;
    u8 padE[2];
} bPartyAttackStateView;

typedef struct bPartyAttackActorView {
    u8 pad0[0x1C];
    u32 statusFlags;
} bPartyAttackActorView;

typedef char bPartyAttackWorkSizeCheck[sizeof(bPartyAttackWorkView) == 0x54 ? 1 : -1];
typedef char bPartyAttackResultPlanSizeCheck[sizeof(bPartyAttackResultPlanView) == 0x20 ? 1 : -1];
typedef char bPartyAttackStateSizeCheck[sizeof(bPartyAttackStateView) == 0x10 ? 1 : -1];

extern bPartyAttackResultPlanView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bPartyAttackStateView lbl_80309730[12];
extern s16 lbl_80309DCC[12];
extern bPartyAttackActorView *lbl_80309DE4[12];
extern s32 lbl_80347348;
extern s16 lbl_80347374;

void bApplyActorCommand(s16, s16, s16);
s32 bDispatchActionEffect(s16, s16, s32, u8);
s32 bTryDispatchActorAction(s32, s32);
void bAdvanceActorPathWaypoint(bPartyAttackWorkView *);
s32 bPollActorActionReady(s32, u32);
void bStartActorGridMove(s16);
void bChangeActorActionState(s16, s32);
void bSetActorIdleState(s16, s32);
void bClearActorGridMoveTrail(bPartyAttackWorkView *, s16);
s32 bTryReserveActorGridPosition(bPartyAttackWorkView *, u8, u8, s16);
s8 bBuildActorRouteFromDistanceGrid(bPartyAttackWorkView *);
void bPartyActorAcquireResumeTarget(UnkTask *);
void bActorRestoreActiveSlot(UnkTask *);

void bPartyActorAttackInPlace(UnkTask *);
void bPartyActorApproachAndAttack(UnkTask *);

#endif
