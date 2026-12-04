#ifndef GAME_GRAPHICS_DRAW2D_H
#define GAME_GRAPHICS_DRAW2D_H

#include "game/field/fscranim.h"
#include "game/system/main.h"

/* [V] Eight signed-halfword geometry/UV fields, signed texture selector and
 * 0x14 stride are read by 80005D98. The final halfword is not read here. */
typedef struct spriteTile {
    s16 width, height, pivotX, pivotY;
    s16 u0, v0, u1, v1;
    s16 textureIndex;
    u16 unk12;
} spriteTile;

typedef struct spriteTileDraw {
    f32 x, y, unk8, scaleX, scaleY;
    s32 angle;
    void *textureList;
    spriteTile *tiles;
} spriteTileDraw;

typedef struct drawScreenTextureVertex {
    f32 x, y, z, u, v;
    u32 color;
} drawScreenTextureVertex;

typedef struct drawArgbColor { f32 alpha, red, green, blue; } drawArgbColor;

typedef struct drawQuadOrder { s32 indices[4]; } drawQuadOrder;

#ifdef __MWERKS__
typedef char spriteTileSize[sizeof(spriteTile) == 0x14 ? 1 : -1];
typedef char spriteTileDrawSize[sizeof(spriteTileDraw) == 0x20 ? 1 : -1];
typedef char drawScreenTextureVertexSize[sizeof(drawScreenTextureVertex) == 0x18 ? 1 : -1];
typedef char drawArgbColorSize[sizeof(drawArgbColor) == 0x10 ? 1 : -1];
typedef char drawQuadOrderSize[sizeof(drawQuadOrder) == 0x10 ? 1 : -1];
#endif

void spriteDrawTile(spriteTileDraw *, s32, u32, f32);
void drawScreenQuadStrip(fscranimQuadBuffer *, s32, s32, f32);

#endif
