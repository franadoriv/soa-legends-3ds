#ifndef GAME_BATTLE_B_ITEM_EQUIPMENT_MENU_H
#define GAME_BATTLE_B_ITEM_EQUIPMENT_MENU_H

#include "game/task.h"

/* [V] Layout and signed byte/halfword accesses checked against the three
 * functions at 80079C5C-8007B010. [I] Names describe their observed roles. */
typedef struct bItemMenuEntry {
    s8 enabled;
    s8 quantityOrEquipped;
    u8 unk2[2];
    s16 itemId;
    u8 unk6[2];
    void *definition;
    void *description;
} bItemMenuEntry;

typedef struct bItemMenuState {
    s8 entryCount;
    s8 categoryOrElement;
    s8 categoryOrElementMask;
    s8 selectedIndex;
    s8 pageIndex;
    s8 pageCount;
    s8 cursorMovement;
    u8 flags;
    bItemMenuEntry entries[6];
    u8 unk68[0x20];
} bItemMenuState;

typedef struct bItemMenuActorView {
    u8 unk0[0xB6];
    s16 weaponId;
    u8 unkB8[0x48];
    s8 weaponElement;
    u8 unk101;
    s16 armorId;
    s16 accessoryId;
} bItemMenuActorView;

typedef struct bItemMenuPartyStatusRow {
    s8 weaponElement;
    u8 unk1[0xD];
} bItemMenuPartyStatusRow;

typedef struct bItemMenuPartyStatusView {
    u8 unk0[0xE];
    bItemMenuPartyStatusRow partyRows[4];
} bItemMenuPartyStatusView;

typedef struct bItemMenuCommandTaskView {
    u8 unk0[0x28];
    bItemMenuPartyStatusView *partyStatus;
} bItemMenuCommandTaskView;

typedef struct bItemMenuActionView {
    s32 actionKind;
    u8 unk4[0x1C];
} bItemMenuActionView;

typedef struct bItemMenuStockEntry {
    s16 itemId;
    s8 quantity;
    u8 unk3;
} bItemMenuStockEntry;


typedef struct bItemMenuBattleItemsView {
    u8 unk0[0x38];
    bItemMenuStockEntry items[80];
} bItemMenuBattleItemsView;

typedef struct bItemMenuWeaponDefinitionView {
    u8 unk0[0x20];
} bItemMenuWeaponDefinitionView;

typedef struct bItemMenuEquipmentDefinitionView {
    u8 unk0[0x28];
} bItemMenuEquipmentDefinitionView;

typedef struct bItemMenuItemDefinitionView {
    u8 unk0[0x11];
    u8 flags;
    u8 unk12[0x12];
} bItemMenuItemDefinitionView;

#ifdef __MWERKS__
typedef char bItemMenuEntrySizeCheck[sizeof(bItemMenuEntry) == 16 ? 1 : -1];
typedef char bItemMenuStockSizeCheck[sizeof(bItemMenuStockEntry) == 4 ? 1 : -1];
typedef char bItemMenuStateSizeCheck[sizeof(bItemMenuState) == 0x88 ? 1 : -1];
#endif

void bWeaponElementMenuTask(UnkTask *task);
void bBuildItemEquipmentMenuPage(bItemMenuState *menu);
void bItemEquipmentMenuTask(UnkTask *task);

#endif
