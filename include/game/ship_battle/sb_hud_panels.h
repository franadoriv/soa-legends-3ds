#ifndef GAME_SHIP_BATTLE_SB_HUD_PANELS_H
#define GAME_SHIP_BATTLE_SB_HUD_PANELS_H

#include "game/task.h"

/* [V] Field widths, allocation sizes and offsets checked in 8012F458-80130304.
 * [I] Descriptive field/type names; original declarations are unknown. */
typedef struct sbHudSpriteView {
    u32 unk0;
    void *material;
    u8 unk8[0xC];
    f32 x, y;
} sbHudSpriteView;

typedef struct sbHudMessageWork {
    s8 hidden;
    u8 unk1;
    s8 position;
    u8 unk3;
    const u8 *text;
} sbHudMessageWork;

typedef struct sbHudResultsWork {
    s8 hidden;
    u8 unk1;
    s8 hiddenRows[8];
    s8 indicatorModes[8];
    u8 unk12[2];
    s32 indicatorValues[8];
    const u8 *rowText[8];
} sbHudResultsWork;

typedef struct sbHudMenuSlotsWork {
    u8 hidden;
    s8 animationState;
    u8 unk2[0xA];
    s32 slotColorTypes[8];
    u32 slotColors[8];
    u8 unk4C[0x48];
    s8 partyCount;
    u8 unk95[0x13];
    u32 displayedIcons[8];
    u32 pendingIcons[8];
} sbHudMenuSlotsWork;

typedef struct sbHudPanelTask {
    UnkTaskCallback callback;
    UnkTask *next, *parent;
    u8 unkC[4];
    u32 inlineSize;
    s32 priority;
    u8 flags, state[2], depth, unk1C[4];
    f32 order;
    union {
        sbHudMessageWork *message;
        sbHudResultsWork *results;
        sbHudMenuSlotsWork *menuSlots;
    } work;
    sbHudSpriteView **images;
    u8 unk2C[0x14];
} sbHudPanelTask;

#ifdef __MWERKS__
typedef char sbHudMessageWorkSize[sizeof(sbHudMessageWork) == 8 ? 1 : -1];
typedef char sbHudResultsWorkSize[sizeof(sbHudResultsWork) == 0x54 ? 1 : -1];
typedef char sbHudMenuSlotsWorkSize[sizeof(sbHudMenuSlotsWork) == 0xE8 ? 1 : -1];
typedef char sbHudPanelTaskSize[sizeof(sbHudPanelTask) == 0x40 ? 1 : -1];
#endif

void sbHudMessageSetPosition(s8 position);
void sbHudMessageSetText(const u8 *text);
void sbHudMessageSetHidden(s8 hidden);
void sbHudMessageRequestDestroy(void);
void sbHudMessageCreateTask(void);
void sbHudMessageTask(UnkTask *task);
void sbHudMessageDrawBackground(void);
void sbHudResultsSetRowValue(s8 row, s32 value);
void sbHudResultsSetRowIndicatorMode(s8 row, s8 mode);
void sbHudResultsSetRowHidden(s8 row, s8 hidden);
void sbHudResultsSetRowText(s8 row, const u8 *text);
void sbHudResultsSetHidden(s8 hidden);
void sbHudResultsRequestDestroy(void);
void sbHudResultsCreateTask(void);
void sbHudResultsTask(UnkTask *task);
void sbHudResultsDrawRowIndicator(s8 row);
void sbHudResultsDrawRowBackground(s8 row);
s32 sbHudMenuIsIconTransitionActive(void);
void sbHudMenuSetPartyCount(s8 partyCount);
void sbHudMenuCommitSlotIcons(void);
void sbHudMenuSetSlotIcons(const u32 *icons);
void sbHudMenuSetSlotColorTypes(const s32 *colorTypes);

#endif
