#include "game/status_menu/status_menu_selection.h"
#include "game/system/game_state.h"

extern statusMenuSelectionContextView lbl_80306F88;
extern StatusMenuState lbl_80307638[];
extern statusMenuActionStatsView lbl_8030B4D4[];
extern statusMenuSpellEffectView lbl_802C4BF0[];
extern StatusMenuItemIconView lbl_802C7C34[], lbl_802D8A2C[];
extern s32 lbl_802F7208[];
extern s32 (*lbl_802E97C0[])(void);
extern UnkTask *lbl_8034710C;
extern statusMenuSpriteArchiveView *lbl_803470F0;
extern s32 lbl_80347110, lbl_80347124, lbl_80347154;

/* [V] Eight zero-initialized bytes at 803470C8; only word zero is used here. */
s32 statusMenuExtrasInputBlocked[2];

extern void statusMenuPlaySound(s32);
extern s32 shipGetCurrentMaxHp(void), statusMenuIsExtrasMenuEnabled(void), statusMenuCountViewedWantedPosters(void);
extern s32 inputGetButtonPressWithRepeat(s32, s32);
extern void animationFinishImmediately(StatusMenuAnimation *);
extern void animSetStateAndDelay(StatusMenuAnimation *, u16, u16);
extern void menuAnimSetMoveTarget(StatusMenuAnimation *, u16, s16, f32, f32);
extern void menuAnimSetCollapsed(StatusMenuAnimation *), menuAnimSetExpanded(StatusMenuAnimation *);
extern StatusMenuSpriteView *spriteImageArchiveGetImage(statusMenuSpriteArchiveView *, s32);
extern void mapEnqueueDrawRequest(StatusMenuSpriteView *, s32, f32, f32, f32);
extern s32 applySpellOrItem(s32, s32, s32, s32, s32);
extern s32 itemGetCategory(s16);

typedef StatusMenuState Menu;
typedef StatusMenuListQuery Result;
typedef StatusMenuAnimation Animation;
typedef StatusMenuWidget Widget;

