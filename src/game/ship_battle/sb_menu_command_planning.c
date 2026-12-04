#include "game/ship_battle/sb_menu_command_planning.h"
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









static inline BOOL menuHasFeature(s32 crewId)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && crewId >= 0 && crewId < 22) return (actor->flags & (1U << crewId)) != 0;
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

/* NON_MATCHING: menuCanAssignChoiceToColumn - pass 1: structured pending-action searches replace nested inline validation branches. */
BOOL menuCanAssignChoiceToColumn(s32 column, s32 row, s32 type, s32 value, s32 count)
{
    MenuActor *actor;
    s32 partyCount, found, actionType, i;
    if (column < 0 || column >= count || lbl_80308E90.rows[column + 4].choices[0] >= 0 ||
        (sbMenuGetWeaponCoverageFlags(column, row, count) & 4)) return 0;
    if (type != 4) return 1;
    actor = &sbMenuGetSnapshot()->actor;
    if (!(actor != 0 && value >= 0 && value < 5 && actor->actions[value].type >= 0)) return 0;
    partyCount = menuPartyCount();
    found = -1;
    if (partyCount > 0 && partyCount <= 4 && partyCount - 1 < 4) {
        for (found = 0; found < partyCount; found++) {
            if (lbl_80308E90.rows[found + 4].choices[0] == 4 &&
                lbl_80308E90.rows[found + 4].choices[2] == value) break;
        }
    }
    if (!(found >= 0 && found == partyCount)) return 0;
    actor = &sbMenuGetSnapshot()->actor;
    actionType = 4;
    if (actor != 0 && value >= 0 && value < 5 && actor->actions[value].type >= 0) actionType = actor->actions[value].type;
    switch (actionType) {
    case 1:
        i = 0;
        if (count > 0 && count <= 4) {
            i = -1;
            if (-count >= -4) {
                for (i = -count; i < 0; i++) {
                    if (lbl_80308E90.rows[i + 4].choices[0] == 4 &&
                        lbl_80308E90.rows[i + 4].choices[2] == value) break;
                }
            }
        }
        return i >= 0 || column > lbl_80308E90.rows[i + 4].choices[4];
    case 3:
        partyCount = menuPartyCount();
        if (column >= 0 && column < partyCount && sbGetSceneMenuOptions()[column].type == 2) return 1;
        return 0;
    default:
        return 1;
    }
}

/* NON_MATCHING: sbMenuMoveWeaponImpactColumn - pass 1: typed icon record reuse and range clamps change stack and register allocation. */
s32 sbMenuMoveWeaponImpactColumn(s32 action, s32 first, s32 row, s32 current)
{
    s32 count = menuPartyCount();
    s32 step = 0, range = -1, limit, result, candidate;
    u32 input;
    MenuActor *actor;
    sbCommandGridCellUpdate update;
    update.column = first; update.row = row; update.layer = 1; update.highlight = -1; update.icon = -1;
    sbCommandGridUpdateCell(&update);
    update.column = first; update.row = row; update.layer = 3; update.highlight = -1; update.icon = -1;
    sbCommandGridUpdateCell(&update);
    update.column = current; update.row = row; update.layer = 1; update.highlight = -1; update.icon = -1;
    sbCommandGridUpdateCell(&update);
    update.column = current; update.row = row; update.layer = 3; update.highlight = -1; update.icon = -1;
    sbCommandGridUpdateCell(&update);
    sbMenuDrawCarriedWeaponIcons(row, count);
    input = lbl_80311A60[0]->unk8;
    if (input & 1) step = -1;
    if (input & 2) step++;
    actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) range = actor->actions[action].flags;
    limit = menuPartyCount() * 2;
    if ((s32)((u32)first + 1U) < 0 || range - 1 < 0 || limit <= 0) result = current;
    else {
        result = limit - 1;
        candidate = (s32)((u32)range + (u32)first);
        if (candidate < result) result = candidate;
        candidate = (s32)((u32)current + (u32)step);
        if (candidate < 0) candidate = 0;
        if (candidate < result) result = candidate;
        if (result < (s32)((u32)first + 1U) || result >= limit) result = current;
    }
    if (result != current) sndPlaySequence(15, 1, 0);
    update.column = first; update.row = row; update.layer = 1; update.highlight = 2; update.icon = 13;
    sbCommandGridUpdateCell(&update);
    update.column = result; update.row = row; update.layer = 3; update.highlight = 0; update.icon = 12;
    sbCommandGridUpdateCell(&update);
    return result;
}

/* NON_MATCHING: sbMenuMoveDelayedWeaponStartColumn - pass 1: typed icon records and shared bounded navigation change allocation. */
void sbMenuMoveDelayedWeaponStartColumn(MenuState *state)
{
    s32 row, first, last, count, step, result;
    u32 input;
    if (state == 0) return;
    count = menuPartyCount();
    row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST]; last = state->bytes[MENU_LAST];
    menuIcon(first, row, 1, -1, -1); menuIcon(first, row, 3, -1, -1);
    menuIcon(last, row, 1, -1, -1); menuIcon(last, row, 3, -1, -1);
    sbMenuDrawCarriedWeaponIcons(state->bytes[MENU_ROW], count);
    first = state->bytes[MENU_FIRST];
    input = lbl_80311A60[0]->unk8;
    step = 0;
    if (input & 1) step = -1;
    if (input & 2) step++;
    result = menuMoveAction(first, state->bytes[MENU_ROW], state->bytes[MENU_VALUE], step);
    if (result != first) sndPlaySequence(15, 1, 0);
    state->bytes[MENU_FIRST] = result;
    state->bytes[MENU_LAST] = (u8)state->bytes[MENU_FIRST] + 1;
    sbHudMenuSetSelectedColumn(state->bytes[MENU_FIRST]);
    menuIcon(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 1, 13, 0);
}

s32 sbMenuMoveWeaponBurstEndColumn(s32 action, s32 first, s32 row, s32 current, s32 budget)
{
    sbCommandGridCellUpdate rangeUpdate, firstClear, secondClear, selectionUpdate;
    /* Group these word-sized cursor values to preserve register allocation. */
    struct { s32 column, icon; } cursor;
    s32 result;
    for (cursor.column = first; cursor.column <= current; cursor.column++) {
        firstClear.column = cursor.column; firstClear.row = row; firstClear.layer = 1;
        firstClear.highlight = -1; firstClear.icon = -1;
        sbCommandGridUpdateCell(&firstClear);
        secondClear.column = cursor.column; secondClear.row = row; secondClear.layer = 3;
        secondClear.highlight = -1; secondClear.icon = -1;
        sbCommandGridUpdateCell(&secondClear);
    }
    result = sbMenuStepWeaponBurstEndFromInput(action, first, current, budget);
    selectionUpdate.column = first; selectionUpdate.row = row; selectionUpdate.layer = 1;
    selectionUpdate.highlight = 2; selectionUpdate.icon = 1;
    sbCommandGridUpdateCell(&selectionUpdate);
    switch ((s32)((u32)result - (u32)first)) {
    case 0: cursor.icon = 18; break;
    case 1: cursor.icon = 19; break;
    case 2: cursor.icon = 20; break;
    case 3: cursor.icon = 21; break;
    default: cursor.icon = 18; break;
    }
    rangeUpdate.column = first; rangeUpdate.row = row; rangeUpdate.layer = 3;
    rangeUpdate.highlight = 2; rangeUpdate.icon = cursor.icon;
    sbCommandGridUpdateCell(&rangeUpdate);
    for (cursor.column = first + 1; cursor.column <= result; cursor.column++)
        sbCommandGridSetCellHighlight((s8)cursor.column, (s8)row, 0);
    return result;
}

/* NON_MATCHING: sbMenuMoveWeaponBurstStartColumn - pass 1: typed icon loop and shared bounded navigation change allocation. */
void sbMenuMoveWeaponBurstStartColumn(MenuState *state)
{
    s32 i, row, last, first, count, step, result;
    u32 input;
    if (state == 0) return;
    count = menuPartyCount();
    row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST]; last = state->bytes[MENU_LAST];
    for (i = first; i <= last; i++) {
        menuIcon(i, row, 1, -1, -1); menuIcon(i, row, 3, -1, -1);
    }
    sbMenuDrawCarriedWeaponIcons(state->bytes[MENU_ROW], count);
    first = state->bytes[MENU_FIRST];
    input = lbl_80311A60[0]->unk8;
    step = 0;
    if (input & 1) step = -1;
    if (input & 2) step++;
    result = menuMoveAction(first, state->bytes[MENU_ROW], state->bytes[MENU_VALUE], step);
    if (result != first) sndPlaySequence(15, 1, 0);
    state->bytes[MENU_FIRST] = result;
    state->bytes[MENU_LAST] = state->bytes[MENU_FIRST];
    sbHudMenuSetSelectedColumn(state->bytes[MENU_FIRST]);
    menuIcon(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 1, 1, 0);
}

/* NON_MATCHING: menuMoveColumnCursor - pass 1: typed icon updates and explicit eligibility scan change navigation allocation. */
s32 menuMoveColumnCursor(s32 column, s32 row, s32 type, s32 value, s32 icon)
{
    s32 count = menuPartyCount();
    s32 step = 0, candidate, result;
    u32 input;
    sbCommandGridCellUpdate update;
    update.column = column; update.row = row; update.layer = 1; update.highlight = -1; update.icon = -1;
    sbCommandGridUpdateCell(&update);
    update.column = column; update.row = row; update.layer = 3; update.highlight = -1; update.icon = -1;
    sbCommandGridUpdateCell(&update);
    sbMenuDrawCarriedWeaponIcons(row, count);
    input = lbl_80311A60[0]->unk8;
    if (input & 1) step = -1;
    if (input & 2) step++;
    count = menuPartyCount();
    if (count <= 0) result = column;
    else {
        candidate = (s32)((u32)column + (u32)step);
        if (candidate < 0) candidate = 0;
        if (candidate >= count - 1) candidate = count - 1;
        if (step != 0) {
            while (candidate >= 0 && candidate < count && !menuCanAssignChoiceToColumn(candidate, row, type, value, count)) candidate += step;
        }
        result = candidate;
        if (result <= -1) result = -1;
        if (result >= count) result = count;
    }
    if (result < 0 || result >= count) result = column;
    if (result != column) sndPlaySequence(15, 1, 0);
    sbHudMenuSetSelectedColumn((s8)result);
    update.column = result; update.row = row; update.layer = 1; update.highlight = 0; update.icon = icon;
    sbCommandGridUpdateCell(&update);
    return result;
}

/* NON_MATCHING: sbMenuCarryWeaponChoiceToPreviousTurn - pass 1: typed five-byte row copying changes the original word-plus-byte schedule. */
void sbMenuCarryWeaponChoiceToPreviousTurn(s32 sourceColumn, s32 previousColumn)
{
    MenuSelectionRow *source, *target;
    MenuActor *actor;
    s32 action, type, difference;
    if (sourceColumn < 0 || sourceColumn >= 4 || previousColumn < -4 || previousColumn >= 0) return;
    source = &lbl_80308E90.rows[sourceColumn + 4];
    target = &lbl_80308E90.rows[previousColumn + 4];
    if (source->choices[0] != 4) {
        target->choices[0] = -1; target->choices[1] = -1; target->choices[2] = -1;
        target->choices[3] = -1; target->choices[4] = -1;
    } else {
        action = source->choices[2];
        actor = &sbMenuGetSnapshot()->actor;
        type = 4;
        if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) type = actor->actions[action].type;
        difference = previousColumn - sourceColumn;
        if (source->choices[4] == -1 || source->choices[4] - difference < 0 || (type != 1 && type != 2)) {
            target->choices[0] = -1; target->choices[1] = -1; target->choices[2] = -1;
            target->choices[3] = -1; target->choices[4] = -1;
        } else {
            *target = *source;
            if (target->choices[4] != -1) target->choices[4] = (u8)target->choices[4] + difference;
        }
    }
}

