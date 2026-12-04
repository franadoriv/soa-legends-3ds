#ifndef GAME_MODEL_MODEL_INSTANCE_MOTION_H
#define GAME_MODEL_MODEL_INSTANCE_MOTION_H

#include "game/task.h"
#include "game/model/model_node_utils.h"

typedef struct mldInstanceTextureList {
    void *entries;
    u32 count;
} mldInstanceTextureList;

typedef struct mldInstanceRecordView {
    u8 unk0[0x20];
    mldInstanceTextureList *textures;
} mldInstanceRecordView;

typedef struct mldInstanceDirectoryView {
    u32 recordCount;
    mldInstanceRecordView *records;
} mldInstanceDirectoryView;

typedef struct mldInstanceResourceView {
    u32 unk0;
    s16 referenceCount;
    u8 unk6[2];
    mldInstanceDirectoryView *modelData;
    u8 fileNameBytes[0x20];
    nodeObject *nodeTemplate;
    u8 unk30[0xC];
    u32 flags;
} mldInstanceResourceView;

/* [V] The constructor clears 0x4C bytes and sets these exact fields.
 * [I] Names and complete resource/model layouts remain unknown. */
typedef struct mldModelInstanceView {
    nodeObject *model;
    u32 unk4;
    mldInstanceTextureList *textures;
    u32 unkC;
    mldInstanceResourceView *resource;
    s16 nodeCount, recordIndex;
    u8 unk18[0x1C];
    f32 scaleX, scaleY, scaleZ;
    s32 textureLoadResult;
    u32 unk44;
    mldInstanceTextureList *recordTextures;
} mldModelInstanceView;

typedef struct bActorMotionDescriptorView {
    s16 actionKind, category, handlerKind, motionId;
    u32 flags;
    s16 actionSubtype;
    u8 unkE[6];
    f32 frameStep;
} bActorMotionDescriptorView;

typedef struct bActorShapeMotionLinkView {
    void *sourceMotion, *targetMotion;
    f32 sourceFrame, targetFrame;
} bActorShapeMotionLinkView;

typedef struct bActorMotionStateView {
    u8 unk0[2];
    s16 modelId;
    u8 unk4[2];
    s16 actionKind, actionSubtype;
    u8 unkA[0x52];
    void *motion, *shapeMotion;
    s16 motionId;
    u8 unk66[2];
    f32 frameOrBlendWeight, frameOrBlendStep;
    u32 motionComplete;
    void *sourceMotion, *targetMotion;
    f32 sourceFrame, targetFrame;
    bActorShapeMotionLinkView shapeMotionLink;
    u8 unk94[0x48];
    bActorMotionDescriptorView *descriptors;
    u8 unkE0[4];
    s16 descriptorIndex, requestedDescriptorIndex;
    u8 unkE8[4];
    u32 actionFlags, motionFlags;
    u8 unkF4[0x110];
    s16 idleDescriptorOverride;
    u8 unk206[0x12];
    mldModelInstanceView motionResource;
} bActorMotionStateView;

typedef struct bActorMotionWorkView {
    mldModelInstanceView base;
    bActorMotionStateView *actor;
} bActorMotionWorkView;

mldInstanceResourceView *mldLoadModelInstance(char *, char *, mldModelInstanceView *, s16, u8);
void nodeModifyHierarchyFlags(nodeObject *, u32, u8);
void nodeModifyFlagsRecursive(nodeObject *, u32, u8);
void modelSetHierarchyVisible(nodeObject *, u8);
void modelSetHierarchyVisibleRecursive(nodeObject *, u8);
s32 bActorIsActionMotionAtStart(UnkTask *, s16, s16);
void bActorUpdateMotionStartFlag(UnkTask *);
s32 bActorPollMotionBlendComplete(UnkTask *);
s32 bActorSetMotion(bActorMotionWorkView *, u32, f32, f32, u32, s16, s16);
s32 bActorPlayCurrentDescriptorMotion(UnkTask *);
u32 bActorCurrentDescriptorUsesExternalMotion(UnkTask *);
s32 bActorPlayMotionByAction(UnkTask *, s16, s16);
s16 bActorGetMotionIdForAction(UnkTask *, s16, s16);
s32 bActorStartMotionBlend(bActorMotionWorkView *, s16, s16, s16, f32, f32);

#endif
