#include "game/battle/b_party_actor_command.h"

void bPartyActorAcquireResumeTarget(UnkTask *task)
{
    bActorAcquireResumeTarget(task);
}

void bPartyActorDispatchSelectedCommand(UnkTask *task)
{
    s32 actorSlot;
    bPartyActorCommandWorkView *commandWork;
    bPartyActorStatusView *actorStatus;
    u8 dispatchState;
    s32 commandKind;

    dispatchState = task->unk19[0];
    commandWork = task->unk24;
    actorStatus = commandWork->actorStatus;
    actorSlot = commandWork->actorSlot;

    switch (dispatchState) {
    case 0:
        if (actorStatus->statusFlags & 0x6500) {
            commandWork->commandFlags |= 2;
            return;
        }
        if ((actorStatus->statusFlags & 0x800) || lbl_80309174[actorSlot].targetSlot == -1) {
            lbl_80309174[actorSlot].commandKind = 3;
            lbl_80309174[actorSlot].actionId = 0;
            bPartyActorRefreshAttackTarget(actorSlot);
        } else if (lbl_80309174[actorSlot].commandKind == 11) {
            commandWork->commandFlags |= 2;
        }
        task->unk19[0] = 3;
        return;
    case 1:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 2;
        }
        return;
    case 2:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            task->unk19[0] = 3;
        }
        return;
    case 3:
        if (lbl_80309174[actorSlot].commandKind != 4 &&
            lbl_80309174[actorSlot].commandKind != 6 &&
            lbl_80309174[actorSlot].commandKind != 0) {
            if (lbl_80309174[actorSlot].commandKind == 3 &&
                lbl_80309174[actorSlot].actionId == 0) {
                bPartyActorRefreshAttackTarget(actorSlot);
            }
            commandKind = lbl_80309174[actorSlot].commandKind;
            if ((commandKind != 3 || lbl_80309174[actorSlot].actionId == 1) &&
                bPartyActorRefreshActionTarget(actorSlot) != 0 && commandKind == 3) {
                if (bIsActorAdjacentToTarget(actorSlot, lbl_80309174[actorSlot].targetSlot) != 0) {
                    lbl_80309174[actorSlot].actionId = 0;
                }
            }
        }

        commandWork->commandFlags |= 1;
        switch (lbl_80309174[actorSlot].commandKind) {
        case 0:
            lbl_80309700[actorSlot]->unk0 = bPartyActorFocus;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        case 6:
            lbl_80309700[actorSlot]->unk0 = bPartyActorRunEscape;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        case 4:
            lbl_80309700[actorSlot]->unk0 = bPartyActorGuard;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        case 3:
            if (lbl_80309174[actorSlot].actionId == 0) {
                lbl_80309700[actorSlot]->unk0 = bPartyActorApproachAndAttack;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                bPartyActorApproachAndAttack(task);
                return;
            }
            lbl_80309700[actorSlot]->unk0 = bPartyActorAttackInPlace;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        case 1:
        case 2:
            lbl_80309700[actorSlot]->unk0 = bPartyActorUseAbility;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        case 8:
            if (lbl_80309174[actorSlot].actionId == 0x3D) {
                lbl_80309700[actorSlot]->unk0 = bPartyActorRunPartySpecial;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            lbl_80309700[actorSlot]->unk0 = bPartyActorRunCrewSpecial;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            return;
        case 5:
            lbl_80309700[actorSlot]->unk0 = bPartyActorUseItem;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            break;
        }
        break;
    }
}
