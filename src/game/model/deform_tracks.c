#include "game/model/deform_tracks.h"

/* The signed-count conversions generate the shared private double at
 * 80348CF0. A zero count still takes the original floating-point division. */
s32 deformStepFrequencyTrack(deformActorTrackWork *work)
{
    f32 current;
    s16 count;
    deformWaveParameters *deformation;
    deformKeyframeTrack *track;
    deformKeyframe *entry;
    s32 active;

    active = 1;
    deformation = work->deformation;
    current = deformation->frequency;
    deformation->frequency = current + ((work->frequencyTarget - current) / (f32) work->frequencyStepsRemaining);
    work->frequencyStepsRemaining = (s32) ((u32) work->frequencyStepsRemaining - 1);
    if (work->frequencyStepsRemaining <= 0) {
        track = work->frequencyTrack;
        work->frequencyKeyframeIndex = (s16) (work->frequencyKeyframeIndex + 1);
        entry = track->entries;
        count = track->count;
        if (count <= work->frequencyKeyframeIndex) {
            if (!(track->flags & 1)) {
                active = 0;
                work->frequencyKeyframeIndex = (s16) (count - 1);
            } else {
                work->frequencyKeyframeIndex = 0;
            }
        }
        entry += work->frequencyKeyframeIndex;
        work->frequencyStepsRemaining = entry->duration;
        work->frequencyTarget = entry->value;
    }
    return active;
}

s32 deformStepAmplitudeTrack(deformActorTrackWork *work)
{
    f32 current;
    s16 count;
    deformWaveParameters *deformation;
    deformKeyframeTrack *track;
    deformKeyframe *entry;
    s32 active;

    active = 1;
    deformation = work->deformation;
    current = deformation->amplitude;
    deformation->amplitude = current + ((work->amplitudeTarget - current) / (f32) work->amplitudeStepsRemaining);
    work->amplitudeStepsRemaining = (s32) ((u32) work->amplitudeStepsRemaining - 1);
    if (work->amplitudeStepsRemaining <= 0) {
        track = work->amplitudeTrack;
        work->amplitudeKeyframeIndex = (s16) (work->amplitudeKeyframeIndex + 1);
        entry = track->entries;
        count = track->count;
        if (count <= work->amplitudeKeyframeIndex) {
            if (!(track->flags & 1)) {
                active = 0;
                work->amplitudeKeyframeIndex = (s16) (count - 1);
            } else {
                work->amplitudeKeyframeIndex = 0;
            }
        }
        entry += work->amplitudeKeyframeIndex;
        work->amplitudeStepsRemaining = entry->duration;
        work->amplitudeTarget = entry->value;
    }
    return active;
}
