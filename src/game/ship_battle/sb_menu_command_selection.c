#include "game/ship_battle/sb_menu_command_selection.h"
#include "game/controller.h"
#include "game/ship_battle/sb_scene.h"
#include "game/ship_battle/sb_spirit_gauge.h"
#include "game/ship_battle/sb_menu_backdrop.h"
#include "game/ship_battle/sb_command_ring.h"
#include "game/ship_battle/sb_command_list.h"
#include "game/ship_battle/sb_hud_panels.h"
#include "game/ship_battle/sb_hud_menu.h"
#include "game/ship_battle/sb_command_grid.h"
#include "game/ship_battle/sb_exchange_presentation.h"
#include "game/sound/sound.h"
#include "game/system/task_scheduler.h"

extern const u8 lbl_802B3458[];
extern s32 (*lbl_802E5BC0[8])(MenuState *);
extern s32 (*lbl_802E5BE0[8])(MenuState *);
extern sbMenuGameFlagsView lbl_80310B3C;
extern s32 *lbl_80346F74;
extern u32 *lbl_803472CC;
extern s32 lbl_803472D8, lbl_803473E8, lbl_803473EC;

static inline s32 partyCount(void)
{
    s32 count = 0;
    MenuSnapshot *menuSnapshot = sbMenuGetSnapshot();
    if (menuSnapshot != 0) {
        count = 0;
        if (menuSnapshot->party[0] >= 0) {
            count = 1;
            if (menuSnapshot->party[1] >= 0) {
                count = 2;
                if (menuSnapshot->party[2] >= 0) {
                    count = 3;
                    if (menuSnapshot->party[3] >= 0) count = 4;
                }
            }
        }
    }
    return count;
}

/* [V] The search and its two bounds operations recur at 80141E00,
 * 80141FE4, 80142118, 80142264, 80142464 and 80142608. */
static inline s32 firstChoice(s32 row, s32 commandType, s32 value)
{
    s32 count = partyCount();
    s32 column = 0;
    s32 bounded, selectionResult;
    while (column >= 0 && column < count &&
           menuCanAssignChoiceToColumn(column, row, commandType, value, count) == 0) column++;
    bounded = -1;
    if (column > -1) bounded = column;
    selectionResult = count;
    if (bounded < count) selectionResult = bounded;
    if (selectionResult < 0 || selectionResult >= count) selectionResult = -1;
    return selectionResult;
}

static inline void closeOptionTask(MenuState *menuState)
{
    if (menuState != 0 && menuState->task != 0) {
        if (menuState->task != 0) {
            menuState->task->work = 0;
            menuState->task->images = 0;
            menuState->task->flags |= 0x40;
        }
        menuState->task = 0;
    }
}

static inline BOOL dismissMessage(MenuState *menuState)
{
    s32 dismissed = 0;
    if (lbl_80311A60[0]->unk8 & 0xF00) {
        if (menuState != 0) menuState->bytes[MENU_CHANGED] = 0;
        sbHudMessageSetHidden(1);
        sndPlaySequence(15, 1, 7);
        dismissed = 1;
    }
    return dismissed;
}