static inline Menu *current_menu(void) {
    return ((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0;
}
static inline Widget *widget(s32 index) {
    return (Widget *)lbl_80306F88.widgetTasks[index]->unk24;
}
static inline Animation *animation(s32 index) { return &widget(index)->unk8; }

/* [V] Repeated classifier at 801814B0/80181B20 and the layout routines. */
static inline s32 target_kind(Result *result) {
    s32 effect, special;
    if (lbl_80307638[3].unk4 == 1) return 0;
    if (lbl_80307638[7].unk14 != 0) return 2;
    statusMenuQueryListPage(result, gameState.party[lbl_80307638[7].unk4],
        lbl_80307638[7].unk14, lbl_80307638[7].unk44, 0);
    effect = lbl_802C7C34[result->unk10[lbl_80307638[7].unk4].unk6 - 0xF0].unk12;
    switch (effect) {
    case 0x35: case 0x4B: case 0x4C: special = 1; break;
    default: special = 0; break;
    }
    return special ? 3 : 1;
}
static inline void select_menu(s32 index, s32 state) {
    lbl_80347110 = index;
    lbl_80306F88.menuStates[index] = state;
    statusMenuSetCurrentMenu(index);
}
static inline s32 transition_ready(void) {
    if (statusMenuHasActiveWidgetAnimation() == 0) return 1;
    if (inputGetButtonPressWithRepeat(lbl_80347154, 2) || inputGetButtonPressWithRepeat(lbl_80347154, 1)) {
        statusMenuFinishWidgetAnimations(); return 1;
    }
    return 0;
}
/* [V] slw uses six count bits; bit 5 clears the result, including counts
 * 32..63 and 96..127, while 64..95 repeat the low word. */
static inline u32 member_mask(s32 count) {
    u32 mask = 0;
    s32 entryIndex;
    for (entryIndex = 0; entryIndex < count; ++entryIndex) if (!(entryIndex & 32)) mask |= 1U << (entryIndex & 31);
    return mask;
}
static inline s32 action_menu_index(void) {
    switch (lbl_80307638[3].unk4) {
    case 0: return 7; case 1: return 5; case 2: return 10; case 3: return 8;
    default: return 7;
    }
}

/* NON_MATCHING: statusMenuUpdateTargetSelection - pass 1: shared classifier and transitions change switch layout, inlining and registers. */
s32 statusMenuUpdateTargetSelection(void) {
    Result listQuery, layoutQuery;
    Menu *menu = current_menu();
    s32 sourceMenuIndex = action_menu_index(), rowIndex, inputResult;
    Animation *rowAnimation;
    if (lbl_80307638[3].unk4 == 1) {
        statusMenuQueryListPage(&listQuery, gameState.party[lbl_80307638[1].unk4], menu->unk14, menu->unk44, 1);
        if (menu->unk4 == 4) statusMenuSetHelpText(lbl_802F7208[listQuery.unk10[lbl_80307638[sourceMenuIndex].unk4].unk6]);
        else statusMenuSetHelpText(listQuery.unk10[lbl_80307638[sourceMenuIndex].unk4].unk10);
    }
    switch (lbl_80306F88.menuStates[6]) {
    case 0:
        statusMenuInitTargetSelection();
        for (rowIndex = 0; rowIndex < lbl_80306F88.partyCount; ++rowIndex) widget(rowIndex)->unk0 = 1;
        if (statusMenuCanShowShipPanels()) widget(4)->unk0 = 1;
        if (target_kind(&layoutQuery) == 3) { widget(149)->unk0 = 1; widget(150)->unk0 = 1; }
        statusMenuResetTargetSelectionPositions(); statusMenuAnimateTargetSelectionEntry(); lbl_80306F88.menuStates[6] = 2;
        break;
    case 2:
        if (transition_ready()) lbl_80306F88.menuStates[6] = 3;
        break;
    case 3:
        inputResult = statusMenuHandleTargetSelectionInput();
        if (inputResult == -1) lbl_80306F88.menuStates[6] = 24;
        else if (inputResult == 1) lbl_80306F88.menuStates[6] = 12;
        break;
    case 12: statusMenuAnimateTargetSelectionExit(); lbl_80306F88.menuStates[6] = 18; break;
    case 18: statusMenuHasActiveWidgetAnimation(); break;
    case 24:
        statusMenuAnimateTargetSelectionExit();
        if (target_kind(&layoutQuery) == 3) {
            for (rowIndex = 0; rowIndex < lbl_80306F88.partyCount; ++rowIndex) {
                rowAnimation = animation(rowIndex);
                menuAnimSetMoveTarget(rowAnimation, 6, 4, -348.0f, (f32)(61 + rowIndex * 64)); animSetStateAndDelay(rowAnimation, 10, (u16)rowIndex);
            }
        }
        lbl_80306F88.menuStates[6] = 19;
        break;
    case 19:
        if (transition_ready()) {
            /* [V] The switch default retains the sourceMenuIndex selected at entry. */
            switch (lbl_80307638[3].unk4) {
            case 0: sourceMenuIndex = 7; break; case 1: sourceMenuIndex = 5; break;
            case 2: sourceMenuIndex = 10; break; case 3: sourceMenuIndex = 8; break;
            }
            select_menu(sourceMenuIndex, 1);
        }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuHandleTargetSelectionInput - pass 1: typed result rows and shared classifier alter stack and branch scheduling. */
s32 statusMenuHandleTargetSelectionInput(void) {
    Result listQuery, layoutQuery;
    Menu *target = current_menu(), *menu;
    s16 previousActionId;
    s32 type, categoryWidgetIndex, category, page, characterId;
    menu = statusMenuQueryCurrentActionList(&listQuery);
    if ((s8)listQuery.unk10[menu->unk4].unk0 == 0) { statusMenuPlaySound(3); return -1; }
    menu = statusMenuQueryCurrentActionList(&listQuery); type = listQuery.unk10[menu->unk4].unk4;
    switch (type) {
    case 1:
        if (inputGetButtonPressWithRepeat(lbl_80347154, 5)) {
            target->unk8 = target->unk4;
            target->unk4 = menuFindNextEnabledItem(target->unkC, 1, target->unk4, 0, 7);
        } else if (inputGetButtonPressWithRepeat(lbl_80347154, 4)) {
            target->unk8 = target->unk4;
            target->unk4 = menuFindNextEnabledItem(target->unkC, -1, target->unk4, 0, 7);
        } else {
            if (inputGetButtonPressWithRepeat(lbl_80347154, 2)) goto apply;
            if (inputGetButtonPressWithRepeat(lbl_80347154, 1)) { statusMenuPlaySound(5); return -1; }
            return 0;
        }
        animSetStateAndDelay(animation(target->unk4), 21, 0); statusMenuPlaySound(4);
        animSetStateAndDelay(animation(target->unk8), 20, 0); statusMenuPlaySound(4); return 0;
    case 2: case 0xF0: case 0:
        if (inputGetButtonPressWithRepeat(lbl_80347154, 2)) goto apply;
        if (inputGetButtonPressWithRepeat(lbl_80347154, 1)) return -1;
        return 0;
    default: return 0;
    }
apply:
    menu = statusMenuQueryCurrentActionList(&listQuery); previousActionId = listQuery.unk10[menu->unk4].unk6;
    switch (target_kind(&layoutQuery)) { case 0: case 1: case 2: case 3: statusMenuApplySelectedAction(); break; }
    menu = statusMenuQueryCurrentActionList(&listQuery);
    if (previousActionId != listQuery.unk10[menu->unk4].unk6) {
        category = (s8)menu->unk14; page = (s8)menu->unk44;
        statusMenuResetInventoryCategorySelection(); menu = statusMenuQueryCurrentActionList(&listQuery);
        characterId = gameState.party[lbl_80307638[1].unk4];
        statusMenuQueryListPage(&listQuery, characterId, category, page, 0);
        if (listQuery.unk4 != -1) {
            menu->unk14 = category;
            if (listQuery.unk9 > page) {
                menu->unk44 = page;
                if (statusMenuCountListPageEntries(characterId, (s8)menu->unk14, 0, (s8)menu->unk44) <= menu->unk4)
                    menu->unk4 = (s32)((u32)menu->unk4 - 1U);
            }
        }
        for (categoryWidgetIndex = 0; categoryWidgetIndex < 6; ++categoryWidgetIndex) widget(52 + categoryWidgetIndex)->unk74.unk0 = -4000.0f;
        widget(menu->unk14 + 52)->unk74.unk0 += 150.0f;
        widget(menu->unk14 + 52)->unk74.unk0 += 150.0f;
        return -1;
    }
    return 0;
}

/* NON_MATCHING: statusMenuResetInventoryCategorySelection - pass 1: typed widget loop replaces repeated address loads; call and store order retained. */
void statusMenuResetInventoryCategorySelection(void) {
    Result listQuery;
    Menu *menu = &lbl_80307638[7];
    s32 characterId, categoryIndex; u32 mask = 0;
    characterId = gameState.party[lbl_80307638[1].unk4];
    menu->unk14 = 0; menu->unk1C = 0; menu->unk44 = 0;
    statusMenuQueryListPage(&listQuery, characterId, 0, 0, 0);
    for (categoryIndex = 0; categoryIndex < 6; ++categoryIndex) widget(52 + categoryIndex)->unk74.unk0 = -4000.0f;
    for (categoryIndex = 0; categoryIndex < 6; ++categoryIndex) {
        statusMenuQueryListPage(&listQuery, characterId, categoryIndex, 0, 0);
        if (listQuery.unk4 != -1) { menu->unk14 = categoryIndex; menu->unk44 = 0; break; }
    }
    widget(menu->unk14 + 52)->unk74.unk0 += 150.0f;
    widget(menu->unk14 + 52)->unk74.unk0 += 150.0f;
    menu->unk4C = listQuery.unkA;
    for (categoryIndex = 0; categoryIndex < 6; ++categoryIndex) {
        statusMenuQueryListPage(&listQuery, characterId, categoryIndex, 0, 0);
        if (listQuery.unk4 != -1) mask |= 1U << categoryIndex;
    }
    menu->unk1C = mask; menu->unk6C = 0;
    statusMenuSetControlFlags(menu, 0, 1, 0, 0, 0); statusMenuSetHelpText(0);
}

/* NON_MATCHING: statusMenuResetTargetSelectionPositions - Classifier branches and layout loops still differ in registers and literal placement. */
void statusMenuResetTargetSelectionPositions(void) {
    Result listQuery;
    s32 kind = target_kind(&listQuery), rowIndex, rowY; Animation *rowAnimation; f32 rowYFloat;
    switch (kind) {
    case 0:
        for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
            rowAnimation = animation(rowIndex); rowYFloat = (f32)rowY; menuAnimSetCollapsed(rowAnimation);
            statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, rowYFloat); statusMenuSetWidgetPosition(rowAnimation, -348.0f, rowYFloat);
        }
        if (statusMenuCanShowShipPanels()) {
            rowAnimation = animation(4); menuAnimSetCollapsed(rowAnimation);
            statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, 317.0f); statusMenuSetWidgetPosition(rowAnimation, -348.0f, 317.0f);
        }
        break;
    case 1:
        for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
            rowAnimation = animation(rowIndex); rowYFloat = (f32)rowY; menuAnimSetCollapsed(rowAnimation);
            statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, rowYFloat); statusMenuSetWidgetPosition(rowAnimation, -348.0f, rowYFloat);
        }
        break;
    case 2:
        if (statusMenuCanShowShipPanels()) {
            rowAnimation = animation(4); menuAnimSetCollapsed(rowAnimation);
            statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, 317.0f); statusMenuSetWidgetPosition(rowAnimation, -348.0f, 317.0f);
        }
        break;
    case 3:
        rowAnimation = animation(149); menuAnimSetCollapsed(rowAnimation);
        statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, 61.0f); statusMenuSetWidgetPosition(rowAnimation, -348.0f, 61.0f);
        rowAnimation = animation(150); menuAnimSetCollapsed(rowAnimation);
        statusMenuSetWidgetTargetPosition(rowAnimation, 668.0f, 61.0f); statusMenuSetWidgetPosition(rowAnimation, 668.0f, 61.0f);
        break;
    }
}

