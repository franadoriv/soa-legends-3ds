#ifndef GAME_STATUS_MENU_STATUS_MENU_INVENTORY_SELECTION_H
#define GAME_STATUS_MENU_STATUS_MENU_INVENTORY_SELECTION_H

#include "game/status_menu/status_menu_equipment_list.h"

/* [V] Complete unit accesses were checked against the shared caller-owned
 * menu, result, widget, context and roster views. No new work is allocated. */
s32 statusMenuUpdateInventorySelection(void),statusMenuHandleInventorySelectionInput(void);
void statusMenuDrawInventoryNavigationArrows(void),statusMenuToggleInventoryCategorySortOrder(void),statusMenuSlideOutInventoryWidgets(void),statusMenuSlideInInventoryWidgets(void);
void statusMenuResetInventorySummaryPositions(void),statusMenuResetInventoryListPositions(void),statusMenuShowInventoryWidgets(void),statusMenuInitInventoryCategories(void);

#endif
