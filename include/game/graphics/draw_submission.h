#ifndef GAME_GRAPHICS_DRAW_SUBMISSION_H
#define GAME_GRAPHICS_DRAW_SUBMISSION_H

#include "types.h"

/* [V] Layouts checked against this unit's loads, stores and drawing callees. */
typedef struct DrawVec3 { f32 x, y, z; } DrawVec3;
typedef struct DrawColorVertex { DrawVec3 position; u32 color; } DrawColorVertex;
typedef struct DrawTextureVertex {
    DrawVec3 position;
    f32 u, v;
    u32 color;
} DrawTextureVertex;
typedef struct DrawStreams {
    DrawVec3 *positions;
    u32 *colors;
    void *textureCoordinates;
} DrawStreams;
typedef struct DrawTextureList { void *entries; u32 count; } DrawTextureList;
typedef struct DrawObject {
    u32 flags;
    void *model;
    DrawVec3 position;
} DrawObject;
typedef struct DrawQueueNode {
    struct DrawQueueNode *previous, *next;
    void *displayList;
    f32 depth;
} DrawQueueNode;
typedef struct DrawScene { s32 number, unknown4; u8 variant; } DrawScene;
typedef struct DrawWorldFlags {
    u8 reserved0[0x88];
    u32 flags88;
    u8 reserved8C[0x164 - 0x8C];
    u32 flags164;
} DrawWorldFlags;
typedef struct DrawRegion { f32 x, y, width, height; } DrawRegion;
typedef struct DrawErrorLine { s16 x, y; char text[0x40]; } DrawErrorLine;
typedef struct dvdMediaChangeLatch { s32 mediaChanged; u32 reserved; } dvdMediaChangeLatch;

/* Compiler-checked extents of the records consumed by the original routines. */
typedef char DrawVec3Size[(sizeof(DrawVec3) == 0xC) ? 1 : -1];
typedef char DrawColorVertexSize[(sizeof(DrawColorVertex) == 0x10) ? 1 : -1];
typedef char DrawTextureVertexSize[(sizeof(DrawTextureVertex) == 0x18) ? 1 : -1];
typedef char DrawQueueNodeSize[(sizeof(DrawQueueNode) == 0x10) ? 1 : -1];
typedef char DrawErrorLineSize[(sizeof(DrawErrorLine) == 0x44) ? 1 : -1];
typedef char dvdMediaChangeLatchSize[(sizeof(dvdMediaChangeLatch) == 8) ? 1 : -1];
typedef char DrawRegionSize[(sizeof(DrawRegion) == 0x10) ? 1 : -1];

void drawSubmitPolygonStreams(DrawStreams *, s32, u32, u32, DrawTextureList *, s16);
void drawSubmitQuadStrip(void *, s32, s32, DrawTextureList *, s16, u32, f32);
void drawSubmitScreenTextureStrip(DrawTextureList *, s16, DrawTextureVertex *, s32, s32, u32);
void drawSubmitScreenColorStrip(DrawColorVertex *, s32, s32, u32);
void drawSubmitLineStreams(DrawStreams *, s32, u32, u32);
void drawSubmitColorStrip3D(DrawColorVertex *, s32, s32, u32);
void drawSubmitTextureStrip3D(DrawTextureList *, s16, DrawTextureVertex *, s32, s32, u32);
void drawSubmitPendingRequest(void);
void drawApplySceneOverrides(void);
void drawDispatchPendingRequest(void);
u32 drawResolveSubmissionFlags(u32);
void drawClearDefaultFlags(void);
void drawSetDefaultFlags(u32);
u32 drawGetOverrideFlags(void);
void drawSetOverrideFlags(u32);
void drawQueueAdvanceBuffer(u32);
s32 drawQueueGetRemainingBytes(void);
void *drawQueueGetWritePointer(void);
void drawQueueInsertDisplayList(s32, f32);
void drawQueueTryInsertDisplayList(s32, f32);
void drawQueueBeginPrimitiveList(void);
void drawQueueClearSortOverride(void);
void drawQueueForceNearSortDepth(void);
void drawQueueBeginDisplayList(void *, u32, s32);
void drawQueueRenderAll(void);
void drawQueueBeginFrame(void);
void drawQueueResetLists(void);
void drawQueueEnable(void);
void drawQueueFreeBuffers(void);
void drawResetAlphaReference(void);
void drawSetAlphaReference(u8);
void drawQueueAllocateBuffers(void);
void dvdClearMediaChangeLatch(void);
s32 dvdGetMediaChangeLatch(void);
s32 sysRunErrorScreen(void);
s32 dvdGetDriveErrorIndex(void);
void drawRenderCaptureLists(void);
void drawRecordCaptureObject(DrawObject *, const DrawRegion *);
void drawResetCaptureLists(void);
void drawInitializeCaptureLists(void);

void fn_801CED24(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate);
void fn_801CED60(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate);
void drawSubmitMotionShapeLinks(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate);
void fn_801CEDD8(DrawObject *object, void *motionLink, void *shapeMotionLink, s32 flags, f32 blendRate);
void fn_801CEE14(DrawObject *object, void *motionLink, s32 flags, f32 blendRate);
void fn_801CEE4C(DrawObject *object, void *motionLink, s32 flags, f32 blendRate);
void drawSubmitMotionLink(DrawObject *object, void *motionLink, s32 flags, f32 blendRate);
void fn_801CEEBC(DrawObject *object, void *motionLink, s32 flags, f32 blendRate);
void fn_801CEEF4(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame);
void fn_801CEF30(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame);
void drawSubmitMotionShape(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame);
void fn_801CEFA8(DrawObject *object, void *motion, void *shapeMotion, s32 flags, f32 frame);
void fn_801CEFE4(DrawObject *object, void *motion, s32 flags, f32 frame);
void fn_801CF020(DrawObject *object, void *motion, s32 flags, f32 frame);
void drawSubmitMotion(DrawObject *object, void *motion, s32 flags, f32 frame);
void fn_801CF090(DrawObject *object, void *motion, s32 flags, f32 frame);
void fn_801CF0C8(DrawObject *object, s32 flags);
void fn_801CF0F8(DrawObject *object, s32 flags);
void drawSubmitObject(DrawObject *object, s32 flags);
void fn_801CF158(DrawObject *object, s32 flags);
void fn_801CF188(DrawObject *model, s32 flags);
void fn_801CF1B8(DrawObject *model, s32 flags);
void drawSubmitModel(DrawObject *model, s32 flags);
void fn_801CF218(DrawObject *model, s32 flags);

#endif
