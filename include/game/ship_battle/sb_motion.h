#ifndef GAME_SHIP_BATTLE_SB_MOTION_H
#define GAME_SHIP_BATTLE_SB_MOTION_H

#include "types.h"

/* [V] Access offsets and extents checked in this unit's reference instructions.
 * [I] Field types reconstruct accesses; original names are unknown. */
typedef struct sbSpringOscillator {
    s32 enabled;
    f32 value, velocityOrPhaseStep, amplitudeDecay, targetOrAmplitude, responseScaleOrEnvelope, dampingOrPhase;
} sbSpringOscillator;

typedef struct sbInterpolationEntry {
    s32 flags, mode;
    f32 value;
    f32 *output;
    s32 delay;
    f32 step, startStep, target, endStep;
    f32 baseValue, linearValue, linearStep, startGuide, startGuideStep, endGuide, endGuideStep;
    sbSpringOscillator oscillation;
} sbInterpolationEntry;

typedef struct sbInterpolationGroup {
    s32 flags;
    u8 unk4[2];
    s16 duration;
    f32 elapsed, timeStep;
    u8 unk10[4];
    s16 entryCount;
    u8 unk16[2];
    sbInterpolationEntry *entries;
} sbInterpolationGroup;

void sbClearSpringOscillator(sbSpringOscillator *);
void sbClearInterpolationHeader(sbInterpolationGroup *);
void sbConfigureAngleSpring(sbSpringOscillator *, f32, f32, f32, f32, f32, f32);
void sbSetAngleSpringTarget(sbSpringOscillator *, f32);
void sbEnableSpringOscillator(sbSpringOscillator *);
f32 sbUpdateAngleSpring(sbSpringOscillator *);
void sbFreeInterpolationGroup(sbInterpolationGroup *);
sbInterpolationGroup *sbCreateInterpolationGroup(s32);
f32 sbGetInterpolationValue(sbInterpolationGroup *, s32);
s32 sbUpdateInterpolationGroup(sbInterpolationGroup *);
void sbUpdateInterpolationEntry(sbInterpolationEntry *, f32);
void sbConfigureInterpolationEntry(sbInterpolationGroup *, s32, s32, f32, f32 *, f32, f32, f32, f32, s32);
void sbStartInterpolationGroup(sbInterpolationGroup *, s32, f32);

#endif
