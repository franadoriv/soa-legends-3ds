#ifndef GAME_EFFECT_EFF_SUPPORT_H
#define GAME_EFFECT_EFF_SUPPORT_H

#include "types.h"

/* [V] motionSetByIndex loads these external .sdata2 symbols as f32; original
 * DOL bytes are 00000000 (zero) and 3F800000 (one), respectively. */
#ifdef __MWERKS__
extern __declspec(section ".sdata2") const f32 lbl_80348D70;
extern __declspec(section ".sdata2") const f32 lbl_80348D74;
extern __declspec(section ".sdata2") const f32 lbl_80348D84, lbl_80348D88;
/* [V] Original DOL word BF800000, loaded at 8009D9D4. */
extern __declspec(section ".sdata2") const f32 lbl_80348D80;
#else
extern const f32 lbl_80348D70, lbl_80348D74, lbl_80348D84, lbl_80348D88;
extern const f32 lbl_80348D80;
#endif

/* [V] Layouts/access widths checked against 8009D294-8009E8B0 and its
 * callees. [I] Field names describe uses, not recovered declarations. */
typedef struct effVectorView { f32 x, y, z; } effVectorView;
typedef struct effAnglesView { s32 x, y, z; } effAnglesView;
typedef struct effMatrixView { f32 values[16]; } effMatrixView;
typedef struct effVertexView { effVectorView position; } effVertexView;
typedef struct effVertexStreamView {
    u32 format, counts;
    effVertexView vertices[1]; /* Variable stride, advanced by vertexAdvanceByFormat. */
} effVertexStreamView;
typedef struct effChunkMeshView {
    effVertexStreamView *vertices;
    s16 *commands;
} effChunkMeshView;
typedef struct effModelNodeView {
    u32 flags;
    effChunkMeshView *mesh;
    effVectorView translation;
    effAnglesView rotation;
    effVectorView scale;
    struct effModelNodeView *child, *sibling;
} effModelNodeView;
typedef struct effUvSnapshotRecord {
    u32 wordCount;
    s16 *polygonChunks, *savedUvWords;
} effUvSnapshotRecord;
typedef struct effUvSnapshot {
    u32 recordCount;
    effUvSnapshotRecord *records;
    effModelNodeView *rootNode;
} effUvSnapshot;
typedef struct effMotionView { u32 keyDataAddress; u32 frameCount; } effMotionView;
typedef struct effMotionTableView { s32 count; effMotionView *motions[1]; } effMotionTableView;
typedef struct effParametersView {
    s32 count;
    u32 values[1]; /* Variable-length word table. */
} effParametersView;
typedef struct effTaskView effTaskView;
typedef void (*effTaskCallback)(effTaskView *);
typedef struct effResourceView {
    u32 unknown, id;
    u8 reserved08[8];
    effParametersView *parameters;
    u8 reserved14[8];
    effMotionTableView *motions;
    u8 reserved20[0x18];
    effTaskView *task;
} effResourceView;

static inline effParametersView *D294ResourceParameters(effResourceView *resource)
{
    return resource->parameters;
}

