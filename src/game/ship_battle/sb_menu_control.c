#include "game/ship_battle/sb_menu_control.h"
#include "game/memory.h"
#include "game/controller.h"
#include "game/ship_battle/sb_command_grid.h"
#include "game/ship_battle/sb_command_list.h"
#include "game/ship_battle/sb_command_ring.h"
#include "game/system/game_state.h"

/* [V] These two pointer slots each occupy eight bytes in the reference.
 * Only the first word is accessed by this unit. */









extern s32 *lbl_80346F74;
extern UnkTask *lbl_803475A8;
extern void *lbl_80346F00, *lbl_80346EFC;
extern MenuSelections lbl_80308E90;
extern MenuResourceContext *lbl_80346EF8;
extern MenuInput padButtonRepeatStates[];
extern s32 lbl_8034757C;
extern MenuItemDefinition lbl_802D8A2C[], lbl_802C7C34[];
extern MenuItemDefinition lbl_802D7E4C[];
extern MenuActorDefinition lbl_802D6934[];
extern const char *lbl_802F8698[][4];
extern MenuSaveParameters lbl_8030B4D4;
extern MenuAbilityDefinition lbl_802C4BF0[];
extern MenuFeatureDefinition lbl_802D8E64[];
extern const u8 *lbl_802F7050[];
extern const u8 lbl_8034A690[];
extern MenuPreviousSelections lbl_80308E30;
extern void (*lbl_802E5C00[])(s32 column);
extern void sbSpiritGaugeSetTarget(s32 value);
extern void sbHudMenuSetSelectedColumn(s8 selected);

extern MenuImage *spriteImageArchiveGetImage(void *resource, s32 index);
extern BOOL shipCrewIsActive(s8 bit);
extern s32 sbHudMenuIsAnimationActive(void);
extern s32 sbHudMenuIsIconTransitionActive(void);
extern void sbHudMenuSetSlotIcons(const u32 *types);
extern void sbHudMenuSetSlotColorTypes(const s32 *values);
extern void sbHudMenuSetAnimationState(s8 mode);
extern void sbHudMenuSetHidden(s8 hidden);
extern void sbSpiritGaugeSetIconAnimationMode(s8 hidden);
extern void sbSpiritGaugeSetHidden(s8 hidden);
extern void sbCommandRingSetHidden(s8 hidden);
extern void sbCommandListSetHidden(s8 hidden);
extern void sbCommandGridSetHidden(s8 hidden);
extern void sbHideAllShipStatusPanels(void);
extern void sbMenuBackdropSetAnimationState(s8 command);
extern void sbHudDrawStatusImage(MenuDraw *draw);
extern f32 textGetPriority(void);
extern void textSetPriority(f32 depth);
extern void textPushColor(void);
extern void textSetColor(u32 color);
extern void *textQueueString(s16 x, s16 y, const u8 *text);
extern void textPopColor(s32 mode);
extern void colorScaleBrightnessAlpha(u32 color, u8 *channels, f32 brightness, f32 alpha);
extern void sbCommandGridSetCellHighlight(s8 column, s8 row, s8 highlight);
extern u32 sndPlaySequence(s32 sound, s8 bank, s8 variant);
extern void *memset(void *destination, s32 value, u32 size);
extern char *strncpy(char *destination, const char *source, u32 size);
extern void *memCopy(void *destination, const void *source, u32 size);
extern BOOL sbIsValidEnemyShipDefinitionId(s32 id);
extern BOOL shipCrewIsValidId(s32 id);
extern BOOL shipIsValidEquipmentId(s32 id);
extern BOOL shipIsValidId(s32 index);
extern s32 shipCrewBuildActiveRoster(s8 *features);
extern s32 shipCalcEquipmentPower(const MenuSaveActor *actor, const s8 *features, const MenuItemDefinition *definition, u8 type);
extern s32 shipCalcEquipmentCost(const MenuSaveActor *actor, const s8 *features, const MenuItemDefinition *definition);
extern s32 shipGetEquipmentCategory(const MenuSaveActor *actor, const s8 *features, const MenuItemDefinition *definition);
extern s32 shipGetEquipmentAttribute(const MenuSaveActor *actor, const s8 *features, const MenuItemDefinition *definition);
extern s32 shipCalcMaxHp(const MenuSaveActor *actor, const s8 *features);
extern s32 fn_8021ACE0(const MenuSaveActor *actor, const s8 *features);
extern s32 fn_8021AC20(const MenuSaveActor *actor, const s8 *features);
extern s32 fn_8021AB60(const MenuSaveActor *actor, const s8 *features);
extern s32 shipCalcElementStat(const MenuSaveActor *actor, const s8 *features, s32 index);
extern s32 fn_8021A880(const MenuSaveActor *actor, const s8 *features);
extern s32 fn_8021A83C(const MenuSaveActor *actor, const s8 *features);
extern s32 fn_8021A9C4(const MenuSaveActor *actor, const s8 *features, const MenuSaveParameters *parameters, const MenuSave *save);
extern s32 fn_8021A940(const MenuSaveActor *actor, const s8 *features);
extern MenuOption *sbGetSceneMenuOptions(void);
extern void sbHudMessageSetPosition(s8 mode);
extern void sbHudMessageSetText(const u8 *text);
extern void qsort(void *base, u32 count, u32 size, s32 (*compare)(const void *, const void *));

