#ifndef GAME_SHIP_BATTLE_SB_MENU_GAUGE_H
#define GAME_SHIP_BATTLE_SB_MENU_GAUGE_H

#include "game/task.h"

/* [V] Widths, signed loads and strides checked against this unit's assembly.
 * [I] Descriptive names identify uses, not recovered source declarations. */
typedef struct MenuImageColor {
    u32 unknown0;
    f32 left, unknown8, right, unknown10;
    u32 color;
} MenuImageColor;

typedef struct MenuImage {
    u32 unknown0;
    MenuImageColor *material;
    s32 order;
    u8 unknownC[8];
    f32 x, y;
} MenuImage;

typedef struct MenuDraw {
    MenuImage *image;
    f32 depth, scale;
    s32 mode, tint;
    f32 brightness, alpha;
} MenuDraw;

typedef struct MenuNumber {
    s16 x, y;
    s32 value;
    f32 depth, scale;
    u32 color;
} MenuNumber;

typedef struct MenuResourceRecord {
    u8 unknown0[0x20];
    void *resource;
} MenuResourceRecord;
typedef struct MenuResourceContext {
    u32 unknown0;
    MenuResourceRecord *record;
} MenuResourceContext;

typedef struct MenuInput {
    u8 unknown0[0xC];
    u32 pressed;
    u8 unknown10[0x14];
} MenuInput;

typedef struct MenuGaugeLine {
    s32 currentValue, maximumValue;
    u32 unknown8;
    void *textureList;
    s32 textureIndex;
    s32 highlightMode;
    u8 linkedMenuRow;
    u8 unknown19[3];
} MenuGaugeLine;

typedef struct MenuGaugeWork {
    s8 hidden;
    u8 unknown1;
    s8 visibleRowMask, dimmedRowMask, pulseDirection;
    u8 unknown5[3];
    f32 pulseAlpha;
    MenuGaugeLine lines[4];
} MenuGaugeWork;

typedef struct MenuStatusWork {
    s8 hidden, command, mode, unknown3, number;
    u8 unknown5[3];
    s32 left, right, current, maximum;
    const u8 *text;
    s32 icons[3];
} MenuStatusWork;

#define MENU_TASK_FIELDS(WorkType, ImageType) \
    UnkTaskCallback callback; \
    UnkTask *next, *parent; \
    u8 unknownC[4]; \
    u32 workSize; \
    s32 priority; \
    u8 flags, status, unknown1A, depth; \
    u8 timer[4]; \
    f32 order; \
    WorkType *work; \
    ImageType *images; \
    void *extra[5]

typedef struct MenuGaugeTask {
    MENU_TASK_FIELDS(MenuGaugeWork, MenuImage *);
} MenuGaugeTask;
typedef struct MenuStatusTask {
    MENU_TASK_FIELDS(MenuStatusWork, MenuImage *);
} MenuStatusTask;

typedef struct MenuOption {
    s16 type, value;
} MenuOption;
typedef struct MenuOptionTask {
    MENU_TASK_FIELDS(MenuOption, MenuOption);
} MenuOptionTask;
#undef MENU_TASK_FIELDS

typedef struct MenuInventoryEntry {
    s16 id;
    u8 quantity, unknown3;
} MenuInventoryEntry;

typedef struct MenuAction {
    char text[0x11];
    u8 unknown11;
    s16 id;
    s8 type, style;
    s16 cost, costDelta, power, powerDelta;
    s8 flags, element;
    union {
        s16 reset;
        s8 bytes[2];
    } tail;
} MenuAction;

typedef struct MenuActor {
    char text[0x11];
    s8 id;
    u8 unknown12[2];
    s32 maximum, current;
    s16 stat1C, delta1E, stat20, delta22, stat24, delta26;
    s16 stats[6], deltas[6];
    s16 stat40, delta42, stat44, delta46, stat48, delta4A;
    s16 stat4C, delta4E, stat50, delta52, stat54, delta56;
    u32 flags, flagsDelta;
    MenuAction actions[5];
    u8 unknown10A[2];
} MenuActor;