/* NON_MATCHING: menuSetChoice - pass 1: typed choice records and validation inlining change assignment allocation. */
#pragma dont_inline on
void menuSetChoice(s32 row, s32 column, s32 type, s32 value, s32 extra, s32 last)
{
    s32 count = 0;
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    MenuSelectionRow *entry;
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
    if (menuCanAssignChoiceToColumn(column, row, type, value, count) != 0) {
        entry = &lbl_80308E90.rows[column + 4];
        entry->choices[0] = type;
        entry->choices[1] = row;
        entry->choices[2] = value;
        entry->choices[3] = extra;
        entry->choices[4] = last;
    }
    sbCommandGridSetCellHighlight((s8)column, (s8)row, 2);
    sbMenuDrawUnavailableGridCells();
}
#pragma dont_inline reset

/* NON_MATCHING: menuSnapshotCopyParty - pass 1: bounded party-prefix loop replaces the original unrolled prefix tests. */
#pragma dont_inline on
s32 menuSnapshotCopyParty(s8 *party)
{
    s32 count = 0, i;
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    if (party != 0 && snapshot != 0) {
        while (count < 4 && snapshot->party[count] >= 0) {
            party[count] = snapshot->party[count];
            count++;
        }
        for (i = count; i < 4; i++) party[i] = -1;
    }
    return count;
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuCanSelectCrewAbility - pass 1: structured learned/pending feature tests replace nested inline queries. */
BOOL sbMenuCanSelectCrewAbility(const s8 *crewIds, s32 listSlot, s32 budget)
{
    s32 crewId = 22;
    s32 count, found, unavailable, cost;
    MenuActor *actor;
    if (crewIds == 0) return 0;
    if (listSlot >= 0 && listSlot < 6) crewId = crewIds[listSlot];
    if (!(crewId >= 0 && crewId < 22 && menuHasFeature(crewId))) return 0;
    if (!(&lbl_802D8E64[crewId] != 0 && lbl_802D8E64[crewId].target >= 0)) return 0;
    unavailable = 1;
    actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && menuHasFeature(crewId) && !(actor->flagsDelta & (1U << crewId))) {
        count = menuPartyCount();
        found = -1;
        if (count > 0 && count <= 4 && count - 1 < 4) {
            for (found = 0; found < count; found++) {
                if (lbl_80308E90.rows[found + 4].choices[0] == 7 &&
                    lbl_80308E90.rows[found + 4].choices[2] == crewId) break;
            }
        }
        if (found >= 0 && found == count) unavailable = 0;
    }
    if (unavailable != 0) return 0;
    cost = 100;
    crewId = 22;
    if (listSlot >= 0 && listSlot < 6) crewId = crewIds[listSlot];
    if (crewId >= 0 && crewId < 22 && &lbl_802D8E64[crewId] != 0) cost = lbl_802D8E64[crewId].cost;
    return budget >= cost;
}

#pragma dont_inline on
void sbMenuCommitCrewAbilityChoice(s32 row, s32 column, const s8 *choices, s32 listSlot)
{
    s32 valid = 0;
    s32 crewId = 22;
    if (listSlot >= 0 && listSlot < 6) valid = 1;
    if (valid != 0) crewId = choices[listSlot];
    valid = 0;
    if (crewId >= 0 && crewId < 22) valid = 1;
    if (valid != 0) menuSetChoice(row, column, 7, crewId, -1, -1);
}
#pragma dont_inline reset

#pragma dont_inline on
s32 sbMenuMoveCrewAbilityColumnCursor(s32 row, s32 column, const s8 *choices, s32 listSlot)
{
    s32 valid = 0;
    s32 crewId = 22;
    if (listSlot >= 0 && listSlot < 6) valid = 1;
    if (valid != 0) crewId = choices[listSlot];
    return menuMoveColumnCursor(row, column, 7, crewId, 14);
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuHandleCrewAbilityListInput - pass 1: bounded six-slot searches replace unrolled directional tests. */
void sbMenuHandleCrewAbilityListInput(MenuState *state)
{
    s32 step, item, i, page, count, pages;
    u32 input;
    if (state == 0) return;
    input = padButtonRepeatStates[lbl_8034757C].pressed;
    step = 0;
    if (input & 8) step = -1;
    if (input & 4) step++;
    item = menuWrapSix(state->bytes[MENU_ITEM] + step);
    if (step != 0) {
        for (i = 0; i < 6 && state->selection[item] < 0; i++) item = menuWrapSix(item + step);
    }
    sbCommandListSetSelectedRow((s8)item);
    if (state->bytes[MENU_ITEM] != item) {
        state->bytes[MENU_CHANGED] = 0;
        sbHudMessageSetHidden(1);
        state->bytes[MENU_ITEM] = item;
        sndPlaySequence(15, 1, 0);
        return;
    }
    input = padButtonRepeatStates[lbl_8034757C].pressed;
    step = 0;
    if (input & 1) step = -1;
    if (input & 2) step++;
    page = state->bytes[MENU_PAGE] + step;
    count = 0;
    for (i = 0; i < 22; i++) if (sbMenuGetSnapshot()->actor.flags & (1U << i)) count++;
    pages = count == 0 ? 1 : (count + 5) / 6;
    if (page < 0) page = pages - 1;
    if (page > pages - 1) page = 0;
    if (state->bytes[MENU_PAGE] != page) {
        state->bytes[MENU_PAGE] = page;
        sbMenuFillCrewAbilityPage(state->selection, state->bytes[MENU_PAGE]);
        item = menuWrapSix(state->bytes[MENU_ITEM]);
        for (i = 0; i < 6 && state->selection[item] < 0; i++) item = menuWrapSix(item - 1);
        state->bytes[MENU_ITEM] = item;
        sbMenuRefreshCrewAbilityPage(state->values[0], state->bytes[MENU_PAGE], state->selection);
        state->bytes[MENU_CHANGED] = 0;
        sbHudMessageSetHidden(1);
        sndPlaySequence(15, 1, 0);
    }
}

/* NON_MATCHING: sbMenuFillCrewAbilityPage - pass 1: typed feature paging loop changes query inlining and index allocation. */
s32 sbMenuFillCrewAbilityPage(s8 *crewIds, s32 page)
{
    s32 skip, crewId = 0, count = 0, i;
    if (crewIds == 0) return 0;
    skip = (s32)((u32)page * 6U);
    while (crewId < 22 && skip > 0) {
        if (menuHasFeature(crewId)) skip--;
        crewId++;
    }
    while (crewId < 22 && count < 6) {
        if (menuHasFeature(crewId)) crewIds[count++] = crewId;
        crewId++;
    }
    for (i = count; i < 6; i++) crewIds[i] = -1;
    return count;
}

/* NON_MATCHING: sbMenuRefreshCrewAbilityPage - Array initialization and feature-validation register allocation still differ. */
#pragma dont_inline on
void sbMenuRefreshCrewAbilityPage(s16 budget, s8 page, const s8 *crewIds)
{
    const u8 *text[6];
    s8 cost[6], icons[6], enabled[6];
    s32 i, id, mask = 0;
    for (i = 0; i < 6; i++) {
        text[i] = 0; cost[i] = -1; icons[i] = -1; enabled[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        id = crewIds[i];
        if (id >= 0 && id < 22) {
            text[i] = (const u8 *)&lbl_802D8E64[id];
            cost[i] = lbl_802D8E64[id].cost;
            icons[i] = 12;
            enabled[i] = sbMenuCanSelectCrewAbility(crewIds, i, budget) != 0;
        }
    }
    for (i = 5; i >= 0; i--) mask = (mask << 1) | enabled[i];
    sbCommandListSetRowText(text); sbCommandListSetRowValues(cost); sbCommandListSetRowIcons(icons);
    sbCommandListSetEnabledRows((s8)mask); sbCommandListSetPageIndex(page);
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuUpdateCrewAbilitySelection - pass 1: typed feature controller and shared eligibility/icon helpers change switch allocation. */
#pragma dont_inline on
s32 sbMenuUpdateCrewAbilitySelection(MenuState *state)
{
    s32 result = 0, count, i, crewId, cost;
    u32 input;
    const u8 *text;
    switch (state->bytes[MENU_PHASE]) {
    case 0: state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        sbMenuFillCrewAbilityPage(state->selection, state->bytes[MENU_PAGE]);
        cost = state->values[0]; crewId = state->bytes[MENU_ITEM]; i = state->bytes[MENU_PAGE];
        sbCommandListSetMode(3);
        count = 0;
        { s32 bit; for (bit = 0; bit < 22; bit++) if (sbMenuGetSnapshot()->actor.flags & (1U << bit)) count++; }
        sbCommandListSetPageCount(count == 0 ? 1 : (count + 5) / 6);
        sbCommandListSetPageControlsVisible(1); sbCommandListSetSelectedRow((s8)crewId); sbCommandListSetCategoryMask(0); sbCommandListSetSelectedCategory(0);
        sbMenuRefreshCrewAbilityPage((s16)cost, (s8)i, state->selection);
        sbCommandListSetHidden(0); sbHudMenuSetSelectedColumn(-1);
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); state->bytes[MENU_PHASE] = 2;
        /* fallthrough */
    case 2:
        sbMenuHandleCrewAbilityListInput(state); input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbCommandListSetHidden(1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1);
            sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            if (!sbMenuCanSelectCrewAbility(state->selection, state->bytes[MENU_ITEM], state->values[0])) sndPlaySequence(15, 1, 3);
            else {
                sbCommandGridSetCursorHidden(0); cost = menuFeatureCost(state);
                sbSpiritGaugeSetTarget(state->values[0] - cost); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 4;
            }
        } else if (input & 0x400) {
            crewId = menuFeature(state);
            if (crewId >= 0 && crewId < 22 && (sbMenuGetSnapshot()->actor.flags & (1U << crewId))) {
                text = 0;
                if (state != 0) {
                    crewId = menuFeature(state);
                    if (crewId >= 0 && crewId < 22 && (sbMenuGetSnapshot()->actor.flags & (1U << crewId))) text = lbl_802F7298[crewId];
                    if (text == 0) text = lbl_8034A690;
                    sbHudMessageSetPosition(state->bytes[MENU_ITEM] >= 3); sbHudMessageSetText(text);
                }
                state->bytes[MENU_CHANGED] = 1; sbHudMessageSetHidden(0); sndPlaySequence(15, 1, 6); state->bytes[MENU_PHASE] = 3;
            }
        }
        break;
    case 3:
        if (lbl_80311A60[0]->unk8 & 0xF0F) {
            state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 2;
        }
        break;
    case 4:
        crewId = menuFeature(state);
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 7, crewId);
        state->bytes[MENU_PHASE] = 5;
        /* fallthrough */
    case 5:
        state->bytes[MENU_FIRST] = sbMenuMoveCrewAbilityColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], state->selection, state->bytes[MENU_ITEM]);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbSpiritGaugeSetTarget(state->values[0]); menuCancelColumn(state);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 1;
        } else if (input & 0x100) {
            if (!sbMenuCanSelectCrewAbility(state->selection, state->bytes[MENU_ITEM], state->values[0])) sndPlaySequence(15, 1, 3);
            else {
                sbMenuCommitCrewAbilityChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->selection, state->bytes[MENU_ITEM]);
                sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 6;
            }
        }
        break;
    case 6:
        sbCommandListSetHidden(1); cost = menuFeatureCost(state);
        if (state != 0 && cost > 0 && cost != 100) {
            state->values[0] -= cost; state->values[state->bytes[MENU_ROW] + 1] = cost; sbSpiritGaugeSetTarget(state->values[0]);
        }
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); result = 2;
        break;
    }
    return result;
}
#pragma dont_inline reset

