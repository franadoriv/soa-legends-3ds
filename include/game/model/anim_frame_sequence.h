#ifndef GAME_MODEL_ANIM_FRAME_SEQUENCE_H
#define GAME_MODEL_ANIM_FRAME_SEQUENCE_H

#include "types.h"

/* [V] Halfword pairs at four-byte stride, checked in both functions.
 * [I] Local types and field names do not establish the original layout. */
typedef struct animFrameSequenceEntry {
    s16 frame;
    s16 duration;
} animFrameSequenceEntry;

typedef struct animFrameSequence {
    s16 currentFrame;
    s16 entryCount;
    animFrameSequenceEntry *entries;
    s32 reachedEnd;
    s16 entryIndex;
    s16 remainingTicks;
    u8 unk10[2];
    s16 indexStep;
} animFrameSequence;

void animStepFrameSequence(animFrameSequence *sequence);
void animInitFrameSequence(animFrameSequence *sequence, animFrameSequenceEntry *entries,
                 s32 entryCount, s32 indexStep);

#endif
