#include "game/battle/b_ai_rules.h"
#ifdef PORT_GUEST
#include "port_battle_test.h"

/* The tests' battles (port_battle_test.h): the rule that gives the enemy's `turn`-th move, round and round. */
static bAiRule *bAiTestedRule(bAiEnemyDefinitionView *definition, s32 slot, s32 turn)
{
    s32 count = 0, i, pass, move = turn;
    for (pass = 0; pass < 2; pass++) {
        for (i = 0; i < 64 && (u16)definition->actionRules[i].ruleKind <= 1; i++) {
            if (definition->actionRules[i].ruleKind != 1) continue;
            if (definition->actionRules[i].operand == 551 || definition->actionRules[i].operand == 552) continue; /* guards, flees */
            if (pass && turn-- == 0) {
                port_battle_enemy_move(slot, move, count, definition->actionRules[i].operand);
                return &definition->actionRules[i];
            }
            if (!pass) count++;
        }
        if (count == 0) return 0;
        if (!pass) turn %= count;
    }
    return 0;
}
#endif

s32 bAiEvaluateEnemyActionRules(s32 actorSlot)
{
    bAiActorView *actor;
    bAiEnemyDefinitionView *definition;
    bAiRule *rule;
    s32 ruleIndex;
    s32 nextIndex;
    s16 operand;
    s16 jumpOrTargetSelector;
    s16 actionCode;
    s16 traitFlags;
    u8 targetSelector;
    u16 storedTargetSelector;
    s32 targetSlot;

    actor = lbl_80309DE4[actorSlot];
    if (actor->statusFlags & 0x800) {
        lbl_80309174[actorSlot].commandKind = 0x226;
        lbl_80309174[actorSlot].targetSelector = 12;
        targetSelector = lbl_80309174[actorSlot].targetSelector;
        if (targetSelector == 0xFF) {
            targetSlot = actorSlot;
        } else {
            targetSlot = lbl_802DFC28[targetSelector](actorSlot);
            if (targetSlot == -1) {
                targetSlot = actorSlot;
            }
        }
        lbl_80309174[actorSlot].targetSlot = targetSlot;
        actionCode = lbl_80309174[actorSlot].commandKind;
    } else {
        definition = actor->definition;
        ruleIndex = 0;
        rule = definition->actionRules;
#ifdef PORT_GUEST
        {
            s32 turn = port_battle_enemy_turn(actorSlot);
            bAiRule *tested = turn < 0 ? 0 : bAiTestedRule(definition, actorSlot, turn);
            if (tested) rule = tested, ruleIndex = (s32)(tested - definition->actionRules);
        }
#endif
        for (;;) {
            operand = rule->operand;
            jumpOrTargetSelector = rule->jumpOrTargetSelector;
            switch (rule->ruleKind) {
            case 0:
                if (lbl_802DFB10[operand](actorSlot, actor) != 0) {
                    nextIndex = jumpOrTargetSelector - 1;
                } else {
                    nextIndex = ruleIndex + 1;
                }
                ruleIndex = nextIndex;
                rule = &definition->actionRules[ruleIndex];
                continue;
            case 1:
                lbl_80309174[actorSlot].commandKind = operand;
                lbl_80309174[actorSlot].targetSelector = jumpOrTargetSelector;
                storedTargetSelector = lbl_80309174[actorSlot].targetSelector;
                targetSelector = storedTargetSelector;
                if (targetSelector == 0xFF) {
                    targetSlot = actorSlot;
                } else {
                    targetSlot = lbl_802DFC28[targetSelector](actorSlot);
                    if (targetSlot == -1) {
                        targetSlot = actorSlot;
                    }
                }
                lbl_80309174[actorSlot].targetSlot = targetSlot;
                /* Selectors may change this word, so load it after the call. */
                actionCode = lbl_80309174[actorSlot].commandKind;
                break;
            default:
                for (;;) {
                    debugPrintf(lbl_802B0CDC);
                }
            }
            break;
        }
    }

    switch (actionCode) {
    case 0x226:
        lbl_80309174[actorSlot].commandKind = 3;
        traitFlags = actor->traitFlags;
        if (!(traitFlags & 0x20) || !(traitFlags & 0x80)) {
            if (traitFlags & 0x80) {
                if (rand() % 10 > 3 && (actor->traitFlags & 0x40)) {
                    lbl_80309174[actorSlot].actionId = 0;
                } else {
                    goto action_one;
                }
            } else {
                lbl_80309174[actorSlot].actionId = 0;
            }
        } else {
        action_one:
            lbl_80309174[actorSlot].actionId = 1;
        }
        break;
    case 0x227:
        lbl_80309174[actorSlot].commandKind = 4;
        break;
    case 0x228:
        lbl_80309174[actorSlot].commandKind = 6;
        break;
    default:
        if (actionCode >= 500) {
            lbl_80309174[actorSlot].commandKind = 1;
            lbl_80309174[actorSlot].actionId = actionCode - 500;
        } else {
            lbl_80309174[actorSlot].commandKind = 12;
            lbl_80309174[actorSlot].actionId = actionCode;
        }
        break;
    }
    return lbl_80309174[actorSlot].commandKind;
}

