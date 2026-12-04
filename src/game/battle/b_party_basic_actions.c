#include "game/battle/b_party_basic_actions.h"

extern s32 rand(void);
extern s32 bPollActorActionReady(s32, u32);
extern void bSetActorIdleState(s16, s32);
extern s32 bTryDispatchActorAction(s32, s32);
extern void bApplyActorCommand(s16, s32, s32);
extern void bChangeActorActionState(s16, s32);
extern void bPartyActorAcquireResumeTarget(UnkTask *);
extern s32 bIsPresentationWorkIdle(void);
extern void bUpdateLowHpFlag(s16);
extern s32 characterHasLearnedSkill(CharacterRecord *, s8);
extern s32 bFindNearestActor(s32, s32);
extern s32 bFindNearestReachableTarget(s32, s32);
extern s32 battleIsSlotActive(s32);
extern s32 bEvaluateActorTargetApproach(s32, s8);
extern s32 bActorRouteHasMovingStartAndMultipleSegments(s32);
extern s32 battleGetActionTargetMode(s32);
extern s8 bGetCurrentActorSelectedActionEffect(void);
extern s32 bRollEscapeSuccess(s32);
extern s16 bGetPartyMemberSpiritGain(s16);


/* NON_MATCHING: bPartyActorRefreshAttackTarget - pass 1: two attempts leave different target-byte addressing and register allocation; fallback, failure and retained-target paths reviewed. */
s32 bPartyActorRefreshAttackTarget(s32 actorSlot) {
    s8 selectedTargetSlot;
    u8 targetSlot;
    u8 *selectedTargetField;
    bPartyBasicTaskWorkView *actorWork;

    if (lbl_80309DE4[actorSlot]->statusFlags & 0x800) {
        selectedTargetSlot = (s8) bFindNearestReachableTarget(actorSlot, 3);
        if (selectedTargetSlot == -1) {
            lbl_80309174[actorSlot].actionId = 1;
            return 0;
        }
        lbl_80309174[actorSlot].targetSlot = selectedTargetSlot;
        return 2;
    }
    selectedTargetField = &lbl_80309174[actorSlot].targetSlot;
    targetSlot = *selectedTargetField;
    if ((s8) targetSlot != -1 && (s8) targetSlot > 3 && battleIsSlotActive(targetSlot) != 0) {
        if (bEvaluateActorTargetApproach(actorSlot, (s8) targetSlot) != 0 && bActorRouteHasMovingStartAndMultipleSegments(actorSlot) == 0) {
            actorWork = lbl_80309700[actorSlot]->unk24;
            if (actorWork->routeLength <= 4) {
                return 1;
            }
        }
        lbl_80309174[actorSlot].actionId = 1;
        return 1;
    }
    selectedTargetSlot = (s8) bFindNearestReachableTarget(actorSlot, 2);
    if (selectedTargetSlot == -1) {
        lbl_80309174[actorSlot].actionId = 1;
        return 0;
    }
    *selectedTargetField = selectedTargetSlot;
    return 2;
}

