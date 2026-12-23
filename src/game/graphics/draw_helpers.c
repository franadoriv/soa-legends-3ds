#include "game/graphics/draw_helpers.h"
#include "game/memory.h"

/* [V] Partial unit: all 35 bodies and all owned data are present. The faithful
 * build uses assembly while the documented instruction differences remain. */
extern void *memset(void *, s32, u32);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void drawStatePop(s32);
extern void vecCopy(const void *, void *);
extern void vec3Copy(const void *, void *);
extern void copyAngles(const void *, void *);
extern void transformPointByMatrix(const void *, void *, void *);
extern void bCameraGetPosition(void *);
extern void vecAnglesFromPoints(void *, const void *, const void *);
extern void fn_8001E138(void *, const void *, void *);
extern void unprojectScreenPointAtDepth(drawVec3 *, f32, f32, f32);
extern f32 priorityToDepth(f32);
extern void gfxClearDepthBuffer(void);
extern s32 bIsCaptureBlendEnabled(void);
extern s32 bApplyCaptureBlendPass(void *, s32 *);
extern void bAdvanceCaptureBlendPass(void);
extern void bEffectApplyDrawState(void *, u32, void *, f32);
extern void drawSubmitTextureStrip3D(void *, s32, drawTexturedVertex *, s32, s32, u32);
extern void drawSubmitScreenTextureStrip(void *, s32, drawTexturedVertex *, s32, s32, u32);
extern void drawSubmitScreenColorStrip(drawColoredVertex *, s32, s32, u32);
extern void drawSubmitColorStrip3D(drawColoredVertex *, s32, s32, u32);
extern void fn_802AA2F0(void *, s32, u32);
extern void fn_80290ED4(drawColoredVertex *, s32, s32);
extern void fn_80291064(drawTexturedVertex *, s32, s32);
extern void fn_8028A8C0(drawTexturedVertex *, s32, s32);
extern void fn_80297DC8(u32);
extern void njPushMatrixEx(void), njPopMatrixEx(void);
extern void fn_80286EE8(void), fn_8028B498(void);
extern void njUnitMatrix(s32);
extern void fn_80299040(void *);
extern void njTranslate(s32, f32, f32, f32);
extern void njScale(s32, f32, f32, f32);
extern void njRotateZXY(s32, s32, s32, s32);
extern void njRotateXYZ(s32, s32, s32, s32);
extern void njMultiMatrix(s32, void *);
extern void fn_802947CC(s32);
extern void fn_80298FE4(s32);
extern void fn_8028A058(u32, s32, f32);
extern void fn_80289EC8(drawVec3 *, s32);
extern void fn_8028A054(void);
extern void fn_801CF0F8(void *, u32), fn_801CF0C8(void *, u32);
extern void fn_801CF158(void *, u32), drawSubmitObject(void *, u32);
extern void fn_801CEE4C(void *, void *, u32, f32);
extern void fn_801CEE14(void *, void *, u32, f32);
extern void fn_801CEEBC(void *, void *, u32, f32);
extern void drawSubmitMotionLink(void *, void *, u32, f32);
extern void fn_801CF020(void *, void *, u32, f32);
extern void fn_801CEFE4(void *, void *, u32, f32);
extern void fn_801CF090(void *, void *, u32, f32);
extern void drawSubmitMotion(void *, void *, u32, f32);
extern void fn_801CEF30(void *, void *, void *, u32, f32);
extern void fn_801CEEF4(void *, void *, void *, u32, f32);
extern void fn_801CEFA8(void *, void *, void *, u32, f32);
extern void drawSubmitMotionShape(void *, void *, void *, u32, f32);
extern void fn_801CED60(void *, void *, void *, u32, f32);
extern void fn_801CED24(void *, void *, void *, u32, f32);
extern void fn_801CEDD8(void *, void *, void *, u32, f32);
extern void drawSubmitMotionShapeLinks(void *, void *, void *, u32, f32);
extern u32 lbl_80346748;
extern u32 lbl_80347568;
extern struct { u8 unk0[0x6C]; u32 unk6C; } lbl_8030A10C;
extern struct { u8 unk0[0x18]; f32 unk18; } lbl_803118AC;

/* [V] Numeric primitive-order, color and UV tables, in reference order. */
typedef struct drawFourWords { s32 values[4]; } drawFourWords;
const drawFourWords drawQuadArrayCornerOrder = {{0, 3, 1, 2}};
const drawFourWords drawQuadFlaggedCornerOrder = {{0, 3, 1, 2}};
const drawFourWords drawAxisMarkerColors = {{-1, -65536, -16711936, -16776961}};
s16 spriteQuadUvByteFlips[4][4][2] = {
    {{0, 0}, {255, 0}, {255, 255}, {0, 255}},
    {{0, 255}, {255, 255}, {255, 0}, {0, 0}},
    {{255, 0}, {0, 0}, {0, 255}, {255, 255}},
    {{255, 255}, {0, 255}, {0, 0}, {255, 0}}
};
f32 spriteQuadUvUnitFlips[4][4][2] = {
    {{0, 0}, {0, 1}, {1, 0}, {1, 1}},
    {{0, 1}, {0, 0}, {1, 1}, {1, 0}},
    {{1, 0}, {1, 1}, {0, 0}, {0, 1}},
    {{1, 1}, {1, 0}, {0, 1}, {0, 0}}
};
u32 drawPrimitiveFlags = 0x85000;

