#include "game/battle/b_ai_conditions.h"

typedef bAiConditionActorView Actor;
typedef bAiConditionPositionWorkView Work;
typedef vec3Components Vec;

/* [V] The two private float pool entries are emitted by 45.0f and 30.0f.
 * All division/remainder divisors below are nonzero constants (100, 10, 4, 2).
 * The scans use fixed bounds; no positive runtime count is assumed. */

s32 bAiHasNoHpRegeneration(s32 unusedActorSlot, Actor *actor) {
    return actor->hpRegeneration == 0;
}

s32 bAiHasRecentSpecialSkillMarker(s32 unusedActorSlot, Actor *actor) {
    if ((s16) actor->specialSkillThisRound == 1) {
        return 1;
    }
    return actor->specialSkillPreviousRound == 1;
}

/* NON_MATCHING: bAiAnyPartyMemberHasHpRegeneration - pass 1: draft and word-counter/for probes retain exchanged counter/pointer registers and an extra base move; all four slots, inactive skips and early exits reviewed. */
s32 bAiAnyPartyMemberHasHpRegeneration(void) {
    s32 slot;
    Actor **actorCursor;

    actorCursor = lbl_80309DE4;
    slot = 0;
    for (; slot <= 3; slot += 1, actorCursor += 1) {
        if ((battleIsSlotActive((s8) slot) != 0) && ((*actorCursor)->hpRegeneration > 0)) {
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bAiAnyPartyMemberHasSpeedBoost - pass 1: draft and word-counter/for probes retain exchanged counter/pointer registers and an extra base move; all four slots, inactive skips and early exits reviewed. */
s32 bAiAnyPartyMemberHasSpeedBoost(void) {
    s32 slot;
    Actor **actorCursor;

    actorCursor = lbl_80309DE4;
    slot = 0;
    for (; slot <= 3; slot += 1, actorCursor += 1) {
        if ((battleIsSlotActive((s8) slot) != 0) && ((*actorCursor)->statusFlags & 0x200000)) {
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bAiAnyPartyMemberHasAttackAndDefenseBoost - pass 1: draft and word-counter/for probes retain exchanged counter/pointer registers and an extra base move; all four slots, inactive skips and early exits reviewed. */
s32 bAiAnyPartyMemberHasAttackAndDefenseBoost(void) {
    s32 slot;
    Actor **actorCursor;

    actorCursor = lbl_80309DE4;
    slot = 0;
    for (; slot <= 3; slot += 1, actorCursor += 1) {
        if ((battleIsSlotActive((s8) slot) != 0) && ((*actorCursor)->statusFlags & 0x100000)) {
            return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bAiAllActivePartyMembersHaveWeakenedStats - pass 1: draft and word-counter/for probes retain exchanged counter/pointer registers and an extra base move; all four slots, inactive skips and early exits reviewed. */
s32 bAiAllActivePartyMembersHaveWeakenedStats(void) {
    s32 slot;
    Actor **actorCursor;

    actorCursor = lbl_80309DE4;
    slot = 0;
    for (; slot <= 3; slot += 1, actorCursor += 1) {
        if ((battleIsSlotActive((s8) slot) != 0) && !((*actorCursor)->statusFlags & 0x80000)) {
            return 0;
        }
    }
    return 1;
}

s32 fn_8008ACD0(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x100) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFFEFF);
        return 1;
    }
    return 0;
}

/* NON_MATCHING: bAiHasAtMostThreeActiveEnemies - pass 1: draft and word-counter/for probes exchange count/slot registers and reschedule the epilogue; all eight slots and the inclusive count limit reviewed. */
s32 bAiHasAtMostThreeActiveEnemies(void) {
    s32 activeEnemyCount;
    s32 slot;

    slot = 4;
    activeEnemyCount = 0;
    for (; slot <= 0xB; slot += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            activeEnemyCount += 1;
        }
    }
    return activeEnemyCount <= 3;
}

s32 fn_8008AD6C(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x2000) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFDFFF);
        return 1;
    }
    return 0;
}

s32 fn_8008ADA0(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x100) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFFEFF);
        return 1;
    }
    return 0;
}

s32 fn_8008ADD4(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x100) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFFEFF);
        return 1;
    }
    return 0;
}

s32 bAiHasUsedSkillWithZeroEffectCategory(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 0xFU) & 1;
}

