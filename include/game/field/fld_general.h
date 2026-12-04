#ifndef GAME_FIELD_FLD_GENERAL_H
#define GAME_FIELD_FLD_GENERAL_H
#include "game/task.h"
/* [V] Layouts from the five complete 800D8584-800D9BA0 functions and
 * attachment/grid callees. Unnamed field meanings remain inferred [I]. */
typedef struct fldGeneralVector3 { f32 x, y, z; } fldGeneralVector3;
typedef struct fldGeneralIntVector3 { s32 x, y, z; } fldGeneralIntVector3;
typedef struct fldGeneralParameters {
    u32 count; s32 parentCollisionId;
    u8 pad8[8]; s32 priority; u32 flags;
    u8 pad18[0xC]; s32 model;
    f32 uvScrollU, uvScrollV; u32 rotationStepX, rotationStepY, rotationStepZ;
    s32 visibilityFlag; f32 nearDistance, farDistance;
} fldGeneralParameters;
typedef struct fldGeneralMotionTable { s32 count; void *motions[2]; } fldGeneralMotionTable;
typedef struct fldGeneralMapRecord {
    u32 index, id; u8 pad8[8]; fldGeneralParameters *parameters;
    u8 pad14[8]; fldGeneralMotionTable *motionTable;
} fldGeneralMapRecord;
typedef struct fldGeneralCollisionObject {
    u8 pad0[6]; u16 flags;
    u8 pad8[0x14]; fldGeneralVector3 *position;
    u8 pad20[4]; fldGeneralIntVector3 *rotation;
    u8 pad28[8]; fldGeneralVector3 ownPosition;
    u8 pad3C[0xC]; fldGeneralIntVector3 ownRotation;
} fldGeneralCollisionObject;
typedef struct fldGeneralCellUnloadState { s32 unloadRequested; } fldGeneralCellUnloadState;
typedef struct fldGeneralCameraView { u8 pad0[0x14]; f32 positionY; } fldGeneralCameraView;
typedef struct fldGeneralWork {
    u8 pad0[8]; s32 model; f32 order, depth;
    u8 pad14[8]; f32 alpha;
    u8 pad20[0xC]; s32 visible;
    u8 pad30[8]; fldGeneralVector3 position; fldGeneralIntVector3 rotation;
    u8 pad50[0x94]; void *modelObject; u8 padE8[4]; void *secondaryMotion;
    u8 padF0[0x10]; void *textureList; fldGeneralVector3 cellLocalPosition;
    u8 pad110[0x5A]; u8 cellX, cellZ;
    u8 pad16C[0xA]; u16 flags; u8 pad178[2]; u16 id;
    u8 pad17C[0x38]; fldGeneralCollisionObject *groundObject;
    u8 pad1B8[4]; void *collider;
    u8 pad1C0[8]; fldGeneralMapRecord *mapRecord;
    u8 pad1CC[0x20]; s8 resourcesInitialized;
    u8 pad1ED[0x1F]; s32 hidden;
    u8 pad210[0x4C]; fldGeneralCollisionObject *parentCollisionObject; fldGeneralCellUnloadState *cellUnloadState;
} fldGeneralWork;
void GeneralAlpha(UnkTask *);
void fldGeneralAR(UnkTask *);
void fldGeneralAlpha(UnkTask *);
void fldGeneral(UnkTask *);
void ground(UnkTask *);
#endif