#define K(name, value) const drawFloatConstant name = {value}
typedef struct drawFloatConstant { f32 value; } drawFloatConstant;
K(drawNegativeOne, -1.0f);
K(drawColorByteMax, 255.0f);
K(drawUvByteScale, 0.003921569f);
extern const drawFloatConstant drawScreenDepthLimit, drawCapturePriority, drawScreenRectDepth;
extern const drawFloatConstant drawScreenRectAlternateDepth, drawZero, drawOne;
extern const drawFloatConstant drawAngleUnitsPerDegree, spriteQuadDepthLayerOne, spriteQuadDepthLayerTwo;
extern const drawFloatConstant spriteQuadDepthLayerThree, drawScreenWidth;
extern const drawFloatConstant drawScreenHeight, drawAxisMarkerSizeScale, drawScreenCaptureVMax, drawScreenCaptureUMax;

#define ARGB(c) (((u32)(c).alpha << 24) | ((u32)(c).red << 16) | \
                 ((u32)(c).green << 8) | (c).blue)
#define RGBA(c) (((u32)(c).red << 24) | ((u32)(c).green << 16) | \
                 ((u32)(c).blue << 8) | (c).alpha)

/* NON_MATCHING: spriteDrawObjectQuad - Explicit color stores and a cached final alpha improve scheduling after permuter and three manual probes; fifteen scratch-register rows remain, with signed alpha truncation and both state paths preserved. */
void spriteDrawObjectQuad(s32 alternateBlend, drawObjectData *object, s16 textureIndex,
                void *matrix, s16 orientation, s8 depthLayer, f32 alphaOffset)
{
    u32 state[10];
    /* [V] The wide temporary improves allocation; its sole use stores a byte. */
    long long lastAlpha;
    spriteQuadData sprite;
    s16 alpha;
    drawStateInitDefault(state);
    if (alternateBlend != 0) {
        state[7] = 8;
        state[8] = 10;
    }
    if (drawStatePush(state) != 0) {
        memset(&sprite, 0, 0x50);
        sprite.height = sprite.width = object->scale.x;
        sprite.textureList = object->textureList;
        if (textureIndex < 0) textureIndex = 0;
        sprite.textureIndex = textureIndex;
        sprite.roll = object->rotation.roll;
        vecCopy(&object->position, &sprite.position);
        bCameraGetPosition(&sprite.target);
        sprite.colors[0].red = 255;
        sprite.colors[0].green = 255;
        sprite.colors[0].blue = 255;
        alpha = (s32)(drawColorByteMax.value * alphaOffset);
        sprite.colors[0].alpha = alpha + 255;
        sprite.colors[1].alpha = alpha + 255;
        sprite.colors[1].red = 255;
        sprite.colors[1].green = 255;
        lastAlpha = alpha + 255;
        sprite.colors[1].blue = 255;
        sprite.colors[2].alpha = alpha + 255;
        sprite.colors[2].red = 255; sprite.colors[2].green = 255; sprite.colors[2].blue = 255;
        sprite.colors[3].alpha = lastAlpha;
        sprite.colors[3].red = 255; sprite.colors[3].green = 255; sprite.colors[3].blue = 255;
        spriteDrawFacingQuad(&sprite, orientation, matrix, depthLayer);
        drawStatePop(0);
    }
}

/* NON_MATCHING: drawLineColored - Scalar, aggregate, descriptor-pointer and volatile copy probes retain different load/store scheduling and local-array placement; both positions and color words are copied unchanged. */
void drawLineColored(const drawVec3 *start, const drawVec3 *end,
                const u32 *startColor, const u32 *endColor)
{
    s16 unused[2][2];
    u32 colors[2];
    drawVertexArrays data;
    drawVec3 positions[2];
    data.positions = positions;
    data.colors = colors;
    data.uvBytes = unused;
    data.vertexCount = 2;
    positions[0].x = start->x;
    positions[0].y = start->y;
    positions[0].z = start->z;
    positions[1].x = end->x;
    positions[1].y = end->y;
    positions[1].z = end->z;
    colors[0] = *startColor;
    colors[1] = *endColor;
    fn_802AA2F0(&data, 2, 0x40);
}

void drawTexturedWorldQuad(drawWorldQuadData *quad)
{
    /* [V] This initializer emits the final owned .rodata table at 802AD210. */
    s32 order[4] = {0, 3, 1, 2};
    drawTexturedVertex vertices[4];
    s32 *cornerOrder;
    drawTexturedVertex *vertex;
    s32 vertexIndex;
    vertex = vertices;
    cornerOrder = order;
    for (vertexIndex = 0; vertexIndex < 4; vertexIndex++, vertex++) {
        s32 cornerIndex = *cornerOrder++;
        vertex->position.x = quad->positions[cornerIndex].x;
        vertex->position.y = quad->positions[cornerIndex].y;
        vertex->position.z = quad->positions[cornerIndex].z;
        vertex->u = drawUvByteScale.value * quad->uvBytes[cornerIndex][0];
        vertex->v = drawUvByteScale.value * quad->uvBytes[cornerIndex][1];
        vertex->color = ARGB(quad->colors[cornerIndex]);
    }
    drawSubmitTextureStrip3D(quad->textureList, quad->textureIndex, vertices, 4, 1, drawPrimitiveFlags);
}

void drawVertexColoredQuad(drawWorldQuadData *quad)
{
    drawVertexArrays data;
    data.positions = quad->positions;
    data.colors = (u32 *)quad->colors;
    drawQuadFromArrays(quad->textureList, quad->textureIndex, &data, 0);
}

/* [V] The signed conversion bias is emitted by the casts in drawTexturedWorldQuad.
 * Keep the following declarations after that function to retain pool order. */
K(drawScreenDepthLimit, -1.1f);
K(drawCapturePriority, -1.5f);
K(drawScreenRectDepth, 100.0f);
K(drawScreenRectAlternateDepth, 99.98f);
K(drawZero, 0.0f);
K(drawOne, 1.0f);
K(drawAngleUnitsPerDegree, 182.04445f);
K(spriteQuadDepthLayerOne, -5.0f);
K(spriteQuadDepthLayerTwo, -10.0f);
K(spriteQuadDepthLayerThree, -15.0f);