typedef struct MenuWorldFlags {
    u8 unknown0[0xFC];
    u32 flags;
} MenuWorldFlags;
extern MenuWorldFlags lbl_80310B3C;
extern void sbHudMessageSetHidden(s8 value);

#define GAUGE (lbl_80346F50[0])
#define STATUS (sbMenuStatusTaskSlots[0])





























/* [V] Masked-invalid fctiwz results: PowerPC Programming Environments,
 * table 3-12. Saturation and NaN are handled before the C conversion. */
static inline s32 menuWord(f32 value)
{
    if (!(value >= -2147483648.0f)) return (s32)0x80000000;
    if (value >= 2147483648.0f) return 0x7FFFFFFF;
    return (s32)value;
}






static inline s32 menuPartyCount(void)
{
    s32 count = 0;
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    if (snapshot != 0) {
        count = 0;
        if (snapshot->party[0] >= 0) {
            count = 1;
            if (snapshot->party[1] >= 0) {
                count = 2;
                if (snapshot->party[2] >= 0) {
                    count = 3;
                    if (snapshot->party[3] >= 0) count = 4;
                }
            }
        }
    }
    return count;
}









static inline BOOL menuHasFeature(s32 feature)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && feature >= 0 && feature < 22) return (actor->flags & (1U << feature)) != 0;
    return 0;
}
















































/* [V] Both inventory families use signed quantity loads and subtract every
 * pending choice in columns 0..partyCount-1 before testing availability. */
static inline s32 menuRemaining(const MenuInventoryEntry *inventory, s32 index, s32 type)
{
    s32 used = 0;
    s32 count, i;
    if (inventory == 0) return 0;
    count = menuPartyCount();
    if (count > 0 && count <= 4 && type != -1) {
        for (i = 0; i < count; i++) {
            if (lbl_80308E90.rows[i + 4].choices[0] == type &&
                lbl_80308E90.rows[i + 4].choices[2] == index) used++;
        }
    }
    return (s8)inventory[index].quantity - used;
}

static inline BOOL menuUsable(s32 kind, s16 id)
{
    if (kind == 0) {
        return id >= 480 && id <= 509 && (lbl_802D8A2C[id - 480].flags & 1);
    }
    if (kind == 1) {
        return id >= 240 && id <= 319 && (lbl_802C7C34[id - 240].flags & 1);
    }
    return 0;
}

static inline s32 menuInventoryCount(s32 kind)
{
    MenuInventoryEntry *inventory = 0;
    MenuSnapshot *snapshot;
    s32 count = 0;
    s32 limit, i;
    if (kind != 0 && kind != 1) return 0;
    snapshot = sbMenuGetSnapshot();
    if (snapshot != 0) {
        if (kind == 0) inventory = snapshot->special;
        else inventory = snapshot->inventory;
    }
    limit = kind == 0 ? 30 : 80;
    if (inventory != 0) {
        for (i = 0; i < limit; i++) {
            if (menuRemaining(inventory, i, kind + 1) > 0 && menuUsable(kind, inventory[i].id)) count++;
        }
    }
    return count;
}























