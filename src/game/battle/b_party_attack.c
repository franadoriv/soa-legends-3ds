#include "game/battle/b_party_attack.h"

/* NON_MATCHING: bPartyActorAttackInPlace - pass 1: signed-target lifetime, scheduling and register allocation differ after two source-shape attempts; all assembly paths reviewed. */
void bPartyActorAttackInPlace(UnkTask *task) {
    s16 savedTargetDamage;
    s16 actorSlot;
    s32 targetIndex;
    u8 taskState;
    s8 targetSlot;
    u8 inflictedEffect;
    u8 appliedEffect;
    s32 enemySlot;
    u8 dispatchEffect;
    bPartyAttackWorkView *actorWork;
    bPartyAttackWorkView *targetWork;
    bPartyAttackWorkView *targetFlagWork;
    bPartyAttackStateView *enemyState;

    actorWork = task->unk24;
    taskState = task->unk19[0];
    actorSlot = actorWork->actorSlot;
    targetSlot = lbl_80309174[actorSlot].targetSlot;
    switch ((s32) taskState) {
    case 0x0:
        if ((s8) targetSlot == -1) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0x14U;
            return;
        }
        task->unk19[0] = 1U;
        return;
    case 0x1:
        if (bTryDispatchActorAction((s32) actorSlot, (s32) (s8) targetSlot) == 0) {
            break;
        }
        inflictedEffect = lbl_80309174[(s8) targetSlot].inflictedEffect;
        if ((s8) inflictedEffect != -1) {
            switch ((s8) inflictedEffect) {
            case 70:
                dispatchEffect = 0xB;
                break;
            case 69:
                dispatchEffect = 9;
                break;
            case 71:
                dispatchEffect = 0xC;
                break;
            case 72:
                dispatchEffect = 0xE;
                break;
            case 73:
                dispatchEffect = 0x1A;
                break;
            case 4:
                dispatchEffect = 3;
                break;
            case 8:
                dispatchEffect = 7;
                break;
            default:
                dispatchEffect = inflictedEffect;
                break;
            }
            targetWork = lbl_80309700[(s8) targetSlot]->unk24;
            savedTargetDamage = (s16) targetWork->pendingDamage;
            bDispatchActionEffect(actorSlot, (s8) targetSlot, 0, dispatchEffect);
            ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->pendingDamage = (s32) savedTargetDamage;
        }
        task->unk19[0] = 0x64U;
        /* [V] Continue immediately at 80085EA0, also entered as state 100. */
    case 0x64:
        bChangeActorActionState(actorSlot, 7);
        lbl_80309730[actorSlot].targetSlot = (s8) targetSlot;
        targetFlagWork = lbl_80309700[(s8) targetSlot]->unk24;
        targetFlagWork->commandFlags = (s32) (targetFlagWork->commandFlags | 0x20);
        ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->actionPhase = 4;
        lbl_80309730[(s8) targetSlot].ready = 0;
        task->unk19[0] = 0xBU;
        return;
    case 0xB:
        if (bPollActorActionReady((s32) actorSlot, 7U) != 0) {
            targetIndex = (s8) targetSlot;
            lbl_80347348 = 1;
            appliedEffect = lbl_80309174[targetIndex].inflictedEffect;
            if ((s8) appliedEffect != -1) {
                switch ((s8) appliedEffect) {
                case 70:
                    appliedEffect = 0xB;
                    break;
                case 69:
                    appliedEffect = 9;
                    break;
                case 71:
                    appliedEffect = 0xC;
                    break;
                case 72:
                    appliedEffect = 0xE;
                    break;
                case 73:
                    appliedEffect = 0x1A;
                    break;
                case 4:
                    appliedEffect = 3;
                    break;
                case 8:
                    appliedEffect = 7;
                    break;
                default:
                    break;
                }
                bApplyActorCommand((s16) (s8) targetSlot, 0, (s16) (s8) appliedEffect);
            }
            if ((s8) lbl_80309174[targetIndex].counterattackPending != 0) {
                ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->actionPhase = 4;
                lbl_80309730[actorSlot].ready = 0;
                task->unk19[0] = 0xEU;
                return;
            }
            task->unk19[0] = 0xFU;
            bSetActorIdleState(actorSlot, 0);
            return;
        }
        break;
    case 0xE:
        if (bPollActorActionReady((s32) actorSlot, 0x12U) != 0) {
            lbl_80309174[(s8) targetSlot].counterattackPending = 0;
            lbl_80309730[(s8) targetSlot].counterattackPending = 0;
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xFU;
            return;
        }
        break;
    case 0xF:
        if ((bPollActorActionReady((s32) actorSlot, 0x16U) != 0) && (bPollActorActionReady((s32) (s8) targetSlot, 0x16U) != 0)) {
            if (lbl_80309DE4[actorSlot]->statusFlags & 0x2100) {
                bChangeActorActionState(actorSlot, 0xE);
                lbl_80309DCC[actorSlot] = -2;
                task->unk19[0] = 0x11U;
                return;
            }
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0x10U;
            return;
        }
        break;
    case 0x10:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            actorWork->commandFlags = (s32) (actorWork->commandFlags | 1);
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        }
        break;
    case 0x11:
        if (bPollActorActionReady((s32) actorSlot, 0xEU) != 0) {
            actorWork->commandFlags = (s32) (actorWork->commandFlags | 1);
            enemyState = &lbl_80309730[4];
            lbl_80309700[actorSlot]->unk0 = bActorRestoreActiveSlot;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            for (enemySlot = 4; enemySlot < 12; enemySlot++, enemyState++) {
                if (actorSlot == (s8) enemyState->targetSlot) {
                    enemyState->targetSlot = enemySlot;
                }
                if (actorSlot == (s8) enemyState->secondaryTargetSlot) {
                    enemyState->secondaryTargetSlot = enemySlot;
                }
            }
            lbl_80347374 &= ~(1U << actorSlot);
            return;
        }
        break;
    case 0x14:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            actorWork->commandFlags = (s32) (actorWork->commandFlags | 2);
        }
        break;
    }
}

