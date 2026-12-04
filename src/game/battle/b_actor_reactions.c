#include "game/battle/b_actor_reactions.h"

extern bActorReactionDistanceCandidate lbl_80302CB8[12];
extern bActorReactionPlanView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bActorReactionStatusView lbl_80309730[12];
extern bActorReactionStatsView *lbl_80309DE4[12];
extern s8 lbl_80347334;

UnkTask *bActorGetTaskByIdOrDefault(s8);
s32 battleGetActionTargetMode(s32);
/* [V] 8007EB9C forwards r3/r4 to 80083558 and returns its r3. */
s32 bActorIsAdjacentToTarget(s32, s32);
s32 bPollActorActionReady(s32, u32);
s32 bTryResetActorActionTask(UnkTask *);
s32 bIsCurrentActionTarget(s32);
void bStartActorGridMove(s16);
void bChangeActorActionState(s16, s32);
void bSetActorIdleState(s16, s32);
void bClearActorGridMoveTrail(bActorReactionWork *, s16);
s32 bTryReserveActorGridPosition(bActorReactionWork *, s8, s8, s16);
void bBuildActorDistanceSortedList(s16, bActorReactionDistanceCandidate *, s32);
void bActorWaitInSavedIdleState(UnkTask *);
void bActorEnterIdleWait(UnkTask *);
void bActorAwaitResultAndRestoreIdle(UnkTask *);
void bActorFinishTargetReaction(UnkTask *);
u32 shipCrewCountActiveByType(void);

void bActorPrepareCurrentActionReaction(UnkTask *task)
{
    s16 actorSlot;
    s32 currentActorSlot;
    u8 taskState;
    bActorReactionWork *work;
    bActorReactionStatsView *actorStats;

    taskState = task->unk19[0];
    work = task->unk24;
    actorStats = work->actorStats;
    actorSlot = work->actorSlot;
    currentActorSlot = lbl_80347334;
    switch (taskState) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0x16) == 0) {
            break;
        }
        if (actorStats->traitFlags & 0x400) {
            lbl_80309730[actorSlot].targetSlot = currentActorSlot;
            bSetActorIdleState(actorSlot, 2);
        } else {
            bSetActorIdleState(actorSlot, 0);
        }
        work->behaviorState = 0;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            lbl_80309700[actorSlot]->unk0 = bActorFinishTargetReaction;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

void bActorMoveToNextGridCorner(UnkTask *task)
{
    s16 actorSlot;
    s32 destinationX;
    s32 destinationY;
    u8 taskState;
    bActorReactionWork *work;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch (taskState) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            task->unk19[0] = 1;
            if ((s32)work->gridX == 1) {
                if ((s32)work->gridY == 1) {
                    destinationX = 1;
                    destinationY = 7;
                } else {
                    destinationX = 7;
                    destinationY = 7;
                }
            } else if ((s32)work->gridY == 1) {
                destinationX = 1;
                destinationY = 1;
            } else {
                destinationX = 7;
                destinationY = 1;
            }
            bTryReserveActorGridPosition(work, (s8)destinationX, (s8)destinationY, actorSlot);
            bStartActorGridMove(actorSlot);
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 4) != 0) {
            bSetActorIdleState(actorSlot, 0);
            bClearActorGridMoveTrail(work, actorSlot);
            bTryResetActorActionTask(task);
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 2;
        }
        break;
    case 2:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            bTryResetActorActionTask(task);
            task->unk19[0] = 2;
        }
        break;
    }
}

