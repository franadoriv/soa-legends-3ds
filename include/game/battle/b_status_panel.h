#ifndef GAME_BATTLE_B_STATUS_PANEL_H
#define GAME_BATTLE_B_STATUS_PANEL_H

#include "types.h"
#include "game/task.h"

/* [V] Offsets/strides checked against this unit and hudDrawStatusPanel.
 * [I] These partial types do not recover original engine declarations. */
typedef struct bStatusPanelIconEntry {
    u8 unk0[0x18];
    s16 actorId, textureIndex, unk1C, state;
    u8 unk20[2];
    u8 alpha, unk23;
} bStatusPanelIconEntry;

typedef struct bStatusPanelWork {
    u32 flags;
    s32 visible, actorAlive;
    f32 priority;
    s16 actorId, displayMode;
    s32 amount, hpAnimationPhase, overrideHpActive;
    f32 displayedHp, hpStep;
    s32 targetHp, maxHp;
    u8 unk30[8];
    s32 overrideHp;
    u16 statusIconMask, addedIconMask, removedIconMask;
    s16 effectTimer, fadeMode, fadeFrames, fadeDelay, backgroundColorMode;
    f32 worldX, worldY, worldZ, screenX, screenY, unk60, screenVelocityY, modelHeight;
    s16 removedIconAlpha, fadeAlpha, overlapOrder, nameTextureIndex;
    void *nameTextureList;
    char amountText[0x10];
    f32 panelX, panelY;
    u8 unk90[8];
    void *panelTextureList;
    bStatusPanelIconEntry icons[9];
    u8 unk1E0[4];
    f32 hpFill, panelDepth;
    s16 panelTextureIndex, amountTint;
    u8 alpha;
    u8 unk1F1[3];
    UnkTask *task;
    s16 actorCategory, backgroundColorPhase, effectHoldFrames, effectWatchdogActive, effectWatchdogFrames;
    u8 unk202[2];
} bStatusPanelWork;

typedef char bStatusPanelWorkSizeCheck[sizeof(bStatusPanelWork) == 0x204 ? 1 : -1];
typedef char bStatusPanelIconEntrySizeCheck[sizeof(bStatusPanelIconEntry) == 0x24 ? 1 : -1];

extern bStatusPanelWork *bStatusPanels[12];
s32 bStatusPanelHasIconFlags(s16, u16);
s32 bStatusPanelGetAnimationState(s16);
void bStatusPanelSetAmount(s16, s32);
void bStatusPanelRemoveIcons(s16, u16, s32);
void bStatusPanelAddIcons(s16, u16);
void bStatusPanelRequestFade(s16, s8, s16, s16);
void bStatusPanelSetDisplayMode(s16, s16);
void bStatusPanelHideAll(void);
void bStatusPanelHide(s16);
void bStatusPanelShow(s16);
s32 bStatusPanelExists(s16);
void bStatusPanelCreate(s16);
void bStatusPanelResolveOverlap(bStatusPanelWork *);
void bStatusPanelUpdatePosition(bStatusPanelWork *, s8, u8);
u8 bStatusPanelBuildIconEntries(bStatusPanelWork *, s32);
void bStatusPanelTask(UnkTask *);
void bStatusPanelInitResources(void);
void bStatusPanelDrawSelectionLink(s16, s16, s16, s16, s32);
void bStatusPanelDrawSelectionHighlight(s16, s16, s16, s16, s32);
void bStatusPanelDrawActorList(s32);

#endif