s32 sbMenuInitCrewAbilitySelection(s8 *state) { state[1] = 0; return 2; }

#pragma dont_inline on
void sbMenuCommitFocusChoice(s32 row, s32 column) { menuSetChoice(row, column, 6, -1, -1, -1); }
#pragma dont_inline reset

/* NON_MATCHING: sbMenuUpdateFocusSelection - pass 1: typed controller state and shared eligibility/cancel helpers change inlining. */
s32 sbMenuUpdateFocusSelection(MenuState *state)
{
    u32 input;
    s32 result = 0;
    switch (state->bytes[MENU_PHASE]) {
    case 0:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 6, 0);
        sbCommandGridSetCursorHidden(0); state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 6, 0, 11);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            menuCancelColumn(state); sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1);
            sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            sbMenuCommitFocusChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST]);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 2;
        }
        break;
    case 2: result = 2; break;
    }
    return result;
}

s32 sbMenuInitFocusSelection(s8 *state) { state[1] = 0; return 2; }

#pragma dont_inline on
void sbMenuCommitMagicChoice(s32 row, s32 column, s32 value) { menuSetChoice(row, column, 5, -1, value, -1); }
#pragma dont_inline reset

/* NON_MATCHING: sbMenuHandleMagicListInput - pass 1: bounded ability searches replace six unrolled slot tests. */
void sbMenuHandleMagicListInput(MenuState *state)
{
    s32 item, category, step, i, row, count;
    u32 input;
    u8 spells[6];
    MenuPartyMember *member;
    if (state == 0) return;
    input = padButtonRepeatStates[lbl_8034757C].pressed;
    step = 0;
    if (input & 8) step = -1;
    if (input & 4) step++;
    item = menuWrapSix(state->bytes[MENU_ITEM] + step);
    if (step != 0) {
        for (i = 0; i < 6 && (state->selection[item] < 0 || state->selection[item] >= 36); i++) item = menuWrapSix(item + step);
    }
    if (state->bytes[MENU_ITEM] != item) {
        state->bytes[MENU_ITEM] = item; sbCommandListSetSelectedRow((s8)item);
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 0);
        return;
    }
    row = state->bytes[MENU_ROW];
    step = 0;
    if (input & 1) step = -1;
    if (input & 2) step++;
    category = menuWrapSix(state->bytes[MENU_AUX] + step);
    if (step != 0) {
        for (i = 0; i < 6; i++) {
            member = row >= 0 && row < 4 ? &sbMenuGetSnapshot()->members[row] : 0;
            count = member != 0 ? sbMenuGetSortedSpellsByCategory(spells, member, category) : 0;
            if (count > 0) break;
            category = menuWrapSix(category + step);
        }
    }
    if (state->bytes[MENU_AUX] != category) {
        state->bytes[MENU_AUX] = category; sbCommandListSetSelectedCategory(state->bytes[MENU_AUX]);
        row = state->bytes[MENU_ROW];
        member = row >= 0 && row < 4 ? &sbMenuGetSnapshot()->members[row] : 0;
        if (member != 0) sbMenuGetSortedSpellsByCategory((u8 *)state->selection, member, state->bytes[MENU_AUX]);
        item = menuWrapSix(state->bytes[MENU_ITEM]);
        for (i = 0; i < 6 && (state->selection[item] < 0 || state->selection[item] >= 36); i++) item = menuWrapSix(item - 1);
        state->bytes[MENU_ITEM] = item; sbCommandListSetSelectedRow(state->bytes[MENU_ITEM]);
        sbMenuRefreshMagicList(state->bytes[MENU_ROW], state->values[0], state->selection);
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 0);
    }
}

#pragma dont_inline on
s32 sbMenuGetMagicGridIcon(s32 category)
{
    s32 result = -1;
    switch (category) {
    case 0: result = 4; break;
    case 1: result = 3; break;
    case 2: result = 6; break;
    case 3: result = 5; break;
    case 4: result = 7; break;
    case 5: result = 8; break;
    }
    return result;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 sbMenuGetMagicListIcon(s32 category)
{
    s32 result = -1;
    switch (category) {
    case 0: result = 0; break;
    case 1: result = 1; break;
    case 2: result = 2; break;
    case 3: result = 3; break;
    case 4: result = 4; break;
    case 5: result = 5; break;
    }
    return result;
}
#pragma dont_inline reset

s32 menuCompareSortEntryKey(const MenuSortEntry *a, const MenuSortEntry *b)
{
    return a->key - b->key;
}

/* NON_MATCHING: sbMenuGetSortedSpellsByCategory - pass 1: typed six-entry sorting array changes padding and register allocation. */
#pragma dont_inline on
s32 sbMenuGetSortedSpellsByCategory(u8 *spells, const MenuPartyMember *member, s32 category)
{
    MenuSortEntry entries[6];
    const MenuAbilityDefinition *definition = lbl_802C4BF0;
    s32 index, count = 0, i;
    const u8 *bits;
    if (spells == 0 || member == 0) return 0;
    bits = member->attributes;
    for (index = 0; index < 36 && count < 6; index++, definition++) {
        if (((1U << (index % 8)) & (s8)bits[index / 8]) && category == definition->category) {
            entries[count].value = index;
            entries[count].key = definition->key;
            count++;
        }
    }
    for (i = count; i < 6; i++) { entries[i].value = 36; entries[i].key = 10000; }
    qsort(entries, 6, 4, (s32 (*)(const void *, const void *))menuCompareSortEntryKey);
    for (i = 0; i < 6; i++) spells[i] = entries[i].value;
    return count;
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuRefreshMagicList - Inventory scan and ability-validation branches still differ. */
void sbMenuRefreshMagicList(s8 row, s16 budget, const s8 *spells)
{
    const u8 *text[6];
    s8 cost[6], icons[6], enabled[6];
    s32 i, id, mask = 0, special = 0;
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    MenuAbilityDefinition *definition;
    if (snapshot != 0) {
        for (i = 0; i < 30; i++) {
            if (snapshot->special[i].id == 0x1FD && (s8)snapshot->special[i].quantity > 0) { special = 1; break; }
        }
    }
    for (i = 0; i < 6; i++) {
        text[i] = 0; cost[i] = -1; icons[i] = -1; enabled[i] = 0;
    }
    for (i = 0; i < 6; i++) {
        id = spells[i];
        if (id >= 0 && id < 36) {
            definition = &lbl_802C4BF0[id];
            text[i] = (const u8 *)definition;
            icons[i] = sbMenuGetMagicListIcon(definition->category);
            if ((definition->flags & 1) &&
                (special || (definition->target != 0 && definition->target != 12 && definition->target != 26))) {
                cost[i] = definition->cost;
                enabled[i] = cost[i] <= budget;
            }
        }
    }
    for (i = 5; i >= 0; i--) mask = (mask << 1) | enabled[i];
    sbCommandListSetRowText(text); sbCommandListSetRowValues(cost); sbCommandListSetRowIcons(icons); sbCommandListSetEnabledRows((s8)mask);
}

/* NON_MATCHING: sbMenuUpdateMagicSelection - pass 1: typed ability controller replaces repeated inventory and eligibility ladders. */
s32 sbMenuUpdateMagicSelection(MenuState *state)
{
    s32 result = 0, category, i, count, id, cost, mask, row, item, budget;
    MenuPartyMember *member;
    u8 scratch[6];
    u32 input;
    const u8 *text;
    switch (state->bytes[MENU_PHASE]) {
    case 0:
        category = 0; row = state->bytes[MENU_ROW];
        for (i = 0; i < 6; i++) {
            member = menuMember(row); count = member != 0 ? sbMenuGetSortedSpellsByCategory(scratch, member, category) : 0;
            if (count > 0) break;
            category = menuWrapSix(category + 1);
        }
        state->bytes[MENU_AUX] = category; state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        member = menuMember(state->bytes[MENU_ROW]);
        if (member != 0) sbMenuGetSortedSpellsByCategory((u8 *)state->selection, member, state->bytes[MENU_AUX]);
        item = state->bytes[MENU_ITEM]; budget = state->values[0]; category = state->bytes[MENU_AUX]; row = state->bytes[MENU_ROW];
        sbCommandListSetMode(0); sbCommandListSetPageCount(1); sbCommandListSetPageIndex(0); sbCommandListSetSelectedRow((s8)item);
        mask = 0; member = menuMember(row);
        if (member != 0) {
            for (i = 5; i >= 0; i--) mask = mask * 2 | (sbMenuGetSortedSpellsByCategory(scratch, member, i) > 0);
        }
        sbCommandListSetCategoryMask((s16)mask); sbCommandListSetSelectedCategory((s8)category); sbCommandListSetCategoryCursorVisible(1);
        sbMenuRefreshMagicList((s8)row, (s16)budget, state->selection);
        sbCommandListSetHidden(0); sbHudMenuSetSelectedColumn(-1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); state->bytes[MENU_PHASE] = 2;
        /* fallthrough */
    case 2:
        sbMenuHandleMagicListInput(state); input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbCommandListSetHidden(1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            id = menuAbility(state); cost = id >= 0 && id < 36 ? lbl_802C4BF0[id].cost : 100;
            if (!menuAbilityAllowed(id) || state->values[0] < cost) sndPlaySequence(15, 1, 3);
            else {
                sbSpiritGaugeSetTarget(state->values[0] - cost); sbCommandGridSetCursorHidden(0); state->bytes[MENU_PHASE] = 4;
                state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 2);
            }
        } else if (input & 0x400) {
            id = menuAbility(state);
            if (id >= 0 && id < 36) {
                text = lbl_802F7208[id]; if (text == 0) text = lbl_8034A690;
                sbHudMessageSetPosition(state->bytes[MENU_ITEM] >= 3); sbHudMessageSetText(text);
                state->bytes[MENU_CHANGED] = 1; sbHudMessageSetHidden(0); sndPlaySequence(15, 1, 6); state->bytes[MENU_PHASE] = 3;
            }
        }
        break;
    case 3:
        if (lbl_80311A60[0]->unk8 & 0xF0F) {
            state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 2;
        }
        break;
    case 4:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 5, -1); state->bytes[MENU_PHASE] = 5;
        /* fallthrough */
    case 5:
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 5, -1, sbMenuGetMagicGridIcon(state->bytes[MENU_AUX]));
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbSpiritGaugeSetTarget(state->values[0]); menuCancelColumn(state);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 1;
        } else if (input & 0x100) {
            id = menuAbility(state);
            if (!menuAbilityAllowed(id)) sndPlaySequence(15, 1, 3);
            else {
                sbMenuCommitMagicChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], id);
                sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 6;
            }
        }
        break;
    case 6:
        sbCommandListSetHidden(1); id = menuAbility(state); cost = id >= 0 && id < 36 ? lbl_802C4BF0[id].cost : 100;
        if (state != 0 && cost > 0 && cost != 100) {
            state->values[0] -= cost; state->values[state->bytes[MENU_ROW] + 1] = cost; sbSpiritGaugeSetTarget(state->values[0]);
        }
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); result = 2;
        break;
    }
    return result;
}

s32 sbMenuInitMagicSelection(s8 *state) { state[1] = 0; return 2; }

