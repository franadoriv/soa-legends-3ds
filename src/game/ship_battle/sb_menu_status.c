#include "game/ship_battle/sb_menu_status.h"
#include "game/memory.h"
#include "game/controller.h"
#include "game/ship_battle/sb_command_grid.h"
#include "game/ship_battle/sb_command_list.h"
#include "game/ship_battle/sb_command_ring.h"
#include "game/system/game_state.h"
#ifdef PORT_GUEST
#include "port_cheats.h"
#include "port_naval.h"
#endif
/* The shared inventory entry counts with a signed byte; this file reads and writes the count as an
 * unsigned one. */
#define COUNT_BYTE(entry) (*(u8 *)&(entry).count)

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



MenuStatusTask *sbMenuStatusTaskSlots[2];
MenuActor sbMenuEnemyShipStats[4];
MenuSnapshot sbMenuSnapshot;

void sbMenuStatusSetIcons(const s32 *icons)
{
    if (STATUS != 0) {
        STATUS->work->icons[0] = icons[0];
        STATUS->work->icons[1] = icons[1];
        STATUS->work->icons[2] = icons[2];
    }
}

void sbMenuStatusSetShipName(const u8 *text) { if (STATUS != 0) STATUS->work->text = text; }

void sbMenuStatusSetMaxHp(s32 maxHp) { if (STATUS != 0) STATUS->work->maximum = maxHp; }

void sbMenuStatusSetCurrentHp(s32 currentHp) { if (STATUS != 0) STATUS->work->current = currentHp; }

void sbMenuStatusSetMaxMp(s32 maxMp) { if (STATUS != 0) STATUS->work->right = maxMp; }

void sbMenuStatusSetCurrentMp(s32 currentMp) { if (STATUS != 0) STATUS->work->left = currentMp; }

void sbMenuStatusSetLevel(s8 level) { if (STATUS != 0) STATUS->work->number = level; }

void sbMenuStatusSetCharacter(s8 characterId) { if (STATUS != 0) STATUS->work->mode = characterId; }

void sbMenuStatusSetCommand(s8 command) { if (STATUS != 0) STATUS->work->command = command; }

void sbMenuStatusSetHidden(s8 hidden) { if (STATUS != 0) STATUS->work->hidden = hidden; }

void sbMenuStatusRequestDestroy(void) { STATUS->status = 2; }

void sbMenuStatusCreateTask(void)
{
    STATUS = (MenuStatusTask *)taskCreateAfterCurrent(lbl_803475A8, sbMenuStatusTaskUpdate);
    STATUS->work = fn_801E1C7C(0x28);
    if (STATUS != 0) STATUS->work->hidden = 1;
}