static inline void menuClearAction(MenuAction *action)
{
    if (action != 0) {
        memset(action->text, 0, 0x11);
        action->id = -1;
        action->type = -1;
        action->style = -1;
        action->cost = 0;
        action->costDelta = 0;
        action->power = 0;
        action->powerDelta = 0;
        action->flags = 0;
        action->element = 0;
        action->tail.bytes[0] = 0;
    }
}
















































static inline BOOL menuSpecialAction(void)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && actor->actions[4].type >= 0) {
        actor = &sbMenuGetSnapshot()->actor;
        if (actor != 0 && actor->actions[4].type >= 0 && actor->actions[4].type == 3) return 1;
    }
    return 0;
}























static inline void menuIcon(s32 column, s32 row, s32 layer, s32 icon, s32 highlight)
{
    sbCommandGridCellUpdate update;
    update.column = column; update.row = row; update.layer = layer;
    update.icon = icon; update.highlight = highlight;
    sbCommandGridUpdateCell(&update);
}

static inline s32 menuMoveAction(s32 current, s32 row, s32 action, s32 step)
{
    s32 count = menuPartyCount(), candidate;
    if (count <= 0) return current;
    candidate = current + step;
    if (candidate < 0) candidate = 0;
    if (candidate > count - 1) candidate = count - 1;
    if (step != 0) {
        while (candidate >= 0 && candidate < count &&
               !menuCanAssignChoiceToColumn(candidate, row, 4, action, count)) candidate += step;
    }
    if (candidate < -1) candidate = -1;
    if (candidate > count) candidate = count;
    if (candidate < 0 || candidate >= count) candidate = current;
    return candidate;
}





static inline s32 menuWrapSix(s32 value)
{
    if (value < 0) value = 5;
    if (value > 5) value = 0;
    return value;
}



















static inline s32 menuWrapInventory(s32 value)
{
    if (value < -1) value = 5;
    if (value > 5) value = -1;
    return value;
}









extern void sbSpiritGaugeSetCurrent(s32 value), sbSpiritGaugeSetMaximum(s32 value);
extern s32 sbIsShipStatusActive(s32 side, s32 index, s32 kind);



static inline s32 menuFirstColumn(s32 row, s32 type, s32 value)
{
    s32 count = menuPartyCount(), column;
    for (column = 0; column < count && !menuCanAssignChoiceToColumn(column, row, type, value, count); column++) {}
    return column < count ? column : -1;
}

static inline void menuCancelColumn(MenuState *state)
{
    s32 count = menuPartyCount(), row, column;
    if (state != 0) {
        row = state->bytes[MENU_ROW]; column = state->bytes[MENU_FIRST];
        menuIcon(column, row, 1, -1, -1); menuIcon(column, row, 3, -1, -1);
        sbMenuDrawCarriedWeaponIcons(state->bytes[MENU_ROW], count);
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1);
    }
}





extern const u8 *lbl_802F7298[];

static inline s32 menuFeature(MenuState *state)
{
    s32 item = state->bytes[MENU_ITEM];
    return item >= 0 && item < 6 ? state->selection[item] : 22;
}

static inline s32 menuFeatureCost(MenuState *state)
{
    s32 id = menuFeature(state);
    return id >= 0 && id < 22 ? lbl_802D8E64[id].cost : 100;
}



extern const u8 *lbl_802F7208[];

static inline MenuPartyMember *menuMember(s32 row)
{
    return row >= 0 && row < 4 ? &sbMenuGetSnapshot()->members[row] : 0;
}

static inline s32 menuAbility(MenuState *state)
{
    s32 item = state->bytes[MENU_ITEM];
    return item >= 0 && item < 6 ? state->selection[item] : 36;
}

static inline BOOL menuAbilityAllowed(s32 id)
{
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    s32 special = 0, i;
    MenuAbilityDefinition *definition;
    if (snapshot != 0) {
        for (i = 0; i < 30; i++) {
            if (snapshot->special[i].id == 0x1FD && (s8)snapshot->special[i].quantity > 0) { special = 1; break; }
        }
    }
    if (id < 0 || id >= 36) return 0;
    definition = &lbl_802C4BF0[id];
    return (definition->flags & 1) && (special || (definition->target != 0 && definition->target != 12 && definition->target != 26));
}



static inline s32 menuActionType(s32 index)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    return actor != 0 && index >= 0 && index < 5 && actor->actions[index].type >= 0 ? actor->actions[index].type : 4;
}

