#include "game/graphics/draw2d.h"

typedef fscranimPoint2D drawPoint2D;
typedef drawScreenTextureVertex drawTextureVertex;
typedef drawQuadOrder drawVertexOrder;

extern mainScreenVertex lbl_80308DF0[4];
extern drawTextureVertex lbl_80308E30[4];
extern drawArgbColor _nj_constant_material_;
extern f32 njSin(s32);
extern f32 njCos(s32);
extern f32 fn_80291A5C(f32);
extern void fn_80299040(void *);
extern s32 fn_80298FE4(s32);
extern void fn_80291064(drawTextureVertex *, s32, s32);
extern void fn_80290ED4(mainScreenVertex *, s32, s32);

const drawVertexOrder drawQuadPositiveCrossOrder = {{0, 3, 1, 2}};
const drawVertexOrder drawQuadNonpositiveCrossOrder = {{0, 1, 3, 2}};

/* NON_MATCHING: spriteDrawTile - Quantized loads and stores use the original GQRs; conversion scratch, stack/register scheduling and pool differences remain. */
void spriteDrawTile(spriteTileDraw *sprite, s32 tileIndex, u32 flags, f32 depth)
{
    drawPoint2D corners[4];
    register spriteTile *tile = &sprite->tiles[tileIndex];
    register f32 x, y, width, height;
    register f32 u0, v0, u1, v1;
    u32 color;
    s32 cornerIndex;

    asm { psq_l x, 4(tile), 1, 5 }
    asm { psq_l y, 6(tile), 1, 5 }
    asm { psq_l width, 0(tile), 1, 5 }
    asm { psq_l height, 2(tile), 1, 5 }
    width *= sprite->scaleX;
    height *= sprite->scaleY;
    corners[0].x = -1.0f * x;
    corners[0].y = -1.0f * y;
    corners[1].x = width - x;
    corners[1].y = corners[0].y;
    corners[2].x = corners[1].x;
    corners[2].y = height - y;
    corners[3].x = corners[0].x;
    corners[3].y = corners[2].y;
    if (flags & 1) {
        f32 sine = njSin(sprite->angle);
        f32 cosine = njCos(sprite->angle);
        for (cornerIndex = 0; cornerIndex < 4; cornerIndex++) {
            f32 oldX = corners[cornerIndex].x;
            f32 oldY = corners[cornerIndex].y;
            corners[cornerIndex].y = sine * oldX + cosine * oldY;
            corners[cornerIndex].x = cosine * oldX - sine * oldY;
        }
    }
    asm { psq_l u0, 8(tile), 1, 5 }
    u0 /= 255.0f;
    asm { psq_l v0, 10(tile), 1, 5 }
    v0 /= 255.0f;
    asm { psq_l u1, 12(tile), 1, 5 }
    u1 /= 255.0f;
    asm { psq_l v1, 14(tile), 1, 5 }
    v1 /= 255.0f;
    if (u0 >= 1.0f) u0 = 1.0f;
    if (v0 >= 1.0f) v0 = 1.0f;
    if (u1 >= 1.0f) u1 = 1.0f;
    if (v1 >= 1.0f) v1 = 1.0f;
    if (flags & 2) {
        register f32 alpha255 = _nj_constant_material_.alpha * 255.0f;
        register f32 red255 = _nj_constant_material_.red * 255.0f;
        register f32 green255 = _nj_constant_material_.green * 255.0f;
        register f32 blue255 = _nj_constant_material_.blue * 255.0f;
        u8 alphaByte, redByte, greenByte, blueByte;
        register u8 *quantized = &alphaByte;
        asm { psq_st alpha255, 0(quantized), 1, 2 }
        quantized = &redByte;
        asm { psq_st red255, 0(quantized), 1, 2 }
        quantized = &greenByte;
        asm { psq_st green255, 0(quantized), 1, 2 }
        quantized = &blueByte;
        asm { psq_st blue255, 0(quantized), 1, 2 }
        color = ((u32)alphaByte << 24) | ((u32)redByte << 16) | ((u32)greenByte << 8) | blueByte;
    } else {
        color = 0xFFFFFFFF;
    }
    x = sprite->x;
    lbl_80308E30[0].x = corners[0].x + x;
    y = sprite->y;
    lbl_80308E30[0].z = depth;
    lbl_80308E30[0].y = corners[0].y + y;
    lbl_80308E30[0].u = u0;
    lbl_80308E30[0].v = v0;
    lbl_80308E30[0].color = color;
    lbl_80308E30[1].x = corners[3].x + x;
    lbl_80308E30[1].y = corners[3].y + y;
    lbl_80308E30[1].z = depth;
    lbl_80308E30[1].u = u0;
    lbl_80308E30[1].v = v1;
    lbl_80308E30[1].color = color;
    lbl_80308E30[2].x = corners[1].x + x;
    lbl_80308E30[2].y = corners[1].y + y;
    lbl_80308E30[2].z = depth;
    lbl_80308E30[2].u = u1;
    lbl_80308E30[2].v = v0;
    lbl_80308E30[2].color = color;
    lbl_80308E30[3].x = corners[2].x + x;
    lbl_80308E30[3].y = corners[2].y + y;
    lbl_80308E30[3].z = depth;
    lbl_80308E30[3].u = u1;
    lbl_80308E30[3].v = v1;
    lbl_80308E30[3].color = color;
    fn_80299040(sprite->textureList);
    fn_80298FE4(tile->textureIndex);
    fn_80291064(lbl_80308E30, 4, (flags >> 5) & 1);
}