/* NON_MATCHING: sbMenuUpdateSpecialWeaponSelection - pass 1: typed controller and shared pending-row tests replace repeated inline ladders. */
s32 sbMenuUpdateSpecialWeaponSelection(MenuState *state)
{
    s32 result = 0, count, i, row, first, last, span, cost, icon;
    u32 input;
    switch (state->bytes[MENU_PHASE]) {
    case 0:
        state->bytes[MENU_VALUE] = 4; sbCommandGridSetCursorHidden(0);
        cost = menuActionCost(state->bytes[MENU_VALUE]); sbSpiritGaugeSetTarget(state->values[0] - cost);
        state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]);
        count = menuPartyCount(); row = state->bytes[MENU_ROW];
        for (i = 0; i < count; i++) {
            if (!(i < menuPartyCount() && sbGetSceneMenuOptions()[i].type == 2)) {
                sbCommandGridSetBaseIcon((s8)i, (s8)row, (sbMenuGetWeaponCoverageFlags(i, row, menuPartyCount()) & 12) == 0 ? 16 : 17);
            }
        }
        state->bytes[MENU_PHASE] = 2;
        /* fallthrough */
    case 2:
        icon = sbMenuGetSnapshot()->actor.id >= 2 ? 25 : 15;
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE], icon);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST];
            menuIcon(first, row, 1, -1, -1); menuIcon(first, row, 3, -1, -1);
            menuClearConflicts(state->bytes[MENU_ROW]); count = menuPartyCount();
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1);
            if (state != 0) { sbSpiritGaugeSetTarget(state->values[0]); sbMenuDrawCarriedWeaponIcons(state->bytes[MENU_ROW], count); }
            sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            sbMenuCommitWeaponChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->bytes[MENU_VALUE], -1);
            menuClearConflicts(state->bytes[MENU_ROW]);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 3;
        }
        break;
    case 3:
        sbCommandListSetHidden(1); cost = menuActionCost(state->bytes[MENU_VALUE]);
        if (menuActionType(state->bytes[MENU_VALUE]) == 1) {
            last = state->bytes[MENU_LAST]; first = state->bytes[MENU_FIRST]; count = menuPartyCount();
            if (last > count - 1) last = count - 1;
            span = last - first + 1; if (span < 0) span = 0;
            cost = (s32)((u32)cost * (u32)span);
        }
        if (state != 0 && cost > 0 && cost != 100) {
            state->values[0] = (s32)((u32)state->values[0] - (u32)cost);
            state->values[state->bytes[MENU_ROW] + 1] = cost; sbSpiritGaugeSetTarget(state->values[0]);
        }
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); result = 2;
        break;
    }
    return result;
}

s32 sbMenuInitSpecialWeaponSelection(s8 *state) { state[1] = 0; return 2; }

/* NON_MATCHING: sbMenuClearWeaponChoice - pass 1: bounded typed row indexing changes address calculation. */
void sbMenuClearWeaponChoice(s32 row)
{
    MenuSelectionRow *entry;
    if (row < -4 || row >= 4) return;
    entry = &lbl_80308E90.rows[row + 4];
    entry->choices[0] = -1;
    entry->choices[1] = -1;
    entry->choices[2] = -1;
    entry->choices[3] = -1;
    entry->choices[4] = -1;
}

/* NON_MATCHING: sbMenuCommitWeaponChoice - pass 1: typed icon updates replace four stack records. */
void sbMenuCommitWeaponChoice(s8 row, s8 first, s32 action, s8 last)
{
    MenuActor *actor;
    s32 type = 4, i, icon;
    menuSetChoice(row, first, 4, action, -1, last);
    actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) type = actor->actions[action].type;
    switch (type) {
    case 1:
        menuIcon(first, row, 1, 1, 2);
        switch (last - first) {
        case 0: icon = 18; break;
        case 1: icon = 19; break;
        case 2: icon = 20; break;
        case 3: icon = 21; break;
        default: icon = 18; break;
        }
        menuIcon(first, row, 3, icon, 2);
        for (i = first + 1; i <= last; i++) sbCommandGridSetCellHighlight((s8)i, row, 2);
        break;
    case 2:
        menuIcon(first, row, 1, 13, 2);
        menuIcon(last, row, 3, 12, 2);
        break;
    }
}

/* NON_MATCHING: sbMenuStepWeaponBurstEndColumn - pass 1: explicit word wrap and structured cost/range clamps change allocation. */
s32 sbMenuStepWeaponBurstEndColumn(s32 action, s32 first, s32 current, s32 direction, s32 budget)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    MenuSnapshot *snapshot;
    MenuAction *entry;
    s32 range = -1, cost = 100, count, limit, result, candidate, span, maximumCost, available;
    if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) range = actor->actions[action].flags;
    snapshot = sbMenuGetSnapshot();
    actor = &snapshot->actor;
    if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) {
        entry = &snapshot->actor.actions[action];
        if (entry != 0) cost = entry->element + entry->tail.bytes[0];
    }
    count = menuPartyCount();
    limit = count * 2;
    if (first < 0 || range < 0 || limit <= 0) result = current;
    else {
        result = limit - 1;
        candidate = (s32)((u32)first + (u32)range);
        if (candidate < result) result = candidate;
        candidate = (s32)((u32)current + (u32)direction);
        if (candidate < 0) candidate = 0;
        if (candidate < result) result = candidate;
        if (result < first || result >= limit) result = current;
    }
    count = menuPartyCount();
    candidate = result;
    if (result > count - 1) candidate = count - 1;
    span = (s32)((u32)candidate - (u32)first + 1U);
    if (span < 0) span = 0;
    maximumCost = cost < 0 ? 0 : cost;
    available = budget < 0 ? 0 : budget;
    /* [V] cost is 0..254 (or 100); available is nonnegative. A zero
     * divisor gives product zero and cannot enter this branch. Positive
     * division therefore cannot divide INT_MIN by -1. mullw wraps first. */
    if ((s32)((u32)maximumCost * (u32)span) > available) {
        result = (s32)((u32)first + (u32)(available / maximumCost) - 1U);
    }
    return result;
}

s32 sbMenuStepWeaponBurstEndFromInput(s32 action, s32 first, s32 current, s32 budget)
{
    u32 input = lbl_80311A60[0]->unk8;
    s32 direction = 0;
    s32 result;
    if (input & 1) direction = -1;
    if (input & 2) direction++;
    result = sbMenuStepWeaponBurstEndColumn(action, first, current, direction, budget);
    if (result != current) sndPlaySequence(15, 1, 0);
    return result;
}

/* NON_MATCHING: sbMenuSetWeaponDescription - pass 1: typed action and external description lookup change validation inlining. */
#pragma dont_inline on
void sbMenuSetWeaponDescription(const s8 *state)
{
    const u8 *text = 0;
    MenuAction *actions = sbMenuGetSnapshot()->actor.actions;
    MenuActor *actor;
    s32 action, mode;
    if (state != 0 && actions != 0) {
        action = state[4];
        mode = action >= 3;
        actor = &sbMenuGetSnapshot()->actor;
        if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) text = lbl_802F7050[actions[state[4]].id - 400];
        if (text == 0) text = lbl_8034A690;
        sbHudMessageSetPosition((s8)mode);
        sbHudMessageSetText(text);
    }
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuRefreshWeaponList - Pending-choice scans and action-row register allocation still differ. */
void sbMenuRefreshWeaponList(s16 budget)
{
    const u8 *text[6];
    s8 cost[6], icons[6], enabled[6];
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    MenuAction *action;
    s32 i, j, count, found, mask = 0, special = 0;
    count = menuPartyCount();
    for (i = 0; i < count; i++) {
        if (i < menuPartyCount() && sbGetSceneMenuOptions()[i].type == 2) { special = 1; break; }
    }
    for (i = 0; i < 6; i++) { text[i] = 0; cost[i] = -1; icons[i] = -1; enabled[i] = 0; }
    for (i = 0; i < 4; i++) {
        action = &actor->actions[i];
        if (actor != 0 && action->type >= 0) {
            text[i] = (const u8 *)action;
            cost[i] = action->element + action->tail.bytes[0];
            switch (action->type) {
            case 0: icons[i] = 8; break;
            case 1: icons[i] = 9; break;
            case 2: icons[i] = 10; break;
            case 3: icons[i] = sbMenuGetSnapshot()->actor.id >= 2 ? 13 : 11; break;
            }
            if (cost[i] <= budget) {
                count = menuPartyCount(); found = -1;
                if (count > 0 && count <= 4) {
                    for (found = 0; found < count; found++) {
                        if ((u8)lbl_80308E90.rows[found + 4].choices[0] == 4 && lbl_80308E90.rows[found + 4].choices[2] == i) break;
                    }
                }
                if (found >= 0 && found == count && (action->type != 3 || special)) enabled[i] = 1;
            }
        }
    }
    for (i = 5; i >= 0; i--) mask = (mask << 1) | enabled[i];
    sbCommandListSetRowText(text); sbCommandListSetRowValues(cost); sbCommandListSetRowIcons(icons); sbCommandListSetEnabledRows((s8)mask);
}