/* NON_MATCHING: sbMenuStatusTaskUpdate - pass 1: status initialization temporaries and nested command branches retain different allocation. */
void sbMenuStatusTaskUpdate(UnkTask *task)
{
    s32 icons[3];
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        STATUS->images = fn_801E1C7C(0x2C);
        STATUS->images[0] = spriteImageArchiveGetImage(lbl_80346EFC, 0);
        STATUS->images[1] = spriteImageArchiveGetImage(lbl_80346EFC, 8);
        STATUS->images[2] = spriteImageArchiveGetImage(lbl_80346EFC, 2);
        STATUS->images[3] = spriteImageArchiveGetImage(lbl_80346EFC, 14);
        STATUS->images[4] = spriteImageArchiveGetImage(lbl_80346EFC, 16);
        STATUS->images[5] = spriteImageArchiveGetImage(lbl_80346EFC, 15);
        STATUS->images[6] = spriteImageArchiveGetImage(lbl_80346EFC, 20);
        STATUS->images[7] = spriteImageArchiveGetImage(lbl_80346EFC, 1);
        STATUS->images[8] = spriteImageArchiveGetImage(lbl_80346EFC, 19);
        STATUS->images[9] = spriteImageArchiveGetImage(lbl_80346EFC, 17);
        STATUS->images[10] = spriteImageArchiveGetImage(lbl_80346EFC, 18);
        STATUS->work->mode = 0;
        STATUS->work->unknown3 = 0;
        STATUS->work->number = 10;
        STATUS->work->left = 7;
        STATUS->work->right = 7;
        STATUS->work->current = 60000;
        STATUS->work->maximum = 100000;
        if (STATUS != 0) STATUS->work->text = 0;
        icons[0] = 0;
        icons[1] = 2;
        icons[2] = 3;
        if (STATUS != 0) {
            STATUS->work->icons[0] = icons[0];
            STATUS->work->icons[1] = icons[1];
            STATUS->work->icons[2] = icons[2];
        }
        task->unk19[0] = 1;
        break;
    case 1:
        switch (STATUS->work->command) {
        case 0: break;
        case 17:
            sbMenuStatusRefreshCharacterImages();
            if (STATUS != 0) STATUS->work->command = 0;
            break;
        }
        if (STATUS->work->hidden == 0) {
            sbMenuStatusDrawImagesAndHpGauge();
            sbMenuStatusDrawValuesAndName();
            sbMenuStatusDrawConditionIcons();
        }
        break;
    case 2:
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
}

void sbMenuStatusRefreshCharacterImages(void)
{
    MenuImage *first, *second;
    switch (STATUS->work->mode) {
    case 0: first = spriteImageArchiveGetImage(lbl_80346EFC, 8); second = spriteImageArchiveGetImage(lbl_80346EFC, 2); break;
    case 1: first = spriteImageArchiveGetImage(lbl_80346EFC, 9); second = spriteImageArchiveGetImage(lbl_80346EFC, 3); break;
    case 2: first = spriteImageArchiveGetImage(lbl_80346EFC, 10); second = spriteImageArchiveGetImage(lbl_80346EFC, 4); break;
    case 3: first = spriteImageArchiveGetImage(lbl_80346EFC, 11); second = spriteImageArchiveGetImage(lbl_80346EFC, 5); break;
    case 4: first = spriteImageArchiveGetImage(lbl_80346EFC, 12); second = spriteImageArchiveGetImage(lbl_80346EFC, 6); break;
    case 5: first = spriteImageArchiveGetImage(lbl_80346EFC, 13); second = spriteImageArchiveGetImage(lbl_80346EFC, 7); break;
    default: first = spriteImageArchiveGetImage(lbl_80346EFC, 8); second = spriteImageArchiveGetImage(lbl_80346EFC, 2); break;
    }
    STATUS->images[1] = first;
    STATUS->images[2] = second;
    STATUS->images[3]->material->color = 0xFF808080;
}

void sbMenuStatusDrawConditionIcons(void)
{
    s32 x;
    s32 iconIndex;
    MenuDraw draw;
    x = 134;
    for (iconIndex = 0; iconIndex < 3; iconIndex++, x += 28) {
        draw.image = 0;
        switch (STATUS->work->icons[iconIndex]) {
        case 0: draw.image = spriteImageArchiveGetImage(lbl_80346EFC, 31); break;
        case 1: draw.image = spriteImageArchiveGetImage(lbl_80346EFC, 32); break;
        case 2: draw.image = spriteImageArchiveGetImage(lbl_80346EFC, 33); break;
        case 3: draw.image = spriteImageArchiveGetImage(lbl_80346EFC, 34); break;
        }
        if (draw.image != 0) {
            draw.image->x = (f32)x;
            draw.image->y = 258.0f;
            draw.depth = -1.298f;
            draw.scale = 1.0f;
            draw.mode = 0;
            draw.tint = 0;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
            sbHudDrawStatusImage(&draw);
        }
    }
}

