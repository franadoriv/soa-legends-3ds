#include "game/battle/b_skill_menu.h"
#include "game/memory.h"
#include "game/system/game_state.h"

extern bSkillMenuAbilityView lbl_802C4BF0[];
extern void *lbl_802F6918[];
extern bSkillMenuActionView lbl_80309174[];
extern battleActorStats *lbl_80309DE4[];
extern bSkillMenuInputView padButtonRepeatStates[];
extern s8 lbl_80346C0C;
extern s32 lbl_80346C10;
extern UnkTask *lbl_80347300, *lbl_80347304, *lbl_80347308;
extern UnkTask *lbl_8034730C, *lbl_80347310, *lbl_80347314, *lbl_80347318;
extern s32 lbl_80347330, lbl_80347338, lbl_8034757C;
extern battleEncounterState *lbl_80347390;

void bHudCloseSelectionList(void *);
void bHudCreateSelectionList(void *);
s32 battleGetActionTargetMode(s32);
s32 battleCompareMenuSortKeys(const void *, const void *);
void bSelectPartyTargetTask(UnkTask *);
void bSelectEnemyTargetTask(UnkTask *);
void bReserveMenuActionCost(s32, s8, s32);
void bRequestCloseCommandMenuTask(UnkTask *);
s32 characterHasLearnedSkill(CharacterRecord *, s8);
void sndPlaySequence(s32, s32, s32);
void qsort(void *, u32, u32, s32 (*)(const void *, const void *));

/* NON_MATCHING: bSelectMenuAction - Zero-case range folding changes the first mode switch; signed-byte arguments and every branch follow the reference. */
void bSelectMenuAction(UnkTask *task, s32 actorSlot, s16 actionId, s32 actionKind)
{
    s8 spiritCost;
    s32 targetMode;

    switch (actionKind) {
    case 8:
        spiritCost = (s8)lbl_80347390->availableSpirit;
        break;
    case 1:
    case 2:
        /* Keep the signed byte extension in the outgoing argument. */
        spiritCost = lbl_802C4BF0[actionId].spiritCost & 0xFFFF;
        break;
    case 3:
    case 4:
    case 5:
    default:
        spiritCost = 0;
        break;
    }
    bReserveMenuActionCost(actorSlot, spiritCost, actionKind);
    lbl_80309174[actorSlot].actionId = actionId;
    targetMode = battleGetActionTargetMode(actorSlot);
    switch ((u8)targetMode) {
    case 1:
        if (lbl_8034730C == 0) {
            lbl_8034730C = taskCreateAfterCurrent(task, bSelectPartyTargetTask);
            task->unk19[0] = 4;
        }
        break;
    case 3:
        if (lbl_80347310 == 0) {
            lbl_80347310 = taskCreateAfterCurrent(task, bSelectEnemyTargetTask);
            task->unk19[0] = 4;
        }
        break;
    case 0:
    case 2:
    case 4:
    case 5:
    case 6:
        lbl_80309174[actorSlot].targetSlot = actorSlot;
        switch (actionKind) {
        case 1:
            bRequestCloseCommandMenuTask(lbl_80347314);
            break;
        case 2:
            if (lbl_80347304 != 0) bRequestCloseCommandMenuTask(lbl_80347304);
            break;
        case 5:
            bRequestCloseCommandMenuTask(lbl_80347308);
            break;
        case 8:
            if (lbl_80347300 != 0) bRequestCloseCommandMenuTask(lbl_80347300);
            break;
        }
        lbl_80347338 = 3;
        break;
    default:
        if ((u8)targetMode >= 0x20U && (u8)targetMode < 0x40U && lbl_80347310 == 0) {
            lbl_80347310 = taskCreateAfterCurrent(task, bSelectEnemyTargetTask);
            task->unk19[0] = 4;
        }
        if ((u8)targetMode >= 0x40U && (u8)targetMode < 0x60U) {
            lbl_80347338 = 3;
            switch (actionKind) {
            case 1:
                bRequestCloseCommandMenuTask(lbl_80347314);
                break;
            case 2:
                if (lbl_80347304 != 0) bRequestCloseCommandMenuTask(lbl_80347304);
                break;
            case 5:
                bRequestCloseCommandMenuTask(lbl_80347308);
                break;
            }
        }
        if ((u8)targetMode >= 0x60U && (u8)targetMode < 0xC8U && lbl_8034730C == 0) {
            lbl_8034730C = taskCreateAfterCurrent(task, bSelectPartyTargetTask);
            task->unk19[0] = 4;
        }
        if ((u8)targetMode >= 0xC8U) {
            lbl_80347338 = 3;
            switch (actionKind) {
            case 1:
                bRequestCloseCommandMenuTask(lbl_80347314);
                break;
            case 2:
                if (lbl_80347304 != 0) bRequestCloseCommandMenuTask(lbl_80347304);
                break;
            case 5:
                bRequestCloseCommandMenuTask(lbl_80347308);
                break;
            }
        }
        break;
    }
}