/* NON_MATCHING: statusMenuAnimateTargetSelectionExit - Classifier branches and layout loops still differ in registers and literal placement. */
void statusMenuAnimateTargetSelectionExit(void) {
    Result listQuery;
    s32 kind = target_kind(&listQuery), rowIndex, rowY; Animation *rowAnimation;
    switch (kind) {
    case 0:
        for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
            rowAnimation = animation(rowIndex); menuAnimSetMoveTarget(rowAnimation, 6, -1, -348.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, 0);
        }
        if (statusMenuCanShowShipPanels()) { rowAnimation = animation(4); menuAnimSetMoveTarget(rowAnimation, 6, -1, -348.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 0); }
        break;
    case 1:
        for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
            rowAnimation = animation(rowIndex); menuAnimSetMoveTarget(rowAnimation, 6, -1, -348.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, 0);
        }
        break;
    case 2:
        if (statusMenuCanShowShipPanels()) { rowAnimation = animation(4); menuAnimSetMoveTarget(rowAnimation, 6, -1, -348.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 0); }
        break;
    case 3:
        rowAnimation = animation(149); menuAnimSetMoveTarget(rowAnimation, 6, -1, -348.0f, 61.0f); animSetStateAndDelay(rowAnimation, 15, 0);
        rowAnimation = animation(150); menuAnimSetMoveTarget(rowAnimation, 6, 5, 668.0f, 61.0f); animSetStateAndDelay(rowAnimation, 15, 0);
        break;
    }
    statusMenuPlaySound(5);
}

/* NON_MATCHING: statusMenuAnimateTargetSelectionEntry - Classifier branches and party layout still differ in registers and stack layout. */
void statusMenuAnimateTargetSelectionEntry(void) {
    Result layoutQuery, listQuery;
    Menu *target = current_menu(), *menu;
    s32 kind = target_kind(&layoutQuery), rowIndex, type, rowY; Animation *rowAnimation;
    switch (kind) {
    case 0:
        for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
            rowAnimation = animation(rowIndex); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, (f32)rowY);
            menu = statusMenuQueryCurrentActionList(&listQuery); type = listQuery.unk10[menu->unk4].unk4;
            switch (type) {
            case 1:
                if (target->unk4 == rowIndex) animSetStateAndDelay(rowAnimation, 10, (u16)rowIndex);
                else animSetStateAndDelay(rowAnimation, 15, (u16)(rowIndex + 1));
                break;
            case 2: animSetStateAndDelay(rowAnimation, 10, (u16)rowIndex); break;
            }
        }
        if (statusMenuCanShowShipPanels()) {
            rowAnimation = animation(4); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 317.0f);
            menu = statusMenuQueryCurrentActionList(&listQuery);
            switch (listQuery.unk10[menu->unk4].unk4) {
            case 1:
                if (target->unk4 == 4) animSetStateAndDelay(rowAnimation, 10, 4); else animSetStateAndDelay(rowAnimation, 15, 5);
                break;
            case 2: break;
            }
        }
        break;
    case 1:
        for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
            rowAnimation = animation(rowIndex); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, (f32)rowY);
            menu = statusMenuQueryCurrentActionList(&listQuery); type = listQuery.unk10[menu->unk4].unk4;
            switch (type) {
            case 1:
                if (target->unk4 == rowIndex) animSetStateAndDelay(rowAnimation, 10, (u16)rowIndex);
                else animSetStateAndDelay(rowAnimation, 15, (u16)(rowIndex + 1));
                break;
            case 2: animSetStateAndDelay(rowAnimation, 10, (u16)rowIndex); break;
            }
        }
        break;
    case 2:
        if (statusMenuCanShowShipPanels()) { rowAnimation = animation(4); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 317.0f); animSetStateAndDelay(rowAnimation, 10, 4); }
        break;
    case 3:
        rowAnimation = animation(149); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 61.0f); animSetStateAndDelay(rowAnimation, 10, 0);
        rowAnimation = animation(150); menuAnimSetMoveTarget(rowAnimation, 6, 4, 328.0f, 61.0f); animSetStateAndDelay(rowAnimation, 10, 0);
        break;
    }
}

/* NON_MATCHING: statusMenuInitTargetSelection - pass 1: portable slw mask and typed classifier change unrolling and registers. */
void statusMenuInitTargetSelection(void) {
    Result listQuery, layoutQuery;
    Menu *source = statusMenuQueryCurrentActionList(&listQuery), *target = current_menu(); u32 mask;
    switch (target_kind(&layoutQuery)) {
    case 0:
        mask = member_mask(lbl_80306F88.partyCount); if (statusMenuCanShowShipPanels()) mask |= 16;
        target->unkC = mask; target->unk4 = 0;
        statusMenuQueryListPage(&listQuery, gameState.party[lbl_80307638[1].unk4], target->unk14, target->unk44, 1);
        if (target->unk4 == 4) statusMenuSetHelpText(lbl_802F7208[listQuery.unk10[source->unk4].unk6]);
        else statusMenuSetHelpText(listQuery.unk10[source->unk4].unk10);
        break;
    case 1: target->unkC = member_mask(lbl_80306F88.partyCount); target->unk4 = 0; break;
    case 2: target->unkC = 16; target->unk4 = 4; break;
    case 3: target->unkC = 1; target->unk4 = 0; break;
    }
    statusMenuSetControlFlags(target, 1, 0, 0, 0, 0);
}

static inline s32 targetNeedsMpRecovery(s32 targetSlot) {
    statusMenuActionCharacterView *character = (statusMenuActionCharacterView *)(&gameState.characters[lbl_80306F88.party[(s8)targetSlot]]);
    return character->currentMp < character->maxMp;
}
static inline s16 selected_effect(Result *listQuery) {
    Menu *sourceMenu = statusMenuQueryCurrentActionList(listQuery);
    statusMenuQueryCurrentActionList(listQuery);
    return listQuery->unk10[sourceMenu->unk4].unk8;
}
static inline s16 selected_type(Result *listQuery) {
    Menu *m = statusMenuQueryCurrentActionList(listQuery);
    return listQuery->unk10[m->unk4].unk4;
}

