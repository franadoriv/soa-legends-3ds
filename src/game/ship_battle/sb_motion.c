/* UNIT_STATUS: Matching */
#include "game/ship_battle/sb_motion.h"
#include "game/memory.h"

extern void *memset(void *, s32, u32);
extern f32 njSin(s32);
extern f32 njCos(s32);
__declspec(section ".sdata2") extern const f32 sbOscillationInitialEnvelope[2];

void sbClearSpringOscillator(sbSpringOscillator *state)
{
    memset(state, 0, 0x1C);
}

void sbClearInterpolationHeader(sbInterpolationGroup *state)
{
    memset(state, 0, 0x1C);
}

void sbConfigureAngleSpring(sbSpringOscillator *state, f32 initial, f32 velocity, f32 amplitudeDecay, f32 target, f32 responseScale, f32 damping)
{
    state->value = initial;
    state->velocityOrPhaseStep = velocity;
    state->amplitudeDecay = amplitudeDecay;
    state->targetOrAmplitude = target;
    state->responseScaleOrEnvelope = responseScale;
    state->dampingOrPhase = damping;
}

void sbSetAngleSpringTarget(sbSpringOscillator *state, f32 target)
{
    state->targetOrAmplitude = target;
}

void sbEnableSpringOscillator(sbSpringOscillator *state)
{
    state->enabled = 1;
}

f32 sbUpdateAngleSpring(sbSpringOscillator *state)
{
    if (state->enabled == 0) {
        return state->value;
    }
    state->velocityOrPhaseStep += (f32)(0.005444444444444445 * njSin((s32)(state->targetOrAmplitude - state->value)));
    state->velocityOrPhaseStep *= state->dampingOrPhase;
    state->value += (f32)(65536.0 * (state->velocityOrPhaseStep / (3.14159265 * (2.0f * state->responseScaleOrEnvelope))));
    return state->value;
}

void sbFreeInterpolationGroup(sbInterpolationGroup *state)
{
    state->flags = 0;
    memFree(state);
}

sbInterpolationGroup *sbCreateInterpolationGroup(s32 count)
{
    u32 size = (u32)count * 0x5C;
    sbInterpolationGroup *state = fn_801E1C7C(size + 0x1C);
    memset(state, 0, 0x1C);
    /* [V] The second clear also starts at the allocation base, not at +0x1C. */
    memset(state, 0, size);
    state->flags = 1;
    state->entries = (sbInterpolationEntry *)(state + 1);
    state->entryCount = count;
    return state;
}

f32 sbGetInterpolationValue(sbInterpolationGroup *state, s32 index)
{
    return ((f32 *)state->entries)[index * 23 + 2];
}

s32 sbUpdateInterpolationGroup(sbInterpolationGroup *state)
{
    f32 fraction;
    s32 entryIndex;
    sbInterpolationEntry *entry;
    s32 count;
    if (state->elapsed > (f32)state->duration) {
        return -1;
    }
    state->elapsed += state->timeStep;
    count = state->entryCount;
    fraction = state->elapsed / (f32)state->duration;
    if (count < 0) {
        return -1;
    }
    entry = state->entries;
    for (entryIndex = 0; entryIndex < count; entryIndex++, entry++) {
        if (entry->flags != 0) {
            sbUpdateInterpolationEntry(entry, fraction);
        }
    }
    if (state->elapsed >= (f32)state->duration) {
        state->flags |= 2;
        entry = state->entries;
        for (entryIndex = 0; entryIndex < count; entryIndex++, entry++) {
            if (entry->flags != 0) {
                entry->value = entry->target;
                if (entry->output != 0) {
                    *entry->output = entry->value;
                }
            }
        }
        return 0;
    }
    return 1;
}

