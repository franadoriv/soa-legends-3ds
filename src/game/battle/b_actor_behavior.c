#include "game/battle/b_actor_behavior.h"

extern bActorBehaviorDistanceCandidate lbl_80302CB8[12];
extern bActorBehaviorCommandView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bActorBehaviorStatusView lbl_80309730[12];
extern s16 lbl_80309DCC[12];
extern bActorBehaviorStatsView *lbl_80309DE4[12];
extern s8 lbl_80347334;
extern s32 lbl_8034733C;
extern s16 lbl_80347374;

s32 rand(void);
s32 bIsPresentationWorkIdle(void);
s32 battleIsSlotActive(s32);
s32 bPollActorActionReady(s32, u32);
s32 bTryResetActorActionTask(UnkTask *);
void bPlanActorStepAway(bActorBehaviorWork *, s32);
s32 bIsCurrentActionTarget(s32);
void bStartActorGridMove(s16);
void bResetActorActionState(s16, s32);
void bChangeActorActionState(s16, s32);
void bSetActorIdleState(s16, s32);
void bClearActorGridMoveTrail(bActorBehaviorWork *, s16);
s32 bTryReserveActorGridPosition(bActorBehaviorWork *, s32, s32, s16);
s32 bActorRouteHasMovingStartAndMultipleSegments(s32);
s32 bStepToRouteDistanceNeighbor(bActorBehaviorGridPoint *, s32, s8 *, bActorBehaviorGridPoint *);
s32 bCanActorTraverseGridAt(s32, s32, s8 *, s16);
s32 bIsActorAdjacentToTarget(s32, s32);
s32 bEvaluateActorTargetApproach(s32, s32);
void bBuildActorDistanceSortedList(s32, bActorBehaviorDistanceCandidate *, s32);
s32 bFindNearestActor(s32, s32);
void bEnemyActorExecuteSkill(UnkTask *);
void bEnemyActorAttackWithoutApproach(UnkTask *);
void bEnemyActorApproachAndAttack(UnkTask *);
void bEnemyActorGuard(UnkTask *);
void bEnemyActorRunEscape(UnkTask *);
s32 bAiSelectReachableAttackTarget(s32);
s32 bAiValidateActionTarget(s32);
void bActorRunAdjacentActionExchange(UnkTask *);

