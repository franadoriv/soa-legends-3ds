#ifndef GAME_BATTLE_B_STAGE_MODELS_H
#define GAME_BATTLE_B_STAGE_MODELS_H

#include "game/task.h"
#include "game/model/mld_record_access.h"
#include "game/model/model_node_utils.h"

/* [V] Access widths, offsets and the 0x4C/0x14 strides were checked against
 * GEAE8P 8007DFC0-8007EBBC. [I] These are access layouts, not original names. */
typedef struct bStageVector { f32 x, y, z; } bStageVector;
typedef struct bStageTextureListView { u32 entries; } bStageTextureListView;
typedef struct bStageResourceView {
    u8 unk0[8];
    mldRecordDirectory *model;
} bStageResourceView;
typedef struct bStageModelView {
    nodeObject *node;
    u32 unk4;
    bStageTextureListView *textureList;
    void *unkC;
    bStageResourceView *resource;
    s16 unk14, modelRecordIndex, taskCallbackIndex, unk1A;
    bStageVector position;
    s32 pitchDegrees, yawDegrees, rollDegrees;
    f32 scaleX, scaleY;
    s32 result;
    s32 textureLoadResult;
    u32 unk44, unk48;
} bStageModelView;
typedef struct bStageModelParameters {
    f32 phase, delta;
    u32 unk8, unkC, unk10;
    void *vertexDistances;
    u32 unk18, unk1C;
    void *vertexPositions;
    u32 unk24, unk28, unk2C;
    s32 unk30, fogEnabled, fogColor;
    f32 fogDistanceScale;
} bStageModelParameters;
typedef struct bStageModelState {
    u16 frame, delay;
    s16 condition;
    u8 unk6[2];
    void *savedModel;
    bStageModelParameters parameters;
} bStageModelState;
typedef struct bStageModelWork {
    bStageModelView actor;
    bStageModelState *state;
    u32 unk50, unk54;
} bStageModelWork;
typedef struct bStageTaskView {
    u8 unk0[0xC];
    void *request;
    u8 unk10[8];
    u8 flags, state;
    u8 unk1A[0xA];
    bStageModelWork *work;
} bStageTaskView;
typedef struct bStageWaveRequest {
    s16 actor, node;
    bStageModelParameters parameters;
} bStageWaveRequest;
typedef struct bStageModelGroup {
    bStageModelView *actors;
    bStageResourceView *resource;
    void *unk8;
    u8 count, unkD[3];
    void *unk10;
} bStageModelGroup;
typedef struct bStageStateView {
    u8 unk0[8];
    s32 flags;
    u32 unkC;
    f32 cameraFadeStep, modelFadeStep;
    s32 fogColor;
    f32 fogDistanceScale;
    s32 groupIndex;
    void *unk24;
    bStageModelGroup *groups;
} bStageStateView;
typedef struct bStageModelRecordView {
    nodeObject *node;
    u32 unk4;
    bStageTextureListView textureList;
} bStageModelRecordView;
typedef struct bModelDrawStateView {
    u32 flags;
    s32 attributeAndMask;
    u32 attributeOrMask;
    f32 materialAlpha, materialRed, materialGreen, materialBlue;
    s32 sourceBlend, destinationBlend, fogEnabled;
} bModelDrawStateView;

void bStageCreateNodeWaveTask(bStageTaskView *);
void bStageSpawnRequestTasks(bStageTaskView *);
void bStageCreateGroupModels(bStageTaskView *);
s32 getGroundHeight(f32 *);
s32 bStageStartCameraModelFadeIn(u16);
s32 bStageStartCameraModelFadeOut(u16);
s32 bStageStartModelFadeIn(u16);
s32 bStageStartModelFadeOut(u16);
void bStageSetCameraFadeDisabled(s32);
void bStageScrollModelUvTask(bStageTaskView *);
void bStageDeformModelWaveTask(bStageTaskView *);
/* [V] This callback consumes r4; r3 is unused in 8007E678. */
void bModelForceAlphaBlendDrawState(void *, bModelDrawStateView *);
void bStageDrawCameraFadedModelTask(bStageTaskView *);
void bStageDrawFadedModelTask(bStageTaskView *);
void bStageCreateModelTask(u8);
s32 bActorGetResult(s32);
s32 bActorIsAdjacentToTarget(s32, s32);

#endif