typedef struct MenuPartyMember {
    char name[11];
    s8 character;
    u8 unknownC, unknownD, selected;
    u8 attributes[8];
    u8 unknown17;
    s16 value, delta;
} MenuPartyMember;

typedef struct MenuSnapshot {
    s8 party[4];
    s16 number, stat6, stat8, statA, statC;
    MenuInventoryEntry inventory[80];
    MenuInventoryEntry special[30];
    MenuPartyMember members[4];
    u8 unknown236[2];
    MenuActor actor;
    u8 unknown344[4];
} MenuSnapshot;

typedef struct MenuState {
    s8 bytes[12];
    MenuOptionTask *task;
    s8 selection[6];
    s16 values[5];
} MenuState;

/* [V] Byte roles below follow the complete controller callbacks and their
 * factories; every byte access is signed unless explicitly cast to u8. */
enum MenuStateByte {
    MENU_MODE, MENU_PHASE, MENU_ROW, MENU_KIND, MENU_VALUE, MENU_AUX,
    MENU_PAGE, MENU_ITEM, MENU_FIRST, MENU_LAST, MENU_CHANGED, MENU_TRANSITION
};

typedef struct MenuSortEntry {
    u8 value, unknown1;
    s16 key;
} MenuSortEntry;

typedef struct MenuSelectionRow {
    s8 choices[5];
} MenuSelectionRow;
typedef struct MenuSelections {
    MenuSelectionRow rows[8];
} MenuSelections;

/* [V] 40750 passes up to eight columns to 3FB48. For columns -8..-5,
 * that function reads the last twenty bytes of the preceding E30 object. */
typedef union MenuPreviousSelections {
    f32 values[24];
    struct {
        u8 unknown0[0x4C];
        MenuSelectionRow rows[4];
    } tail;
} MenuPreviousSelections;

typedef struct MenuItemDefinition {
    char name[0x11];
    u8 flags;
    u8 type, style;
    u8 unknown14[0x10];
} MenuItemDefinition;

typedef struct MenuActionDefinition {
    s16 type, cost, flags, power, style;
} MenuActionDefinition;
typedef struct MenuActorDefinition {
    char text[0x11];
    u8 unknown11[3];
    s32 maximum;
    s16 stat18, stat1A, stat1C, stat1E, stat20, stat22;
    s16 stats[6];
    MenuActionDefinition actions[4];
    u8 unknown58[0x20];
} MenuActorDefinition;

typedef struct MenuSaveCharacter {
    char name[11];
    u8 unknownB, unknownC, selected, unknownE;
    u8 unknownF[0x1D];
    u8 attributes[8];
    u8 unknown34[0x28];
} MenuSaveCharacter;
typedef struct MenuSaveActor {
    s8 id;
    u8 unknown1;
    char text[0x11];
    u8 unknown13;
    s32 current;
    s16 actions[5];
} MenuSaveActor;
typedef struct MenuSave {
    MenuSaveCharacter characters[6];
    u8 unknown228[0x100];
    s8 party[4];
    u8 unknown32C[0x1C];
    s16 number;
    u8 unknown34A[0x3CA];
    MenuInventoryEntry inventory[80];
    u8 unknown854[0x140];
    MenuInventoryEntry special[30];
    u8 unknownA0C[0xB5C];
    MenuSaveActor actor;
} MenuSave;
typedef struct MenuCharacterParameters {
    u8 unknown0[0x4A];
    s16 bonus;
    u8 unknown4C[0x2C];
} MenuCharacterParameters;
typedef struct MenuSaveParameters {
    MenuCharacterParameters characters[6];
    s16 stat2D0, stat2D2;
} MenuSaveParameters;