void bActorResumeNeutralIdle(UnkTask *task)
{
    s16 actorSlot;
    u8 taskState;

    taskState = task->unk19[0];
    actorSlot = ((bActorReactionWork *)task->unk24)->actorSlot;
    switch (taskState) {
    case 0:
        bSetActorIdleState(actorSlot, 0);
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            lbl_80309700[actorSlot]->unk0 = bActorWaitInSavedIdleState;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: bActorRunAdjacentActionExchange - pass 2: Six counter-load/register rows remain after a three-minute permuter run and three manual attempts; all states and signed counter comparisons reviewed against assembly. */
void bActorRunAdjacentActionExchange(UnkTask *task)
{
    bActorReactionWork *work;
    u8 taskState;
    u32 partnerBehaviorState;
    u8 partnerDelay;
    u8 exchangeDelay;
    bActorReactionWork *partnerWork;
    s32 actorSlot;
    s32 partnerSlot;

    work = task->unk24;
    taskState = task->unk19[0];
    actorSlot = work->actorSlot;
    partnerSlot = lbl_80309730[actorSlot].secondaryTargetSlot;
    partnerWork = lbl_80309700[partnerSlot]->unk24;
    switch (taskState) {
    case 0:
        bSetActorIdleState(actorSlot, 2);
        work->action = lbl_80309730[actorSlot].action;
        work->behaviorState = 0;
        task->unk19[0] = 1;
        work->exchangeDelay = 0;
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 2) != 0) {
            if (bActorIsAdjacentToTarget(actorSlot, partnerSlot) != 0) {
                work->behaviorState = 2;
                task->unk19[0] = 2;
            } else {
                bTryResetActorActionTask(task);
            }
        }
        break;
    case 2:
        if ((s32)work->behaviorState == 2) {
            partnerBehaviorState = partnerWork->behaviorState;
            if ((s8)partnerBehaviorState == 1) {
                work->exchangeDelay = 8;
                work->behaviorState |= 0x20;
                partnerWork->behaviorState |= 0x10;
                bChangeActorActionState(actorSlot, 0x11);
                lbl_80309730[actorSlot].targetSlot = partnerSlot;
                lbl_80309730[partnerSlot].ready = 0;
                partnerWork->behaviorFlags |= 0x20;
                lbl_80309700[partnerSlot]->unk19[0] = 0x14;
                task->unk19[0] = 3;
                break;
            }
            if ((s8)partnerBehaviorState == 2) {
                partnerDelay = partnerWork->exchangeDelay;
                exchangeDelay = work->exchangeDelay;
                if ((s8)partnerDelay >= (s8)exchangeDelay) {
                    if ((s8)exchangeDelay <= 0) {
                        work->exchangeDelay = 8;
                        work->behaviorState |= 0x20;
                        partnerWork->behaviorState |= 0x10;
                        bChangeActorActionState(actorSlot, 0x11);
                        lbl_80309730[actorSlot].targetSlot = partnerSlot;
                        lbl_80309730[partnerSlot].ready = 0;
                        partnerWork->behaviorFlags |= 0x20;
                        task->unk19[0] = 3;
                        lbl_80309700[partnerSlot]->unk19[0] = 0x14;
                        break;
                    }
                    work->exchangeDelay = exchangeDelay - 1;
                }
            }
        }
        bTryResetActorActionTask(task);
        break;
    case 3:
        if (bPollActorActionReady(actorSlot, 0x11) != 0) {
            task->unk19[0] = 1;
            bTryResetActorActionTask(task);
            bSetActorIdleState(actorSlot, 2);
        }
        break;
    case 20:
        if (bPollActorActionReady(actorSlot, 0x12) != 0) {
            task->unk19[0] = 1;
            bSetActorIdleState(actorSlot, 2);
            work->exchangeDelay = 0;
            bTryResetActorActionTask(task);
        }
        break;
    }
}

/* NON_MATCHING: bActorSelectAdjacentInteractionTarget - pass 2: Candidate/base registers and setup scheduling remain different after a three-minute permuter run and three manual attempts; twelve-entry traversal and callback paths reviewed against assembly. */
void bActorSelectAdjacentInteractionTarget(UnkTask *task)
{
    bActorReactionDistanceCandidate *candidateEntry;
    s16 actorSlot;
    s32 reaction;
    bActorReactionWork *work;
    s32 candidateIndex;
    u8 taskState;
    s32 candidateSlot;
    bActorReactionStatsView *actorStats;

    taskState = task->unk19[0];
    work = task->unk24;
    actorStats = work->actorStats;
    actorSlot = work->actorSlot;
    switch (taskState) {
    case 0:
        if (!(actorStats->traitFlags & 0x40)) {
            lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            break;
        }
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        work->behaviorState = 0;
        candidateEntry = lbl_80302CB8;
        task->unk19[0] = 2;
        for (candidateIndex = 0; candidateIndex < 12; candidateIndex++) {
            candidateEntry[candidateIndex].gridDistance = 0x7F;
            candidateEntry[candidateIndex].actorSlot = -1;
        }
        bBuildActorDistanceSortedList(actorSlot, candidateEntry, 3);
        for (candidateIndex = 0; candidateIndex <= 11; candidateIndex++, candidateEntry++) {
            if (candidateEntry->gridDistance != 1) {
                break;
            }
            candidateSlot = candidateEntry->actorSlot;
            if (lbl_80347334 != candidateSlot && bIsCurrentActionTarget(candidateSlot) == 0) {
                lbl_80309730[actorSlot].secondaryTargetSlot = candidateSlot;
                return;
            }
        }
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            if (actorStats->traitFlags & 0x400) {
                bSetActorIdleState(actorSlot, 2);
            } else {
                bSetActorIdleState(actorSlot, 0);
            }
        }
        break;
    case 2:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            reaction = bClassifyActorCurrentActionReaction(actorSlot);
            if (reaction == 1) {
                lbl_80309700[actorSlot]->unk0 = bActorFinishTargetReaction;
                lbl_80309700[actorSlot]->unk19[0] = 0;
            } else if (reaction == 2) {
                work->behaviorState = 3;
                lbl_80309700[actorSlot]->unk0 = bActorAwaitResultAndRestoreIdle;
                lbl_80309700[actorSlot]->unk19[0] = 0;
            } else if (actorSlot <= 3 && work->actorId == 2) {
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
            } else {
                lbl_80309700[actorSlot]->unk0 = bActorRunAdjacentActionExchange;
                lbl_80309700[actorSlot]->unk19[0] = 0;
            }
        }
        break;
    }
}