/* NON_MATCHING: sbMenuUpdateWeaponSelection - Action-controller helper expansion and branch layout still differ. */
s32 sbMenuUpdateWeaponSelection(MenuState *state)
{
    s32 result = 0, action, step, i, count, first, last, row, type, found, endpoint, cost, span, icon, budget;
    u32 input;
    switch (state->bytes[MENU_PHASE]) {
    case 0: state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        budget = state->values[0]; action = state->bytes[MENU_VALUE];
        sbCommandListSetMode(2); sbCommandListSetPageCount(1); sbCommandListSetPageIndex(0); sbCommandListSetSelectedRow((s8)action);
        sbCommandListSetCategoryMask(0); sbCommandListSetSelectedCategory(0); sbMenuRefreshWeaponList((s16)budget);
        sbCommandListSetCategoryCursorVisible(0); sbCommandListSetHidden(0); sbHudMenuSetSelectedColumn(-1);
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); state->bytes[MENU_PHASE] = 2;
        /* fallthrough */
    case 2:
        if (state != 0) {
            input = padButtonRepeatStates[lbl_8034757C].pressed; step = 0;
            if (input & 8) step = -1;
            if (input & 4) step++;
            action = state->bytes[MENU_VALUE] + step;
            if (action < 0) action = 3;
            if (action > 3) action = 0;
            if (step != 0) {
                for (i = 0; i < 4 && !menuActionValid(action); i++) {
                    action += step;
                    if (action < 0) action = 3;
                    if (action > 3) action = 0;
                }
            }
            sbCommandListSetSelectedRow((s8)action);
            if (state->bytes[MENU_VALUE] != action) {
                state->bytes[MENU_VALUE] = action; state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 0);
            }
        }
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbCommandListSetHidden(1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            if (!menuActionAvailable(state->bytes[MENU_VALUE], state->values[0])) sndPlaySequence(15, 1, 3);
            else {
                first = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]);
                if (first < 0) {
                    sbHudMessageSetPosition(state->bytes[MENU_VALUE] >= 3); sbHudMessageSetText(lbl_802B34B0);
                    state->bytes[MENU_CHANGED] = 1; sbHudMessageSetHidden(0); sndPlaySequence(15, 1, 3); state->bytes[MENU_PHASE] = 4;
                } else {
                    state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1);
                    type = menuActionType(state->bytes[MENU_VALUE]);
                    switch (type) {
                    case 0: case 1: case 3:
                        sbCommandGridSetCursorHidden(0); cost = menuActionCost(state->bytes[MENU_VALUE]);
                        sbSpiritGaugeSetTarget(state->values[0] - cost); sndPlaySequence(15, 1, 2);
                        state->bytes[MENU_PHASE] = type == 0 ? 5 : type == 1 ? 7 : 13;
                        break;
                    case 2:
                        first = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]);
                        count = menuPartyCount();
                        if (first < 0 || first >= count) sndPlaySequence(15, 1, 3);
                        else {
                            sbCommandGridSetCursorHidden(0); cost = menuActionCost(state->bytes[MENU_VALUE]);
                            sbSpiritGaugeSetTarget(state->values[0] - cost); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 10;
                        }
                        break;
                    }
                }
            }
        } else if (input & 0x400) {
            if (menuActionValid(state->bytes[MENU_VALUE])) {
                sbMenuSetWeaponDescription(state->bytes); state->bytes[MENU_CHANGED] = 1;
                sbHudMessageSetHidden(0); sndPlaySequence(15, 1, 6); state->bytes[MENU_PHASE] = 3;
            }
        }
        break;
    case 3: case 4:
        if (lbl_80311A60[0]->unk8 & (state->bytes[MENU_PHASE] == 3 ? 0xF0F : 0xF00)) {
            state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 2;
        }
        break;
    case 5:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]); state->bytes[MENU_PHASE] = 6;
        /* fallthrough */
    case 6:
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE], 0);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST];
            menuClearIcons(first, first, row); menuCancelAction(state);
        } else if (input & 0x100) {
            sbMenuCommitWeaponChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->bytes[MENU_VALUE], -1);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 15;
        }
        break;
    case 7:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]);
        state->bytes[MENU_LAST] = state->bytes[MENU_FIRST];
        count = menuPartyCount(); action = state->bytes[MENU_VALUE]; row = state->bytes[MENU_ROW];
        if (menuActionType(action) == 1) {
            found = 0;
            if (count > 0 && count <= 4) {
                for (found = -count; found < 0; found++) {
                    if ((u8)lbl_80308E90.rows[found + 4].choices[0] == 4 && lbl_80308E90.rows[found + 4].choices[2] == action) break;
                }
            }
            if (found < 0) {
                endpoint = lbl_80308E90.rows[found + 4].choices[4];
                for (i = 0; i <= endpoint; i++) sbCommandGridSetBaseIcon((s8)i, (s8)row, sbMenuGetWeaponCoverageFlags(i, row, menuPartyCount()) & 12 ? 17 : 16);
            }
        }
        state->bytes[MENU_PHASE] = 8;
        /* fallthrough */
    case 8:
        sbMenuMoveWeaponBurstStartColumn(state); input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            menuClearIcons(state->bytes[MENU_FIRST], state->bytes[MENU_LAST], state->bytes[MENU_ROW]);
            menuClearBefore(state->bytes[MENU_FIRST], state->bytes[MENU_ROW]); menuCancelAction(state);
        } else if (input & 0x100) {
            row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST]; last = state->bytes[MENU_LAST];
            menuIcon(first, row, 1, 1, 2);
            switch (last - first) {
            case 0: icon = 18; break;
            case 1: icon = 19; break;
            case 2: icon = 20; break;
            case 3: icon = 21; break;
            default: icon = 18; break;
            }
            menuIcon(first, row, 3, icon, 2);
            for (i = first + 1; i <= last; i++) sbCommandGridSetCellHighlight((s8)i, (s8)row, 0);
            sbMenuMarkWeaponRangeConflicts(state->bytes[MENU_VALUE], state->bytes[MENU_FIRST], state->bytes[MENU_ROW], state->values[0]);
            sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 9;
        }
        break;
    case 9:
        state->bytes[MENU_LAST] = sbMenuMoveWeaponBurstEndColumn(state->bytes[MENU_VALUE], state->bytes[MENU_FIRST], state->bytes[MENU_ROW], state->bytes[MENU_LAST], state->values[0]);
        budget = state->values[0]; last = state->bytes[MENU_LAST]; first = state->bytes[MENU_FIRST]; count = menuPartyCount();
        if (last > count - 1) last = count - 1;
        span = last - first + 1; if (span < 0) span = 0;
        cost = menuActionCost(state->bytes[MENU_VALUE]);
        sbSpiritGaugeSetTarget((s32)((u32)budget - (u32)span * (u32)cost));
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            menuClearIcons(state->bytes[MENU_FIRST], state->bytes[MENU_LAST], state->bytes[MENU_ROW]);
            menuIcon(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 1, 1, 0);
            menuRestoreAfter(state);
            cost = menuActionCost(state->bytes[MENU_VALUE]); sbSpiritGaugeSetTarget(state->values[0] - cost);
            sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 8;
        } else if (input & 0x100) {
            sbMenuCommitWeaponChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->bytes[MENU_VALUE], state->bytes[MENU_LAST]);
            menuClearBefore(state->bytes[MENU_FIRST], state->bytes[MENU_ROW]);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 15;
        }
        break;
    case 10:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]);
        state->bytes[MENU_LAST] = (u8)state->bytes[MENU_FIRST] + 1; state->bytes[MENU_PHASE] = 11;
        /* fallthrough */
    case 11:
        sbMenuMoveDelayedWeaponStartColumn(state); input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST]; last = state->bytes[MENU_LAST];
            menuClearIcons(first, first, row); menuClearIcons(last, last, row); menuCancelAction(state);
        } else if (input & 0x100) {
            first = state->bytes[MENU_FIRST]; count = menuPartyCount();
            if (first < 0 || first >= count) sndPlaySequence(15, 1, 3);
            else {
                row = state->bytes[MENU_ROW]; last = state->bytes[MENU_LAST];
                menuIcon(state->bytes[MENU_FIRST], row, 1, 13, 2); menuIcon(last, row, 3, 12, 0);
                sbMenuMarkWeaponRangeConflicts(state->bytes[MENU_VALUE], state->bytes[MENU_FIRST], state->bytes[MENU_ROW], state->values[0]);
                sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 12;
            }
        }
        break;
    case 12:
        state->bytes[MENU_LAST] = sbMenuMoveWeaponImpactColumn(state->bytes[MENU_VALUE], state->bytes[MENU_FIRST], state->bytes[MENU_ROW], state->bytes[MENU_LAST]);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            row = state->bytes[MENU_ROW]; first = state->bytes[MENU_FIRST]; last = state->bytes[MENU_LAST];
            menuClearIcons(first, first, row); menuClearIcons(last, last, row);
            menuIcon(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 1, 13, 0); menuRestoreAfter(state);
            sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 11;
        } else if (input & 0x100) {
            sbMenuCommitWeaponChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->bytes[MENU_VALUE], state->bytes[MENU_LAST]);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 15;
        }
        break;
    case 13:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE]);
        menuSpecialConflicts(state->bytes[MENU_ROW]); state->bytes[MENU_PHASE] = 14;
        /* fallthrough */
    case 14:
        icon = sbMenuGetSnapshot()->actor.id >= 2 ? 25 : 15;
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 4, state->bytes[MENU_VALUE], icon);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            menuClearIcons(state->bytes[MENU_FIRST], state->bytes[MENU_FIRST], state->bytes[MENU_ROW]);
            menuClearConflicts(state->bytes[MENU_ROW]); menuCancelAction(state);
        } else if (input & 0x100) {
            sbMenuCommitWeaponChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->bytes[MENU_VALUE], -1);
            menuClearConflicts(state->bytes[MENU_ROW]);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 15;
        }
        break;
    case 15:
        sbCommandListSetHidden(1); cost = menuActionCost(state->bytes[MENU_VALUE]);
        if (menuActionType(state->bytes[MENU_VALUE]) == 1) {
            last = state->bytes[MENU_LAST]; first = state->bytes[MENU_FIRST]; count = menuPartyCount();
            if (last > count - 1) last = count - 1;
            span = last - first + 1; if (span < 0) span = 0;
            cost = (s32)((u32)cost * (u32)span);
        }
        if (state != 0 && cost > 0 && cost != 100) {
            state->values[0] = (s32)((u32)state->values[0] - (u32)cost);
            state->values[state->bytes[MENU_ROW] + 1] = cost; sbSpiritGaugeSetTarget(state->values[0]);
        }
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); result = 2;
        break;
    }
    sbMenuGetSnapshot();
    return result;
}

s32 sbMenuInitWeaponSelection(s8 *state) { state[1] = 0; return 2; }

#pragma dont_inline on
void sbMenuCommitGuardChoice(s32 row, s32 column) { menuSetChoice(row, column, 3, -1, -1, -1); }
#pragma dont_inline reset

/* NON_MATCHING: sbMenuUpdateGuardSelection - pass 1: typed controller state and shared eligibility/cancel helpers change inlining. */
s32 sbMenuUpdateGuardSelection(MenuState *state)
{
    u32 input;
    s32 result = 0;
    switch (state->bytes[MENU_PHASE]) {
    case 0:
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], 3, 0);
        sbCommandGridSetCursorHidden(0); sbSpiritGaugeSetTarget(state->values[0]); state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], 3, 0, 2);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbSpiritGaugeSetTarget(state->values[0]); menuCancelColumn(state);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            sbMenuCommitGuardChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST]);
            sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 2;
        }
        break;
    case 2: result = 2; break;
    }
    return result;
}

s32 sbMenuInitGuardSelection(s8 *state) { state[1] = 0; return 2; }

/* NON_MATCHING: sbMenuGetSelectableInventoryItemId - Pending-choice scan and inventory-validation register allocation still differ. */
s32 sbMenuGetSelectableInventoryItemId(s32 kind, const MenuInventoryEntry *inventory, s32 index)
{
    s32 limit = 0;
    s32 result = -1;
    s32 type = -1;
    s16 id;
    switch (kind) {
    case 0: limit = 30; break;
    case 1: limit = 80; break;
    }
    if (inventory != 0 && index >= 0 && index < limit) {
        switch (kind) {
        case 0: type = 1; break;
        case 1: type = 2; break;
        }
        if (menuRemaining(inventory, index, type) > 0) {
            id = inventory[index].id;
            switch (kind) {
            case 0:
                if (id >= 480 && id <= 509 && (lbl_802D8A2C[id - 480].flags & 1)) result = id;
                break;
            case 1:
                if (id >= 240 && id <= 319 && (lbl_802C7C34[id - 240].flags & 1)) result = id;
                break;
            }
        }
    }
    return result;
}

/* NON_MATCHING: sbMenuCommitInventoryChoice - pass 1: typed inventory selection and explicit six-argument commit call change allocation. */
#pragma dont_inline on
void sbMenuCommitInventoryChoice(s32 row, s32 column, s32 kind, const s8 *choices, s32 index)
{
    const MenuInventoryEntry *inventory = 0;
    MenuSnapshot *snapshot;
    s32 id = -1, type = -1;
    switch (kind) {
    case 0: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->special; break;
    case 1: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->inventory; break;
    }
    if (inventory != 0 && choices != 0 && index >= 0 && index < 6) id = sbMenuGetSelectableInventoryItemId(kind, inventory, choices[index]);
    if (id >= 0) {
        if (kind == 0) type = 1;
        else if (kind == 1) type = 2;
        if (type != -1) menuSetChoice(row, column, type, choices[index], -1, -1);
    }
}
#pragma dont_inline reset

/* NON_MATCHING: menuStepToNonEmptyInventoryKind - pass 1: structured two-category navigation changes loop and clamp registers. */
#pragma dont_inline on
s32 menuStepToNonEmptyInventoryKind(s32 selection, s32 direction)
{
    s32 step, i;
    if (selection < 0) selection = 1;
    if (selection > 1) selection = 0;
    step = -1;
    if (direction > -1) step = direction;
    if (step >= 1) step = 1;
    if (step != 0) {
        for (i = 0; i < 2; i++) {
            if (sbMenuCountSelectableInventoryEntries(selection) > 0) break;
            selection += step;
            if (selection < 0) selection = 1;
            if (selection > 1) selection = 0;
        }
    }
    return selection;
}
#pragma dont_inline reset

