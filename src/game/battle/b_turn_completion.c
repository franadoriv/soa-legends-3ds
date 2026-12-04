#include "game/battle/b_turn_completion.h"

extern s32 bIsPresentationWorkIdle(void);
extern s32 bTryCleanupReleasedMldResources(void);
extern s32 battleIsSlotActive(s8);
extern void bUpdateLowHpFlag(s16);
extern void bSetActorIdleState(s16, s32);
extern void bClearActorGridFootprint(s32);

void bUpdateTurnCompletionPhase(void)
{
    s32 actorSlot;
    s32 activeSides;
    switch (lbl_80347338) {
    case 0:
        if (lbl_80347378 != 0) {
            return;
        }
        if (lbl_80347376 != 0) {
            return;
        }
        if (lbl_80347374 != 0) {
            return;
        }
        if (bIsPresentationWorkIdle() != 1) {
            return;
        }
        for (actorSlot = 0; actorSlot <= 11; actorSlot++) {
            if (battleIsSlotActive((s8)actorSlot)) {
                bTurnCompletionActorStatsView *actor;
                lbl_80309730[actorSlot].targetSlot = actorSlot;
                lbl_80309730[actorSlot].idleTargetSlot = actorSlot;
                bUpdateLowHpFlag((s8)actorSlot);
                bSetActorIdleState((s16)actorSlot, 0);
                lbl_80309730[actorSlot].hitResult = -1;
                lbl_80309174[actorSlot].hitResult = -1;
                actor = (bTurnCompletionActorStatsView *)lbl_80309DE4[actorSlot];
                if (actor->currentMp > actor->maximumMp) {
                    actor->currentMp = actor->maximumMp;
                }
            }
        }
        bTryCleanupReleasedMldResources();
        lbl_80347338 = 1;
        break;
    }
    actorSlot = 0;
    activeSides = 0;
    for (; actorSlot <= 3; actorSlot++) {
        if (battleIsSlotActive((s8)actorSlot)) {
            activeSides = 1;
            break;
        }
    }
    for (actorSlot = 4; actorSlot <= 11; actorSlot++) {
        if (battleIsSlotActive((s8)actorSlot)) {
            activeSides += 2;
            break;
        }
    }
    switch (activeSides) {
    case 2:
        {
            UnkTask *task = lbl_80309700[lbl_80347334];
            if (task != 0) {
                if (((bTurnCompletionWorkView *)task->unk24)->flags & 0x10) {
                    lbl_8034733C = 9;
                    lbl_80347338 = 0;
                } else {
                    lbl_8034733C = 8;
                    lbl_80347338 = 0;
                }
            } else {
                lbl_8034733C = 8;
                lbl_80347338 = 0;
            }
        }
        break;
    case 1:
        lbl_8034733C = 7;
        lbl_80347338 = 0;
        break;
    default:
        {
            bTurnCompletionActorStatsView *actor;
            s8 currentActorSlot;
            currentActorSlot = lbl_80347334;
            actor = (bTurnCompletionActorStatsView *)lbl_80309DE4[currentActorSlot];
            if (actor != 0 && !(actor->statusFlags & 0x100) &&
                (((bTurnCompletionWorkView *)lbl_80309700[currentActorSlot]->unk24)->flags & 0x10)) {
                if (currentActorSlot <= 3) {
                    lbl_8034733C = 9;
                    lbl_80347338 = 0;
                    return;
                }
                bClearActorGridFootprint(currentActorSlot);
                lbl_80309700[lbl_80347334]->unk18 |= 0x40;
                lbl_80309700[lbl_80347334] = 0;
                for (actorSlot = 4; actorSlot <= 11; actorSlot++) {
                    if (battleIsSlotActive((s8)actorSlot)) {
                        break;
                    }
                }
                /* [V] Both scan exits reach these writes, then advance
                 * the queue; the complete reference has no return here. */
                lbl_8034733C = 7;
                lbl_80347338 = 0;
            }
            lbl_80347335++;
            if (lbl_80347335 >= 12) {
                lbl_8034733C = 6;
                lbl_80347338 = 0;
            } else if (lbl_803092F4[lbl_80347335] == -1) {
                lbl_8034733C = 6;
                lbl_80347338 = 0;
            } else {
                lbl_8034733C = 3;
                lbl_80347338 = 0;
            }
        }
        break;
    }
}