/* NON_MATCHING: statusMenuApplySelectedAction - pass 1: typed effect dispatch and party loops replace deeply nested compiler control flow. */
void statusMenuApplySelectedAction(void) {
    Result listQuery;
    Menu *target = current_menu(), *menu;
    s32 actionKind, canApply = 0, canApplyAgain = 0, partySlot, effectId, targetType, characterId;
    s16 actionId, previousCompanionWeaponId, currentCompanionWeaponId;
    /* [V] statusMenuResetMenus initializes the source selection to zero before
     * dispatch (80192038); statusMenuGetCharacterActionMask supplies mask 0xD/0xF and
     * statusMenuHandleCharacterActionInput moves only among those four low bits. Thus every caller
     * has mode 0..3; there is no saved-register default to invent. */
    switch (lbl_80307638[3].unk4) {
    case 0: actionKind = lbl_80307638[7].unk14 == 4 ? 5 : 1; break;
    case 1: actionKind = 0; break;
    case 2: actionKind = 4; break;
    case 3: actionKind = 3; break;
    }
    menu = statusMenuQueryCurrentActionList(&listQuery);
    if ((s8)listQuery.unk10[menu->unk4].unk0 == 1) {
        targetType = selected_type(&listQuery);
        switch (targetType) {
        case 1:
            effectId = selected_effect(&listQuery);
            if (effectId == 31 || effectId == 32) canApply = statusMenuTargetNeedsHpRecovery((s8)target->unk4);
            else if (effectId == 48 || effectId == 49) canApply = targetNeedsMpRecovery(target->unk4);
            else if (effectId == 50 || effectId == 51) {
                canApply = statusMenuTargetNeedsHpRecovery((s8)target->unk4);
                if (canApply != 1) canApply = targetNeedsMpRecovery(target->unk4);
            } else if (effectId >= 54 && effectId < 61) {
                effectId = selected_effect(&listQuery);
                canApply = statusMenuIsTargetStatBelowCap(effectId, target->unk4);
            }
            break;
        case 2:
            effectId = selected_effect(&listQuery);
            if (effectId == 31 || effectId == 32) {
                for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
                    canApply = statusMenuTargetNeedsHpRecovery((s8)partySlot); if (canApply == 1) break;
                }
            } else if (effectId == 48 || effectId == 49) {
                for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
                    canApply = targetNeedsMpRecovery(partySlot); if (canApply == 1) break;
                }
            } else if (effectId == 50 || effectId == 51) {
                for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
                    canApply = targetNeedsMpRecovery(partySlot); if (canApply == 1) break;
                    canApply = statusMenuTargetNeedsHpRecovery((s8)partySlot); if (canApply == 1) break;
                }
            }
            break;
        case 0xF0:
            effectId = selected_effect(&listQuery);
            if (effectId == 100 || effectId == 101) canApply = statusMenuTargetNeedsHpRecovery((s8)target->unk4);
            else if (effectId == 115) canApply = 1;
            break;
        case 0: canApply = 1; break;
        }
        menu = statusMenuQueryCurrentActionList(&listQuery);
        actionId = listQuery.unk10[menu->unk4].unk6;
    }
    /* actionId is only consumed after canApply was set inside the row==1 path. */
    if (canApply == 0) { statusMenuPlaySound(3); return; }
    characterId = target->unk4 < 4 ? gameState.party[target->unk4] : 6;
    previousCompanionWeaponId = gameState.characters[2].weaponId;
    targetType = selected_type(&listQuery);
    menu = statusMenuQueryCurrentActionList(&listQuery);
    statusMenuQueryCurrentActionList(&listQuery);
    applySpellOrItem(gameState.party[lbl_80307638[1].unk4], characterId,
        actionKind, listQuery.unk10[menu->unk4].unk6, targetType);
    currentCompanionWeaponId = gameState.characters[2].weaponId;
    if (actionKind == 0) effectId = lbl_802C4BF0[actionId].effect;
    else {
        switch (itemGetCategory(actionId)) {
        case 3: effectId = lbl_802C7C34[actionId - 0xF0].unk12; break;
        /* [V] This branch has lbz without extsb at 80183398. */
        case 7: effectId = (u8)lbl_802D8A2C[actionId - 0x1E0].unk12; break;
        default: effectId = -1; break;
        }
    }
    if (effectId == 0 || effectId == 115) canApplyAgain = 1;
    else if (effectId == 31 || effectId == 32) {
        targetType = selected_type(&listQuery);
        if (targetType == 1) canApplyAgain = statusMenuTargetNeedsHpRecovery((s8)target->unk4);
        else if (targetType == 2) {
            for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
                canApplyAgain = statusMenuTargetNeedsHpRecovery((s8)partySlot); if (canApplyAgain == 1) break;
            }
        }
    } else if (effectId == 48 || effectId == 49) {
        targetType = selected_type(&listQuery);
        if (targetType == 1) canApplyAgain = targetNeedsMpRecovery(target->unk4);
        else if (targetType == 2) {
            for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
                canApplyAgain = targetNeedsMpRecovery(partySlot); if (canApplyAgain == 1) break;
            }
        }
    } else if (effectId == 50 || effectId == 51) {
        targetType = selected_type(&listQuery);
        if (targetType == 1) {
            canApplyAgain = statusMenuTargetNeedsHpRecovery((s8)target->unk4);
            if (canApplyAgain != 1) canApplyAgain = targetNeedsMpRecovery(target->unk4);
        } else if (targetType == 2) {
            for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
                canApplyAgain = targetNeedsMpRecovery(partySlot); if (canApplyAgain == 1) break;
                canApplyAgain = statusMenuTargetNeedsHpRecovery((s8)partySlot); if (canApplyAgain == 1) break;
            }
        }
    } else if (effectId == 100 || effectId == 101) {
        if (selected_type(&listQuery) == 0xF0) canApplyAgain = statusMenuTargetNeedsHpRecovery((s8)target->unk4);
    } else if (effectId == 53 || effectId == 75 || effectId == 76) {
        statusMenuPlaySound(previousCompanionWeaponId != currentCompanionWeaponId && currentCompanionWeaponId != 32 ? 16 : 2); return;
    } else { statusMenuPlaySound(2); return; }
    statusMenuPlaySound((s16)(20 + (canApplyAgain == 0)));
}

s32 statusMenuTargetNeedsHpRecovery(s8 targetSlot) {
    statusMenuActionCharacterView *character;
    statusMenuTargetShipView *ship;
    s32 maximum;
    if (targetSlot < 4) {
        character = (statusMenuActionCharacterView *)(&gameState.characters[lbl_80306F88.party[targetSlot]]);
        maximum = character->maxHp;
        return gameState.characters[lbl_80306F88.party[targetSlot]].currentHp < maximum;
    }
    if (statusMenuCanShowShipPanels() == 0) return 0;
    ship = lbl_80306F88.ship;
    maximum = shipGetCurrentMaxHp();
    return ship->currentHp < maximum;
}

s32 statusMenuIsTargetStatBelowCap(s32 effect, s32 targetSlot) {
    s16 value = statusMenuGetCharacterStatForEffect(effect, gameState.party[targetSlot]);
    switch (effect) {
    case 54: case 55: case 56: case 57: case 58: return value < 999;
    case 59: return value < 9999;
    case 60: return value < 99;
    default: return 0;
    }
}

s16 statusMenuGetCharacterStatForEffect(s32 effect, s32 characterId) {
    statusMenuActionCharacterView *character = (statusMenuActionCharacterView *)(&gameState.characters[characterId]);
    statusMenuActionStatsView *stats = &lbl_8030B4D4[characterId];
    s16 value = 0;
    switch (effect) {
    case 54: value = stats->primaryStat0; break;
    case 55: value = stats->primaryStat1; break;
    case 56: value = stats->primaryStat2; break;
    case 57: value = stats->primaryStat3; break;
    case 58: value = stats->primaryStat4; break;
    case 59: value = character->maxHp; break;
    case 60: value = character->maxMp; break;
    }
    return value;
}