typedef struct MenuAbilityDefinition {
    char text[0x11];
    s8 category;
    s16 key;
    u8 flags;
    s8 target;
    u8 unknown16[0x12];
    s8 cost;
    u8 unknown29[7];
} MenuAbilityDefinition;
typedef struct MenuFeatureDefinition {
    u8 unknown0[0x16];
    s8 target, cost;
    u8 unknown18[0xC];
} MenuFeatureDefinition;

extern MenuGaugeTask *lbl_80346F50[2];
extern MenuStatusTask *sbMenuStatusTaskSlots[2];
extern MenuActor sbMenuEnemyShipStats[4];
extern MenuSnapshot sbMenuSnapshot;
extern MenuState lbl_80306738;
extern MenuSelections lbl_80308E90;
extern MenuResourceContext *lbl_80346EF8;
extern MenuInput padButtonRepeatStates[];
extern u8 lbl_80346F60;
extern s8 lbl_80346F61;
extern s32 lbl_80346F64, lbl_80346F68, lbl_80346F6C, lbl_80346F70;
extern const f32 lbl_8034A5C8;

#ifdef __MWERKS__
typedef char MenuGaugeSize[sizeof(MenuGaugeWork) == 0x7C ? 1 : -1];
typedef char MenuStatusSize[sizeof(MenuStatusWork) == 0x28 ? 1 : -1];
typedef char MenuActionSize[sizeof(MenuAction) == 0x22 ? 1 : -1];
typedef char MenuActorSize[sizeof(MenuActor) == 0x10C ? 1 : -1];
typedef char MenuSnapshotSize[sizeof(MenuSnapshot) == 0x348 ? 1 : -1];
typedef char MenuStateSize[sizeof(MenuState) == 0x20 ? 1 : -1];
typedef char MenuTaskSize[sizeof(MenuGaugeTask) == 0x40 ? 1 : -1];
typedef char MenuPreviousSize[sizeof(MenuPreviousSelections) == 0x60 ? 1 : -1];
typedef char MenuCharacterSize[sizeof(MenuSaveCharacter) == 0x5C ? 1 : -1];
typedef char MenuDefinitionSize[sizeof(MenuActorDefinition) == 0x78 ? 1 : -1];
typedef char MenuItemSize[sizeof(MenuItemDefinition) == 0x24 ? 1 : -1];
typedef char MenuAbilitySize[sizeof(MenuAbilityDefinition) == 0x30 ? 1 : -1];
typedef char MenuSaveActorOffset[sizeof(MenuSave) - sizeof(MenuSaveActor) == 0x1568 ? 1 : -1];
#endif

