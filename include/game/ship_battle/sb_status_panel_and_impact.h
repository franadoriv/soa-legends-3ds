#ifndef GAME_SHIP_BATTLE_SB_STATUS_PANEL_AND_IMPACT_H
#define GAME_SHIP_BATTLE_SB_STATUS_PANEL_AND_IMPACT_H

#include "game/task.h"

/* [V] Access widths, 0x1C entry and 0x24 icon strides, and 0x54/0x204
 * allocations checked in 80158200-8015983C. [I] Original types are unknown. */
typedef struct sbImpactVector3 { f32 x, y, z; } sbImpactVector3;
typedef struct sbImpactAngles3 { s32 x, y, z; } sbImpactAngles3;
typedef struct sbImpactCommand {
    u32 unk0;
    s32 commandIndex;
    u8 unk8[4];
    s32 unkC, enabled;
    u8 unk14[8];
} sbImpactCommand;
typedef struct sbImpactControl { u8 unk0[0x14]; sbImpactCommand commands[1]; } sbImpactControl;
typedef struct sbImpactRequests { s32 unk0, pendingSoundId; s16 reactionRequested, unkA, commandSoundPending, commandSoundLatched; s32 soundCommandIndex; } sbImpactRequests;
typedef struct sbImpactProjectileWorkView {
    u8 unk0[0x1EF];
    s8 shotComplete;
    u8 unk1F0[0x40];
    u16 specialImpact;
} sbImpactProjectileWorkView;
typedef struct sbWeaponImpactTrigger {
    s32 active;
    s16 firedThisUpdate, fired;
    s32 slotIndex;
    sbImpactControl *control;
    sbImpactRequests *requests;
    sbImpactVector3 position;
    sbImpactAngles3 angles;
    u8 unk2C[0x10];
    s32 normalPresentationId, specialPresentationId;
    UnkTask *projectileTask;
    u8 unk48[0xC];
} sbWeaponImpactTrigger;
typedef struct sbStatusPanelIconRow {
    u8 unk0[0x18];
    s16 panelIndex, textureIndex, unk1C, state, unk20;
    u8 alpha, unk23;
} sbStatusPanelIconRow;
typedef struct sbStatusPanelWork {
    u32 flags;
    s32 visible, unk8;
    f32 depth;
    s16 panelIndex, mode;
    s32 hpDeltaMagnitude, hpAnimationDirection;
    u8 unk1C[4];
    f32 displayedHp, hpStep;
    s32 currentHp, maxHp, initialHp, targetHp;
    u8 unk38[4];
    u16 conditions, addedConditions, clearingConditions;
    u8 unk42[2];
    s16 fadeMode, fadeDuration, fadeDelay, unk4A;
    u8 unk4C[0x20];
    s16 clearingIconAlpha, fadeAlpha;
    u8 unk70[2];
    s16 portraitTextureIndex;
    void *portraitTextures;
    char hpDeltaText[0x10];
    f32 x, y;
    u8 unk90[8];
    void *drawTextures;
    sbStatusPanelIconRow icons[9];
    u8 unk1E0[4];
    f32 hpRatio, drawDepth;
    s16 drawTextureIndex, hpChangeTint;
    u8 alpha, unk1F1[3];
    UnkTask *task;
    u8 unk1F8[4];
    s16 flagHoldFrames;
    u8 unk1FE[6];
} sbStatusPanelWork;
typedef struct sbStatusPanelCreateParams { void *portraitTextures; s32 portraitTextureIndex; s16 panelIndex; u8 unkA[2]; s32 maxHp, currentHp; } sbStatusPanelCreateParams;

#ifdef __MWERKS__
typedef char sbWeaponImpactTriggerSize[sizeof(sbWeaponImpactTrigger) == 0x54 ? 1 : -1];
typedef char sbStatusPanelWorkSize[sizeof(sbStatusPanelWork) == 0x204 ? 1 : -1];
typedef char sbStatusPanelIconRowSize[sizeof(sbStatusPanelIconRow) == 0x24 ? 1 : -1];
typedef char sbImpactCommandSize[sizeof(sbImpactCommand) == 0x1C ? 1 : -1];
#endif

void sbActivateWeaponImpactTrigger(sbWeaponImpactTrigger *trigger, sbImpactVector3 *point, sbImpactAngles3 *angles);
void sbResetWeaponImpactTrigger(sbWeaponImpactTrigger *trigger);
void sbUpdateWeaponImpactTrigger(sbWeaponImpactTrigger *trigger);
void sbBindWeaponImpactTrigger(sbWeaponImpactTrigger *trigger, sbImpactRequests *link, s32 slotIndex, s32 normalPresentationId, s32 specialPresentationId, sbImpactControl *control, UnkTask *projectileTask);
void sbFreeWeaponImpactTrigger(sbWeaponImpactTrigger *trigger);
sbWeaponImpactTrigger *sbCreateWeaponImpactTrigger(void);
void sbStatusPanelApplyHpDelta(s16 panelIndex, s32 hpDelta);
void sbStatusPanelClearConditions(s16 panelIndex, u16 mask, s32 mode);
void sbStatusPanelAddConditions(s16 panelIndex, u16 mask);
void sbStatusPanelStartFade(s16 panelIndex, s8 mode, s16 duration, s16 delay);
void sbStatusPanelSetMode(s16 panelIndex, s16 mode);
void sbStatusPanelHide(s16 panelIndex);
void sbStatusPanelShow(s16 panelIndex);
void sbStatusPanelCreate(sbStatusPanelCreateParams *init);
void sbStatusPanelUpdate(UnkTask *task);
void sbStatusPanelTask(UnkTask *task);
void sbStatusPanelRelease(void);
void sbStatusPanelInitResources(void);
void sbStatusPanelUpdateFade(UnkTask *task);
void sbStatusPanelUpdateHp(UnkTask *task);
u8 sbStatusPanelUpdateIcons(UnkTask *task);
u8 sbStatusPanelBuildIconRows(sbStatusPanelWork *work, s32 enabled);
void sbStatusPanelDrawPortrait(sbStatusPanelWork *work);

#endif
