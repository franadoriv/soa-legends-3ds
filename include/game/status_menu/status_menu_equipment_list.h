#ifndef GAME_STATUS_MENU_STATUS_MENU_EQUIPMENT_LIST_H
#define GAME_STATUS_MENU_STATUS_MENU_EQUIPMENT_LIST_H

#include "game/status_menu/status_menu_spell_list_and_journal_viewer.h"

/* [V] Complete unit checks the 0x5C stride, signed weapon byte and three
 * equipment halfwords. [I] Historical declarations and meanings are unknown. */
typedef struct statusMenuEquipmentCharacterView {
    u8 unk0[0xF]; s8 weaponElement; s16 weaponId,armorId,accessoryId; u8 unk16[0x46];
} statusMenuEquipmentCharacterView;


/* [V] The arrow routine reads the float immediately after the shared prefix. */
typedef struct statusMenuEquipmentContextView {
    u8 unk0[0xC]; s8 partyCount; u8 unkD[3];
    UnkTask *widgetTasks[185]; s32 menuPhases[22];
    f32 unk34C,unk350,unk354,pageArrowAlpha;
} statusMenuEquipmentContextView;

/* [V] Complete 80187F30 writes this menu pointer and signed-byte mask. */
typedef struct statusMenuEquipmentElementSelectorConfig {
    statusMenuSelectionStateView *menu; s8 availableElements; u8 unk5[3];
} statusMenuEquipmentElementSelectorConfig;

/* [V] Complete 80189900/80189958 write the header and six 0x10 records. */
typedef struct statusMenuEquipmentDisplayRow {
    u8 unk0,count,enabled,iconIndex; s32 itemId; void *text; s32 helpText;
} statusMenuEquipmentDisplayRow;
typedef struct statusMenuEquipmentDisplayListConfig {
    u8 scope; s8 category,characterId; u8 valid; statusMenuEquipmentDisplayRow rows[6];
} statusMenuEquipmentDisplayListConfig;

#ifdef __MWERKS__
typedef char statusMenuEquipmentCharacterViewSize[sizeof(statusMenuEquipmentCharacterView)==0x5C?1:-1];
typedef char statusMenuEquipmentContextViewSize[sizeof(statusMenuEquipmentContextView)==0x35C?1:-1];
typedef char statusMenuEquipmentElementSelectorConfigSize[sizeof(statusMenuEquipmentElementSelectorConfig)==8?1:-1];
typedef char statusMenuEquipmentDisplayRowSize[sizeof(statusMenuEquipmentDisplayRow)==0x10?1:-1];
typedef char statusMenuEquipmentDisplayListConfigSize[sizeof(statusMenuEquipmentDisplayListConfig)==0x64?1:-1];
#endif

void statusMenuApplyEquipmentListSelection(void);
s32 statusMenuUpdateEquipmentList(void),statusMenuHandleEquipmentListInput(void);
void statusMenuDrawEquipmentListPageArrows(void),statusMenuAnimateEmptyEquipmentListEntrance(void),statusMenuAnimateEquipmentListExit(void),statusMenuAnimateEquipmentListEntrance(void);
void statusMenuResetEquipmentListWidgetPositions(void),statusMenuShowEquipmentListWidgets(void),statusMenuInitEquipmentListSelection(void);

#endif
