#ifndef GAME_MENU_TITLE_H
#define GAME_MENU_TITLE_H

#include "game/task.h"

/* [V] Field widths, strides and the 0x360 allocation checked against
 * 80228A20-8022A7F4. [I] Original type and field names remain unknown. */
typedef struct titleVec3 { f32 x,y,z; } titleVec3;
typedef struct titleTween {
    u32 flags; u8 unk4[0x30]; f32 value0,value1,value2,value3; u8 unk44[0xC];
} titleTween;
typedef struct titleObjectChunk { u32 unk0,unk4; u8 object[4]; } titleObjectChunk;
typedef struct titleModelData {
    titleObjectChunk *objectChunk; u32 unk4; u8 textures[4];
} titleModelData;
typedef struct titleModelList { u32 unk0; titleModelData *data; } titleModelList;
typedef struct titleModelRecord {
    u8 unk0[0x14]; titleModelList *modelList; u8 unk18[0x2C];
    titleVec3 position; u8 unk50[0x18];
} titleModelRecord;
typedef struct titleModelBundle { u32 unk0; titleModelRecord *models; } titleModelBundle;
typedef struct titleTextureData { u8 unk0[0x20]; void *textures; } titleTextureData;
typedef struct titleTextureResource { u32 unk0; titleTextureData *textureData; } titleTextureResource;
typedef struct titleCloudTransform {
    u32 unk0; titleVec3 angles,position;
} titleCloudTransform;
typedef struct titleSceneWork {
    u8 unk0,unk1,unk2,unk3; u32 unk4;
    f32 unk8; s32 unkC; f32 unk10; s32 unk14; s8 menuResult; u8 unk19[0x1B];
    f32 unk34; s8 unk38; u8 unk39[3];
    titleCloudTransform cloudTransforms[5];
    f32 lightDirectionX,lightDirectionY,lightDirectionZ,diffuseIntensity,ambientIntensity,lightRed,lightGreen,lightBlue,unkE8,unkEC,unkF0;
    u16 crossfadeState,crossfadeLayer; u8 skyModelIndices[2]; s16 skyHoldFrames; u32 unkFC;
    f32 crossfadeAlpha; u32 unk104; s32 unk108,unk10C; u8 unk110; u8 unk111[0x17];
    titleTween opacityTweens[5],lightTweens[2];
    titleModelBundle *modelBundle; titleTextureResource *spriteTextures;
} titleSceneWork;
typedef struct titleUvRect { u32 textureIndex; f32 u0,v0,u1,v1; } titleUvRect;
typedef struct titleImageQuad {
    u32 uvIndex,x0,y0; f32 x1,y1;
    u32 color,unk18,unk1C,unk20,unk24,unk28,unk2C,unk30;
} titleImageQuad;
typedef struct titleImage {
    titleUvRect *uvRects; titleImageQuad *quads; u32 count;
    f32 unkC,unk10,x,y;
} titleImage;
typedef struct titleSingleImage { titleImageQuad quad; titleImage image; } titleSingleImage;
typedef struct titleMaterial { f32 alpha; u32 red,green,blue; } titleMaterial;
typedef struct titleLightPreset { f32 ambientIntensity,red,green,blue,diffuseIntensity; } titleLightPreset;
typedef struct titleDrawState { u32 unk0[10]; } titleDrawState;

#ifdef __MWERKS__
typedef char titleSceneWorkSize[sizeof(titleSceneWork)==0x360 ? 1 : -1];
typedef char titleModelRecordSize[sizeof(titleModelRecord)==0x68 ? 1 : -1];
typedef char titleImageSize[sizeof(titleImage)==0x1C ? 1 : -1];
typedef char titleImageQuadSize[sizeof(titleImageQuad)==0x34 ? 1 : -1];
#endif

void titleUpdateMode(void),titleResetModeState(void),titleModeIdle(void),titleUpdateLoadGame(void);
void titleInitLoadGame(void),titleUpdateNewGameCardCheck(void),titleInitNewGame(void),titleUpdateFadeOut(void);
void titleUpdateMenu(void),titleUpdatePressStart(void),titleUpdateIntro(void);
s32 titleUpdatePressStartAnimation(void);
f32 titleDrawSpriteAndAdvanceDepth(titleImage *,s32,s32,f32,f32,f32,f32);
void titleDrawBackdrop(void),titleUpdateBackdropCrossfade(titleSceneWork *),titleReleaseResources(void),titleModeInit(void);
void titleStartMe297aScript(void),titleStartOpeningScript(void),titleReleaseSplashScreens(void),titleFinishSplashScreens(void);
void titleUpdateSecondSplash(void),titleUpdateFirstSplash(void),titleInitSplashScreens(void),titleSelectEntryMode(void),titleInitRenderState(void);
s32 titleStepTimedFade(s32 *,u32 *,u32);

#endif
