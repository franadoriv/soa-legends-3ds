#include "game/battle/b_target_selection.h"
#include "game/battle/battle_setup.h"
#include "game/battle/battle_action_helpers.h"
#include "game/system/pad_button_repeat.h"
#include "game/memory.h"
#include "game/system/game_state.h"

extern bTargetSelectionActionView lbl_80309174[];
extern battleActorStats *lbl_80309DE4[];
extern bTargetSelectionItemView lbl_802C7C34[];
extern bTargetSelectionResourceView *lbl_80347390;
extern UnkTask *lbl_80347304, *lbl_80347308, *lbl_80347314, *lbl_80347318;
extern s32 lbl_8034730C, lbl_80347310, lbl_80347324, lbl_80347328;
extern s32 lbl_80347330, lbl_80347338, lbl_8034757C;
extern s8 bGetActorSelectedActionEffect(s16);
extern void bRequestCloseCommandMenuTask(UnkTask *);
extern u32 sndPlaySequence(s32, s8, s8);

/* [V] Batch 44 assigns four bytes (including the first symbol's padding)
 * and eight bytes respectively; accesses use signed byte selectors.
 * Tentative definitions are emitted in reverse order by this compiler. */
s8 bEnemyTargetSlots[8];
s8 bPartyTargetSlots[4];

/* [V] The reference keeps the call from bSelectPartyTargetTask out of line. */
#pragma dont_inline on

/* NON_MATCHING: bGetInitialPartyTargetIndex - pass 1: after two attempts, map comparisons use different small-data addressing and a branchless final equality; signed selection and every switch path reviewed. */
s8 bGetInitialPartyTargetIndex(s32 actorSlot)
{
    s32 targetSlot;
    s32 partySlot;
    s8 effectKind;
    battleActorStats **actorCursor;

    effectKind = bGetActorSelectedActionEffect((s16)actorSlot);
    targetSlot = actorSlot;
    switch (effectKind) {
    case 0x1D:
    case 0x1E:
        for (partySlot = 0, actorCursor = lbl_80309DE4; partySlot <= 3; partySlot++, actorCursor++) {
            if (*actorCursor != 0 && ((*actorCursor)->statusFlags & 0x85E80)) {
                targetSlot = partySlot;
                break;
            }
        }
        break;
    case 0x1B:
    case 0x1C:
    case 0x2F:
        for (partySlot = 0, actorCursor = lbl_80309DE4; partySlot <= 3; partySlot++, actorCursor++) {
            if (*actorCursor != 0 && ((*actorCursor)->statusFlags & 0x2100)) {
                targetSlot = partySlot;
                break;
            }
        }
        break;
    }
    if (bPartyTargetSlots[0] == targetSlot) return 0;
    if (bPartyTargetSlots[1] == targetSlot) return 1;
    if (bPartyTargetSlots[2] == targetSlot) return 2;
    if (bPartyTargetSlots[3] == targetSlot) return 3;
    return 0;
}

/* [V] The six expanded cancellation paths read the original pending byte
 * before dispatching on the current global record, then clear that byte.
 * In case 1, r5 is inherited from that load at the case 2/8 fallthrough. */
#define RESTORE_PENDING(index) \
    do { \
        u8 *reservedCostField = &lbl_80309174[index].reservedCost; \
        u8 reservedCost = *reservedCostField; \
        if ((s8)reservedCost > 0) { \
            s32 currentActorSlot = lbl_80347330; \
            switch (lbl_80309174[currentActorSlot].actionKind) { \
            case 5: { \
                s16 itemId = lbl_80309174[currentActorSlot].actionId; \
                if (itemId != -1) { \
                    s32 itemIndex = itemId - 0xF0; \
                    bTargetSelectionItemView *itemDefinition = &lbl_802C7C34[itemIndex]; \
                    if (itemDefinition->consumesOnUse != 0) { \
                        battleAddItem(itemId); \
                    } \
                } \
                break; \
            } \
            case 1: \
                lbl_80309DE4[index]->currentMp++; \
                /* fallthrough */ \
            case 8: \
            case 2: \
                lbl_80347390->availableSpirit += (s8)reservedCost; \
                break; \
            } \
            *reservedCostField = 0; \
        } \
    } while (0)