s32 statusMenuUpdatePartyOverview(void) {
    s32 inputResult;
    switch (lbl_80306F88.menuStates[1]) {
    case 0:
        statusMenuShowPartyOverviewWidgets(); statusMenuResetPartyOverviewPositions(); statusMenuAnimatePartyOverviewEntry(); statusMenuInitPartyOverviewSelection(); statusMenuRefreshOverviewCharacterIcons();
        lbl_80306F88.menuStates[1] = 2; break;
    case 2:
        if (statusMenuHasActiveWidgetAnimation() == 0) lbl_80306F88.menuStates[1] = 3;
        else if (inputGetButtonPressWithRepeat(lbl_80347154, 2) || inputGetButtonPressWithRepeat(lbl_80347154, 1)) {
            statusMenuFinishWidgetAnimations(); lbl_80306F88.menuStates[1] = 3;
        }
        break;
    case 3:
        inputResult = statusMenuHandlePartyOverviewInput(); statusMenuDrawOverviewPageArrows();
        switch (inputResult) {
        case 0: break;
        case -1: lbl_80306F88.menuStates[1] = 24; break;
        case 1: lbl_80306F88.menuStates[1] = 12; break;
        }
        break;
    case 12: statusMenuAnimatePartyOverviewConfirm(); lbl_80306F88.menuStates[1] = 18; break;
    case 18:
        if (statusMenuHasActiveWidgetAnimation() == 0) {
            switch (current_menu()->unk4) {
            case 4:
                lbl_80306F88.menuStates[11] = 0; lbl_80347110 = 11; statusMenuSetCurrentMenu(11);
                break;
            case 5:
                lbl_80306F88.menuStates[2] = 0; lbl_80347110 = 2; statusMenuSetCurrentMenu(2);
                break;
            default:
                lbl_80306F88.menuStates[3] = 0; lbl_80347110 = 3; statusMenuSetCurrentMenu(3);
                break;
            }
        } else if (inputGetButtonPressWithRepeat(lbl_80347154, 2) || inputGetButtonPressWithRepeat(lbl_80347154, 1)) {
            statusMenuFinishWidgetAnimations();
            switch (current_menu()->unk4) {
            case 4:
                lbl_80306F88.menuStates[11] = 0; lbl_80347110 = 11; statusMenuSetCurrentMenu(11);
                break;
            case 5:
                lbl_80306F88.menuStates[2] = 0; lbl_80347110 = 2; statusMenuSetCurrentMenu(2);
                break;
            default:
                lbl_80306F88.menuStates[3] = 0; lbl_80347110 = 3; statusMenuSetCurrentMenu(3);
                break;
            }
        }
        break;
    case 24: statusMenuAnimatePartyOverviewCancel(); lbl_80306F88.menuStates[1] = 19; break;
    case 19:
        if (statusMenuHasActiveWidgetAnimation() == 0) select_menu(0, 0);
        else if (inputGetButtonPressWithRepeat(lbl_80347154, 2) || inputGetButtonPressWithRepeat(lbl_80347154, 1)) {
            statusMenuFinishWidgetAnimations(); select_menu(0, 0);
        }
        break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuDrawOverviewPageArrows - Sprite layout still differs in register allocation and literal placement. */
void statusMenuDrawOverviewPageArrows(void) {
    /* [V] statusMenuResetMenus initializes menu 1's page to zero previousCompanionWeaponId dispatch.
     * statusMenuHandlePartyOverviewInput is its page writer and wraps it in 0..4 previousCompanionWeaponId this
     * sole call. The original default's r30 live-in is unreachable. */
    Animation *rowAnimation;
    StatusMenuSpriteView *sprite;
    switch (current_menu()->unk44) {
    case 0: rowAnimation = animation(6); break;
    case 1: rowAnimation = animation(7); break;
    case 2: rowAnimation = animation(8); break;
    case 3: rowAnimation = animation(9); break;
    case 4: rowAnimation = animation(10); break;
    }
    sprite = spriteImageArchiveGetImage(lbl_803470F0, 98);
    sprite->unk14 = 24.0f + rowAnimation->unk24;
    sprite->unk18 = -16.0f + rowAnimation->unk28;
    mapEnqueueDrawRequest(sprite, 0, -5850.0f, 1.0f, lbl_80306F88.unk350);
    sprite = spriteImageArchiveGetImage(lbl_803470F0, 99);
    sprite->unk14 = 272.0f + rowAnimation->unk24;
    sprite->unk18 = -16.0f + rowAnimation->unk28;
    mapEnqueueDrawRequest(sprite, 0, -5850.0f, 1.0f, lbl_80306F88.unk350);
}

/* NON_MATCHING: statusMenuHandlePartyOverviewInput - pass 1: structured navigation and typed animation indexing alter register and loop layout. */
s32 statusMenuHandlePartyOverviewInput(void) {
    Menu *menu = current_menu(); Animation *rowAnimation; s32 rowIndex, detailWidgetIndex, rowY;
    if (inputGetButtonPressWithRepeat(lbl_80347154, 5)) {
        menu->unk8 = menu->unk4; menu->unk4 = menuFindNextEnabledItem(menu->unkC, 1, menu->unk4, 0, 7); goto moved;
    }
    if (inputGetButtonPressWithRepeat(lbl_80347154, 4)) {
        menu->unk8 = menu->unk4; menu->unk4 = menuFindNextEnabledItem(menu->unkC, -1, menu->unk4, 0, 7); goto moved;
    }
    if (inputGetButtonPressWithRepeat(lbl_80347154, 7)) {
        menu->unk48 = menu->unk44; menu->unk44 = (s32)((u32)menu->unk44 + 1U);
        if (menu->unk44 >= 5) menu->unk44 = 0;
        menu->unk18 = menu->unk14; menu->unk14 = (s32)((u32)menu->unk14 + 1U);
        if (menu->unk14 >= 2) menu->unk14 = 0;
    } else if (inputGetButtonPressWithRepeat(lbl_80347154, 6)) {
        menu->unk48 = menu->unk44; menu->unk44 = (s32)((u32)menu->unk44 - 1U);
        if (menu->unk44 < 0) menu->unk44 = 4;
        menu->unk18 = menu->unk14; menu->unk14 = (s32)((u32)menu->unk14 - 1U);
        if (menu->unk14 < 0) menu->unk14 = 1;
    } else {
        if (inputGetButtonPressWithRepeat(lbl_80347154, 2)) { statusMenuPlaySound(2); return 1; }
        if (inputGetButtonPressWithRepeat(lbl_80347154, 1)) return -1;
        if (inputGetButtonPressWithRepeat(lbl_80347154, 17) || inputGetButtonPressWithRepeat(lbl_80347154, 16)) {
            menu->unk8 = menu->unk4; menu->unk4 = 5; statusMenuPlaySound(2); return 1;
        }
        return 0;
    }
    for (rowIndex = 0, detailWidgetIndex = 6, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, detailWidgetIndex += 5, rowY += 64) {
        rowAnimation = animation(menu->unk48 + detailWidgetIndex); animationFinishImmediately(rowAnimation);
        menuAnimSetMoveTarget(rowAnimation, 6, rowIndex == 0 ? 4 : -1, 668.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 10, 0);
        rowAnimation = animation(menu->unk44 + detailWidgetIndex); animationFinishImmediately(rowAnimation);
        menuAnimSetMoveTarget(rowAnimation, 6, -1, 328.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 5, 0);
    }
    if (statusMenuCanShowShipPanels()) {
        rowAnimation = animation(menu->unk18 + 108); animationFinishImmediately(rowAnimation);
        menuAnimSetMoveTarget(rowAnimation, 6, -1, 668.0f, 317.0f); animSetStateAndDelay(rowAnimation, 10, 0);
        rowAnimation = animation(menu->unk14 + 108); animationFinishImmediately(rowAnimation);
        menuAnimSetMoveTarget(rowAnimation, 6, -1, 328.0f, 317.0f); animSetStateAndDelay(rowAnimation, 5, 0);
    }
    return 0;
moved:
    animSetStateAndDelay(animation(menu->unk4), 21, 0); statusMenuPlaySound(4);
    animSetStateAndDelay(animation(menu->unk8), 20, 0); return 0;
}

/* NON_MATCHING: statusMenuInitPartyOverviewSelection - pass 1: portable slw mask changes the compiler's original unrolled loop. */
void statusMenuInitPartyOverviewSelection(void) {
    Menu *menu = current_menu();
    menu->unkC = member_mask(lbl_80306F88.partyCount);
    if (statusMenuCanShowShipPanels()) menu->unkC |= 16;
    if (statusMenuIsExtrasMenuEnabled() == 1) menu->unkC |= 32;
    menu->unk4C = 31; menu->unk1C = 31;
    statusMenuSetControlFlags(menu, 1, 0, 0, 0, 1);
}

/* NON_MATCHING: statusMenuAnimatePartyOverviewCancel - pass 1: typed animation loops alter induction-variable and literal-pool allocation. */
void statusMenuAnimatePartyOverviewCancel(void) {
    Menu *menu = current_menu(); Animation *rowAnimation; s32 rowIndex, detailWidgetIndex, rowY;
    for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
        rowAnimation = animation(rowIndex); menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
    }
    if (statusMenuCanShowShipPanels()) {
        rowAnimation = animation(4); menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 4);
        rowAnimation = animation(menu->unk14 + 108); menuAnimSetMoveTarget(rowAnimation, 6, 4, 668.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 4);
    }
    for (rowIndex = 0, detailWidgetIndex = 6, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, detailWidgetIndex += 5, rowY += 64) {
        rowAnimation = animation(menu->unk44 + detailWidgetIndex); menuAnimSetMoveTarget(rowAnimation, 6, -1, 668.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
    }
    if (statusMenuIsExtrasMenuEnabled() == 1) {
        rowAnimation = animation(5); menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, 381.0f); animSetStateAndDelay(rowAnimation, 15, 6);
    }
}

