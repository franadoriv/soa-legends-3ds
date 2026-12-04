#ifndef GAME_SHIP_BATTLE_SB_COMMAND_RING_H
#define GAME_SHIP_BATTLE_SB_COMMAND_RING_H

#include "game/task.h"

/* [V] Layouts checked against 8012C390-8012E404; allocation sizes are 0x6C
 * and 0x48. [I] Original declarations and unnamed field meanings are unknown. */
typedef struct sbCommandRingWork {
    s8 hidden, animationState;
    u8 slot7Visible, slot6Visible;
    s8 shipVariant;
    u8 selectionOverlayVisible;
    s8 selectionStep;
    u8 unk7;
    f32 backgroundAngle, rotationDegrees;
    f32 iconAngles[8], iconBrightness[8];
    s32 animationFrame;
    f32 selectionAlpha[2];
    u8 selectionIndices[2];
    s8 enabledMask, markedIcons[8];
    u8 selectionFlash;
    s8 flashFrame;
    u8 unk69[3];
} sbCommandRingWork;
typedef struct sbCommandRingImageQuad {
    u8 unk0[0x14];
    u32 color;
} sbCommandRingImageQuad;
typedef struct sbCommandRingImage {
    u32 unk0;
    sbCommandRingImageQuad *quads;
    u8 unk8[0xC];
    f32 x, y;
} sbCommandRingImage;
typedef struct sbCommandRingImages { sbCommandRingImage *images[18]; } sbCommandRingImages;
typedef struct sbCommandRingTaskData {
    UnkTaskCallback unk0;
    UnkTask *unk4, *unk8;
    u8 unkC[4];
    u32 unk10;
    s32 unk14;
    u8 unk18, unk19[2], unk1B, unk1C[4];
    f32 unk20;
    sbCommandRingWork *work;
    sbCommandRingImages *images;
    u8 unk2C[0x14];
} sbCommandRingTaskData;

#ifdef __MWERKS__
typedef char sbCommandRingWorkSize[sizeof(sbCommandRingWork) == 0x6C ? 1 : -1];
typedef char sbCommandRingImagesSize[sizeof(sbCommandRingImages) == 0x48 ? 1 : -1];
typedef char sbCommandRingTaskSize[sizeof(sbCommandRingTaskData) == 0x40 ? 1 : -1];
#endif

void sbCommandRingSetSelectionFlash(u8 enabled);
s32 sbCommandRingGetShipVariant(void);
void sbCommandRingSetShipVariant(s8 shipVariant);
void sbCommandRingSetSlot6Visible(u8 visible);
void sbCommandRingSetSlot7Visible(u8 visible);
void sbCommandRingSetEnabledMask(s8 enabledMask);
void sbCommandRingResetSelection(void);
s32 sbCommandRingIsAnimating(void);
void sbCommandRingSetSelectionStep(s8 step);
void sbCommandRingSetAnimationState(s8 state);
void sbCommandRingSetHidden(s8 hidden);
void sbCommandRingRequestDestroy(void);
void sbCommandRingCreateTask(void);
void sbCommandRingTask(UnkTask *task);
s32 sbCommandRingUpdate(void);
void sbCommandRingDraw(void);
void sbCommandRingRestoreMarkedIcons(void);
void sbCommandRingAnimateMarkedIconsOut(void);
void sbCommandRingAnimateIconsIn(void);
void sbCommandRingPrepareSelectionFade(u8 step);
void sbCommandRingRotateStep(s8 step);
void sbCommandRingLayoutIcons(void);
void sbCommandRingInitImages(void);

#endif