void sbMenuGaugeRequestDestroy(void);
void sbMenuGaugeCreateTask(void);
void sbMenuGaugeTaskUpdate(UnkTask *task);
void sbMenuDrawGaugeRows(void);
void sbMenuStatusSetIcons(const s32 *icons);
void sbMenuStatusSetShipName(const u8 *text);
void sbMenuStatusSetMaxHp(s32 value);
void sbMenuStatusSetCurrentHp(s32 value);
void sbMenuStatusSetMaxMp(s32 value);
void sbMenuStatusSetCurrentMp(s32 value);
void sbMenuStatusSetLevel(s8 value);
void sbMenuStatusSetCharacter(s8 value);
void sbMenuStatusSetCommand(s8 value);
void sbMenuStatusSetHidden(s8 value);
void sbMenuStatusRequestDestroy(void);
void sbMenuStatusCreateTask(void);
void sbMenuStatusTaskUpdate(UnkTask *task);
void sbMenuStatusRefreshCharacterImages(void);
void sbMenuStatusDrawConditionIcons(void);
void sbMenuStatusDrawValuesAndName(void);
void sbMenuStatusDrawImagesAndHpGauge(void);
void menuDrawNumber(MenuNumber *number, s32 mode);
MenuImage *menuGetDigitImage(s8 number);
void menuCopyInventoryFromSnapshot(const MenuSnapshot *snapshot);
void menuCommitSnapshotToSave(void);
void sbMenuInitEnemyShipStats(MenuActor *actor, s32 id);
void sbMenuInitEnemyAttack(MenuAction *action, const MenuActionDefinition *definition, const char *text);
void sbMenuInitShipEquipment(MenuAction *action, const MenuSaveActor *actor, const s8 *features, s32 index);
void sbMenuLoadPlayerShipStats(MenuActor *actor);
void sbMenuLoadSnapshotBase(MenuSnapshot *snapshot);
void menuPartyMemberLoadFromSave(MenuPartyMember *member, s32 index, s32 bonus);
void menuRefreshPartySnapshot(void);
void sbMenuLoadBattleSnapshot(s32 count, const s32 *ids);
MenuActor *sbMenuGetEnemyShipStats(void);
MenuSnapshot *sbMenuGetSnapshot(void);
void sbMenuCycleTurnHudOptionsTask(UnkTask *task);
BOOL menuCanAssignChoiceToColumn(s32 column, s32 row, s32 type, s32 value, s32 count);
s32 sbMenuMoveWeaponBurstEndColumn(s32 action, s32 first, s32 row, s32 current, s32 budget);
void sbMenuCarryWeaponChoiceToPreviousTurn(s32 from, s32 to);
s32 menuSnapshotCopyParty(s8 *party);
BOOL sbMenuCanSelectCrewAbility(const s8 *features, s32 index, s32 budget);
s32 sbMenuFillCrewAbilityPage(s8 *features, s32 page);
void menuSetChoice(s32 row, s32 column, s32 type, s32 value, s32 extra, s32 last);
s32 menuMoveColumnCursor(s32 column, s32 row, s32 type, s32 value, s32 icon);
s32 sbMenuMoveWeaponImpactColumn(s32 action, s32 first, s32 row, s32 current);
void sbMenuCommitCrewAbilityChoice(s32 row, s32 column, const s8 *choices, s32 index);
s32 sbMenuMoveCrewAbilityColumnCursor(s32 column, s32 row, const s8 *choices, s32 index);
s32 sbMenuInitCrewAbilitySelection(s8 *state);
void sbMenuCommitFocusChoice(s32 row, s32 column);
s32 sbMenuInitFocusSelection(s8 *state);
void sbMenuCommitMagicChoice(s32 row, s32 column, s32 value);
s32 sbMenuInitMagicSelection(s8 *state);
s32 sbMenuInitSpecialWeaponSelection(s8 *state);
s32 sbMenuInitWeaponSelection(s8 *state);
void sbMenuCommitGuardChoice(s32 row, s32 column);
s32 sbMenuInitGuardSelection(s8 *state);
s32 sbMenuGetSelectableInventoryItemId(s32 kind, const MenuInventoryEntry *inventory, s32 index);
s32 menuStepToNonEmptyInventoryKind(s32 selection, s32 direction);
s32 sbMenuStepInventoryKindFromInput(s32 selection);
s32 sbMenuGetInitialInventoryKind(void);
s32 menuWrapPageIndex(s32 kind, s32 selection);
s32 sbMenuStepInventoryPageFromInput(s32 kind, s32 selection);
s32 menuInventoryPageCount(s32 kind);
s32 sbMenuCountSelectableInventoryEntries(s32 kind);
s32 sbMenuGetInventoryCategoryMask(void);
s32 sbMenuStepWeaponBurstEndColumn(s32 action, s32 first, s32 current, s32 direction, s32 budget);
s32 sbMenuStepWeaponBurstEndFromInput(s32 action, s32 first, s32 current, s32 budget);
s32 sbMenuInitInventorySelection(s8 *state);
void sbMenuCommitEscapeChoice(s32 row, s32 column);
s32 sbMenuInitEscapeSelection(s8 *state);
void sbMenuDrawUnavailableGridCells(void);
void sbMenuRefreshUnassignedGridCells(void);
void sbMenuDrawCarriedWeaponIcons(s32 row, s32 count);
void menuResetIconGrid(s32 columns, s32 rows);
void sbMenuShowCommandGrid(s32 selected);
s32 sbMenuGetWeaponCoverageFlags(s32 column, s32 row, s32 count);
s32 sbMenuGetCommandCellFlags(s32 column, s32 row);
s32 menuHasAnyInventory(void);
s32 sbMenuGetMagicGridIcon(s32 value);
s32 sbMenuGetMagicListIcon(s32 value);
s32 menuCompareSortEntryKey(const MenuSortEntry *a, const MenuSortEntry *b);
s32 sbMenuGetSortedSpellsByCategory(u8 *abilities, const MenuPartyMember *member, s32 category);
void sbMenuSetWeaponDescription(const s8 *state);
void sbMenuCommitInventoryChoice(s32 row, s32 column, s32 kind, const s8 *choices, s32 index);
s32 sbMenuIsSpecialWeaponAvailable(void);
BOOL sbMenuCanAffordSpecialWeapon(s32 budget);
s32 sbMenuClampCommandKind(s32 selection, s32 direction);
s32 sbMenuStepCommandKindFromInput(s32 selection);
void sbMenuUndoCurrentMemberChoice(MenuState *state);
void sbMenuSelectPreviousMember(MenuState *state);
void sbMenuClearWeaponChoice(s32 row);
void sbMenuClearNonWeaponChoice(s32 row);
s32 sbMenuUpdateEscapeSelection(const s8 *state);
void sbMenuBuildTurnHudSlotArrays(const MenuOption *options, s32 count, u32 *types, s32 *values);
void sbMenuHideTurnHud(void);
void sbMenuSetOptionRowIndices(s32 firstRowIndex, s32 secondRowIndex);
void sbMenuResetCommandSelectionState(void);
void sbMenuCancelCommandSelection(void);
void sbMenuBeginCommandSelection(s32 *result);
void sbMenuInitCommandSelection(void);
BOOL sbDropCheckCrew8Active(void);
BOOL sbDropCheckCrew9Active(void);