s32 bAiHasUsedSkillWithNonzeroEffectCategory(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 0xEU) & 1;
}

s32 fn_8008AE40(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x2000) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFDFFF);
        return 1;
    }
    return 0;
}

s32 fn_8008AE74(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 0xCU) & 1;
}

s32 fn_8008AE90(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 0xBU) & 1;
}

/* NON_MATCHING: fn_8008AEAC - pass 1: direct and local-field probes reschedule address/threshold setup around the signed halfword load; signed byte-minus-halfword and threshold reviewed. */
s32 fn_8008AEAC(s32 unusedActorSlot, Actor *actor) {
    s32 value = actor->unk80;

    return ((s8) gameState.characters[0].level - value) >= 8;
}

/* NON_MATCHING: fn_8008AEDC - pass 1: direct and local-field probes reschedule address/threshold setup around the signed halfword load; signed byte-minus-halfword and threshold reviewed. */
s32 fn_8008AEDC(s32 unusedActorSlot, Actor *actor) {
    s32 value = actor->unk80;

    return ((s8) gameState.characters[0].level - value) >= 4;
}

s32 fn_8008AF0C(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 0xAU) & 1;
}

s32 fn_8008AF28(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 9U) & 1;
}

s32 fn_8008AF44(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x100) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFFEFF);
        return 1;
    }
    return 0;
}

s32 fn_8008AF78(s32 actorSlot) {
    s32 actionHistoryFlags;
    Actor *actor;

    actor = lbl_80309DE4[actorSlot];
    actionHistoryFlags = actor->actionHistoryFlags;
    if (actionHistoryFlags & 0x100) {
        actor->actionHistoryFlags = (s32) (actionHistoryFlags & 0xFFFFFEFF);
        return 1;
    }
    return 0;
}

/* NON_MATCHING: bAiAnyEnemyAtMostQuarterHp - pass 1: draft and word-counter/for probes exchange counter/pointer registers; all eight slots and the wrapped word multiply followed by signed comparison reviewed. */
s32 bAiAnyEnemyAtMostQuarterHp(void) {
    s32 slot;
    Actor **actorCursor;
    Actor *actor;

    actorCursor = &lbl_80309DE4[4];
    slot = 4;
    for (; slot <= 0xB; slot += 1, actorCursor += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            actor = *actorCursor;
            if ((s32) actor->maximumHp >= (s32) ((u32) actor->currentHp * 4U)) {
                return 1;
            }
        }
    }
    return 0;
}

/* NON_MATCHING: bAiAnyEnemyAtMostHalfHp - pass 1: draft and word-counter/for probes exchange counter/pointer registers; all eight slots and the wrapped word multiply followed by signed comparison reviewed. */
s32 bAiAnyEnemyAtMostHalfHp(void) {
    s32 slot;
    Actor **actorCursor;
    Actor *actor;

    actorCursor = &lbl_80309DE4[4];
    slot = 4;
    for (; slot <= 0xB; slot += 1, actorCursor += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            actor = *actorCursor;
            if ((s32) actor->maximumHp >= (s32) ((u32) actor->currentHp * 2U)) {
                return 1;
            }
        }
    }
    return 0;
}

s32 bAiRoundAtLeastFive(void) {
    return (s8) lbl_80347340 >= 5;
}

s32 bAiHasUsedStatusEffectTwice(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 7U) & 1;
}

s32 bAiHasUsedStatusEffectOnce(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 6U) & 1;
}

s32 bAiHasUsedDamageEffectTwice(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 5U) & 1;
}

s32 bAiHasUsedDamageEffectOnce(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 4U) & 1;
}

s32 bAiHasUsedHpRecoveryEffectTwice(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 3U) & 1;
}

s32 bAiHasUsedHpRecoveryEffectOnce(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 2U) & 1;
}

s32 bAiConditionAlways(void) {
    return 1;
}

