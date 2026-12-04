#ifndef GAME_FIELD_SONAR_H
#define GAME_FIELD_SONAR_H

#include "game/task.h"

/* [V] Access widths, array strides and the 0x4D58 allocation were checked
 * in 800EB58C-800ED8C4. [I] Original declarations remain unknown. */
typedef struct sonarSprite {
    u16 active;
    u8 unk2[0xA];
    f32 rotation;
    u8 unk10[0xC];
    f32 alpha;
    u8 unk20[4];
    u32 color;
    u8 unk28[0x1C];
    f32 x,y;
} sonarSprite;

typedef struct sonarTween {
    u32 flags;
    u8 unk4[0x30];
    f32 value0,value1;
    u8 unk3C[0x14];
} sonarTween;

typedef struct sonarPanelSprites {
    sonarSprite background,headingCursor,scanCursor,scanMarkers[10],scanGaugeBackground,scanGaugeSegments[10],cells[8][9];
    u8 unk1C80[4];
} sonarPanelSprites;

typedef struct sonarCellTransition { u8 previousFlags,unk1; u16 framesRemaining; } sonarCellTransition;
typedef struct sonarWork {
    u32 initMode,unk4;
    s16 unk8,cranePending,craneResult;
    u8 unkE[2];
    sonarPanelSprites sprites;
    s16 scanCooldown,proximitySoundDelay;
    sonarTween panelPosition,cursorPulse,scanGaugeAlpha[10],cellAlpha[8][9];
    sonarSprite previousCellSprites[8][9];
    sonarCellTransition cellTransitions[8][9];
} sonarWork;

typedef struct sonarState {
    s16 active,cursorIndex,cursorX,cursorY;
    f32 unk8;
    u8 unkC[8];
    u16 scanCharges,scanCount,scanHistory[10];
    u8 cellFlags[8][9];
    s16 savedCranePending;
    u8 unk76[2];
} sonarState;

typedef struct sonarPlayerView {
    u8 unk0[0x38];
    f32 x,y,z;
    u32 unk44;
    s32 heading;
} sonarPlayerView;

#ifdef __MWERKS__
typedef char sonarSpriteSize[sizeof(sonarSprite)==0x4C ? 1 : -1];
typedef char sonarTweenSize[sizeof(sonarTween)==0x50 ? 1 : -1];
typedef char sonarPanelSpritesSize[sizeof(sonarPanelSprites)==0x1C84 ? 1 : -1];
typedef char sonarWorkSize[sizeof(sonarWork)==0x4D58 ? 1 : -1];
typedef char sonarStateSize[sizeof(sonarState)==0x78 ? 1 : -1];
#endif

s32 sonarSetUiMode(s32);
void sonarUpdateTask(UnkTask *);
s16 sonarUpdate(void);
void sonarInit(void);
s16 sonarSearchCursorCell(void);
void sonarScanCursorArea(void);
s16 sonarUpdateCursorFromPlayer(sonarPlayerView *);
void sonarDrawPanel(void);
void sonarInitSprites(void);
void sonarDispatchCraneResult(void);
void sonarAnimateCellFlags(s16,s16,u8,s32);

#endif
