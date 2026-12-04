#ifndef GAME_GRAPHICS_DRAW_HELPERS_H
#define GAME_GRAPHICS_DRAW_HELPERS_H

#include "types.h"

/* [V] Field offsets and array strides are checked against GEAE8P instructions.
 * [I] These are partial access layouts, not recovered historical types. */
typedef struct drawVec3 { f32 x, y, z; } drawVec3;
typedef struct drawAngles { s32 pitch, yaw, roll; } drawAngles;
typedef struct drawArgbColor { u8 alpha, red, green, blue; } drawArgbColor;
typedef struct drawColoredVertex { drawVec3 position; u32 color; } drawColoredVertex;
typedef struct drawTexturedVertex {
    drawVec3 position; f32 u, v; u32 color;
} drawTexturedVertex;
typedef struct drawScreenQuadData {
    f32 positions[4][2]; u8 unk20[8]; drawArgbColor colors[4]; f32 uvs[4][2];
} drawScreenQuadData;
typedef struct spriteQuadData {
    u8 axisMode; u8 unk1[3]; drawVec3 position, target;
    u8 unk1C[0xC]; f32 width, height; s32 roll; s16 textureIndex;
    u8 unk36[6]; drawArgbColor colors[4]; void *textureList;
} spriteQuadData;
typedef struct drawWorldQuadData {
    u32 unk0; drawVec3 positions[4]; s16 textureIndex; u8 unk36[6];
    drawArgbColor colors[4]; s16 uvBytes[4][2]; void *textureList;
} drawWorldQuadData;
typedef struct drawVertexArrays {
    drawVec3 *positions; u32 *colors; s16 (*uvBytes)[2]; u32 vertexCount;
} drawVertexArrays;
typedef struct drawTextureList { drawAngles *entries; u32 count; } drawTextureList;
typedef struct drawObjectData {
    void *model; u8 unk4[4]; drawTextureList *textureList; u8 unkC[0x10];
    drawVec3 position; drawAngles rotation; drawVec3 scale;
    u32 unk40; u8 drawMode; u8 unk45[3];
} drawObjectData;
typedef struct drawScreenCaptureEffectData {
    u8 unk0[0x10]; f32 alphaOffset, expandX, expandY; u8 unk1C[4];
    f32 depthDivisor; s16 quadMode, sourceBlend, destinationBlend;
} drawScreenCaptureEffectData;
typedef struct drawModelOrCaptureData {
    drawObjectData *object; void *motion, *shapeMotion;
    f32 frame, alphaOffset, scaleX, scaleY, scaleZ;
} drawModelOrCaptureData;

typedef char spriteQuadDataSize[sizeof(spriteQuadData) == 0x50 ? 1 : -1];
typedef char drawScreenQuadDataSize[sizeof(drawScreenQuadData) == 0x58 ? 1 : -1];
typedef char drawWorldQuadDataSize[sizeof(drawWorldQuadData) == 0x60 ? 1 : -1];
typedef char drawObjectDataSize[sizeof(drawObjectData) == 0x48 ? 1 : -1];

void spriteDrawObjectQuad(s32, drawObjectData *, s16, void *, s16, s8, f32);
void drawLineColored(const drawVec3 *, const drawVec3 *, const u32 *, const u32 *);
void drawTexturedWorldQuad(drawWorldQuadData *);
void drawVertexColoredQuad(drawWorldQuadData *);
void drawStateSetSpriteFlagPreset(u32 *);
void drawUnprojectedScreenQuad(drawScreenQuadData *, s8, f32);
void drawScreenCaptureQuad(drawScreenQuadData *, f32);
void drawScreenRectPacket(void *);
void drawColorRect(s16, s16, s16, s16, u32, f32, f32);
void spriteCopyQuadUvBytes(s16 (*)[2], s16);
void spriteDrawFacingQuad(spriteQuadData *, s16, void *, s8);
void spriteDrawSegmentQuads(spriteQuadData *);
void spriteBuildQuadVertices(drawVertexArrays *, spriteQuadData *, u8, f32, f32);
void drawAxisCrossMarker(drawVec3 *, u8, u8);
void drawTransformedObjectDegrees(drawObjectData *);
void drawTransformedObjectMotionShape(drawObjectData *, s16, void *, void *, void *, f32);
void drawScreenCaptureEffect(drawScreenCaptureEffectData *);
void drawModelOrTexturedQuad(drawModelOrCaptureData *);
void drawTransformedObjectFacing(drawObjectData *, s16, void *, void *, void *, s32, f32);
void drawTransformedObjectMotion(drawObjectData *, s16, void *, void *, f32);
void texCopyEntryChecked(drawTextureList *, u16, drawTextureList *, u16);
void drawStaticObject(void *, u8);
void drawObjectMotionLink(void *, void *, u8, f32);
void drawObjectMotionLinkDuplicate(void *, void *, u8, f32);
void drawObjectMotionWrappedAngles(void *, void *, u8, f32);
void drawObjectMotion(void *, void *, u8, f32);
void drawObjectMotionShape(void *, void *, void *, u8, f32);
void drawObjectMotionShapeLinks(void *, void *, void *, u8, f32);
void texSelectIndexClamped(drawTextureList *, s16);
void drawQuadFromArraysWithFlags(void *, s32, drawVertexArrays *, s32, u32);
void drawQuadFromArrays(void *, s32, drawVertexArrays *, s32);
u32 drawGetPrimitiveFlags(void);
void drawSetPrimitiveFlags(u32);
u32 drawGetObjectFlags(void);
void drawSetObjectFlags(u32);

#endif
