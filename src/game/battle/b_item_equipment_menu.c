#include "game/battle/b_item_equipment_menu.h"
#include "game/memory.h"
#include "game/system/pad_button_repeat.h"
#include "game/system/game_state.h"

extern bItemMenuActorView *lbl_80309DE4[];
extern bItemMenuActionView lbl_80309174[];
extern s32 lbl_80346C10;
extern UnkTask *lbl_803472FC;
extern UnkTask *lbl_80347308;
extern UnkTask *lbl_80347318;
extern s32 lbl_80347330;
extern s32 lbl_8034757C;

void bHudCloseElementSelector(void *work);
void bHudCreateElementSelector(void *work);
void bHudCloseSelectionList(void *work);
void bHudCreateSelectionList(void *work);
void equipRecalcCharacterStats(s32 actor);
void bSelectMenuAction(UnkTask *task, s32 actor, s32 id, s32 kind);
s32 inventoryGetOwnedItemMask(void);
u32 sndPlaySequence(s32, s8, s8);

/* NON_MATCHING: bWeaponElementMenuTask - pass 1: Typed selector-copy loop and defined PPC shift semantics change code generation; two attempts, all state paths and signed loads reviewed. */
void bWeaponElementMenuTask(UnkTask *task)
{
    bItemMenuState *menu;
    bItemMenuState *parentMenu;
    bItemMenuPartyStatusView *partyStatus;
    s32 elementIndex;
    s32 previousElement;
    s32 availableElementMask;
    u32 pressedButtons;
    s8 savedSelectedIndex;
    s32 partySlot;

    switch (task->unk19[0]) {
    case 0:
        menu = fn_801E1C7C(0x88);
        task->unk24 = menu;
        menu->selectedIndex = -1;
        menu->entryCount = 6;
        menu->categoryOrElementMask = inventoryGetOwnedItemMask();
        menu->categoryOrElement = lbl_80309DE4[lbl_80347330]->weaponElement;
        menu->flags |= 1;
        bHudCreateElementSelector(menu);
        task->unk19[0] = 2;
        break;
    case 2:
        menu = task->unk24;
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 1) {
            previousElement = menu->categoryOrElement;
            elementIndex = previousElement;
            availableElementMask = menu->categoryOrElementMask;
            do {
                if (--elementIndex < 0) {
                    elementIndex = 5;
                }
                /* [V] slw uses six count bits and yields zero for 32-63. */
            } while (((u32)elementIndex & 32) || !(availableElementMask & (1U << ((u32)elementIndex & 31))));
            if (elementIndex != previousElement) {
                menu->categoryOrElement = elementIndex;
                sndPlaySequence(0, 1, 0);
            }
        }
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 2) {
            previousElement = menu->categoryOrElement;
            elementIndex = previousElement;
            availableElementMask = menu->categoryOrElementMask;
            do {
                if (++elementIndex > 5) {
                    elementIndex = 0;
                }
            } while (((u32)elementIndex & 32) || !(availableElementMask & (1U << ((u32)elementIndex & 31))));
            if (elementIndex != previousElement) {
                menu->categoryOrElement = elementIndex;
                sndPlaySequence(0, 1, 0);
            }
        }
        pressedButtons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        if (pressedButtons & 0x100) {
            lbl_80347308->unk19[0] = 3;
            task->unk19[0] = 7;
            lbl_80309DE4[lbl_80347330]->weaponElement = menu->categoryOrElement;
            parentMenu = lbl_80347308->unk24;
            lbl_80309DE4[lbl_80347330]->weaponId = parentMenu->entries[parentMenu->selectedIndex].itemId;
            savedSelectedIndex = parentMenu->selectedIndex;
            bBuildItemEquipmentMenuPage(lbl_80347308->unk24);
            parentMenu->selectedIndex = savedSelectedIndex;
            parentMenu->flags |= 1;
            equipRecalcCharacterStats(lbl_80347330);
            partyStatus = ((bItemMenuCommandTaskView *)lbl_80347318)->partyStatus;
            for (partySlot = 0; partySlot < 4; partySlot++) {
                if (lbl_80309DE4[partySlot] != 0) {
                    partyStatus->partyRows[partySlot].weaponElement = lbl_80309DE4[partySlot]->weaponElement;
                }
            }
            sndPlaySequence(0, 1, 0x16);
            lbl_80347318->unk19[0] = 2;
            lbl_80347308->unk19[0] = 7;
            task->unk19[0] = 7;
        } else if (pressedButtons & 0x200) {
            lbl_80347308->unk19[0] = 3;
            task->unk19[0] = 7;
            sndPlaySequence(0, 1, 7);
        }
        break;
    case 7:
        bHudCloseElementSelector(task->unk24);
        task->unk18 |= 0x40;
        lbl_803472FC = 0;
        break;
    }
}

