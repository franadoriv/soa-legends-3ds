#ifndef GAME_COLLISION_COLLISION_AND_SPRITES_H
#define GAME_COLLISION_COLLISION_AND_SPRITES_H

#include "game/graphics/draw2d.h"

/* [V] Partial access layouts checked against 801D24D0-801D6C3C.
 * [I] Field names describe usage, not historical type names. */
typedef struct CollisionVec3 { f32 x, y, z; } CollisionVec3;
typedef struct CollisionPointXZ { f32 x, z; } CollisionPointXZ;
typedef struct CollisionAngles { s32 x, y, z; } CollisionAngles;
typedef struct CollisionMatrix { f32 row[3][4]; } CollisionMatrix;
typedef struct CollisionLine { CollisionVec3 origin, direction; } CollisionLine;
typedef struct CollisionPlane { CollisionVec3 origin, normal; } CollisionPlane;
typedef struct CollisionStripCorner { u16 wordIndex; s16 attributes; } CollisionStripCorner;
typedef struct CollisionPolygonStrip {
    u16 count, attributes;
    CollisionStripCorner corners[];
} CollisionPolygonStrip;
typedef struct CollisionModel {
    CollisionVec3 center;
    f32 radiusSquared;
    f32 *vertices;
    s32 polygonCount;
    CollisionMatrix matrix;
    u8 unknown48[0x10];
    CollisionPolygonStrip polygons[];
} CollisionModel;
typedef struct CollisionNode {
    CollisionModel *model;
    u16 attributes;
    s16 id;
    CollisionVec3 translation;
    CollisionAngles rotation;
    CollisionVec3 scale;
    struct CollisionNode *child, *sibling;
} CollisionNode;
typedef struct CollisionHit {
    CollisionVec3 triangle[3];
    u16 material;
    u8 unknown26[10];
    u16 flags;
    s16 nodeId;
} CollisionHit;
typedef struct CollisionGroundModel {
    CollisionVec3 translation;
    f32 *vertices;
    CollisionStripCorner *corners;
    u32 unknown14;
} CollisionGroundModel;
typedef struct CollisionGroundTriangleRef { s16 modelIndex, cornerIndex; } CollisionGroundTriangleRef;
typedef struct CollisionGroundCell {
    s32 count;
    CollisionGroundTriangleRef *references;
} CollisionGroundCell;
typedef struct CollisionGroundGrid {
    CollisionGroundModel *models;
    CollisionGroundCell *cells;
    f32 x, z;
    s16 columns, rows, cellWidth, cellDepth;
    s16 modelCount, cellCount;
} CollisionGroundGrid;
typedef struct SpriteImageUV { s32 texture; f32 u0, v0, u1, v1; } SpriteImageUV;
typedef struct SpriteImageQuad {
    u32 uvIndex;
    f32 x0, y0, x1, y1;
    u32 color;
    u8 unknown18[0x1C];
} SpriteImageQuad;
typedef struct SpriteImage {
    SpriteImageUV *uv;
    SpriteImageQuad *quads;
    u32 count;
    f32 unknownC, unknown10, x, y;
} SpriteImage;
typedef struct SpriteTextureInfo {
    u8 unknown0[0xC];
    u32 *binding;
} SpriteTextureInfo;
typedef struct SpriteTextureEntry {
    u32 unknown0, unknown4;
    SpriteTextureInfo *info;
} SpriteTextureEntry;
typedef struct SpriteTextureList { SpriteTextureEntry *entries; } SpriteTextureList;
typedef struct SpriteMldResourceInner {
    u8 unknown0[0x20];
    SpriteTextureList *texture;
} SpriteMldResourceInner;
typedef struct SpriteMldResource {
    u32 unknown0;
    SpriteMldResourceInner *inner;
} SpriteMldResource;
typedef struct SpriteImageArchive {
    u8 *images;
    s32 count;
    u32 *offsets;
    void **cache;
    u32 *allocation;
} SpriteImageArchive;

#ifdef __MWERKS__
typedef char CollisionVec3Size[sizeof(CollisionVec3)==0xC ? 1:-1];
typedef char CollisionMatrixSize[sizeof(CollisionMatrix)==0x30 ? 1:-1];
typedef char CollisionNodeSize[sizeof(CollisionNode)==0x34 ? 1:-1];
typedef char CollisionHitSize[sizeof(CollisionHit)==0x34 ? 1:-1];
typedef char CollisionGroundModelSize[sizeof(CollisionGroundModel)==0x18 ? 1:-1];
typedef char CollisionGroundTriangleRefSize[sizeof(CollisionGroundTriangleRef)==4 ? 1:-1];
typedef char CollisionGroundCellSize[sizeof(CollisionGroundCell)==8 ? 1:-1];
typedef char CollisionGroundGridSize[sizeof(CollisionGroundGrid)==0x1C ? 1:-1];
typedef char SpriteImageUVSize[sizeof(SpriteImageUV)==0x14 ? 1:-1];
typedef char SpriteImageQuadSize[sizeof(SpriteImageQuad)==0x34 ? 1:-1];
typedef char SpriteImageSize[sizeof(SpriteImage)==0x1C ? 1:-1];
typedef char SpriteImageArchiveSize[sizeof(SpriteImageArchive)==0x14 ? 1:-1];
#endif