/* NON_MATCHING: bEnemyActorDispatchSelectedCommand - pass 1: Two plan/selection pointer forms retain field-address, register and switch-layout differences; all thirteen switch targets and conditional reselection paths reviewed. */
void bEnemyActorDispatchSelectedCommand(UnkTask *task) {
    s16 selectedActionId;
    s16 actorSlot;
    s16 traitFlags;
    u32 commandKind;
    u8 taskState;
    s16 *fallbackSelection;
    bActorBehaviorStatsView *actorStats;
    bActorBehaviorWork *work;
    s16 *selection;

    taskState = task->unk19[0];
    work = task->unk24;
    actorStats = work->actorData;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {                        /* switch 1; irregular */
    case 0:                                         /* switch 1 */
        if (actorStats->statusFlags & 0x6500) {
            work->flags = (s32) (work->flags | 2);
            return;
        }
        if (bPollActorActionReady((s32) actorSlot, 0x16U) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xA;
            return;
        }
        return;
    case 10:                                        /* switch 1 */
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            task->unk19[0] = 0x14;
            return;
        }
        break;
    case 20:                                        /* switch 1 */
        if (actorStats->statusFlags & 0x800) {
            lbl_80309174[actorSlot].commandKind = 3;
            fallbackSelection = &lbl_80309174[actorSlot].selection;
            *fallbackSelection = 0;
            if (bAiSelectReachableAttackTarget(actorSlot) == 0) {
                *fallbackSelection = 1;
            }
            commandKind = 3;
        } else {
            commandKind = lbl_80309174[actorSlot].commandKind;
        }
        selection = &lbl_80309174[actorSlot].selection;
        selectedActionId = *selection;
        if (((selectedActionId == 0x3B) || (selectedActionId == 0x36)) && ((battleIsSlotActive(4) == 0) || (battleIsSlotActive(5) == 0))) {
            lbl_80309174[actorSlot].commandKind = 3;
            *selection = 0;
            if (bAiSelectReachableAttackTarget(actorSlot) == 0) {
                *selection = 1;
            }
            commandKind = 3;
        }
        if (((s32) lbl_80309174[actorSlot].commandKind == 0xC) && ((s16) *selection == 0x118) && ((battleIsSlotActive(4) == 0) || (battleIsSlotActive(5) == 0) || (battleIsSlotActive(6) == 0))) {
            lbl_80309174[actorSlot].commandKind = 3;
            *selection = 0;
            if (bAiSelectReachableAttackTarget(actorSlot) == 0) {
                *selection = 1;
            }
            commandKind = 3;
        }
        if (((s32) lbl_80309174[actorSlot].commandKind == 0xC) && ((s16) *selection == 0x11B) && ((battleIsSlotActive(4) == 0) || (battleIsSlotActive(5) == 0))) {
            lbl_80309174[actorSlot].commandKind = 1;
            commandKind = 1;
            *selection = 5;
        }
        switch (commandKind) {                          /* switch 2 */
        case 3:                                     /* switch 2 */
            traitFlags = actorStats->traitFlags;
            if (!(traitFlags & 0x20) || !(traitFlags & 0x80)) {
                if (traitFlags & 0x80) {
                    if (((s32) (rand() % 10) > 3) && (actorStats->traitFlags & 0x40)) {
                        *selection = 0;
                        if (bAiSelectReachableAttackTarget(actorSlot) == 0) {
                            *selection = 1;
                            goto reselectAdjacentTarget;
                        }
                        if (bActorRouteHasMovingStartAndMultipleSegments((s32) actorSlot) == 0) {
                            if ((s8) ((bActorBehaviorWork *)lbl_80309700[actorSlot]->unk24)->data.route.length <= 4) {
                                goto dispatch_selection;
                            }
                            goto reselectAdjacentTarget;
                        } else {
                            goto reselectAdjacentTarget;
                        }
                    } else {
                        goto reselectAdjacentTarget;
                    }
                } else {
                    *selection = 0;
                    if (bAiSelectReachableAttackTarget(actorSlot) == 0) {
                        *selection = 1;
                        goto reselectAdjacentTarget;
                    }
                }
            } else {
reselectAdjacentTarget:
                bAiValidateActionTarget(actorSlot);
                if (bIsActorAdjacentToTarget((s32) actorSlot, (s32) (s8) lbl_80309174[actorSlot].target) != 0) {
                    if (actorStats->traitFlags & 0x40) {
                        *selection = 0;
                        if (bAiSelectReachableAttackTarget(actorSlot) == 0) {
                            *selection = 1;
                        }
                    }
                } else {
                    *selection = 1;
                }
            }
dispatch_selection:
            if (*selection == 0) {
                lbl_80309700[actorSlot]->unk0 = bEnemyActorApproachAndAttack;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                bEnemyActorApproachAndAttack(task);
            } else {
                lbl_80309700[actorSlot]->unk0 = bEnemyActorAttackWithoutApproach;
                lbl_80309700[actorSlot]->unk19[0] = 0;
            }
            break;
        case 4:                                     /* switch 2 */
            lbl_80309700[actorSlot]->unk0 = bEnemyActorGuard;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            break;
        case 6:                                     /* switch 2 */
            lbl_80309700[actorSlot]->unk0 = bEnemyActorRunEscape;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            break;
        case 1:                                     /* switch 2 */
        case 12:                                    /* switch 2 */
            bAiValidateActionTarget(actorSlot);
            lbl_80309700[actorSlot]->unk0 = bEnemyActorExecuteSkill;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            break;
        }
        work->flags = (s32) (work->flags | 1);
        break;
    }
}

void bActorRestoreActiveSlot(UnkTask *task) {
    u8 taskState;
    bActorBehaviorWork *work;
    s16 actorSlot;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
        work->data.action.behaviorState = 3;
        lbl_80309730[actorSlot].hitResult = 1;
        if (!(lbl_80309DE4[actorSlot]->statusFlags & 0x2100)) {
            bChangeActorActionState(actorSlot, 0x13);
            lbl_80347374 |= 1 << actorSlot;
            lbl_80309730[actorSlot].ready = 1;
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (((s32) lbl_8034733C != 4) && (bIsPresentationWorkIdle() == 1)) {
            lbl_80309DCC[actorSlot] = work->actorId;
            work->flags = (s32) (work->flags & 0xFFFFFFDF);
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xA;
        }
        break;
    case 10:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            bTryResetActorActionTask(task);
        }
        break;
    }
}

void bActorIdleTrackNearestOpponent(UnkTask *task) {
    u8 taskState;
    bActorBehaviorWork *work;
    s16 actorSlot;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            work->data.action.savedIdleState = lbl_80309730[actorSlot].actionState;
            bSetActorIdleState(actorSlot, work->data.action.savedIdleState);
            work->data.action.behaviorState = 0;
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            work->data.action.behaviorState = 1;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        lbl_80309730[actorSlot].target = bFindNearestActor((s32) actorSlot, (actorSlot < 4) + 1);
        bTryResetActorActionTask(task);
        break;
    case 20:
        if (bPollActorActionReady((s32) actorSlot, 0x12U) != 0) {
            bSetActorIdleState(actorSlot, work->data.action.savedIdleState);
            task->unk19[0] = 1;
        }
        break;
    }
}

