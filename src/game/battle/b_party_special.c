#include "game/battle/b_party_special.h"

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



/* NON_MATCHING: bPartyActorRunPartySpecial - pass 1: two attempts leave a different intermediate register for the signed targetSlot load; all states reviewed. */
void bPartyActorRunPartySpecial(UnkTask *task) {
    s16 actorSlot;
    s16 savedEffectAmount;
    s8 targetSlot;
    bPartyAbilityTaskWorkView *actorWork;
    bPartyAbilityPlaybackView *playback;

    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    targetSlot = (s8) lbl_80309174[actorSlot].targetSlot;
    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 1;
        }
        break;
    case 1:
        if (bPollActorActionReady(0, 0) != 0 && bPollActorActionReady(1, 0) != 0 &&
            bPollActorActionReady(2, 0) != 0 && bPollActorActionReady(3, 0) != 0 &&
            bTryDispatchActorAction(actorSlot, targetSlot) != 0) {
            savedEffectAmount = actorWork->pendingEffectAmount;
            actorWork->pendingEffectAmount = lbl_80347390->currentSpirit;
            lbl_80309174[actorSlot].reservedCost = 0;
            bApplyActorCommand(actorSlot, 0, 0x64);
            actorWork->pendingEffectAmount = savedEffectAmount;
            bChangeActorActionState(actorSlot, 0xC);
            playback = &lbl_80309730[actorSlot];
            playback->targetSlot = targetSlot;
            playback->actionId = 0x3D;
            task->unk19[0] = 0xB;
        }
        break;
    case 11:
        if (bPollActorActionReady(actorSlot, 0xC) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 0xC;
        }
        break;
    case 12:
        if (bPollActorActionReady(0, 0x16) != 0 && bPollActorActionReady(1, 0x16) != 0 &&
            bPollActorActionReady(2, 0x16) != 0 && bPollActorActionReady(3, 0x16) != 0) {
            actorWork->commandFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}
