#include "game/battle/b_command_menu.h"
#include "game/memory.h"
#include "game/system/game_state.h"

extern bCommandMenuActionView lbl_80309174[];
extern bCommandMenuActorView *lbl_80309DE4[];
extern bCommandMenuEncounterView *lbl_80347390;
extern bCommandMenuProgressFlagsView lbl_80310B3C;
extern bCommandMenuInputView padButtonRepeatStates[];
extern bCommandMenuItemView lbl_802C7C34[];
extern s8 *lbl_80346C14;
extern s8 lbl_80346C0C, lbl_80346C0D;
extern s32 lbl_80346C10, lbl_80346BF8, lbl_80346BFC;
extern s32 lbl_80347330, lbl_80347338, lbl_8034733C;
extern s32 lbl_80347324, lbl_80347328, lbl_8034757C;
extern UnkTask *lbl_80347300, *lbl_80347304, *lbl_80347308;
extern UnkTask *lbl_80347310, *lbl_80347314, *lbl_80347318;

extern void bSelectEnemyTargetTask(UnkTask *);
extern void bItemEquipmentMenuTask(UnkTask *);
extern void bMagicMenuTask(UnkTask *);
extern void bLearnedSkillMenuTask(UnkTask *);
extern void bPartySpecialMenuTask(UnkTask *);
extern void bRequestCloseAllCommandMenus(void);
extern void bHudCreatePartyStatus(void *);
extern void bHudClosePartyStatus(void);
extern void bHudCreateCommandWheel(void *);
extern void bHudCloseCommandWheel(void);
extern void battleAddItem(s16);
extern s32 battleIsSlotActive(s8);
extern s32 characterHasLearnedSkill(CharacterRecord *, s8);
extern s8 inventoryGetOwnedItemMask(void);
extern u32 shipCrewCountActiveByType(void);
extern u32 sndPlaySequence(s32, s8, s8);

/* NON_MATCHING: bSelectCommandWheelAction - pass 1: switch-table relocation and scheduling differ after two typed source shapes; all switch targets reviewed. */
void bSelectCommandWheelAction(u32 actionKind)
{
    bCommandMenuActionView *plan;
    s32 partySlot;
    s32 actorSlot;

    if (lbl_80346C14[actionKind] != 0) {
        actorSlot = lbl_80347330;
        switch (actionKind) {
        case 0:
        case 4:
            lbl_80347338 = 3;
            plan = &lbl_80309174[actorSlot];
            plan->targetSlot = actorSlot;
            plan->actionId = -1;
            break;
        case 6:
            if ((s32)(u8)lbl_80346C14[6] == 2) {
                if (lbl_80347300 == 0) {
                    lbl_80347318->unk19[0] = 4;
                    lbl_80347300 = taskCreateAfterCurrent(lbl_80347318, bPartySpecialMenuTask);
                }
            } else {
                lbl_8034733C = 2;
                lbl_80347338 = 0;
                bRequestCloseAllCommandMenus();
                for (partySlot = 0; partySlot < 4; partySlot++) {
                    lbl_80309174[partySlot].actionKind = 4;
                    lbl_80309174[partySlot].targetSlot = partySlot;
                    lbl_80309174[partySlot].actionId = -1;
                }
            }
            break;
        case 3:
            if (lbl_80347310 == 0) {
                lbl_80347318->unk19[0] = 5;
                lbl_80347310 = taskCreateAfterCurrent(lbl_80347318, bSelectEnemyTargetTask);
            }
            break;
        case 1:
            if (lbl_80347314 == 0) {
                lbl_80347318->unk19[0] = 4;
                lbl_80347314 = taskCreateAfterCurrent(lbl_80347318, bMagicMenuTask);
            }
            break;
        case 5:
            if (lbl_80347308 == 0) {
                lbl_80347318->unk19[0] = 4;
                lbl_80347308 = taskCreateAfterCurrent(lbl_80347318, bItemEquipmentMenuTask);
            }
            break;
        case 2:
            if (lbl_80347304 == 0) {
                lbl_80347318->unk19[0] = 4;
                lbl_80347304 = taskCreateAfterCurrent(lbl_80347318, bLearnedSkillMenuTask);
            }
            break;
        }
        lbl_80309174[lbl_80347330].actionKind = actionKind;
    }
}

