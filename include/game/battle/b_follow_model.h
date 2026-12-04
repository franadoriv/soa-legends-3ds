#ifndef GAME_BATTLE_B_FOLLOW_MODEL_H
#define GAME_BATTLE_B_FOLLOW_MODEL_H

#include "game/task.h"

/* [V] Layouts are checked against the loads/stores in 80061FCC-80067E8C.
 * [I] Descriptive names follow observed uses; unrecovered meanings remain unknown. */
typedef struct bFollowModelMotionHeader {
    u32 unk0, frameCount;
} bFollowModelMotionHeader;

typedef struct bFollowModelActionDescriptor {
    s16 actionKind, category, callbackKind, unk6;
    u32 flags;
    s16 actionSubtype, unkE;
    f32 blendDurationOrMoveSpeed, frameStepOrTurnRate;
} bFollowModelActionDescriptor;

typedef struct bFollowModelActorView {
    u8 actorId, unk1;
    s16 unk2;
    u8 targetId, unk5;
    s16 actionKind, actionSubtype;
    u8 unkA[8];
    s16 actionState;
    u8 unk14[6];
    s16 unk1A, previousActionKind;
    u8 unk1E[2];
    s16 unk20;
    u8 unk22[0x2E];
    u32 unk50;
    u8 unk54[8];
    bFollowModelMotionHeader *motion;
    void *shapeMotion;
    u32 unk64;
    f32 motionFrame;
    f32 blendStep;
    s32 motionFinished;
    f32 motionLinks[16];
    u8 unkB4[0x28];
    bFollowModelActionDescriptor *descriptors;
    UnkTaskCallback actionCallback;
    s16 descriptorIndex, transitionDescriptorIndex, previousDescriptorIndex, drawDescriptorIndex;
    u32 actionFlags, stateFlags;
    u32 unkF4;
    f32 savedPosition[3];
    u8 unk104[0x18];
    f32 turnYaw, targetTurnYaw, turnStep, turnRate, moveSpeed;
    u32 unk130, actionComplete;
    s16 actionStartDelay;
    u8 unk13A[0x1A];
    void *drawNodes, *clonedNodes;
    f32 modelHeight;
    u32 unk160;
    f32 fade;
    u8 unk168[0xC];
    u32 unk174, unk178;
    u8 unk17C[0x60];
    void *unk1DC;
    u8 unk1E0[0x14];
    void *unk1F4;
    s16 unk1F8, unk1FA;
    void *matrixOverride;
    u8 unk200[8];
    f32 unk208;
} bFollowModelActorView;

typedef struct bFollowModelConfigView {
    u8 unk0[0xC];
    char resourceName[0x20];
    void *modelNodes, *commands;
} bFollowModelConfigView;

typedef struct bFollowModelTaskWork {
    u8 unk0[8];
    void *textureList;
    u32 unkC;
    bFollowModelConfigView *config;
    u8 unk14[8];
    f32 position[3];
    s32 angles[3];
    f32 scale[3];
    u8 unk40[4];
    u8 drawFlags;
    u8 unk45[3];
    void *textureVariants;
    bFollowModelActorView *actor;
} bFollowModelTaskWork;

typedef struct bFollowModelControl {
    UnkTask *ownerTask;
    u32 movementActive;
    f32 offsetX, offsetY, offsetZ;
    f32 baseOffsetX, baseHeight, baseOffsetZ;
    f32 height;
    f32 orbitAngles[3];
    f32 unk30, unk34, unk38;
    f32 localAngles[3];
    u32 unk48, unk4C;
    f32 roll;
    u8 unk54[0xC];
    s32 bobPhase;
    f32 bobSpeed, bobAmplitude, fade;
    s32 savedYaw;
    u32 unk74;
    f32 orbitYawStep;
    u32 flags;
    s16 watchedActionKind, unk82, releaseFrame, unk86, playbackMode, loopStartFrame, loopEndFrame, targetStatus, targetActorId, modelActorId;
    s16 resourceIndex;
} bFollowModelControl;

typedef struct bFollowModelFadeParams {
    u8 unk0[0x10];
    s16 direction, holdFrames, fadeFrames;
} bFollowModelFadeParams;

typedef struct bFollowModelFadeWork {
    UnkTask *ownerTask;
    bFollowModelFadeParams *params;
    f32 fadeStep;
    s16 frameCounter;
} bFollowModelFadeWork;

typedef struct bFollowModelPlaybackWork {
    UnkTask *ownerTask;
    s16 watchedActionKind, playbackMode, loopStartFrame, loopEndFrame;
} bFollowModelPlaybackWork;

