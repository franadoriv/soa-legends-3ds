#ifndef GAME_FIELD_FLD_SHIP_H
#define GAME_FIELD_FLD_SHIP_H

#include "game/task.h"

/* [V] Layouts and access widths checked in 800CE2B4-800D2048.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct fldShipVector { f32 x, y, z; } fldShipVector;
typedef struct fldShipAngles { s32 x, y, z; } fldShipAngles;
typedef struct fldShipLine { fldShipVector start, endOrDirection; } fldShipLine;
typedef struct fldShipCollisionView {
    union {
        fldShipLine line;
        struct {
            u8 unk0[8];
            void *context;
            u8 unkC[4];
            u16 mask, id;
        } object;
    } body;
    fldShipVector *position;
    void *unk1C;
    fldShipAngles *angles;
    u16 surfaceFlags, unk26;
    u32 objectKey;
    s16 slotIndex, objectIndex;
    u16 options, polygonIndex;
} fldShipCollisionView;
typedef struct fldShipTextureAnimation { u8 unk0[0x18]; s16 frameCount; } fldShipTextureAnimation;
typedef struct fldShipFrameSequence { s16 currentFrame; } fldShipFrameSequence;
typedef struct fldShipMotion { u32 tracks, frameCount; } fldShipMotion;
typedef struct fldShipPart {
    s16 enabled, type;
    f32 visibilityOffset;
    void *textureList, *model;
    fldShipMotion *motion;
    void *secondaryMotion;
    f32 frameOrDeflection, motionSpeed;
    fldShipTextureAnimation *textureAnimation;
    fldShipFrameSequence *frameSequence;
    s32 soundCheckTimer;
} fldShipPart;
typedef struct fldShipParts {
    s16 movementMode, partCount;
    s32 shipIndex;
    f32 maxSpeed, turnRate, verticalInput, targetRoll;
    fldShipPart entries[1];
} fldShipParts;
typedef struct fldShipResourceParameters { s32 count; u32 values[1]; } fldShipResourceParameters;
typedef struct fldShipResourceTable { s32 count; void *entries[1]; } fldShipResourceTable;
typedef struct fldShipResource {
    u32 unk0;
    void *actorId;
    u8 unk8[8];
    fldShipResourceParameters *parameters;
    fldShipResourceTable *models;
    void *unk18;
    fldShipResourceTable *motions;
} fldShipResource;
typedef struct fldShipWork {
    u8 unk0[0xC];
    f32 unkC, unk10;
    u8 unk14[8];
    f32 visibilityOffset;
    u8 unk20[0xC];
    s32 fogEnabled;
    u8 unk30[8];
    fldShipVector position;
    fldShipAngles angles;
    u8 unk50[0xC];
    fldShipVector velocity;
    fldShipAngles angularVelocity;
    u8 unk74[0x40];
    fldShipVector pivotOffset;
    fldShipAngles pivotAngles;
    u8 unkCC[0x18];
    void *model;
    fldShipMotion *motion;
    void *secondaryMotion;
    u8 unkF0[0x10];
    void *textureList;
    fldShipVector previousPosition;
    u8 unk110[0x54];
    f32 forwardSpeed;
    u16 state;
    u8 unk16A[2];
    s16 usePivotTransform;
    u8 unk16E[8];
    u16 drawMode;
    u8 unk178[0x14];
    f32 motionFrame, motionSpeed;
    u8 unk194[0x18];
    fldShipTextureAnimation *textureAnimation;
    fldShipFrameSequence *frameSequence;
    u8 unk1B4[4];
    fldShipCollisionView *surfaceContact, *bodyCollider, *boxCollider;
    void *unk1C4;
    fldShipResource *resource;
    u8 unk1CC[0x4C];
    s32 modelPartCount;
    u8 unk21C[0x2C];
    void *movementSound;
    u8 unk24C[0x10];
    fldShipParts *parts;
} fldShipWork;
typedef struct fldShipParameters {
    f32 maxSpeed;
    u32 traversalFlags;
    s16 soundBank, soundSequence;
    u32 unkC;
    s32 bridgeWarps[4];
} fldShipParameters;
typedef struct fldShipMotionState {
    fldShipVector externalVelocity, correctionVelocity;
    u8 probeData[0x24];
    fldShipParameters shipParameters[17];
    fldShipVector boxVertices[8];
} fldShipMotionState;

#ifdef __MWERKS__
typedef char fldShipCollisionViewSize[sizeof(fldShipCollisionView) == 0x34 ? 1 : -1];
typedef char fldShipMotionStateSize[sizeof(fldShipMotionState) == 0x2BC ? 1 : -1];
typedef char fldShipWorkSize[sizeof(fldShipWork) == 0x260 ? 1 : -1];
typedef char fldShipPartSize[sizeof(fldShipPart) == 0x2C ? 1 : -1];
typedef char fldShipPartsSize[sizeof(fldShipParts) == 0x44 ? 1 : -1];
typedef char fldShipParametersSize[sizeof(fldShipParameters) == 0x20 ? 1 : -1];
#endif

void fldShipEnterBridge(void);
s32 fldShipHasBridge(void);
f32 fldShipGetSurfaceDriftSpeedLimit(fldShipVector *point, fldShipCollisionView *collision);
s32 fldShipApplyBlockingEdgeDrift(fldShipVector *point, fldShipWork *work, fldShipCollisionView *collision);
s32 fldShipApplyPassableEdgeDrift(fldShipVector *point, fldShipWork *work, fldShipCollisionView *collision);
void fldShipAddSurfaceDrift(fldShipVector *out, fldShipVector *point, fldShipWork *work, fldShipCollisionView *collision);
void fldShipDampVerticalSpeedNearLimits(fldShipVector *speed, fldShipVector *point);
void vecAddDeltaWithSpeedLimit(fldShipVector *speed, fldShipVector *delta, f32 limit);
void fldShipAddExternalVelocity(fldShipVector *delta, f32 limit);
void fldShipSetPositionAndHeading(fldShipVector *position, s32 *heading);
s32 fldShipTestColliderOverlap(void *collider);
f32 fldShipUpdateVerticalSpeed(fldShipVector *out, fldShipWork *work, fldShipParts *parts, f32 input);
f32 fldShipUpdateReverseSpeed(fldShipVector *out, fldShipWork *work, fldShipParts *parts, f32 input);
f32 fldShipUpdateForwardSpeed(fldShipVector *out, fldShipWork *work, fldShipParts *parts, f32 input);
void fldShipMoveFromInput(fldShipWork *work);
s32 fldShipUpdateSurfaceContact(fldShipWork *work);
void fldShipUpdateMovementEffectPart(fldShipWork *work, fldShipPart *part);
void fldShipDrawParts(fldShipWork *work);
void fldShipUpdatePartAnimations(fldShipWork *work);
UnkTask *fldShipRestoreBobPhase(UnkTask *task, fldShipWork *work);
s32 fldShipIdleActorCallback(fldShipWork *work);
void fldShipDrawWithBobbing(fldShipWork *work);
void fldShipFreeModelParts(fldShipWork *work);
void fldShipInitModelParts(fldShipWork *work);
void fldShipUpdateControlledTask(UnkTask *task);
void fldShipUpdateScriptedTask(UnkTask *task);
s32 fldShipInit(UnkTask *task);
void fldShip(UnkTask *task);

#endif
