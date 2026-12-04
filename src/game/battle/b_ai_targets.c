#include "game/battle/b_ai_targets.h"

extern bAiTargetActorView *lbl_80309DE4[12];
extern bAiTargetPlanView lbl_80309174[12];
extern s32 lbl_80302C98[8];
extern const char lbl_802B0C90[];
extern const char lbl_802B0CB8[];

extern s32 bFindFarthestActor(s32, s32);
extern s32 bFindNearestActor(s32, s32);
extern s32 bFindNearestReachableTarget(s32, s32);
extern s32 bEvaluateActorTargetApproach(s32, s32);
extern s32 battleGetActionTargetMode(s32);
extern s32 battleIsSlotActive(s8);
extern void debugPrintf(const char *, ...);
extern s32 rand(void);

/* [V] rand returns 0..32767 (8025ECDC). For a positive candidate count,
 * signed division cannot overflow. At count zero the original divw result
 * is unspecified, but mullw by zero discards it: subf leaves the sample.
 * Keep the effective-address read, including reads beyond the candidate
 * list. Integer address arithmetic avoids out-of-bounds C array arithmetic
 * on this original path; the matching target has 32-bit pointers. */
static inline s32 read_candidate(s32 count) {
    s32 sample = rand();
    u32 index = count != 0 ? sample % count : sample;
    return *(s32 *)((u32)lbl_80302C98 + index * sizeof(s32));
}

s32 bAiSelectNearestActor(s32 actorSlot) {
    return bFindNearestActor(actorSlot, 3);
}

/* NON_MATCHING: bAiSelectRandomEnemyWithoutAttackBuffs - pass 1: candidate-buffer initialization and register allocation differ after two forms; the proof retry reviews every return and preserves any zero-count effective-address read. */
s32 bAiSelectRandomEnemyWithoutAttackBuffs(s32 actorSlot) {
    s16 statEffectFlags;
    s32 *candidateOutput;
    s32 candidateCount;
    s32 slot;
    bAiTargetActorView **candidateActorCursor;

    candidateOutput = lbl_80302C98;
    candidateActorCursor = &lbl_80309DE4[4];
    candidateCount = 0;
    slot = 4;
    candidateOutput[0] = -1;
    candidateOutput[1] = -1;
    candidateOutput[2] = -1;
    candidateOutput[3] = -1;
    candidateOutput[4] = -1;
    candidateOutput[5] = -1;
    candidateOutput[6] = -1;
    candidateOutput[7] = -1;
    for (; slot <= 11; slot++, candidateActorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            statEffectFlags = (*candidateActorCursor)->statEffectFlags;
            if (!(((u32)statEffectFlags >> 3) & 1) && !(statEffectFlags & 0x10)) {
                *candidateOutput = slot;
                candidateOutput++;
                candidateCount++;
            }
        }
    }
    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    return bAiSelectRandomEnemy(actorSlot);
}

/* NON_MATCHING: bAiSelectFastestEnemy - pass 1: two-pass maximum selection has different register allocation; the proof retry explicitly preserves the zero-count effective-address read after the exhausted two forms. */
s32 bAiSelectFastestEnemy(s32 unusedActorSlot) {
    s16 turnSpeed;
    s32 maximumTurnSpeed;
    s32 *candidateOutput;
    s32 candidateCount;
    s32 slot;
    s32 candidateSlot;
    bAiTargetActorView **candidateActorCursor;
    bAiTargetActorView **actorCursor;

    candidateActorCursor = &lbl_80309DE4[4];
    maximumTurnSpeed = 0;
    slot = 4;
    actorCursor = candidateActorCursor;
    lbl_80302C98[0] = -1;
    lbl_80302C98[1] = -1;
    lbl_80302C98[2] = -1;
    lbl_80302C98[3] = -1;
    lbl_80302C98[4] = -1;
    lbl_80302C98[5] = -1;
    lbl_80302C98[6] = -1;
    lbl_80302C98[7] = -1;
    for (; slot <= 11; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            turnSpeed = (*actorCursor)->turnSpeed;
            if (maximumTurnSpeed < turnSpeed) {
                maximumTurnSpeed = turnSpeed;
            }
        }
    }
    candidateCount = 0;
    candidateOutput = lbl_80302C98;
    for (candidateSlot = 4; candidateSlot <= 11; candidateSlot++, candidateActorCursor++) {
        if (battleIsSlotActive((s8)candidateSlot) != 0 && maximumTurnSpeed == (*candidateActorCursor)->turnSpeed) {
            *candidateOutput = candidateSlot;
            candidateOutput++;
            candidateCount++;
        }
    }
    return read_candidate(candidateCount);
}