/* NON_MATCHING: statusMenuAnimatePartyOverviewConfirm - pass 1: typed selected-row branches and animation indexing change scratch registers. */
void statusMenuAnimatePartyOverviewConfirm(void) {
    Menu *menu = current_menu(); Animation *rowAnimation; s32 rowIndex, detailWidgetIndex, rowY;
    for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
        rowAnimation = animation(rowIndex);
        if (rowIndex == menu->unk4) {
            menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 61.0f); animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
        } else {
            menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
        }
    }
    if (statusMenuCanShowShipPanels()) {
        rowAnimation = animation(4);
        if (menu->unk4 == 4) {
            menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 61.0f); animSetStateAndDelay(rowAnimation, 15, 4);
        } else {
            menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 4);
        }
        rowAnimation = animation(menu->unk14 + 108); menuAnimSetMoveTarget(rowAnimation, 6, 5, 668.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 4);
    }
    for (rowIndex = 0, detailWidgetIndex = 6, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, detailWidgetIndex += 5, rowY += 64) {
        rowAnimation = animation(menu->unk44 + detailWidgetIndex); menuAnimSetMoveTarget(rowAnimation, 6, -1, 668.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
    }
    if (statusMenuIsExtrasMenuEnabled() == 1) {
        rowAnimation = animation(5); menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, 381.0f); animSetStateAndDelay(rowAnimation, 15, 6);
    }
}

/* NON_MATCHING: statusMenuAnimatePartyOverviewEntry - pass 1: typed animation array changes induction variables and literal placement. */
void statusMenuAnimatePartyOverviewEntry(void) {
    Menu *menu = current_menu(); Animation *rowAnimation; s32 rowIndex, detailWidgetIndex, rowY;
    for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
        rowAnimation = animation(rowIndex); menuAnimSetMoveTarget(rowAnimation, 6, -1, -8.0f, (f32)rowY);
        if (menu->unk4 == rowIndex) animSetStateAndDelay(rowAnimation, 10, (u16)rowIndex); else animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
    }
    if (statusMenuCanShowShipPanels()) {
        rowAnimation = animation(4); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 317.0f);
        if (menu->unk4 == 4) animSetStateAndDelay(rowAnimation, 10, 4); else animSetStateAndDelay(rowAnimation, 15, 4);
        rowAnimation = animation(menu->unk14 + 108); menuAnimSetMoveTarget(rowAnimation, 6, -1, 328.0f, 317.0f); animSetStateAndDelay(rowAnimation, 15, 4);
    }
    for (rowIndex = 0, detailWidgetIndex = 6, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, detailWidgetIndex += 5, rowY += 64) {
        rowAnimation = animation(menu->unk44 + detailWidgetIndex); menuAnimSetMoveTarget(rowAnimation, 6, 4, 328.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, (u16)rowIndex);
    }
    if (statusMenuIsExtrasMenuEnabled() == 1) {
        rowAnimation = animation(5); menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 381.0f);
        if (menu->unk4 == 5) animSetStateAndDelay(rowAnimation, 10, 5); else animSetStateAndDelay(rowAnimation, 15, 5);
    }
}

/* NON_MATCHING: statusMenuResetPartyOverviewPositions - pass 1: typed nested animation loops change stack and induction registers. */
void statusMenuResetPartyOverviewPositions(void) {
    Animation *rowAnimation; s32 rowIndex, detailPage, detailWidgetIndex, rowY; f32 rowYFloat;
    for (rowIndex = 0, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, rowY += 64) {
        rowAnimation = animation(rowIndex); rowYFloat = (f32)rowY; menuAnimSetCollapsed(rowAnimation);
        statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, rowYFloat); statusMenuSetWidgetPosition(rowAnimation, -348.0f, rowYFloat);
    }
    if (statusMenuCanShowShipPanels()) {
        rowAnimation = animation(4); menuAnimSetCollapsed(rowAnimation); statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, 317.0f); statusMenuSetWidgetPosition(rowAnimation, -348.0f, 317.0f);
        rowAnimation = animation(108); menuAnimSetExpanded(rowAnimation); statusMenuSetWidgetTargetPosition(rowAnimation, 668.0f, 317.0f); statusMenuSetWidgetPosition(rowAnimation, 668.0f, 317.0f);
        rowAnimation = animation(109); menuAnimSetExpanded(rowAnimation); statusMenuSetWidgetTargetPosition(rowAnimation, 668.0f, 317.0f); statusMenuSetWidgetPosition(rowAnimation, 668.0f, 317.0f);
    }
    for (rowIndex = 0, detailWidgetIndex = 6, rowY = 61; rowIndex < lbl_80306F88.partyCount; ++rowIndex, detailWidgetIndex += 5, rowY += 64) {
        for (detailPage = 0; detailPage < 5; ++detailPage) {
            rowAnimation = animation(detailWidgetIndex + detailPage); rowYFloat = (f32)rowY; menuAnimSetExpanded(rowAnimation);
            statusMenuSetWidgetTargetPosition(rowAnimation, 668.0f, rowYFloat); statusMenuSetWidgetPosition(rowAnimation, 668.0f, rowYFloat);
        }
    }
    if (statusMenuIsExtrasMenuEnabled() == 1) {
        rowAnimation = animation(5); statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, 381.0f); statusMenuSetWidgetPosition(rowAnimation, -348.0f, 381.0f);
    }
}

