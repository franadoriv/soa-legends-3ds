#include "game/battle/b_enemy_basic_actions.h"
#include "game/system/game_state.h"

extern bEnemyBasicActionActorView *lbl_80309DE4[];
extern UnkTask *lbl_80309700[];
extern bEnemyEscapeResultView lbl_80309730[];
extern bEnemyTargetCommandView lbl_80309174[];
extern s16 lbl_80309DCC[];
extern s32 lbl_80302C98[4];
extern const char lbl_802B0C80[];

void bEnemyActorAcquireResumeTarget(UnkTask *);
void bChangeActorActionState(s16, s32);
s32 bRollEscapeSuccess(s32);
s32 bPollActorActionReady(s32, u32);
void bSetActorIdleState(s16, s32);
s32 battleIsSlotActive(s8);
s32 rand(void);
void debugPrintf(const char *, ...);

void bEnemyActorGuard(UnkTask *task)
{
    s16 actorSlot;
    bEnemyBasicActionActorView *actorStats;
    bEnemyBasicActionWorkView *actorWork;

    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    actorStats = lbl_80309DE4[actorSlot];
    actorStats->statusFlags |= 1;
    actorWork->commandFlags |= 1;
    lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
    lbl_80309700[actorSlot]->unk19[0] = 0;
}

void bEnemyActorRunEscape(UnkTask *task)
{
    s16 actorSlot;
    u8 taskState;
    bEnemyBasicActionWorkView *actorWork;
    bEnemyBasicActionActorView *actorStats;
    bEnemyBasicActionActorView *escapedActorStats;

    taskState = task->unk19[0];
    actorWork = task->unk24;
    actorSlot = actorWork->actorSlot;
    switch (taskState) {
    case 0:
        bChangeActorActionState(actorSlot, 10);
        if (bRollEscapeSuccess(actorSlot) != 0) {
            task->unk19[0] = 1;
            lbl_80309730[actorSlot].escapeSucceeded = 1;
            break;
        }
        lbl_80309730[actorSlot].escapeSucceeded = 0;
        task->unk19[0] = 2;
        break;
    case 1:
        if (bPollActorActionReady(actorSlot, 10) != 0) {
            escapedActorStats = lbl_80309DE4[actorSlot];
            lbl_80309DCC[actorSlot] = -3;
            escapedActorStats->statusFlags |= 0x2000;
            actorWork->commandFlags |= 0x10;
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    case 2:
        if (bPollActorActionReady(actorSlot, 10) != 0) {
            task->unk19[0] = 3;
            bSetActorIdleState(actorSlot, 0);
            actorStats = lbl_80309DE4[actorSlot];
            actorStats->statusFlags |= 1;
        }
        break;
    case 3:
        if (bPollActorActionReady(actorSlot, 0) != 0) {
            actorWork->commandFlags |= 1;
            lbl_80309700[actorSlot]->unk0 = bEnemyActorAcquireResumeTarget;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: bAiSelectPartyTargetWithStatusFilter - pass 1: Candidate-loop register allocation and return-branch layout differ after two source shapes; preserving the zero-count random index adds a guard. */
s32 bAiSelectPartyTargetWithStatusFilter(s32 actorSlot)
{
    s32 *candidateOut;
    s32 *fallbackCandidateOut;
    s32 candidateCount;
    s32 fallbackCandidateCount;
    s32 partySlot;
    s32 fallbackPartySlot;
    s32 targetSlot;
    s32 randomCandidateIndex;
    bEnemyBasicActionActorView **actorCursor;

    actorCursor = lbl_80309DE4;
    candidateOut = lbl_80302C98;
    candidateCount = 0;
    partySlot = 0;
    lbl_80302C98[0] = -1;
    lbl_80302C98[1] = -1;
    lbl_80302C98[2] = -1;
    lbl_80302C98[3] = -1;
    for (; partySlot <= 3; partySlot++, actorCursor++) {
        if (battleIsSlotActive((s8)partySlot) != 0 && !((*actorCursor)->statusFlags & 0x4000)) {
            *candidateOut++ = partySlot;
            candidateCount++;
        }
    }
    if (candidateCount != 0) {
        targetSlot = lbl_80309174[actorSlot].targetSlot;
        if (targetSlot > 3) {
            targetSlot = lbl_80302C98[rand() % candidateCount];
        }
    } else {
        fallbackCandidateCount = 0;
        lbl_80302C98[0] = -1;
        fallbackPartySlot = 0;
        fallbackCandidateOut = lbl_80302C98;
        lbl_80309174[actorSlot].commandKind = 0x226;
        lbl_80302C98[1] = -1;
        lbl_80302C98[2] = -1;
        lbl_80302C98[3] = -1;
        for (; fallbackPartySlot <= 3; fallbackPartySlot++) {
            if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
                *fallbackCandidateOut++ = fallbackPartySlot;
                fallbackCandidateCount++;
            }
        }
        randomCandidateIndex = rand();
        /* [V] 80088E1C-80088E2C preserves the numerator when the count is zero. */
        if (fallbackCandidateCount != 0) {
            randomCandidateIndex %= fallbackCandidateCount;
        }
        targetSlot = lbl_80302C98[randomCandidateIndex];
    }
    return targetSlot;
}

/* NON_MATCHING: bAiSelectAikaTarget - pass 1: Roster scan and fallback-loop register allocation differ after two source shapes; preserving the zero-count random index adds a guard. */
s32 bAiSelectAikaTarget(s32 actorSlot)
{
    s32 *candidateOut;
    s32 candidateCount;
    s32 partySlot;
    s32 fallbackPartySlot;
    s32 randomCandidateIndex;

    for (partySlot = 0; partySlot < 4; partySlot++) {
        if (gameState.party[partySlot] == 1) {
            if (battleIsSlotActive((s8)partySlot) != 0) {
                return partySlot;
            }
            candidateOut = lbl_80302C98;
            candidateCount = 0;
            lbl_80309174[actorSlot].commandKind = 0x226;
            fallbackPartySlot = 0;
            lbl_80302C98[0] = -1;
            lbl_80302C98[1] = -1;
            lbl_80302C98[2] = -1;
            lbl_80302C98[3] = -1;
            for (; fallbackPartySlot <= 3; fallbackPartySlot++) {
                if (battleIsSlotActive((s8)fallbackPartySlot) != 0) {
                    *candidateOut++ = fallbackPartySlot;
                    candidateCount++;
                }
            }
            randomCandidateIndex = rand();
            /* [V] 80088F04-80088F14 preserves the numerator when the count is zero. */
            if (candidateCount != 0) {
                randomCandidateIndex %= candidateCount;
            }
            return lbl_80302C98[randomCandidateIndex];
        }
    }
    debugPrintf(lbl_802B0C80);
    return partySlot;
}

s32 bAiSelectSelfTarget(s32 actorSlot)
{
    return actorSlot;
}