s32 sbMenuStepInventoryKindFromInput(s32 selection)
{
    u32 input = padButtonRepeatStates[lbl_8034757C].pressed;
    s32 step = 0;
    if (input & 1) step = -1;
    if (input & 2) step++;
    return menuStepToNonEmptyInventoryKind((s32)((u32)selection + (u32)step), step);
}

#pragma dont_inline on
s32 sbMenuGetInitialInventoryKind(void) { return menuStepToNonEmptyInventoryKind(0, 1); }
#pragma dont_inline reset

#pragma dont_inline on
s32 menuWrapPageIndex(s32 kind, s32 selection)
{
    s32 count = menuInventoryPageCount(kind);
    s32 result = selection;
    if (selection < 0) result = count - 1;
    if (result > count - 1) result = 0;
    return result;
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuStepInventoryPageFromInput - pass 1: explicit kind and selection return ABI changes direction scheduling. */
#pragma dont_inline on
s32 sbMenuStepInventoryPageFromInput(s32 kind, s32 selection)
{
    u32 input = padButtonRepeatStates[lbl_8034757C].pressed;
    s32 step = 0;
    if (input & 1) step = -1;
    if (input & 2) step++;
    return menuWrapPageIndex(kind, (s32)((u32)selection + (u32)step));
}
#pragma dont_inline reset

/* NON_MATCHING: menuInventoryHandleInput - pass 1: bounded typed inventory searches replace the original branch ladders. */
void menuInventoryHandleInput(MenuState *state)
{
    s32 step, item, i, page, kind;
    u32 input;
    if (state == 0) return;
    input = padButtonRepeatStates[lbl_8034757C].pressed;
    step = 0;
    if (input & 8) step = -1;
    if (input & 4) step++;
    item = menuWrapInventory(state->bytes[MENU_ITEM] + step);
    if (step != 0) {
        for (i = 0; i < 7 && item >= 0 && state->selection[item] < 0; i++) item = menuWrapInventory(item + step);
    }
    sbCommandListSetSelectedRow((s8)item);
    if (state->bytes[MENU_ITEM] != item) {
        state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1);
        sbCommandListSetCategoryCursorVisible(item < 0); sbCommandListSetPageControlsVisible(item >= 0); sndPlaySequence(15, 1, 0);
    } else if (item >= 0) {
        page = sbMenuStepInventoryPageFromInput(state->bytes[MENU_AUX], state->bytes[MENU_PAGE]);
        if (state->bytes[MENU_PAGE] != page) {
            state->bytes[MENU_PAGE] = page;
            menuFillInventoryPageChoices(state->selection, state->bytes[MENU_AUX], state->bytes[MENU_PAGE]);
            item = menuWrapInventory(state->bytes[MENU_ITEM]);
            for (i = 0; i < 7 && item >= 0 && state->selection[item] < 0; i++) item = menuWrapInventory(item - 1);
            sbCommandListSetSelectedRow((s8)item);
            menuPopulateItemListPage(state->bytes[MENU_AUX], state->bytes[MENU_PAGE], state->selection);
            state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 0);
        }
    } else {
        kind = sbMenuStepInventoryKindFromInput(state->bytes[MENU_AUX]);
        if (state->bytes[MENU_AUX] != kind) {
            state->bytes[MENU_AUX] = kind; state->bytes[MENU_PAGE] = 0;
            sbCommandListSetSelectedCategory((s8)((u8)state->bytes[MENU_AUX] + 6));
            menuFillInventoryPageChoices(state->selection, state->bytes[MENU_AUX], state->bytes[MENU_PAGE]);
            menuPopulateItemListPage(state->bytes[MENU_AUX], state->bytes[MENU_PAGE], state->selection);
            sndPlaySequence(15, 1, 0);
        }
    }
    state->bytes[MENU_ITEM] = item;
}

/* NON_MATCHING: menuFillInventoryPageChoices - Inventory paging loop and selection-fill scheduling still differ. */
#pragma dont_inline on
s32 menuFillInventoryPageChoices(s8 *choices, s8 kind, s8 page)
{
    MenuInventoryEntry *inventory = 0;
    MenuSnapshot *snapshot;
    s32 limit = 0, skip, index, count = 0, i;
    switch (kind) {
    case 0: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->special; break;
    case 1: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->inventory; break;
    }
    if (inventory != 0 && choices != 0) {
        switch (kind) {
        case 0: limit = 30; break;
        case 1: limit = 80; break;
        }
        skip = page * 6;
        for (index = 0; index < limit && skip > 0; index++) {
            if (sbMenuGetSelectableInventoryItemId(kind, inventory, index) >= 0) skip--;
        }
        for (; index < limit && count < 6; index++) {
            if (sbMenuGetSelectableInventoryItemId(kind, inventory, index) >= 0) choices[count++] = index;
        }
        for (i = count; i < 6; i++) choices[i] = -1;
    }
    return count;
}
#pragma dont_inline reset

/* NON_MATCHING: menuPopulateItemListPage - Inventory quantity helper expansion and array-fill register allocation still differ. */
#pragma dont_inline on
void menuPopulateItemListPage(s8 kind, s8 page, const s8 *choices)
{
    const u8 *text[6];
    s8 quantity[6], icons[6], enabled[6];
    s32 i, j, id, index, count, used, type, mask = 0;
    MenuInventoryEntry *inventory = 0;
    MenuSnapshot *snapshot;
    for (i = 0; i < 6; i++) { text[i] = 0; quantity[i] = -1; icons[i] = -1; enabled[i] = 0; }
    switch (kind) {
    case 0: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->special; break;
    case 1: snapshot = sbMenuGetSnapshot(); if (snapshot != 0) inventory = snapshot->inventory; break;
    }
    if (inventory != 0) {
        for (i = 0; i < 6; i++) {
            index = choices[i]; id = sbMenuGetSelectableInventoryItemId(kind, inventory, index);
            if (id >= 0) {
                switch (kind) {
                case 0: text[i] = (const u8 *)&lbl_802D8A2C[id - 0x1E0]; break;
                case 1: text[i] = (const u8 *)&lbl_802C7C34[id - 0xF0]; break;
                }
                icons[i] = -1;
                switch (kind) {
                case 0: icons[i] = 6; break;
                case 1: icons[i] = 7; break;
                }
                used = 0; count = menuPartyCount(); type = -1;
                switch (kind) {
                case 0: type = 1; break;
                case 1: type = 2; break;
                }
                if (count > 0 && count <= 4) {
                    for (j = 0; j < count; j++) {
                        if (lbl_80308E90.rows[j + 4].choices[0] == type && lbl_80308E90.rows[j + 4].choices[2] == index) used++;
                    }
                }
                quantity[i] = (s8)inventory[index].quantity - used;
                enabled[i] = 1;
            }
        }
    }
    for (i = 5; i >= 0; i--) mask = (mask << 1) | enabled[i];
    sbCommandListSetRowText(text); sbCommandListSetRowValues(quantity); sbCommandListSetRowIcons(icons); sbCommandListSetEnabledRows((s8)mask);
    sbCommandListSetPageCount((s8)menuInventoryPageCount(kind)); sbCommandListSetPageIndex(page);
}
#pragma dont_inline reset

/* NON_MATCHING: menuInventoryPageCount - Inventory scan pointer and loop register allocation still differ. */
s32 menuInventoryPageCount(s32 kind)
{
    s32 count = 0;
    s32 pages = 1;
    switch (kind) {
    case 0: count = menuInventoryCount(0); break;
    case 1: count = menuInventoryCount(1); break;
    }
    if (count != 0) pages = (count + 5) / 6;
    return pages;
}

/* NON_MATCHING: sbMenuCountSelectableInventoryEntries - Inventory scan pointer and loop register allocation still differ. */
s32 sbMenuCountSelectableInventoryEntries(s32 kind)
{
    s32 count = 0;
    switch (kind) {
    case 0: count = menuInventoryCount(0); break;
    case 1: count = menuInventoryCount(1); break;
    }
    return count;
}

/* NON_MATCHING: sbMenuGetInventoryCategoryMask - pass 1: typed availability scans and explicit category flags change code layout. */
s32 sbMenuGetInventoryCategoryMask(void)
{
    s32 flags = menuInventoryCount(1) > 0 ? 0x80 : 0;
    if (menuInventoryCount(0) > 0) flags |= 0x40;
    return flags;
}

/* NON_MATCHING: sbMenuShowInventoryList - pass 1: explicit sign tests and typed controller arguments change register scheduling. */
void sbMenuShowInventoryList(s8 kind, s8 page, s8 item, const s8 *choices)
{
    sbCommandListSetMode(1); sbCommandListSetSelectedRow(item); sbCommandListSetCategoryMask(sbMenuGetInventoryCategoryMask());
    sbCommandListSetSelectedCategory((s8)(kind + 6));
    sbCommandListSetCategoryCursorVisible(item < 0); sbCommandListSetPageControlsVisible(item >= 0);
    menuPopulateItemListPage(kind, page, choices); sbCommandListSetHidden(0);
}

/* NON_MATCHING: sbMenuUpdateInventorySelection - Inventory-controller helper expansion and branch layout still differ. */
#pragma dont_inline on
s32 sbMenuUpdateInventorySelection(MenuState *state)
{
    s32 result = 0, id, kind, type, icon;
    const u8 *text;
    u32 input;
    switch (state->bytes[MENU_PHASE]) {
    case 0:
        state->bytes[MENU_AUX] = sbMenuGetInitialInventoryKind(); state->bytes[MENU_PAGE] = 0;
        state->bytes[MENU_ITEM] = -1; state->bytes[MENU_PHASE] = 1;
        /* fallthrough */
    case 1:
        menuFillInventoryPageChoices(state->selection, state->bytes[MENU_AUX], state->bytes[MENU_PAGE]);
        sbMenuShowInventoryList(state->bytes[MENU_AUX], state->bytes[MENU_PAGE], state->bytes[MENU_ITEM], state->selection);
        sbHudMenuSetSelectedColumn(-1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); state->bytes[MENU_PHASE] = 2;
        /* fallthrough */
    case 2:
        menuInventoryHandleInput(state); input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            sbCommandListSetHidden(1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); result = 1;
        } else if (input & 0x100) {
            if (menuInventoryChoice(state) < 0) sndPlaySequence(15, 1, 3);
            else {
                state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sbCommandGridSetCursorHidden(0); sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 4;
            }
        } else if (input & 0x400) {
            if (state->bytes[MENU_ITEM] >= 0 && menuInventoryChoice(state) >= 0) {
                if (state != 0) {
                    kind = state->bytes[MENU_AUX]; id = menuInventoryChoice(state); text = 0;
                    if (id >= 0) {
                        switch (kind) {
                        case 0: text = lbl_802F7190[id - 0x1E0]; break;
                        case 1: text = lbl_802F6DD0[id - 0xF0]; break;
                        }
                    }
                    sbHudMessageSetPosition(state->bytes[MENU_ITEM] >= 3);
                    if (text == 0) text = lbl_8034A690;
                    sbHudMessageSetText(text);
                }
                state->bytes[MENU_CHANGED] = 1; sbHudMessageSetHidden(0); sndPlaySequence(15, 1, 6); state->bytes[MENU_PHASE] = 3;
            }
        }
        break;
    case 3:
        if (lbl_80311A60[0]->unk8 & 0xF0F) {
            state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 2;
        }
        break;
    case 4:
        kind = state->bytes[MENU_AUX]; type = -1;
        switch (kind) {
        case 0: type = 1; break;
        case 1: type = 2; break;
        }
        state->bytes[MENU_FIRST] = menuFirstColumn(state->bytes[MENU_ROW], type, 0); state->bytes[MENU_PHASE] = 5;
        /* fallthrough */
    case 5:
        kind = state->bytes[MENU_AUX]; type = -1;
        switch (kind) {
        case 0: type = 1; break;
        case 1: type = 2; break;
        }
        icon = -1;
        switch (kind) {
        case 0: icon = 9; break;
        case 1: icon = 10; break;
        }
        state->bytes[MENU_FIRST] = menuMoveColumnCursor(state->bytes[MENU_FIRST], state->bytes[MENU_ROW], type, 0, icon);
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) {
            menuCancelColumn(state); sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); sndPlaySequence(15, 1, 7); state->bytes[MENU_PHASE] = 1;
        } else if (input & 0x100) {
            if (menuInventoryChoice(state) < 0) sndPlaySequence(15, 1, 3);
            else {
                sbMenuCommitInventoryChoice(state->bytes[MENU_ROW], state->bytes[MENU_FIRST], state->bytes[MENU_AUX], state->selection, state->bytes[MENU_ITEM]);
                sbHudMenuSetSelectedColumn(-1); sbCommandGridSetCursorHidden(1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1);
                sndPlaySequence(15, 1, 2); state->bytes[MENU_PHASE] = 6;
            }
        }
        break;
    case 6:
        sbCommandListSetHidden(1); state->bytes[MENU_CHANGED] = 0; sbHudMessageSetHidden(1); result = 2;
        break;
    }
    return result;
}
#pragma dont_inline reset