typedef struct bFollowModelHeightWork {
    UnkTask *ownerTask;
    f32 heightStep, returnStepOrYawDelta;
    s16 durationOrActionKind, dipFramesOrLoopEnd, totalFramesOrLoopStart, watchedActionKind, yawRestMode;
} bFollowModelHeightWork;

typedef struct bFollowModelStatusWork {
    UnkTask *ownerTask;
    s16 watchedActionKind, status;
} bFollowModelStatusWork;

typedef struct bFollowModelRestoreHeightWork {
    UnkTask *ownerTask;
    f32 heightStep;
    s16 duration;
} bFollowModelRestoreHeightWork;

typedef struct bFollowModelMovementWork {
    UnkTask *ownerTask;
    f32 startPosition[3], targetPosition[3], displacement[3];
    u8 unk28[0xC];
    f32 positionStep[3], returnPosition[3], midpoint[3], rotatedOffset[3], savedTargetScale[3];
    f32 halfDistanceXZ, approachScale, heightOffset, savedTargetValue;
    s16 firstPhaseFrames, movementFrames, movementMode, frameCounter;
    void *targetMatrix;
    s32 targetAngles[3];
    s16 savedActionKind, savedActionSubtype, movementPhase, applyActionFrame;
    s32 affectTarget;
} bFollowModelMovementWork;

typedef struct bFollowModelTargetInputView {
    u8 unk0[0x1C];
    u32 statusFlags;
    u8 unk20[0xE0];
    s8 textureVariant;
} bFollowModelTargetInputView;

typedef struct bFollowModelTextureEntryView {
    u32 unk0, unk4;
    void *texture;
} bFollowModelTextureEntryView;
typedef struct bFollowModelTextureVariantsView {
    bFollowModelTextureEntryView *entries;
} bFollowModelTextureVariantsView;
typedef struct bFollowModelTextureListView {
    bFollowModelTextureEntryView *entries;
} bFollowModelTextureListView;
typedef struct bFollowModelTextureWorkView {
    u8 unk0[8];
    bFollowModelTextureListView *textureList;
    u8 unkC[0x3C];
    bFollowModelTextureVariantsView *textureVariants;
} bFollowModelTextureWorkView;

typedef struct bFollowModelTemplateView { u32 unk0[19]; } bFollowModelTemplateView;
typedef struct bFollowModelLoadContextView {
    u32 unk0;
    bFollowModelTemplateView *modelTemplate;
} bFollowModelLoadContextView;
typedef struct bModelStdTableView {
    s16 commandId, category;
    bFollowModelLoadContextView *loadContext;
    u32 unk8;
    bFollowModelActionDescriptor *descriptors;
} bModelStdTableView;

void bFollowModelFadeTask(UnkTask *task);
void bFollowModelResetOrbitYawTask(UnkTask *task);
void bFollowModelConfigurePlaybackTask(UnkTask *task);
void bFollowModelShortMotionLoopTask(UnkTask *task);
void bFollowModelDipAndRiseTask(UnkTask *task);
void bFollowModelAnimateStatusTask(UnkTask *task);
void bFollowModelRestoreHeightTask(UnkTask *task);
void bFollowModelLowerAndTurnTask(UnkTask *task);
void bFollowModelMoveRelativeToTargetTask(UnkTask *task);
void bFollowModelSpinOrbitTask(UnkTask *task);
void bFollowModelSetBaseOffsetTask(UnkTask *task);
void bFollowModelSpinLocalTask(UnkTask *task);
void bFollowModelTiltLocalTask(UnkTask *task);
void bFollowModelBobTask(UnkTask *task);
void bFollowModelOverrideTransformTask(UnkTask *task);
s32 fn_80065490(void);
void bFollowModelSyncTargetYaw(UnkTask *task, UnkTask *other);
void bFollowModelUpdateTargetStatus(void);
void bFollowModelSelectTextureVariant(s16 variantIndex);
void bFollowModelAdvanceFrame(UnkTask *task, s16 index);
void bFollowModelDrawAndAdvanceMotion(UnkTask *task, s16 index);
void bFollowModelSimpleActionTask(UnkTask *task);
void bFollowModelAppearActionTask(UnkTask *task);
void bFollowModelMirrorActionTask(UnkTask *task);
s32 bFollowModelFindActionDescriptor(bFollowModelTaskWork *work, s16 actionKind, s16 actionSubtype, s8 queryOnly);
s32 bFollowModelTryMirrorTargetAction(UnkTask *task);
void bFollowModelTask(UnkTask *task);
void bFollowModelCreateFromStdTable(bModelStdTableView *command);
void bStdDispatchModelCreation(bModelStdTableView *command);

#endif
