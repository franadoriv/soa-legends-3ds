#include "game/battle/b_magic_menu.h"
#include "game/memory.h"
#include "game/system/pad_button_repeat.h"
#include "game/system/game_state.h"

extern bMagicMenuSpellView lbl_802C4BF0[];
extern bMenuConsumableItemView lbl_802C7C34[];
extern void *lbl_802F6918[];
extern bMenuActionReservationView lbl_80309174[];
extern battleActorStats *lbl_80309DE4[];
extern UnkTask *lbl_80347308;
extern UnkTask *lbl_80347314;
extern UnkTask *lbl_80347318;
extern s32 lbl_80347330;
extern battleEncounterState *lbl_80347390;
extern s32 lbl_8034757C;
extern s32 lbl_80346C10;

extern s32 characterHasLearnedSkill(CharacterRecord *, s8);
extern s32 battleCompareMenuSortKeys(const void *, const void *);
extern void qsort(void *, u32, u32, s32 (*)(const void *, const void *));
extern void bHudCreateSelectionList(void *);
extern void bHudCloseSelectionList(void);
extern u32 sndPlaySequence(s32, s8, s8);
extern void bSelectMenuAction(UnkTask *, s32, s16, s32);

/* NON_MATCHING: bBuildMagicMenu - pass 1: two loop shapes leave typed entry addressing and register allocation different; all scan, wrap and padding paths reviewed. */
void bBuildMagicMenu(bMagicMenuState *menu)
{
    CharacterRecord *character;
    bMagicMenuSpellView *spell;
    bMagicMenuEntry *entry;
    void **description;
    s32 category;
    s32 spellId;
    s32 hasLearnedSpell;
    s32 entryCount;
    s16 availableSpirit;
    s8 spiritCost;

    menu->categoryMask = 0;
    character = &gameState.characters[gameState.party[lbl_80347330]];
    for (category = 0; category < 6; category++) {
        spell = lbl_802C4BF0;
        spellId = 0;
        for (;;) {
            if (characterHasLearnedSkill(character, (s8)spellId) && category == spell->category) {
                hasLearnedSpell = 1;
                break;
            }
            spellId++;
            spell++;
            if (spellId >= 36) {
                hasLearnedSpell = 0;
                break;
            }
        }
        if (hasLearnedSpell) {
            menu->categoryMask |= 1 << category;
        }
    }

    category = menu->category;
    for (;;) {
        if (menu->categoryMask & (1 << (category - 3))) {
            menu->category = category;
            break;
        }
        category++;
        if (category > 8) {
            category = 3;
        }
    }

    entryCount = 0;
    availableSpirit = lbl_80347390->availableSpirit;
    category = menu->category - 3;
    spell = lbl_802C4BF0;
    description = lbl_802F6918;
    entry = menu->entries;
    for (spellId = 0; spellId < 36; spellId++) {
        if (characterHasLearnedSkill(character, (s8)spellId) && category == spell->category) {
            entry->actionId = spellId;
            spiritCost = spell->spiritCost;
            entry->definition = spell;
            entry->sortKey = spell->sortKey;
            entry->spiritCost = spiritCost;
            entry->description = *description;
            if (availableSpirit >= spiritCost && (s8)lbl_80309DE4[lbl_80347330]->currentMp > 0) {
                entry->enabled = 1;
            } else {
                entry->enabled = 0;
            }
            entry++;
            entryCount++;
        }
        spell++;
        description++;
    }
    menu->count = entryCount;
    for (entry = &menu->entries[entryCount]; entryCount < 8; entryCount++, entry++) {
        entry->actionId = -1;
        entry->sortKey = 10000;
        entry->definition = 0;
        entry->spiritCost = -1;
        entry->enabled = 0;
    }
    qsort(menu->entries, menu->count, sizeof(bMagicMenuEntry), battleCompareMenuSortKeys);
    menu->movement = 0;
    menu->flags = 0;
}

