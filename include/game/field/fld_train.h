#ifndef GAME_FIELD_FLD_TRAIN_H
#define GAME_FIELD_FLD_TRAIN_H

#include "game/task.h"

/* [V] Access widths, motion counts and collision links checked in
 * 800D3598-800D4984. [I] Original types and unnamed field meanings are open. */
typedef struct fldTrainVector { f32 x, y, z; } fldTrainVector;
typedef struct fldTrainAngles { s32 x, y, z; } fldTrainAngles;
typedef struct fldTrainParameters { s32 count; s32 values[1]; } fldTrainParameters;
typedef struct fldTrainMapRecordView {
    u32 index, objectId;
    u8 unk8[8];
    fldTrainParameters *parameters;
} fldTrainMapRecordView;
typedef struct fldTrainMotionView { u32 dataAddress; s32 frameCount; } fldTrainMotionView;
typedef struct fldTrainCollisionView {
    u8 unk0[6];
    u16 transformFlags;
    u8 unk8[0x14];
    fldTrainVector *position;
    u8 unk20[4];
    fldTrainAngles *rotation;
    fldTrainVector *translationOffset;
    fldTrainAngles *rotationOffset;
    u8 unk30[0x18];
    fldTrainAngles previousRotation;
    fldTrainVector previousTranslationOffset;
    fldTrainAngles previousRotationOffset;
} fldTrainCollisionView;
typedef struct fldTrainWork {
    u8 unk0[0x1C];
    f32 fadeOffset;
    u8 unk20[0x18];
    fldTrainVector position;
    fldTrainAngles rotation;
    u8 unk50[0x64];
    fldTrainVector translationOffset;
    fldTrainAngles rotationOffset;
    u8 unkCC[0x1C];
    fldTrainMotionView *motion;
    u8 unkEC[0x70];
    f32 bobOffsetY;
    u8 unk160[0xC];
    s16 useOffsetTransform;
    u8 unk16E[0x12];
    s32 waitFrames, hiddenBySight;
    u8 unk188[4];
    f32 motionFrame;
    u8 unk190[0x24];
    fldTrainCollisionView *collisionObject, *groundContact;
    u8 unk1BC[0xC];
    fldTrainMapRecordView *record;
    u8 unk1CC[0x40];
    s32 initialWaitFrames, pathCycleFrames, bobPhase;
    u8 unk218[0x34];
    f32 pathFrameStep, headingFrameOffset, pathFrame, segmentFrames;
} fldTrainWork;

#ifdef __MWERKS__
typedef char fldTrainWorkSize[sizeof(fldTrainWork) == 0x25C ? 1 : -1];
typedef char fldTrainCollisionViewSize[sizeof(fldTrainCollisionView) == 0x6C ? 1 : -1];
#endif

s32 fldTrainUpdateDistanceFade(fldTrainWork *work);
void fldTrainUpdateStagePathPose(fldTrainWork *work);
void fldTrainUpdateRelativePathPose(fldTrainWork *work);
void fldTrainInitPathState(fldTrainWork *work);
void trainPic(UnkTask *task);
void train(UnkTask *task);
void Mtrain(UnkTask *task);
void fldTrainStageTask(UnkTask *task);
void stage0209(UnkTask *task);
void stage0107(UnkTask *task);

#endif
