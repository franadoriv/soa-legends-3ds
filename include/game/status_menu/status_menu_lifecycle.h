#ifndef GAME_STATUS_MENU_STATUS_MENU_LIFECYCLE_H
#define GAME_STATUS_MENU_STATUS_MENU_LIFECYCLE_H

#include "game/status_menu/status_menu_equipment_list.h"
#include "game/shop/wshop_utils.h"
#include "game/effect/eff_fade_wipe.h"
#include "game/model/mld_loader.h"
#include "game/system/mll_and_crew_flags.h"
#include "game/system/task_scheduler.h"
#include "game/controller.h"

/* [V] The complete task callback reads a word at +0x84 and a signed byte
 * at +6 in these detached objects. The mode symbol spans 0x120 bytes. [I] Historical types remain unknown. */
typedef struct StatusMenuGameFlagsView {
    u8 unk0[0x84]; u32 flags84;
} StatusMenuGameFlagsView;
typedef struct StatusMenuScenePartView {
    u8 unk0[6]; s8 scenePart; u8 unk7[0x119];
} StatusMenuScenePartView;

#ifdef __MWERKS__
typedef char StatusMenuGameFlagsViewSize[sizeof(StatusMenuGameFlagsView)==0x88?1:-1];
typedef char StatusMenuScenePartViewSize[sizeof(StatusMenuScenePartView)==0x120?1:-1];
#endif

void statusMenuContentTask(UnkTask *),statusMenuControllerTask(UnkTask *);
void statusMenuReleaseAssets(void),statusMenuInitLoadedAssets(void),statusMenuDestroyControllerTask(void),statusMenuCreateControllerTask(void);
void statusMenuRemoveShipEquipmentFromInventory(void),statusMenuAddShipEquipmentToInventory(void);
u32 statusMenuPlaySound(s32);

#endif