/* NON_MATCHING: sbMenuStatusDrawValuesAndName - pass 1: typed number records retain different stack allocation. */
void sbMenuStatusDrawValuesAndName(void)
{
    MenuNumber number;
    f32 previousTextPriority;
    number.x = 55;
    number.y = 198;
    number.value = STATUS->work->number;
    number.depth = -1.2989999f;
    number.scale = 1.0f;
    number.color = 0xFFC8C8C8;
    menuDrawNumber(&number, 12);
    number.x = 112;
    number.y = 198;
    number.value = STATUS->work->left;
    number.depth = -1.2989999f;
    number.scale = 1.0f;
    number.color = 0xFFC8C8C8;
    menuDrawNumber(&number, 12);
    number.x = 148;
    number.y = 198;
    number.value = STATUS->work->right;
    number.depth = -1.2989999f;
    number.scale = 1.0f;
    number.color = 0xFFC8C8C8;
    menuDrawNumber(&number, 12);
    number.x = 103;
    number.y = 255;
    number.value = STATUS->work->current;
    number.depth = -1.2989999f;
    number.scale = 1.0f;
    number.color = 0xFFC8C8C8;
    menuDrawNumber(&number, 12);
    if (STATUS->work->text != 0) {
        previousTextPriority = textGetPriority();
        textSetPriority(-1.2989999f);
        textPushColor();
        textSetColor(0xFFC8C8C8);
        textQueueString(21, 225, STATUS->work->text);
        textPopColor(1);
        textSetPriority(previousTextPriority);
    }
}

/* NON_MATCHING: sbMenuStatusDrawImagesAndHpGauge - Color-path scheduling and literal allocation remain different. */
void sbMenuStatusDrawImagesAndHpGauge(void)
{
    MenuDraw draw;
    u8 gaugeColor[4];
    s32 imageIndex;
    f32 hpRatio, colorBlend;
    for (imageIndex = 0; imageIndex < 11; imageIndex++) {
        if (imageIndex >= 0 && imageIndex < 7) {
            draw.image = STATUS->images[imageIndex];
            draw.depth = 0.0001f * (f32)imageIndex + -1.3f;
            draw.scale = 1.0f;
            draw.mode = 0;
            draw.tint = 0;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
        } else if (imageIndex == 10) {
            draw.image = STATUS->images[imageIndex];
            hpRatio = (f32)STATUS->work->current / (f32)STATUS->work->maximum;
            draw.image->material->right = 80.0f * hpRatio + draw.image->material->left;
            colorScaleBrightnessAlpha(draw.image->material->color, gaugeColor, 1.0f, 1.0f);
            if (hpRatio > 0.5f) {
                colorBlend = 1.0f - hpRatio;
                gaugeColor[0] = 250;
                gaugeColor[3] = 32;
                gaugeColor[1] = (u32)(s32)(376.0f * colorBlend) + 32U;
                gaugeColor[2] = 250U - (u32)(s32)(100.0f * colorBlend);
            } else {
                colorBlend = -(2.0f * hpRatio - 1.0f);
                gaugeColor[0] = 250;
                gaugeColor[3] = 32;
                gaugeColor[1] = (u32)(s32)(30.0f * colorBlend) + 220U;
                gaugeColor[2] = 200U - (u32)(s32)(168.0f * colorBlend);
            }
            draw.image->material->color = ((u32)gaugeColor[0] << 24) + ((u32)gaugeColor[1] << 16) + ((u32)gaugeColor[2] << 8) + gaugeColor[3];
            draw.depth = 0.0001f * (f32)imageIndex + -1.3f;
            draw.scale = 1.0f;
            draw.mode = 0;
            draw.tint = 1;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
        } else {
            draw.image = STATUS->images[imageIndex];
            draw.depth = 0.0001f * (f32)imageIndex + -1.3f;
            draw.scale = 1.0f;
            draw.mode = 0;
            draw.tint = 0;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
        }
        sbHudDrawStatusImage(&draw);
    }
}

