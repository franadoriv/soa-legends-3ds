#ifndef GAME_FIELD_FLD_SPECIAL_OBJECTS_H
#define GAME_FIELD_FLD_SPECIAL_OBJECTS_H

#include "game/task.h"

/* [V] Access widths and extents checked in 800D9BA0-800DDE60.
 * [I] Original declarations and meanings of unnamed fields remain unknown. */
typedef struct fldSpecialVector { f32 x, y, z; } fldSpecialVector;
typedef struct fldSpecialIntVector { s32 x, y, z; } fldSpecialIntVector;
typedef struct fldSpecialModelNode {
    u32 evalFlags, modelAddress;
    fldSpecialVector position;
    u8 unk14[0x18];
    struct fldSpecialModelNode *child, *sibling;
} fldSpecialModelNode;
typedef struct fldSpecialCollider {
    u8 unk0[8];
    void *ownerId;
    u8 unkC[4];
    u16 unk10, unk12;
    s16 flags;
    u8 unk16[2];
    fldSpecialVector *position;
    u8 unk1C[4];
    fldSpecialIntVector *rotation;
    u16 surfaceFlags;
} fldSpecialCollider;
typedef struct fldSpecialParameters {
    s32 count;
    u32 unk4;
    f32 nearDistance, farDistance;
    s32 sortKeyOffset;
    u32 flags;
    u8 unk18[0xC];
    f32 unk24, unk28, unk2C;
    u32 unk30, unk34;
    s32 discoveryId;
} fldSpecialParameters;
typedef struct fldSpecialMotionTable {
    s32 count;
    void *motions[1];
} fldSpecialMotionTable;
typedef struct fldSpecialResource {
    u32 unk0;
    void *objectId;
    u8 unk8[8];
    fldSpecialParameters *parameters;
    u8 unk14[8];
    fldSpecialMotionTable *motionTable;
} fldSpecialResource;
typedef struct fldSpecialCellUnloadState { s32 unloadRequested; } fldSpecialCellUnloadState;
typedef struct fldSpecialActorWork {
    u8 unk0[8];
    s32 depthFadeMode;
    f32 depthFadeStart, depthFadeEnd;
    u8 unk14[8];
    f32 alphaOffset;
    u8 unk20[0xC];
    s32 visible;
    u8 unk30[8];
    fldSpecialVector position;
    fldSpecialIntVector rotation;
    u8 unk50[0x94];
    void *model, *modelMotion, *secondaryMotion;
    u8 unkF0[0x10];
    void *textureList;
    fldSpecialVector cellLocalPosition;
    u8 unk110[0x5A];
    u8 cellX, cellZ;
    u8 unk16C[0xA];
    u16 flags;
    u8 unk178[0x18];
    f32 modelMotionSpeed;
    u8 unk194[0x24];
    fldSpecialCollider *groundContact, *collider, *discoveryCollider;
    u8 unk1C4[4];
    fldSpecialResource *resource;
    u8 unk1CC[0x20];
    s8 resourcesInitialized;
    u8 unk1ED[0x1F];
    s32 modelNodeCount;
    u8 unk210[0x4C];
    fldSpecialVector *baseNodePositions;
    fldSpecialCellUnloadState *cellUnloadState;
    fldSpecialVector *nodeVelocities, *displacedNodePositions;
} fldSpecialActorWork;
typedef struct fldShieldImpactSpreadWork {
    UnkTask *targetTask;
    s32 startNodeIndex, remainingRings;
    s32 visitedNodes[37];
    s32 visitedCount;
    u32 unkA4;
} fldShieldImpactSpreadWork;
typedef struct fldShieldImpactSpreadTask {
    UnkTask task;
    fldShieldImpactSpreadWork work;
} fldShieldImpactSpreadTask;
typedef struct fldSpecialBox { fldSpecialVector points[8]; } fldSpecialBox;

#ifdef __MWERKS__
typedef char fldSpecialModelNodeSize[sizeof(fldSpecialModelNode) == 0x34 ? 1 : -1];
typedef char fldSpecialActorWorkSize[sizeof(fldSpecialActorWork) == 0x26C ? 1 : -1];
typedef char fldShieldImpactSpreadWorkSize[sizeof(fldShieldImpactSpreadWork) == 0xA8 ? 1 : -1];
typedef char fldSpecialBoxSize[sizeof(fldSpecialBox) == 0x60 ? 1 : -1];
#endif

/* [V] Zero in .sdata2, loaded by fldAsterWall at 0x800DC914. */
extern const f32 lbl_803495E4;

void fldName(UnkTask *task);
void fldSilverShild(UnkTask *task);
void fldShieldStartImpactSpread(UnkTask *task);
void fldShieldImpactSpreadTaskUpdate(UnkTask *task);
void fldShieldGetRingNodeNeighbors(s32 index, s32 *neighbors);
void kyoriB(UnkTask *task);
void fldGansyo(UnkTask *task);
void fldCountModelObjectNodes(fldSpecialModelNode *node, s32 *count);
void fldReadModelObjectPositions(fldSpecialModelNode *node, fldSpecialVector **point);
void fldWriteModelObjectPositions(fldSpecialModelNode *node, fldSpecialVector **point);
void fldAsterWall(UnkTask *task);
void fldStorm1(UnkTask *task);
void fldHakken2(UnkTask *task);
void fldHakken(UnkTask *task);

#endif