void drawStateSetSpriteFlagPreset(u32 *flagWords)
{
    flagWords[0] = 0x00F00F00;
    flagWords[1] = 0x94062000;
}

/* NON_MATCHING: drawUnprojectedScreenQuad - Depth temporary registers and loop-increment scheduling differ after counted-loop and scheduling/inline probes; both primitive paths, alpha tests and the ordered depth clamp were reviewed. */
void drawUnprojectedScreenQuad(drawScreenQuadData *quad, s8 mode, f32 depthDivisor)
{
    drawVec3 position;
    drawColoredVertex plain[4];
    drawTexturedVertex textured[4];
    s32 transparent = 0;
    f32 depth = drawNegativeOne.value / depthDivisor;
    s32 vertexIndex;
    if (depth > drawScreenDepthLimit.value) depth = drawScreenDepthLimit.value;
    if (mode == 1) transparent = 1;
    if (mode == 2) {
        drawColoredVertex *vertex = plain;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++, vertex++) {
            unprojectScreenPointAtDepth(&position, quad->positions[vertexIndex][0], quad->positions[vertexIndex][1], depth);
            vertex->position.x = position.x;
            vertex->position.y = position.y;
            vertex->position.z = position.z;
            vertex->color = ARGB(quad->colors[vertexIndex]);
            if (quad->colors[vertexIndex].alpha < 255) transparent = 1;
        }
        fn_80290ED4(plain, 4, transparent);
    } else {
        drawTexturedVertex *vertex = textured;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++, vertex++) {
            unprojectScreenPointAtDepth(&position, quad->positions[vertexIndex][0], quad->positions[vertexIndex][1], depth);
            vertex->position.x = position.x;
            vertex->position.y = position.y;
            vertex->position.z = position.z;
            vertex->u = quad->uvs[vertexIndex][0];
            vertex->v = quad->uvs[vertexIndex][1];
            vertex->color = ARGB(quad->colors[vertexIndex]);
            if (quad->colors[vertexIndex].alpha < 255) transparent = 1;
        }
        fn_80297DC8(0x1869E);
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
        fn_8028A8C0(textured, 4, transparent);
        njPopMatrixEx();
    }
}

#pragma dont_inline on
void drawScreenCaptureQuad(drawScreenQuadData *quad, f32 priority)
{
    drawTexturedVertex vertices[4];
    f32 depth;
    fn_80299040(&lbl_80347568);
    fn_80297DC8(0x1869E);
    depth = priorityToDepth(priority);
#define V(n) vertices[n].position.x = quad->positions[n][0]; \
    vertices[n].position.y = quad->positions[n][1]; vertices[n].position.z = depth; \
    vertices[n].u = quad->uvs[n][0]; vertices[n].v = quad->uvs[n][1]; \
    vertices[n].color = *(u32 *)&quad->colors[n]
    V(0); V(1); V(2); V(3);
#undef V
    fn_80291064(vertices, 4, 1);
}
#pragma dont_inline reset

/* NON_MATCHING: drawScreenRectPacket - Explicit shared-corner assignments reproduce both vertex paths but retain different conversion registers; scheduling and contraction probes did not resolve them. */
void drawScreenRectPacket(void *packet)
{
    drawColoredVertex plain[4];
    drawTexturedVertex textured[4];
    u8 *packetBytes = packet;
    f32 depth;
#define S(o) (*(s16 *)(packetBytes + (o)))
#define C(o) (*(drawArgbColor *)(packetBytes + (o)))
    if (lbl_8030A10C.unk6C & 0x20000) depth = drawScreenRectDepth.value;
    else depth = drawScreenRectAlternateDepth.value;
    if (*(void **)(packetBytes + 0x30) != 0) {
        textured[0].position.x = S(0);
        textured[0].position.y = S(2);
        textured[0].u = drawUvByteScale.value * S(0x20);
        textured[0].v = drawUvByteScale.value * S(0x22);
        textured[1].position.x = textured[0].position.x;
        textured[1].position.y = S(6);
        textured[1].u = drawUvByteScale.value * S(0x2C);
        textured[1].v = drawUvByteScale.value * S(0x2E);
        textured[2].position.x = S(4);
        textured[2].position.y = textured[0].position.y;
        textured[2].u = drawUvByteScale.value * S(0x24);
        textured[2].v = drawUvByteScale.value * S(0x26);
        textured[3].position.x = textured[2].position.x;
        textured[3].position.y = textured[1].position.y;
        textured[3].u = drawUvByteScale.value * S(0x28);
        textured[3].v = drawUvByteScale.value * S(0x2A);
        textured[0].position.z = depth;
        textured[0].color = ARGB(C(0x10));
        textured[1].position.z = depth;
        textured[1].color = ARGB(C(0x14));
        textured[2].position.z = depth;
        textured[2].color = ARGB(C(0x18));
        textured[3].position.z = depth;
        textured[3].color = ARGB(C(0x1C));
        drawSubmitScreenTextureStrip(*(void **)(packetBytes + 0x30), S(8), textured, 4, 1, drawPrimitiveFlags);
    } else {
        plain[0].position.x = S(0);
        plain[0].position.y = S(2);
        plain[1].position.x = plain[0].position.x;
        plain[1].position.y = S(6);
        plain[2].position.x = S(4);
        plain[2].position.y = plain[0].position.y;
        plain[3].position.x = plain[2].position.x;
        plain[3].position.y = plain[1].position.y;
        plain[0].position.z = depth;
        plain[0].color = ARGB(C(0x10));
        plain[1].position.z = depth;
        plain[1].color = ARGB(C(0x14));
        plain[2].position.z = depth;
        plain[2].color = ARGB(C(0x18));
        plain[3].position.z = depth;
        plain[3].color = ARGB(C(0x1C));
        drawSubmitScreenColorStrip(plain, 4, 1, drawPrimitiveFlags);
    }
#undef S
#undef C
}