typedef struct effActorContextView {
    u8 reserved000[0x178];
    s32 attachmentState;
    u32 targetId, node;
    effVectorView translation;
    effAnglesView rotation;
    u8 reserved19C[4];
    s32 hidden;
} effActorContextView;
typedef struct effTextureEntryView { u32 words[3]; } effTextureEntryView;
typedef struct effTextureListView { effTextureEntryView *entries; u32 flags; } effTextureListView;
typedef struct effWorkView {
    u8 reserved000[0x14];
    u32 mask, flags;
    f32 alpha;
    u32 color[3], mode;
    s32 blendSource, blendDestination;
    effVectorView translation;
    effAnglesView rotation;
    effVectorView scale;
    u8 reserved05C[0x88];
    void *model;
    effMotionView *motion, *secondaryMotion;
    u8 reserved0F0[0x10];
    effTextureListView *texture;
    u8 reserved104[0x68];
    u16 transformed;
    u8 reserved16E[8];
    u16 drawFlags, id, resourceId;
    u8 reserved17C[8];
    s32 hidden;
    u8 reserved188[4];
    f32 frame, speed;
    u8 reserved194[4];
    s32 ended;
    u8 reserved19C[0x20];
    void *unknown1BC;
    u8 reserved1C0[8];
    effResourceView *resource;
    u8 reserved1CC[0xC];
    effActorContextView *attachmentContext;
    u32 idOffset;
    u8 reserved1E0[0x5A];
    u16 parameterFlags;
    u8 reserved23C[0x20];
    void *unknown25C, *unknown260, *childTaskPool, *unknown268;
    u8 reserved26C[4];
} effWorkView;
struct effTaskView {
    /* [V] This private view types +0x0C and +0x19, which the lead-owned
     * UnkTask layout still leaves as byte arrays. Same 0x40-byte ABI. */
    effTaskCallback callback;
    effTaskView *next, *parent, *previous;
    u32 workSize;
    s32 priority;
    u8 flags, state, unknown1A, kind;
    u8 reserved1C[4];
    f32 order;
    effWorkView *work;
    u8 reserved28[0x18];
};
typedef struct effTaskPool { effTaskView **tasks; u32 count; } effTaskPool;
typedef struct effControllerTransform {
    u32 targetId, node;
    effVectorView translation;
    effAnglesView rotation;
} effControllerTransform;
typedef struct effDrawStateView {
    u32 flags, mask, mode;
    f32 alpha;
    u32 color[3];
    s32 blendSource, blendDestination;
    u32 drawMode;
} effDrawStateView;

#ifdef __MWERKS__
typedef char effModelNodeViewSize[sizeof(effModelNodeView) == 0x34 ? 1 : -1];
typedef char effUvSnapshotRecordSize[sizeof(effUvSnapshotRecord) == 0xC ? 1 : -1];
typedef char effUvSnapshotSize[sizeof(effUvSnapshot) == 0xC ? 1 : -1];
typedef char effTaskViewSize[sizeof(effTaskView) == 0x40 ? 1 : -1];
typedef char effWorkViewSize[sizeof(effWorkView) == 0x270 ? 1 : -1];
typedef char effDrawStateViewSize[sizeof(effDrawStateView) == 0x28 ? 1 : -1];
#endif

void effCountUvSnapshotStorage(effModelNodeView *, u32 *, u32 *);
void effCollectUvSnapshotRecords(effModelNodeView *, effUvSnapshotRecord **, s16 **);
effUvSnapshot *effCreateUvSnapshot(effModelNodeView *);
effWorkView *motionSetSecondaryByIndex(effWorkView *, s32);
effWorkView *motionSetByIndex(effWorkView *, s32, f32);
effTaskView *effCreateParticleTask(effTaskView *, effTaskCallback, s16, effResourceView *);
void effPushModelDrawState(effWorkView *);
void effDrawModelAndAdvanceMotion(effWorkView *, s32, u32);
effWorkView *effInitParameterFlags(effWorkView *);
void effSetControllerTransform(effWorkView *, effControllerTransform *);
f32 meshCalcMaxVertexDistance(u32, effMatrixView *, effChunkMeshView *, effVectorView *);
f32 effCalcNodeTreeMaxRadius(u32, effMatrixView *, effModelNodeView *, effVectorView *, f32);
f32 effCalcScaledModelRadius(u32, effModelNodeView *, effVectorView *);
u8 effColorFloatToByte(f32);
f32 effColorByteToFloat(u8);
u8 effSignedColorFloatToByte(f32);
f32 effColorByteToSignedFloat(u8);
effTaskView *effFindReusableTask(effTaskPool *, s32);
void taskRunList(effTaskView *);
effTaskView *effClearTaskCallback(effTaskView *);
void taskPoolDestroyTasks(effTaskPool *, s32);
void effDestroyTaskPool(effTaskPool *, s32);
effTaskPool *taskPoolReleaseSlot(effTaskPool *, s32);
s32 taskPoolInsertFirstFree(effTaskPool *, effTaskView *, s32);

#endif