/* NON_MATCHING: drawScreenQuadStrip - Quantized UV loads use GQR5; pool offsets and loop/register scheduling differ. */
void drawScreenQuadStrip(fscranimQuadBuffer *buffer, s32 vertexCount, s32 useTexture, f32 depth)
{
    drawVertexOrder positiveCrossOrder = drawQuadPositiveCrossOrder;
    drawVertexOrder nonpositiveCrossOrder = drawQuadNonpositiveCrossOrder;
    drawPoint2D directions[2];
    u32 edgeIndex;
    drawPoint2D *edgePoints;
    drawPoint2D *edgeDirection;
    f32 edgeLength;
    s32 *vertexOrder;
    s32 vertexIndex;

    if (vertexCount > 4) {
        return;
    }
    edgePoints = buffer->positions;
    edgeDirection = directions;
    for (edgeIndex = 0; edgeIndex < 2; edgeIndex++, edgePoints++, edgeDirection++) {
        edgeDirection->x = edgePoints[1].x - edgePoints[0].x;
        edgeDirection->y = edgePoints[1].y - edgePoints[0].y;
        edgeLength = fn_80291A5C(edgeDirection->x * edgeDirection->x + edgeDirection->y * edgeDirection->y);
        if (edgeLength != 0.0f) {
            edgeDirection->x /= edgeLength;
            edgeDirection->y /= edgeLength;
        }
    }
    if (directions[0].x * directions[1].y - directions[0].y * directions[1].x > 0.0f) {
        vertexOrder = positiveCrossOrder.indices;
    } else {
        vertexOrder = nonpositiveCrossOrder.indices;
    }
    if (useTexture != 0) {
        drawTextureVertex *vertex = lbl_80308E30;
        for (vertexIndex = 0; vertexIndex < vertexCount; vertexIndex++, vertex++) {
            s32 sourceIndex = *vertexOrder++;
            register fscranimUv *uv = &buffer->uvs[sourceIndex];
            drawPoint2D *point = &buffer->positions[sourceIndex];
            u32 *colors = buffer->colors;
            register f32 u, v;
            asm { psq_l u, 0(uv), 1, 5 }
            asm { psq_l v, 2(uv), 1, 5 }
            vertex->x = point->x;
            vertex->y = point->y;
            vertex->z = depth;
            vertex->u = u / 255.0f;
            vertex->v = v / 255.0f;
            vertex->color = colors[sourceIndex];
        }
        fn_80291064(lbl_80308E30, vertexCount, 1);
    } else {
        for (vertexIndex = 0; vertexIndex < vertexCount; vertexIndex++) {
            mainScreenVertex *vertex = &lbl_80308DF0[vertexIndex];
            s32 sourceIndex = *vertexOrder++;
            drawPoint2D *point = &buffer->positions[sourceIndex];
            u32 *colors = buffer->colors;
            vertex->x = point->x;
            vertex->y = point->y;
            vertex->z = depth;
            vertex->color = colors[sourceIndex];
        }
        fn_80290ED4(lbl_80308DF0, vertexCount, 1);
    }
}