/* NON_MATCHING: bAiSelectHighestPhysicalDefenseEnemy - pass 1: two-pass maximum selection has different register allocation; the proof retry explicitly preserves the zero-count effective-address read after the exhausted two forms. */
s32 bAiSelectHighestPhysicalDefenseEnemy(s32 unusedActorSlot) {
    s16 physicalDefense;
    s32 maximumPhysicalDefense;
    s32 *candidateOutput;
    s32 candidateCount;
    s32 slot;
    s32 candidateSlot;
    bAiTargetActorView **candidateActorCursor;
    bAiTargetActorView **actorCursor;

    candidateActorCursor = &lbl_80309DE4[4];
    maximumPhysicalDefense = 0;
    slot = 4;
    actorCursor = candidateActorCursor;
    lbl_80302C98[0] = -1;
    lbl_80302C98[1] = -1;
    lbl_80302C98[2] = -1;
    lbl_80302C98[3] = -1;
    lbl_80302C98[4] = -1;
    lbl_80302C98[5] = -1;
    lbl_80302C98[6] = -1;
    lbl_80302C98[7] = -1;
    for (; slot <= 11; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            physicalDefense = (*actorCursor)->physicalDefense;
            if (maximumPhysicalDefense < physicalDefense) {
                maximumPhysicalDefense = physicalDefense;
            }
        }
    }
    candidateCount = 0;
    candidateOutput = lbl_80302C98;
    for (candidateSlot = 4; candidateSlot <= 11; candidateSlot++, candidateActorCursor++) {
        if (battleIsSlotActive((s8)candidateSlot) != 0 && maximumPhysicalDefense == (*candidateActorCursor)->physicalDefense) {
            *candidateOutput = candidateSlot;
            candidateOutput++;
            candidateCount++;
        }
    }
    return read_candidate(candidateCount);
}

/* NON_MATCHING: bAiSelectHighestPhysicalAttackEnemy - pass 1: two-pass maximum selection has different register allocation; the proof retry explicitly preserves the zero-count effective-address read after the exhausted two forms. */
s32 bAiSelectHighestPhysicalAttackEnemy(s32 unusedActorSlot) {
    s16 physicalAttack;
    s32 maximumPhysicalAttack;
    s32 *candidateOutput;
    s32 candidateCount;
    s32 slot;
    s32 candidateSlot;
    bAiTargetActorView **candidateActorCursor;
    bAiTargetActorView **actorCursor;

    candidateActorCursor = &lbl_80309DE4[4];
    maximumPhysicalAttack = 0;
    slot = 4;
    actorCursor = candidateActorCursor;
    lbl_80302C98[0] = -1;
    lbl_80302C98[1] = -1;
    lbl_80302C98[2] = -1;
    lbl_80302C98[3] = -1;
    lbl_80302C98[4] = -1;
    lbl_80302C98[5] = -1;
    lbl_80302C98[6] = -1;
    lbl_80302C98[7] = -1;
    for (; slot <= 11; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            physicalAttack = (*actorCursor)->physicalAttack;
            if (maximumPhysicalAttack < physicalAttack) {
                maximumPhysicalAttack = physicalAttack;
            }
        }
    }
    candidateCount = 0;
    candidateOutput = lbl_80302C98;
    for (candidateSlot = 4; candidateSlot <= 11; candidateSlot++, candidateActorCursor++) {
        if (battleIsSlotActive((s8)candidateSlot) != 0 && maximumPhysicalAttack == (*candidateActorCursor)->physicalAttack) {
            *candidateOutput = candidateSlot;
            candidateOutput++;
            candidateCount++;
        }
    }
    return read_candidate(candidateCount);
}

