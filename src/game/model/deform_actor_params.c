#include "game/model/deform_actor_params.h"
#include "game/model/object_resource_helpers.h"

extern void modelClearTextureClamp(void *);

/* NON_MATCHING: deformActorBindFrequencyTrack - pass 1: arithmetic register allocation differs after two result/return shapes; signed length and flag paths reviewed. */
s32 deformActorBindFrequencyTrack(UnkTask *task, deformActorWork *work,
                deformActorRecordPrefix *track, s16 payloadWords)
{
    s32 result = 0;

    /* The signed halfword bounds the numerator to [-262136, 262144];
     * division is always by the nonzero constant four. */
    if (((track->keyCountOrUStep - 1) * 8 + 0x10) / 4 == payloadWords) {
        work->flags |= track->flagsOrVStep & 0x10000;
        work->frequencyTrack = track;
        result = 1;
    }
    return result;
}

/* NON_MATCHING: deformActorBindAmplitudeTrack - pass 1: arithmetic register allocation differs after two result/return shapes; signed length and flag paths reviewed. */
s32 deformActorBindAmplitudeTrack(UnkTask *task, deformActorWork *work,
                deformActorRecordPrefix *track, s16 payloadWords)
{
    s32 result = 0;

    /* Same signed-halfword numerator bound and constant divisor as deformActorBindFrequencyTrack. */
    if (((track->keyCountOrUStep - 1) * 8 + 0x10) / 4 == payloadWords) {
        work->flags |= track->flagsOrVStep & 0x10000;
        work->amplitudeTrack = track;
        result = 1;
    }
    return result;
}

s32 deformActorSetUvScroll(UnkTask *task, deformActorWork *work,
                deformActorRecordPrefix *scroll, s16 payloadWords)
{
    s16 uStep;

    modelClearTextureClamp(work->model);
    work->uStep = scroll->keyCountOrUStep;
    work->vStep = scroll->flagsOrVStep;
    work->flags |= 1;
    uStep = scroll->keyCountOrUStep;
    if (uStep != 0 && scroll->flagsOrVStep != 0) {
        work->uvAxisMode = 2;
    } else if (uStep != 0) {
        work->uvAxisMode = 0;
    } else {
        work->uvAxisMode = 1;
    }
    return 0;
}

s32 deformActorSetLineWave(UnkTask *task, deformActorWork *work,
                deformActorWaveParams *waveParams, s16 payloadWords)
{
    s32 result;
    deformWork *deformation;

    result = 0;
    deformation = work->deformation;
    if (deformation == 0) {
        deformation = deformCreate(mldGetChunkPayload(work->model));
    }
    if (deformation != 0) {
        work->deformation = deformation;
        deformation->waveMode = 1;
        deformation->reference = waveParams->reference;
        /* [V] This adjacent float pair is copied as two integer words. */
        *(deformActorWaveShape *)&deformation->frequency = waveParams->shape;
        work->baseFrequency = deformation->frequency;
        work->baseAmplitude = deformation->amplitude;
        deformation->bounds = waveParams->bounds;
        deformation->phaseStep = waveParams->phaseStep;
        deformation->phase = 0.0f;
        deformPrepareLineWave(deformation);
        result = 1;
        work->flags |= 2;
    }
    return result;
}

s32 deformActorSetPlaneWave(UnkTask *task, deformActorWork *work,
                deformActorWaveParams *waveParams, s16 payloadWords)
{
    s32 result;
    deformWork *deformation;

    result = 0;
    deformation = work->deformation;
    if (deformation == 0) {
        deformation = deformCreate(mldGetChunkPayload(work->model));
    }
    if (deformation != 0) {
        work->deformation = deformation;
        deformation->waveMode = 0;
        deformation->reference = waveParams->reference;
        /* [V] This adjacent float pair is copied as two integer words. */
        *(deformActorWaveShape *)&deformation->frequency = waveParams->shape;
        work->baseFrequency = deformation->frequency;
        work->baseAmplitude = deformation->amplitude;
        deformation->bounds = waveParams->bounds;
        deformation->phaseStep = waveParams->phaseStep;
        deformation->phase = 0.0f;
        deformPreparePlaneWave(deformation);
        result = 1;
        work->flags |= 2;
    }
    return result;
}

void deformActorCreateDefaultWave(deformActorWork *work)
{
    deformWork *deformation;

    deformation = deformCreate(mldGetChunkPayload(work->model));
    if (deformation != 0) {
        work->deformation = deformation;
        deformation->waveMode = 0;
        deformation->reference.origin[0] = work->position[0];
        deformation->reference.origin[1] = work->position[1];
        deformation->reference.origin[2] = work->position[2];
        deformation->phase = deformation->reference.directionOrNormal[0] = deformation->reference.directionOrNormal[2] = 0.0f;
        deformation->reference.directionOrNormal[1] = 1.0f;
        deformation->frequency = 36.0f;
        deformation->amplitude = 5.0f;
        deformation->bounds.min[0] = deformation->bounds.min[1] = deformation->bounds.min[2] = -65536.0f;
        deformation->bounds.max[0] = deformation->bounds.max[1] = deformation->bounds.max[2] = 65536.0f;
        deformation->phaseStep = 0.5f;
        deformPreparePlaneWave(deformation);
        work->flags |= 2;
    }
}

/* [V] Original .sdata2 ends with four unused zero bytes at 80348D14. */
#ifdef __MWERKS__
__declspec(section ".sdata2")
#endif
const f32 deformActorParamsPoolTail = 0.0f;