/* NON_MATCHING: bAiRandomRollAtMost90 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost90(void) {
    s32 roll = rand() % 100;

    return roll <= 0x5A;
}

/* NON_MATCHING: bAiRandomRollAtMost80 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost80(void) {
    s32 roll = rand() % 100;

    return roll <= 0x50;
}

/* NON_MATCHING: bAiRandomRollAtMost70 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost70(void) {
    s32 roll = rand() % 100;

    return roll <= 0x46;
}

/* NON_MATCHING: bAiRandomRollAtMost60 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost60(void) {
    s32 roll = rand() % 100;

    return roll <= 0x3C;
}

/* NON_MATCHING: bAiRandomRollAtMost50 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost50(void) {
    s32 roll = rand() % 100;

    return roll <= 0x32;
}

/* NON_MATCHING: bAiRandomRollAtMost40 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost40(void) {
    s32 roll = rand() % 100;

    return roll <= 0x28;
}

/* NON_MATCHING: bAiRandomRollAtMost30 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost30(void) {
    s32 roll = rand() % 100;

    return roll <= 0x1E;
}

/* NON_MATCHING: bAiRandomRollAtMost20 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost20(void) {
    s32 roll = rand() % 100;

    return roll <= 0x14;
}

/* NON_MATCHING: bAiRandomRollAtMost10 - pass 1: expression and local-remainder probes schedule carry/sign results before the LR reload; signed remainder by constant 100 and inclusive threshold reviewed. */
s32 bAiRandomRollAtMost10(void) {
    s32 roll = rand() % 100;

    return roll <= 0xA;
}

/* NON_MATCHING: bAiSpiritAtMostQuarter - pass 1: zero-test and logical-negation probes emit a carry comparison instead of the XOR/sign sequence; both signed halfwords and bounded multiply reviewed. */
s32 bAiSpiritAtMostQuarter(void) {
    return !(lbl_80347390->maximumSpirit < (lbl_80347390->currentSpirit * 4));
}

/* NON_MATCHING: bAiSpiritAtMostHalf - pass 1: zero-test and logical-negation probes emit a carry comparison instead of the XOR/sign sequence; both signed halfwords and bounded multiply reviewed. */
s32 bAiSpiritAtMostHalf(void) {
    return !(lbl_80347390->maximumSpirit < (lbl_80347390->currentSpirit * 2));
}

/* NON_MATCHING: bAiSpiritIsFull - pass 1: zero-test and logical-negation probes fold the subtract/OR/sign sequence into equality; both signed halfword operands and equality result reviewed. */
s32 bAiSpiritIsFull(void) {
    return !(lbl_80347390->maximumSpirit != lbl_80347390->currentSpirit);
}

s32 bAiHasNoOtherActiveEnemy(s32 actorSlot) {
    s32 slot;

    slot = 4;
    for (; slot <= 0xB; slot += 1) {
        if ((slot != actorSlot) && (battleIsSlotActive((s8) slot) != 0)) {
            return 0;
        }
    }
    return 1;
}

s32 fn_8008B55C(s32 unusedActorSlot, Actor *actor) {
    return ((u32) actor->statusFlags >> 9U) & 1;
}

s32 bAiRoundIs8(void) {
    return (s8) lbl_80347340 == 8;
}

s32 bAiRoundIs4(void) {
    return (s8) lbl_80347340 == 4;
}

s32 bAiRoundIs3(void) {
    return (s8) lbl_80347340 == 3;
}

s32 bAiRoundIs2(void) {
    return (s8) lbl_80347340 == 2;
}

s32 bAiRoundIs1(void) {
    return (s8) lbl_80347340 == 1;
}

/* [V] The incoming r3 and the callee result pass through unchanged. */
s32 bAiCheckPartyOutside45(s32 actorSlot) {
    return bAiAllPartyMembersBeyond45(actorSlot);
}

s32 bAiAnyPartyMemberAtLeast45Away(s32 actorSlot) {
    Vec sourcePosition;
    Vec partyPosition;
    s32 slot;
    Work *sourceWork;
    Work *partyWork;

    sourceWork = bActorGetTaskByIdOrDefault((s8) actorSlot)->unk24;
    slot = 0;
    sourcePosition.components[0] = sourceWork->position.components[0];
    sourcePosition.components[1] = sourceWork->position.components[1];
    sourcePosition.components[2] = sourceWork->position.components[2];
    for (; slot <= 3; slot += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            partyWork = bActorGetTaskByIdOrDefault((s8) slot)->unk24;
            partyPosition.components[0] = partyWork->position.components[0];
            partyPosition.components[1] = partyWork->position.components[1];
            partyPosition.components[2] = partyWork->position.components[2];
            if (vecDistance3D(&sourcePosition, &partyPosition) >= 45.0f) {
                return 1;
            }
        }
    }
    return 0;
}