/* NON_MATCHING: bCreateCommandPartyStatus - pass 1: typed summary rows change pointer allocation; signed loads and every flag mapping reviewed. */
void bCreateCommandPartyStatus(bCommandMenuPartyStatus *partyStatus)
{
    s16 actorFlags;
    s16 statusIconFlags;
    u32 status;
    s32 partySlot;
    bCommandMenuStatusRow *row;
    bCommandMenuActorView **actors;
    bCommandMenuActorView *actor;
    s8 *partyMembers;

    partyMembers = gameState.party;
    actors = lbl_80309DE4;
    row = partyStatus->rows;
    partyStatus->showAllMembers = 0;
    for (partySlot = 0; partySlot < 4; partySlot++, actors++, row++, partyMembers++) {
        actor = *actors;
        if (actor != 0) {
            statusIconFlags = 0;
            row->level = gameState.characters[*partyMembers].level;
            row->currentHp = actor->currentHp;
            row->maximumHp = actor->maximumHp;
            row->currentMp = actor->currentMp;
            row->maximumMp = actor->maximumMp;
            row->weaponElement = (*actors)->weaponElement;
            status = actor->statusFlags;
            if (status & 0x80) statusIconFlags = 1;
            if (status & 0x100) statusIconFlags += 2;
            if (status & 0x200) statusIconFlags += 4;
            if (status & 0x400) statusIconFlags += 8;
            if (status & 0x800) statusIconFlags += 0x10;
            if (status & 0x1000) statusIconFlags += 0x20;
            if (status & 0x4000) statusIconFlags += 0x40;
            actorFlags = actor->unkE;
            if (actorFlags & 1) statusIconFlags |= 0x80;
            if (actorFlags & 2) statusIconFlags |= 0x80;
            if (actorFlags & 8) statusIconFlags |= 0x80;
            if (actorFlags & 0x10) statusIconFlags |= 0x80;
            if (actorFlags & 4) statusIconFlags |= 0x100;
            if (actorFlags & 0x20) statusIconFlags |= 0x200;
            if (actorFlags & 0x40) statusIconFlags |= 0x200;
            if (actorFlags & 0x80) statusIconFlags |= 0x200;
            if (actorFlags & 0x100) statusIconFlags |= 0x200;
            if (actorFlags & 0x200) statusIconFlags |= 0x400;
            row->statusIconFlags = statusIconFlags;
        }
    }
    bHudCreatePartyStatus(partyStatus);
}

/* NON_MATCHING: bGetPartySpecialMenuAvailability - pass 1: loop register allocation differs after two normal-loop shapes; signed gates and post-loop call reviewed. */
s32 bGetPartySpecialMenuAvailability(void)
{
    s32 availability = 0;
    s8 partySlot;
    bCommandMenuActorView **actors;

    if ((lbl_80310B3C.unk24 & 0x10000000) &&
        gameState.party[lbl_80347330] == 0 &&
        lbl_80347390->maximumSpirit == lbl_80347390->currentSpirit) {
        partySlot = 0;
        actors = lbl_80309DE4;
        while (1) {
            if (battleIsSlotActive(partySlot) == 0 || ((*actors)->statusFlags & 0x6D00)) break;
            partySlot++;
            actors++;
            if (partySlot > 3) {
                if (gameState.rankScore >= 100) availability = 2;
                break;
            }
        }
        if (shipCrewCountActiveByType() != 0) availability += 3;
    }
    return availability;
}