s32 collisionNodeTreeRemapPointFromSavedTransform(CollisionVec3 *, const CollisionVec3 *, CollisionNode *, const CollisionHit *);
void collisionNodeTreeSaveModelMatrices(CollisionNode *);
s32 collisionPointInTriangleYZ(const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *);
s32 collisionPointInTriangleXY(const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *);
s32 collisionPointInTriangleXZ(const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *);
s32 segmentIntersectNodeTree(CollisionVec3 *, const CollisionVec3 *, CollisionNode *, CollisionHit *);
s32 collisionNodeTreeFindFrontSideTriangleAtPointXZ(const CollisionVec3 *, CollisionNode *, CollisionHit *);
s32 collisionNodeTreeFindTriangleAtPointXZ(const CollisionVec3 *, CollisionNode *, CollisionHit *);
s32 collisionGroundFindNearestHeightTriangle(const CollisionVec3 *, CollisionGroundGrid *, CollisionHit *);
s32 collisionGroundFindFrontSideTriangleAtPointXZ(const CollisionVec3 *, CollisionGroundGrid *, CollisionHit *);
s32 collisionGroundFindTriangleAtPointXZ(const CollisionVec3 *, CollisionGroundGrid *, CollisionHit *);
void triangleGetEdgeVertices(CollisionVec3 *, s32, const CollisionVec3 *);
s32 collisionFindSegmentTriangleEdgeHitWithFallbackXZ(CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *);
s32 collisionFindSegmentTriangleEdgeHitXZ(CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *);
s32 collisionPointXZInTriangle(const CollisionPointXZ *, const CollisionVec3 *, const CollisionVec3 *, const CollisionVec3 *);
void spriteImageFree(SpriteImage *);
SpriteImage *spriteImageClone(const SpriteImage *);
void spriteDrawImageQuadsDefaultTexture(SpriteImage *, s32, u32, s32, f32, f32, f32, f32);
void spriteDrawImageQuads(SpriteImage *, s32, u32, SpriteTextureList *, s32, f32, f32, f32, f32, f32, f32);
void spriteDrawImageQuadsFineDepthDefaultTexture(SpriteImage *, s32, u32, s32, f32, f32, f32, f32);
void spriteDrawImageQuadsFineDepthWithState(SpriteImage *, s32, u32, SpriteTextureList *, s32, f32, f32, f32, f32, f32, f32);
void spriteDrawImageQuadsWithStateDefaultTexture(SpriteImage *, s32, u32, s32, f32, f32, f32, f32);
void spriteDrawImageQuadsWithState(SpriteImage *, s32, u32, SpriteTextureList *, s32, f32, f32, f32, f32, f32, f32);
void spriteDrawImageTilesWithSharedTexture(SpriteImage *, s32, u32, f32, f32, f32, f32);
void spriteDrawFieldImageTiles(SpriteImage *, s32, u32, f32, f32, f32, f32);
void spriteDrawFieldImageTilesFineDepthWithState(SpriteImage *, s32, u32, f32, f32, f32, f32);
void spriteDrawFieldImageTilesWithState(SpriteImage *, s32, u32, f32, f32, f32, f32);
void spriteDrawImageTilesWithResource3(SpriteImage *, s32, u32, f32, f32, f32, f32);
void spriteDrawImageTilesWithResource0(SpriteImage *, s32, u32, f32, f32, f32, f32);
void spriteDrawImageTiles(SpriteImage *, s32, u32, SpriteTextureList *, f32, f32, f32, f32, f32, f32);
void spriteDrawImageTilesFineDepthWithState(SpriteImage *, s32, u32, SpriteTextureList *, f32, f32, f32, f32, f32, f32);
void spriteDrawImageTilesWithState(SpriteImage *, s32, u32, SpriteTextureList *, f32, f32, f32, f32, f32, f32);
void spriteDrawImageTilesWithAngleUnits(SpriteImage *, s32, u32, SpriteTextureList *, f32, f32, f32, f32, f32, f32);
u32 imageIsValid(const SpriteImage *);
void spriteReleaseTiles(spriteTile *);
spriteTile *spriteBuildTiles(const SpriteImage *);
spriteTile *spriteAllocImageTiles(const SpriteImage *);
void colorUnpackArgbScaled(u32, drawArgbColor *, f32, f32);
void colorScaleBrightnessAlpha(u32, u8 *, f32, f32);
spriteTileDraw *spriteAllocCommand(void);
void mldReleaseFieldSprite00(void);
void mldLoadFieldSprite00(void);
void spriteReleaseSharedResources(void);
void spriteLoadSharedResources(void);
void spriteInitCommandPool(void);
void spriteFreeCommandPool(void);
SpriteImage *spriteImageArchiveGetImage(const SpriteImageArchive *, s32);
void spriteImageArchiveReleaseBuffers(SpriteImageArchive *);
void spriteImageArchiveReleaseCache(SpriteImageArchive *);
void spriteImageArchiveInitFromBuffer(SpriteImageArchive *, u32 *);
void spriteImageArchiveLoadEntry(SpriteImageArchive *, s32);
void spriteImageArchiveLoadFile(SpriteImageArchive *, const char *);

#endif