/* NON_MATCHING: drawColorRect - Direct vertex-field copies improve the scalar-temporary version, leaving two reordered xoris conversions; the unusual last X and the flag mask are preserved. */
void drawColorRect(s16 left, s16 top, s16 right, s16 bottom, u32 color,
                f32 scale, f32 priority)
{
    drawColoredVertex vertices[4];
    f32 depth = priorityToDepth(priority);
    vertices[0].position.x = left * scale;
    vertices[0].position.y = top * scale;
    vertices[1].position.x = vertices[0].position.x;
    vertices[1].position.y = bottom * scale;
    vertices[2].position.x = right * scale;
    vertices[2].position.y = vertices[0].position.y;
    /* [V] The original's last x is the scaled first y. */
    vertices[3].position.x = vertices[2].position.y;
    vertices[3].position.y = vertices[1].position.y;
    vertices[0].position.z = depth; vertices[0].color = color;
    vertices[1].position.z = depth; vertices[1].color = color;
    vertices[2].position.z = depth; vertices[2].color = color;
    vertices[3].position.z = depth; vertices[3].color = color;
    drawSubmitScreenColorStrip(vertices, 4, 1, drawPrimitiveFlags & ~0x4000);
}

void spriteCopyQuadUvBytes(s16 (*uvBytes)[2], s16 orientation)
{
    s16 (*sourceUvs)[2];
    if (orientation >= 4) orientation = 0;
    sourceUvs = spriteQuadUvByteFlips[orientation];
    uvBytes[0][0] = sourceUvs[0][0]; uvBytes[0][1] = sourceUvs[0][1];
    uvBytes[1][0] = sourceUvs[1][0]; uvBytes[1][1] = sourceUvs[1][1];
    uvBytes[2][0] = sourceUvs[2][0]; uvBytes[2][1] = sourceUvs[2][1];
    uvBytes[3][0] = sourceUvs[3][0]; uvBytes[3][1] = sourceUvs[3][1];
}

void spriteDrawFacingQuad(spriteQuadData *sprite, s16 orientation, void *matrix, s8 depthLayer)
{
    drawVec3 position;
    drawAngles angles;
    drawTexturedVertex vertices[4];
    f32 depth, x, y;
    f32 (*uv)[2];
    s16 index;
    if (sprite->textureList == 0) return;
    switch (depthLayer) {
    case 1: depth = spriteQuadDepthLayerOne.value; break;
    case 2: depth = spriteQuadDepthLayerTwo.value; break;
    case 3: depth = spriteQuadDepthLayerThree.value; break;
    default: depth = drawZero.value; break;
    }
    if (matrix != 0) transformPointByMatrix(&sprite->position, &position, matrix);
    else vecCopy(&sprite->position, &position);
    vecAnglesFromPoints(&angles, &position, &sprite->target);
    x = sprite->width / 2.0f;
    y = sprite->height / 2.0f;
    index = orientation;
    if (index >= 4) index = 0;
    uv = spriteQuadUvUnitFlips[index];
    vertices[0].u = uv[0][0]; vertices[0].v = uv[0][1];
    vertices[1].u = uv[1][0]; vertices[1].v = uv[1][1];
    vertices[2].u = uv[2][0]; vertices[2].v = uv[2][1];
    vertices[3].u = uv[3][0]; vertices[3].v = uv[3][1];
    vertices[0].position.x = -x; vertices[0].position.y = y;
    vertices[1].position.x = -x; vertices[1].position.y = -y;
    vertices[2].position.x = x; vertices[2].position.y = y;
    vertices[3].position.x = x; vertices[3].position.y = -y;
    vertices[0].position.z = depth; vertices[0].color = ARGB(sprite->colors[0]);
    vertices[1].position.z = depth; vertices[1].color = ARGB(sprite->colors[1]);
    vertices[2].position.z = depth; vertices[2].color = ARGB(sprite->colors[2]);
    vertices[3].position.z = depth; vertices[3].color = ARGB(sprite->colors[3]);
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslate(0, position.x, position.y, position.z);
    if (sprite->roll != 0) {
        njRotateZXY(0, angles.pitch, angles.yaw, sprite->roll);
    } else if (orientation > 3) {
        angles.roll = drawAngleUnitsPerDegree.value * ((orientation - 4) * 90 + 45);
        njRotateZXY(0, angles.pitch, angles.yaw, angles.roll);
    } else {
        njRotateXYZ(0, angles.pitch, angles.yaw, angles.roll);
    }
    drawSubmitTextureStrip3D(sprite->textureList, sprite->textureIndex, vertices, 4, 1, drawPrimitiveFlags);
    njPopMatrixEx();
}

/* [V] The half-size expressions above emit the 0.5f at 803485B0. */
K(drawScreenWidth, 640.0f);
K(drawScreenHeight, 480.0f);
K(drawAxisMarkerSizeScale, 1.5f);

void spriteDrawSegmentQuads(spriteQuadData *sprite)
{
    s32 textured = 0;
    drawVertexArrays *data;
    f32 x, y;
    if (sprite->textureList != 0) textured = 1;
    data = fn_801E1A74(0x10, 1);
    data->positions = fn_801E1A74(0x30, 1);
    data->colors = fn_801E1A74(0x10, 1);
    data->uvBytes = fn_801E1A74(0x10, 1);
    data->vertexCount = 4;
    x = sprite->width / 2.0f;
    y = sprite->height / 2.0f;
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    switch (sprite->axisMode) {
    case 2:
        spriteBuildQuadVertices(data, sprite, 2, x, y);
        drawQuadFromArrays(sprite->textureList, sprite->textureIndex, data, textured);
        /* [V] Intentional fallthrough: mode 2 also draws mode 0. */
    case 0:
        spriteBuildQuadVertices(data, sprite, 0, x, y);
        drawQuadFromArrays(sprite->textureList, sprite->textureIndex, data, textured);
        break;
    case 1:
        spriteBuildQuadVertices(data, sprite, 1, x, y);
        drawQuadFromArrays(sprite->textureList, sprite->textureIndex, data, textured);
        break;
    }
    njPopMatrixEx();
    memFree(data->positions); memFree(data->colors);
    memFree(data->uvBytes); memFree(data);
}

