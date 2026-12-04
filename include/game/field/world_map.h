#ifndef GAME_FIELD_WORLD_MAP_H
#define GAME_FIELD_WORLD_MAP_H

#include "game/task.h"

/* [V] Offsets, widths, 0xDFC allocation and the 0x50 animation stride were
 * checked in 800ED8C4-800F0A18. [I] Historical declarations remain unknown. */
typedef struct worldMapPoint { f32 x, y; } worldMapPoint;
typedef struct worldMapSpriteQuadView { u8 unk0[0x14]; u32 argbColor; } worldMapSpriteQuadView;
typedef struct worldMapSpriteImageView {
    u32 uvTable;
    worldMapSpriteQuadView *quads;
    u32 quadCount;
    f32 unkC, unk10, positionX, positionY;
} worldMapSpriteImageView;
typedef struct worldMapTextureListView worldMapTextureListView;
typedef struct worldMapModelRecordView { u8 unk0[0x20]; worldMapTextureListView *textureList; } worldMapModelRecordView;
typedef struct worldMapModelResourceView { u32 unk0; worldMapModelRecordView *record; } worldMapModelResourceView;
typedef struct worldMapImageArchiveView { u32 unk0[5]; } worldMapImageArchiveView;
typedef struct worldMapTweenView {
    u32 flags;
    u8 unk4[0x30];
    f32 value0;
    u8 unk38[4];
    f32 value2;
    u8 unk40[4];
    s32 frameCount;
    u8 unk48[8];
} worldMapTweenView;
typedef struct worldMapPolygonView { f32 unk0[12]; } worldMapPolygonView;
typedef struct worldMapMarkerLabel { s16 characterCount; u16 unk2; const char *text; } worldMapMarkerLabel;
typedef struct worldMapModelEntry { s16 unk0; u16 unk2; const char *path; } worldMapModelEntry;
typedef struct worldMapRevealCell { u8 topLeft, topRight, bottomLeft, bottomRight; } worldMapRevealCell;
typedef struct worldMapState {
    s32 mapMode, unk4, unk8, cursorX, cursorY, altitudeIconCount, unk18, cursorArea;
    u32 outsideMapEdges;
    s32 edgeArrowX, edgeArrowY;
    s16 hoverTransition, markerHovered;
    s32 lastHoveredMarker;
    s16 fadingArea, displayedArea, mapVariant, compassOffsetMode;
    s32 playerX, playerY;
    worldMapModelEntry mapModel;
    f32 savedCompassX[5], savedCompassY[5];
    worldMapRevealCell revealQuadrants[12][14];
    s8 markerVisible[29];
    u8 unk331[3];
    worldMapPoint markerPositions[29];
    worldMapPolygonView tooltipBackground, tooltipPointer;
    u8 areas[3][24][28];
    worldMapTweenView tweens[5];
    void *spriteArchive;
    worldMapImageArchiveView *backgroundImages, *mapImages, *overlayImages;
} worldMapState;

#ifdef __MWERKS__
typedef char worldMapStateSize[sizeof(worldMapState) == 0xDFC ? 1 : -1];
typedef char worldMapTweenViewSize[sizeof(worldMapTweenView) == 0x50 ? 1 : -1];
typedef char worldMapRevealCellSize[sizeof(worldMapRevealCell) == 4 ? 1 : -1];
typedef char worldMapMarkerLabelSize[sizeof(worldMapMarkerLabel) == 8 ? 1 : -1];
#endif

s32 worldMapGetSaveLocationId(u8 *);
s32 worldMapGetAreaAtPosition(u8 *, s32, f32, f32);
void worldMapTaskMain(void);
void worldMapCreateTask(void);
void worldMapDraw(void);
s32 worldMapUpdateInput(void);
void worldMapInit(void);
void worldMapSaveOrRestoreCompassPositions(s16);
s32 worldMapGetRevealedAreaAtPosition(s32, f32, f32);
s32 worldMapFindHoveredMarker(f32, f32);
void worldMapUpdateMarkerVisibility(void);
void worldMapBuildRevealQuadrants(u16);
void worldMapDrawMarkerTooltip(s32);
void worldMapDrawMarkersAndCompass(void);
s32 worldMapDrawAreaOverlays(void);
s32 worldMapDrawRevealMask(void);
f32 worldMapDrawSprite(u32, worldMapSpriteImageView *, s32, u32, f32, f32, f32, f32, f32);

#endif