s32 sbMenuInitInventorySelection(s8 *state) { state[1] = 0; return 2; }

void sbMenuCommitEscapeChoice(s32 row, s32 column) { menuSetChoice(row, column, 0, -1, -1, -1); }

s32 sbMenuUpdateEscapeSelection(const s8 *state)
{
    s32 result = 0;
    switch (state[1]) {
    case 0: result = 1; break;
    case 1: result = 2; break;
    }
    return result;
}

s32 sbMenuInitEscapeSelection(s8 *state) { state[1] = 0; return 2; }

/* NON_MATCHING: sbMenuClearNonWeaponChoice - pass 1: bounded typed row indexing changes address calculation. */
void sbMenuClearNonWeaponChoice(s32 row)
{
    MenuSelectionRow *entry;
    if (row < -4 || row >= 4) return;
    entry = &lbl_80308E90.rows[row + 4];
    entry->choices[0] = -1;
    entry->choices[1] = -1;
    entry->choices[2] = -1;
    entry->choices[3] = -1;
    entry->choices[4] = -1;
}

/* NON_MATCHING: sbMenuUndoCurrentMemberChoice - pass 1: typed state/refund fields and explicit callback column argument change allocation. */
void sbMenuUndoCurrentMemberChoice(MenuState *state)
{
    s32 count = menuPartyCount();
    s32 found = count, columns, column, layer, row, type;
    void (*callback)(s32);
    sbCommandGridCellUpdate update;
    if (count > 0 && count <= 4) {
        for (found = 0; found < count; found++) {
            if (state->bytes[2] == lbl_80308E90.rows[found + 4].choices[1]) break;
        }
    }
    if (found < count) {
        type = lbl_80308E90.rows[found + 4].choices[0];
        if (type >= 0 && type < 8) {
            callback = lbl_802E5C00[type];
            if (callback != 0) callback(found);
        }
        if (state != 0) {
            state->values[0] += state->values[state->bytes[2] + 1];
            state->values[state->bytes[2] + 1] = 0;
            sbSpiritGaugeSetTarget(state->values[0]);
        }
    }
    columns = menuPartyCount() * 2;
    row = state->bytes[2];
    for (column = 0; column < columns; column++) {
        for (layer = 0; layer < 4; layer++) {
            update.column = column; update.row = row; update.layer = layer; update.highlight = -1; update.icon = -1;
            sbCommandGridUpdateCell(&update);
        }
    }
    sbMenuRefreshUnassignedGridCells();
    sbMenuDrawCarriedWeaponIcons(state->bytes[2], count);
}

/* NON_MATCHING: menuUpdateCommandEnableMask - pass 1: typed party and ability queries replace inline validation ladders. */
void menuUpdateCommandEnableMask(s8 row, s16 budget)
{
    s32 mask = 255, count, column, category, available;
    MenuPartyMember *member;
    u8 spells[6];
    if (!(!(lbl_80310B3C.flags & 0x80000000) && row >= 0 && row < 4 && sbMenuGetSnapshot()->party[row] == 0)) mask &= ~1;
    count = menuPartyCount();
    for (column = 0; column < count && !menuCanAssignChoiceToColumn(column, row, 3, 0, count); column++) {}
    if (column >= count) mask &= 1;
    else {
        if (menuHasAnyInventory() == 0) mask &= ~2;
        if (budget < 0) mask &= ~4;
        member = row >= 0 && row < 4 ? &sbMenuGetSnapshot()->members[row] : 0;
        available = 0;
        if (member != 0) {
            for (category = 0; category < 6; category++) {
                if (sbMenuGetSortedSpellsByCategory(spells, member, category) > 0) { available = 1; break; }
            }
        }
        if (!available || member == 0 || (s8)member->selected < 1) mask &= ~16;
        if (sbMenuCanAffordSpecialWeapon(budget) == 0) mask &= ~64;
    }
    sbCommandRingSetEnabledMask((s8)mask);
}

/* NON_MATCHING: sbMenuDrawCarriedWeaponIcons - pass 1: typed icon updates and predecessor-object access replace indexed unrolled bodies. */
void sbMenuDrawCarriedWeaponIcons(s32 row, s32 count)
{
    s32 i, action, type, last, icon, column;
    MenuActor *actor;
    MenuSelectionRow *choice;
    sbCommandGridCellUpdate update;
    for (i = -count; i < 0; i++) {
        if (i < -4) choice = &lbl_80308E30.tail.rows[i + 8];
        else choice = &lbl_80308E90.rows[i + 4];
        if (choice->choices[0] == 4 && row == choice->choices[1]) {
            action = choice->choices[2];
            actor = &sbMenuGetSnapshot()->actor;
            type = 4;
            if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) type = actor->actions[action].type;
            last = choice->choices[4];
            switch (type) {
            case 1:
                if (last < 0) break;
                switch (last) {
                case 0: icon = 22; break;
                case 1: icon = 23; break;
                case 2: icon = 24; break;
                default: icon = 22; break;
                }
                update.column = 0; update.row = row; update.layer = 2; update.highlight = 2; update.icon = icon;
                sbCommandGridUpdateCell(&update);
                for (column = 1; column <= last; column++) sbCommandGridSetCellHighlight((s8)column, (s8)row, 2);
                break;
            case 2:
                if (last >= 0) {
                    update.column = last; update.row = row; update.layer = 2; update.highlight = 2; update.icon = 12;
                    sbCommandGridUpdateCell(&update);
                }
                break;
            }
        }
    }
}

/* NON_MATCHING: sbMenuGetWeaponCoverageFlags - pass 1: typed row iteration and action validation change helper inlining. */
#pragma dont_inline on
s32 sbMenuGetWeaponCoverageFlags(s32 column, s32 row, s32 count)
{
    s32 limit = column;
    s32 result = 0;
    s32 i, action, type;
    MenuSelectionRow *choice;
    MenuActor *actor;
    if (column > count) limit = count;
    /* [V] Callers supply a party count in 0..4. Columns span -count..limit. */
    choice = &lbl_80308E90.rows[4 - count];
    for (i = -count; i < limit; i++, choice++) {
        if (choice->choices[0] == 4 && choice->choices[1] == row) {
            action = choice->choices[2];
            actor = &sbMenuGetSnapshot()->actor;
            type = 4;
            if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) type = actor->actions[action].type;
            switch (type) {
            case 1: if (column <= choice->choices[4]) result |= 4; break;
            case 2: if (column == choice->choices[4]) result |= 8; break;
            }
        }
    }
    return result;
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuGetCommandCellFlags - pass 1: typed row lookup and conflict-helper inlining change branch allocation. */
#pragma dont_inline on
s32 sbMenuGetCommandCellFlags(s32 column, s32 row)
{
    s32 count = menuPartyCount();
    s32 result = 0;
    MenuSelectionRow *choice;
    if (column >= 0 && column < count) {
        choice = &lbl_80308E90.rows[column + 4];
        if (choice->choices[0] != -1 && row == choice->choices[1]) return 1;
    }
    if (column >= 0 && column < count && lbl_80308E90.rows[column + 4].choices[0] != -1) result = 2;
    else if (column >= count) result = 0x10;
    return result | sbMenuGetWeaponCoverageFlags(column, row, count);
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuMarkWeaponRangeConflicts - pass 1: typed range and pending-row loops change helper inlining and registers. */
void sbMenuMarkWeaponRangeConflicts(s8 action, s8 first, s8 row, s16 budget)
{
    s32 last = menuPartyCount() * 2 - 1, range = -1, type = 4, count, candidate, partyLast, i;
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) type = actor->actions[action].type;
    switch (type) {
    case 1: last = sbMenuStepWeaponBurstEndColumn(action, first, last, 0, budget); break;
    case 2:
        actor = &sbMenuGetSnapshot()->actor;
        if (actor != 0 && action >= 0 && action < 5 && actor->actions[action].type >= 0) range = actor->actions[action].flags;
        count = menuPartyCount() * 2;
        if (first + 1 >= 0 && range - 1 >= 0 && count > 0) {
            candidate = count - 1;
            if (range + first < candidate) candidate = range + first;
            if ((last < 0 ? 0 : last) < candidate) candidate = last < 0 ? 0 : last;
            if (candidate >= first + 1 && candidate < count) last = candidate;
        }
        break;
    }
    partyLast = menuPartyCount() - 1;
    if (last < partyLast) partyLast = last;
    for (i = first + 1; i <= partyLast; i++) {
        if (lbl_80308E90.rows[i + 4].choices[0] != -1 && lbl_80308E90.rows[i + 4].choices[1] != row) sbCommandGridSetBaseIcon((s8)i, row, 17);
    }
    for (; i <= last; i++) sbCommandGridSetBaseIcon((s8)i, row, 17);
}

/* NON_MATCHING: sbMenuRefreshUnassignedGridCells - pass 1: bounded typed grid loops replace repeated inline party counts. */
void sbMenuRefreshUnassignedGridCells(void)
{
    s32 count = menuPartyCount();
    s32 columns = menuPartyCount() * 2;
    s32 lastRow = menuPartyCount() - 1;
    s32 column, row;
    MenuSelectionRow *choice = &lbl_80308E90.rows[4];
    for (column = 0; column < count; column++, choice++) {
        if (choice->choices[0] == -1) {
            for (row = 0; row <= lastRow; row++) {
                if (!(sbMenuGetCommandCellFlags(column, row) & 3)) sbCommandGridSetBaseIcon((s8)column, (s8)row, -1);
            }
        }
    }
    for (; column < columns; column++) {
        for (row = 0; row <= lastRow; row++) {
            if (!(sbMenuGetCommandCellFlags(column, row) & 3)) sbCommandGridSetBaseIcon((s8)column, (s8)row, -1);
        }
    }
    sbMenuDrawUnavailableGridCells();
}