MenuActor *sbMenuGetEnemyShipStats(void) { return sbMenuEnemyShipStats; }

MenuSnapshot *sbMenuGetSnapshot(void) { return &sbMenuSnapshot; }

/* NON_MATCHING: menuDrawNumber - pass 1: bounded digit loop replaces fourteen unrolled sprite submissions. */
void menuDrawNumber(MenuNumber *number, s32 spacing)
{
    s16 digits[8];
    s16 x = number->x, y = number->y;
    s32 remainder = number->value;
    f32 depth = number->depth, alpha = number->scale;
    u32 color = number->color, previousColor;
    s32 divisor = 10000000, digitIndex, suppressLeadingZeros = 1, position;
    MenuDraw draw;
    /* [V] Eight positive divisors 10000000..1. Signed division truncates
     * toward zero; each quotient fits s16, including the first (-214..214). */
    for (digitIndex = 0; digitIndex < 8; digitIndex++) {
        digits[digitIndex] = remainder / divisor;
        remainder %= divisor;
        divisor /= 10;
    }
    for (digitIndex = 0; digitIndex < 8; digitIndex++) {
        if (digits[digitIndex] > 0) suppressLeadingZeros = 0;
        if (digitIndex == 7 || !suppressLeadingZeros) {
            draw.image = menuGetDigitImage((s8)digits[digitIndex]);
            previousColor = draw.image->material->color;
            position = (s32)((u32)(s32)x - (u32)spacing * (u32)(7 - digitIndex));
            draw.image->x = (f32)position;
            draw.image->y = (f32)y;
            draw.image->material->color = color;
            draw.depth = depth;
            draw.scale = 0.0f;
            draw.mode = 0;
            draw.tint = 0;
            draw.brightness = 1.0f;
            draw.alpha = alpha;
            sbHudDrawStatusImage(&draw);
            draw.image->material->color = previousColor;
        }
    }
}

/* NON_MATCHING: menuGetDigitImage - Switch dispatch retains a different jump-table relocation. */
MenuImage *menuGetDigitImage(s8 number)
{
    MenuImage *image;
    switch (number) {
    case 0: image = spriteImageArchiveGetImage(lbl_80346EFC, 21); break;
    case 1: image = spriteImageArchiveGetImage(lbl_80346EFC, 22); break;
    case 2: image = spriteImageArchiveGetImage(lbl_80346EFC, 23); break;
    case 3: image = spriteImageArchiveGetImage(lbl_80346EFC, 24); break;
    case 4: image = spriteImageArchiveGetImage(lbl_80346EFC, 25); break;
    case 5: image = spriteImageArchiveGetImage(lbl_80346EFC, 26); break;
    case 6: image = spriteImageArchiveGetImage(lbl_80346EFC, 27); break;
    case 7: image = spriteImageArchiveGetImage(lbl_80346EFC, 28); break;
    case 8: image = spriteImageArchiveGetImage(lbl_80346EFC, 29); break;
    case 9: image = spriteImageArchiveGetImage(lbl_80346EFC, 30); break;
    default: image = spriteImageArchiveGetImage(lbl_80346EFC, 21); break;
    }
    return image;
}

/* NON_MATCHING: menuCopyInventoryFromSnapshot - pass 1: typed inventory loops replace two unrolled copy loops. */
void menuCopyInventoryFromSnapshot(const MenuSnapshot *snapshot)
{
    s32 slotIndex;
    if (snapshot == 0) return;
    for (slotIndex = 0; slotIndex < 80; slotIndex++) {
        gameState.inventory.groups.items[slotIndex].item = snapshot->inventory[slotIndex].id;
        COUNT_BYTE(gameState.inventory.groups.items[slotIndex]) = snapshot->inventory[slotIndex].quantity;
    }
    for (slotIndex = 0; slotIndex < 30; slotIndex++) {
        gameState.inventory.groups.shipItems[slotIndex].item = snapshot->special[slotIndex].id;
        COUNT_BYTE(gameState.inventory.groups.shipItems[slotIndex]) = snapshot->special[slotIndex].quantity;
    }
}

