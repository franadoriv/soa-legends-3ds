#include "game/battle/b_command_selection.h"

extern void bCreateCommandMenu(void);
extern void bRequestCloseAllCommandMenus(void);
extern void bSelectAvailableCommandActor(void);

/* NON_MATCHING: bUpdateCommandSelectionPhase - Reset-base setup has one extra move and reordered address loads; all registers agree before the first store, and all other instructions and complete call context are verified. */
void bUpdateCommandSelectionPhase(void)
{
    s32 statusFlags;
    bCommandSelectionPartyView *partyCursor;
    bCommandSelectionActorStatsView **actorStatsCursor;
    bCommandSelectionPlanView *actionPlan;
    switch (lbl_80347338) {
    case 0:
        {
            bCommandSelectionPlanView *actionPlanCursor;
            bCommandSelectionActionStateView *actionStateCursor;
            s32 actorSlot;
            actionStateCursor = lbl_80309730;
            actorSlot = 0;
            actionPlanCursor = lbl_80309174;
            do {
                actionPlanCursor->actionKind = -1;
                actionPlanCursor->targetSlot = actorSlot;
                actionPlanCursor->actionId = -1;
                actionStateCursor->targetSlot = actorSlot;
                actionPlanCursor->reservedCost = 0;
                actionPlanCursor->unkE = 0;
                actionStateCursor->hitResult = -1;
                actionPlanCursor++;
                actionStateCursor++;
                actorSlot++;
            } while (actorSlot < 12);
        }
        lbl_80347330 = 0;
        lbl_8034732C = 0;
        bCreateCommandMenu();
        partyCursor = (bCommandSelectionPartyView *)((u32)&gameState + (u32)lbl_80347330);
        actorStatsCursor = &lbl_80309DE4[lbl_80347330];
        actionPlan = &lbl_80309174[lbl_80347330];
        for (;;) {
            if (partyCursor->partyMembers[0] == -1) {
                lbl_8034733C = 2;
                lbl_80347338 = 0;
                bRequestCloseAllCommandMenus();
                return;
            }
            statusFlags = (*actorStatsCursor)->statusFlags;
            if (!(statusFlags & 0x6D00)) {
                break;
            }
            if (statusFlags & 0x800) {
                actionPlan->actionKind = 3;
                actionPlan->targetSlot = -1;
            }
            lbl_80347330 = (s32)((u32)lbl_80347330 + 1);
            lbl_8034732C = (s32)((u32)lbl_8034732C + 1);
            partyCursor = (bCommandSelectionPartyView *)((u32)partyCursor + sizeof(partyCursor->partyMembers[0]));
            actorStatsCursor++;
            actionPlan++;
        }
        lbl_80347338 = 2;
        break;
    case 4:
        if (lbl_80347330 > 0) {
            lbl_80347330 = (s32)((u32)lbl_80347330 - 1);
            lbl_8034732C = (s32)((u32)lbl_8034732C - 1);
        }
        /* [V] The reference forms the address before testing a negative
         * index. Word arithmetic retains it without C pointer underflow. */
        actorStatsCursor = (bCommandSelectionActorStatsView **)((u32)lbl_80309DE4 +
            (u32)lbl_80347330 * sizeof(*lbl_80309DE4));
        for (;;) {
            if (lbl_80347330 < 0) {
                lbl_80347330 = 0;
                lbl_8034732C = 0;
                break;
            }
            if (!((*actorStatsCursor)->statusFlags & 0x6D00)) {
                break;
            }
            lbl_80347330 = (s32)((u32)lbl_80347330 - 1);
            actorStatsCursor = (bCommandSelectionActorStatsView **)((u32)actorStatsCursor - sizeof(*actorStatsCursor));
            lbl_8034732C = (s32)((u32)lbl_8034732C - 1);
        }
        lbl_80347338 = 1;
        bSelectAvailableCommandActor();
        break;
    case 3:
        lbl_80347338 = 1;
        lbl_80347330 = (s32)((u32)lbl_80347330 + 1);
        lbl_8034732C = (s32)((u32)lbl_8034732C + 1);
        /* fallthrough */
    case 1:
        bSelectAvailableCommandActor();
        break;
    case 5:
        lbl_8034733C = 2;
        lbl_80347338 = 0;
        bRequestCloseAllCommandMenus();
        break;
    }
}