/* [V] The reference retains the four-entry initialization loop. */
#pragma opt_unroll_loops off

/* NON_MATCHING: bSelectPartyTargetTask - pass 1: after two attempts, setup/refund register allocation and load scheduling differ; all state and signed-byte paths reviewed. */
void bSelectPartyTargetTask(UnkTask *task)
{
    s32 actorSlot = lbl_80347330;
    s32 actionKind = lbl_80309174[actorSlot].actionKind;
    bTargetSelectionWork *selectionWork;
    s32 partySlot;
    s32 targetCount;
    s32 noActivePartySlotsRemaining;
    s8 *targetSlotCursor;
    bTargetSelectionPartyView *partyState;
    u32 pressedButtons;

    switch (task->unk19[0]) {
    case 0:
        lbl_80347324 = 1;
        task->unk19[0] = 2;
        selectionWork = fn_801E1C7C(sizeof(*selectionWork));
        task->unk24 = selectionWork;
        bEnemyTargetSlots[0] = -1;
        bEnemyTargetSlots[1] = -1;
        bEnemyTargetSlots[2] = -1;
        bEnemyTargetSlots[3] = -1;
        targetSlotCursor = bPartyTargetSlots;
        targetCount = 0;
        partyState = (bTargetSelectionPartyView *)(&gameState);
        for (partySlot = 0; partySlot <= 3; partySlot++) {
            if (partyState->partyMembers[partySlot] != -1) {
                *targetSlotCursor = partySlot;
                targetCount++;
                targetSlotCursor++;
            }
        }
        selectionWork->targetCount = targetCount;
        selectionWork->selectedTargetIndex = bGetInitialPartyTargetIndex(actorSlot);
        return;
    case 2:
        selectionWork = task->unk24;
        if ((s8)selectionWork->targetCount > 1) {
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 8) {
                selectionWork->selectedTargetIndex--;
                sndPlaySequence(0, 1, 0);
            }
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 4) {
                selectionWork->selectedTargetIndex++;
                sndPlaySequence(0, 1, 0);
            }
        }
        if ((s8)selectionWork->selectedTargetIndex < 0) {
            selectionWork->selectedTargetIndex = selectionWork->targetCount - 1;
        }
        if ((s8)selectionWork->selectedTargetIndex >= (s8)selectionWork->targetCount) {
            selectionWork->selectedTargetIndex = 0;
        }
        pressedButtons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        lbl_80347328 = bPartyTargetSlots[(s8)selectionWork->selectedTargetIndex];
        if (pressedButtons & 0x100) {
            switch (actionKind) {
            case 1:
                bRequestCloseCommandMenuTask(lbl_80347314);
                break;
            case 5:
                bRequestCloseCommandMenuTask(lbl_80347308);
                break;
            case 2:
                if (lbl_80347304 != 0) {
                    bRequestCloseCommandMenuTask(lbl_80347304);
                }
                break;
            }
            lbl_80347328 = -1;
            lbl_80347338 = 3;
            lbl_80309174[actorSlot].targetSlot = bPartyTargetSlots[(s8)selectionWork->selectedTargetIndex];
            bRequestCloseCommandMenuTask(task);
            sndPlaySequence(0, 1, 2);
            return;
        }
        if (pressedButtons & 0x200) {
            switch (actionKind) {
            case 1:
                RESTORE_PENDING(actorSlot);
                lbl_80347314->unk19[0] = 2;
                break;
            case 5:
                RESTORE_PENDING(actorSlot);
                lbl_80347308->unk19[0] = 3;
                break;
            case 2:
                RESTORE_PENDING(actorSlot);
                lbl_80347304->unk19[0] = 2;
                break;
            }
            actorSlot = lbl_80347330;
            lbl_80347328 = -1;
            noActivePartySlotsRemaining = 1;
            for (; actorSlot <= 3; actorSlot++) {
                if (actorSlot == 3) {
                    noActivePartySlotsRemaining = 1;
                }
                if (battleIsSlotActive((s8)actorSlot) != 0) {
                    noActivePartySlotsRemaining = 0;
                    break;
                }
            }
            lbl_80347324 = noActivePartySlotsRemaining;
            task->unk18 |= 0x40;
            lbl_8034730C = 0;
            return;
        }
        return;
    case 7:
        noActivePartySlotsRemaining = 1;
        for (; actorSlot <= 3; actorSlot++) {
            if (actorSlot == 3) {
                noActivePartySlotsRemaining = 1;
            }
            if (battleIsSlotActive((s8)actorSlot) != 0) {
                noActivePartySlotsRemaining = 0;
                break;
            }
        }
        lbl_80347324 = noActivePartySlotsRemaining;
        task->unk18 |= 0x40;
        lbl_8034730C = 0;
        break;
    }
}

