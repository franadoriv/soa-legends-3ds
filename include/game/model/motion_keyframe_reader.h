#ifndef GAME_MODEL_MOTION_KEYFRAME_READER_H
#define GAME_MODEL_MOTION_KEYFRAME_READER_H

#include "types.h"

typedef struct motionVector { f32 x, y, z; } motionVector;
typedef struct motionAngles { s32 x, y, z; } motionAngles;
typedef union motionKeyValue {
    motionVector vector;
    motionAngles angles;
} motionKeyValue;

/* [V] All four key evaluators read unsigned frame words at 0x10 stride;
 * the two tables select float or signed-word interpretations of the payload. */
typedef struct motionKeyframe {
    u32 frame;
    motionKeyValue value;
} motionKeyframe;

typedef struct motionNodeChannels1 {
    motionKeyframe *keys[1]; u32 count[1];
} motionNodeChannels1;
typedef struct motionNodeChannels2 {
    motionKeyframe *keys[2]; u32 count[2];
} motionNodeChannels2;
typedef struct motionNodeChannels3 {
    motionKeyframe *keys[3]; u32 count[3];
} motionNodeChannels3;
typedef struct motionNodeChannels4 {
    motionKeyframe *keys[4]; u32 count[4];
} motionNodeChannels4;
typedef union motionNodeChannels {
    motionNodeChannels1 one;
    motionNodeChannels2 two;
    motionNodeChannels3 three;
    motionNodeChannels4 four;
} motionNodeChannels;

typedef struct motionTrack {
    motionNodeChannels *channels;
    u32 duration;
    u16 flags, format;
} motionTrack;

/* [V] Detached 0x40-byte bank; this unit accesses only its first 0x1C bytes.
 * [I] Names describe the observed cursor, key-count and matrix operations. */
typedef struct motionReaderState {
    motionNodeChannels *cursor;
    motionKeyframe **keys;
    u32 *counts;
    f32 time;
    u32 duration;
    void *unk14;
    void *matrix;
    u8 unk1C[0x24];
} motionReaderState;

typedef void (*motionKeyEvaluator)(motionKeyframe *, u32, u32, motionKeyValue *);

#ifdef __MWERKS__
typedef char motionKeyValueSize[sizeof(motionKeyValue) == 12 ? 1 : -1];
typedef char motionKeyframeSize[sizeof(motionKeyframe) == 16 ? 1 : -1];
typedef char motionNodeChannels1Size[sizeof(motionNodeChannels1) == 8 ? 1 : -1];
typedef char motionNodeChannels2Size[sizeof(motionNodeChannels2) == 16 ? 1 : -1];
typedef char motionNodeChannels3Size[sizeof(motionNodeChannels3) == 24 ? 1 : -1];
typedef char motionNodeChannels4Size[sizeof(motionNodeChannels4) == 32 ? 1 : -1];
typedef char motionTrackSize[sizeof(motionTrack) == 12 ? 1 : -1];
typedef char motionReaderStateSize[sizeof(motionReaderState) == 64 ? 1 : -1];
#endif

void motionInterpolateRotationCatmullRom(motionKeyframe *, u32, u32, motionKeyValue *);
void motionInterpolateVectorCatmullRom(motionKeyframe *, u32, u32, motionKeyValue *);
void motionInterpolateRotationLinear(motionKeyframe *, u32, u32, motionKeyValue *);
void motionInterpolateVectorLinear(motionKeyframe *, u32, u32, motionKeyValue *);
void motionAdvanceNode(void);
s32 motionSampleScale(motionKeyValue *, u32);
s32 motionSampleRotation(motionKeyValue *, u32);
s32 motionSampleTranslation(motionKeyValue *, u32);
void motionInitTrackReader(motionTrack *, f32);

#endif
