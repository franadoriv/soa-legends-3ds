#include "game/battle/b_party_ability.h"
#include "game/battle/b_party_random_special.h"
#include "game/battle/b_combat_status.h"
#include "game/battle/b_actor_command.h"
#include "game/battle/b_presentation_wait.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#endif

/* These headers' global table views conflict with battle/b_party_special.h. */
extern s32 bPollActorActionReady(s32, u32);
extern s32 bTryDispatchActorAction(s32, s32);
extern void bSetActorIdleState(s32, s32);
extern void bChangeActorActionState(s16, s32);
extern void bPartyActorAcquireResumeTarget(UnkTask *);

/* NON_MATCHING: bPartyActorUseAbility - two forms retain different target-load and action/parameter register scheduling; all five states and signed narrowing reviewed. */
void bPartyActorUseAbility(UnkTask *task)
{
    s16 savedEffectAmount;
    s32 actorSlot;
    s8 targetSlot;
    const bPartyAbilityDefinitionView *abilityDefinition;
    bPartyAbilityTaskWorkView *actorWork;
    bPartyAbilitySelectionView *selectedCommand;
    s16 *selectedAbilityId;
    bPartyAbilityActorView *actorStats;
    bPartyAbilityPlaybackView *playback;

    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    targetSlot = (s8)lbl_80309174[actorSlot].targetSlot;
    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0x16) != 0) {
            bSetActorIdleState(actorSlot, 0);
            task->unk19[0] = 1;
            if (lbl_80309174[actorSlot].actionId == 0x77) {
                bPartyActorSelectRandomLearnedSpecial(actorSlot);
                lbl_80309174[actorSlot].reservedCost = 0;
            }
        }
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 0) != 0 && bTryDispatchActorAction(actorSlot, targetSlot) != 0) {
            savedEffectAmount = actorWork->pendingEffectAmount;
            selectedCommand = &lbl_80309174[actorSlot];
            abilityDefinition = &lbl_802C4BF0[(u8)selectedCommand->actionId];
            actorWork->pendingEffectAmount = selectedCommand->reservedCost;
            selectedCommand->reservedCost = 0;
            selectedAbilityId = &selectedCommand->actionId;
            bApplyActorCommand(actorSlot, 0, 0x64);
            actorWork->pendingEffectAmount = savedEffectAmount;
            if (abilityDefinition->effectMode == 0) {
                switch (abilityDefinition->effectKind) {
                case 0:
                case 4:
                case 0x11:
                    actorStats = lbl_80309DE4[actorSlot];
                    if (actorStats->actionFlags & 0x10) {
                        actorStats->actionFlags |= 0x20;
                    } else {
                        actorStats->actionFlags |= 0x10;
                    }
                    break;
                case 0x1F:
                case 0x20:
                    actorStats = lbl_80309DE4[actorSlot];
                    if (actorStats->actionFlags & 4) {
                        actorStats->actionFlags |= 8;
                    } else {
                        actorStats->actionFlags |= 4;
                    }
                    break;
                case 0x12:
                case 0x13:
                case 0x14:
                case 0x15:
                case 0x16:
                    actorStats = lbl_80309DE4[actorSlot];
                    if (actorStats->actionFlags & 0x40) {
                        actorStats->actionFlags |= 0x80;
                    } else {
                        actorStats->actionFlags |= 0x40;
                    }
                    break;
                }
                actorStats = lbl_80309DE4[actorSlot];
#ifdef PORT_GUEST
                if (!port_cheat(PORT_CHEAT_MAGIC))
#endif
                actorStats->charges--;
            }
            bChangeActorActionState(actorSlot, 0xC);
            playback = &lbl_80309730[actorSlot];
            playback->targetSlot = targetSlot;
            playback->actionId = *selectedAbilityId;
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
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            abilityDefinition = &lbl_802C4BF0[(u8)lbl_80309174[actorSlot].actionId];
            if ((actorSlot != targetSlot && abilityDefinition->targetMode != 2) || bIsPresentationWorkIdle() == 1) {
                bUpdateLowHpFlag(actorSlot);
                bSetActorIdleState(actorSlot, 0);
                task->unk19[0] = 0xD;
            }
        }
        break;
    case 13:
        if (bIsPresentationWorkIdle() == 1 && bPollActorActionReady(actorSlot, 0) != 0) {
            actorWork->commandFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bPartyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
            lbl_80309DE4[actorSlot]->statusFlags &= ~0x400000U;
        }
        break;
    }
}