static inline s32 menuActionCost(s32 index)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    MenuAction *action;
    if (actor == 0 || index < 0 || index >= 5 || actor->actions[index].type < 0) return 100;
    action = &actor->actions[index];
    return action->element + action->tail.bytes[0];
}

static inline void menuClearConflicts(s32 row)
{
    s32 count = menuPartyCount(), column;
    for (column = 0; column < count; column++) {
        if (!(sbMenuGetCommandCellFlags(column, row) & 3)) sbCommandGridSetBaseIcon((s8)column, (s8)row, -1);
    }
}



extern const u8 *lbl_802F7190[], *lbl_802F6DD0[];

static inline s32 menuInventoryChoice(MenuState *state)
{
    MenuSnapshot *snapshot;
    MenuInventoryEntry *inventory = 0;
    s32 kind = state->bytes[MENU_AUX], item = state->bytes[MENU_ITEM];
    switch (kind) {
    case 0: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->special; break;
    case 1: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->inventory; break;
    }
    if (inventory != 0 && item >= 0 && item < 6) return sbMenuGetSelectableInventoryItemId(kind, inventory, state->selection[item]);
    return -1;
}



extern const u8 lbl_802B34B0[];

static inline BOOL menuActionValid(s32 index)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    return actor != 0 && index >= 0 && index < 5 && actor->actions[index].type >= 0;
}

static inline BOOL menuActionAvailable(s32 index, s32 budget)
{
    s32 count, found;
    if (!menuActionValid(index)) return 0;
    count = menuPartyCount(); found = -1;
    if (count > 0 && count <= 4) {
        for (found = 0; found < count; found++) {
            if ((u8)lbl_80308E90.rows[found + 4].choices[0] == 4 && lbl_80308E90.rows[found + 4].choices[2] == index) break;
        }
    }
    return found >= 0 && found == count && budget >= menuActionCost(index);
}

static inline void menuClearIcons(s32 first, s32 last, s32 row)
{
    s32 column;
    for (column = first; column <= last; column++) {
        menuIcon(column, row, 1, -1, -1); menuIcon(column, row, 3, -1, -1);
    }
}

static inline void menuClearBefore(s32 first, s32 row)
{
    s32 column;
    for (column = 0; column < first; column++) {
        if (!(sbMenuGetCommandCellFlags(column, row) & 3)) sbCommandGridSetBaseIcon((s8)column, (s8)row, -1);
    }
}

static inline void menuRestoreAfter(MenuState *state)
{
    s32 count = menuPartyCount(), row = state->bytes[MENU_ROW], column, flags;
    for (column = state->bytes[MENU_FIRST]; column < count * 2; column++) {
        flags = sbMenuGetCommandCellFlags(column, row);
        if (flags & 0x12) sbCommandGridSetBaseIcon((s8)column, (s8)row, flags & 12 ? 17 : 16);
    }
    sbMenuDrawCarriedWeaponIcons(state->bytes[MENU_ROW], menuPartyCount());
}

static inline void menuCancelAction(MenuState *state)
{
    s32 count = menuPartyCount();
    sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1);
    if (state != 0) { sbSpiritGaugeSetTarget(state->values[0]); sbMenuDrawCarriedWeaponIcons(state->bytes[MENU_ROW], count); }
    sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 1;
}

static inline void menuSpecialConflicts(s32 row)
{
    s32 count = menuPartyCount(), i;
    for (i = 0; i < count; i++) {
        if (!(i < menuPartyCount() && sbGetSceneMenuOptions()[i].type == 2)) {
            sbCommandGridSetBaseIcon((s8)i, (s8)row, sbMenuGetWeaponCoverageFlags(i, row, menuPartyCount()) & 12 ? 17 : 16);
        }
    }
}



void sbMenuSetOptionRowIndices(s32 firstRowIndex, s32 secondRowIndex)
{
    lbl_80346F70 = firstRowIndex;
    lbl_80346F6C = secondRowIndex;
    lbl_80346F68 = firstRowIndex;
    lbl_80346F64 = secondRowIndex;
}