void spriteBuildQuadVertices(drawVertexArrays *arrays, spriteQuadData *sprite, u8 axisMode,
                f32 halfWidth, f32 halfHeight)
{
#define P(n, src, sign) \
    vec3Copy(&(src), &arrays->positions[n]); \
    switch (axisMode) { \
    default: arrays->positions[n].y sign halfHeight; break; \
    case 1: arrays->positions[n].x sign halfWidth; break; \
    case 2: arrays->positions[n].x sign halfWidth; arrays->positions[n].z sign halfHeight; break; \
    }
    P(0, sprite->position, -=);
    arrays->uvBytes[0][0] = 0; arrays->uvBytes[0][1] = 0;
    arrays->colors[0] = RGBA(sprite->colors[0]);
    P(1, sprite->position, +=);
    arrays->uvBytes[1][0] = 255; arrays->uvBytes[1][1] = 0;
    arrays->colors[1] = RGBA(sprite->colors[1]);
    P(2, sprite->target, +=);
    arrays->uvBytes[2][0] = 255; arrays->uvBytes[2][1] = 255;
    arrays->colors[2] = RGBA(sprite->colors[2]);
    P(3, sprite->target, -=);
    arrays->uvBytes[3][0] = 0; arrays->uvBytes[3][1] = 255;
    arrays->colors[3] = RGBA(sprite->colors[3]);
#undef P
}

/* NON_MATCHING: drawAxisCrossMarker - Named-table copy versus local-initializer and array-size probes leave table-load scheduling different; the original's untouched trailing vertex slots are retained. */
void drawAxisCrossMarker(drawVec3 *center, u8 colorIndex, u8 sizeScale)
{
    u32 colors[4];
    /* [V] Six positions are initialized. The original passes 9 to 80289EC8,
     * whose paired-vertex loop consumes eight, including two untouched slots. */
    drawVec3 positions[9];
    f32 size;
    *(drawFourWords *)colors = drawAxisMarkerColors;
    if (colorIndex >= 4) colorIndex = 1;
    size = drawAxisMarkerSizeScale.value * sizeScale;
    positions[0].x = center->x + size;
    positions[0].y = center->y; positions[0].z = center->z;
    positions[1].x = center->x - size;
    positions[1].y = center->y; positions[1].z = center->z;
    positions[2].x = center->x;
    positions[2].y = center->y + size; positions[2].z = center->z;
    positions[3].x = center->x;
    positions[3].y = center->y - size; positions[3].z = center->z;
    positions[4].x = center->x; positions[4].y = center->y;
    positions[4].z = center->z + size;
    positions[5].x = center->x; positions[5].y = center->y;
    positions[5].z = center->z - size;
    fn_8028A058(colors[colorIndex], 0, 0.5f);
    fn_80289EC8(positions, 9);
    fn_8028A054();
}

/* [V] The unsigned conversion in drawAxisCrossMarker emits the second double bias. */
K(drawScreenCaptureVMax, 0.9375f);
K(drawScreenCaptureUMax, 0.625f);
#undef K

/* [V] The original swaps whole 12-byte records, including their bit patterns,
 * and rechecks bounds after drawing rather than assuming the bank is unchanged. */
/* Source-only inline form; no additional binary function name is claimed. */
static inline void texSwapFirstEntryChecked(drawTextureList *bank, u16 textureIndex)
{
    if (textureIndex < bank->count) {
        drawAngles saved = bank->entries[0];
        bank->entries[0] = bank->entries[textureIndex];
        bank->entries[textureIndex] = saved;
    }
}
#define SWAP_RECORD(object, index) if ((index) >= 0) texSwapFirstEntryChecked((object)->textureList, (u16)(index))
#define BEGIN_DRAW() njPushMatrixEx(); fn_80286EE8(); fn_8028B498()
#define TRANSFORM(object) \
    njTranslate(0, (object)->position.x, (object)->position.y, (object)->position.z); \
    njRotateXYZ(0, (object)->rotation.pitch, (object)->rotation.yaw, (object)->rotation.roll); \
    njScale(0, (object)->scale.x, (object)->scale.y, (object)->scale.z)
#define DRAW_STATIC(data, mode) \
    switch (mode) { \
    case 2: fn_801CF0F8((data), lbl_80346748); break; \
    case 4: fn_801CF0C8((data), lbl_80346748); break; \
    case 1: fn_801CF158((data), lbl_80346748); break; \
    case 0: drawSubmitObject((data), lbl_80346748); break; \
    }
#define DRAW_ONE(data, a, mode, weight) \
    switch (mode) { \
    case 2: fn_801CF020((data), (a), lbl_80346748, (weight)); break; \
    case 4: fn_801CEFE4((data), (a), lbl_80346748, (weight)); break; \
    case 1: fn_801CF090((data), (a), lbl_80346748, (weight)); break; \
    case 0: drawSubmitMotion((data), (a), lbl_80346748, (weight)); break; \
    }
#define DRAW_TWO(data, a, b, mode, weight) \
    switch (mode) { \
    case 2: fn_801CEF30((data), (a), (b), lbl_80346748, (weight)); break; \
    case 4: fn_801CEEF4((data), (a), (b), lbl_80346748, (weight)); break; \
    case 1: fn_801CEFA8((data), (a), (b), lbl_80346748, (weight)); break; \
    case 0: drawSubmitMotionShape((data), (a), (b), lbl_80346748, (weight)); break; \
    }