/* NON_MATCHING: bPartyActorRefreshActionTarget - pass 1: two attempts leave separate address/load instructions instead of update loads; signed targetSlot checks and all targetMode ranges reviewed. */
s32 bPartyActorRefreshActionTarget(s32 actorSlot) {
    s8 selectedTargetSlot;
    u8 targetMode;
    u8 targetSlot;
    s8 effectKind;
    u8 *selectedTargetField;

    if (lbl_80309DE4[actorSlot]->statusFlags & 0x800) {
        selectedTargetSlot = (s8) bFindNearestActor(actorSlot, 3);
        if (selectedTargetSlot == -1) {
            return 0;
        }
        lbl_80309174[actorSlot].targetSlot = selectedTargetSlot;
        return 2;
    }
    targetMode = battleGetActionTargetMode(actorSlot);
    if ((s32) targetMode == 3 || ((s32) targetMode >= 0x20 && (s32) targetMode < 0x40)) {
        selectedTargetField = &lbl_80309174[actorSlot].targetSlot;
        targetSlot = *selectedTargetField;
        if ((s8) targetSlot != -1 && (s8) targetSlot > 3 && battleIsSlotActive(targetSlot) != 0) {
            return 1;
        }
        selectedTargetSlot = (s8) bFindNearestActor(actorSlot, 2);
        if (selectedTargetSlot == -1) {
            return 0;
        }
        *selectedTargetField = selectedTargetSlot;
        return 2;
    }
    if ((s32) targetMode == 1 || ((s32) targetMode >= 0x60 && (s32) targetMode < 0xC8)) {
        selectedTargetField = &lbl_80309174[actorSlot].targetSlot;
        targetSlot = *selectedTargetField;
        if ((s8) targetSlot != -1) {
            effectKind = bGetCurrentActorSelectedActionEffect();
            if ((u8) (effectKind - 0x1B) <= 1U || effectKind == 0x2F) {
                return 1;
            }
            if (battleIsSlotActive(targetSlot) != 0) {
                return 1;
            }
        }
        *selectedTargetField = actorSlot;
        return 2;
    }
    return 1;
}

/* NON_MATCHING: bPartyActorRunEscape - An extra table-pointer move remains; state paths and all four actor iterations follow the reference. */
void bPartyActorRunEscape(UnkTask *task) {
    bPartyBasicActorView **partyActors;
    s16 actorSlot;
    s32 partySlot;
    bPartyBasicTaskWorkView *actorWork;
    bPartyBasicActorView *actorStats;

    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            task->unk19[0] = 0xA;
        }
        break;
    case 10:
        bChangeActorActionState(actorSlot, 0xA);
        if (bRollEscapeSuccess(actorSlot) != 0) {
            task->unk19[0] = 1;
            lbl_80309730[actorSlot].success = 1;
        } else {
            task->unk19[0] = 2;
            lbl_80309730[actorSlot].success = 0;
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 0xA) != 0) {
            lbl_80309DE4[actorSlot]->statusFlags |= 0x2000;
            lbl_80309DCC[actorSlot] = -3;
            actorWork->commandFlags |= 0x10;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    case 2:
        if (bPollActorActionReady(actorSlot, 0xA) != 0) {
            for (partySlot = 0, partyActors = lbl_80309DE4; partySlot <= 3; partySlot++, partyActors++) {
                if (battleIsSlotActive((s8) partySlot) != 0) {
                    actorStats = *partyActors;
                    actorStats->statusFlags |= 1;
                }
            }
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 3;
        }
        break;
    case 3:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            actorWork->commandFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

void bPartyActorFocus(UnkTask *task) {
    s16 actorSlot;
    bPartyBasicTaskWorkView *actorWork;

    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xA;
        }
        break;
    case 10:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            bChangeActorActionState(actorSlot, 9);
            if (lbl_80309DE4[actorSlot]->statusFlags & 0x3100) {
                lbl_80309730[actorSlot].success = 0;
                actorWork->pendingEffectAmount = 0;
            } else {
                lbl_80309730[actorSlot].success = 1;
                actorWork->pendingEffectAmount = bGetPartyMemberSpiritGain(actorSlot);
            }
            bApplyActorCommand(actorSlot, 0xF, 0x65);
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 9) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 2;
        }
        break;
    case 2:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            actorWork->commandFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

void bPartyActorGuard(UnkTask *task) {
    bPartyBasicTaskWorkView *actorWork;
    s16 actorSlot;
    bPartyBasicActorView *actorStats;

    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    actorStats = lbl_80309DE4[actorSlot];
    actorStats->statusFlags |= 1;
    actorWork->commandFlags |= 1;
    lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
    lbl_80309700[actorSlot]->unk19[0] = 0;
}
