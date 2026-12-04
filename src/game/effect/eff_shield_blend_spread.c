#include "game/effect/eff_shield_blend_spread.h"

/* NON_MATCHING: effShieldBlendSpreadTaskUpdate - pass 1: two typed traversal/local-layout attempts retain register and external-bias fsub/frsp differences; all callback paths reviewed. */
void effShieldBlendSpreadTaskUpdate(UnkTask *task)
{
    effShieldBlendSpreadConversion strengthConversion;
    s32 neighborNodeIndices[6];
    s32 *neighborCursor;
    s32 *visitedCursor;
    s32 visitedCountAtStart;
    s32 previousVisitedCount;
    s32 candidateNodeIndex;
    s32 alreadyVisited;
    s32 visitedIndex;
    s32 neighborIndex;
    s32 searchIndex;
    effShieldBlendSpreadWork *spreadWork = task->unk24;
    s32 *visitedEntry;

    if ((task->unk8->unk18 & 0x40) || (spreadWork->targetTask->unk18 & 0x40)) {
        task->unk18 |= 0x40;
        return;
    }

    switch (task->unk19[0]) {
    case 0:
        effShieldSetNodeBlend(spreadWork->targetTask->unk24, spreadWork->startNodeIndex, spreadWork->blendInFrames,
                   spreadWork->fadeOutFrames, lbl_80348E70);
        previousVisitedCount = spreadWork->visitedCount;
        candidateNodeIndex = spreadWork->startNodeIndex;
        spreadWork->visitedCount = (s32)((u32)previousVisitedCount + 1);
        spreadWork->visitedNodes[previousVisitedCount] = candidateNodeIndex;
        task->unk19[0]++;
        break;

    case 1:
        visitedCountAtStart = spreadWork->visitedCount;
        visitedEntry = spreadWork->visitedNodes;
        for (visitedIndex = 0; visitedIndex < visitedCountAtStart; visitedIndex++, visitedEntry++) {
            effShieldGetNodeNeighbors(*visitedEntry, neighborNodeIndices);
            neighborCursor = neighborNodeIndices;
            for (neighborIndex = 0; neighborIndex < 6; neighborIndex++, neighborCursor++) {
                searchIndex = spreadWork->visitedCount;
                candidateNodeIndex = *neighborCursor;
                visitedCursor = spreadWork->visitedNodes + searchIndex;
                for (;;) {
                    searchIndex = (s32)((u32)searchIndex - 1);
                    if (searchIndex < 0) {
                        alreadyVisited = 0;
                        break;
                    }
                    --visitedCursor;
                    if (candidateNodeIndex == *visitedCursor) {
                        alreadyVisited = 1;
                        break;
                    }
                }
                if (!alreadyVisited) {
                    /* [V] The shared bias is 2^52 + 2^31. Subtraction is
                     * exact in f64 for every s32; the cast rounds exactly
                     * as the original fsubs, before the single multiply.
                     * This also leaves the shared numeric pool external. */
                    strengthConversion.words.high = 0x43300000;
                    strengthConversion.words.low = (u32)spreadWork->remainingRings ^ 0x80000000;
                    effShieldSetNodeBlend(spreadWork->targetTask->unk24, candidateNodeIndex, spreadWork->blendInFrames,
                               spreadWork->fadeOutFrames, lbl_80348E74 *
                               (f32)(strengthConversion.value - lbl_80348E78));
                    previousVisitedCount = spreadWork->visitedCount;
                    candidateNodeIndex = *neighborCursor;
                    spreadWork->visitedCount = (s32)((u32)previousVisitedCount + 1);
                    spreadWork->visitedNodes[previousVisitedCount] = candidateNodeIndex;
                }
            }
        }
        task->unk19[0]++;
        break;

    case 2:
        spreadWork->remainingRings = (s32)((u32)spreadWork->remainingRings - 1);
        if (spreadWork->remainingRings != 0) {
            task->unk19[0] = 1;
        } else {
            task->unk18 |= 0x40;
        }
        break;
    }
}