void drawTransformedObjectDegrees(drawObjectData *object)
{
    BEGIN_DRAW();
    njTranslate(0, object->position.x, object->position.y, object->position.z);
    njRotateXYZ(0, (s32)(drawAngleUnitsPerDegree.value * object->rotation.pitch),
                  (s32)(drawAngleUnitsPerDegree.value * object->rotation.yaw),
                  (s32)(drawAngleUnitsPerDegree.value * object->rotation.roll));
    njScale(0, object->scale.x, object->scale.y, object->scale.z);
    if (object->model != 0) { DRAW_STATIC(object->model, object->drawMode); }
    njPopMatrixEx();
}

void drawTransformedObjectMotionShape(drawObjectData *object, s16 textureIndex, void *matrix,
                void *motion, void *shapeMotion, f32 frame)
{
    BEGIN_DRAW();
    if (matrix != 0) njMultiMatrix(0, matrix);
    TRANSFORM(object);
    SWAP_RECORD(object, textureIndex);
    if (object->model != 0) {
        if (motion != 0 && shapeMotion != 0) { DRAW_TWO(object->model, motion, shapeMotion, object->drawMode, frame); }
        else { DRAW_STATIC(object->model, object->drawMode); }
    }
    njPopMatrixEx();
    SWAP_RECORD(object, textureIndex);
}

#ifdef PORT_GUEST
/* A plain colour over the whole screen, drawn in perspective (no picture: a copy of the screen is widened by the drawing
 * side, port/host/gfx_draw.c copy_span): it goes on past both edges of the console's 640 pixels by as much as the port's
 * picture does (port_hud_shift: 0 where the picture is the console's). */
extern s32 port_hud_shift(s32 percent);
static void widen_plain(drawScreenQuadData *quad)
{
    f32 across = (quad->positions[2][0] - quad->positions[0][0]) * ((f32)port_hud_shift(100) / 640.0f);
    quad->positions[0][0] -= across; quad->positions[1][0] -= across;
    quad->positions[2][0] += across; quad->positions[3][0] += across;
}
#define WIDEN_PLAIN(quad) widen_plain(quad)
#else
#define WIDEN_PLAIN(quad) ((void)0)
#endif

/* NON_MATCHING: drawScreenCaptureEffect - Scalar-corner and direct-field probes retain different coordinate/color scheduling; both mode queries, rejection, selected drawing and restoration paths were reviewed. */
void drawScreenCaptureEffect(drawScreenCaptureEffectData *effect)
{
    s32 restore;
    u32 state[10];
    drawScreenQuadData quad;
    s32 selected;
    s16 vertexIndex;
    f32 x, y;
    drawStateInitDefault(state);
    /* [V] selected and restore are assigned only in the first enabled path;
     * the original queries the mode again before consuming them. */
    if (bIsCaptureBlendEnabled() != 0) selected = bApplyCaptureBlendPass(state, &restore);
    else { state[7] = effect->sourceBlend; state[8] = effect->destinationBlend; }
    if (drawStatePush(state) != 0) {
        x = effect->expandX - drawOne.value;
        y = effect->expandY - drawOne.value;
        quad.positions[0][0] = -x; quad.positions[0][1] = -y;
        quad.positions[1][0] = -x; quad.positions[1][1] = drawScreenHeight.value + y;
        quad.positions[2][0] = drawScreenWidth.value + x; quad.positions[2][1] = -y;
        quad.positions[3][0] = drawScreenWidth.value + x;
        quad.positions[3][1] = drawScreenHeight.value + y;
        quad.uvs[0][0] = drawZero.value; quad.uvs[0][1] = drawZero.value;
        quad.uvs[1][0] = drawZero.value; quad.uvs[1][1] = drawScreenCaptureVMax.value;
        quad.uvs[2][0] = drawScreenCaptureUMax.value; quad.uvs[2][1] = drawZero.value;
        quad.uvs[3][0] = drawScreenCaptureUMax.value; quad.uvs[3][1] = drawScreenCaptureVMax.value;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++) {
            quad.colors[vertexIndex].alpha = (s32)(drawColorByteMax.value * effect->alphaOffset) + 255;
            if (effect->quadMode != 2) {
                quad.colors[vertexIndex].red = quad.colors[vertexIndex].green = quad.colors[vertexIndex].blue = 255;
            } else {
                quad.colors[vertexIndex].red = quad.colors[vertexIndex].green = quad.colors[vertexIndex].blue = 128;
            }
        }
        if (effect->quadMode == 2) WIDEN_PLAIN(&quad);
        if (bIsCaptureBlendEnabled() != 0) {
            if (selected != 0) {
                drawUnprojectedScreenQuad(&quad, (s8)effect->quadMode, effect->depthDivisor);
                if (restore != 0) gfxClearDepthBuffer();
            }
        } else {
            drawUnprojectedScreenQuad(&quad, (s8)effect->quadMode, effect->depthDivisor);
        }
        drawStatePop(0);
        bAdvanceCaptureBlendPass();
    }
}