void sbUpdateInterpolationEntry(sbInterpolationEntry *entry, f32 fraction)
{
    /* [V] The original leaves f31 live-in on inactive/unsupported-mode paths.
     * The matched target uses f31 here too. These paths require an explicit
     * register-state policy before this body can be treated as portable C. */
    register f32 value;
    f32 complement = 1.0 - fraction;
    if (entry->oscillation.velocityOrPhaseStep && entry->oscillation.enabled != 0) {
        entry->oscillation.dampingOrPhase += entry->oscillation.velocityOrPhaseStep;
        if (entry->oscillation.dampingOrPhase >= 65536.0) {
            entry->oscillation.dampingOrPhase -= 65536.0;
        }
        if (entry->oscillation.dampingOrPhase <= 65536.0) {
            entry->oscillation.dampingOrPhase += 65536.0;
        }
        if (1.0 != entry->oscillation.amplitudeDecay) {
            entry->oscillation.responseScaleOrEnvelope *= entry->oscillation.amplitudeDecay;
            if (entry->oscillation.responseScaleOrEnvelope < 0.03) {
                entry->oscillation.enabled = 0;
            }
        }
        entry->oscillation.value = entry->oscillation.responseScaleOrEnvelope *
            (entry->oscillation.targetOrAmplitude * njCos((s32)entry->oscillation.dampingOrPhase));
    }
    if (entry->flags & 1) {
        entry->linearValue += entry->linearStep;
        switch (entry->mode) {
        case 2: {
            f32 startBlend, endBlend;
            entry->startGuide += entry->startGuideStep;
            entry->endGuide += entry->endGuideStep;
            startBlend = entry->linearValue + complement * (entry->startGuide - entry->linearValue);
            endBlend = entry->linearValue + fraction * (entry->endGuide - entry->linearValue);
            value = startBlend + fraction * (endBlend - startBlend);
            break;
        }
        case 1:
            value = entry->linearValue;
            break;
        }
        {
            f32 previous = entry->baseValue;
            entry->baseValue = value;
            value -= previous;
        }
        if (entry->delay != 0) {
            entry->delay--;
        }
    }
    if (entry->delay == 0) {
        entry->value = entry->baseValue + entry->oscillation.value;
        entry->step = value;
    }
    if (entry->flags != 0 && entry->output != 0) {
        *entry->output = entry->value;
    }
}

void sbConfigureInterpolationEntry(sbInterpolationGroup *state, s32 index, s32 mode, f32 initial,
    f32 *output, f32 previousStep, f32 startStep, f32 target, f32 endStep, s32 delay)
{
    sbInterpolationEntry *entry = &state->entries[index];
    entry->flags = 1;
    entry->mode = mode;
    entry->value = initial;
    entry->output = output;
    entry->step = previousStep;
    entry->startStep = startStep;
    entry->target = target;
    entry->endStep = endStep;
    entry->delay = delay;
}

void sbStartInterpolationGroup(sbInterpolationGroup *state, s32 duration, f32 step)
{
    sbInterpolationEntry *entry = state->entries;
    /* [V] This pointer stays on the first entry while the main pointer advances. */
    sbSpringOscillator *firstOscillation = &entry->oscillation;
    s32 count = state->entryCount;
    s32 entryIndex;
    state->flags = 1;
    state->duration = duration;
    state->elapsed = 0.0f;
    state->timeStep = step;
    for (entryIndex = 0; entryIndex < count; entryIndex++, entry++) {
        if (entry->flags != 0) {
            f32 difference;
            entry->linearStep = step * ((entry->target - entry->value) / (f32)duration);
            entry->baseValue = entry->value;
            entry->linearValue = entry->value;
            difference = entry->startStep - entry->step;
            if (difference) {
                entry->step = entry->startStep;
                if (firstOscillation->velocityOrPhaseStep) {
                    firstOscillation->value = 0.0f;
                    firstOscillation->responseScaleOrEnvelope = sbOscillationInitialEnvelope[0];
                    firstOscillation->targetOrAmplitude = -difference;
                    firstOscillation->dampingOrPhase = 0.0f;
                    firstOscillation->enabled = 1;
                }
            }
            entry->startGuideStep = entry->step;
            entry->startGuide = entry->value;
            entry->endGuideStep = entry->endStep;
            entry->endGuide = entry->target - entry->endGuideStep * (f32)duration;
        }
    }
}

/* [V] The last float has four owned padding bytes in the reference pool. */
__declspec(section ".sdata2") const f32 sbOscillationInitialEnvelope[2] = {1.0f, 0.0f};
