#ifndef GAME_GRAPHICS_GRAPHICS_HELPERS_H
#define GAME_GRAPHICS_GRAPHICS_HELPERS_H

#include "game/task.h"

/* [V] Access layouts checked against 801D7868-801DA484 and the called
 * render routines. [I] Names describe the uses, not recovered source types. */
typedef struct gfxVector3 { f32 x, y, z; } gfxVector3;
typedef struct gfxAngles3 { s32 x, y, z; } gfxAngles3;
typedef struct gfxColorVertex { f32 x, y, z; u32 color; } gfxColorVertex;
typedef struct gfxTextureVertex { f32 x, y, z, u, v; u32 color; } gfxTextureVertex;
typedef struct gfxFlatPolygon {
    u32 count; f32 depth; u32 mode, color; f32 x[4], y[4];
} gfxFlatPolygon;
typedef struct spritePanel {
    u16 active, pad2;
    f32 unk4, depth, rotation;
    u32 flags, blend;
    f32 brightness, alpha;
    u32 mode, color[4];
    f32 u, v, width, height, x, y;
} spritePanel;
typedef struct spriteUvRect { u32 texture; f32 u0, v0, u1, v1; } spriteUvRect;
typedef struct spriteImageQuad {
    u32 uvIndex; f32 x0, y0, x1, y1; u32 color; u32 unk18[7];
} spriteImageQuad;
typedef struct spriteImage {
    spriteUvRect *uv; spriteImageQuad *sprite; u32 count;
    f32 unkC, unk10, x, y;
} spriteImage;
typedef struct spriteTextureData {
    u32 handle; u8 unk4[0xC]; u32 width, height; u8 unk18[8]; u32 valid;
} spriteTextureData;
typedef struct spriteTexture {
    u32 unk0, unk4, unk8; spriteTextureData *data;
} spriteTexture;
typedef struct spriteTextureEntry { u32 unk0, unk4; spriteTexture *texture; } spriteTextureEntry;
typedef struct spriteTextureList { spriteTextureEntry entries[1]; } spriteTextureList;
typedef struct spriteTileGeometry {
    s16 width, height, pivotX, pivotY, u0, v0, u1, v1, textureIndex; u16 unk12;
} spriteTileGeometry;
typedef struct spriteDrawCommand {
    f32 x, y; u32 unk8; f32 scaleX, scaleY; s32 rotation;
    spriteTextureList **textures; spriteTileGeometry *geometry;
} spriteDrawCommand;
typedef struct spriteTransformRequest { u32 flags; s16 pivotX, pivotY; f32 rotation; } spriteTransformRequest;
typedef struct animLinearTween {
    u32 flags;
    f32 start[4], end[4], step[4], value[4];
    u32 frames, elapsed, delay;
} animLinearTween;
typedef struct titleLoadMenuState { u8 unk0[4]; s32 result; u32 unk8; } titleLoadMenuState;
typedef struct titleMenuState {
    s8 unk0, selection, unk2; u8 saveAvailable, extraOptionAvailable; s8 result, enabled[3];
    u8 unk9[3]; s32 unkC; s16 lastOption; u8 unk12[2];
    animLinearTween cursorAlpha, optionAlpha[3], optionBrightness[3]; u32 elapsedFrames;
} titleMenuState;
typedef struct lightParamEntry {
    s32 dirty, enabled; gfxVector3 vector; f32 a, b, color[3];
} lightParamEntry;
typedef struct lightParamSet { lightParamEntry entries[12]; } lightParamSet;

/* [V] Reference symbols identify a seven-byte object in .sdata2. */
extern const char lbl_8034BE48[7];

#ifdef __MWERKS__
typedef char spritePanelSize[sizeof(spritePanel) == 0x4C ? 1 : -1];
typedef char spriteImageQuadSize[sizeof(spriteImageQuad) == 0x34 ? 1 : -1];
typedef char spriteUvRectSize[sizeof(spriteUvRect) == 0x14 ? 1 : -1];
typedef char spriteImageSize[sizeof(spriteImage) == 0x1C ? 1 : -1];
typedef char gfxTextureVertexSize[sizeof(gfxTextureVertex) == 0x18 ? 1 : -1];
typedef char spriteTileGeometrySize[sizeof(spriteTileGeometry) == 0x14 ? 1 : -1];
typedef char spriteDrawCommandSize[sizeof(spriteDrawCommand) == 0x20 ? 1 : -1];
typedef char animLinearTweenSize[sizeof(animLinearTween) == 0x50 ? 1 : -1];
typedef char titleMenuStateSize[sizeof(titleMenuState) == 0x248 ? 1 : -1];
typedef char lightParamEntrySize[sizeof(lightParamEntry) == 0x28 ? 1 : -1];
typedef char lightParamSetSize[sizeof(lightParamSet) == 0x1E0 ? 1 : -1];
#endif

void polygonSetTriangle(gfxFlatPolygon *, u32, f32, f32, f32, f32, f32, f32, f32);
void polygonSetRect(gfxFlatPolygon *, u32, f32, f32, f32, f32, f32);
f32 drawFlatColorPolygon(gfxFlatPolygon *);
void panelSetPosition(spritePanel *, f32, f32);
void panelSetTextureRect(spritePanel *, f32, f32, f32, f32);
void panelInit(spritePanel *, f32, f32, f32, f32, f32, f32, f32);
void drawPanelSprite(spriteTextureList **, spritePanel *);
void panelDrawCornerColors(spriteTextureList **, spritePanel *);
void spriteDrawWithBrightnessAlpha(spriteImage *, f32, f32, f32);
void fn_801D8080(void);
s32 texSelectTexlistIfLoaded(spriteTextureList **);
void spriteDrawRotated(spriteImage *, s16, s16, u32, u32, spriteTextureList **, f32, f32, f32, f32);
void spriteDrawImageWithRequest(spriteImage *, spriteTransformRequest *, u32, u32, spriteTextureList **, f32, f32, f32);
void drawSpriteImage(spriteImage *, u32, s32, u32, u32, spriteTextureList **, f32, f32, f32, f32);
void spriteDrawImageDefaultTransform(spriteImage *, u32, s32, u32, spriteTextureList **, f32, f32, f32, f32);
void animStepLinearTween(animLinearTween *);
void animInitTween4(animLinearTween *, u32, u32, f32, f32, f32, f32, f32, f32, f32, f32);
void animInitLinear(animLinearTween *, u32, u32, f32, f32);
void titleCreateLoadMenuTask(void);
void titleUpdateLoadMenuTask(UnkTask *);
s32 titleGetLoadMenuResult(void);
void titleCloseMenu(void);
void titleCreateMenuTask(void);
void titleUpdateMenuTask(UnkTask *);
s32 titleGetMenuResult(void);
void titleInitMenuOptions(void);
s32 titleUpdateMenuInput(void);
void titleDrawMenuOptions(void);
void directionVectorToAngles(gfxVector3 *, gfxAngles3 *);
void lightSetPointParams(s32, s32, f32, f32, f32, f32, f32, f32, f32, f32);
void lightSetDirectionalParams(s32, f32, f32, f32, f32, f32, f32);
void lightSetAmbientParams(s32, f32, f32, f32);
void lightSetPrimaryParams(s32, f32, f32, f32, f32, f32, f32, f32, f32);
void lightStackPop(void);
void lightStackPush(void);
void lightSetAmbientColor(f32, f32, f32);
void lightSetRenderer1AmbientColor(f32, f32, f32);
void lightApplyParamEntry(lightParamSet *, u32, s32);
void lightApplyAllParams(void);
void lightInitDefaults(void);

#endif
