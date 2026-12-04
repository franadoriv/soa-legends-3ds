#include "game/battle/b_action_preparation.h"
#include "game/battle/battle_action_helpers.h"
#include "game/battle/b_actor_behavior.h"
#include "game/battle/b_actor_responses_and_model_effects.h"

extern bActionPreparationActorStateView lbl_80309730[12];
extern battleActorStats *lbl_80309DE4[12];
extern bActionBannerStateView *lbl_80347320;
extern s8 lbl_803092F4[12];
extern s8 lbl_80347334, lbl_80347335;
extern s32 lbl_80347338, lbl_8034733C, lbl_80347348;
extern s16 lbl_80347374;

/* NON_MATCHING: bUpdateActionPreparationPhase - Two typed cursor/indexed forms retain different actorStats/statusFlags registers and reset-loop scheduling. */
void bUpdateActionPreparationPhase(void)
{
    s32 currentActorSlot = lbl_80347334;
    s32 selectedActorSlot;
    s32 targetSlot;
    s32 actorSlot;
    battleActorStats *actorStats;
    u32 statusFlags;

    switch (lbl_80347338) {
    case 0:
        selectedActorSlot = lbl_803092F4[lbl_80347335];
        if (selectedActorSlot == -1) {
            lbl_8034733C = 6;
            lbl_80347338 = 0;
            return;
        }
        lbl_80347334 = selectedActorSlot;
        if (battleIsSlotActive((s8)selectedActorSlot) == 0) {
            lbl_8034733C = 5;
            lbl_80347338 = 0;
            return;
        }
        actorStats = lbl_80309DE4[selectedActorSlot];
        statusFlags = actorStats->statusFlags;
        if (statusFlags & 0x6500) {
            lbl_8034733C = 5;
            lbl_80347338 = 0;
            return;
        }
        if (lbl_80309174[selectedActorSlot].commandKind == 11) {
            lbl_8034733C = 5;
            lbl_80347338 = 0;
            return;
        }
        if (statusFlags & 0x02000000) {
            actorStats->statusFlags = statusFlags & ~0x02000000;
            lbl_8034733C = 5;
            lbl_80347338 = 0;
            return;
        }
        targetSlot = lbl_80309174[selectedActorSlot].targetSlot;
        if (targetSlot == -1 || battleIsSlotActive((s8)targetSlot) != 0) {
            targetSlot = selectedActorSlot;
        }
        lbl_80309730[selectedActorSlot].targetSlot = targetSlot;
        if (lbl_80347374 & (1u << selectedActorSlot)) {
            return;
        }
        if (selectedActorSlot < 4) {
            ((bActionPreparationWorkView *)lbl_80309700[selectedActorSlot]->unk24)->savedCallback = bPartyActorDispatchSelectedCommand;
        } else {
            ((bActionPreparationWorkView *)lbl_80309700[selectedActorSlot]->unk24)->savedCallback = bEnemyActorDispatchSelectedCommand;
        }
        for (actorSlot = 0; actorSlot < 12; actorSlot++) {
            UnkTask *actorTask = lbl_80309700[actorSlot];
            bActionPreparationCommandView *commandPlan = &((bActionPreparationCommandView *)lbl_80309174)[actorSlot];
            bActionPreparationActorStateView *actionState = &lbl_80309730[actorSlot];
            commandPlan->counterattackPending = 0;
            commandPlan->responseTargetSlot = -1;
            actionState->counterattackPending = 0;
            commandPlan->responseMode = 0xFF;
            actionState->responseTargetSlot = -1;
            commandPlan->inflictedEffect = -1;
            actionState->responseMode = 0xFF;
            if (actorTask != 0) {
                ((bActionPreparationWorkView *)actorTask->unk24)->behaviorState = 0;
            }
        }
        lbl_80347338 = 1;
        ((bActionPreparationWorkView *)lbl_80309700[selectedActorSlot]->unk24)->actionFlags = 0;
        bActorSetOtherResumeTargetCallbacks(selectedActorSlot);
        return;
    case 1:
        {
            UnkTask *actorTask = lbl_80309700[currentActorSlot];
            switch (((bActionPreparationWorkView *)actorTask->unk24)->actionFlags & 0x13) {
            case 1:
                lbl_80347338 = 2;
                bActorQueueOtherActionResponses(currentActorSlot);
                ((bActionPreparationWorkView *)lbl_80309700[currentActorSlot]->unk24)->actionFlags &= ~0x13;
                return;
            case 2:
            case 3:
                lbl_8034733C = 5;
                lbl_80347338 = 0;
                ((bActionPreparationWorkView *)actorTask->unk24)->actionFlags &= ~0x13;
                return;
            }
        }
        break;
    case 2:
        lbl_80347320->state = 0;
        lbl_80347348 = 0;
        lbl_8034733C = 4;
        lbl_80347338 = 0;
        break;
    }
}
