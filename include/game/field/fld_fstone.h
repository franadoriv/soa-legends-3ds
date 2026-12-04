#ifndef GAME_FIELD_FLD_FSTONE_H
#define GAME_FIELD_FLD_FSTONE_H

#include "game/task.h"

/* [V] Layouts and access widths checked in 800D6580-800D7B28.
 * [I] Original declarations and unlisted field meanings are unknown. */
typedef struct fldFstoneVector { f32 x, y, z; } fldFstoneVector;
typedef struct fldFstoneAngles { s32 x, y, z; } fldFstoneAngles;
typedef struct fldFstonePathMotion { u32 tracks, frameCount; } fldFstonePathMotion;
typedef struct fldFstoneMotionTable {
    s32 count;
    u8 unk4[8];
    fldFstonePathMotion *forwardPath, *returnPath;
} fldFstoneMotionTable;
typedef struct fldFstoneParameters {
    s32 count, carrierObjectId;
    u8 unk8[8];
    s32 sortKeyOffset;
    u8 unk14[0x10];
    u32 targetObjectId;
    s32 forwardModelSpeedPercent, returnModelSpeedPercent, forwardPathSpeedPercent, returnPathSpeedPercent;
} fldFstoneParameters;
typedef struct fldFstoneResource {
    u32 unk0, objectId;
    u8 unk8[8];
    fldFstoneParameters *parameters;
    u8 unk14[8];
    fldFstoneMotionTable *motions;
} fldFstoneResource;
typedef struct fldFstoneCollisionObject {
    u8 unk0[6];
    u16 transformFlags;
    u8 unk8[4];
    fldFstonePathMotion *pathMotion;
    f32 pathFrame;
    u8 unk14[8];
    fldFstoneVector *position;
    u8 unk20[4];
    fldFstoneAngles *angles;
    fldFstoneVector *translationOffset;
    fldFstoneAngles *rotationOffset;
    fldFstoneVector previousPosition;
} fldFstoneCollisionObject;
typedef struct fldFstoneGroundContact { u8 unk0[0x2A]; u16 objectId; } fldFstoneGroundContact;
typedef struct fldLockfstnCollider {
    u8 unk0[4];
    struct fldLockfstnCollider *pairedTrigger;
    u8 unk8[0xC];
    s16 flags;
    u16 pairRole;
    fldFstoneVector *position;
} fldLockfstnCollider;
typedef struct fldFstoneWork {
    u8 unk0[0x38];
    fldFstoneVector position;
    fldFstoneAngles angles;
    fldFstoneVector scale, pathDirectionVector;
    u8 unk68[0x4C];
    fldFstoneVector translationOffset;
    fldFstoneAngles rotationOffset;
    u8 unkCC[0x18];
    void *model;
    u8 unkE8[0x1C];
    fldFstoneVector previousPosition;
    u8 unk110[0x48];
    fldFstoneVector pathWorldOrigin;
    u8 unk164[8];
    s16 attachmentMode;
    u8 unk16E[0x1A];
    u32 motionFlags;
    u8 unk18C[4];
    f32 modelMotionSpeed;
    u8 unk194[0x20];
    fldFstoneCollisionObject *collisionObject;
    fldFstoneGroundContact *groundContact;
    fldLockfstnCollider *triggerCollider;
    u8 unk1C0[8];
    fldFstoneResource *resource;
    u8 unk1CC[0x20];
    s8 cyclePaths, waitForPlayerCrossing, pathDirection, unk1EF;
    u8 unk1F0[0x5C];
    f32 pathSpeed, unk250;
    u8 unk254[8];
    fldFstoneCollisionObject *carrierCollisionObject;
} fldFstoneWork;

#ifdef __MWERKS__
typedef char fldFstoneWorkSize[sizeof(fldFstoneWork) == 0x260 ? 1 : -1];
typedef char fldFstoneCollisionObjectSize[sizeof(fldFstoneCollisionObject) == 0x3C ? 1 : -1];
typedef char fldLockfstnColliderSize[sizeof(fldLockfstnCollider) == 0x1C ? 1 : -1];
#endif

void fldLockfstnPairTriggersByPlayerDistance(fldLockfstnCollider *a, fldLockfstnCollider *b);
void lockfstn(UnkTask *task);
void fldFstoneStartReturnMotion(fldFstoneWork *work);
void fldFstoneStartForwardMotion(fldFstoneWork *work);
s32 fldFstoneProcessCommands(fldFstoneWork *work);
s32 fldFstoneInitCollisionMotion(fldFstoneWork *work);
void fstone(UnkTask *task);
BOOL fldShipCanOpenYButtonMenu(void);

#endif