#pragma dont_inline on
/* NON_MATCHING: menuCommitSnapshotToSave - Party-update addressing and register allocation remain different. */
void menuCommitSnapshotToSave(void)
{
    s32 partyIndex, characterId;
    MenuPartyMember *member;
    MenuSaveActor *savedShip;
    menuCopyInventoryFromSnapshot(&sbMenuSnapshot);
    if (sbMenuSnapshot.members != 0) {
        member = sbMenuSnapshot.members;
        for (partyIndex = 0; partyIndex < 4; partyIndex++, member++) {
            if (member != 0) {
                characterId = member->character;
                if (characterId >= 0 && characterId < 6) gameState.characters[characterId].currentMp = member->selected;
            }
        }
    }
    if (&sbMenuSnapshot.actor != 0) {
        savedShip = &(*(struct MenuSaveActor *)&gameState.ship);
        if (savedShip->id < 0) savedShip = 0;
        if (savedShip != 0) savedShip->current = sbMenuSnapshot.actor.current;
    }
}
#pragma dont_inline off


/* NON_MATCHING: sbMenuInitEnemyShipStats - pass 1: typed statistic and action loops replace unrolled stores. */
void sbMenuInitEnemyShipStats(MenuActor *shipStats, s32 definitionId)
{
    MenuActorDefinition *shipDefinition;
    const char **attackLabels;
    s32 entryIndex;
    if (shipStats == 0) return;
    if (sbIsValidEnemyShipDefinitionId(definitionId) == 0) return;
    shipDefinition = &lbl_802D6934[definitionId];
    memCopy(shipStats, shipDefinition, 0x11);
    shipStats->id = definitionId;
    shipStats->maximum = shipDefinition->maximum;
    shipStats->current = shipDefinition->maximum;
    shipStats->stat1C = shipDefinition->stat1A;
    shipStats->delta1E = 0;
    shipStats->stat20 = shipDefinition->stat1C;
    shipStats->delta22 = 0;
    shipStats->stat24 = shipDefinition->stat1E;
    shipStats->delta26 = 0;
    for (entryIndex = 0; entryIndex < 6; entryIndex++) {
        shipStats->stats[entryIndex] = shipDefinition->stats[entryIndex];
        shipStats->deltas[entryIndex] = 0;
    }
    shipStats->stat40 = shipDefinition->stat22;
    shipStats->delta42 = 0;
    shipStats->stat44 = shipDefinition->stat18;
    shipStats->delta46 = 0;
    shipStats->stat48 = shipDefinition->stat20;
    shipStats->delta4A = 0;
    shipStats->stat4C = 0;
    shipStats->delta4E = 0;
    shipStats->stat50 = 0;
    shipStats->delta52 = 0;
    shipStats->stat54 = 0;
    shipStats->delta56 = 0;
    shipStats->flags = 0;
    shipStats->flagsDelta = 0;
    if (shipStats->actions != 0 && shipDefinition->actions != 0) {
        attackLabels = lbl_802F8698[definitionId];
        if (attackLabels != 0) {
            for (entryIndex = 0; entryIndex < 4; entryIndex++) sbMenuInitEnemyAttack(&shipStats->actions[entryIndex], &shipDefinition->actions[entryIndex], attackLabels[entryIndex]);
            for (; entryIndex < 5; entryIndex++) menuClearAction(&shipStats->actions[entryIndex]);
        }
    }
}

