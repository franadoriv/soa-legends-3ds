#include "game/battle/b_enemy_attack.h"

bEnemyAttackEffectSnapshot bEnemyAttackSavedTargetEffect;

/* NON_MATCHING: bEnemyActorAttackWithoutApproach - pass 2: A three-worker, three-minute permuter run and three manual attempts removed the extra exit branch; target/action register allocation remains different, with every sentinel, fallthrough and cleanup path checked against the assembly. */
void bEnemyActorAttackWithoutApproach(UnkTask *task) {
    s16 actorId;
    s16 savedResultAmount;
    s16 actorSlot;
    s8 gridX;
    s8 gridY;
    u8 taskState;
    s8 targetSlot;
    u8 targetEffect;
    u8 completedTargetEffect;
    s32 slotIndex;
    s32 effectKind;
    bEnemyAttackWorkView *actorWork;
    bEnemyAttackWorkView *targetWork;
    bEnemyAttackStateView *actorState;

    actorWork = task->unk24;
    taskState = task->unk19[0];
    actorSlot = actorWork->actorSlot;
    targetSlot = (s8) lbl_80309174[actorSlot].targetSlot;
    switch (taskState) {
    case 0:
        if (targetSlot == -1) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0x14U;
            return;
        }
        actorId = actorWork->actorId;
        if ((actorId == 0x8A) || (actorId == 0x8B)) {
            task->unk19[0] = 0x64U;
            return;
        }
        task->unk19[0] = 1U;
        return;
    case 0x64:
        if ((s32) actorWork->gridX == 1) {
            if ((s32) actorWork->gridY == 1) {
                gridX = 1;
                gridY = 7;
            } else {
                gridX = 7;
                gridY = 7;
            }
        } else if ((s32) actorWork->gridY == 1) {
            gridX = 1;
            gridY = 1;
        } else {
            gridX = 7;
            gridY = 1;
        }
        bTryReserveActorGridPosition(actorWork, gridX, gridY, actorSlot);
        bStartActorGridMove(actorSlot);
        task->unk19[0] = 0x65U;
        return;
    case 0x65:
        if (bPollActorActionReady(actorSlot, 4U) != 0) {
            bSetActorIdleState(actorSlot, 0);
            bClearActorGridMoveTrail(actorWork, actorSlot);
            task->unk19[0] = 0x66U;
        }
        return;
    case 0x66:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            task->unk19[0] = 1U;
            return;
        }
        break;
    case 1:
        if (bTryDispatchActorAction(actorSlot, targetSlot) != 0) {
            targetEffect = lbl_80309174[targetSlot].inflictedEffect;
            if ((s8) targetEffect != -1) {
                switch ((s8) targetEffect) {
                case 70:
                    effectKind = 0xB;
                    break;
                case 69:
                    effectKind = 9;
                    break;
                case 71:
                    effectKind = 0xC;
                    break;
                case 72:
                    effectKind = 0xE;
                    break;
                case 73:
                    effectKind = 0x1A;
                    break;
                case 4:
                    effectKind = 3;
                    break;
                case 8:
                    effectKind = 7;
                    break;
                default:
                    effectKind = targetEffect;
                    break;
                }
                savedResultAmount = (s16) ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resultAmount;
                bDispatchActionEffect(actorSlot, targetSlot, 0, effectKind);
                ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resultAmount = savedResultAmount;
            }
            task->unk19[0] = 2U;
        /* Fall through to state 2 in the same update. */
        case 2:
            bChangeActorActionState(actorSlot, 7);
            lbl_80309730[actorSlot].targetSlot = targetSlot;
            targetWork = lbl_80309700[targetSlot]->unk24;
            targetWork->actionFlags |= 0x20;
            lbl_80309730[targetSlot].ready = 0;
            ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resolutionState = 4;
            task->unk19[0] = 0xBU;
            return;
        }
        break;
    case 0xB:
        if (bPollActorActionReady(actorSlot, 7U) != 0) {
            lbl_80347348 = 1;
            if ((s8) lbl_80309174[targetSlot].counterattackPending != 0) {
                task->unk19[0] = 0xEU;
                lbl_80309730[actorSlot].ready = 0;
                return;
            }
            task->unk19[0] = 0xFU;
            bSetActorIdleState(actorSlot, 0);
            return;
        }
        break;
    case 0xE:
        if (bPollActorActionReady(actorSlot, 0x12U) != 0) {
            lbl_80309174[targetSlot].counterattackPending = 0;
            lbl_80309730[targetSlot].counterattackPending = 0;
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xFU;
            return;
        }
        break;
    case 0xF:
        if ((bPollActorActionReady(actorSlot, 0x16U) != 0) && (bPollActorActionReady(targetSlot, 0x16U) != 0)) {
            if (lbl_80309DE4[actorSlot]->statusFlags & 0x2100) {
                bChangeActorActionState(actorSlot, 0xE);
                lbl_80309DCC[actorSlot] = -2;
                task->unk19[0] = 0x11U;
            } else {
                bSetActorIdleState(actorSlot, 0);
                task->unk19[0] = 0x10U;
            }
            completedTargetEffect = lbl_80309174[targetSlot].inflictedEffect;
            if ((s8) completedTargetEffect == -1) {
                return;
            }
            switch ((s8) completedTargetEffect) {
            case 70:
                completedTargetEffect = 0xB;
                break;
            default:
                break;
            case 69:
                completedTargetEffect = 9;
                break;
            case 71:
                completedTargetEffect = 0xC;
                break;
            case 72:
                completedTargetEffect = 0xE;
                break;
            case 73:
                completedTargetEffect = 0x1A;
                break;
            case 4:
                completedTargetEffect = 3;
                break;
            case 8:
                completedTargetEffect = 7;
                break;
            }
            bApplyActorCommand(targetSlot, 0, (s16) (s8) completedTargetEffect);
            return;
        }
        break;
    case 0x10:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            actorWork->actionFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        }
        break;
    case 0x11:
        if (bPollActorActionReady(actorSlot, 0xEU) != 0) {
            for (slotIndex = 4, actorState = &lbl_80309730[4];
                 slotIndex < 12; actorState++, slotIndex++) {
                if (actorSlot == (s8) actorState->targetSlot) {
                    actorState->targetSlot = slotIndex;
                }
                if (actorSlot == (s8) actorState->idleTargetSlot) {
                    actorState->idleTargetSlot = slotIndex;
                }
            }
            bClearActorGridFootprint(actorSlot);
            task->unk18 |= 0x40;
            lbl_80309700[actorSlot] = 0;
            lbl_80309DCC[actorSlot] = -2;
            lbl_80347374 &= ~(1 << actorSlot);
            return;
        }
        break;
    case 0x14:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            actorWork->actionFlags |= 2;
        }
        break;
    }
}

