#ifndef GAME_STATUS_MENU_STATUS_MENU_SELECTION_H
#define GAME_STATUS_MENU_STATUS_MENU_SELECTION_H

#include "game/status_menu/status_menu_widgets.h"

/* [V] Widths/strides checked against 80181318-80185C00. The common
 * menu, result, widget and animation layouts are in status_menu/status_menu_widgets.h.
 * [I] These additional layouts describe accesses, not original names. */
typedef struct statusMenuActionCharacterView {
    u8 unk0[0xD]; s8 currentMp, maxMp; u8 unkF[9]; s16 currentHp, maxHp;
    u8 unk1C[0x40];
} statusMenuActionCharacterView;


typedef struct statusMenuActionStatsView {
    u8 unk0[0x48]; s16 primaryStat0, primaryStat1, primaryStat2, primaryStat3, primaryStat4;
    u8 unk52[0x26];
} statusMenuActionStatsView;

typedef struct statusMenuSpellEffectView {
    u8 unk0[0x15]; s8 effect; u8 unk16[0x1A];
} statusMenuSpellEffectView;

typedef struct statusMenuSpriteArchiveView {
    void *images; u32 count; u32 *offsets;
} statusMenuSpriteArchiveView;

typedef struct statusMenuTargetShipView {
    u8 unk0[0x14]; s32 currentHp;
} statusMenuTargetShipView;

typedef struct statusMenuSelectionContextView {
    s8 *party; statusMenuTargetShipView *ship; void *shipStats; s8 partyCount; u8 unkD[3];
    UnkTask *widgetTasks[185]; s32 menuStates[22]; f32 unk34C, unk350, unk354, unk358;
} statusMenuSelectionContextView;

#ifdef __MWERKS__
typedef char statusMenuActionCharacterViewSize[sizeof(statusMenuActionCharacterView)==0x5C?1:-1];
typedef char statusMenuActionStatsViewSize[sizeof(statusMenuActionStatsView)==0x78?1:-1];
typedef char statusMenuSpellEffectViewSize[sizeof(statusMenuSpellEffectView)==0x30?1:-1];
typedef char statusMenuSelectionContextViewSize[sizeof(statusMenuSelectionContextView)==0x35C?1:-1];
#endif

s32 statusMenuUpdateTargetSelection(void), statusMenuHandleTargetSelectionInput(void);
void statusMenuResetInventoryCategorySelection(void), statusMenuResetTargetSelectionPositions(void), statusMenuAnimateTargetSelectionExit(void), statusMenuAnimateTargetSelectionEntry(void);
void statusMenuInitTargetSelection(void), statusMenuApplySelectedAction(void);
s32 statusMenuTargetNeedsHpRecovery(s8), statusMenuIsTargetStatBelowCap(s32, s32);
s16 statusMenuGetCharacterStatForEffect(s32, s32);
s32 statusMenuUpdatePartyOverview(void), statusMenuHandlePartyOverviewInput(void);
void statusMenuDrawOverviewPageArrows(void), statusMenuInitPartyOverviewSelection(void), statusMenuAnimatePartyOverviewCancel(void), statusMenuAnimatePartyOverviewConfirm(void);
void statusMenuAnimatePartyOverviewEntry(void), statusMenuResetPartyOverviewPositions(void), statusMenuShowPartyOverviewWidgets(void), statusMenuRefreshOverviewCharacterIcons(void);
s32 statusMenuUpdateExtrasSelection(void), statusMenuHandleExtrasSelectionInput(void);
void statusMenuOpenSelectedExtrasMenu(void), statusMenuRefreshWantedPosterEntry(void), statusMenuInitExtrasSelection(void);
void statusMenuAnimateExtrasCancel(void), statusMenuAnimateExtrasConfirm(void), statusMenuAnimateExtrasEntry(void), statusMenuResetExtrasPositions(void);

#endif
