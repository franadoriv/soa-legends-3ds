#ifndef GAME_FIELD_FLD_DROP_H
#define GAME_FIELD_FLD_DROP_H

#include "game/task.h"

/* [V] Layouts follow the accesses in 800CAF6C-800CC9EC. The copied child
 * work extent is 0x270. [I] Original types and field meanings remain unknown. */
typedef struct fldDropVector { f32 x, y, z; } fldDropVector;
typedef struct fldDropAngles { s32 x, y, z; } fldDropAngles;
typedef struct fldDropParticle {
    fldDropVector velocity;
    s32 remainingFrames;
} fldDropParticle;
typedef struct fldDropSpawnStep {
    u16 delayFrames, delayRange;
    s16 childCount, childCountRange;
} fldDropSpawnStep;
typedef struct fldDropSpawnSequence {
    s16 stepCount, endMode;
    fldDropSpawnStep steps[1];
} fldDropSpawnSequence;
typedef struct fldDropEmitterParameters {
    f32 spawnRadius, baseScale, scaleRange, pitchSpinDegrees, yawSpinDegrees;
    s16 spawnDelay, spawnDelayRange, childCount, childCountRange, childLimit;
    u16 flags;
} fldDropEmitterParameters;
typedef struct fldDropAcceleratedParameters {
    f32 baseVerticalMotion, verticalMotionRange, driftX, driftZ;
    s16 lifetimeFrames;
    u16 collisionObjectId;
} fldDropAcceleratedParameters;
typedef struct fldDropPointCloudParameters {
    f32 baseVerticalSpeed, verticalSpeedRange, radius, pointSize, releaseSpeedRange;
    void *pointColor;
    s16 pointCount, releaseDelayRange, particleLifetimeRange, releaseBatchRange;
} fldDropPointCloudParameters;
typedef struct fldDropLinearParameters {
    f32 baseVerticalSpeed, verticalSpeedRange;
    s16 lifetimeFrames;
    u16 collisionObjectId;
} fldDropLinearParameters;
typedef struct fldDropModelEntry { void *model; } fldDropModelEntry;
typedef struct fldDropModelTable {
    u32 count;
    fldDropModelEntry *entries[1];
} fldDropModelTable;
typedef struct fldDropResourceRecord {
    u8 unk0[0x14];
    fldDropModelTable *models;
} fldDropResourceRecord;
typedef struct fldDropWork {
    u8 unk0[0x1C];
    f32 fadeOffset;
    u8 unk20[0x18];
    fldDropVector position;
    fldDropAngles angles;
    fldDropVector scale, velocity;
    u8 unk68[0x58];
    fldDropAngles angularVelocity;
    u8 unkCC[0x18];
    void *model;
    u8 unkE8[0x1C];
    fldDropVector previousPosition;
    s32 pitchAcceleration;
    u8 unk114[0x44];
    fldDropVector driftAndAcceleration;
    u8 unk164[0x1C];
    s32 timer;
    u8 unk184[0x34];
    void *surfaceContact;
    u8 unk1BC[0xC];
    fldDropResourceRecord *resourceRecord;
    u8 unk1CC[0x20];
    u8 missingEmitterParameters;
    s8 childKind, baseChildCount, childCountRange;
    u8 unk1F0[0xC];
    s16 sequenceIndexOrPointCount, spawnDelayOrPointCapacity, intervalRange, childCountOrLifetimeRange, childLimitOrReleaseBatchRange;
    u8 unk206[0x26];
    u16 flags;
    u8 unk22E[0xE];
    void *pointColor;
    u8 unk240[0xC];
    f32 driftBlendOrPointSize, cloudRadius, releaseSpeedRange;
    u32 unk258;
    fldDropParticle *particles;
    union {
        fldDropVector *points;
        fldDropSpawnSequence *sequence;
    } spawnData;
    fldDropEmitterParameters *emitterParameters;
    void *childParameters;
    u32 unk26C;
} fldDropWork;
typedef s32 (*fldDropParameterCallback)(UnkTask *, fldDropWork *, void *, s16);
typedef struct fldDropParameterHandler {
    u16 kind;
    s16 payloadWords;
    fldDropParameterCallback callback;
} fldDropParameterHandler;

void fldDropStepAcceleratedChild(fldDropWork *work);
void fldDropStepLinearChild(fldDropWork *work);
void fldDropUpdatePointRelease(fldDropWork *work);
s32 fldDropSetSpawnSequence(UnkTask *task, fldDropWork *work, void *parameter, s16 length);
s32 fldDropSetAcceleratedParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length);
s32 fldDropSetPointCloudParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length);
s32 fldDropSetLinearParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length);
s32 fldDropSetEmitterParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length);
void fldDropInitPointCloud(fldDropWork *work);
void fldDropAcceleratedChildTask(UnkTask *task);
void fldDropPointCloudChildTask(UnkTask *task);
void fldDropLinearChildTask(UnkTask *task);
void fldDropRandomizeChildTransform(fldDropWork *work, fldDropWork *child);
s32 fldDropAdvanceSpawnSequence(fldDropWork *work, fldDropSpawnSequence *sequence);
void fldDropUpdateEmitter(UnkTask *task, fldDropWork *work);
void drop(UnkTask *task);

#endif
