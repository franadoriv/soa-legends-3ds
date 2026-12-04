#ifndef GAME_MODEL_DEFORM_TRACKS_H
#define GAME_MODEL_DEFORM_TRACKS_H

#include "types.h"

/* [V] Layouts follow the loads/stores in deformStepFrequencyTrack/deformStepAmplitudeTrack
 * and initialization in deformv. [I] Descriptive names only. */
typedef struct deformKeyframe {
    s32 duration;
    f32 value;
} deformKeyframe;

typedef struct deformKeyframeTrack {
    s16 flags;
    s16 count;
    f32 initialValue;
    deformKeyframe entries[1];
} deformKeyframeTrack;

typedef struct deformWaveParameters {
    u8 pad0[0x24];
    f32 frequency;
    f32 amplitude;
} deformWaveParameters;

typedef struct deformActorTrackWork {
    u8 pad0[0x202];
    s16 frequencyKeyframeIndex;
    s16 amplitudeKeyframeIndex;
    u8 pad206[6];
    s32 frequencyStepsRemaining;
    s32 amplitudeStepsRemaining;
    u8 pad214[0x38];
    f32 frequencyTarget;
    f32 amplitudeTarget;
    u8 pad254[8];
    deformWaveParameters *deformation;
    deformKeyframeTrack *frequencyTrack;
    deformKeyframeTrack *amplitudeTrack;
} deformActorTrackWork;

s32 deformStepFrequencyTrack(deformActorTrackWork *work);
s32 deformStepAmplitudeTrack(deformActorTrackWork *work);

#endif