/* NON_MATCHING: drawModelOrTexturedQuad - Preventing drawScreenCaptureQuad auto-inlining restores the call, but scalar/direct-corner probes retain different float registers, scheduling and frame size; both object and screen paths were reviewed. */
void drawModelOrTexturedQuad(drawModelOrCaptureData *draw)
{
    u32 state[10];
    drawScreenQuadData quad;
    f32 x, y;
    if (draw->object != 0) {
        drawStateInitDefault(state);
        bEffectApplyDrawState(state, 0x800000, &draw->object->drawMode, draw->alphaOffset);
        if (drawStatePush(state) != 0) {
            BEGIN_DRAW();
            njUnitMatrix(0);
            njTranslate(0, drawZero.value, drawZero.value, -lbl_803118AC.unk18);
            njRotateXYZ(0, draw->object->rotation.pitch, draw->object->rotation.yaw,
                          draw->object->rotation.roll);
            if (draw->scaleX == drawZero.value) draw->scaleX = drawOne.value;
            if (draw->scaleY == drawZero.value) draw->scaleY = drawOne.value;
            if (draw->scaleZ == drawZero.value) draw->scaleZ = drawOne.value;
            njScale(0, draw->scaleX, draw->scaleY, draw->scaleZ);
            fn_80299040(&lbl_80347568);
            if (draw->object->model != 0) {
                if (draw->motion != 0 && draw->shapeMotion != 0)
                    fn_801CEF30(draw->object->model, draw->motion, draw->shapeMotion, lbl_80346748, draw->frame);
                else if (draw->motion != 0)
                    fn_801CF020(draw->object->model, draw->motion, lbl_80346748, draw->frame);
                else fn_801CF0F8(draw->object->model, lbl_80346748);
            }
            njPopMatrixEx();
            drawStatePop(0);
        }
    } else {
        drawStateInitDefault(state);
        if (drawStatePush(state) != 0) {
            x = draw->scaleX - drawOne.value;
            y = draw->scaleY - drawOne.value;
            quad.positions[0][0] = -x; quad.positions[0][1] = -y;
            quad.positions[1][0] = -x; quad.positions[1][1] = drawScreenHeight.value + y;
            quad.positions[2][0] = drawScreenWidth.value + x; quad.positions[2][1] = -y;
            quad.positions[3][0] = drawScreenWidth.value + x;
            quad.positions[3][1] = drawScreenHeight.value + y;
            quad.uvs[0][0] = drawZero.value; quad.uvs[0][1] = drawZero.value;
            quad.uvs[1][0] = drawZero.value; quad.uvs[1][1] = drawScreenCaptureVMax.value;
            quad.uvs[2][0] = drawScreenCaptureUMax.value; quad.uvs[2][1] = drawZero.value;
            quad.uvs[3][0] = drawScreenCaptureUMax.value; quad.uvs[3][1] = drawScreenCaptureVMax.value;
#define COLOR(n) quad.colors[n].alpha = (s32)(drawColorByteMax.value * draw->alphaOffset) + 255; \
    quad.colors[n].red = quad.colors[n].green = quad.colors[n].blue = 255
            COLOR(0); COLOR(1); COLOR(2); COLOR(3);
#undef COLOR
            drawScreenCaptureQuad(&quad, drawCapturePriority.value);
            drawStatePop(0);
        }
    }
}

void drawTransformedObjectFacing(drawObjectData *object, s16 textureIndex, void *matrix,
                void *motion, void *shapeMotion, s32 faceOrigin, f32 frame)
{
    drawAngles angles;
    drawVec3 position;
    BEGIN_DRAW();
    vecCopy(&object->position, &position);
    copyAngles(&object->rotation, &angles);
    if (matrix != 0) {
        if (faceOrigin != 0) {
            fn_8001E138(&angles, &object->position, matrix);
            angles.roll = object->rotation.roll;
            transformPointByMatrix(&object->position, &position, matrix);
        } else njMultiMatrix(0, matrix);
    } else if (faceOrigin != 0) {
        fn_8001E138(&angles, &object->position, matrix);
        angles.roll = object->rotation.roll;
    }
    njTranslate(0, position.x, position.y, position.z);
    njRotateZXY(0, angles.pitch, angles.yaw, angles.roll);
    njScale(0, object->scale.x, object->scale.y, object->scale.z);
    SWAP_RECORD(object, textureIndex);
    if (object->model != 0) {
        if (motion != 0 && shapeMotion != 0) { DRAW_TWO(object->model, motion, shapeMotion, object->drawMode, frame); }
        else if (motion != 0) { DRAW_ONE(object->model, motion, object->drawMode, frame); }
        else { DRAW_STATIC(object->model, object->drawMode); }
    }
    njPopMatrixEx();
    SWAP_RECORD(object, textureIndex);
}

void drawTransformedObjectMotion(drawObjectData *object, s16 textureIndex, void *matrix, void *motion, f32 frame)
{
    BEGIN_DRAW();
    if (matrix != 0) njMultiMatrix(0, matrix);
    TRANSFORM(object);
    SWAP_RECORD(object, textureIndex);
    if (object->model != 0) {
        if (motion != 0) { DRAW_ONE(object->model, motion, object->drawMode, frame); }
        else { DRAW_STATIC(object->model, object->drawMode); }
    }
    njPopMatrixEx();
    SWAP_RECORD(object, textureIndex);
}

void texCopyEntryChecked(drawTextureList *destination, u16 destinationIndex, drawTextureList *source, u16 sourceIndex)
{
    if (destinationIndex >= destination->count) return;
    if (sourceIndex >= source->count) return;
    destination->entries[destinationIndex] = source->entries[sourceIndex];
}

void drawStaticObject(void *object, u8 drawMode)
{
    DRAW_STATIC(object, drawMode);
}

void drawObjectMotionLink(void *object, void *motionLink, u8 drawMode, f32 blendRate)
{
    switch (drawMode) {
    case 2: fn_801CEE4C(object, motionLink, lbl_80346748, blendRate); break;
    case 4: fn_801CEE14(object, motionLink, lbl_80346748, blendRate); break;
    case 1: fn_801CEEBC(object, motionLink, lbl_80346748, blendRate); break;
    case 0: drawSubmitMotionLink(object, motionLink, lbl_80346748, blendRate); break;
    }
}

void drawObjectMotionLinkDuplicate(void *object, void *motionLink, u8 drawMode, f32 blendRate)
{
    switch (drawMode) {
    case 2: fn_801CEE4C(object, motionLink, lbl_80346748, blendRate); break;
    case 4: fn_801CEE14(object, motionLink, lbl_80346748, blendRate); break;
    case 1: fn_801CEEBC(object, motionLink, lbl_80346748, blendRate); break;
    case 0: drawSubmitMotionLink(object, motionLink, lbl_80346748, blendRate); break;
    }
}