/* NON_MATCHING: bAiHasFreeEnemySlotBeforeLimit - pass 1: after two attempts, total/counter registers and loop-update scheduling differ; signed accumulation and early exits reviewed. */
s32 bAiHasFreeEnemySlotBeforeLimit(s32 unusedActorSlot, bAiActorView *unusedActor)
{
    bAiActorView **actorCursor = &lbl_80309DE4[4];
    UnkTask **taskCursor = &lbl_80309700[4];
    s16 limitTotal = 0;
    s32 slot;

    for (slot = 4; slot <= 11; slot++, actorCursor++, taskCursor++) {
        if (limitTotal > 3000) {
            break;
        }
        if (*actorCursor == 0) {
            return 1;
        }
        if (*taskCursor != 0) {
            limitTotal += (*actorCursor)->definition->slotLimitValue;
        }
    }
    return 0;
}

s32 bAiConsumeActionEvent20000(s32 actorSlot, bAiActorView *unusedActor)
{
    bAiActorView *actor;
    u32 actionHistoryFlags;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x20000) {
        actor->actionHistoryFlags = actionHistoryFlags & ~0x20000;
        return 1;
    }
    return 0;
}

s32 bAiConsumeActionEvent100(s32 actorSlot, bAiActorView *unusedActor)
{
    bAiActorView *actor;
    u32 actionHistoryFlags;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x100) {
        actor->actionHistoryFlags = actionHistoryFlags & ~0x100;
        return 1;
    }
    return 0;
}

/* NON_MATCHING: bAiHasThreeActiveEnemies - pass 1: two counter-type attempts left counter register allocation and epilogue scheduling different; all eight actor checks reviewed. */
s32 bAiHasThreeActiveEnemies(s32 unusedActorSlot, bAiActorView *unusedActor)
{
    s32 activeCount;
    s32 slot;

    slot = 4;
    activeCount = 0;
    do {
        if (battleIsSlotActive((s8)slot) != 0) {
            activeCount++;
        }
        slot++;
    } while (slot <= 11);
    return activeCount == 3;
}

/* NON_MATCHING: bAiHasFourActivePartyMembers - pass 1: two counter-type attempts left counter register allocation and epilogue scheduling different; the four-actor count is exact. */
s32 bAiHasFourActivePartyMembers(s32 unusedActorSlot, bAiActorView *unusedActor)
{
    s32 activeCount;
    s32 slot;

    slot = 0;
    activeCount = 0;
    do {
        if (battleIsSlotActive((s8)slot) != 0) {
            activeCount++;
        }
        slot++;
    } while (slot <= 3);
    return activeCount == 4;
}

/* NON_MATCHING: bAiHasThreeActivePartyMembers - pass 1: two counter-type attempts left counter register allocation and epilogue scheduling different; the three-of-four comparison is exact. */
s32 bAiHasThreeActivePartyMembers(s32 unusedActorSlot, bAiActorView *unusedActor)
{
    s32 activeCount;
    s32 slot;

    slot = 0;
    activeCount = 0;
    do {
        if (battleIsSlotActive((s8)slot) != 0) {
            activeCount++;
        }
        slot++;
    } while (slot <= 3);
    return activeCount == 3;
}

/* NON_MATCHING: bAiHasTwoActivePartyMembers - pass 1: two counter-type attempts left counter register allocation and epilogue scheduling different; the two-of-four comparison is exact. */
s32 bAiHasTwoActivePartyMembers(s32 unusedActorSlot, bAiActorView *unusedActor)
{
    s32 activeCount;
    s32 slot;

    slot = 0;
    activeCount = 0;
    do {
        if (battleIsSlotActive((s8)slot) != 0) {
            activeCount++;
        }
        slot++;
    } while (slot <= 3);
    return activeCount == 2;
}

/* NON_MATCHING: bAiHasOneActivePartyMember - pass 1: two counter-type attempts left counter register allocation and epilogue scheduling different; the one-of-four comparison is exact. */
s32 bAiHasOneActivePartyMember(s32 unusedActorSlot, bAiActorView *unusedActor)
{
    s32 activeCount;
    s32 slot;

    slot = 0;
    activeCount = 0;
    do {
        if (battleIsSlotActive((s8)slot) != 0) {
            activeCount++;
        }
        slot++;
    } while (slot <= 3);
    return activeCount == 1;
}
