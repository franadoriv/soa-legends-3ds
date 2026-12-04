#include "game/battle/b_enemy_skill.h"

extern bEnemySkillCommandView lbl_80309174[12];
extern UnkTask *lbl_80309700[12];
extern bEnemySkillActionStateView lbl_80309730[12];
extern bEnemySkillActorHistoryView *lbl_80309DE4[12];
extern bEnemySkillDefinitionView lbl_802AD440[];
extern s16 lbl_80309DCC[12];
extern s16 lbl_80347374;

extern void bActorAcquireResumeTarget(UnkTask *);
extern s32 bPollActorActionReady(s32, u32);
extern void bSetActorIdleState(s32, s32);
extern s32 bTryReserveActorGridPosition(bEnemySkillTaskWorkView *, s8, s8, s16);
extern void bStartActorGridMove(s16);
extern void bClearActorGridMoveTrail(bEnemySkillTaskWorkView *, s16);
extern s32 bTryDispatchActorAction(s32, s32);
extern void bChangeActorActionState(s16, s32);
extern s32 bGetCurrentActorSelectedActionEffect(void);
extern void bDispatchPendingActorResult(s16, s16);
extern void bClearActorGridFootprint(s32);
extern s32 bIsPresentationWorkIdle(void);
extern void bUpdateLowHpFlag(s16);

void bEnemyActorAcquireResumeTarget(UnkTask *task)
{
    bActorAcquireResumeTarget(task);
}