/* ORIGINAL_BUG: sbMenuUpdateCommandSelection - states 0 and 1 fill only 2*partyCount entries of the eight-word type/value buffers, then sbHudMenuSetSlotIcons and sbHudMenuSetSlotColorTypes read all eight, including the unwritten stack tails for a short party. */
/* NON_MATCHING: sbMenuUpdateCommandSelection - typed party searches and helper inlining change register allocation, branch scheduling and switch layout; all states and callback contracts reviewed against the original. */
void sbMenuUpdateCommandSelection(void)
{
    s32 initialSlotColorTypes[8];
    u32 initialSlotIcons[8];
    s32 deferredSlotColorTypes[8];
    u32 deferredSlotIcons[8];
    s32 statusIcons[3];
    u8 spellChoices[6];
    MenuState *menuState = &lbl_80306738;
    const u8 *errorMessages = lbl_802B3458;
    MenuSnapshot *menuSnapshot;
    MenuActor *shipStats;
    MenuPartyMember *partyMember;
    MenuAction *weapon;
    MenuOption *turnHudOptions, *secondaryTurnHudOptions;
    MenuSelectionRow *selectionRow;
    UnkTask *optionCycleTask;
    s32 i, j, count, hudSlotCount, row, weaponType, spiritCost, carriedWeaponSpiritCost, carriedWeaponEndColumn;
    s32 available, valid, nextMode;
    s16 remainingSpirit;
    s8 selectionResult, selected;
    const u8 *errorMessage;

    switch (menuState->bytes[MENU_MODE]) {
    case 0:
        if (lbl_80346F74 == 0) break;
        i = 0;
        if (lbl_803472D8 == 0) {
            i = -4;
        } else {
            count = partyCount();
            for (j = 0, row = -count; j < count; j++, row++) sbMenuCarryWeaponChoiceToPreviousTurn(j, row);
        }
        selectionRow = &lbl_80308E90.rows[i + 4];
        for (; i < 4; i++, selectionRow++) {
            if (i >= -4 && i < 4) {
                selectionRow->choices[0] = -1;
                selectionRow->choices[1] = -1;
                selectionRow->choices[2] = -1;
                selectionRow->choices[3] = -1;
                selectionRow->choices[4] = -1;
            }
        }
        if (menuState != 0) {
            menuState->bytes[MENU_ROW] = 0;
            menuState->values[1] = 0;
            menuState->values[2] = 0;
            menuState->values[3] = 0;
            menuState->values[4] = 0;
            menuSnapshot = sbMenuGetSnapshot();
            count = partyCount();
            carriedWeaponSpiritCost = 0;
            selectionRow = &lbl_80308E90.rows[4 - count];
            for (i = -count; i < 0; i++, selectionRow++) {
                if ((u8)selectionRow->choices[0] == 4) {
                    j = selectionRow->choices[2];
                    shipStats = &sbMenuGetSnapshot()->actor;
                    weaponType = 4;
                    valid = 0;
                    if (shipStats != 0 && j >= 0 && j < 5 && shipStats->actions[j].type >= 0) valid = 1;
                    if (valid) weaponType = shipStats->actions[j].type;
                    carriedWeaponEndColumn = selectionRow->choices[4];
                    if (weaponType == 1 && carriedWeaponEndColumn >= 0) {
                        spiritCost = 100;
                        shipStats = &sbMenuGetSnapshot()->actor;
                        valid = 0;
                        if (shipStats != 0 && j >= 0 && j < 5 && shipStats->actions[j].type >= 0) valid = 1;
                        if (valid) {
                            spiritCost = 100;
                            weapon = &shipStats->actions[j];
                            if (weapon != 0) spiritCost = weapon->element + weapon->tail.bytes[0];
                        }
                        carriedWeaponSpiritCost = (s32)((u32)carriedWeaponSpiritCost + (u32)(carriedWeaponEndColumn + 1) * (u32)spiritCost);
                    }
                }
            }
            menuState->values[0] = (s16)((u32)(s32)menuSnapshot->stat8 - (u32)carriedWeaponSpiritCost);
            remainingSpirit = menuState->values[0];
            menuState->values[0] = remainingSpirit & ~(remainingSpirit >> 31);
        }
        menuState->bytes[MENU_KIND] = 3;
        menuState->bytes[MENU_TRANSITION] = 0;
        sbMenuBackdropSetAnimationState(18);
        sbMenuShowCommandGrid(menuState->bytes[MENU_ROW]);
        if (menuState->task != 0) {
            secondaryTurnHudOptions = 0;
            if (lbl_80346F6C >= 0) secondaryTurnHudOptions = (MenuOption *)&lbl_803472CC[lbl_80346F6C];
            if (secondaryTurnHudOptions == 0) closeOptionTask(menuState);
        }
        selected = partyCount();
        hudSlotCount = partyCount() * 2;
        sbHudMenuSetPartyCount(selected);
        sbHudMenuSetHidden(0);
        sbHudMenuSetSelectedColumn(-1);
        available = 0;
        if (sbHudMenuIsAnimationActive() == 0 && sbHudMenuIsIconTransitionActive() == 0) available = 1;
        if (available == 0) {
            menuState->bytes[MENU_MODE] = 1;
            break;
        }
        turnHudOptions = (MenuOption *)sbGetSceneMenuOptions();
        if (turnHudOptions != 0) {
            sbMenuBuildTurnHudSlotArrays(turnHudOptions, hudSlotCount, initialSlotIcons, initialSlotColorTypes);
            if (initialSlotIcons != 0 && initialSlotColorTypes != 0) {
                sbHudMenuSetSlotIcons(initialSlotIcons);
                sbHudMenuSetSlotColorTypes(initialSlotColorTypes);
            }
        }
        if (lbl_803472D8 == 0) {
            sbHudMenuCommitSlotIcons();
            sbHudMenuSetAnimationState(0);
        } else {
            sbHudMenuSetAnimationState(10);
        }
        menuState->bytes[MENU_MODE] = 2;
        break;
    case 1:
        available = 0;
        if (sbHudMenuIsAnimationActive() == 0 && sbHudMenuIsIconTransitionActive() == 0) available = 1;
        if (available) {
            count = partyCount();
            hudSlotCount = count * 2;
            turnHudOptions = (MenuOption *)sbGetSceneMenuOptions();
            if (turnHudOptions != 0) {
                sbMenuBuildTurnHudSlotArrays(turnHudOptions, hudSlotCount, deferredSlotIcons, deferredSlotColorTypes);
                if (deferredSlotIcons != 0 && deferredSlotColorTypes != 0) {
                    sbHudMenuSetSlotIcons(deferredSlotIcons);
                    sbHudMenuSetSlotColorTypes(deferredSlotColorTypes);
                }
            }
            if (lbl_803472D8 == 0) {
                sbHudMenuCommitSlotIcons();
                sbHudMenuSetAnimationState(0);
            } else {
                sbHudMenuSetAnimationState(10);
            }
            menuState->bytes[MENU_MODE] = 2;
        }
        break;
    case 2:
        if (sbHudMenuIsAnimationActive() == 0) {
            secondaryTurnHudOptions = 0;
            if (lbl_80346F6C >= 0) secondaryTurnHudOptions = (MenuOption *)&lbl_803472CC[lbl_80346F6C];
            if (secondaryTurnHudOptions != 0 && menuState != 0) {
                turnHudOptions = (MenuOption *)sbGetSceneMenuOptions();
                secondaryTurnHudOptions = 0;
                if (lbl_80346F6C >= 0) secondaryTurnHudOptions = (MenuOption *)&lbl_803472CC[lbl_80346F6C];
                if (menuState != 0 && turnHudOptions != 0 && secondaryTurnHudOptions != 0) {
                    if (menuState->task == 0) {
                        optionCycleTask = taskCreateAfterCurrentWithWork(lbl_80347590, sbMenuCycleTurnHudOptionsTask, 8);
                        menuState->task = (MenuOptionTask *)optionCycleTask;
                        if (optionCycleTask != 0) optionCycleTask->unk19[0] = 0;
                    }
                    if (menuState->task != 0 && menuState->task != 0) {
                        menuState->task->work = turnHudOptions;
                        menuState->task->images = secondaryTurnHudOptions;
                    }
                }
            }
            menuState->bytes[MENU_MODE] = 3;
        }
        break;
    case 3:
        sbMenuShowMemberCommandScreen(menuState);
        sbShowEnemyShipStatusPanels();
        menuState->bytes[MENU_MODE] = 4;
        /* fallthrough */
    case 4:
        row = menuState->bytes[MENU_ROW];
        menuState->bytes[MENU_KIND] = 3;
        menuState->bytes[MENU_TRANSITION] = 0;
        menuSnapshot = sbMenuGetSnapshot();
        shipStats = &menuSnapshot->actor;
        partyMember = &menuSnapshot->members[row];
        sbMenuStatusSetCharacter(partyMember->character);
        sbMenuStatusSetLevel((s8)partyMember->unknownC);
        sbMenuStatusSetCurrentMp((s8)partyMember->selected);
        sbMenuStatusSetMaxMp((s8)partyMember->unknownD);
        sbMenuStatusSetCurrentHp(shipStats->current);
        sbMenuStatusSetMaxHp(shipStats->maximum);
        sbMenuStatusSetShipName((const u8 *)shipStats);
        if (statusIcons != 0) {
            statusIcons[0] = -1;
            statusIcons[1] = -1;
            statusIcons[2] = -1;
            if (sbIsShipStatusActive(0, 0, 3)) statusIcons[0] = 0;
            if (sbIsShipStatusActive(0, 0, 8)) statusIcons[0] = 1;
            if (sbIsShipStatusActive(0, 0, 2)) statusIcons[1] = 2;
            if (sbIsShipStatusActive(0, 0, 12)) statusIcons[2] = 3;
        }
        sbMenuStatusSetIcons(statusIcons);
        sbMenuStatusSetCommand(17);
        sbCommandGridSetSelectedRow(menuState->bytes[MENU_ROW]);
        sbCommandGridSetCursorRow(menuState->bytes[MENU_ROW]);
        sbCommandRingResetSelection();
        if (menuState != 0) menuUpdateCommandEnableMask(menuState->bytes[MENU_ROW], menuState->values[0]);
        available = 0;
        if (firstChoice(menuState->bytes[MENU_ROW], 3, 0) >= 0) available = 1;
        if (available == 0) {
            menuState->bytes[MENU_MODE] = 10;
            break;
        }
        sbCommandRingSetAnimationState(5);
        menuState->bytes[MENU_MODE] = 5;
        /* fallthrough */
    case 5:
        if (sbCommandRingIsAnimating() == 0) menuState->bytes[MENU_MODE] = 6;
        break;
    case 6:
        selectionResult = sbMenuHandleCommandRingInput(menuState);
        switch (selectionResult) {
        case 0:
            available = 0;
            if (menuState != 0) {
                valid = 0;
                row = menuState->bytes[MENU_ROW];
                if (!(lbl_80310B3C.flagsFC & 0x80000000) && row >= 0 && row < 4 &&
                    sbMenuGetSnapshot()->party[row] == 0) valid = 1;
                if (valid) available = 1;
            }
            if (available == 0) {
                sndPlaySequence(15, 1, 3);
                break;
            }
            sbMenuCommitEscapeChoice(menuState->bytes[MENU_ROW], 0);
            sndPlaySequence(15, 1, 2);
            menuState->bytes[MENU_MODE] = 16;
            break;
        case 1:
            available = 0;
            if (firstChoice(menuState->bytes[MENU_ROW], 3, 0) >= 0) available = 1;
            if (available == 0 || menuHasAnyInventory() == 0) {
                sndPlaySequence(15, 1, 3);
                break;
            }
            sbSpiritGaugeSetCommandKind((u32)menuState->bytes[MENU_KIND]);
            sbSpiritGaugeSetIconAnimationMode(2);
            sndPlaySequence(15, 1, 2);
            menuState->bytes[MENU_MODE] = 8;
            break;
        case 2:
            available = 0;
            if (firstChoice(menuState->bytes[MENU_ROW], 3, 0) >= 0) available = 1;
            valid = 0;
            if (available && menuState != 0 && menuState->values[0] >= 0) valid = 1;
            if (valid == 0) {
                sndPlaySequence(15, 1, 3);
                break;
            }
            sbSpiritGaugeSetCommandKind((u32)menuState->bytes[MENU_KIND]);
            sbSpiritGaugeSetIconAnimationMode(2);
            sndPlaySequence(15, 1, 2);
            menuState->bytes[MENU_MODE] = 8;
            break;
        case 4:
            available = 0;
            if (firstChoice(menuState->bytes[MENU_ROW], 3, 0) >= 0) available = 1;
            if (available) {
                available = 0;
                if (menuState != 0) {
                    row = menuState->bytes[MENU_ROW];
                    partyMember = 0;
                    if (row >= 0 && row < 4) partyMember = &sbMenuGetSnapshot()->members[row];
                    if (partyMember != 0) {
                        for (i = 0; i < 6; i++) {
                            if (sbMenuGetSortedSpellsByCategory(spellChoices, partyMember, i) > 0) {
                                available = 1;
                                break;
                            }
                        }
                    }
                }
                if (available) {
                    row = menuState->bytes[MENU_ROW];
                    selected = 0;
                    partyMember = 0;
                    if (row >= 0 && row < 4) partyMember = &sbMenuGetSnapshot()->members[row];
                    if (partyMember != 0) selected = (s8)partyMember->selected;
                    if (selected >= 1) {
                        sbSpiritGaugeSetCommandKind((u32)menuState->bytes[MENU_KIND]);
                        sbSpiritGaugeSetIconAnimationMode(2);
                        sndPlaySequence(15, 1, 2);
                        menuState->bytes[MENU_MODE] = 8;
                        break;
                    }
                }
            }
            sndPlaySequence(15, 1, 3);
            break;
        case 6:
            if (sbMenuIsSpecialWeaponAvailable() == 0) {
                sndPlaySequence(15, 1, 3);
                break;
            }
            if (firstChoice(menuState->bytes[MENU_ROW], 4, 4) < 0) {
                sndPlaySequence(15, 1, 3);
                menuState->bytes[MENU_MODE] = 12;
                break;
            }
            remainingSpirit = menuState->values[0];
            available = 0;
            spiritCost = 100;
            menuSnapshot = sbMenuGetSnapshot();
            shipStats = &menuSnapshot->actor;
            valid = 0;
            if (shipStats != 0 && shipStats->actions[4].type >= 0) valid = 1;
            if (valid) {
                spiritCost = 100;
                weapon = &shipStats->actions[4];
                if (weapon != 0) spiritCost = weapon->element + weapon->tail.bytes[0];
            }
            if (remainingSpirit >= spiritCost) available = 1;
            if (available == 0) {
                sndPlaySequence(15, 1, 3);
                menuState->bytes[MENU_MODE] = 14;
                break;
            }
            sbSpiritGaugeSetCommandKind((u32)menuState->bytes[MENU_KIND]);
            sbSpiritGaugeSetIconAnimationMode(2);
            sndPlaySequence(15, 1, 2);
            menuState->bytes[MENU_MODE] = 8;
            break;
        case 3:
        case 5:
        case 7:
            available = 0;
            if (firstChoice(menuState->bytes[MENU_ROW], 3, 0) >= 0) available = 1;
            if (available == 0) {
                sndPlaySequence(15, 1, 3);
                break;
            }
            sbSpiritGaugeSetCommandKind((u32)menuState->bytes[MENU_KIND]);
            sbSpiritGaugeSetIconAnimationMode(2);
            sndPlaySequence(15, 1, 2);
            menuState->bytes[MENU_MODE] = 8;
            break;
        case 8:
            if (menuState->bytes[MENU_ROW] > 0) {
                sbMenuSelectPreviousMember(menuState);
                menuState->bytes[MENU_MODE] = 4;
            }
            break;
        case 9:
            break;
        }
        break;
    case 7:
        if (lbl_80311A60[0]->unk8 & 0x800) {
            lbl_80346F61 = 0;
            if ((s8)lbl_80346F60 == 0) lbl_80310B3C.controlFlags &= 0x7FFFFFFF;
            else lbl_80310B3C.controlFlags |= 0x80000000;
            lbl_803473EC = 1;
            lbl_803473E8 = 0;
            menuRefreshPartySnapshot();
            sbMenuShowMemberCommandScreen(menuState);
            menuState->bytes[MENU_MODE] = 4;
        }
        break;
    case 8:
        if (menuState->bytes[MENU_KIND] >= 0 && menuState->bytes[MENU_KIND] < 8 &&
            lbl_802E5BC0[menuState->bytes[MENU_KIND]] != 0) {
            menuState->bytes[4] = 0;
            menuState->bytes[5] = 0;
            menuState->bytes[6] = 0;
            menuState->bytes[7] = 0;
            menuState->bytes[8] = 0;
            menuState->bytes[9] = 0;
            menuState->bytes[10] = 0;
            menuState->bytes[11] = 0;
            lbl_802E5BC0[menuState->bytes[MENU_KIND]](menuState);
        }
        menuState->bytes[MENU_MODE] = (s8)((u8)menuState->bytes[MENU_MODE] + 1);
        break;
    case 9:
        selectionResult = 3;
        if (menuState->bytes[MENU_KIND] >= 0 && menuState->bytes[MENU_KIND] < 8 &&
            lbl_802E5BE0[menuState->bytes[MENU_KIND]] != 0) {
            selectionResult = (s8)lbl_802E5BE0[menuState->bytes[MENU_KIND]](menuState);
        }
        nextMode = menuState->bytes[MENU_MODE];
        switch (selectionResult) {
        case 1:
            nextMode = 6;
            break;
        case 2:
            menuState->bytes[MENU_ROW] = (s8)((u8)menuState->bytes[MENU_ROW] + 1);
            count = partyCount();
            if (menuState->bytes[MENU_ROW] < count) nextMode = 4;
            else nextMode = 16;
            break;
        }
        menuState->bytes[MENU_MODE] = (s8)nextMode;
        if (menuState->bytes[MENU_MODE] != 9) {
            sbSpiritGaugeSetIconAnimationMode(1);
            sbHudMenuSetSelectedColumn(-1);
            sbCommandGridSetCursorHidden(1);
        }
        break;
    case 10:
        sbHudMessageSetPosition(0);
        sbHudMessageSetText(errorMessages);
        if (menuState != 0) menuState->bytes[MENU_CHANGED] = 1;
        sbHudMessageSetHidden(0);
        menuState->bytes[MENU_MODE] = 11;
        /* fallthrough */
    case 11:
        if (dismissMessage(menuState)) {
            if (menuState->bytes[MENU_ROW] > 0) sbMenuSelectPreviousMember(menuState);
            menuState->bytes[MENU_MODE] = 4;
        }
        break;
    case 12:
        sbHudMessageSetPosition(0);
        sbHudMessageSetText(errorMessages + 0x58);
        if (menuState != 0) menuState->bytes[MENU_CHANGED] = 1;
        sbHudMessageSetHidden(0);
        menuState->bytes[MENU_MODE] = 13;
        /* fallthrough */
    case 13:
        if (dismissMessage(menuState)) menuState->bytes[MENU_MODE] = 6;
        break;
    case 14:
        errorMessage = errorMessages + 0xA0;
        sbHudMessageSetPosition(0);
        available = 0;
        shipStats = &sbMenuGetSnapshot()->actor;
        valid = 0;
        if (shipStats != 0 && shipStats->actions[4].type >= 0) valid = 1;
        if (valid) {
            shipStats = &sbMenuGetSnapshot()->actor;
            weaponType = 4;
            valid = 0;
            if (shipStats != 0 && shipStats->actions[4].type >= 0) valid = 1;
            if (valid) weaponType = shipStats->actions[4].type;
            if (weaponType == 3) available = 1;
        }
        if (available) {
            available = 0;
            shipStats = &sbMenuGetSnapshot()->actor;
            if (shipStats != 0 && shipStats->id >= 2) available = 1;
            if (available) errorMessage = errorMessages + 0xDC;
        }
        sbHudMessageSetText(errorMessage);
        if (menuState != 0) menuState->bytes[MENU_CHANGED] = 1;
        sbHudMessageSetHidden(0);
        menuState->bytes[MENU_MODE] = 15;
        /* fallthrough */
    case 15:
        if (dismissMessage(menuState)) menuState->bytes[MENU_MODE] = 6;
        break;
    case 16:
        if (lbl_80346F74 != 0) {
            *lbl_80346F74 = 1;
            lbl_80346F74 = 0;
        }
        sbSpiritGaugeSetIconAnimationMode(1);
        sbSpiritGaugeSetHidden(1);
        sbCommandRingSetHidden(1);
        sbCommandListSetHidden(1);
        sbHudMenuSetHidden(1);
        sbCommandGridSetHidden(1);
        sbMenuStatusSetHidden(1);
        closeOptionTask(menuState);
        lbl_80346F68 = lbl_80346F70;
        lbl_80346F64 = lbl_80346F6C;
        lbl_80346F70 = -1;
        lbl_80346F6C = -1;
        sbHideAllShipStatusPanels();
        sbMenuBackdropSetAnimationState(22);
        sbMenuResetCommandSelectionState();
        break;
    }
}
