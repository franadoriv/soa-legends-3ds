#include "game/battle/b_actor_reaction_tasks.h"

/* MWCC emits these private .sbss words in reverse declaration order. */
static s32 bActorReactionWaitForPresentation;
static s32 bActorReactionSourceActionState;

/* NON_MATCHING: bActorEnterIdleWait - pass 1: two source shapes tried; temporary registers and scheduling of the secondary-target store differ; both states reviewed. */
void bActorEnterIdleWait(UnkTask *task) {
    s16 actorSlot;
    u8 taskState;
    bActorReactionWork *work;
    bActorReactionTraitsView *actorTraits;

    taskState = task->unk19[0];
    work = task->unk24;
    actorTraits = work->actorTraits;
    actorSlot = work->actorSlot;
    switch (taskState) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            if (!(actorTraits->traitFlags & 0x400)) {
                bSetActorIdleState(actorSlot, 0);
                task->unk19[0] = 1;
            } else {
                work->savedIdleState = 2;
                lbl_80309730[actorSlot].idleTargetSlot = bFindNearestActor(actorSlot, (actorSlot < 4) + 1);
                task->unk19[0] = 1;
            }
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            lbl_80309700[actorSlot]->unk0 = bActorWaitInSavedIdleState;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

void bActorAwaitResultAndRestoreIdle(UnkTask *task) {
    bActorReactionWork *work;
    s16 actorSlot;
    u8 taskState;

    taskState = task->unk19[0];
    work = task->unk24;
    actorSlot = work->actorSlot;
    switch (taskState) {
    case 0:
        if ((s32)work->resolutionState == 4) {
            task->unk19[0] = 1;
        }
        if ((s32)work->resolutionState == 5) {
            task->unk19[0] = 1;
        }
        lbl_80309730[actorSlot].ready = 1;
        break;
    case 1:
        if (lbl_8034733C != 4 && bIsPresentationWorkIdle() == 1) {
            work->flags &= ~0x20;
            bSetActorIdleState(actorSlot, work->savedIdleState);
            task->unk19[0] = 10;
        }
        break;
    case 10:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            bTryResetActorActionTask(task);
        }
        break;
    }
}

void bActorPrepareIdleResultWait(UnkTask *task) {
    s16 actorSlot;
    u8 taskState;
    bActorReactionTraitsView *actorTraits;
    bActorReactionWork *work;

    taskState = task->unk19[0];
    work = task->unk24;
    actorTraits = work->actorTraits;
    actorSlot = work->actorSlot;
    switch (taskState) {
    case 0:
        work->resolutionState = 0;
        task->unk19[0] = 1;
        /* fallthrough */
    case 1:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            if (!(actorTraits->traitFlags & 0x400)) {
                bSetActorIdleState(actorSlot, 0);
                task->unk19[0] = 2;
            } else {
                bSetActorIdleState(actorSlot, 2);
                task->unk19[0] = 10;
                lbl_80309730[actorSlot].idleTargetSlot = bFindNearestActor(actorSlot, (actorSlot < 4) + 1);
            }
        }
        break;
    case 2:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            work->savedIdleState = 0;
            lbl_80309700[actorSlot]->unk0 = bActorAwaitResultAndRestoreIdle;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            work->resolutionState = 3;
            bUpdateLowHpFlag(actorSlot);
        }
        break;
    case 10:
        if (bPollActorActionReady(actorSlot, 2) != 0) {
            work->savedIdleState = 2;
            lbl_80309730[actorSlot].idleTargetSlot = bFindNearestActor(actorSlot, (actorSlot < 4) + 1);
            work->resolutionState = 3;
            lbl_80309700[actorSlot]->unk0 = bActorAwaitResultAndRestoreIdle;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            bUpdateLowHpFlag(actorSlot);
        }
        break;
    }
}

