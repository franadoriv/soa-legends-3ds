#ifndef GAME_STATUS_MENU_STATUS_MENU_OPTIONS_JOURNAL_H
#define GAME_STATUS_MENU_STATUS_MENU_OPTIONS_JOURNAL_H

#include "game/status_menu/status_menu_widgets.h"

/* [V] Signed halfword equipment arrays at +18/+22 are read at 8017C9D4
 * and written at 8017BB74/8017BB84. The two categories have five/three
 * slots (8017D250, 8017D534). [I] Historical type/field names are unknown. */
typedef struct statusMenuShipEquipmentView {
    u8 unk0[0x18];
    s16 equipment[5];
    s16 accessories[3];
} statusMenuShipEquipmentView;

typedef struct statusMenuSelectionContext {
    void *party;
    statusMenuShipEquipmentView *ship;
    void *shipStats;
    s8 partyCount;
    u8 unkD[3];
    UnkTask *tasks[185];
    s32 states[22];
    f32 unk34C,unk350,unk354,pageArrowAlpha;
} statusMenuSelectionContext;

#ifdef __MWERKS__
typedef char statusMenuSelectionContextSize[sizeof(statusMenuSelectionContext)==0x35C?1:-1];
typedef char statusMenuShipEquipmentViewSize[sizeof(statusMenuShipEquipmentView)==0x28?1:-1];
#endif

s32 statusMenuUpdateOptions(void),statusMenuHandleOptionsInput(void);
void statusMenuInitOptionsAvailability(void),statusMenuSlideOptionsOut(void),statusMenuSlideOptionsIn(void),statusMenuPositionOptionsForEntry(void);
s32 statusMenuUpdateJournalCategorySelection(void),statusMenuHandleJournalCategoryInput(void);
void statusMenuInitJournalCategoryAvailability(void),statusMenuSlideJournalCategoriesIn(void),statusMenuSlideJournalCategoriesOut(void),statusMenuSlideJournalCategoriesForListEntry(void);
void statusMenuPositionJournalCategoriesForListReturn(void),statusMenuPositionJournalCategoriesForEntry(void);
s32 statusMenuUpdateShipEquipmentItemSelection(void);
void statusMenuEquipSelectedShipItem(void),statusMenuDrawShipEquipmentListPageArrows(void);
s32 statusMenuHandleShipEquipmentListInput(void);
void statusMenuSlideShipEquipmentListOut(void),statusMenuSlideShipEquipmentListIn(void),statusMenuPositionShipEquipmentListForEntry(void),statusMenuShowShipEquipmentListWidgets(void),statusMenuInitShipEquipmentItemSelection(void);
s32 statusMenuUpdateShipEquipmentSlotSelection(void);

#endif
