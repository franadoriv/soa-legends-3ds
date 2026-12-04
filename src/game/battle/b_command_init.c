#include "game/battle/b_command_init.h"

extern void fadeSetTransparent(void);
extern void fadeRequestTaskStop(void);
extern void bHudCreateSpiritGaugeAndActorMarkers(void);
extern void *fn_801E1C7C(u32);

/* NON_MATCHING: bInitBattleCommandState - Reset-base setup has one extra move and reordered address loads; identical state is reached before the first row store, with all calls and remaining instructions verified. */
void bInitBattleCommandState(void)
{
    bCommandSelectionActionStateView *actionStateCursor;
    bCommandSelectionPlanView *actionPlanCursor;
    s32 actorSlot;
    if (lbl_80347508 == 1) {
        return;
    }
    fadeSetTransparent();
    fadeRequestTaskStop();
    if (lbl_80347344 == 0) {
        lbl_8034733C = 2;
        lbl_80347338 = 0;
    } else {
        lbl_8034733C = 1;
        lbl_80347338 = 0;
    }
    bHudCreateSpiritGaugeAndActorMarkers();
    lbl_80347330 = 0;
    lbl_8034732C = 0;
    lbl_80347328 = -1;
    lbl_80347334 = 0;
    lbl_80347378 = 0;
    lbl_80347376 = 0;
    lbl_80347374 = 0;
    lbl_80347340 = 1;
    lbl_80347320 = fn_801E1C7C(0x1C);
    actorSlot = 0;
    actionPlanCursor = lbl_80309174;
    actionStateCursor = lbl_80309730;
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
