#ifndef GAME_MODEL_MODEL_EFFECTS_AND_APPENDS_H
#define GAME_MODEL_MODEL_EFFECTS_AND_APPENDS_H

#include "game/task.h"
#include "game/model/model_node_lookup.h"

/* [V] Field offsets and widths checked against 8008F084-8008F9B8.
 * [I] These partial views describe accesses, not historical type names. */
typedef struct bEffectActorRequestView {
    s16 actorKind, unk2, actorSubtype;
    u8 unk6[0xA];
    s16 unk10;
} bEffectActorRequestView;

typedef struct bEffectCommandView {
    u8 unk0[0xC];
    bEffectActorRequestView *request;
} bEffectCommandView;

typedef struct bEffectActorRenderView {
    u8 unk0[0x154];
    bModelTreeNode *modelRoot;
} bEffectActorRenderView;

typedef struct bEffectOwnerWorkView {
    u8 unk0[8];
    void *textureList;
    u8 unkC[8];
    s16 modelNodeCount;
    u8 unk16[0x1E];
    f32 scaleX, scaleY, scaleZ;
    u8 unk40[4];
    u8 drawMode;
    u8 unk45[7];
    bEffectActorRenderView *render;
} bEffectOwnerWorkView;

typedef struct bEffectModelWorkView {
    UnkTask *owner;
    bEffectActorRequestView *request;
    bModelTreeNode *modelNode;
    u8 unkC[4];
    void *textureList;
    u8 unk14[0x28];
    f32 scaleX, scaleY, scaleZ;
    u8 unk48[4];
    u8 drawMode;
} bEffectModelWorkView;

typedef struct bEffectDetachedPart bEffectDetachedPart;
struct bEffectDetachedPart {
    bEffectDetachedPart *previous, *next;
    u32 stateWord;
    u8 unkC[4];
    s16 partId;
    u8 unk12[2];
};

typedef struct mldAppendTextureListView {
    u32 entriesAddress;
    void *count;
} mldAppendTextureListView;

typedef struct mldAppendModelBlockView {
    u8 unk0[8];
    mldAppendTextureListView textures;
} mldAppendModelBlockView;

typedef struct mldAppendModelTableView {
    s32 count;
    mldAppendModelBlockView *entries[1];
} mldAppendModelTableView;

/* [V] The model-table cursor starts on its count word and reads one word ahead. */
typedef union mldAppendModelWord {
    s32 count;
    mldAppendModelBlockView *model;
} mldAppendModelWord;

/* [V] Callers 8015FB98/8015FCF8 store the returned word as a motion pointer.
 * [I] This unit needs only an opaque view of that record. */
typedef struct mldAppendMotionView mldAppendMotionView;

typedef struct mldAppendMotionTableView {
    s32 count;
    mldAppendMotionView *entries[1];
} mldAppendMotionTableView;

typedef struct mldAppendRecordView {
    u8 unk0[0x14];
    mldAppendModelTableView *models;
    u8 unk18[4];
    mldAppendMotionTableView *motions;
    mldAppendTextureListView *textures;
} mldAppendRecordView;

typedef struct mldAppendWorkView mldAppendWorkView;
struct mldAppendWorkView {
    u8 unk0[0x17C];
    u32 sourceObjectId;
    u8 unk180[0x48];
    mldAppendRecordView *record;
    u8 unk1CC[4];
    mldAppendWorkView *nextAppend;
};

typedef char bEffectDetachedPartSizeCheck[sizeof(bEffectDetachedPart) == 0x14 ? 1 : -1];

s32 bEffectStartShrinkFade(bEffectCommandView *, UnkTask *);
s32 bEffectStartDetachedPartBounce(bEffectCommandView *, UnkTask *);
s32 bEffectStartTargetFadeSequence(bEffectCommandView *, UnkTask *);
void bEffectSetDetachedPartState(s16, s16, u32);
bEffectDetachedPart *bEffectFindDetachedPart(bEffectDetachedPart *, s16);
bEffectDetachedPart *bEffectGetLastDetachedPart(bEffectDetachedPart *);
s32 bEffectRemoveDetachedPart(s16, s16);
s32 bEffectRegisterDetachedPart(s16, s16);
void fn_8008F75C(char *, char *, char *, const char *);
void append(UnkTask *);
mldAppendMotionView *mldFindMotionWithAppends(mldAppendWorkView *, s32);
u32 mapGenerateAppendObjectId(void);
void mapResetAppendObjectIdCounter(void);

#endif