extern bItemMenuBattleItemsView *lbl_80347390;
extern bItemMenuWeaponDefinitionView lbl_802C5790[];
extern bItemMenuEquipmentDefinitionView lbl_802C6190[], lbl_802C6E10[];
extern bItemMenuItemDefinitionView lbl_802C7C34[];
extern void *lbl_802F6A10[], *lbl_802F6B50[], *lbl_802F6C90[], *lbl_802F6DD0[];
extern s32 equipCanSlotEquipItem(s32 actor, u32 id);
extern s32 battleIsSlotActive(s8 actor);

/* [V] All eight calls are in bWeaponElementMenuTask/bItemEquipmentMenuTask. The latter initializes
 * category to 9 and changes it only by cycling 9..14. The former passes that
 * same parent menu, not its own 0..5 selector menu. The rendering callbacks
 * retain the parent pointer and write selection byte 3, never category byte 1.
 * Thus the category-74 path with inherited r31 is outside this closed caller
 * domain. The full call/escape audit is in ignored build/proof/coverage.txt. */
/* NON_MATCHING: bBuildItemEquipmentMenuPage - Category switch restored from the reference; stock-scan loop layout and register allocation still differ. */
void bBuildItemEquipmentMenuPage(bItemMenuState *menu)
{
    bItemMenuStockEntry *inventoryEntries;
    bItemMenuEntry *menuEntry;
    s32 actorSlot = lbl_80347330;
    s32 categoryIndex;
    s32 selectedCategory;
    s32 totalEligibleEntries;
    s32 pageEntryCount;
    s32 eligibleEntryIndex;
    s32 availableQuantity;
    s32 stockIndex;
    s32 otherPartySlot;
    s32 itemId;
    s32 definitionIndex;

    menu->categoryOrElementMask = 2;
    for (stockIndex = 0; stockIndex < 80; stockIndex++) {
        itemId = gameState.inventory.groups.armor[stockIndex].item;
        if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
            menu->categoryOrElementMask |= 4;
            break;
        }
    }
    for (stockIndex = 0; stockIndex < 80; stockIndex++) {
        itemId = gameState.inventory.groups.accessories[stockIndex].item;
        if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
            menu->categoryOrElementMask |= 8;
            break;
        }
    }
    for (stockIndex = 0; stockIndex < 80; stockIndex++) {
        itemId = lbl_80347390->items[stockIndex].itemId;
        if (itemId != -1 && (lbl_802C7C34[itemId - 240].flags & 2)) {
            menu->categoryOrElementMask |= 1;
            break;
        }
    }
    selectedCategory = menu->categoryOrElement;
    /* [V] The domain proof bounds this shift to 0..5; bit 1 is always set,
     * so the selection loop terminates. No PPC slw alias is reachable here. */
    while (!(menu->categoryOrElementMask & (1U << (selectedCategory - 9)))) {
        if (++selectedCategory > 14) selectedCategory = 9;
    }
    menu->categoryOrElement = selectedCategory;
    categoryIndex = menu->categoryOrElement;

    switch (categoryIndex) {
    case 10:
        inventoryEntries = (bItemMenuStockEntry *)(gameState.inventory.entries);
        totalEligibleEntries = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) totalEligibleEntries++;
        }
        menu->pageCount = totalEligibleEntries / 6;
        if (totalEligibleEntries % 6 != 0) menu->pageCount = (u8)menu->pageCount + 1;
        pageEntryCount = 0;
        eligibleEntryIndex = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
                if (menu->pageIndex * 6 <= eligibleEntryIndex) {
                    menuEntry = &menu->entries[pageEntryCount];
                    menuEntry->itemId = itemId;
                    menuEntry->definition = &lbl_802C5790[itemId];
                    menuEntry->description = lbl_802F6A10[itemId];
                    menuEntry->quantityOrEquipped = itemId == lbl_80309DE4[lbl_80347330]->weaponId ? -1 : -2;
                    menuEntry->enabled = 1;
                    pageEntryCount++;
                }
                eligibleEntryIndex++;
            }
            if (pageEntryCount >= 6) break;
        }
        break;
    case 11:
        inventoryEntries = (bItemMenuStockEntry *)(gameState.inventory.groups.armor);
        totalEligibleEntries = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
                availableQuantity = inventoryEntries[stockIndex].quantity;
                for (otherPartySlot = 0; otherPartySlot <= 3; otherPartySlot++) {
                    if (battleIsSlotActive((s8)otherPartySlot) != 0 && lbl_80347330 != otherPartySlot) {
                        if (lbl_80309DE4[otherPartySlot]->armorId == itemId) availableQuantity--;
                    }
                }
                if (availableQuantity > 0) totalEligibleEntries++;
            }
        }
        menu->pageCount = totalEligibleEntries / 6;
        if (totalEligibleEntries % 6 != 0) menu->pageCount = (u8)menu->pageCount + 1;
        pageEntryCount = 0;
        eligibleEntryIndex = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
                availableQuantity = inventoryEntries[stockIndex].quantity;
                definitionIndex = itemId - 80;
                for (otherPartySlot = 0; otherPartySlot <= 3; otherPartySlot++) {
                    if (battleIsSlotActive((s8)otherPartySlot) != 0 && lbl_80347330 != otherPartySlot) {
                        if (lbl_80309DE4[otherPartySlot]->armorId == itemId) availableQuantity--;
                    }
                }
                if (availableQuantity > 0 && menu->pageIndex * 6 <= eligibleEntryIndex) {
                    menuEntry = &menu->entries[pageEntryCount];
                    menuEntry->itemId = itemId;
                    menuEntry->definition = &lbl_802C6190[definitionIndex];
                    menuEntry->description = lbl_802F6B50[definitionIndex];
                    menuEntry->quantityOrEquipped = itemId == lbl_80309DE4[lbl_80347330]->armorId ? -1 : -2;
                    menuEntry->enabled = 1;
                    pageEntryCount++;
                }
                eligibleEntryIndex++;
            }
            if (pageEntryCount >= 6) break;
        }
        break;
    case 12:
        inventoryEntries = (bItemMenuStockEntry *)(gameState.inventory.groups.accessories);
        totalEligibleEntries = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
                availableQuantity = inventoryEntries[stockIndex].quantity;
                for (otherPartySlot = 0; otherPartySlot <= 3; otherPartySlot++) {
                    if (battleIsSlotActive((s8)otherPartySlot) != 0 && lbl_80347330 != otherPartySlot) {
                        if (lbl_80309DE4[otherPartySlot]->accessoryId == itemId) availableQuantity--;
                    }
                }
                if (availableQuantity > 0) totalEligibleEntries++;
            }
        }
        menu->pageCount = totalEligibleEntries / 6;
        if (totalEligibleEntries % 6 != 0) menu->pageCount = (u8)menu->pageCount + 1;
        pageEntryCount = 0;
        eligibleEntryIndex = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && equipCanSlotEquipItem(actorSlot, itemId) != 0) {
                availableQuantity = inventoryEntries[stockIndex].quantity;
                definitionIndex = itemId - 160;
                for (otherPartySlot = 0; otherPartySlot <= 3; otherPartySlot++) {
                    if (battleIsSlotActive((s8)otherPartySlot) != 0 && lbl_80347330 != otherPartySlot) {
                        if (lbl_80309DE4[otherPartySlot]->accessoryId == itemId) availableQuantity--;
                    }
                }
                if (availableQuantity > 0 && menu->pageIndex * 6 <= eligibleEntryIndex) {
                    menuEntry = &menu->entries[pageEntryCount];
                    menuEntry->itemId = itemId;
                    menuEntry->definition = &lbl_802C6E10[definitionIndex];
                    menuEntry->description = lbl_802F6C90[definitionIndex];
                    menuEntry->quantityOrEquipped = itemId == lbl_80309DE4[lbl_80347330]->accessoryId ? -1 : -2;
                    menuEntry->enabled = 1;
                    pageEntryCount++;
                }
                eligibleEntryIndex++;
            }
            if (pageEntryCount >= 6) break;
        }
        break;
    case 9:
    case 13:
    case 14:
        inventoryEntries = lbl_80347390->items;
        totalEligibleEntries = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1 && (lbl_802C7C34[itemId - 240].flags & 2)) totalEligibleEntries++;
        }
        menu->pageCount = totalEligibleEntries / 6;
        if (totalEligibleEntries % 6 != 0) menu->pageCount = (u8)menu->pageCount + 1;
        pageEntryCount = 0;
        eligibleEntryIndex = 0;
        for (stockIndex = 0; stockIndex < 80; stockIndex++) {
            itemId = inventoryEntries[stockIndex].itemId;
            if (itemId != -1) {
                definitionIndex = itemId - 240;
                if (lbl_802C7C34[definitionIndex].flags & 2) {
                    if (menu->pageIndex * 6 <= eligibleEntryIndex) {
                        menuEntry = &menu->entries[pageEntryCount];
                        menuEntry->itemId = itemId;
                        menuEntry->definition = &lbl_802C7C34[definitionIndex];
                        menuEntry->description = lbl_802F6DD0[definitionIndex];
                        menuEntry->quantityOrEquipped = inventoryEntries[stockIndex].quantity;
                        menuEntry->enabled = 1;
                        pageEntryCount++;
                    }
                    eligibleEntryIndex++;
                }
            }
            if (pageEntryCount >= 6) break;
        }
        break;
    }
    menu->entryCount = pageEntryCount;
    /* [V] Each output scan starts at zero and stops at six. Clearing cannot
     * enter the original eight-menuEntry unrolled block within this domain. */
    for (stockIndex = pageEntryCount; stockIndex < 6; stockIndex++) {
        menu->entries[stockIndex].itemId = -1;
        menu->entries[stockIndex].definition = 0;
        menu->entries[stockIndex].quantityOrEquipped = -1;
        menu->entries[stockIndex].enabled = 0;
    }
    menu->cursorMovement = 0;
    menu->flags = 0;
}