/* NON_MATCHING: bSelectEnemyTargetTask - pass 1: after two attempts, initialization dispatch and refund load scheduling differ; all state and signed-byte paths reviewed. */
void bSelectEnemyTargetTask(UnkTask *task)
{
    s32 actorSlot = lbl_80347330;
    s32 actionKind = lbl_80309174[actorSlot].actionKind;
    bTargetSelectionWork *selectionWork;
    s32 enemySlot;
    s32 targetCount;
    s32 noActivePartySlotsRemaining;
    s32 nextPartySlot;
    s8 *targetSlotCursor;
    s8 rememberedTargetSlot;
    s8 selectedTargetIndex;
    u32 pressedButtons;

    switch (task->unk19[0]) {
    case 0:
        lbl_80347324 = 1;
        task->unk19[0] = 2;
        selectionWork = fn_801E1C7C(sizeof(*selectionWork));
        task->unk24 = selectionWork;
        targetSlotCursor = bEnemyTargetSlots;
        bEnemyTargetSlots[0] = -1;
        bEnemyTargetSlots[1] = -1;
        bEnemyTargetSlots[2] = -1;
        bEnemyTargetSlots[3] = -1;
        bEnemyTargetSlots[4] = -1;
        bEnemyTargetSlots[5] = -1;
        bEnemyTargetSlots[6] = -1;
        bEnemyTargetSlots[7] = -1;
        targetCount = 0;
        for (enemySlot = 4; enemySlot <= 0xB; enemySlot++) {
            if (battleIsSlotActive((s8)enemySlot) != 0) {
                *targetSlotCursor++ = enemySlot;
                targetCount++;
            }
        }
        selectionWork->targetCount = targetCount;
        switch (actionKind) {
        case 1:
        case 2:
            rememberedTargetSlot = lbl_80309174[actorSlot].abilityTargetSlot;
            break;
        case 5:
            rememberedTargetSlot = lbl_80309174[actorSlot].previousItemTargetSlot;
            break;
        default:
            rememberedTargetSlot = lbl_80309174[actorSlot].previousActionTargetSlot;
            break;
        }
        if (bEnemyTargetSlots[0] == rememberedTargetSlot) selectedTargetIndex = 0;
        else if (bEnemyTargetSlots[1] == rememberedTargetSlot) selectedTargetIndex = 1;
        else if (bEnemyTargetSlots[2] == rememberedTargetSlot) selectedTargetIndex = 2;
        else if (bEnemyTargetSlots[3] == rememberedTargetSlot) selectedTargetIndex = 3;
        else if (bEnemyTargetSlots[4] == rememberedTargetSlot) selectedTargetIndex = 4;
        else if (bEnemyTargetSlots[5] == rememberedTargetSlot) selectedTargetIndex = 5;
        else if (bEnemyTargetSlots[6] == rememberedTargetSlot) selectedTargetIndex = 6;
        else if (bEnemyTargetSlots[7] == rememberedTargetSlot) selectedTargetIndex = 7;
        else selectedTargetIndex = 0;
        selectionWork->selectedTargetIndex = selectedTargetIndex;
        return;
    case 2:
        selectionWork = task->unk24;
        if ((s8)selectionWork->targetCount > 1) {
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 8) {
                sndPlaySequence(0, 1, 0);
                selectionWork->selectedTargetIndex--;
            }
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 4) {
                sndPlaySequence(0, 1, 0);
                selectionWork->selectedTargetIndex++;
            }
        }
        if ((s8)selectionWork->selectedTargetIndex < 0) {
            selectionWork->selectedTargetIndex = selectionWork->targetCount - 1;
        }
        if ((s8)selectionWork->selectedTargetIndex >= (s8)selectionWork->targetCount) {
            selectionWork->selectedTargetIndex = 0;
        }
        pressedButtons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        lbl_80347328 = bEnemyTargetSlots[(s8)selectionWork->selectedTargetIndex];
        if (pressedButtons & 0x100) {
            switch (actionKind) {
            case 3:
                if (lbl_80309DE4[actorSlot]->traitFlags & 0x40) {
                    lbl_80309174[actorSlot].actionId = 0;
                } else {
                    lbl_80309174[actorSlot].actionId = 1;
                }
                break;
            case 1:
                bRequestCloseCommandMenuTask(lbl_80347314);
                break;
            case 5:
                bRequestCloseCommandMenuTask(lbl_80347308);
                break;
            case 2:
                if (lbl_80347304 != 0) {
                    bRequestCloseCommandMenuTask(lbl_80347304);
                }
                break;
            }
            lbl_80347338 = 3;
            lbl_80309174[actorSlot].targetSlot = bEnemyTargetSlots[(s8)selectionWork->selectedTargetIndex];
            lbl_80347328 = -1;
            bRequestCloseCommandMenuTask(task);
            sndPlaySequence(0, 1, 2);
            return;
        }
        if (pressedButtons & 0x200) {
            switch (actionKind) {
            case 3:
                lbl_80347318->unk19[0] = 2;
                break;
            case 1:
                lbl_80347314->unk19[0] = 2;
                RESTORE_PENDING(actorSlot);
                break;
            case 5:
                lbl_80347308->unk19[0] = 3;
                RESTORE_PENDING(actorSlot);
                break;
            case 2:
                lbl_80347304->unk19[0] = 2;
                RESTORE_PENDING(actorSlot);
                break;
            }
            nextPartySlot = lbl_80347330;
            lbl_80347328 = -1;
            noActivePartySlotsRemaining = 1;
            for (; nextPartySlot <= 3; nextPartySlot++) {
                if (nextPartySlot == 3) {
                    noActivePartySlotsRemaining = 1;
                }
                if (battleIsSlotActive((s8)nextPartySlot) != 0) {
                    noActivePartySlotsRemaining = 0;
                    break;
                }
            }
            lbl_80347324 = noActivePartySlotsRemaining;
            task->unk18 |= 0x40;
            lbl_80347310 = 0;
            return;
        }
        return;
    case 7:
        noActivePartySlotsRemaining = 1;
        for (; actorSlot <= 3; actorSlot++) {
            if (actorSlot == 3) {
                noActivePartySlotsRemaining = 1;
            }
            if (battleIsSlotActive((s8)actorSlot) != 0) {
                noActivePartySlotsRemaining = 0;
                break;
            }
        }
        lbl_80347324 = noActivePartySlotsRemaining;
        task->unk18 |= 0x40;
        lbl_80347310 = 0;
        break;
    }
}

#undef RESTORE_PENDING