/* NON_MATCHING: bBuildLearnedSkillMenu - pass 1: typed traversal register allocation differs after two attempts; signed loads and retained fields reviewed. */
void bBuildLearnedSkillMenu(s32 characterId, CharacterRecord *character, bSkillMenuState *menu)
{
    /* [V] Incoming r3 is unused; character and menu arrive in r4 and r5. */
    s16 availableSpirit;
    void **description = &lbl_802F6918[36];
    bSkillMenuEntry *entry = menu->entries;
    bSkillMenuAbilityView *ability = &lbl_802C4BF0[36];
    s32 count = 0;
    s32 abilityId;
    s16 sortKey;
    s8 spiritCost;

    menu->category = 0;
    availableSpirit = lbl_80347390->availableSpirit;
    for (abilityId = 36; abilityId < 60; abilityId++, description++, ability++) {
        if (characterHasLearnedSkill(character, (s8)abilityId) != 0 &&
            (ability->effectMode == 1 || ability->effectMode == 2)) {
            entry->actionId = abilityId;
            sortKey = ability->sortKey;
            spiritCost = ability->spiritCost;
            entry->sortKey = sortKey;
            entry->definition = ability;
            entry->spiritCost = spiritCost;
            entry->description = *description;
            if (availableSpirit >= spiritCost) entry->enabled = 1;
            else entry->enabled = 0;
            if (abilityId == 57 && (lbl_80309DE4[lbl_80347330]->statusFlags & 0x1000)) {
                entry->enabled = 0;
            }
            entry++;
            count++;
        }
    }
    menu->count = count;
    for (; count < 8; count++) {
        menu->entries[count].actionId = -1;
        menu->entries[count].sortKey = 10000;
        menu->entries[count].definition = 0;
        menu->entries[count].spiritCost = -1;
        menu->entries[count].enabled = 0;
    }
    qsort(menu->entries, menu->count, sizeof(bSkillMenuEntry), battleCompareMenuSortKeys);
    menu->categoryMask = 1;
    menu->movement = 0;
    menu->flags = 0;
}

/* NON_MATCHING: bLearnedSkillMenuTask - pass 1: compiler emits a branch tree and a different flag mask after two attempts; all eight state targets reviewed. */
void bLearnedSkillMenuTask(UnkTask *task)
{
    bSkillMenuState *menu;
    bSkillMenuEntry *entry;
    u32 buttons;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        menu = fn_801E1C7C(sizeof(bSkillMenuState));
        task->unk24 = menu;
        bBuildLearnedSkillMenu(gameState.party[lbl_80347330],
                   &gameState.characters[gameState.party[lbl_80347330]], menu);
        menu->selectedIndex = 0;
        menu->pageIndex = 0;
        menu->pageCount = 1;
        menu->flags |= 1;
        /* fallthrough */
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
        if (menu->selectedIndex < 0) break;
        if (menu->count > 1) {
            buttons = padButtonRepeatStates[lbl_8034757C].repeatButtons;
            if (buttons & 8) {
                menu->movement = 1;
                sndPlaySequence(0, 1, 0);
                break;
            }
            if (buttons & 4) {
                menu->movement = 2;
                sndPlaySequence(0, 1, 0);
                break;
            }
        }
        buttons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        if (buttons & 0x100) {
            entry = &menu->entries[menu->selectedIndex];
            if (entry->enabled != 0) {
                sndPlaySequence(0, 1, 2);
                task->unk19[0] = 4;
                bSelectMenuAction(task, lbl_80347330, entry->actionId, 2);
                lbl_80309174[lbl_80347330].actionKind = 2;
            } else {
                sndPlaySequence(0, 1, 3);
            }
        } else if (buttons & 0x200) {
            lbl_80347318->unk19[0] = 2;
            menu->movement = 4;
            task->unk19[0] = 7;
            menu->flags &= ~1;
            sndPlaySequence(0, 1, 7);
        } else if (buttons & 0x400) {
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
        lbl_80347304 = 0;
        bHudCloseSelectionList(task->unk24);
        lbl_80346C10 = 0;
        break;
    case 3:
    case 4:
    case 5:
        break;
    }
}