/* NON_MATCHING: drawObjectMotionWrappedAngles - Register locals, widened selectors and an if-chain probe do not reproduce the retained argument registers; all four cases, unsupported selectors and state restoration are preserved. */
void drawObjectMotionWrappedAngles(void *object, void *motion, u8 drawMode, f32 frame)
{
    fn_802947CC(0);
    DRAW_ONE(object, motion, drawMode, frame);
    fn_802947CC(1);
}

void drawObjectMotion(void *object, void *motion, u8 drawMode, f32 frame)
{
    DRAW_ONE(object, motion, drawMode, frame);
}

void drawObjectMotionShape(void *object, void *motion, void *shapeMotion, u8 drawMode, f32 frame)
{
    DRAW_TWO(object, motion, shapeMotion, drawMode, frame);
}

void drawObjectMotionShapeLinks(void *object, void *motionLink, void *shapeLink, u8 drawMode, f32 blendRate)
{
    switch (drawMode) {
    case 2: fn_801CED60(object, motionLink, shapeLink, lbl_80346748, blendRate); break;
    case 4: fn_801CED24(object, motionLink, shapeLink, lbl_80346748, blendRate); break;
    case 1: fn_801CEDD8(object, motionLink, shapeLink, lbl_80346748, blendRate); break;
    case 0: drawSubmitMotionShapeLinks(object, motionLink, shapeLink, lbl_80346748, blendRate); break;
    }
}

void texSelectIndexClamped(drawTextureList *textureList, s16 textureIndex)
{
    if (textureList->count <= (u16)textureIndex) textureIndex = textureList->count - 1;
    fn_80298FE4(textureIndex);
}

/* NON_MATCHING: drawQuadFromArraysWithFlags - Named-table versus local-initializer and counted-loop probes retain different copy/loop registers; both reordered vertex formats and the caller-supplied flags were reviewed. */
void drawQuadFromArraysWithFlags(void *textureList, s32 textureIndex, drawVertexArrays *arrays, s32 texturedEnabled, u32 flags)
{
    s32 order[4];
    drawColoredVertex plain[4];
    drawTexturedVertex textured[4];
    s32 vertexIndex;
    *(drawFourWords *)order = drawQuadFlaggedCornerOrder;
    if (texturedEnabled != 0) {
        drawTexturedVertex *vertex = textured;
        s32 *cornerOrder = order;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++, vertex++) {
            s32 cornerIndex = *cornerOrder++;
            vertex->position.x = arrays->positions[cornerIndex].x;
            vertex->position.y = arrays->positions[cornerIndex].y;
            vertex->position.z = arrays->positions[cornerIndex].z;
            vertex->u = drawUvByteScale.value * arrays->uvBytes[cornerIndex][0];
            vertex->v = drawUvByteScale.value * arrays->uvBytes[cornerIndex][1];
            vertex->color = arrays->colors[cornerIndex];
        }
        drawSubmitTextureStrip3D(textureList, textureIndex, textured, 4, 1, flags);
    } else {
#define V(cornerIndex) plain[cornerIndex].position.x = arrays->positions[order[cornerIndex]].x; \
    plain[cornerIndex].position.y = arrays->positions[order[cornerIndex]].y; \
    plain[cornerIndex].position.z = arrays->positions[order[cornerIndex]].z; \
    plain[cornerIndex].color = arrays->colors[order[cornerIndex]]
        V(0); V(1); V(2); V(3);
#undef V
        drawSubmitColorStrip3D(plain, 4, 1, flags);
    }
}

/* NON_MATCHING: drawQuadFromArrays - Named-table versus local-initializer and counted-loop probes retain different copy/loop registers; both reordered vertex formats and global flags were reviewed. */
void drawQuadFromArrays(void *textureList, s32 textureIndex, drawVertexArrays *arrays, s32 texturedEnabled)
{
    s32 order[4];
    drawColoredVertex plain[4];
    drawTexturedVertex textured[4];
    s32 vertexIndex;
    *(drawFourWords *)order = drawQuadArrayCornerOrder;
    if (texturedEnabled != 0) {
        drawTexturedVertex *vertex = textured;
        s32 *cornerOrder = order;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++, vertex++) {
            s32 cornerIndex = *cornerOrder++;
            vertex->position.x = arrays->positions[cornerIndex].x;
            vertex->position.y = arrays->positions[cornerIndex].y;
            vertex->position.z = arrays->positions[cornerIndex].z;
            vertex->u = drawUvByteScale.value * arrays->uvBytes[cornerIndex][0];
            vertex->v = drawUvByteScale.value * arrays->uvBytes[cornerIndex][1];
            vertex->color = arrays->colors[cornerIndex];
        }
        drawSubmitTextureStrip3D(textureList, textureIndex, textured, 4, 1, drawPrimitiveFlags);
    } else {
#define V(cornerIndex) plain[cornerIndex].position.x = arrays->positions[order[cornerIndex]].x; \
    plain[cornerIndex].position.y = arrays->positions[order[cornerIndex]].y; \
    plain[cornerIndex].position.z = arrays->positions[order[cornerIndex]].z; \
    plain[cornerIndex].color = arrays->colors[order[cornerIndex]]
        V(0); V(1); V(2); V(3);
#undef V
        drawSubmitColorStrip3D(plain, 4, 1, drawPrimitiveFlags);
    }
}

u32 drawGetPrimitiveFlags(void) { return drawPrimitiveFlags; }
void drawSetPrimitiveFlags(u32 flags) { drawPrimitiveFlags = flags; }
u32 drawGetObjectFlags(void) { return lbl_80346748; }
void drawSetObjectFlags(u32 flags) { lbl_80346748 = flags; }
