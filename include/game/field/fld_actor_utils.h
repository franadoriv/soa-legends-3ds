#ifndef GAME_FIELD_FLD_ACTOR_UTILS_H
#define GAME_FIELD_FLD_ACTOR_UTILS_H

#include "types.h"

/* [V] Access widths and offsets checked across 801C5758-801C610C.
 * [I] Partial layouts describe accesses, not original type declarations.
 * Pointer fields assume the matching target's four-byte pointers. */
typedef struct fldUtilVector3 {
    f32 x, y, z;
} fldUtilVector3;

typedef struct fldUtilAngles3 {
    s32 x, y, z;
} fldUtilAngles3;

typedef struct fldActorParameterTable {
    u32 count;
    s32 values[1]; /* [I] Variable-length tail, extent not recovered. */
} fldActorParameterTable;

typedef struct fldActorMotionListView {
    u32 count;
    void *entries[1]; /* [I] Variable-length tail, extent not recovered. */
} fldActorMotionListView;

typedef struct fldActorTextureListView {
    u32 unk0;
    u32 textureCount;
} fldActorTextureListView;

typedef struct fldActorRecordView {
    u8 unk0[0x10];
    fldActorParameterTable *parameters;
    u8 unk14[8];
    fldActorMotionListView *motions;
    fldActorTextureListView *textures;
    u8 unk24[0x20];
    fldUtilVector3 position;
    fldUtilVector3 rotationDegrees;
} fldActorRecordView;

typedef struct fldActorColliderTransformView {
    u8 unk0[0x18];
    fldUtilVector3 *position;
    u8 unk1C[4];
    fldUtilAngles3 *angles;
} fldActorColliderTransformView;

typedef struct fldActorUtilWork {
    u8 unk0[0x38];
    fldUtilVector3 position;
    fldUtilAngles3 angles;
    u8 unk50[0x98];
    void *motion;
    u8 unkEC[4];
    void *previousMotion;
    u8 unkF4[0xC];
    fldActorTextureListView *textureList;
    u8 unk104[0x88];
    f32 motionFrame;
    u8 unk190[8];
    s32 motionWrapped;
    s32 motionBlendComplete;
    f32 previousMotionFrame;
    f32 motionBlend;
    u8 unk1A8[0x14];
    fldActorColliderTransformView *collider;
    u8 unk1C0[8];
    fldActorRecordView *record;
} fldActorUtilWork;

typedef struct fldActorColliderIdView {
    u8 unk0[0x12];
    u16 id;
} fldActorColliderIdView;

BOOL hasPassedTargetXZ(fldUtilVector3 *, fldUtilVector3 *, fldUtilVector3 *);
BOOL vecIsWithinDistanceXZ(fldUtilVector3 *, fldUtilVector3 *, f32);
void calcAnglesFromPointToPoint(fldUtilVector3 *, fldUtilVector3 *, fldUtilAngles3 *);
void vecRotateXYZ(fldUtilVector3 *, fldUtilVector3 *, s32, s32, s32);
f32 vecDistanceXZOrZero(fldUtilVector3 *, fldUtilVector3 *);
f32 vec3DistanceOrZero(fldUtilVector3 *, fldUtilVector3 *);
void mathTransformPointChecked(f32 (*)[4], fldUtilVector3 *, fldUtilVector3 *);
void fldActorGetRecordAngles(fldActorUtilWork *, fldUtilAngles3 *);
void fldActorGetRecordPosition(fldActorUtilWork *, fldUtilVector3 *);
void fldActorDrawCurrentMotion(fldActorUtilWork *);
void fldActorResetMotionBlendState(fldActorUtilWork *);
void animStartMotion(fldActorUtilWork *, u32);
f32 fldActorGetScaledParameter(fldActorUtilWork *, u32);
f32 fldActorGetScaledParameterAlt(fldActorUtilWork *, u32);
void *fldActorGetRecordMotion(fldActorUtilWork *, u32);
void fldActorSyncColliderTransform(fldActorUtilWork *);
BOOL fldActorAcceptColliderIdOne(void *, fldActorColliderIdView *);
BOOL fn_801C5E94(fldActorUtilWork *);
BOOL fldActorHasRecordMotionIndex(fldActorUtilWork *, u32);
BOOL fldActorHasRecordMotions(fldActorUtilWork *);
BOOL fldActorHasRecordTextures(fldActorUtilWork *);
BOOL fldActorHasTextures(fldActorUtilWork *);
BOOL fldActorHasParameterIndex(fldActorUtilWork *, u32);
BOOL fldActorHasParameterCount(fldActorUtilWork *, u32);
BOOL fldActorHasRecord(fldActorUtilWork *);
f32 fldActorStepFadeOffset(f32, f32);

#endif