/* NON_MATCHING: bCommandMenuTask - pass 1: typed task/state machine and normal loops change allocation; all eight states, fallthrough and input priority reviewed. */
void bCommandMenuTask(UnkTask *baseTask)
{
    bCommandMenuTaskView *task = (bCommandMenuTaskView *)baseTask;
    CharacterRecord *character;
    bCommandMenuActionView *plan;
    bCommandMenuWheelWork *work;
    s32 index, noActiveActorsRemaining, selected, currentElement, ownedElementMask;
    s8 reservedCost;
    u32 buttons;

    switch (task->state) {
    case 0:
        task->state = 1;
        task->wheel = fn_801E1C7C(0xC);
        task->partyStatus = fn_801E1C7C(0x3A);
        lbl_80346C14 = fn_801E1C7C(7);
        lbl_80346C10 = 0;
        bHudCreateCommandWheel(task->wheel);
        bCreateCommandPartyStatus(task->partyStatus);
        index = lbl_80347330;
        noActiveActorsRemaining = 1;
        lbl_80309174[index].actionKind = 3;
        for (; index <= 3; index++) {
            if (index == 3) noActiveActorsRemaining = 1;
            if (battleIsSlotActive((s8)index) != 0) {
                noActiveActorsRemaining = 0;
                break;
            }
        }
        lbl_80347324 = noActiveActorsRemaining;
        if (lbl_80347390->unk5 == 1) lbl_80346C0D = 0;
        else lbl_80346C0D = 1;
        /* fallthrough */
    case 1:
        character = &gameState.characters[gameState.party[lbl_80347330]];
        lbl_80346C0C = bGetPartySpecialMenuAvailability();
        if (lbl_80346C0C == 0) {
            for (index = 0; index < 4; index++) {
                if (!(lbl_80309DE4[index]->statusFlags & 0x6D00)) break;
            }
            if (index == lbl_80347330 && (s8)lbl_80347390->unk5 == 0) lbl_80346C0D = 1;
        }
        selected = lbl_80347330;
        plan = &lbl_80309174[selected];
        reservedCost = plan->reservedCost;
        if (reservedCost > 0) {
            switch (plan->actionKind) {
            case 5:
                if (plan->actionId != -1 && lbl_802C7C34[plan->actionId - 240].consumedOnUse != 0) {
                    battleAddItem(plan->actionId);
                }
                break;
            case 1:
                lbl_80309DE4[selected]->currentMp++;
                /* fallthrough */
            case 8:
            case 2:
                lbl_80347390->availableSpirit += reservedCost;
                break;
            }
            lbl_80309174[selected].reservedCost = 0;
        }
        lbl_80347328 = -1;
        work = task->wheel;
        work->actionCount = 7;
        work->actionAvailability = lbl_80346C14;
        work->partySlot = lbl_80347330;
        work->selectedAction = 3;
        lbl_80346C14[3] = 1;
        lbl_80346C14[1] = 0;
        if (!(lbl_80309DE4[lbl_80347330]->statusFlags & 0x200)) {
            for (index = 0; index < 0x24; index++) {
                if (characterHasLearnedSkill(character, (s8)index) != 0) {
                    lbl_80346C14[1] = 1;
                    break;
                }
            }
        }
        lbl_80346C14[5] = 1;
        lbl_80346C14[0] = 1;
        if (lbl_80309DE4[lbl_80347330]->statusFlags & 0x1000) lbl_80346C14[0] = 0;
        lbl_80346C14[4] = 1;
        switch (lbl_80346C0D) {
        case 1:
            lbl_80346C14[6] = 1;
            lbl_80346C0D = 0;
            break;
        case 0:
            lbl_80346C14[6] = 0;
            break;
        }
        if (lbl_80346C0C != 0) {
            lbl_80346C14[6] = 2;
            lbl_80346C0D = 0;
        }
        lbl_80346C14[2] = 0;
        for (index = 0x24; index < 0x3C; index++) {
            if (characterHasLearnedSkill(character, (s8)index) != 0) {
                lbl_80346C14[2] = 1;
                break;
            }
        }
        task->state = 2;
        break;
    case 2:
        task->state = 3;
        break;
    case 3:
        work = task->wheel;
        work->turnRequest = 0;
        work->heldDirection = 0;
        work->showArrows = 1;
        buttons = padButtonRepeatStates[lbl_8034757C].heldButtons;
        if (buttons & 8) {
            if ((u8)work->selectedAction != 6) work->heldDirection = 2;
        } else if (buttons & 4) {
            if (work->selectedAction != 0) work->heldDirection = 1;
        } else if (buttons & 1) {
            if ((u8)work->selectedAction != 6) work->heldDirection = 2;
        } else if (buttons & 2) {
            if (work->selectedAction != 0) work->heldDirection = 2;
        }
        selected = work->selectedAction;
        if (selected < 0) break;
        buttons = padButtonRepeatStates[lbl_8034757C].repeatButtons;
        if (buttons & 8) {
            if (selected != 6) {
                sndPlaySequence(0, 1, 15);
                padButtonRepeatStates[lbl_8034757C].repeatPulseCount = 0;
                work->turnRequest = 2;
            }
            break;
        } else if (buttons & 4) {
            if (selected != 0) {
                sndPlaySequence(0, 1, 15);
                padButtonRepeatStates[lbl_8034757C].repeatPulseCount = 0;
                work->turnRequest = 1;
            }
            break;
        } else if (buttons & 1) {
            if (selected != 6) {
                sndPlaySequence(0, 1, 15);
                padButtonRepeatStates[lbl_8034757C].repeatPulseCount = 0;
                work->turnRequest = 2;
            }
            break;
        } else if (buttons & 2) {
            if (selected != 0) {
                sndPlaySequence(0, 1, 15);
                padButtonRepeatStates[lbl_8034757C].repeatPulseCount = 0;
                work->turnRequest = 1;
            }
            break;
        }
        buttons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        if (buttons & 0x100) {
            if (work->actionAvailability[selected] != 0) {
                bSelectCommandWheelAction(selected);
                sndPlaySequence(0, 1, 2);
            } else {
                sndPlaySequence(0, 1, 3);
            }
            break;
        }
        if (buttons & 0x200) {
            for (index = lbl_80347330; index > 0;) {
                index--;
                if (!(lbl_80309DE4[index]->statusFlags & 0x6D00)) {
                    lbl_80347338 = 4;
                    task->state = 4;
                    sndPlaySequence(0, 1, 15);
                    break;
                }
            }
            break;
        }
        if (buttons & 0x400) {
            task->partyStatus->showAllMembers = 1;
            task->state = 6;
            sndPlaySequence(0, 1, 6);
        }
        if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x800) {
            ownedElementMask = inventoryGetOwnedItemMask();
            lbl_80346BFC = ownedElementMask;
            if (ownedElementMask != 0) {
                currentElement = lbl_80309DE4[lbl_80347330]->weaponElement;
                lbl_80346BF8 = currentElement;
                index = currentElement;
                do {
                    index++;
                    if (index > 5) index = 0;
                    /* [V] slw uses the low six count bits, yielding zero
                     * when bit 5 is set, including negative byte values. */
                } while (!(ownedElementMask & ((index & 32) ? 0U : (1U << (index & 31)))));
                if (index != currentElement) {
                    lbl_80346BF8 = index;
                    sndPlaySequence(0, 1, 0);
                    lbl_80309DE4[lbl_80347330]->weaponElement = lbl_80346BF8;
                    task->partyStatus->rows[lbl_80347330].weaponElement = lbl_80346BF8;
                    sndPlaySequence(0, 1, 22);
                }
            }
        }
        break;
    case 6:
        if (padButtonRepeatStates[lbl_8034757C].pressedButtons != 0) {
            task->state = 2;
            task->partyStatus->showAllMembers = 0;
            sndPlaySequence(0, 1, 7);
        }
        break;
    case 4:
        task->wheel->showArrows = 0;
        break;
    case 5:
        task->state = 4;
        break;
    case 7:
        task->flags |= 0x40;
        if (lbl_80346C14 != 0) {
            memFree(lbl_80346C14);
            lbl_80346C14 = 0;
        }
        lbl_80347318 = 0;
        bHudCloseCommandWheel();
        bHudClosePartyStatus();
        break;
    }
}
