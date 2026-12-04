#ifndef GAME_STATUS_MENU_STATUS_MENU_EQUIPMENT_SLOTS_H
#define GAME_STATUS_MENU_STATUS_MENU_EQUIPMENT_SLOTS_H

#include "game/status_menu/status_menu_spell_list_and_journal_viewer.h"

/* [V] Three signed equipment halfwords and the 0x5C person stride are
 * checked throughout 80174518-8017567C. [I] Original declarations are unknown. */
typedef struct statusMenuEquipmentCharacterView {
    u8 unk0[0x10]; s16 weaponId,armorId,accessoryId; u8 unk16[0x46];
} statusMenuEquipmentCharacterView;


/* [V] Complete 80186E20 writes this 0xC configuration record. */
typedef struct statusMenuEquipmentSlotDetailConfig {
    s8 equipmentCategory,cacheIndex,panelIndex; u8 unk3; f32 unk4; void *itemCache;
} statusMenuEquipmentSlotDetailConfig;

#ifdef __MWERKS__
typedef char statusMenuEquipmentCharacterViewSize[sizeof(statusMenuEquipmentCharacterView)==0x5C?1:-1];
typedef char statusMenuEquipmentSlotDetailConfigSize[sizeof(statusMenuEquipmentSlotDetailConfig)==0xC?1:-1];
#endif

s32 statusMenuUpdateEquipmentSlotSelection(void),statusMenuPollEquipmentSlotInput(void);
void statusMenuUpdateEquipmentSlotCharacterSwitch(void),statusMenuRefreshEquipmentSlotCharacter(void),statusMenuSlideEquipmentSlotCharacterPanels(s8,s8);
void statusMenuAnimateEquipmentSlotCancel(void),statusMenuAnimateEquipmentSlotConfirm(void),statusMenuAnimateEquipmentSlotEntry(void),statusMenuResetEquipmentSlotWidgetPositions(void),statusMenuShowEquipmentSlotWidgets(void);

#endif