s32 bClassifyActorCurrentActionReaction(s16 actorSlot)
{
    s16 currentActorId;
    s16 actorId;
    s32 commandKind;
    s32 currentActorStatusFlags;
    s32 reaction;
    u32 crewCounts;
    u8 targetSlot;
    u8 targetMode;

    reaction = 0;
    commandKind = lbl_80309174[lbl_80347334].commandKind;
    currentActorId = ((bActorReactionWork *)lbl_80309700[lbl_80347334]->unk24)->actorId;
    if (currentActorId == 0x8A || currentActorId == 0x8B) {
        actorId = ((bActorReactionWork *)lbl_80309700[actorSlot]->unk24)->actorId;
        if (actorId == 0x8A || actorId == 0x8B) {
            switch (commandKind) {
            case 3:
                return 4;
            case 12:
                if (lbl_80309174[lbl_80347334].actionId == 0x37) {
                    return 4;
                }
                break;
            }
        }
    }
    targetSlot = lbl_80309174[lbl_80347334].targetSlot;
    targetMode = battleGetActionTargetMode(lbl_80347334);
    switch (commandKind) {
    case 0:
    default:
        break;
    case 1:
    case 2:
    case 3:
    case 5:
    case 8:
    case 11:
    case 12:
        switch (targetMode) {
        case 0:
        case 5:
            break;
        case 1:
        case 3:
            if (actorSlot == (s8)targetSlot) {
                reaction = 1;
            }
            break;
        case 2:
            if (actorSlot < 4) {
                reaction = 1;
            }
            break;
        case 4:
            if (lbl_80309174[actorSlot].commandKind == 11 && commandKind == 8) {
                return 3;
            }
            if (actorSlot >= 4) {
                reaction = 1;
            }
            break;
        case 6:
            if (commandKind == 8) {
                crewCounts = shipCrewCountActiveByType();
                if (actorSlot >= 4) {
                    if ((u8)crewCounts != 0) {
                        reaction = 1;
                    }
                } else if (crewCounts & 0xFF00) {
                    reaction = 2;
                }
                return reaction;
            }
            reaction = 1;
            break;
        default:
            if ((s32)targetMode >= 0x20 && (s32)targetMode < 0x60) {
                if (actorSlot >= 4) {
                    reaction = 1;
                }
            } else if ((s32)targetMode >= 0x60) {
                if (actorSlot < 4) {
                    reaction = 1;
                }
            } else {
                reaction = 1;
            }
            break;
        }
        break;
    }
    if (reaction != 0) {
        currentActorStatusFlags = lbl_80309DE4[lbl_80347334]->statusFlags;
        if (!(currentActorStatusFlags & 0x800)) {
            if (actorSlot < 4) {
                if (lbl_80347334 < 4 && !(currentActorStatusFlags & 0x400000)) {
                    reaction = 2;
                }
            } else if (actorSlot >= 4 && lbl_80347334 >= 4) {
                reaction = 2;
            }
        }
    } else if (commandKind == 1 &&
               ((bActorReactionWork *)bActorGetTaskByIdOrDefault((s8)actorSlot)->unk24)->action->actionKind == 0x39) {
        reaction = 5;
    }
    return reaction;
}
