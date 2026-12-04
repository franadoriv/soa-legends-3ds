#include "game/battle/b_actor_target_status.h"
#include "game/battle/b_presentation.h"
#include "game/battle/b_actor_action_state.h"

extern UnkTask *lbl_80309E24[];
extern UnkTask *lbl_80347394;

/* [V] At most twelve stack records are written; word statusFlags/slotId, stride eight.
 * [I] Capacity fourteen fits the original frame; historical types are unknown. */
typedef struct bActorTargetStatusCandidate { u32 statusFlags; s32 slotId; } bActorTargetStatusCandidate;
typedef struct bActorStatusOverrideWorkView { u8 unk0[0x3C]; u32 flags; } bActorStatusOverrideWorkView;

/* NON_MATCHING: bActorCollectSharedMotionTargetStatus - Five indexed/cursor, capacity and declaration-order forms retain only targetSide/writeCandidate register r29/r30 exchange; full call windows, stack/alias order and last accepted slot ID were reviewed. */
s32 bActorCollectSharedMotionTargetStatus(UnkTask *task, u32 *combinedStatusFlags)
{
    bActorTargetStatusCandidate candidates[14];
    u32 statusFlags;
    s16 actionKind, actionSubtype;
    bActorTargetStatusCandidate *writeCandidate;
    s8 targetSide;
    bActorTargetStatusCandidate *readCandidate;
    bActorState *actor;
    s16 candidateIndex;
    s16 candidateCount = 0;
    u32 combinedFlags = 0;
    s32 acceptsCandidate;
    s32 hasStatusReaction;
    actor = ((bActorWork *)task->unk24)->actor;
    bActorGetOriginalActionKey(task, &actionKind, &actionSubtype);
    switch (actionSubtype) {
    case 0: case 1: case 6: case 7: case 8: case 9:
    case 13: case 14: case 15: case 16:
        targetSide = 0;
        break;
    default:
        targetSide = 1;
        break;
    }
    readCandidate = candidates;
    writeCandidate = readCandidate;
    for (candidateIndex = 0; candidateIndex < 12; candidateIndex++) {
        UnkTask *candidate = lbl_80309E24[candidateIndex];
        statusFlags = 0;
        if (candidate != 0) {
            bActorState *candidateActor =
                ((bActorWork *)candidate->unk24)->actor;
            switch (targetSide) {
            case 0:
                if (isOnOpposingSide(candidateActor->slotId, task) == 0) acceptsCandidate = 1;
                else acceptsCandidate = 0;
                break;
            case 1:
                if (isOnOpposingSide(candidateActor->slotId, task) != 0) acceptsCandidate = 1;
                else acceptsCandidate = 0;
                break;
            }
            if (acceptsCandidate) {
                actor->targetId = candidateActor->slotId;
                bActorAccumulateStatusFlags(bActorGetTargetTask(task), &statusFlags);
                writeCandidate->statusFlags = statusFlags;
                writeCandidate->slotId = candidateActor->slotId;
                writeCandidate++;
                candidateCount++;
                combinedFlags |= statusFlags;
            }
        }
    }
    *combinedStatusFlags = combinedFlags;
    if (bActorAllowsSharedMotionStatusReaction(task) == 0) *combinedStatusFlags &= ~0x20000000;
    hasStatusReaction = 0;
    if (*combinedStatusFlags & 0x20000000) {
        hasStatusReaction = 1;
        for (candidateIndex = 0; candidateIndex < candidateCount; readCandidate++, candidateIndex++) {
            if (readCandidate->statusFlags & 0x20000000) actor->targetId = readCandidate->slotId;
        }
    }
    return hasStatusReaction;
}

void bActorRefreshAllTargetStatusFlags(void)
{
    s16 candidateIndex;
    for (candidateIndex = 0; candidateIndex < 12; candidateIndex++) {
        u32 statusFlags = 0;
        UnkTask *task = lbl_80309E24[candidateIndex];
        if (task != 0) bActorAccumulateStatusFlags(task, &statusFlags);
    }
}

void bActorAccumulateTargetStatusFlags(UnkTask *task, u32 *statusFlags)
{
    bActorAccumulateStatusFlags(bActorGetTargetTask(task), statusFlags);
}

#pragma dont_inline on
void bActorAccumulateStatusFlags(UnkTask *task, u32 *statusFlags)
{
    bActorState *actor = ((bActorWork *)task->unk24)->actor;
    s32 slotId = actor->slotId;
    s32 statusMatch;
    if (actor->actionTask != 0) {
        statusMatch = bActorTestStatusFlags(slotId, 1);
        if (statusMatch) *statusFlags |= 0x80000000;
        statusMatch = bActorTestStatusFlags(slotId, 4);
        if (statusMatch) *statusFlags |= 0x40000000;
        statusMatch = bActorTestStatusFlags(slotId, 8);
        if (statusMatch) *statusFlags |= 0x20000000;
        statusMatch = bActorTestStatusFlags(slotId, 0x40);
        if (statusMatch) *statusFlags |= 0x08000000;
    } else {
        u32 overrideFlags;
        if (((bActorStatusOverrideWorkView *)lbl_80347394->unk24)->flags & 0x20000) *statusFlags |= 0x80000000;
        if (((bActorStatusOverrideWorkView *)lbl_80347394->unk24)->flags & 0x10000) *statusFlags |= 0x40000000;
        overrideFlags = ((bActorStatusOverrideWorkView *)lbl_80347394->unk24)->flags;
        if (overrideFlags & 0x8000) {
            if (overrideFlags & 0x100) {
                if (actor->slotId % 2 != 0) *statusFlags |= 0x20000000;
            } else *statusFlags |= 0x20000000;
        }
        if (((bActorStatusOverrideWorkView *)lbl_80347394->unk24)->flags & 0x2000) *statusFlags |= 0x08000000;
        if (((bActorStatusOverrideWorkView *)lbl_80347394->unk24)->flags & 0x1000) *statusFlags |= 0x04000000;
        if (((bActorStatusOverrideWorkView *)lbl_80347394->unk24)->flags & 0x800) *statusFlags |= 0x01000000;
    }
    actor->targetStatusFlags = *statusFlags;
}
#pragma dont_inline reset
