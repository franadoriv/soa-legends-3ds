#include "game/battle/b_round_order.h"
#include "game/battle/b_mlk_file_utils.h"
#include "game/battle/battle_action_helpers.h"
#include "game/battle/b_battle_calculations.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_battle_test.h"
#endif

/* The service header has an incompatible shared-plan declaration. */
extern s32 bGetActionTurnPriorityClass(s32);
extern s32 rand(void);
extern void qsort(void *, u32, u32, s32 (*)(const void *, const void *));
extern bRoundConsumableItemView lbl_802C7C34[80];
extern battlePartyProperties lbl_8030B4D4;
extern s8 lbl_803092F4[12];
extern s32 lbl_8034732C, lbl_80347344;
extern s8 lbl_80347335;
extern s32 lbl_8034733C, lbl_80347338;

bRoundTurnRank bRoundTurnRanks[12];

static inline bRoundCommandView *plan_rows(void)
{
    return (bRoundCommandView *)lbl_80309174;
}

static inline bRoundActorStatsView *volatile *actor_rows(void)
{
    return (bRoundActorStatsView *volatile *)lbl_80309DE4;
}

/* ORIGINAL_BUG: bPrepareRoundTurnOrder - zero ranks divide sum by zero; duplicate partner insertions can overrun the twelve-entry rank array. */
/* NON_MATCHING: bPrepareRoundTurnOrder - Two typed base/cursor forms retain different flag/reset scheduling, rank construction and register allocation. */
void bPrepareRoundTurnOrder(void)
{
    s32 rowIndex;
    s32 scanIndex;
    s32 firstActorSlot;
    s32 lastActorSlot;
    s32 rankedActorCount;
    s32 totalTurnSpeed;
    s32 speedRandomRange;
    s32 speedRoll;
    s32 actorSlot;
    s32 partnerSlot;
    s32 commandKind;
    bRoundActorStatsView *actorStats;
    bRoundTurnRank *rankEntry;
    bRoundTurnRank *rankEntries;
    bRoundLearnedAbilitiesView *partnerAbilities;
    bRoundCommandView *command;
    bRoundCommandView *commandCursor;
    bRoundActorStatsView *volatile *actorCursor;
    if (!bIsMlkLoaderIdle()) {
        return;
    }
    lbl_8034732C = (s8)lbl_8030B4D4.unk2D4[0];
#ifdef PORT_GUEST
    for (rowIndex = 0; rowIndex <= 3; rowIndex++) { /* the tests' orders (port_battle_test.h) */
        if (!battleIsSlotActive((s8)rowIndex) || !port_battle_order(rowIndex)) continue;
        command = &plan_rows()[rowIndex];
        if (port_battle_order_part(PORT_ORDER_TARGET) == rowIndex) {
            command->commandKind = port_battle_order_part(PORT_ORDER_KIND);
            command->actionId = port_battle_order_part(PORT_ORDER_ACTION);
            command->targetSlot = 4;
        } else {
            command->commandKind = 4;
            command->actionId = -1;
            command->targetSlot = rowIndex;
        }
    }
#endif
    if (plan_rows()[0].commandKind == 8) {
        lbl_80347344 = 2;
    }
    if (lbl_80347344 != 2) {
        commandCursor = &plan_rows()[4];
        actorCursor = &actor_rows()[4];
        for (rowIndex = 4; rowIndex <= 11; rowIndex++, commandCursor++, actorCursor++) {
            if (battleIsSlotActive((s8)rowIndex) && !((*actorCursor)->statusFlags & 0x6500)) {
                commandCursor->commandKind = bAiEvaluateEnemyActionRules(rowIndex);
            }
        }
    } else {
        for (rowIndex = 4; rowIndex <= 11; rowIndex++) {
            plan_rows()[rowIndex].commandKind = 3;
        }
    }
    actorCursor = actor_rows();
    for (rowIndex = 0; rowIndex <= 11; rowIndex++, actorCursor++) {
        if (battleIsSlotActive((s8)rowIndex)) {
            (*actorCursor)->actionHistoryFlags &= 0xFFFD1EFC;
            actorStats = *actorCursor;
            actorStats->unk26 = actorStats->unk24;
            (*actorCursor)->unk24 = 0;
        }
    }
    for (rowIndex = 0; rowIndex < 12; rowIndex++) {
        actorStats = actor_rows()[rowIndex];
        if (actorStats == 0) {
            continue;
        }
        command = &plan_rows()[rowIndex];
        if ((actorStats->statusFlags & 0x800) && plan_rows()[0].commandKind != 8) {
            command->commandKind = 3;
        }
        if (rowIndex <= 3) {
            actorStats->statusFlags &= 0xFFFCFFB3;
            if (actorStats->equipmentStatusFlags & 0x8) {
                actor_rows()[rowIndex]->statusFlags |= 0x8;
            }
            if (actorStats->equipmentStatusFlags & 0x10000) {
                actor_rows()[rowIndex]->statusFlags |= 0x10000;
            }
            if (actorStats->equipmentStatusFlags & 0x4) {
                actor_rows()[rowIndex]->statusFlags |= 0x4;
            }
            if (actorStats->equipmentStatusFlags & 0x10) {
                actor_rows()[rowIndex]->statusFlags |= 0x10;
            }
            if (actorStats->equipmentStatusFlags & 0x40) {
                actor_rows()[rowIndex]->statusFlags |= 0x40;
                for (scanIndex = 0; scanIndex < 16; scanIndex++) {
                    actorStats->effectMultipliers[scanIndex] = 0;
                }
            }
            if (actorStats->equipmentStatusFlags & 0x40000) {
                actor_rows()[rowIndex]->statusFlags |= 0x40000;
                actorStats->hpRegeneration = actorStats->equipmentHpRegeneration;
            }
            if (actorStats->equipmentStatusFlags & 0x20000) {
                actor_rows()[rowIndex]->statusFlags |= 0x20000;
            }
        }
        commandKind = command->commandKind;
        switch ((u32)commandKind) {
        case 3:
            command->roundStartCommandKind = commandKind;
            command->roundStartTargetSlot = command->targetSlot;
            break;
        case 1:
        case 2:
        case 8:
            command->roundStartCommandKind = commandKind;
            command->roundStartActionId = command->actionId;
            command->roundStartTargetSlot = command->targetSlot;
            break;
        case 5:
            command->roundStartCommandKind = commandKind;
            command->roundStartItemId = command->actionId;
            command->roundStartItemTargetSlot = command->targetSlot;
            break;
        case 0:
        case 4:
        case 6:
            command->roundStartCommandKind = commandKind;
            break;
        }
    }
    switch (lbl_80347344) {
    case 0:
        firstActorSlot = 4;
        lastActorSlot = 11;
        break;
    case 2:
        firstActorSlot = 0;
        lastActorSlot = 3;
        break;
    default:
        firstActorSlot = 0;
        lastActorSlot = 11;
        break;
    }
    rankEntries = bRoundTurnRanks;
    for (rowIndex = 0; rowIndex < 12; rowIndex++) {
        rankEntries[rowIndex].actorSlot = -1;
        rankEntries[rowIndex].priority = -1;
        lbl_803092F4[rowIndex] = -1;
    }
    rankedActorCount = 0;
    totalTurnSpeed = 0;
    for (rowIndex = firstActorSlot; rowIndex <= lastActorSlot; rowIndex++) {
        actorStats = actor_rows()[rowIndex];
        if (actorStats != 0 && !(actorStats->statusFlags & 0x6500)) {
            commandKind = plan_rows()[rowIndex].commandKind;
            if (commandKind == 4) {
                actorStats->statusFlags |= 1;
            } else if (commandKind != -1) {
                rankEntries[rankedActorCount++].actorSlot = rowIndex;
                totalTurnSpeed += actorStats->turnSpeed;
                if (plan_rows()[rowIndex].actionId == 0x53) {
                    partnerSlot = (s8)plan_rows()[rowIndex].targetSlot;
                    if (plan_rows()[partnerSlot].commandKind == 4) {
                        rankEntries[rankedActorCount++].actorSlot = partnerSlot;
                        totalTurnSpeed += actor_rows()[partnerSlot]->turnSpeed;
                    }
                }
            }
        }
    }
    /* [V] The reference divides unconditionally; no zero-count invariant is assumed. */
    speedRandomRange = (totalTurnSpeed / rankedActorCount) / 2;
    rankEntry = rankEntries;
    for (rowIndex = 0; rowIndex < rankedActorCount; rowIndex++, rankEntry++) {
        actorSlot = rankEntry->actorSlot;
        if (rankEntry->priority == -1) {
            if (bGetActionTurnPriorityClass(actorSlot)) {
                switch (((bRoundActorIdentityView *)lbl_80309700[actorSlot]->unk24)->actorId) {
                case 0: rankEntry->priority = 0x40000; break;
                case 1: rankEntry->priority = 0x30000; break;
                case 2: rankEntry->priority = 0x60000; break;
                case 3: rankEntry->priority = 0x10000; break;
                case 4: rankEntry->priority = 0x50000; break;
                case 5: rankEntry->priority = 0x20000; break;
                default: rankEntry->priority = 0x10000; break;
                }
            } else {
                actorStats = actor_rows()[actorSlot];
                if (speedRandomRange != 0) {
                    speedRoll = rand();
                    rankEntry->priority = actorStats->turnSpeed + speedRoll % speedRandomRange;
                } else {
                    rankEntry->priority = actorStats->turnSpeed;
                }
            }
        }
        command = &plan_rows()[actorSlot];
        if (command->actionId == 0x53) {
            partnerSlot = (s8)command->targetSlot;
            partnerAbilities = (bRoundLearnedAbilitiesView *)(&gameState.characters[((bRoundActorIdentityView *)lbl_80309700[partnerSlot]->unk24)->actorId]);
            if ((partnerAbilities->learnedSkillBits32To39 & 0xF0) || partnerAbilities->learnedSkillBits40To47 != 0 || (partnerAbilities->learnedSkillBits48To55 & 3)) {
                rankEntry->priority = 0x80000;
                for (scanIndex = 0; scanIndex < rankedActorCount; scanIndex++) {
                    if (rankEntries[scanIndex].actorSlot == partnerSlot) {
                        rankEntries[scanIndex].priority = 0x70000;
                        command = &plan_rows()[partnerSlot];
                        switch (command->commandKind) {
                        case 5:
                            if (command->actionId != -1 && lbl_802C7C34[command->actionId - 240].consumptionChance != 0) {
                                battleAddItem(command->actionId);
                            }
                            break;
                        case 1:
                            actor_rows()[partnerSlot]->currentMp++;
                            break;
                        }
                        command->commandKind = 2;
                        command->actionId = 0x77;
                        break;
                    }
                }
            } else {
                command->actionId = 0x54;
                if (plan_rows()[partnerSlot].commandKind == 4) {
                    for (scanIndex = 0; scanIndex < rankedActorCount; scanIndex++) {
                        if (rankEntries[scanIndex].actorSlot == partnerSlot) {
                            rankEntries[scanIndex].actorSlot = -1;
                            rankEntries[scanIndex].priority = -1;
                            rankedActorCount--;
                            break;
                        }
                    }
                }
            }
        }
    }
    qsort(rankEntries, rankedActorCount, sizeof(bRoundTurnRank),
          (s32 (*)(const void *, const void *))compareBySecondS32);
    for (rowIndex = 0; rowIndex < rankedActorCount; rowIndex++) {
        lbl_803092F4[rowIndex] = rankEntries[rankedActorCount - rowIndex - 1].actorSlot;
    }
    lbl_80347335 = 0;
    lbl_8034733C = 3;
    lbl_80347338 = 0;
    for (rowIndex = 0; rowIndex <= 3; rowIndex++) {
        actorStats = actor_rows()[rowIndex];
        if (actorStats != 0) {
            command = &plan_rows()[rowIndex];
            switch (command->commandKind) {
            case 5:
                if (command->actionId != -1 && lbl_802C7C34[command->actionId - 240].consumptionChance != 0) {
                    battleAddItem(command->actionId);
                }
                break;
            case 1:
                actorStats->currentMp++;
                break;
            }
        }
    }
}