void sbMenuInitEnemyAttack(MenuAction *attack, const MenuActionDefinition *attackDefinition, const char *label)
{
    if (attack == 0) return;
    if (attackDefinition == 0) {
        menuClearAction(attack);
    } else {
        if (label == 0) memset(attack->text, 0, 0x11);
        else {
            strncpy(attack->text, label, 0x10);
            attack->text[0x10] = 0;
        }
        attack->id = -1;
        attack->type = attackDefinition->type;
        attack->style = attackDefinition->style;
        attack->cost = attackDefinition->cost;
        attack->costDelta = 0;
        attack->power = attackDefinition->power;
        attack->powerDelta = 0;
        attack->flags = attackDefinition->flags;
        attack->element = 0;
        attack->tail.bytes[0] = 0;
    }
}

/* NON_MATCHING: sbMenuInitShipEquipment - pass 1: typed action clearing and external calculator calls retain different allocation. */
void sbMenuInitShipEquipment(MenuAction *equipment, const MenuSaveActor *savedShip, const s8 *crewRoster, s32 slotIndex)
{
    s16 equipmentId;
    const MenuItemDefinition *equipmentDefinition;
    u8 equipmentType;
    if (equipment == 0) return;
    if (savedShip == 0 || crewRoster == 0 || shipIsValidId(slotIndex) == 0 || shipIsValidEquipmentId(savedShip->actions[slotIndex]) == 0) {
        menuClearAction(equipment);
    } else {
        equipmentId = savedShip->actions[slotIndex];
        equipmentDefinition = &lbl_802D7E4C[equipmentId - 400];
        memCopy(equipment, equipmentDefinition, 0x11);
        equipment->id = equipmentId;
        equipmentType = equipmentDefinition->type;
        equipment->type = equipmentType;
        equipment->style = equipmentDefinition->style;
        equipment->cost = shipCalcEquipmentPower(savedShip, crewRoster, equipmentDefinition, equipmentType);
        equipment->costDelta = 0;
        equipment->power = shipCalcEquipmentCost(savedShip, crewRoster, equipmentDefinition);
        equipment->powerDelta = 0;
        equipment->flags = shipGetEquipmentCategory(savedShip, crewRoster, equipmentDefinition);
        equipment->element = shipGetEquipmentAttribute(savedShip, crewRoster, equipmentDefinition);
        equipment->tail.bytes[0] = 0;
    }
}

#pragma dont_inline on
/* NON_MATCHING: sbMenuLoadPlayerShipStats - Typed action and feature loops retain different register allocation. */
void sbMenuLoadPlayerShipStats(MenuActor *shipStats)
{
    s8 crewRoster[22];
    const MenuSaveActor *savedShip;
    s32 entryIndex, crewId;
    if (shipStats == 0) return;
    savedShip = &(*(struct MenuSaveActor *)&gameState.ship);
    if (savedShip->id < 0) savedShip = 0;
    if (savedShip == 0) return;
    shipCrewBuildActiveRoster(crewRoster);
    memCopy(shipStats, savedShip->text, 0x11);
    shipStats->id = savedShip->id;
    shipStats->maximum = shipCalcMaxHp(savedShip, crewRoster);
    shipStats->current = savedShip->current;
    shipStats->stat1C = fn_8021ACE0(savedShip, crewRoster);
    shipStats->delta1E = 0;
    shipStats->stat20 = fn_8021AC20(savedShip, crewRoster);
    shipStats->delta22 = 0;
    shipStats->stat24 = fn_8021AB60(savedShip, crewRoster);
    shipStats->delta26 = 0;
    for (entryIndex = 0; entryIndex < 6; entryIndex++) {
        shipStats->stats[entryIndex] = shipCalcElementStat(savedShip, crewRoster, entryIndex);
        shipStats->deltas[entryIndex] = 0;
    }
    shipStats->stat40 = fn_8021A880(savedShip, crewRoster);
    shipStats->delta42 = 0;
    shipStats->stat44 = fn_8021A83C(savedShip, crewRoster);
    shipStats->delta46 = 0;
    shipStats->stat48 = 0;
    shipStats->delta4A = 0;
    shipStats->stat4C = 0;
    shipStats->delta4E = 0;
    shipStats->stat50 = 0;
    shipStats->delta52 = 0;
    shipStats->stat54 = 0;
    shipStats->delta56 = 0;
    if (shipStats->actions != 0 && savedShip != 0 && crewRoster != 0) {
        for (entryIndex = 0; entryIndex < 5; entryIndex++) sbMenuInitShipEquipment(&shipStats->actions[entryIndex], savedShip, crewRoster, entryIndex);
    }
    if (&shipStats->flags != 0 && crewRoster != 0) {
        shipStats->flags = 0;
        for (entryIndex = 0; entryIndex < 22; entryIndex++) {
            crewId = crewRoster[entryIndex];
            /* [V] A0BC returns true only for 0..21, proving the shift. */
            if (shipCrewIsValidId(crewId) != 0) shipStats->flags |= 1U << crewId;
        }
    }
    shipStats->flagsDelta = 0;
}
#pragma dont_inline off