/* NON_MATCHING: statusMenuShowPartyOverviewWidgets - pass 1: typed widget iteration replaces the original unrolled five-store group. */
void statusMenuShowPartyOverviewWidgets(void) {
    s32 rowIndex, detailWidgetIndex;
    statusMenuFinishAnimationsAndHideWidgets();
    for (rowIndex = 0, detailWidgetIndex = 6; rowIndex < lbl_80306F88.partyCount; ++rowIndex, detailWidgetIndex += 5) {
        widget(rowIndex)->unk0 = 1;
        widget(detailWidgetIndex)->unk0 = 1; widget(detailWidgetIndex + 1)->unk0 = 1;
        widget(detailWidgetIndex + 2)->unk0 = 1; widget(detailWidgetIndex + 3)->unk0 = 1; widget(detailWidgetIndex + 4)->unk0 = 1;
    }
    if (statusMenuCanShowShipPanels()) { widget(4)->unk0 = 1; widget(108)->unk0 = 1; widget(109)->unk0 = 1; }
    if (statusMenuIsExtrasMenuEnabled() == 1) widget(5)->unk0 = 1;
}

/* NON_MATCHING: statusMenuRefreshOverviewCharacterIcons - pass 1: typed resource/widget accesses change the original pointer induction registers. */
void statusMenuRefreshOverviewCharacterIcons(void) {
    s32 partySlot; s8 characterId; UnkTask *task; StatusMenuSpriteView *sprite;
    for (partySlot = 0; partySlot < lbl_80306F88.partyCount; ++partySlot) {
        characterId = gameState.party[partySlot]; task = lbl_80306F88.widgetTasks[8 + partySlot * 5];
        switch (characterId) {
        case 0: sprite = spriteImageArchiveGetImage(lbl_803470F0, 43); break;
        case 1: sprite = spriteImageArchiveGetImage(lbl_803470F0, 44); break;
        case 2: sprite = spriteImageArchiveGetImage(lbl_803470F0, 45); break;
        case 3: sprite = spriteImageArchiveGetImage(lbl_803470F0, 46); break;
        case 4: sprite = spriteImageArchiveGetImage(lbl_803470F0, 47); break;
        case 5: sprite = spriteImageArchiveGetImage(lbl_803470F0, 48); break;
        default: sprite = spriteImageArchiveGetImage(lbl_803470F0, 43); break;
        }
        personTintSprite(characterId, sprite);
        ((Widget *)task->unk24)->unk74.unk20[1] = sprite;
    }
}

/* NON_MATCHING: statusMenuUpdateExtrasSelection - pass 1: external reference jump table is represented by a normal C state switch and typed callbacks. */
s32 statusMenuUpdateExtrasSelection(void) {
    s32 entryIndex, inputResult;
    switch (lbl_80306F88.menuStates[2]) {
    case 0:
        statusMenuFinishAnimationsAndHideWidgets();
        for (entryIndex = 0; entryIndex < 4; ++entryIndex) if (lbl_802E97C0[entryIndex]()) widget(26 + entryIndex)->unk0 = 1;
        widget(27)->unk74.unk0 = -6040.0f; widget(30)->unk0 = 1;
        lbl_80347124 = statusMenuCountViewedWantedPosters();
        statusMenuInitExtrasSelection(); statusMenuResetExtrasPositions(); statusMenuAnimateExtrasEntry(); lbl_80306F88.menuStates[2] = 2;
        break;
    case 2: if (transition_ready()) lbl_80306F88.menuStates[2] = 3; break;
    case 3:
        inputResult = statusMenuHandleExtrasSelectionInput();
        if (inputResult == -1) lbl_80306F88.menuStates[2] = 24;
        else if (inputResult == 1) lbl_80306F88.menuStates[2] = 12;
        break;
    case 12: statusMenuAnimateExtrasConfirm(); lbl_80306F88.menuStates[2] = 18; break;
    case 18: if (transition_ready()) statusMenuOpenSelectedExtrasMenu(); break;
    case 24: statusMenuAnimateExtrasCancel(); lbl_80306F88.menuStates[2] = 19; break;
    case 19: if (transition_ready()) select_menu(1, 0); break;
    }
    return 0;
}

/* NON_MATCHING: statusMenuOpenSelectedExtrasMenu - pass 1: shared typed menu selection changes switch branch scheduling. */
void statusMenuOpenSelectedExtrasMenu(void) {
    switch (current_menu()->unk4) {
    case 0: select_menu(15, 0); break;
    case 1: select_menu(13, 0); break;
    case 2: select_menu(19, 0); break;
    case 3: select_menu(18, 0); break;
    case 4: case 5: select_menu(1, 0); break;
    default: select_menu(3, 0); break;
    }
}

/* NON_MATCHING: statusMenuHandleExtrasSelectionInput - pass 1: typed animation indexing and structured input branches change register allocation. */
s32 statusMenuHandleExtrasSelectionInput(void) {
    Menu *menu = current_menu();
    statusMenuRefreshWantedPosterEntry();
    if (statusMenuExtrasInputBlocked[0] == 1) {
        if (statusMenuHasActiveWidgetAnimation() == 0) statusMenuExtrasInputBlocked[0] = 0;
        return 0;
    }
    if (inputGetButtonPressWithRepeat(lbl_80347154, 5)) {
        menu->unk8 = menu->unk4; menu->unk4 = menuFindNextEnabledItem(menu->unkC, 1, menu->unk4, 0, 7);
    } else if (inputGetButtonPressWithRepeat(lbl_80347154, 4)) {
        menu->unk8 = menu->unk4; menu->unk4 = menuFindNextEnabledItem(menu->unkC, -1, menu->unk4, 0, 7);
    } else {
        if (inputGetButtonPressWithRepeat(lbl_80347154, 2)) { statusMenuPlaySound(2); return 1; }
        if (inputGetButtonPressWithRepeat(lbl_80347154, 1)) return -1;
        if (inputGetButtonPressWithRepeat(lbl_80347154, 17) || inputGetButtonPressWithRepeat(lbl_80347154, 16)) {
            menu->unk8 = menu->unk4; menu->unk4 = 4; statusMenuPlaySound(2); return 1;
        }
        return 0;
    }
    animSetStateAndDelay(animation(menu->unk4 + 26), 21, 0); statusMenuPlaySound(4);
    animSetStateAndDelay(animation(menu->unk8 + 26), 20, 0); return 0;
}