/* [V] The four threshold selectors occur only in lbl_802DFC28. Its sole
 * dispatcher, bAiEvaluateEnemyActionRules, holds the actor in r29 and passes it in r3 at
 * both 8008A498 and 8008A57C. Thus an unchanged incoming r29 on the
 * no-improvement path is exactly the explicit actor argument. */

/* NON_MATCHING: bAiSelectLowestHpEnemy - pass 1: matching forms exhausted; the proof retry replaces the inherited r29 return with its proven dispatcher argument. */
s32 bAiSelectLowestHpEnemy(s32 actorSlot) {
    s32 selectedSlot = actorSlot;
    s32 minimum = 99999;
    s32 slot;
    bAiTargetActorView **actorCursor = &lbl_80309DE4[4];

    for (slot = 4; slot <= 11; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            s32 currentHp = (*actorCursor)->currentHp;
            if (minimum > currentHp) {
                selectedSlot = slot;
                minimum = currentHp;
            }
        }
    }
    return selectedSlot;
}

/* NON_MATCHING: bAiSelectHighestHpEnemy - pass 1: matching forms exhausted; the proof retry replaces the inherited r29 return with its proven dispatcher argument. */
s32 bAiSelectHighestHpEnemy(s32 actorSlot) {
    s32 selectedSlot = actorSlot;
    s32 maximum = 0;
    s32 slot;
    bAiTargetActorView **actorCursor = &lbl_80309DE4[4];

    for (slot = 4; slot <= 11; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            s32 currentHp = (*actorCursor)->currentHp;
            if (maximum < currentHp) {
                selectedSlot = slot;
                maximum = currentHp;
            }
        }
    }
    return selectedSlot;
}

/* NON_MATCHING: bAiSelectRandomEnemy - pass 1: candidate-buffer initialization and register allocation differ after two forms; the proof retry reviews every return and preserves any zero-count effective-address read. */
s32 bAiSelectRandomEnemy(s32 unusedActorSlot) {
    s32 *candidateOutput;
    s32 slot;
    s32 candidateCount;

    candidateOutput = lbl_80302C98;
    slot = 4;
    candidateCount = 0;
    candidateOutput[0] = -1;
    candidateOutput[1] = -1;
    candidateOutput[2] = -1;
    candidateOutput[3] = -1;
    candidateOutput[4] = -1;
    candidateOutput[5] = -1;
    candidateOutput[6] = -1;
    candidateOutput[7] = -1;
    for (; slot <= 11; slot++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            *candidateOutput = slot;
            candidateOutput++;
            candidateCount++;
        }
    }
    return read_candidate(candidateCount);
}

/* NON_MATCHING: bAiSelectLowestHpPartyMember - pass 1: matching forms exhausted; the proof retry replaces the inherited r29 return with its proven dispatcher argument. */
s32 bAiSelectLowestHpPartyMember(s32 actorSlot) {
    s32 selectedSlot = actorSlot;
    s32 minimum = 99999;
    s32 slot;
    bAiTargetActorView **actorCursor = lbl_80309DE4;

    for (slot = 0; slot <= 3; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            s32 currentHp = (*actorCursor)->currentHp;
            if (minimum > currentHp) {
                selectedSlot = slot;
                minimum = currentHp;
            }
        }
    }
    return selectedSlot;
}

/* NON_MATCHING: bAiSelectHighestHpPartyMember - pass 1: matching forms exhausted; the proof retry replaces the inherited r29 return with its proven dispatcher argument. */
s32 bAiSelectHighestHpPartyMember(s32 actorSlot) {
    s32 selectedSlot = actorSlot;
    s32 maximum = 0;
    s32 slot;
    bAiTargetActorView **actorCursor = lbl_80309DE4;

    for (slot = 0; slot <= 3; slot++, actorCursor++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            s32 currentHp = (*actorCursor)->currentHp;
            if (maximum < currentHp) {
                selectedSlot = slot;
                maximum = currentHp;
            }
        }
    }
    return selectedSlot;
}