/* NON_MATCHING: bEnemyActorApproachAndAttack - pass 2: A three-worker permuter run and three manual attempts simplified route addressing and exit branches; temporary-register allocation and instruction scheduling still differ. Every sentinel, fallthrough, timeout and assertion path was checked against the assembly. */
void bEnemyActorApproachAndAttack(UnkTask *task) {
    s16 actorId;
    s16 savedResultAmount;
    s16 savedResultAmount2;
    s32 actorSlot;
    s16 retryTimer;
    s32 gridX;
    s32 gridY;
    s32 effectKind;
    s32 effectKind2;
    u8 taskState;
    u8 targetEffect;
    u8 pathX;
    u8 pathY;
    u8 nextX;
    u8 nextY;
    s8 targetSlot;
    u8 completedTargetEffect;
    u8 mappedEffectKind;
    s32 slotIndex;
    bEnemyAttackWorkView *actorWork;
    bEnemyAttackWorkView *targetWork;
    bEnemyAttackWorkView *targetWork2;
    bEnemyAttackStateView *actorState;

    actorWork = task->unk24;
    taskState = task->unk19[0];
    actorSlot = actorWork->actorSlot;
    targetSlot = (s8) lbl_80309174[actorSlot].targetSlot;
    switch (taskState) {
    case 0:
        bEnemyAttackSavedTargetEffect.effectKind = -1;
        lbl_80309730[actorSlot].targetSlot = targetSlot;
        if (targetSlot == -1) {
            bSetActorIdleState(actorSlot, 0);
            lbl_80347376 |= 0x2000;
            actorWork->data.action.retryTimer = 0x3C;
            task->unk19[0] = 0x15U;
            return;
        }
        actorId = actorWork->actorId;
        if ((actorId == 0x8A) || (actorId == 0x8B)) {
            task->unk19[0] = 0xC8U;
            return;
        }
        task->unk19[0] = 1U;
        actorWork->data.route.waypointIndex = 0U;
        if ((s8) bBuildActorRouteFromDistanceGrid(actorWork) == 0) {
            task->unk19[0] = 0xAU;
            return;
        }
        /* Fall through after constructing the route. */
    case 1:
        bAdvanceActorPathWaypoint(actorWork);
        pathX = actorWork->data.route.points[(s8) actorWork->data.route.waypointIndex].gridX;
        pathY = actorWork->data.route.points[(s8) actorWork->data.route.waypointIndex].gridY;
        if (bCanActorTraverseGridAt((s32) pathX, (s32) pathY, actorWork->data.route.distanceGrid, actorSlot) == 0) {
            bSetActorIdleState(actorSlot, 0);
            lbl_80347376 |= 0x2000;
            actorWork->data.action.retryTimer = 0x3C;
            task->unk19[0] = 0x15U;
            return;
        }
        bTryReserveActorGridPosition(actorWork, pathX, pathY, actorSlot);
        bStartActorGridMove(actorSlot);
        task->unk19[0] = 2U;
        return;
    case 2:
        if (bPollActorActionReady(actorSlot, 4U) != 0) {
            bClearActorGridMoveTrail(actorWork, actorSlot);
            actorWork->data.route.waypointIndex = (u8) (actorWork->data.route.waypointIndex + 1);
            if ((s8) actorWork->data.route.waypointIndex == (s8) actorWork->data.route.length) {
                if (bTryDispatchActorAction(actorSlot, targetSlot) != 0) {
                    targetEffect = lbl_80309174[targetSlot].inflictedEffect;
                    bEnemyAttackSavedTargetEffect.effectKind = (s32) (s8) targetEffect;
                    if ((s8) targetEffect != -1) {
                        switch ((s8) targetEffect) {
                        case 70:
                            effectKind = 0xB;
                            break;
                        case 69:
                            effectKind = 9;
                            break;
                        case 71:
                            effectKind = 0xC;
                            break;
                        case 72:
                            effectKind = 0xE;
                            break;
                        case 73:
                            effectKind = 0x1A;
                            break;
                        case 4:
                            effectKind = 3;
                            break;
                        case 8:
                            effectKind = 7;
                            break;
                        default:
                            effectKind = (s8) targetEffect;
                            break;
                        }
                        savedResultAmount = (s16) ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resultAmount;
                        bDispatchActionEffect(actorSlot, targetSlot, 0, effectKind);
                        ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resultAmount = savedResultAmount;
                    }
                    if ((s32) lbl_80309174[targetSlot].hitResult == 2) {
                        bChangeActorActionState(actorSlot, 6);
                    } else {
                        bChangeActorActionState(actorSlot, 5);
                    }
                    targetWork = lbl_80309700[targetSlot]->unk24;
                    targetWork->actionFlags |= 0x20;
                    lbl_80309730[targetSlot].ready = 0;
                    ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resolutionState = 4;
                    task->unk19[0] = 0xBU;
                    return;
                }
                task->unk19[0] = 0xAU;
                return;
            }
            bAdvanceActorPathWaypoint(actorWork);
            nextX = actorWork->data.route.points[(s8) actorWork->data.route.waypointIndex].gridX;
            nextY = actorWork->data.route.points[(s8) actorWork->data.route.waypointIndex].gridY;
            if (bCanActorTraverseGridAt((s32) nextX, (s32) nextY, actorWork->data.route.distanceGrid, actorSlot) == 0) {
                bSetActorIdleState(actorSlot, 0);
                lbl_80347376 |= 0x2000;
                actorWork->data.action.retryTimer = 0x3C;
                task->unk19[0] = 0x15U;
                return;
            }
            bTryReserveActorGridPosition(actorWork, nextX, nextY, actorSlot);
            bStartActorGridMove(actorSlot);
            return;
        }
        break;
    case 0xC8:
        if ((s32) actorWork->gridX == 1) {
            if ((s32) actorWork->gridY == 1) {
                gridX = 1;
                gridY = 7;
            } else {
                gridX = 7;
                gridY = gridX;
            }
        } else if ((s32) actorWork->gridY == 1) {
            gridX = 1;
            gridY = gridX;
        } else {
            gridX = 7;
            gridY = 1;
        }
        bTryReserveActorGridPosition(actorWork, gridX, gridY, actorSlot);
        bStartActorGridMove(actorSlot);
        task->unk19[0] = 0xC9U;
        return;
    case 0xC9:
        if (bPollActorActionReady(actorSlot, 4U) != 0) {
            bSetActorIdleState(actorSlot, 0);
            bClearActorGridMoveTrail(actorWork, actorSlot);
            task->unk19[0] = 0xCAU;
            return;
        }
        break;
    case 0xCA:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            task->unk19[0] = 0xAU;
            return;
        }
        break;
    case 0xA:
        if (bTryDispatchActorAction(actorSlot, targetSlot) != 0) {
            effectKind2 = (s8) lbl_80309174[targetSlot].inflictedEffect;
            bEnemyAttackSavedTargetEffect.effectKind = effectKind2;
            if (effectKind2 != -1) {
                switch (effectKind2) {
                case 70:
                    effectKind2 = 0xB;
                    break;
                default:
                    break;
                case 69:
                    effectKind2 = 9;
                    break;
                case 71:
                    effectKind2 = 0xC;
                    break;
                case 72:
                    effectKind2 = 0xE;
                    break;
                case 73:
                    effectKind2 = 0x1A;
                    break;
                case 4:
                    effectKind2 = 3;
                    break;
                case 8:
                    effectKind2 = 7;
                    break;
                }
                savedResultAmount2 = (s16) ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resultAmount;
                bDispatchActionEffect(actorSlot, targetSlot, 0, effectKind2);
                ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resultAmount = savedResultAmount2;
            }
            task->unk19[0] = 0x64U;
        case 0x64:
            if ((s32) lbl_80309174[targetSlot].hitResult == 2) {
                bChangeActorActionState(actorSlot, 6);
            } else {
                bChangeActorActionState(actorSlot, 5);
            }
            lbl_80309730[actorSlot].targetSlot = targetSlot;
            targetWork2 = lbl_80309700[targetSlot]->unk24;
            targetWork2->actionFlags |= 0x20;
            lbl_80309730[targetSlot].ready = 0;
            ((bEnemyAttackWorkView *) lbl_80309700[targetSlot]->unk24)->data.action.resolutionState = 4;
            task->unk19[0] = 0xBU;
            return;
        }
        break;
    case 0xB:
        if (bPollActorActionReady(actorSlot, 5U) != 0) {
            lbl_80347348 = 1;
            if ((s8) lbl_80309174[targetSlot].counterattackPending != 0) {
                task->unk19[0] = 0xEU;
                lbl_80309730[actorSlot].ready = 0;
                return;
            }
            task->unk19[0] = 0xFU;
            bSetActorIdleState(actorSlot, 0);
            return;
        }
        break;
    case 0xE:
        if (bPollActorActionReady(actorSlot, 0x12U) != 0) {
            lbl_80309174[targetSlot].counterattackPending = 0;
            lbl_80309730[targetSlot].counterattackPending = 0;
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xFU;
            return;
        }
        /* An unfinished state-14 poll also checks state 15. */
    case 0xF:
        if ((bPollActorActionReady(actorSlot, 0x16U) != 0) && (bPollActorActionReady(targetSlot, 0x16U) != 0)) {
            if (lbl_80309DE4[actorSlot]->statusFlags & 0x2100) {
                bChangeActorActionState(actorSlot, 0xE);
                lbl_80309DCC[actorSlot] = -2;
                task->unk19[0] = 0x11U;
            } else {
                bSetActorIdleState(actorSlot, 0);
                task->unk19[0] = 0x10U;
            }
            completedTargetEffect = lbl_80309174[targetSlot].inflictedEffect;
            /* [V] 800887A4 is a non-returning assertion loop. */
            if (bEnemyAttackSavedTargetEffect.effectKind != (s8) completedTargetEffect) {
                for (;;) {
                }
            }
            if ((s8) completedTargetEffect == -1) {
                return;
            }
            switch ((s8) completedTargetEffect) {
            case 70:
                mappedEffectKind = 0xB;
                break;
            case 69:
                mappedEffectKind = 9;
                break;
            case 71:
                mappedEffectKind = 0xC;
                break;
            case 72:
                mappedEffectKind = 0xE;
                break;
            case 73:
                mappedEffectKind = 0x1A;
                break;
            case 4:
                mappedEffectKind = 3;
                break;
            case 8:
                mappedEffectKind = 7;
                break;
            default:
                mappedEffectKind = completedTargetEffect;
                break;
            }
            /* [V] The second assertion at 8008883C uses the saved action. */
            if (bEnemyAttackSavedTargetEffect.effectKind == -1) {
                for (;;) {
                }
            }
            bApplyActorCommand(targetSlot, 0, (s16) (s8) mappedEffectKind);
            return;
        }
        break;
    case 0x10:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            actorWork->actionFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        }
        break;
    case 0x11:
        if (bPollActorActionReady(actorSlot, 0xEU) != 0) {
            for (slotIndex = 4, actorState = &lbl_80309730[4];
                 slotIndex < 12; actorState++, slotIndex++) {
                if (actorSlot == (s8) actorState->targetSlot) {
                    actorState->targetSlot = slotIndex;
                }
                if (actorSlot == (s8) actorState->idleTargetSlot) {
                    actorState->idleTargetSlot = slotIndex;
                }
            }
            bClearActorGridFootprint(actorSlot);
            task->unk18 |= 0x40;
            lbl_80309700[actorSlot] = 0;
            lbl_80309DCC[actorSlot] = -2;
            lbl_80347374 &= ~(1 << actorSlot);
            return;
        }
        break;
    case 0x14:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            actorWork->actionFlags |= 2;
            return;
        }
        break;
    case 0x15:
        if (bPollActorActionReady(actorSlot, 0U) != 0) {
            task->unk19[0] = 0x16U;
            return;
        }
        break;
    case 0x16:
        retryTimer = actorWork->data.action.retryTimer;
        actorWork->data.action.retryTimer = (s16) (retryTimer - 1);
        if (retryTimer <= 0) {
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            actorWork->actionFlags |= 2;
            lbl_80347376 &= 0xFFFFDFFF;
        }
        break;
    }
}
