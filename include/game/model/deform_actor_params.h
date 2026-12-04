#ifndef GAME_MODEL_DEFORM_ACTOR_PARAMS_H
#define GAME_MODEL_DEFORM_ACTOR_PARAMS_H

#include "types.h"
#include "game/task.h"
#include "game/model/deform.h"

/* [V] Field widths and offsets checked against all six helpers' GEAE8P
 * instructions. [I] Original structure and field names are unknown. */
typedef struct deformActorRecordPrefix {
    s16 flagsOrVStep;
    s16 keyCountOrUStep;
} deformActorRecordPrefix;

typedef struct deformActorWaveShape {
    f32 frequency;
    f32 amplitude;
} deformActorWaveShape;

typedef struct deformActorWaveParams {
    deformReference reference;
    deformActorWaveShape shape;
    deformBounds bounds;
    f32 phaseStep;
} deformActorWaveParams;

typedef struct deformActorWork {
    u8 unk0[0x38];
    f32 position[3];
    u8 unk44[0xA0];
    void *model;
    u8 unkE8[0xA0];
    u32 flags;
    u8 unk18C[0x70];
    s16 uvAxisMode;
    s16 uStep;
    s16 vStep;
    u8 unk202[0x52];
    f32 baseFrequency;
    f32 baseAmplitude;
    deformWork *deformation;
    deformActorRecordPrefix *frequencyTrack;
    deformActorRecordPrefix *amplitudeTrack;
} deformActorWork;

typedef char deformActorWaveParamsSize[(sizeof(deformActorWaveParams) == 0x40) ? 1 : -1];
typedef char deformActorWorkSize[(sizeof(deformActorWork) == 0x268) ? 1 : -1];

/* [V] fldDispatchParameterBlocks invokes the five callbacks with task/work/data/word-count
 * in r3-r6 and consumes their r3 result. deformv ignores deformActorCreateDefaultWave's result. */
s32 deformActorBindFrequencyTrack(UnkTask *, deformActorWork *, deformActorRecordPrefix *, s16);
s32 deformActorBindAmplitudeTrack(UnkTask *, deformActorWork *, deformActorRecordPrefix *, s16);
s32 deformActorSetUvScroll(UnkTask *, deformActorWork *, deformActorRecordPrefix *, s16);
s32 deformActorSetLineWave(UnkTask *, deformActorWork *, deformActorWaveParams *, s16);
s32 deformActorSetPlaneWave(UnkTask *, deformActorWork *, deformActorWaveParams *, s16);
void deformActorCreateDefaultWave(deformActorWork *);

#endif