/* NON_MATCHING: bAiSelectRandomPartyMember - pass 1: candidate-buffer initialization and register allocation differ after two forms; the proof retry reviews every return and preserves any zero-count effective-address read. */
s32 bAiSelectRandomPartyMember(s32 unusedActorSlot) {
    s32 *candidateOutput;
    s32 slot;
    s32 candidateCount;

    candidateOutput = lbl_80302C98;
    slot = 0;
    candidateCount = 0;
    candidateOutput[0] = -1;
    candidateOutput[1] = -1;
    candidateOutput[2] = -1;
    candidateOutput[3] = -1;
    for (; slot <= 3; slot++) {
        if (battleIsSlotActive((s8)slot) != 0) {
            *candidateOutput = slot;
            candidateOutput++;
            candidateCount++;
        }
    }
    return read_candidate(candidateCount);
}

s32 bAiSelectNearestPartyMember(s32 actorSlot) {
    return bFindNearestActor(actorSlot, 1);
}

s32 bAiSelectFarthestPartyMember(s32 actorSlot) {
    return bFindFarthestActor(actorSlot, 1);
}

/* NON_MATCHING: bAiSelectReachableAttackTarget - pass 1: plan-slot addressing and register allocation differ; all assembly paths reviewed after two attempts. */
s32 bAiSelectReachableAttackTarget(s32 actorSlot) {
    s32 nearestTargetSlot;
    s32 replacementTargetSlot;
    s32 targetSlot;
    bAiTargetPlanView *plan;

    if (lbl_80309DE4[actorSlot]->statusFlags & 0x800) {
        nearestTargetSlot = bFindNearestReachableTarget(actorSlot, 3);
        if (nearestTargetSlot == -1) {
            lbl_80309174[actorSlot].targetSlot = nearestTargetSlot;
            return 0;
        }
        lbl_80309174[actorSlot].targetSlot = nearestTargetSlot;
        return 2;
    }
    plan = &lbl_80309174[actorSlot];
    targetSlot = plan->targetSlot;
    if (targetSlot != -1 && targetSlot <= 3 && bEvaluateActorTargetApproach(actorSlot, targetSlot) != 0) {
        plan->targetSlot = targetSlot;
        return 2;
    }
    replacementTargetSlot = bFindNearestReachableTarget(actorSlot, 1);
    if (replacementTargetSlot == -1) {
        plan->targetSlot = -1;
        return 0;
    }
    plan->targetSlot = replacementTargetSlot;
    return 2;
}

/* NON_MATCHING: bAiValidateActionTarget - pass 1: plan-slot addressing and condition scheduling differ; all assembly paths reviewed after two attempts. */
s32 bAiValidateActionTarget(s32 actorSlot) {
    s8 nearestTargetSlot;
    s8 replacementEnemySlot;
    s8 replacementPartySlot;
    u8 targetSlot;
    s32 targetMode;
    bAiTargetPlanView *plan;

    plan = &lbl_80309174[actorSlot];
    targetSlot = plan->targetSlot;
    if (lbl_80309DE4[actorSlot]->statusFlags & 0x800) {
        nearestTargetSlot = bFindNearestActor(actorSlot, 3);
        if (nearestTargetSlot == -1) {
            for (;;) {
                debugPrintf(lbl_802B0C90);
            }
        }
        plan->targetSlot = nearestTargetSlot;
        return 2;
    }
    targetMode = (u8)battleGetActionTargetMode(actorSlot);
    if (targetMode == 3 || (targetMode >= 0x20 && targetMode < 0x40)) {
        if ((s8)targetSlot != -1 && (s8)targetSlot > 3 && battleIsSlotActive((s8)targetSlot) != 0) {
            return 1;
        }
        replacementEnemySlot = bFindNearestActor(actorSlot, 2);
        if (replacementEnemySlot == -1) {
            plan->targetSlot = actorSlot;
            return 2;
        }
        plan->targetSlot = replacementEnemySlot;
        return 2;
    }
    if (targetMode == 1 || (targetMode >= 0x60 && targetMode < 0xC8)) {
        if ((s8)targetSlot != -1 && (s8)targetSlot <= 3 && battleIsSlotActive((s8)targetSlot) != 0) {
            plan->targetSlot = targetSlot;
            return 1;
        }
        replacementPartySlot = bFindNearestActor(actorSlot, 1);
        if (replacementPartySlot == -1) {
            for (;;) {
                debugPrintf(lbl_802B0CB8);
            }
        }
        plan->targetSlot = replacementPartySlot;
        return 2;
    }
    return 1;
}
