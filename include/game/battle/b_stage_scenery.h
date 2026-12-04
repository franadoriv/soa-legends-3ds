#ifndef GAME_BATTLE_B_STAGE_SCENERY_H
#define GAME_BATTLE_B_STAGE_SCENERY_H

#include "game/task.h"

/* [V] Offsets, widths and strides checked against GEAE8P's twenty functions
 * at 8000ABCC-8000CCBC. [I] Partial layouts, not recovered declarations. */
typedef struct bStageVector3 { f32 x, y, z; } bStageVector3;
typedef struct bStageChunkModel { u32 *vertexChunks; } bStageChunkModel;
typedef struct bStageModelNode {
    u32 evalFlags;
    bStageChunkModel *model;
    u8 unk8[0x24];
    struct bStageModelNode *child, *sibling;
} bStageModelNode;
typedef struct bStageResourceEntry {
    s16 unk0, unk2, unk4, unk6;
    void *modelData;
    char name[0x28];
    struct bStageResourceEntry *previous, *next;
    u8 unk3C[8];
} bStageResourceEntry;
typedef struct bStageSceneryModel {
    bStageModelNode *node;
    void *unk4;
    void **textureList;
    void *motion;
    bStageResourceEntry *resource;
    s16 unk14, modelRecordIndex, drawKind, unk1A;
    bStageVector3 position;
    s32 rotationX, rotationY, rotationZ;
    bStageVector3 scale;
    void *textureLoadResult;
    u8 drawMode, unk45[7];
} bStageSceneryModel;
typedef struct bStageSceneryTaskWork {
    bStageSceneryModel model;
    void *callbackWork;
    u32 unk50, unk54;
} bStageSceneryTaskWork;
typedef struct bStageSceneryGroup {
    bStageSceneryModel *models;
    bStageResourceEntry *resource;
    bStageSceneryTaskWork **modelWork;
    u8 modelCount, unkD[3];
    void *fadeWork;
} bStageSceneryGroup;
typedef struct bStageSceneryState {
    u16 resourceId;
    u8 unk2[6];
    u32 flags;
    u8 unkC[0x14];
    s32 groupIndex;
    void *commandEnd;
    bStageSceneryGroup *groups;
} bStageSceneryState;
typedef struct bStageResourceRequests {
    u16 fileCount;
    char smlName[0x20], sstName[0x20], iconNameStorage[0x3C2];
    void *loadedData[0x20];
    u8 unk484[0x80];
} bStageResourceRequests;
typedef struct bStageSceneryCommand {
    s16 commandId, variant;
    u8 unk4[8];
    void *payload;
} bStageSceneryCommand;
typedef struct bStageCommandPayload {
    s16 modelIndex, nodeIndex;
    u32 unk4;
    bStageVector3 vector;
    s16 duration;
    u8 unk16[0xA];
    s16 moveSpeed, fadeFrames, endpointDelay;
} bStageCommandPayload;
typedef struct bStageWaveDeform {
    bStageVector3 center;
    f32 frequency, amplitude;
    f32 *vertexDistances;
    f32 minimumDistance, maximumDistance;
    bStageVector3 *restPositions;
    u8 distanceMode;
    s8 axis;
    u8 unk26[6];
    f32 falloff, minimumY, maximumY, maximumX, maximumZ;
} bStageWaveDeform;
typedef struct bStageVertexAlphaTree {
    u8 *alpha;
    struct bStageVertexAlphaTree *child, *sibling;
} bStageVertexAlphaTree;
typedef struct bStageArchiveEntry {
    s32 id;
    void *data;
    u32 size, unkC;
} bStageArchiveEntry;

void bStagePrepareResourceRequests(s16);
s32 fn_8000ACE8(void);
f32 vec3Length(const bStageVector3 *);
s32 bStageIsCameraFacingAxis(u8);
s32 bStageGetCameraFade(void *, f32 *, u8);
s32 applyVertexSineWaveDeform(bStageModelNode *, bStageWaveDeform *, f32);
void bStageDrawAnimatedModel(bStageSceneryModel *, f32);
void bStageDrawStaticModel(bStageSceneryModel *);
void bStageScaleVertexAlpha(bStageVertexAlphaTree *, bStageModelNode *, f32);
void bStageCaptureVertexAlpha(bStageVertexAlphaTree *, bStageModelNode *);
void bStageCreateSceneryTask(u8);
void bStageCreateSceneryMoveTask(bStageSceneryCommand *);
void bStageCreateActorMoveTask(bStageSceneryCommand *);
void bStageCreateSceneryRotateTask(bStageSceneryCommand *);
void bStageRunSceneryCommands(bStageSceneryCommand *);
void bStageLinkSceneryCommands(s32, void *);
void bStageRegisterSceneryModel(bStageArchiveEntry *);
void bStageLoadSceneryArchives(void **, void **);
void bStageLoadScenery(void);
void bStageSetFogFadeEnabled(s32);

#endif