/* NON_MATCHING: sbMenuDrawUnavailableGridCells - pass 1: structured grid availability masks replace repeated branch ladders. */
void sbMenuDrawUnavailableGridCells(void)
{
    s32 count = menuPartyCount();
    s32 columns = menuPartyCount() * 2;
    s32 lastRow = menuPartyCount() - 1;
    s32 column, row, flags;
    MenuSelectionRow *choice = &lbl_80308E90.rows[4];
    for (column = 0; column < count; column++, choice++) {
        if (choice->choices[0] != -1) {
            for (row = 0; row <= lastRow; row++) {
                flags = sbMenuGetCommandCellFlags(column, row);
                if (flags & 0x12) {
                    if (!(flags & 0xC)) sbCommandGridSetBaseIcon((s8)column, (s8)row, 16);
                    else sbCommandGridSetBaseIcon((s8)column, (s8)row, 17);
                }
            }
        }
    }
    for (; column < columns; column++) {
        for (row = 0; row <= lastRow; row++) {
            flags = sbMenuGetCommandCellFlags(column, row);
            if (flags & 0x12) {
                if (!(flags & 0xC)) sbCommandGridSetBaseIcon((s8)column, (s8)row, 16);
                else sbCommandGridSetBaseIcon((s8)column, (s8)row, 17);
            }
        }
    }
}

/* NON_MATCHING: menuResetIconGrid - pass 2: final row loop uses r31 instead of r30 after bounded permuter and three manual allocation attempts. */
#pragma dont_inline on
void menuResetIconGrid(s32 columns, s32 rows)
{
    sbCommandGridCellUpdate update;
    s32 column, layer, row;
    sbCommandGridSetPartyCount((s8)rows);
    for (row = 0; row < rows; row++) {
        for (column = 0; column < columns; column++) {
            for (layer = 0; layer < 4; layer++) {
                update.column = column; update.row = row; update.layer = layer; update.highlight = -1; update.icon = -1;
                sbCommandGridUpdateCell(&update);
            }
        }
    }
    sbMenuRefreshUnassignedGridCells();
    for (column = 0; column < rows; column++) sbMenuDrawCarriedWeaponIcons(column, columns);
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuShowCommandGrid - pass 1: typed party buffer and grid helper inlining change initialization allocation. */
void sbMenuShowCommandGrid(s32 selected)
{
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    s32 columns = menuPartyCount() * 2;
    s32 rows = menuPartyCount();
    s8 party[4];
    menuResetIconGrid(columns, rows);
    if (snapshot != 0) {
        menuSnapshotCopyParty(party);
        sbCommandGridSetCharacters(party);
    }
    sbCommandGridSetSelectedRow((s8)selected);
    sbCommandGridSetCursorRow((s8)selected);
    sbCommandGridSetCursorHidden(1);
    sbCommandGridSetHidden(0);
}

/* NON_MATCHING: sbMenuBuildTurnHudSlotArrays - pass 1: typed option iteration changes loop and null-test registers. */
void sbMenuBuildTurnHudSlotArrays(const MenuOption *options, s32 count, u32 *types, s32 *values)
{
    s32 i;
    s32 upgraded;
    MenuSnapshot *snapshot;
    if (options == 0 || types == 0 || values == 0 || count <= 0 || count > 8) return;
    for (i = 0; i < count; i++, options++, types++, values++) {
        if (options->type == 2) {
            upgraded = 0;
            snapshot = sbMenuGetSnapshot();
            if (&snapshot->actor != 0 && snapshot->actor.id >= 2) upgraded = 1;
            if (upgraded != 0) *types = 3;
            else *types = 2;
        } else {
            *types = options->type;
        }
        *values = options->value;
    }
}

/* NON_MATCHING: sbMenuShowMemberCommandScreen - pass 1: typed snapshot fields and bounded feature counting change setup allocation. */
#pragma dont_inline on
void sbMenuShowMemberCommandScreen(MenuState *state)
{
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    MenuActor *actor;
    s32 row = state->bytes[MENU_ROW], budget = state->values[0], count, i;
    s32 icons[3];
    sbSpiritGaugeSetMaximum(snapshot->stat6); sbSpiritGaugeSetCurrent(budget); sbSpiritGaugeSetTarget(budget);
    sbSpiritGaugeSetIconAnimationMode(1); sbSpiritGaugeSetHidden(0); sbCommandRingSetSelectionFlash(0); sbCommandRingResetSelection();
    actor = &sbMenuGetSnapshot()->actor; count = 0;
    if (actor != 0 && actor->id >= 2) {
        for (i = 0; i < 22; i++) if (sbMenuGetSnapshot()->actor.flags & (1U << i)) count++;
    }
    sbCommandRingSetSlot7Visible(count > 0);
    actor = &sbMenuGetSnapshot()->actor;
    sbCommandRingSetSlot6Visible(actor != 0 && actor->actions[4].type >= 0 && actor->actions[4].type == 3);
    actor = &sbMenuGetSnapshot()->actor; sbCommandRingSetShipVariant(actor != 0 && actor->id >= 2);
    menuUpdateCommandEnableMask((s8)row, (s16)budget);
    sbCommandRingSetHidden(0); sbCommandListSetHidden(1); sbHudMessageSetHidden(1); sbMenuShowCommandGrid(row);
    sbMenuStatusSetCharacter(snapshot->members[row].character);
    sbMenuStatusSetLevel(snapshot->members[row].unknownC);
    sbMenuStatusSetCurrentMp((s8)snapshot->members[row].selected);
    sbMenuStatusSetMaxMp((s8)snapshot->members[row].unknownD);
    sbMenuStatusSetCurrentHp(snapshot->actor.current); sbMenuStatusSetMaxHp(snapshot->actor.maximum);
    sbMenuStatusSetShipName((const u8 *)&snapshot->actor);
    icons[0] = -1; icons[1] = -1; icons[2] = -1;
    if (sbIsShipStatusActive(0, 0, 3)) icons[0] = 0;
    if (sbIsShipStatusActive(0, 0, 8)) icons[0] = 1;
    if (sbIsShipStatusActive(0, 0, 2)) icons[1] = 2;
    if (sbIsShipStatusActive(0, 0, 12)) icons[2] = 3;
    sbMenuStatusSetIcons(icons); sbMenuStatusSetCommand(17); sbMenuStatusSetHidden(0);
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuIsSpecialWeaponAvailable - pass 1: structured special-action and pending-choice searches change inlining. */
s32 sbMenuIsSpecialWeaponAvailable(void)
{
    MenuActor *actor;
    s32 count = menuPartyCount(), found = -1, partyCount, i;
    if (!menuSpecialAction()) return 0;
    actor = &sbMenuGetSnapshot()->actor;
    if (actor == 0 || actor->actions[4].type < 0) return 0;
    partyCount = menuPartyCount();
    if (partyCount > 0 && partyCount <= 4 && partyCount - 1 < 4) {
        for (found = 0; found < partyCount; found++) {
            if (lbl_80308E90.rows[found + 4].choices[0] == 4 &&
                lbl_80308E90.rows[found + 4].choices[2] == 4) break;
        }
    }
    if (!(found >= 0 && found == partyCount)) return 0;
    for (i = 0; i < count; i++) {
        partyCount = menuPartyCount();
        if (i >= 0 && i < partyCount && sbGetSceneMenuOptions()[i].type == 2) return 1;
    }
    return 0;
}

/* NON_MATCHING: sbMenuCanAffordSpecialWeapon - pass 1: typed special-action cost and eligibility helper change allocation. */
#pragma dont_inline on
BOOL sbMenuCanAffordSpecialWeapon(s32 budget)
{
    s32 cost = 100;
    MenuSnapshot *snapshot;
    MenuActor *actor;
    MenuAction *action;
    if (sbMenuIsSpecialWeaponAvailable() == 0) return 0;
    snapshot = sbMenuGetSnapshot();
    actor = &snapshot->actor;
    if (actor != 0 && actor->actions[4].type >= 0) {
        action = &snapshot->actor.actions[4];
        if (action != 0) cost = action->element + action->tail.bytes[0];
    }
    return budget >= cost;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 menuHasAnyInventory(void)
{
    s32 result = 0;
    s32 i;
    for (i = 0; i < 2; i++) {
        if (sbMenuCountSelectableInventoryEntries(i) > 0) { result = 1; break; }
    }
    return result;
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuClampCommandKind - pass 1: structured feature count and special-action tests change clamp allocation. */
s32 sbMenuClampCommandKind(s32 selection, s32 direction)
{
    MenuActor *actor = &sbMenuGetSnapshot()->actor;
    s32 i, count = 0, maximum, step;
    if (actor != 0 && actor->id >= 2) {
        for (i = 0; i < 22; i++) if (menuHasFeature(i)) count++;
    }
    if (count > 0) maximum = 7;
    else if (menuSpecialAction()) maximum = 6;
    else maximum = 5;
    step = -1;
    if (direction > -1) step = direction;
    if (step >= 1) step = 1;
    if (selection < 0) selection = 0;
    if (selection >= maximum) selection = maximum;
    if (step != 0 && selection == 6 && !menuSpecialAction()) selection += step;
    if (selection < 0) selection = 0;
    if (selection < maximum) maximum = selection;
    return maximum;
}

/* NON_MATCHING: sbMenuStepCommandKindFromInput - pass 1: explicit direction argument preserves the actual two-argument callee ABI. */
#pragma dont_inline on
s32 sbMenuStepCommandKindFromInput(s32 selection)
{
    u32 input = padButtonRepeatStates[lbl_8034757C].pressed;
    s32 step = 0;
    if (input & 8) step = -1;
    if (input & 4) step++;
    if (step == 0) {
        if (input & 1) step = -1;
        if (input & 2) step++;
    }
    return sbMenuClampCommandKind((s32)((u32)selection + (u32)step), step);
}
#pragma dont_inline reset

/* NON_MATCHING: sbMenuHandleCommandRingInput - pass 1: typed feature and action tests replace repeated inline queries. */
s8 sbMenuHandleCommandRingInput(MenuState *state)
{
    s32 previousKind, limit, i, count;
    MenuActor *actor;
    u32 input;
    s8 result = 9;
    if (sbCommandRingIsAnimating() != 0) return result;
    previousKind = state->bytes[MENU_KIND];
    state->bytes[MENU_KIND] = sbMenuStepCommandKindFromInput(previousKind);
    if (state->bytes[MENU_KIND] != previousKind) {
        sbCommandRingSetSelectionStep((s8)(previousKind - state->bytes[MENU_KIND]));
        sbCommandRingSetAnimationState(3); state->bytes[MENU_TRANSITION] = 1;
        sndPlaySequence(15, 1, 15);
    } else {
        actor = &sbMenuGetSnapshot()->actor;
        count = 0;
        if (actor != 0 && actor->id >= 2) {
            for (i = 0; i < 22; i++) if (sbMenuGetSnapshot()->actor.flags & (1U << i)) count++;
        }
        if (count > 0) limit = 7;
        else {
            actor = &sbMenuGetSnapshot()->actor;
            limit = actor != 0 && actor->actions[4].type >= 0 && actor->actions[4].type == 3 ? 6 : 5;
        }
        if ((u8)state->bytes[MENU_TRANSITION] == 1 &&
            (state->bytes[MENU_KIND] == 0 || limit == state->bytes[MENU_KIND] || !(lbl_80311A60[0]->unk0 & 15))) {
            sbCommandRingSetSelectionFlash(1); state->bytes[MENU_TRANSITION] = 0;
        }
        input = lbl_80311A60[0]->unk8;
        if (input & 0x200) result = 8;
        else if (input & 0x100) result = state->bytes[MENU_KIND];
    }
    return result;
}

void sbMenuSelectPreviousMember(MenuState *state)
{
    if (state != 0 && state->bytes[2] > 0) {
        state->bytes[2]--;
        sbMenuUndoCurrentMemberChoice(state);
        sndPlaySequence(15, 1, 7);
    }
}