/* NON_MATCHING: bEnemyActorExecuteSkill - pass 1: two typed switch/loop forms retain different saved registers and load scheduling; every state and all switch targets reviewed, including cached selectedActionId reloads. */
void bEnemyActorExecuteSkill(UnkTask *task)
{
    bEnemySkillTaskWorkView *actorWork = task->unk24;
    s16 actorSlot = actorWork->actorSlot;
    s8 *selectedTargetSlot = &lbl_80309174[actorSlot].targetSlot;
    s32 savedTargetSlot = *selectedTargetSlot;
    s16 *selectedActionId;
    s16 savedActionId;
    bEnemySkillDefinitionView *skillDefinition;
    u8 destinationX;
    u8 destinationY;
    s8 effectKind;
    s32 slotIndex;
    bEnemySkillActionStateView *actorState;

    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            bSetActorIdleState(actorSlot, 0);
            if (lbl_80309174[actorSlot].actionId == 0x37 &&
                (actorWork->actorId == 0x8A || actorWork->actorId == 0x8B)) {
                task->unk19[0] = 0x64;
                return;
            }
            task->unk19[0] = 1;
        }
        break;
    case 0x64:
        if ((s32)actorWork->gridX == 1) {
            if ((s32)actorWork->gridY == 1) {
                destinationX = 1;
                destinationY = 7;
            } else {
                destinationX = 7;
                destinationY = 7;
            }
        } else if ((s32)actorWork->gridY == 1) {
            destinationX = 1;
            destinationY = 1;
        } else {
            destinationX = 7;
            destinationY = 1;
        }
        bTryReserveActorGridPosition(actorWork, (s8)destinationX, (s8)destinationY, actorSlot);
        bStartActorGridMove(actorSlot);
        task->unk19[0] = 0x65;
        /* fallthrough */
    case 0x65:
        if (bPollActorActionReady(actorSlot, 4) != 0) {
            bSetActorIdleState(actorSlot, 0);
            bClearActorGridMoveTrail(actorWork, actorSlot);
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 0) == 0 || bTryDispatchActorAction(actorSlot, savedTargetSlot) == 0) {
            break;
        }
        selectedActionId = &lbl_80309174[actorSlot].actionId;
        savedActionId = *selectedActionId;
        if (lbl_80309174[actorSlot].commandKind == 0xC) {
            skillDefinition = &lbl_802AD440[savedActionId + 0x24];
            bChangeActorActionState(actorSlot, 0xB);
        } else {
            skillDefinition = &lbl_802AD440[savedActionId];
            bChangeActorActionState(actorSlot, 0xC);
        }
        if (skillDefinition->effectCategory != 0) {
            effectKind = skillDefinition->effectKind;
            lbl_80309DE4[actorSlot]->actionFlags |= 0x4000;
            switch (effectKind) {
            case 0:
            case 4:
            case 17:
                if (lbl_80309DE4[actorSlot]->actionFlags & 0x10) {
                    lbl_80309DE4[actorSlot]->actionFlags |= 0x20;
                } else {
                    lbl_80309DE4[actorSlot]->actionFlags |= 0x10;
                }
                break;
            case 31:
            case 32:
                if (lbl_80309DE4[actorSlot]->actionFlags & 4) {
                    lbl_80309DE4[actorSlot]->actionFlags |= 8;
                } else {
                    lbl_80309DE4[actorSlot]->actionFlags |= 4;
                }
                break;
            case 5:
            case 6:
            case 9:
            case 11:
            case 12:
            case 20:
            case 21:
            case 26:
                if (lbl_80309DE4[actorSlot]->actionFlags & 0x40) {
                    lbl_80309DE4[actorSlot]->actionFlags |= 0x80;
                } else {
                    lbl_80309DE4[actorSlot]->actionFlags |= 0x40;
                }
                break;
            }
        } else {
            lbl_80309DE4[actorSlot]->actionFlags |= 0x8000;
            if ((s8)bGetCurrentActorSelectedActionEffect() == 0x2B || (s8)bGetCurrentActorSelectedActionEffect() == 0x40) {
                savedTargetSlot = *selectedTargetSlot;
                savedActionId = *selectedActionId;
            }
            switch (savedActionId) {
            case 0x56:
            case 0x41:
            case 0x2E:
                lbl_80309DE4[actorSlot]->special = 1;
                break;
            case 0x11E:
            case 0x3F:
            case 0x14:
            case 0x25:
            case 0xD:
            case 0x2F:
                lbl_80309DE4[actorSlot]->actionFlags |= 0x100;
                break;
            case 0x37:
            case 0x9:
                lbl_80309DE4[actorSlot]->actionFlags |= 0x2000;
                break;
            case 0x12D:
                lbl_80309DE4[actorSlot]->actionFlags |= 0x20000;
                break;
            default:
                switch (skillDefinition->effectKind) {
                case 0x1F:
                    if (lbl_80309DE4[actorSlot]->actionFlags & 0x200) {
                        lbl_80309DE4[actorSlot]->actionFlags |= 0x400;
                    } else {
                        lbl_80309DE4[actorSlot]->actionFlags |= 0x200;
                    }
                    break;
                case 0x2C:
                    if (lbl_80309DE4[actorSlot]->actionFlags & 0x800) {
                        lbl_80309DE4[actorSlot]->actionFlags |= 0x1000;
                    } else {
                        lbl_80309DE4[actorSlot]->actionFlags |= 0x800;
                    }
                    break;
                case 0x3D:
                case 0x3E:
                    ((bEnemySkillTaskWorkView *)lbl_80309700[actorSlot]->unk24)->resultPending = 1;
                    /* fallthrough */
                case 0x25:
                case 0x26:
                    bDispatchPendingActorResult(actorSlot, 0);
                    break;
                }
                break;
            }
        }
        lbl_80309730[actorSlot].targetSlot = savedTargetSlot;
        lbl_80309730[actorSlot].actionId = savedActionId;
        task->unk19[0] = 0xB;
        break;
    case 0xB:
        if (bPollActorActionReady(actorSlot, 0xB) == 0) {
            break;
        }
        bSetActorIdleState(actorSlot, 0);
        task->unk19[0] = 0xC;
        savedActionId = lbl_80309174[actorSlot].actionId;
        if (lbl_80309174[actorSlot].commandKind == 0xC) {
            skillDefinition = &lbl_802AD440[savedActionId + 0x24];
        } else {
            skillDefinition = &lbl_802AD440[savedActionId];
        }
        switch (skillDefinition->effectKind) {
        case 0x3D:
        case 0x3E:
            for (slotIndex = 4, actorState = &lbl_80309730[4]; slotIndex < 12; actorState++, slotIndex++) {
                if (actorSlot == actorState->targetSlot) {
                    actorState->targetSlot = slotIndex;
                }
                if (actorSlot == actorState->resumeTargetSlot) {
                    actorState->resumeTargetSlot = slotIndex;
                }
            }
            bClearActorGridFootprint(actorSlot);
            task->unk18 |= 0x40;
            lbl_80309700[actorSlot] = 0;
            lbl_80309DCC[actorSlot] = -2;
            lbl_80347374 &= ~(1U << actorSlot);
            break;
        }
        break;
    case 0xC:
        if (bPollActorActionReady(actorSlot, 0) == 0) {
            break;
        }
        savedActionId = lbl_80309174[actorSlot].actionId;
        if (lbl_80309174[actorSlot].commandKind == 0xC) {
            skillDefinition = &lbl_802AD440[savedActionId + 0x24];
        } else {
            skillDefinition = &lbl_802AD440[savedActionId];
        }
        if ((actorSlot != savedTargetSlot && skillDefinition->targetMode != 2) || bIsPresentationWorkIdle() == 1) {
            bUpdateLowHpFlag(actorSlot);
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xD;
        }
        break;
    case 0xD:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            actorWork->actionFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            if ((s8)bGetCurrentActorSelectedActionEffect() == 0x40) {
                actorWork->actionFlags |= 0x10;
            }
        }
        break;
    }
}
