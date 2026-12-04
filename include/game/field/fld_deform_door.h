#ifndef GAME_FIELD_FLD_DEFORM_DOOR_H
#define GAME_FIELD_FLD_DEFORM_DOOR_H

#include "types.h"
#include "game/task.h"
#include "game/model/deform.h"

/* [V] Member widths and offsets checked against both complete GEAE8P
 * functions, 8009B9B0-8009C3D0. [I] Original type and member names unknown. */
typedef struct fldDeformDoorVector3 {
    f32 x, y, z;
} fldDeformDoorVector3;

typedef struct fldDeformDoorIntVector3 {
    s32 x, y, z;
} fldDeformDoorIntVector3;

typedef struct deformActorTrackPrefix {
    u8 unk0[4];
    f32 initialValue;
    s32 firstDuration;
    f32 firstTarget;
} deformActorTrackPrefix;

typedef struct fldDoorSlideSettings {
    u32 wordCount;
    u8 unk4[0x20];
    s32 eventId;
    fldDeformDoorIntVector3 slideOffset;
    u32 slideDuration;
} fldDoorSlideSettings;

typedef struct fldDeformDoorPlacement {
    u8 unk0[0x10];
    fldDoorSlideSettings *settings;
    u8 unk14[0x30];
    fldDeformDoorVector3 basePosition;
} fldDeformDoorPlacement;

typedef struct fldDoorColliderView {
    u8 unk0[0x14];
    u16 flags;
    u8 unk16[2];
    fldDeformDoorVector3 *position;
} fldDoorColliderView;

typedef struct fldDeformDoorWork {
    u8 unk0[0x38];
    fldDeformDoorVector3 position;
    fldDeformDoorIntVector3 rotation;
    u8 unk50[0x94];
    void *model;
    u8 unkE8[0x98];
    s32 countdown;
    u8 unk184[4];
    u32 flags;
    u8 unk18C[0x30];
    fldDoorColliderView *collision;
    u8 unk1C0[8];
    fldDeformDoorPlacement *placement;
    u8 unk1CC[0x30];
    s16 uvAxisMode, uStep, vStep;
    u16 frequencyKeyframeIndex, amplitudeKeyframeIndex;
    u8 unk206[6];
    s32 frequencyStepsRemaining, amplitudeStepsRemaining;
    u8 unk214[0x38];
    f32 frequencyTarget, amplitudeTarget, baseFrequency, baseAmplitude;
    deformWork *deformation;
    deformActorTrackPrefix *frequencyTrack, *amplitudeTrack;
} fldDeformDoorWork;

typedef struct deformActorParameterHandler {
    s16 kind, payloadWords;
    s32 (*callback)(UnkTask *, fldDeformDoorWork *, void *, s16);
} deformActorParameterHandler;

typedef struct fldDoorEventRecordView {
    u32 kind, id, packedOrder, unkC;
} fldDoorEventRecordView;

#ifdef __MWERKS__
typedef char fldDeformDoorWorkSize[sizeof(fldDeformDoorWork) == 0x268 ? 1 : -1];
typedef char fldDoorSlideSettingsSize[sizeof(fldDoorSlideSettings) == 0x38 ? 1 : -1];
typedef char fldDeformDoorPlacementSize[sizeof(fldDeformDoorPlacement) == 0x50 ? 1 : -1];
typedef char fldDoorColliderViewSize[sizeof(fldDoorColliderView) == 0x1C ? 1 : -1];
typedef char deformActorParameterHandlerSize[sizeof(deformActorParameterHandler) == 8 ? 1 : -1];
#endif

void deformv(UnkTask *task);
void door2(UnkTask *task);

#endif
