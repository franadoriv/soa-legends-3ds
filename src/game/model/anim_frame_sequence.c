/* UNIT_STATUS: Matching */
#include "game/model/anim_frame_sequence.h"

void animStepFrameSequence(animFrameSequence *sequence)
{
    animFrameSequenceEntry *entry = sequence->entries;
    if (entry == 0) {
        return;
    }
    sequence->remainingTicks--;
    if (sequence->remainingTicks > 0) {
        return;
    }
    sequence->entryIndex += sequence->indexStep;
    if (sequence->entryIndex < 0) {
        sequence->entryIndex = sequence->entryCount - 1;
        sequence->reachedEnd = 1;
    } else if (sequence->entryCount <= sequence->entryIndex) {
        sequence->entryIndex = 0;
        sequence->reachedEnd = 1;
    }
    entry += sequence->entryIndex;
    sequence->currentFrame = entry->frame;
    if ((sequence->remainingTicks = entry->duration) < 0) {
        if (entry->duration == -2) {
            sequence->indexStep = 0;
            if (sequence->entryIndex > 0) {
                sequence->entryIndex--;
            }
        } else if (sequence->indexStep < 0) {
            sequence->entryIndex = sequence->entryCount - 1;
        } else {
            sequence->entryIndex = 0;
        }
        entry = sequence->entries + sequence->entryIndex;
        sequence->currentFrame = entry->frame;
        sequence->remainingTicks = entry->duration;
        sequence->reachedEnd = 1;
    }
}

void animInitFrameSequence(animFrameSequence *sequence, animFrameSequenceEntry *entries,
                 s32 entryCount, s32 indexStep)
{
    if (entries != 0 && entryCount > 0) {
        sequence->entries = entries;
        sequence->entryCount = entryCount;
        sequence->indexStep = indexStep;
        sequence->reachedEnd = 0;
        sequence->entryIndex = indexStep >= 0 ? 0 : sequence->entryCount - 1;
        sequence->currentFrame = entries[sequence->entryIndex].frame;
        sequence->remainingTicks = entries[sequence->entryIndex].duration;
    } else {
        sequence->currentFrame = 0;
    }
}