void sbMenuMoveDelayedWeaponStartColumn(MenuState *state);
void sbMenuMoveWeaponBurstStartColumn(MenuState *state);
void sbMenuHandleCrewAbilityListInput(MenuState *state);
void sbMenuRefreshCrewAbilityPage(s16 budget, s8 page, const s8 *features);
s32 sbMenuUpdateCrewAbilitySelection(MenuState *state);
s32 sbMenuUpdateFocusSelection(MenuState *state);
void sbMenuHandleMagicListInput(MenuState *state);
void sbMenuRefreshMagicList(s8 row, s16 budget, const s8 *abilities);
s32 sbMenuUpdateMagicSelection(MenuState *state);
s32 sbMenuUpdateSpecialWeaponSelection(MenuState *state);
void sbMenuCommitWeaponChoice(s8 row, s8 first, s32 action, s8 last);
void sbMenuRefreshWeaponList(s16 budget);
s32 sbMenuUpdateWeaponSelection(MenuState *state);
s32 sbMenuUpdateGuardSelection(MenuState *state);
void menuInventoryHandleInput(MenuState *state);
s32 menuFillInventoryPageChoices(s8 *choices, s8 kind, s8 page);
void menuPopulateItemListPage(s8 kind, s8 page, const s8 *choices);
void sbMenuShowInventoryList(s8 kind, s8 page, s8 item, const s8 *choices);
s32 sbMenuUpdateInventorySelection(MenuState *state);
void menuUpdateCommandEnableMask(s8 row, s16 budget);
void sbMenuMarkWeaponRangeConflicts(s8 action, s8 first, s8 row, s16 budget);
void sbMenuShowMemberCommandScreen(MenuState *state);
s8 sbMenuHandleCommandRingInput(MenuState *state);

#endif
