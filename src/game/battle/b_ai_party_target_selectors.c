#include "game/battle/b_ai_party_target_selectors.h"

/* [V] All nine fallback tails keep the random numerator in R3 while divw
 * writes R0. At count zero, mullw clears R0 and subf retains the random
 * value as the lookup index; the explicit guards preserve that net effect. */

/* NON_MATCHING: bAiSelectHighestPhysicalAttackPartyMember - pass 1: actor-table address setup and fallback counter allocation differ; all paths reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectHighestPhysicalAttackPartyMember(void)
{
    s32 selectedSlot;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 highestPhysicalAttack;
    s32 candidateCount;
    s32 *candidateOutput;
    s32 fallbackPartySlot;
    bAiPartyTargetActorView *partyActor;
    s16 physicalAttack;
    s32 randomCandidateIndex;

    selectedSlot = -1;
    partyActorCursor = lbl_80309DE4;
    partySlot = 0;
    highestPhysicalAttack = 0;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0) {
            partyActor = *partyActorCursor;
            if (!(partyActor->statusFlags & 0x80000)) {
                physicalAttack = partyActor->physicalAttack;
                if (highestPhysicalAttack < physicalAttack) {
                    selectedSlot = partySlot;
                    highestPhysicalAttack = physicalAttack;
                }
            }
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (selectedSlot == -1) {
        candidateCount = 0;
        candidateOutput = lbl_80302C98;
        candidateOutput[0] = -1;
        fallbackPartySlot = 0;
        candidateOutput[1] = -1;
        candidateOutput[2] = -1;
        candidateOutput[3] = -1;
        do {
            if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
                *candidateOutput = fallbackPartySlot;
                candidateOutput++;
                candidateCount++;
            }
            fallbackPartySlot++;
        } while (fallbackPartySlot <= 3);
        randomCandidateIndex = rand();
        if (candidateCount != 0) {
            randomCandidateIndex %= candidateCount;
        }
        return lbl_80302C98[randomCandidateIndex];
    }
    return selectedSlot;
}

/* NON_MATCHING: bAiSelectHighestMagicAttackPartyMember - pass 1: actor-table address setup and fallback counter allocation differ; all paths reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectHighestMagicAttackPartyMember(void)
{
    s32 selectedSlot;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 highestMagicAttack;
    s32 candidateCount;
    s32 *candidateOutput;
    s32 fallbackPartySlot;
    bAiPartyTargetActorView *partyActor;
    s16 magicAttack;
    s32 randomCandidateIndex;

    selectedSlot = -1;
    partyActorCursor = lbl_80309DE4;
    partySlot = 0;
    highestMagicAttack = 0;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0) {
            partyActor = *partyActorCursor;
            if (!(partyActor->statusFlags & 0x200)) {
                magicAttack = partyActor->magicAttack;
                if (highestMagicAttack < magicAttack) {
                    selectedSlot = partySlot;
                    highestMagicAttack = magicAttack;
                }
            }
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (selectedSlot == -1) {
        candidateCount = 0;
        candidateOutput = lbl_80302C98;
        candidateOutput[0] = -1;
        fallbackPartySlot = 0;
        candidateOutput[1] = -1;
        candidateOutput[2] = -1;
        candidateOutput[3] = -1;
        do {
            if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
                *candidateOutput = fallbackPartySlot;
                candidateOutput++;
                candidateCount++;
            }
            fallbackPartySlot++;
        } while (fallbackPartySlot <= 3);
        randomCandidateIndex = rand();
        if (candidateCount != 0) {
            randomCandidateIndex %= candidateCount;
        }
        return lbl_80302C98[randomCandidateIndex];
    }
    return selectedSlot;
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferNoStatus80 - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferNoStatus80(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x80)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferNoStatus1000 - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferNoStatus1000(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x1000)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferUnweakened - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferUnweakened(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x80000)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferNoStatus400 - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferNoStatus400(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x400)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferNoStatus200 - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferNoStatus200(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x200)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferNoStatus800 - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferNoStatus800(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x800)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

/* NON_MATCHING: bAiSelectRandomPartyMemberPreferNoStatus4000 - pass 1: scratch address setup, store scheduling and fallback registers differ; both scans reviewed after two source-shape attempts; the explicit zero-count index guard adds control flow. */
s32 bAiSelectRandomPartyMemberPreferNoStatus4000(void)
{
    s32 *candidateOutput;
    bAiPartyTargetActorView **partyActorCursor;
    s32 partySlot;
    s32 *candidateSlots;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 fallbackPartySlot;
    s32 *fallbackCandidateOutput;
    s32 randomCandidateIndex;

    partyActorCursor = lbl_80309DE4;
    candidateCount = 0;
    candidateSlots = lbl_80302C98;
    candidateOutput = candidateSlots;
    partySlot = 0;
    candidateSlots[0] = -1;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*partyActorCursor)->statusFlags & 0x4000)) {
            *candidateOutput = partySlot;
            candidateOutput++;
            candidateCount++;
        }
        partySlot++;
        partyActorCursor++;
    } while (partySlot <= 3);

    if (candidateCount != 0) {
        return lbl_80302C98[rand() % candidateCount];
    }
    fallbackCandidateCount = 0;
    lbl_80302C98[0] = -1;
    fallbackPartySlot = 0;
    fallbackCandidateOutput = candidateSlots;
    candidateSlots[1] = -1;
    candidateSlots[2] = -1;
    candidateSlots[3] = -1;
    do {
        if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
            *fallbackCandidateOutput = fallbackPartySlot;
            fallbackCandidateOutput++;
            fallbackCandidateCount++;
        }
        fallbackPartySlot++;
    } while (fallbackPartySlot <= 3);
    randomCandidateIndex = rand();
    if (fallbackCandidateCount != 0) {
        randomCandidateIndex %= fallbackCandidateCount;
    }
    return lbl_80302C98[randomCandidateIndex];
}