void bActorWaitInTargetingIdleState(UnkTask *task) {
    u8 taskState;
    bActorBehaviorWork *work;
    s16 actorSlot;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
        bSetActorIdleState(actorSlot, 2);
        work->data.action.savedIdleState = lbl_80309730[actorSlot].actionState;
        work->data.action.behaviorState = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        if (bPollActorActionReady((s32) actorSlot, 2U) != 0) {
            work->data.action.behaviorState = 1;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        bTryResetActorActionTask(task);
        break;
    case 20:
        if (bPollActorActionReady((s32) actorSlot, 0x12U) != 0) {
            bSetActorIdleState(actorSlot, work->data.action.savedIdleState);
            task->unk19[0] = 1;
        }
        break;
    }
}

#define CLEAR_CANDIDATE(i) \
    lbl_80302CB8[i].gridDistance = 0x7F; \
    lbl_80302CB8[i].actorSlot = -1

/* NON_MATCHING: bActorSelectAndApproachOpponent - pass 1: Structured scans and widened candidate locals retain initialization scheduling and saved-register differences after two attempts; first-entry sentinel calls and both retry scans reviewed. */
void bActorSelectAndApproachOpponent(UnkTask *task) {
    bActorBehaviorDistanceCandidate *fallbackCandidate;
    bActorBehaviorDistanceCandidate *preferredCandidate;
    bActorBehaviorWork *work;
    s16 actorSlot;
    s32 preferredOpponent;
    s32 fallbackOpponent;
    u8 taskState;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {
    case 0:
        fallbackCandidate = lbl_80302CB8;
        CLEAR_CANDIDATE(0);
        CLEAR_CANDIDATE(1);
        CLEAR_CANDIDATE(2);
        CLEAR_CANDIDATE(3);
        CLEAR_CANDIDATE(4);
        CLEAR_CANDIDATE(5);
        CLEAR_CANDIDATE(6);
        CLEAR_CANDIDATE(7);
        CLEAR_CANDIDATE(8);
        CLEAR_CANDIDATE(9);
        CLEAR_CANDIDATE(10);
        CLEAR_CANDIDATE(11);
        bBuildActorDistanceSortedList(actorSlot, fallbackCandidate, (actorSlot < 4) + 1);
        preferredCandidate = fallbackCandidate;
        preferredOpponent = fallbackCandidate->actorSlot;
        /* [V] Both scans process entry zero before testing a sentinel. */
        do {
            if (lbl_80347334 != preferredOpponent && bIsCurrentActionTarget(preferredOpponent) == 0 &&
                bEvaluateActorTargetApproach(actorSlot, preferredOpponent) != 0) {
                task->unk19[0] = 1;
                lbl_80309730[actorSlot].target = preferredOpponent;
                return;
            }
            ++preferredCandidate;
            preferredOpponent = preferredCandidate->actorSlot;
        } while (preferredOpponent != -1);
        fallbackOpponent = fallbackCandidate->actorSlot;
        do {
            if (bEvaluateActorTargetApproach(actorSlot, fallbackOpponent) != 0) {
                task->unk19[0] = 1;
                lbl_80309730[actorSlot].target = fallbackOpponent;
                return;
            }
            ++fallbackCandidate;
            fallbackOpponent = fallbackCandidate->actorSlot;
        } while (fallbackOpponent != -1);
        lbl_80309700[actorSlot]->unk0 = bActorIdleTrackNearestOpponent;
        lbl_80309700[actorSlot]->unk19[0] = 0;
        return;
    case 1:
        if (bActorStartTargetApproach(actorSlot, work, task) == 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xA;
        }
        return;
    case 2:
        if (bPollActorActionReady(actorSlot, 4U) != 0) {
            bClearActorGridMoveTrail(work, actorSlot);
            task->unk19[0] = 1;
            if (bTryResetActorActionTask(task) == 0) {
                if (bActorStartTargetApproach(actorSlot, work, task) == 0) {
                    bSetActorIdleState(actorSlot, 0);
                    task->unk19[0] = 0xA;
                }
            } else {
                bSetActorIdleState(actorSlot, 2);
            }
        }
        break;
    case 10:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            bTryResetActorActionTask(task);
        }
        break;
    }
}

#undef CLEAR_CANDIDATE