/* NON_MATCHING: sbMenuLoadSnapshotBase - pass 1: typed inventory loops replace unrolled copies while retaining signed narrowing. */
void sbMenuLoadSnapshotBase(MenuSnapshot *snapshot)
{
    const MenuSaveActor *savedShip;
    s8 crewRoster[22];
    s16 boundedResource;
    s32 slotIndex;
    if (snapshot == 0) return;
    savedShip = &(*(struct MenuSaveActor *)&gameState.ship);
    if (savedShip->id < 0) savedShip = 0;
    shipCrewBuildActiveRoster(crewRoster);
    snapshot->party[0] = gameState.party[0];
    snapshot->party[1] = gameState.party[1];
    snapshot->party[2] = gameState.party[2];
    snapshot->party[3] = gameState.party[3];
    snapshot->number = gameState.rankScore;
    snapshot->stat6 = lbl_8030B4D4.stat2D0;
    snapshot->stat6 = (u32)(s32)snapshot->stat6 + (u32)fn_8021A9C4(savedShip, crewRoster, &lbl_8030B4D4, (const MenuSave *)(&gameState));
    boundedResource = 99;
    if (snapshot->stat6 < 99) boundedResource = snapshot->stat6;
    snapshot->stat6 = boundedResource;
    snapshot->stat8 = lbl_8030B4D4.stat2D2;
    snapshot->stat8 = (u32)(s32)snapshot->stat8 + (u32)fn_8021A940(savedShip, crewRoster);
    snapshot->statC = snapshot->stat8;
    snapshot->statA = 0;
    for (slotIndex = 0; slotIndex < 80; slotIndex++) {
        snapshot->inventory[slotIndex].id = gameState.inventory.groups.items[slotIndex].item;
        snapshot->inventory[slotIndex].quantity = COUNT_BYTE(gameState.inventory.groups.items[slotIndex]);
    }
    for (slotIndex = 0; slotIndex < 30; slotIndex++) {
        snapshot->special[slotIndex].id = gameState.inventory.groups.shipItems[slotIndex].item;
        snapshot->special[slotIndex].quantity = COUNT_BYTE(gameState.inventory.groups.shipItems[slotIndex]);
    }
}

