#ifndef GAME_STATUS_MENU_STATUS_MENU_HELPERS_H
#define GAME_STATUS_MENU_STATUS_MENU_HELPERS_H

#include "game/status_menu/status_menu_journal_panel.h"

/* [V] Member widths and table strides checked in 80193F28-801949AC.
 * [I] Original declarations and unsupported-mode preconditions are unknown. */
typedef struct statusMenuHelperContextView {
    u32 unk0; void *ship; u8 unk8[0x270]; UnkTask *vmResultsWidget;
} statusMenuHelperContextView;
typedef struct statusMenuHelperResource { u8 unk0[0x18]; u16 unk18; } statusMenuHelperResource;
typedef struct statusMenuHelperContainer { u32 unk0; statusMenuHelperResource *unk4; } statusMenuHelperContainer;
typedef struct statusMenuHelperWork { u8 unk0[0xBC]; statusMenuHelperContainer *unkBC; } statusMenuHelperWork;
typedef struct statusMenuRumbleProbeView { u32 unk0,unk4; s32 rumbleMotorProbe; } statusMenuRumbleProbeView;
typedef struct statusMenuJournalAndOptionsView {
    u8 unk0[0x70C]; s32 journalKind; u8 unk710[0x1A4]; s32 optionChoice;
} statusMenuJournalAndOptionsView;
typedef union statusMenuProgressFlagsView {
    u32 words[0x356]; struct { u8 unk0[0x88]; u32 options; } fields;
} statusMenuProgressFlagsView;
typedef struct statusMenuJournalSelectionView { u32 unk0,row; u8 unk8[0x3C]; s32 column; } statusMenuJournalSelectionView;
typedef struct statusMenuJournalParentView { statusMenuJournalSelectionView *menu; } statusMenuJournalParentView;
typedef union statusMenuOptionSelections { s8 values[4]; struct { s8 monoSound,invertLook,rumbleDisabled,vmOption; } fields; } statusMenuOptionSelections;
typedef struct statusMenuShipSortState { s32 sortOrder,unk4; } statusMenuShipSortState;

#ifdef __MWERKS__
typedef char statusMenuHelperContextViewSize[sizeof(statusMenuHelperContextView)==0x27C?1:-1];
typedef char statusMenuHelperWorkSizeCheck[sizeof(statusMenuHelperWork)==0xC0?1:-1];
typedef char statusMenuJournalAndOptionsViewSize[sizeof(statusMenuJournalAndOptionsView)==0x8B8?1:-1];
typedef char statusMenuJournalSelectionViewSize[sizeof(statusMenuJournalSelectionView)==0x48?1:-1];
typedef char statusMenuShipSortStateSize[sizeof(statusMenuShipSortState)==8?1:-1];
#endif

s32 statusMenuGetVmExplorationResult(void); u16 fn_80193F58(void); s32 fn_80193F78(void);
const u8 *statusMenuGetPlayerRankLabel(void); char *statusMenuGetCompanionName(void);
void inventoryToggleAndSortGroup(s32,s32),statusMenuToggleItemSortOrder(s32);
s32 shipGetCurrentMaxHp(void),statusMenuIsVmOptionAvailable(void),statusMenuIsRumbleOptionAvailable(void),statusMenuIsInvertLookOptionAvailable(void),statusMenuIsSoundOptionAvailable(void);
void statusMenuSetVmOption(void),statusMenuSetRumbleOption(void),statusMenuSetInvertLookOption(void),statusMenuSetSoundOption(void),statusMenuApplySoundOption(void);
void statusMenuRefreshOptionSelections(void),statusMenuInitSoundOptionFromSystem(void);
s32 statusMenuGetOptionSelection(s8),statusMenuGetJournalResourceSlot(void),statusMenuGetJournalListMenuId(void),statusMenuGetJournalRowCount(void),statusMenuGetJournalDetailWidgetId(void),statusMenuGetJournalListWidgetId(void),statusMenuGetJournalHeaderWidgetId(void),statusMenuGetJournalKind(void);
s32 statusMenuFormatJournalModelFileName(char *,s32),statusMenuFormatSelectedJournalModelFileName(char *),statusMenuIsJournalEntryUnlocked(s32,s32,s32);

#endif
