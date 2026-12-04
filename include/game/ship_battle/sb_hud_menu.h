#ifndef GAME_SHIP_BATTLE_SB_HUD_MENU_H
#define GAME_SHIP_BATTLE_SB_HUD_MENU_H

#include "game/task.h"

/* [V] Access widths, array strides and allocation sizes checked throughout
 * 80130304-80131500. [I] Original declarations and field meanings are unknown. */
typedef struct sbHudMenuQuadView {
    u8 unk0[0x14]; u32 color;
} sbHudMenuQuadView;

typedef struct sbHudMenuSpriteView {
    u32 uv; sbHudMenuQuadView *quads;
    u8 unk8[0xC]; f32 x,y;
} sbHudMenuSpriteView;

typedef struct sbHudMenuDrawParams {
    sbHudMenuSpriteView *image;
    f32 depth,angle; s32 drawFlags,blendMode; f32 brightness,alpha;
} sbHudMenuDrawParams;

typedef struct sbHudMenuImages { sbHudMenuSpriteView *images[7]; } sbHudMenuImages;

typedef struct sbHudMenuWork {
    s8 hidden,animationState; u8 unk2[2]; s32 animationFrame;
    s8 visibleSlotMask; u8 unk9[3]; s32 slotColorTypes[8]; u32 slotColors[8];
    f32 slotBrightness[8],slotAlpha[8],slotX,slotY;
    s8 partyCount; u8 unk95[3]; f32 scrollStepX,alphaStep,brightnessStep;
    s16 selectedColumn; u8 unkA6[2]; s32 displayedIcons[8],pendingIcons[8];
} sbHudMenuWork;

typedef struct sbHudMenuTaskView {
    UnkTaskCallback callback; UnkTask *next,*parent; u8 unkC[4];
    u32 inlineSize; s32 priority; u8 flags,state[2],depth,unk1C[4]; f32 order;
    sbHudMenuWork *work; sbHudMenuImages *images; u8 unk2C[0x14];
} sbHudMenuTaskView;

#ifdef __MWERKS__
typedef char sbHudMenuWorkSize[sizeof(sbHudMenuWork)==0xE8 ? 1 : -1];
typedef char sbHudMenuImagesSize[sizeof(sbHudMenuImages)==0x1C ? 1 : -1];
typedef char sbHudMenuTaskViewSize[sizeof(sbHudMenuTaskView)==0x40 ? 1 : -1];
typedef char sbHudMenuDrawParamsSize[sizeof(sbHudMenuDrawParams)==0x1C ? 1 : -1];
#endif

void sbHudMenuSetSelectedColumn(s8);
s32 sbHudMenuIsAnimationActive(void);
void sbHudMenuSetAnimationState(s8),sbHudMenuSetHidden(s8),sbHudMenuRequestDestroy(void),sbHudMenuCreateTask(void);
void sbHudMenuTask(UnkTask *);
s32 sbHudMenuUpdate(void);
void sbHudMenuUpdateNextSlotColors(void),sbHudMenuUpdateSlotColors(void),sbHudMenuDraw(void),sbHudMenuDrawSlots(void),sbHudMenuInit(void);

#endif