void menuPartyMemberLoadFromSave(MenuPartyMember *member, s32 partyIndex, s32 bonus)
{
    MenuCharacterParameters *parameters;
    const MenuSaveCharacter *savedCharacter = 0;
    s32 characterId;
    if (member == 0 || partyIndex < 0 || partyIndex >= 4) return;
    characterId = gameState.party[partyIndex];
    if (characterId >= 0) savedCharacter = (const MenuSaveCharacter *)(&gameState.characters[characterId]);
    member->character = characterId;
    if (savedCharacter != 0) {
        memCopy(member, savedCharacter, 11);
        member->unknownC = savedCharacter->unknownB;
        member->unknownD = savedCharacter->unknownE;
        member->selected = savedCharacter->selected;
        member->attributes[0] = savedCharacter->attributes[0];
        member->attributes[1] = savedCharacter->attributes[1];
        member->attributes[2] = savedCharacter->attributes[2];
        member->attributes[3] = savedCharacter->attributes[3];
        member->attributes[4] = savedCharacter->attributes[4];
        member->attributes[5] = savedCharacter->attributes[5];
        member->attributes[6] = savedCharacter->attributes[6];
        member->attributes[7] = savedCharacter->attributes[7];
        parameters = &lbl_8030B4D4.characters[characterId];
        member->value = (u32)(s32)parameters->bonus + (u32)bonus;
        member->delta = 0;
    }
}

#pragma dont_inline on
/* NON_MATCHING: menuRefreshPartySnapshot - Party-loop addressing and register allocation remain different. */
void menuRefreshPartySnapshot(void)
{
    s8 crewRoster[22];
    const MenuSaveActor *savedShip;
    s32 bonus = 0, partyIndex;
    sbMenuLoadSnapshotBase(&sbMenuSnapshot);
    if (sbMenuSnapshot.members != 0) {
        savedShip = &(*(struct MenuSaveActor *)&gameState.ship);
        if (savedShip->id < 0) savedShip = 0;
        if (savedShip != 0) {
            shipCrewBuildActiveRoster(crewRoster);
            bonus = fn_8021A83C(savedShip, crewRoster);
        }
        for (partyIndex = 0; partyIndex < 4; partyIndex++) menuPartyMemberLoadFromSave(&sbMenuSnapshot.members[partyIndex], partyIndex, bonus);
    }
    sbMenuLoadPlayerShipStats(&sbMenuSnapshot.actor);
}
#pragma dont_inline off

#pragma dont_inline on
/* NON_MATCHING: sbMenuLoadBattleSnapshot - Party and enemy loop addressing and register allocation remain different. */
void sbMenuLoadBattleSnapshot(s32 enemyCount, const s32 *enemyDefinitionIds)
{
    s8 crewRoster[22];
    const MenuSaveActor *savedShip;
    s32 bonus = 0, entryIndex;
    if (enemyDefinitionIds == 0 || enemyCount > 4) return;
    sbMenuLoadSnapshotBase(&sbMenuSnapshot);
    if (sbMenuSnapshot.members != 0) {
        savedShip = &(*(struct MenuSaveActor *)&gameState.ship);
        if (savedShip->id < 0) savedShip = 0;
        if (savedShip != 0) {
            shipCrewBuildActiveRoster(crewRoster);
            bonus = fn_8021A83C(savedShip, crewRoster);
        }
        for (entryIndex = 0; entryIndex < 4; entryIndex++) menuPartyMemberLoadFromSave(&sbMenuSnapshot.members[entryIndex], entryIndex, bonus);
    }
    sbMenuLoadPlayerShipStats(&sbMenuSnapshot.actor);
    if (sbMenuEnemyShipStats != 0 && enemyDefinitionIds != 0 && enemyCount > 0 && enemyCount <= 4) {
        for (entryIndex = 0; entryIndex < enemyCount; entryIndex++) sbMenuInitEnemyShipStats(&sbMenuEnemyShipStats[entryIndex], enemyDefinitionIds[entryIndex]);
    }
#ifdef PORT_GUEST
    if (port_cheat(PORT_CHEAT_SPIRIT)) sbMenuSnapshot.stat8 = sbMenuSnapshot.stat6;
    for (entryIndex = 0; entryIndex < 4 && port_cheat(PORT_CHEAT_MAGIC); entryIndex++) {
        sbMenuSnapshot.members[entryIndex].selected = sbMenuSnapshot.members[entryIndex].unknownD; /* the most it has */
    }
    if (port_naval_scene()) navalLoadShips();
#endif
}
#pragma dont_inline off