#pragma dont_inline on
void sbMenuResetCommandSelectionState(void)
{
    MenuState *state = &lbl_80306738;
    state->bytes[0] = 0;
    lbl_80346F61 = 0;
    state->bytes[1] = 0;
    state->bytes[2] = 0;
    state->bytes[3] = 0;
    state->bytes[4] = 0;
    state->bytes[5] = 0;
    state->bytes[6] = 0;
    state->bytes[7] = 0;
    state->bytes[8] = 0;
    state->bytes[9] = 0;
    state->bytes[10] = 0;
    state->bytes[11] = 0;
    state->selection[0] = 0;
    state->selection[1] = 0;
    state->selection[2] = 0;
    state->selection[3] = 0;
    state->selection[4] = 0;
    state->selection[5] = 0;
    state->values[0] = 0;
    state->values[1] = 0;
    state->values[2] = 0;
    state->values[3] = 0;
    state->values[4] = 0;
    lbl_80346F60 = 0;
}
#pragma dont_inline off

/* NON_MATCHING: sbMenuCancelCommandSelection - Task-pointer reloads and register allocation differ. */
void sbMenuCancelCommandSelection(void)
{
    MenuState *state;
    s32 secondRowIndex, firstRowIndex;
    if (lbl_80346F74 != 0) {
        *lbl_80346F74 = -1;
        lbl_80346F74 = 0;
        sbSpiritGaugeSetIconAnimationMode(1);
        sbSpiritGaugeSetHidden(1);
        sbCommandRingSetHidden(1);
        sbCommandListSetHidden(1);
        sbHudMenuSetHidden(1);
        sbCommandGridSetHidden(1);
        sbMenuStatusSetHidden(1);
        sbHideAllShipStatusPanels();
        sbMenuBackdropSetAnimationState(0x16);
        state = &lbl_80306738;
        if (state != 0 && state->task != 0) {
            if (state->task != 0) {
                state->task->work = 0;
                state->task->images = 0;
                state->task->flags |= 0x40;
            }
            state->task = 0;
        }
        firstRowIndex = lbl_80346F70;
        secondRowIndex = lbl_80346F6C;
        lbl_80346F68 = firstRowIndex;
        lbl_80346F64 = secondRowIndex;
        lbl_80346F70 = -1;
        lbl_80346F6C = -1;
        sbMenuResetCommandSelectionState();
    }
}

/* NON_MATCHING: sbMenuBeginCommandSelection - Task-pointer reloads and register allocation differ. */
void sbMenuBeginCommandSelection(s32 *result)
{
    MenuState *state;
    s32 secondRowIndex, firstRowIndex;
    if (lbl_80346F74 != 0 && lbl_80346F74 != 0) {
        *lbl_80346F74 = -1;
        lbl_80346F74 = 0;
        sbSpiritGaugeSetIconAnimationMode(1);
        sbSpiritGaugeSetHidden(1);
        sbCommandRingSetHidden(1);
        sbCommandListSetHidden(1);
        sbHudMenuSetHidden(1);
        sbCommandGridSetHidden(1);
        sbMenuStatusSetHidden(1);
        sbHideAllShipStatusPanels();
        sbMenuBackdropSetAnimationState(0x16);
        state = &lbl_80306738;
        if (state != 0 && state->task != 0) {
            if (state->task != 0) {
                state->task->work = 0;
                state->task->images = 0;
                state->task->flags |= 0x40;
            }
            state->task = 0;
        }
        firstRowIndex = lbl_80346F70;
        secondRowIndex = lbl_80346F6C;
        lbl_80346F68 = firstRowIndex;
        lbl_80346F64 = secondRowIndex;
        lbl_80346F70 = -1;
        lbl_80346F6C = -1;
        sbMenuResetCommandSelectionState();
    }
    lbl_80346F74 = result;
    *result = 0;
    sbMenuResetCommandSelectionState();
}

void sbMenuInitCommandSelection(void)
{
    s32 invalidRowIndex;
    lbl_80346F74 = 0;
    lbl_80346F70 = -1;
    lbl_80306738.task = 0;
    lbl_80346F6C = -1;
    invalidRowIndex = -1;
    lbl_80346F68 = invalidRowIndex;
    lbl_80346F64 = invalidRowIndex;
    sbMenuResetCommandSelectionState();
}

BOOL sbDropCheckCrew8Active(void) { return shipCrewIsActive(8) != 0; }

BOOL sbDropCheckCrew9Active(void) { return shipCrewIsActive(9) != 0; }
