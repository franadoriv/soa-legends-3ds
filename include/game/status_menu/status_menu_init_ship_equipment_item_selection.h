#ifndef GAME_STATUS_MENU_STATUS_MENU_INIT_SHIP_EQUIPMENT_ITEM_SELECTION_H
#define GAME_STATUS_MENU_STATUS_MENU_INIT_SHIP_EQUIPMENT_ITEM_SELECTION_H

#include "game/status_menu/status_menu_options_journal.h"

#ifdef __MWERKS__
extern __declspec(section ".sdata2") const f32 statusMenuShipEquipmentListDepth[1];
extern __declspec(section ".sdata2") const f32 statusMenuShipEquipmentListDepthStep[2];
#else
extern const f32 statusMenuShipEquipmentListDepth[1],statusMenuShipEquipmentListDepthStep[2];
#endif

#endif