s32 bAiAnyPartyMemberAtLeast30Away(s32 actorSlot) {
    Vec sourcePosition;
    Vec partyPosition;
    s32 slot;
    Work *sourceWork;
    Work *partyWork;

    sourceWork = bActorGetTaskByIdOrDefault((s8) actorSlot)->unk24;
    slot = 0;
    sourcePosition.components[0] = sourceWork->position.components[0];
    sourcePosition.components[1] = sourceWork->position.components[1];
    sourcePosition.components[2] = sourceWork->position.components[2];
    for (; slot <= 3; slot += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            partyWork = bActorGetTaskByIdOrDefault((s8) slot)->unk24;
            partyPosition.components[0] = partyWork->position.components[0];
            partyPosition.components[1] = partyWork->position.components[1];
            partyPosition.components[2] = partyWork->position.components[2];
            if (vecDistance3D(&sourcePosition, &partyPosition) >= 30.0f) {
                return 1;
            }
        }
    }
    return 0;
}

s32 bAiAllPartyMembersBeyond45(s32 actorSlot) {
    Vec sourcePosition;
    Vec partyPosition;
    s32 slot;
    Work *sourceWork;
    Work *partyWork;

    sourceWork = bActorGetTaskByIdOrDefault((s8) actorSlot)->unk24;
    slot = 0;
    sourcePosition.components[0] = sourceWork->position.components[0];
    sourcePosition.components[1] = sourceWork->position.components[1];
    sourcePosition.components[2] = sourceWork->position.components[2];
    for (; slot <= 3; slot += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            partyWork = bActorGetTaskByIdOrDefault((s8) slot)->unk24;
            partyPosition.components[0] = partyWork->position.components[0];
            partyPosition.components[1] = partyWork->position.components[1];
            partyPosition.components[2] = partyWork->position.components[2];
            if (vecDistance3D(&sourcePosition, &partyPosition) <= 45.0f) {
                return 0;
            }
        }
    }
    return 1;
}

s32 bAiAllPartyMembersBeyond30(s32 actorSlot) {
    Vec sourcePosition;
    Vec partyPosition;
    s32 slot;
    Work *sourceWork;
    Work *partyWork;

    sourceWork = bActorGetTaskByIdOrDefault((s8) actorSlot)->unk24;
    slot = 0;
    sourcePosition.components[0] = sourceWork->position.components[0];
    sourcePosition.components[1] = sourceWork->position.components[1];
    sourcePosition.components[2] = sourceWork->position.components[2];
    for (; slot <= 3; slot += 1) {
        if (battleIsSlotActive((s8) slot) != 0) {
            partyWork = bActorGetTaskByIdOrDefault((s8) slot)->unk24;
            partyPosition.components[0] = partyWork->position.components[0];
            partyPosition.components[1] = partyWork->position.components[1];
            partyPosition.components[2] = partyWork->position.components[2];
            if (vecDistance3D(&sourcePosition, &partyPosition) <= 30.0f) {
                return 0;
            }
        }
    }
    return 1;
}

s32 bAiHasReceivedMagicDamageEffect(s32 actorSlot) {
    return ((u32) lbl_80309DE4[actorSlot]->actionHistoryFlags >> 1U) & 1;
}

s32 bAiHasReceivedDamageEffect(s32 actorSlot) {
    return lbl_80309DE4[actorSlot]->actionHistoryFlags & 1;
}

s32 bAiHpAtMostTenth(s32 unusedActorSlot, Actor *actor) {
    return (actor->maximumHp / 10) >= actor->currentHp;
}

/* NON_MATCHING: bAiHpAtMostQuarter - pass 1: both operand orders schedule quotient/comparison sign extraction differently; signed division by constant 4 rounds toward zero, including negative inputs. */
s32 bAiHpAtMostQuarter(s32 unusedActorSlot, Actor *actor) {
    return (actor->maximumHp / 4) >= actor->currentHp;
}

/* NON_MATCHING: bAiHpAtMostHalf - pass 1: explicit-bias and division probes reschedule comparison sign extraction; signed division by constant 2 rounds toward zero, including negative inputs. */
s32 bAiHpAtMostHalf(s32 unusedActorSlot, Actor *actor) {
    return (actor->maximumHp / 2) >= actor->currentHp;
}

s32 bAiHpIsFull(s32 unusedActorSlot, Actor *actor) {
    return actor->maximumHp == actor->currentHp;
}