/* NON_MATCHING: bItemEquipmentMenuTask - pass 1: Typed state/menuEntry accesses and defined PPC shift semantics change code generation; two attempts, jump-table cases and signed loads reviewed. */
void bItemEquipmentMenuTask(UnkTask *task)
{
    bItemMenuState *menu;
    bItemMenuEntry *menuEntry;
    s32 selectedIndex;
    s32 previousCategory;
    s32 availableCategoryMask;
    s32 actorSlot;
    s8 previousPageIndex;
    s8 savedSelectedIndex;
    u32 pressedButtons;
    u32 repeatDirections;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        menu = fn_801E1C7C(0x88);
        task->unk24 = menu;
        menu->categoryOrElement = 9;
        menu->pageIndex = 0;
        bBuildItemEquipmentMenuPage(menu);
        menu->selectedIndex = -1;
        menu->flags |= 1;
        break;
    case 1:
        if (lbl_80346C10 == 0) {
            bHudCreateSelectionList(task->unk24);
            task->unk19[0] = 2;
            lbl_80346C10 = 1;
            ((bItemMenuState *)task->unk24)->pageIndex = 0;
        }
        break;
    case 2:
        menu = task->unk24;
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 1) {
            previousCategory = menu->categoryOrElement;
            selectedIndex = previousCategory;
            availableCategoryMask = menu->categoryOrElementMask;
            do {
                if (--selectedIndex < 9) {
                    selectedIndex = 14;
                }
            } while (((u32)(selectedIndex - 9) & 32) || !(availableCategoryMask & (1U << ((u32)(selectedIndex - 9) & 31))));
            if (selectedIndex != previousCategory) {
                menu->categoryOrElement = selectedIndex;
                menu->pageIndex = 0;
                bBuildItemEquipmentMenuPage(menu);
                menu->selectedIndex = -1;
                menu->flags |= 1;
                sndPlaySequence(0, 1, 0);
            }
        }
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 2) {
            previousCategory = menu->categoryOrElement;
            selectedIndex = previousCategory;
            availableCategoryMask = menu->categoryOrElementMask;
            do {
                if (++selectedIndex > 14) {
                    selectedIndex = 9;
                }
            } while (((u32)(selectedIndex - 9) & 32) || !(availableCategoryMask & (1U << ((u32)(selectedIndex - 9) & 31))));
            if (selectedIndex != previousCategory) {
                menu->categoryOrElement = selectedIndex;
                menu->pageIndex = 0;
                bBuildItemEquipmentMenuPage(menu);
                menu->selectedIndex = -1;
                menu->flags |= 1;
                sndPlaySequence(0, 1, 0);
            }
        }
        pressedButtons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        if (pressedButtons & 0x100) {
            menu->selectedIndex = 0;
            task->unk19[0] = 3;
            sndPlaySequence(0, 1, 2);
        } else if (pressedButtons & 0x200) {
            lbl_80347318->unk19[0] = 2;
            task->unk19[0] = 7;
            sndPlaySequence(0, 1, 7);
        } else {
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 8) {
                menu->selectedIndex = menu->entryCount - 1;
                task->unk19[0] = 3;
                sndPlaySequence(0, 1, 0);
            }
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 4) {
                menu->selectedIndex = 0;
                task->unk19[0] = 3;
                sndPlaySequence(0, 1, 0);
            }
        }
        break;
    case 3:
        menu = task->unk24;
        menu->cursorMovement = 0;
        if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x200) {
            task->unk19[0] = 2;
            menu->selectedIndex = -1;
            sndPlaySequence(0, 1, 0);
        }
        selectedIndex = menu->selectedIndex;
        if (selectedIndex < 0 || menu->entryCount == 0) {
            break;
        }
        repeatDirections = padButtonRepeatStates[lbl_8034757C].repeatButtons;
        if (repeatDirections & 8) {
            sndPlaySequence(0, 1, 0);
            menu->cursorMovement = 1;
            if (menu->selectedIndex == 0) {
                task->unk19[0] = 2;
                menu->selectedIndex = -1;
                menu->cursorMovement = 0;
            }
        } else if (repeatDirections & 4) {
            sndPlaySequence(0, 1, 0);
            menu->cursorMovement = 2;
            if (menu->selectedIndex == menu->entryCount - 1) {
                task->unk19[0] = 2;
                menu->selectedIndex = -1;
                menu->cursorMovement = 0;
            }
        } else {
            previousPageIndex = menu->pageIndex;
            if (repeatDirections & 1) {
                menu->pageIndex--;
                if (menu->pageIndex < 0) {
                    menu->pageIndex = menu->pageCount - 1;
                }
                if (previousPageIndex != menu->pageIndex) {
                    sndPlaySequence(0, 1, 0);
                }
                bBuildItemEquipmentMenuPage(menu);
                menu->flags |= 1;
                menu->selectedIndex = 0;
                break;
            }
            if (repeatDirections & 2) {
                menu->pageIndex++;
                if (menu->pageIndex >= menu->pageCount) {
                    menu->pageIndex = 0;
                }
                if (previousPageIndex != menu->pageIndex) {
                    sndPlaySequence(0, 1, 0);
                }
                bBuildItemEquipmentMenuPage(menu);
                menu->selectedIndex = 0;
                menu->flags |= 1;
                break;
            }
            pressedButtons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
            if (pressedButtons & 0x100) {
                actorSlot = lbl_80347330;
                menuEntry = &menu->entries[selectedIndex];
                if (menuEntry->enabled == 0) {
                    break;
                }
                switch (menu->categoryOrElement) {
                case 10:
                    if (lbl_803472FC == 0) {
                        task->unk19[0] = 4;
                        lbl_803472FC = taskCreateAfterCurrent(lbl_80347308, bWeaponElementMenuTask);
                        sndPlaySequence(0, 1, 2);
                    }
                    break;
                case 11:
                    if (menuEntry->quantityOrEquipped == -1) {
                        lbl_80309DE4[actorSlot]->armorId = -1;
                    } else {
                        lbl_80309DE4[actorSlot]->armorId = menuEntry->itemId;
                        sndPlaySequence(0, 1, 0x16);
                    }
                    savedSelectedIndex = menu->selectedIndex;
                    bBuildItemEquipmentMenuPage(menu);
                    menu->selectedIndex = savedSelectedIndex;
                    menu->flags |= 1;
                    equipRecalcCharacterStats(actorSlot);
                    lbl_80347318->unk19[0] = 2;
                    task->unk19[0] = 7;
                    break;
                case 12:
                    if (menuEntry->quantityOrEquipped == -1) {
                        lbl_80309DE4[actorSlot]->accessoryId = -1;
                    } else {
                        lbl_80309DE4[actorSlot]->accessoryId = menuEntry->itemId;
                        sndPlaySequence(0, 1, 0x16);
                    }
                    savedSelectedIndex = menu->selectedIndex;
                    bBuildItemEquipmentMenuPage(menu);
                    menu->selectedIndex = savedSelectedIndex;
                    menu->flags |= 1;
                    equipRecalcCharacterStats(actorSlot);
                    lbl_80347318->unk19[0] = 2;
                    task->unk19[0] = 7;
                    break;
                case 9:
                    bSelectMenuAction(task, actorSlot, menuEntry->itemId, 5);
                    lbl_80309174[lbl_80347330].actionKind = 5;
                    sndPlaySequence(0, 1, 2);
                    break;
                }
            } else if (pressedButtons & 0x400) {
                menu->flags |= 2;
                task->unk19[0] = 6;
                sndPlaySequence(0, 1, 6);
            }
        }
        break;
    case 6:
        if (padButtonRepeatStates[lbl_8034757C].pressedButtons != 0) {
            task->unk19[0] = 3;
            menu = task->unk24;
            menu->flags &= ~2;
            sndPlaySequence(0, 1, 7);
        }
        break;
    case 7:
        task->unk18 |= 0x40;
        lbl_80347308 = 0;
        bHudCloseSelectionList(task->unk24);
        lbl_80346C10 = 0;
        break;
    }
}