/* NON_MATCHING: bPartyActorApproachAndAttack - pass 1: signed-target lifetime, scheduling and register allocation differ after two source-shape attempts; all assembly paths reviewed. */
void bPartyActorApproachAndAttack(UnkTask *task) {
    s16 savedTargetDamage;
    s16 savedDirectTargetDamage;
    s16 actorSlot;
    s32 completedTargetIndex;
    s32 targetIndex;
    u8 taskState;
    s8 targetSlot;
    u8 inflictedEffect;
    u8 appliedEffect;
    s32 enemySlot;
    u8 dispatchEffect;
    u8 directDispatchEffect;
    bPartyAttackWorkView *actorWork;
    bPartyAttackWorkView *targetWork;
    bPartyAttackWorkView *targetFlagWork;
    bPartyAttackWorkView *directTargetWork;
    bPartyAttackWorkView *directTargetFlagWork;
    bPartyAttackStateView *enemyState;

    actorWork = task->unk24;
    taskState = task->unk19[0];
    actorSlot = actorWork->actorSlot;
    targetSlot = lbl_80309174[actorSlot].targetSlot;
    switch ((s32) taskState) {
    case 0x0:
        lbl_80309730[actorSlot].targetSlot = (s8) targetSlot;
        if ((s8) targetSlot == -1) {
            task->unk19[0] = 0x14U;
            return;
        }
        task->unk19[0] = 1U;
        actorWork->pathIndex = 0U;
        if (bBuildActorRouteFromDistanceGrid(actorWork) == 0) {
            task->unk19[0] = 0xAU;
            return;
        }
    case 0x1:
        if (bPollActorActionReady((s32) actorSlot, 0x16U) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 2U;
            return;
        }
        return;
    case 0x2:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            bAdvanceActorPathWaypoint(actorWork);
            bTryReserveActorGridPosition(actorWork, actorWork->path[(s8) actorWork->pathIndex].x, actorWork->path[(s8) actorWork->pathIndex].y, actorSlot);
            bStartActorGridMove(actorSlot);
            task->unk19[0] = 3U;
            return;
        }
        break;
    case 0x3:
        if (bPollActorActionReady((s32) actorSlot, 4U) != 0) {
            bClearActorGridMoveTrail(actorWork, actorSlot);
            actorWork->pathIndex = (u8) (actorWork->pathIndex + 1);
            if ((s8) actorWork->pathIndex == (s8) actorWork->pathCount) {
                if (bTryDispatchActorAction((s32) actorSlot, (s32) (s8) targetSlot) != 0) {
                    targetIndex = (s8) targetSlot;
                    inflictedEffect = lbl_80309174[targetIndex].inflictedEffect;
                    if ((s8) inflictedEffect != -1) {
                        switch ((s8) inflictedEffect) {
                        case 70:
                            dispatchEffect = 0xB;
                            break;
                        case 69:
                            dispatchEffect = 9;
                            break;
                        case 71:
                            dispatchEffect = 0xC;
                            break;
                        case 72:
                            dispatchEffect = 0xE;
                            break;
                        case 73:
                            dispatchEffect = 0x1A;
                            break;
                        case 4:
                            dispatchEffect = 3;
                            break;
                        case 8:
                            dispatchEffect = 7;
                            break;
                        default:
                            dispatchEffect = inflictedEffect;
                            break;
                        }
                        targetWork = lbl_80309700[(s8) targetSlot]->unk24;
                        savedTargetDamage = (s16) targetWork->pendingDamage;
                        bDispatchActionEffect(actorSlot, (s8) targetSlot, 0, dispatchEffect);
                        ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->pendingDamage = (s32) savedTargetDamage;
                    }
                    if ((s32) lbl_80309174[targetIndex].hitResult == 2) {
                        bChangeActorActionState(actorSlot, 6);
                    } else {
                        bChangeActorActionState(actorSlot, 5);
                    }
                    lbl_80309730[actorSlot].targetSlot = (s8) targetSlot;
                    targetFlagWork = lbl_80309700[(s8) targetSlot]->unk24;
                    targetFlagWork->commandFlags = (s32) (targetFlagWork->commandFlags | 0x20);
                    lbl_80309730[(s8) targetSlot].ready = 0;
                    ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->actionPhase = 4;
                    task->unk19[0] = 0xBU;
                    return;
                }
                task->unk19[0] = 0xAU;
                return;
            }
            bAdvanceActorPathWaypoint(actorWork);
            bTryReserveActorGridPosition(actorWork, actorWork->path[(s8) actorWork->pathIndex].x, actorWork->path[(s8) actorWork->pathIndex].y, actorSlot);
            bStartActorGridMove(actorSlot);
            return;
        }
        break;
    case 0xA:
        if (bPollActorActionReady((s32) actorSlot, 0x16U) == 0 || bTryDispatchActorAction((s32) actorSlot, (s32) (s8) targetSlot) == 0) {
            break;
        }
        directDispatchEffect = lbl_80309174[(s8) targetSlot].inflictedEffect;
        if ((s8) directDispatchEffect != -1) {
            switch ((s8) directDispatchEffect) {
            case 70:
                directDispatchEffect = 0xB;
                break;
            case 69:
                directDispatchEffect = 9;
                break;
            case 71:
                directDispatchEffect = 0xC;
                break;
            case 72:
                directDispatchEffect = 0xE;
                break;
            case 73:
                directDispatchEffect = 0x1A;
                break;
            case 4:
                directDispatchEffect = 3;
                break;
            case 8:
                directDispatchEffect = 7;
                break;
            default:
                break;
            }
            directTargetWork = lbl_80309700[(s8) targetSlot]->unk24;
            savedDirectTargetDamage = (s16) directTargetWork->pendingDamage;
            bDispatchActionEffect(actorSlot, (s8) targetSlot, 0, directDispatchEffect);
            ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->pendingDamage = (s32) savedDirectTargetDamage;
        }
        task->unk19[0] = 0x64U;
        /* [V] Continue immediately at 800867B0, also entered as state 100. */
    case 0x64:
        if ((s32) lbl_80309174[(s8) targetSlot].hitResult == 2) {
            bChangeActorActionState(actorSlot, 6);
        } else {
            bChangeActorActionState(actorSlot, 5);
        }
        lbl_80309730[actorSlot].targetSlot = (s8) targetSlot;
        directTargetFlagWork = lbl_80309700[(s8) targetSlot]->unk24;
        directTargetFlagWork->commandFlags = (s32) (directTargetFlagWork->commandFlags | 0x20);
        ((bPartyAttackWorkView *) lbl_80309700[(s8) targetSlot]->unk24)->actionPhase = 4;
        lbl_80309730[(s8) targetSlot].ready = 0;
        task->unk19[0] = 0xBU;
        return;
    case 0xB:
        if (bPollActorActionReady((s32) actorSlot, 5U) != 0) {
            completedTargetIndex = (s8) targetSlot;
            lbl_80347348 = 1;
            appliedEffect = lbl_80309174[completedTargetIndex].inflictedEffect;
            if ((s8) appliedEffect != -1) {
                switch ((s8) appliedEffect) {
                case 70:
                    appliedEffect = 0xB;
                    break;
                case 69:
                    appliedEffect = 9;
                    break;
                case 71:
                    appliedEffect = 0xC;
                    break;
                case 72:
                    appliedEffect = 0xE;
                    break;
                case 73:
                    appliedEffect = 0x1A;
                    break;
                case 4:
                    appliedEffect = 3;
                    break;
                case 8:
                    appliedEffect = 7;
                    break;
                default:
                    break;
                }
                bApplyActorCommand((s16) (s8) targetSlot, 0, (s16) (s8) appliedEffect);
            }
            if ((s8) lbl_80309174[completedTargetIndex].counterattackPending != 0) {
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
        if (bPollActorActionReady((s32) actorSlot, 0x12U) != 0) {
            lbl_80309174[(s8) targetSlot].counterattackPending = 0;
            lbl_80309730[(s8) targetSlot].counterattackPending = 0;
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xFU;
            return;
        }
        /* [V] The failed state-14 poll continues into state 15 (80086974). */
    case 0xF:
        if (bPollActorActionReady((s32) actorSlot, 0x16U) == 0 || bPollActorActionReady((s32) targetSlot, 0x16U) == 0) {
            break;
        }
        if (lbl_80309DE4[actorSlot]->statusFlags & 0x2100) {
            bChangeActorActionState(actorSlot, 0xE);
            lbl_80309DCC[actorSlot] = -2;
            task->unk19[0] = 0x11U;
        } else {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0x10U;
        }
        /* [V] Both state-15 branches immediately poll state 0 (80086A40). */
    case 0x10:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            actorWork->commandFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    case 0x11:
        if (bPollActorActionReady((s32) actorSlot, 0xEU) != 0) {
            actorWork->commandFlags = (s32) (actorWork->commandFlags | 1);
            enemyState = &lbl_80309730[4];
            lbl_80309700[actorSlot]->unk0 = bActorRestoreActiveSlot;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            for (enemySlot = 4; enemySlot < 12; enemySlot++, enemyState++) {
                if (actorSlot == (s8) enemyState->targetSlot) {
                    enemyState->targetSlot = enemySlot;
                }
                if (actorSlot == (s8) enemyState->secondaryTargetSlot) {
                    enemyState->secondaryTargetSlot = enemySlot;
                }
            }
            lbl_80347374 &= ~(1U << actorSlot);
            return;
        }
        break;
    case 0x14:
        if (bPollActorActionReady((s32) actorSlot, 0x16U) != 0) {
            bSetActorIdleState(actorSlot, 0);
            return;
        }
        break;
    case 0x15:
        if (bPollActorActionReady((s32) actorSlot, 0U) != 0) {
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            actorWork->commandFlags = (s32) (actorWork->commandFlags | 2);
        }
        break;
    }
}