/* NON_MATCHING: bActorStartTargetApproach - pass 1: Typed point traversal and widened loop count retain address/register and shared-return differences after two attempts; every mode, failure, zero and negative-length path reviewed. */
s32 bActorStartTargetApproach(s16 actorSlot, bActorBehaviorWork *work, UnkTask *task) {
    bActorBehaviorGridPoint position;
    bActorBehaviorGridPoint delta;
    bActorBehaviorGridPoint *output;
    s8 *grid;
    s32 remaining;
    s8 *target;
    s8 mode;

    target = &lbl_80309730[actorSlot].target;
    bEvaluateActorTargetApproach(actorSlot, *target);
    mode = work->data.route.mode;
    switch (mode) {
    case 1:
    case 2:
        if (lbl_80347334 != *target && bIsCurrentActionTarget(*target) == 0) {
            lbl_80309700[actorSlot]->unk0 = bActorRunAdjacentActionExchange;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            bActorRunAdjacentActionExchange(task);
        } else {
            lbl_80309700[actorSlot]->unk0 = bActorWaitInTargetingIdleState;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        return 1;
    case 3:
    case 4:
        remaining = work->data.route.length;
        grid = work->data.route.grid;
        if ((s8) remaining == 0) {
            bTryResetActorActionTask(task);
            return 0;
        }
        output = work->data.route.points;
        position.x = work->position.x;
        position.y = work->position.y;
        delta.x = 0;
        delta.y = 0;
        /* [V] Negative signed-byte lengths skip the loop, then use point zero. */
        for (; (s8) remaining > 0; --remaining, ++output) {
            if (bStepToRouteDistanceNeighbor(&position, remaining, grid, &delta) == 0) {
                bTryResetActorActionTask(task);
                return 0;
            }
            output->x = position.x;
            output->y = position.y;
        }
        if (bCanActorTraverseGridAt(work->data.route.points[0].x,
                         work->data.route.points[0].y, grid, actorSlot) == 0) {
            bTryResetActorActionTask(task);
            return 0;
        }
        bTryReserveActorGridPosition(work, work->data.route.points[0].x,
                     work->data.route.points[0].y, actorSlot);
        bStartActorGridMove(actorSlot);
        task->unk19[0] = 2;
        return 1;
    default:
        bTryResetActorActionTask(task);
        return 0;
    }
}

void bActorWaitInSavedIdleState(UnkTask *task) {
    u8 taskState;
    bActorBehaviorWork *work;
    s16 actorSlot;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
        work->data.action.savedIdleState = lbl_80309730[actorSlot].actionState;
        bSetActorIdleState(actorSlot, work->data.action.savedIdleState);
        work->data.action.behaviorState = 0;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            work->data.action.behaviorState = 1;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        bTryResetActorActionTask(task);
        break;
    case 20:
        if (bPollActorActionReady((s32) actorSlot, 0x12U) != 0) {
            bSetActorIdleState(actorSlot, work->data.action.savedIdleState);
            task->unk19[0] = 1;
        }
        break;
    }
}

void bActorStepAwayFromOpponents(UnkTask *task) {
    u8 taskState;
    u8 destinationX;
    u8 nextDestinationX;
    bActorBehaviorWork *work;
    s16 actorSlot;
    bActorBehaviorWork *initialStepWork;
    bActorBehaviorWork *nextStepWork;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch ((s32) taskState) {                        /* irregular */
    case 0:
        if (bPollActorActionReady((s32) actorSlot, 0x16U) != 0) {
            initialStepWork = task->unk24;
            if (actorSlot < 4) {
                bPlanActorStepAway(initialStepWork, 2);
            } else {
                bPlanActorStepAway(initialStepWork, 1);
            }
            destinationX = initialStepWork->data.route.points[0].x;
            if ((s8) destinationX != 0) {
                bTryReserveActorGridPosition(initialStepWork, destinationX, initialStepWork->data.route.points[0].y, actorSlot);
                bResetActorActionState(actorSlot, 0xF);
                task->unk19[0] = 1;
                break;
            }
            bSetActorIdleState(actorSlot, 0);
            lbl_80309700[actorSlot]->unk0 = bActorIdleTrackNearestOpponent;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    case 1:
        if (bPollActorActionReady((s32) actorSlot, 0xFU) != 0) {
            bClearActorGridMoveTrail(work, actorSlot);
            task->unk19[0] = 0;
            if (bTryResetActorActionTask(task) != 0) {
                bSetActorIdleState(actorSlot, 0);
                break;
            }
            nextStepWork = task->unk24;
            if (actorSlot < 4) {
                bPlanActorStepAway(nextStepWork, 2);
            } else {
                bPlanActorStepAway(nextStepWork, 1);
            }
            nextDestinationX = nextStepWork->data.route.points[0].x;
            if ((s8) nextDestinationX != 0) {
                bTryReserveActorGridPosition(nextStepWork, nextDestinationX, nextStepWork->data.route.points[0].y, actorSlot);
                bResetActorActionState(actorSlot, 0xF);
                task->unk19[0] = 1;
                break;
            }
            bSetActorIdleState(actorSlot, 0);
            lbl_80309700[actorSlot]->unk0 = bActorIdleTrackNearestOpponent;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}