void bBuildPartySpecialMenu(bSkillMenuState *menu)
{
    bSkillMenuEntry *entry;
    s16 availableSpirit;
    s32 count = 0;

    menu->category = 0;
    availableSpirit = lbl_80347390->availableSpirit;
    if (lbl_80346C0C == 2 || lbl_80346C0C == 5) {
        menu->entries[0].actionId = 61;
        menu->entries[0].definition = &lbl_802C4BF0[61];
        menu->entries[0].spiritCost = availableSpirit;
        menu->entries[0].description = lbl_802F6918[61];
        menu->entries[0].enabled = 1;
        count = 1;
    }
    if (lbl_80346C0C == 3 || lbl_80346C0C == 5) {
        entry = &menu->entries[count];
        entry->actionId = 60;
        entry->definition = &lbl_802C4BF0[60];
        entry->spiritCost = availableSpirit;
        entry->description = lbl_802F6918[60];
        entry->enabled = 1;
        count++;
    }
    menu->count = count;
    for (; count < 8; count++) {
        menu->entries[count].actionId = -1;
        menu->entries[count].definition = 0;
        menu->entries[count].spiritCost = -1;
        menu->entries[count].enabled = 0;
    }
    menu->categoryMask = 1;
    menu->movement = 0;
    menu->flags = 0;
}

/* NON_MATCHING: bPartySpecialMenuTask - pass 1: compiler emits a branch tree and a different flag mask after two attempts; all eight state targets reviewed. */
void bPartySpecialMenuTask(UnkTask *task)
{
    bSkillMenuState *menu;
    bSkillMenuEntry *entry;
    u32 buttons;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        menu = fn_801E1C7C(sizeof(bSkillMenuState));
        task->unk24 = menu;
        bBuildPartySpecialMenu(menu);
        menu->selectedIndex = 0;
        menu->pageIndex = 0;
        menu->pageCount = 1;
        menu->flags |= 1;
        /* fallthrough */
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
        if (menu->selectedIndex < 0) break;
        if (menu->count > 1) {
            buttons = padButtonRepeatStates[lbl_8034757C].repeatButtons;
            if (buttons & 8) {
                menu->movement = 1;
                sndPlaySequence(0, 1, 0);
                break;
            }
            if (buttons & 4) {
                menu->movement = 2;
                sndPlaySequence(0, 1, 0);
                break;
            }
        }
        buttons = padButtonRepeatStates[lbl_8034757C].pressedButtons;
        if (buttons & 0x100) {
            entry = &menu->entries[menu->selectedIndex];
            if (entry->enabled != 0) {
                sndPlaySequence(0, 1, 2);
                task->unk19[0] = 4;
                bSelectMenuAction(task, lbl_80347330, entry->actionId, 8);
                lbl_80309174[lbl_80347330].actionKind = 8;
            } else {
                sndPlaySequence(0, 1, 3);
            }
        } else if (buttons & 0x200) {
            lbl_80347318->unk19[0] = 2;
            menu->movement = 4;
            task->unk19[0] = 7;
            menu->flags &= ~1;
            sndPlaySequence(0, 1, 7);
        } else if (buttons & 0x400) {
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
        lbl_80347300 = 0;
        bHudCloseSelectionList(task->unk24);
        lbl_80346C10 = 0;
        break;
    case 3:
    case 4:
    case 5:
        break;
    }
}
