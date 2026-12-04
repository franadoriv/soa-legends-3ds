#ifndef GAME_SHIP_BATTLE_SB_SPIRIT_GAUGE_H
#define GAME_SHIP_BATTLE_SB_SPIRIT_GAUGE_H

#include "game/task.h"

/* [V] Layout widths, offsets and allocations checked in 8012ADB4-8012C048.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct sbSpiritGaugeQuadView {
    u32 uvIndex;
    f32 x0;
    u8 y0Bytes[4];
    f32 x1;
    u8 y1Bytes[4];
    u32 color;
} sbSpiritGaugeQuadView;
typedef struct sbSpiritGaugeImageView {
    u32 uvTable;
    sbSpiritGaugeQuadView *quads;
    u8 unk8[0xC];
    f32 x,y;
} sbSpiritGaugeImageView;
typedef struct sbSpiritGaugeImages { sbSpiritGaugeImageView *images[9]; } sbSpiritGaugeImages;
typedef struct sbSpiritGaugeWork {
    s8 hidden,iconAnimationMode;
    u8 unk2[2];
    f32 iconRotationDegrees,iconAngle;
    s32 iconAnimationFrame;
    u32 commandKind;
    s32 valueAnimating,valueAnimationPhase;
    f32 valueStep;
    s32 valueAnimationFrame;
    f32 maximumSpirit,currentSpirit,targetSpirit;
    u32 fillColor;
    f32 fillWidth;
    u32 overlayColor;
    f32 overlayWidth,numberAlpha;
    s8 alphaDirection;
    u8 unk45[3];
} sbSpiritGaugeWork;
typedef struct sbSpiritGaugeTask {
    UnkTaskCallback callback;
    UnkTask *next,*parent;
    u8 unkC[4];
    u32 inlineWorkSize;
    s32 unk14;
    u8 flags,stateBytes[2],hierarchyDepth,unk1C[4];
    f32 sortKey;
    sbSpiritGaugeWork *work;
    sbSpiritGaugeImages *images;
    u8 unk2C[0x14];
} sbSpiritGaugeTask;
typedef struct sbSpiritGaugeNumber {
    s16 x,y;
    s8 value;
    u8 unk5[3];
    f32 depth,alpha;
    u32 color;
} sbSpiritGaugeNumber;

#ifdef __MWERKS__
typedef char sbSpiritGaugeWorkSize[sizeof(sbSpiritGaugeWork)==0x48 ? 1 : -1];
typedef char sbSpiritGaugeImagesSize[sizeof(sbSpiritGaugeImages)==0x24 ? 1 : -1];
typedef char sbSpiritGaugeTaskSize[sizeof(sbSpiritGaugeTask)==0x40 ? 1 : -1];
typedef char sbSpiritGaugeNumberSize[sizeof(sbSpiritGaugeNumber)==0x14 ? 1 : -1];
#endif

s32 sbSpiritGaugeIsAnimating(void);
void sbSpiritGaugeStartValueAnimation(void);
void sbSpiritGaugeSetTarget(s32);
void sbSpiritGaugeSetCurrent(s32);
void sbSpiritGaugeSetMaximum(s32);
void sbSpiritGaugeSetCommandKind(u32);
void sbSpiritGaugeSetIconAnimationMode(s8);
void sbSpiritGaugeSetHidden(s8);
void sbSpiritGaugeRequestDestroy(void);
void sbSpiritGaugeCreateTask(void);
void sbSpiritGaugeReset(void);
void sbSpiritGaugeTaskUpdate(UnkTask *);
s32 sbSpiritGaugeUpdate(void);
void sbSpiritGaugeRotateCommandIconStep(s8);
void sbSpiritGaugeDraw(void);
void sbSpiritGaugeDrawNumber(sbSpiritGaugeNumber *);
sbSpiritGaugeImageView *sbSpiritGaugeGetDigitImage(s8);
void sbSpiritGaugeUpdateFillWidths(void);

#endif