/* NON_MATCHING: bReserveMenuActionCost - pass 1: two typed reservation-pointer shapes leave item-index arithmetic and register allocation different; signed refunds and every action reviewed. */
void bReserveMenuActionCost(s32 actorSlot, s8 spiritCost, s32 actionKind)
{
    s8 *reservedCost;
    bMagicMenuState *menu;
    s8 previousCost;
    s16 itemId;

    switch (actionKind) {
    case 5:
        reservedCost = &lbl_80309174[actorSlot].reservedCost;
        previousCost = *reservedCost;
        if (previousCost > 0) {
            switch (lbl_80309174[lbl_80347330].actionKind) {
            case 5:
                itemId = lbl_80309174[lbl_80347330].actionId;
                if (itemId != -1 && lbl_802C7C34[itemId - 240].consumedOnUse != 0) {
                    battleAddItem(itemId);
                }
                break;
            case 1:
                lbl_80309DE4[actorSlot]->currentMp++;
                /* Fall through. */
            case 8:
            case 2:
                lbl_80347390->availableSpirit += previousCost;
                break;
            }
            *reservedCost = 0;
        }
        menu = lbl_80347308->unk24;
        itemId = menu->entries[menu->selectedIndex].actionId;
        lbl_80309174[lbl_80347330].actionId = itemId;
        if (lbl_802C7C34[itemId - 240].consumedOnUse != 0) {
            battleConsumeItem(itemId);
        }
        *reservedCost = 1;
        break;
    case 1:
        lbl_80309DE4[actorSlot]->currentMp--;
        /* Fall through. */
    case 8:
    case 2:
        reservedCost = &lbl_80309174[actorSlot].reservedCost;
        previousCost = *reservedCost;
        if (previousCost > 0) {
            switch (lbl_80309174[lbl_80347330].actionKind) {
            case 5:
                itemId = lbl_80309174[lbl_80347330].actionId;
                if (itemId != -1 && lbl_802C7C34[itemId - 240].consumedOnUse != 0) {
                    battleAddItem(itemId);
                }
                break;
            case 1:
                lbl_80309DE4[actorSlot]->currentMp++;
                /* Fall through. */
            case 8:
            case 2:
                lbl_80347390->availableSpirit += previousCost;
                break;
            }
            *reservedCost = 0;
        }
        lbl_80347390->availableSpirit -= spiritCost;
        *reservedCost = spiritCost;
        break;
    }
}

/* NON_MATCHING: bMagicMenuTask - pass 1: sparse switch dispatch and typed selected-entry addressing differ; all eight original jump-table slots and input priorities reviewed. */
void bMagicMenuTask(UnkTask *task)
{
    bMagicMenuState *menu;
    s32 oldCategory;
    s32 category;
    bMagicMenuEntry *entry;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        menu = fn_801E1C7C(sizeof(bMagicMenuState));
        task->unk24 = menu;
        menu->category = 3;
        bBuildMagicMenu(menu);
        menu->flags |= 1;
        menu->selectedIndex = 0;
        menu->pageIndex = 0;
        menu->pageCount = 1;
        break;
    case 1:
        if (lbl_80346C10 == 0) {
            bHudCreateSelectionList(task->unk24);
            task->unk19[0] = 2;
            lbl_80346C10 = 1;
        }
        break;
    case 2:
        menu = task->unk24;
        menu->movement = 0;
        if (menu->selectedIndex < 0) {
            break;
        }
        if (menu->count > 1) {
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 8) {
                sndPlaySequence(0, 1, 0);
                menu->movement = 1;
                break;
            }
            if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 4) {
                sndPlaySequence(0, 1, 0);
                menu->movement = 2;
                break;
            }
        }
        if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 1) {
            oldCategory = menu->category;
            category = oldCategory;
            do {
                category--;
                if (category < 3) {
                    category = 8;
                }
            } while (!(menu->categoryMask & (1 << (category - 3))));
            if (oldCategory != category) {
                menu->category = category;
                menu->selectedIndex = 0;
                bBuildMagicMenu(menu);
                menu->flags |= 1;
                sndPlaySequence(0, 1, 0);
            }
        } else if (padButtonRepeatStates[lbl_8034757C].repeatButtons & 2) {
            oldCategory = menu->category;
            category = oldCategory;
            do {
                category++;
                if (category > 8) {
                    category = 3;
                }
            } while (!(menu->categoryMask & (1 << (category - 3))));
            if (oldCategory != category) {
                menu->category = category;
                menu->selectedIndex = 0;
                bBuildMagicMenu(menu);
                menu->flags |= 1;
                sndPlaySequence(0, 1, 0);
            }
        } else if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x100) {
            entry = &menu->entries[menu->selectedIndex];
            if (entry->enabled != 0) {
                bSelectMenuAction(task, lbl_80347330, entry->actionId, 1);
                lbl_80309174[lbl_80347330].actionKind = 1;
                sndPlaySequence(0, 1, 2);
            } else {
                sndPlaySequence(0, 1, 3);
            }
        } else if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x200) {
            lbl_80347318->unk19[0] = 2;
            task->unk19[0] = 7;
            sndPlaySequence(0, 1, 7);
        } else if (padButtonRepeatStates[lbl_8034757C].pressedButtons & 0x400) {
            menu->flags |= 2;
            task->unk19[0] = 6;
            sndPlaySequence(0, 1, 6);
        }
        break;
    case 6:
        if (padButtonRepeatStates[lbl_8034757C].pressedButtons != 0) {
            task->unk19[0] = 2;
            menu = task->unk24;
            menu->flags &= ~2;
            sndPlaySequence(0, 1, 7);
        }
        break;
    case 7:
        task->unk18 |= 0x40;
        lbl_80347314 = 0;
        bHudCloseSelectionList();
        lbl_80346C10 = 0;
        break;
    }
}
