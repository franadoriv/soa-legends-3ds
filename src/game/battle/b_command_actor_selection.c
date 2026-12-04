#include "game/battle/b_command_actor_selection.h"

/* UNIT_STATUS: Matching */

extern void bRequestCloseAllCommandMenus(void);

void bSelectAvailableCommandActor(void)
{
    bCommandSelectionPartyView *partyCursor;
    bCommandSelectionActorStatsView **actorStatsCursor;
    bCommandSelectionPlanView *actionPlan;
    s32 statusFlags;
    if (lbl_80309174[0].actionKind == 8) {
        lbl_80347330 = (s32)((u32)lbl_80347330 - 1);
        lbl_8034733C = 2;
        lbl_80347338 = 0;
        bRequestCloseAllCommandMenus();
        lbl_80309174[1].actionKind = 11;
        lbl_80309174[2].actionKind = 11;
        lbl_80309174[3].actionKind = 11;
        return;
    }
    if (lbl_80347330 < 0) {
        lbl_80347330 = 0;
        lbl_8034732C = 0;
    }
    partyCursor = (bCommandSelectionPartyView *)((u32)&gameState + (u32)lbl_80347330);
    actorStatsCursor = &lbl_80309DE4[lbl_80347330];
    actionPlan = &lbl_80309174[lbl_80347330];
    for (;;) {
        if (lbl_80347330 > 3) {
            lbl_80347330 = (s32)((u32)lbl_80347330 - 1);
            lbl_8034733C = 2;
            lbl_80347338 = 0;
            bRequestCloseAllCommandMenus();
            return;
        }
        if (partyCursor->partyMembers[0] == -1) {
            lbl_80347330 = (s32)((u32)lbl_80347330 - 1);
            lbl_8034733C = 2;
            lbl_80347338 = 0;
            bRequestCloseAllCommandMenus();
            return;
        }
        statusFlags = (*actorStatsCursor)->statusFlags;
        if (!(statusFlags & 0x6D00)) {
            lbl_80347338 = 2;
            lbl_80347318->unk19[0] = 1;
            return;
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
}
