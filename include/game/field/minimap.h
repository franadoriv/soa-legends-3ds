#ifndef GAME_FIELD_MINIMAP_H
#define GAME_FIELD_MINIMAP_H

#include "game/task.h"

/* [V] Partial layouts checked in 800E1A24-800E3594 and its texture accesses.
 * [I] Original declarations and meanings of unnamed fields remain unknown. */
typedef struct mapMinimapVector { f32 x, y, z; } mapMinimapVector;
typedef struct mapMinimapColorComponents { s32 red, green, blue; } mapMinimapColorComponents;
typedef struct mapMinimapParameters { s32 count; u32 values[16]; } mapMinimapParameters;
typedef struct mapMinimapTextureBody { u8 unk0[0xC]; u32 width, height; } mapMinimapTextureBody;
typedef struct mapMinimapTextureStorage { u32 textureId; mapMinimapTextureBody body; } mapMinimapTextureStorage;
typedef struct mapMinimapTextureSizeView { u8 unk0[0x18]; u32 byteSize; } mapMinimapTextureSizeView;
typedef struct mapMinimapTextureReference { u8 unk0[0xC]; void *storage; } mapMinimapTextureReference;
typedef struct mapMinimapTextureEntries {
    u8 unk0[8];
    mapMinimapTextureReference *baseTextureReference;
    u8 unkC[8];
    mapMinimapTextureReference *revealTextureReference;
} mapMinimapTextureEntries;
typedef struct mapMinimapTextureList { mapMinimapTextureEntries *entries; u32 count; } mapMinimapTextureList;
typedef struct mapMinimapResource {
    u8 unk0[0x10];
    mapMinimapParameters *parameters;
    u8 unk14[0xC];
    mapMinimapTextureList *textures;
} mapMinimapResource;
typedef struct mapMinimapWork {
    u8 unk0[0x38];
    mapMinimapVector position;
    u8 unk44[4];
    s32 yaw;
    u8 unk4C[0x12E];
    u16 objectId;
    u8 unk17C[0x4C];
    mapMinimapResource *resource;
    u8 unk1CC[0x40];
    s32 textureOffsetOrHistoryCount, textureBytesOrHistoryCursor;
    u8 unk214[0x28];
    mapMinimapTextureBody *textureBody;
    u8 unk240[0xC];
    f32 trailAlpha, trailAlphaStep;
    u8 unk254[8];
    void *historyBuffer;
    u16 *revealedPixels, *sourcePixels;
} mapMinimapWork;
typedef struct mapMinimapSpriteTile { s16 tileWords[12]; } mapMinimapSpriteTile;
typedef struct mapMinimapSpriteDraw {
    f32 x, y, unk8, scaleX, scaleY;
    s32 angle;
    mapMinimapTextureList *textureList;
    mapMinimapSpriteTile *sprite;
} mapMinimapSpriteDraw;
typedef struct mapMinimapTexturedRect { f32 x, y, right, bottom, u, v, rightU, bottomV; } mapMinimapTexturedRect;

#ifdef __MWERKS__
typedef char mapMinimapWorkSize[sizeof(mapMinimapWork) == 0x268 ? 1 : -1];
typedef char mapMinimapSpriteDrawSize[sizeof(mapMinimapSpriteDraw) == 0x20 ? 1 : -1];
typedef char mapMinimapTexturedRectSize[sizeof(mapMinimapTexturedRect) == 0x20 ? 1 : -1];
typedef char mapMinimapSpriteTileSize[sizeof(mapMinimapSpriteTile) == 0x18 ? 1 : -1];
#endif

void mapPollMinimapToggle(void);
void mapRevealMarkedCells(mapMinimapWork *);
s32 mapRevealMinimapNearPlayer(mapMinimapWork *);
void kmap(UnkTask *);
void mapSetMinimapMarker(mapMinimapVector *, mapMinimapColorComponents *);
void mapSelectMinimap(s32);
void kmodel(UnkTask *);
void mapProjectWorldToMapPos(s32, mapMinimapWork *, f32 *, f32 *, f32, f32, f32);
void mapDrawMinimapPlayerArrow(mapMinimapWork *, f32);
void mapDrawMinimapLayer(mapMinimapWork *, s32, f32);
void fn_800E3540(void);
void mapClearMinimapSelection(void);
void mapInitMinimap(void);

#endif