void statusMenuRefreshWantedPosterEntry(void) {
    /* [V] Original .sdata2 words encode -348.0f, 189.0f and -8.0f. */
    extern const f32 lbl_8034B224, lbl_8034B228, lbl_8034B22C;
    Menu *menu = current_menu(); s32 count = statusMenuCountViewedWantedPosters(); Animation *rowAnimation;
    if (count != lbl_80347124) {
        statusMenuExtrasInputBlocked[0] = 1;
        if (lbl_80347124 == 1) {
            widget(28)->unk0 = 1; rowAnimation = animation(28);
            menuAnimSetMoveTarget(rowAnimation, 6, 5, lbl_8034B224, lbl_8034B228); animSetStateAndDelay(rowAnimation, 10, 0);
            menu->unkC &= ~4U;
            if (menu->unk4 == 2) {
                menu->unk4 = 0; animSetStateAndDelay(animation(26), 21, 0); statusMenuPlaySound(4);
            }
        } else {
            widget(28)->unk0 = 1; rowAnimation = animation(28);
            statusMenuSetWidgetTargetPosition(rowAnimation, lbl_8034B224, lbl_8034B228); statusMenuSetWidgetPosition(rowAnimation, lbl_8034B224, lbl_8034B228); menuAnimSetCollapsed(rowAnimation);
            menuAnimSetMoveTarget(rowAnimation, 6, 4, lbl_8034B22C, lbl_8034B228); animSetStateAndDelay(rowAnimation, 15, 0);
            menu->unkC |= 4;
            if (menu->unk4 == 2) animSetStateAndDelay(rowAnimation, 10, 0);
        }
    }
    lbl_80347124 = count;
}

void statusMenuInitExtrasSelection(void) {
    s32 entryIndex, first;
    u32 mask = 0;
    Menu *menu = ((StatusMenuParentWork *)lbl_8034710C->unk24)->unk0;
    first = -1;
    for (entryIndex = 0; entryIndex < 5; ++entryIndex) {
        if (lbl_802E97C0[entryIndex]()) { mask |= 1U << entryIndex; if (first == -1) first = entryIndex; }
    }
    menu->unkC = mask;
    if (lbl_802E97C0[menu->unk4]() == 0) menu->unk4 = first;
    menu->unk4C = 0; statusMenuSetControlFlags(menu, 1, 0, 0, 0, 1); statusMenuExtrasInputBlocked[0] = 0;
}

/* NON_MATCHING: statusMenuAnimateExtrasCancel - pass 2: row temporary improves registers; height/final-animation registers and literal-pool references still differ. */
void statusMenuAnimateExtrasCancel(void) {
    Menu *menu = current_menu(); Animation *row, *rowAnimation; s32 entryIndex, rowY;
    for (entryIndex = 0, rowY = 61; entryIndex < 4; ++entryIndex, rowY += 64) {
        if (lbl_802E97C0[entryIndex]()) {
            rowAnimation = animation(26 + entryIndex); menuAnimSetMoveTarget(row = rowAnimation, 6, 5, -348.0f, (f32)rowY);
            if (menu->unk4 == entryIndex) animSetStateAndDelay(row, 10, (u16)entryIndex);
            else animSetStateAndDelay(row, 15, (u16)(entryIndex + 1));
        }
    }
    rowAnimation = animation(30); menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, 381.0f);
    if (menu->unk4 == 4) animSetStateAndDelay(rowAnimation, 10, 5); else animSetStateAndDelay(rowAnimation, 15, 6);
}

/* NON_MATCHING: statusMenuAnimateExtrasConfirm - pass 1: typed callback dispatch and selected-row layout change scratch registers. */
void statusMenuAnimateExtrasConfirm(void) {
    Menu *menu = current_menu(); Animation *rowAnimation; s32 entryIndex, rowY;
    for (entryIndex = 0, rowY = 61; entryIndex < 4; ++entryIndex, rowY += 64) {
        if (lbl_802E97C0[entryIndex]()) {
            rowAnimation = animation(26 + entryIndex);
            if (entryIndex == menu->unk4) {
                menuAnimSetMoveTarget(rowAnimation, 6, 4, -8.0f, 61.0f); animSetStateAndDelay(rowAnimation, 15, (u16)entryIndex);
            } else {
                menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, (f32)rowY); animSetStateAndDelay(rowAnimation, 15, (u16)(entryIndex + 1));
            }
        }
    }
    rowAnimation = animation(30); menuAnimSetMoveTarget(rowAnimation, 6, 5, -348.0f, 381.0f);
    if (menu->unk4 == 4) animSetStateAndDelay(rowAnimation, 10, 5); else animSetStateAndDelay(rowAnimation, 15, 6);
}

/* NON_MATCHING: statusMenuAnimateExtrasEntry - pass 2: call assignment and verified literals improve the diff; height/final-animation registers and conversion-bias pool still differ. */
void statusMenuAnimateExtrasEntry(void) {
    extern const f32 lbl_8034B22C, lbl_8034B230;
    Menu *menu = current_menu(); Animation *rowAnimation; s32 entryIndex, rowY;
    for (entryIndex = 0, rowY = 61; entryIndex < 4; ++entryIndex, rowY += 64) {
        if (lbl_802E97C0[entryIndex]()) {
            menuAnimSetMoveTarget(rowAnimation = animation(26 + entryIndex), 6, 4, lbl_8034B22C, (f32)rowY);
            if (menu->unk4 == entryIndex) animSetStateAndDelay(rowAnimation, 10, (u16)entryIndex);
            else animSetStateAndDelay(rowAnimation, 15, (u16)(entryIndex + 1));
        }
    }
    rowAnimation = animation(30); menuAnimSetMoveTarget(rowAnimation, 6, 4, lbl_8034B22C, lbl_8034B230);
    if (menu->unk4 == 4) animSetStateAndDelay(rowAnimation, 10, 5); else animSetStateAndDelay(rowAnimation, 15, 6);
}

/* NON_MATCHING: statusMenuResetExtrasPositions - pass 1: typed callback and animation arrays change loop register allocation and literal placement. */
void statusMenuResetExtrasPositions(void) {
    Animation *rowAnimation; s32 entryIndex, rowY; f32 rowYFloat;
    for (entryIndex = 0, rowY = 61; entryIndex < 4; ++entryIndex, rowY += 64) {
        if (lbl_802E97C0[entryIndex]()) {
            rowAnimation = animation(26 + entryIndex); rowYFloat = (f32)rowY; menuAnimSetCollapsed(rowAnimation);
            statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, rowYFloat); statusMenuSetWidgetPosition(rowAnimation, -348.0f, rowYFloat);
        }
    }
    rowAnimation = animation(30); menuAnimSetCollapsed(rowAnimation);
    statusMenuSetWidgetTargetPosition(rowAnimation, -348.0f, 381.0f); statusMenuSetWidgetPosition(rowAnimation, -348.0f, 381.0f);
}