/* NON_MATCHING: bActorFinishTargetReaction - pass 1: two source shapes tried; effectKind-switch branching, copy scheduling and generated table relocations differ; all states and table targets reviewed. */
void bActorFinishTargetReaction(UnkTask *task) {
    bActorReactionWork *work;
    s16 actorSlot;
    s8 effectKind;
    u8 taskState;
    u8 targetMode;
    s32 otherActorSlot;
    bActorReactionStatsView *actorStats;
    bActorReactionWork *registeredWork;
    bActorReactionPlanView *reactionPlan;
    bActorReactionStatusRecordView *actorState;

    work = task->unk24;
    taskState = task->unk19[0];
    actorSlot = work->actorSlot;
    actorStats = lbl_80309DE4[actorSlot];
    switch (taskState) {
    case 0:
        work->savedIdleState = lbl_80309730[actorSlot].actionState;
        work->resolutionState = 3;
        task->unk19[0] = 2;
        return;
    case 2:
        taskState = work->resolutionState;
        if ((s8)taskState == 4 || (s8)taskState == 5) {
            task->unk19[0] = 3;
            bActorReactionSourceActionState = lbl_80309730[lbl_80347334].actionState;
            switch (bActorReactionSourceActionState) {
            case 5:
            case 6:
            case 7:
                bActorReactionWaitForPresentation = 0;
                return;
            case 11:
                effectKind = bGetCurrentActorSelectedActionEffect();
                switch (effectKind) {
                case 5:
                case 6:
                case 44:
                    bActorReactionWaitForPresentation = 0;
                    return;
                default:
                    bActorReactionWaitForPresentation = 1;
                    return;
                }
            case 12:
                effectKind = bGetCurrentActorSelectedActionEffect();
                switch (effectKind) {
                case 5:
                case 6:
                    bActorReactionWaitForPresentation = 0;
                    return;
                default:
                    bActorReactionWaitForPresentation = 1;
                    return;
                }
            case 13:
            case 14:
            case 15:
            case 16:
            case 17:
            case 18:
            case 19:
            case 20:
            case 21:
                bActorReactionWaitForPresentation = 1;
                return;
            default:
                bActorReactionWaitForPresentation = 1;
                return;
            }
        }
        break;
    case 3:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            if ((s32)work->resolutionState == 5) {
                registeredWork = lbl_80309700[actorSlot]->unk24;
                registeredWork->flags &= ~0x20;
            } else {
                bSetActorIdleState(actorSlot, work->savedIdleState);
            }
            if (bActorReactionWaitForPresentation == 0 || bIsPresentationWorkIdle() == 1) {
                reactionPlan = &lbl_80309174[actorSlot];
                reactionPlan->counterattackPending = 0;
                reactionPlan->responseTargetSlot = actorSlot;
                actorState = &lbl_80309730[actorSlot];
                actorState->counterattackPending = reactionPlan->counterattackPending;
                actorState->responseTargetSlot = reactionPlan->responseTargetSlot;
                actorState->responseMode = reactionPlan->responseMode;
                if (lbl_80309DE4[actorSlot]->statusFlags & 0x2100) {
                    bChangeActorActionState(actorSlot, 14);
                    task->unk19[0] = 4;
                    switch (work->actorId) {
                    case 0x80:
                    case 0x81:
                    case 0x82:
                    case 0x86:
                    case 0x88:
                    case 0x89:
                    case 0x8A:
                    case 0x8B:
                    case 0x8E:
                    case 0x90:
                    case 0x94:
                    case 0x9A:
                        if ((lbl_80309700[4] == 0 || lbl_80309700[5] == 0) && lbl_8034736C != 0) {
                            lbl_8034736C->unk19[0] = 0xFF;
                            return;
                        }
                        break;
                    }
                } else {
                    task->unk19[0] = 10;
                    return;
                }
            }
        } else if (bActionEffectUsesDamageFeedback(bGetCurrentActorSelectedActionEffect()) == 0 || (s32)work->resolutionState == 5) {
            if (bTryMarkActorReady(actorSlot) != 0) {
                work->flags &= ~0x20;
                return;
            }
        } else {
            targetMode = battleGetActionTargetMode(lbl_80347334);
            if (((s32)targetMode >= 200 || actorSlot != lbl_80309730[lbl_80347334].targetSlot ||
                 (lbl_80309DE4[actorSlot]->statusFlags & 8)) &&
                (s32)targetMode > 6 && bTryMarkActorReady(actorSlot) != 0) {
                bSetActorIdleState(actorSlot, work->savedIdleState);
                reactionPlan = &lbl_80309174[actorSlot];
                reactionPlan->counterattackPending = 0;
                actorState = &lbl_80309730[actorSlot];
                reactionPlan->responseTargetSlot = actorSlot;
                actorState->ready = 1;
                actorState->counterattackPending = reactionPlan->counterattackPending;
                actorState->responseTargetSlot = reactionPlan->responseTargetSlot;
                actorState->responseMode = reactionPlan->responseMode;
                if (lbl_80309DE4[actorSlot]->statusFlags & 0x2100) {
                    bChangeActorActionState(actorSlot, 14);
                    task->unk19[0] = 4;
                    switch (work->actorId) {
                    case 0x80:
                    case 0x81:
                    case 0x82:
                    case 0x86:
                    case 0x88:
                    case 0x89:
                    case 0x8A:
                    case 0x8B:
                    case 0x8E:
                    case 0x90:
                    case 0x94:
                    case 0x9A:
                        if ((lbl_80309700[4] == 0 || lbl_80309700[5] == 0) && lbl_8034736C != 0) {
                            lbl_8034736C->unk19[0] = 0xFF;
                            return;
                        }
                        break;
                    }
                } else {
                    task->unk19[0] = 10;
                    return;
                }
            }
        }
        break;
    case 4:
        if (bPollActorActionReady(actorSlot, 14) != 0) {
            actorStats->statusFlags &= 8;
            actorStats->statusFlags |= 0x100;
            actorState = &lbl_80309730[4];
            for (otherActorSlot = 4; otherActorSlot < 12; actorState++, otherActorSlot++) {
                if (actorSlot == actorState->targetSlot) {
                    actorState->targetSlot = otherActorSlot;
                }
                if (actorSlot == actorState->idleTargetSlot) {
                    actorState->idleTargetSlot = otherActorSlot;
                }
            }
            if (actorSlot >= 4) {
                bClearActorGridFootprint(actorSlot);
                task->unk18 |= 0x40;
                lbl_80309700[actorSlot] = 0;
            } else {
                lbl_80309700[actorSlot]->unk0 = bActorRestoreActiveSlot;
                lbl_80309700[actorSlot]->unk19[0] = 0;
            }
            lbl_80309DCC[actorSlot] = -2;
            lbl_80347374 &= ~(1U << actorSlot);
            return;
        }
        break;
    case 10:
        if (bIsPresentationWorkIdle() == 1 && bPollActorActionReady(actorSlot, 0) != 0) {
            bTryResetActorActionTask(task);
        }
        break;
    }
}
