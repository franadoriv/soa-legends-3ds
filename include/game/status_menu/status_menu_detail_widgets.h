#ifndef GAME_STATUS_MENU_STATUS_MENU_DETAIL_WIDGETS_H
#define GAME_STATUS_MENU_STATUS_MENU_DETAIL_WIDGETS_H

#include "game/status_menu/status_menu_widgets.h"

/* [V] Layouts checked against the loads/stores in 80185C00-80189900 and
 * the factories in 80194F88. [I] Names describe views, not original types. */
typedef StatusMenuSpriteLayout statusMenuWidgetSprites;
typedef StatusMenuAnimation statusMenuWidgetAnimation;
typedef StatusMenuWidget statusMenuWidgetView;
typedef StatusMenuSpriteView statusMenuImageView;
typedef StatusMenuItemDetail statusMenuEquipmentItemCache;
typedef StatusMenuState statusMenuNavigationView;

extern const f32 lbl_8034B2C4;
extern const f32 lbl_8034B2E8, lbl_8034B300, lbl_8034B304;
extern const f32 lbl_8034B318, lbl_8034B324, lbl_8034B328;
extern const f32 lbl_8034B31C, lbl_8034B320;
extern const f32 lbl_8034B308;

typedef struct statusMenuWidgetTaskView {
    u8 header[0x18]; u8 flags, state; u8 reserved[0xA]; statusMenuWidgetView *work;
    u8 tail[0x18];
} statusMenuWidgetTaskView;
typedef struct statusMenuEquipmentDetailConfig {
    s8 equipmentCategory; u8 cacheIndex; s8 panelIndex; u8 unk3; f32 unk4; statusMenuEquipmentItemCache *itemCache;
} statusMenuEquipmentDetailConfig;
typedef struct statusMenuCrewAssignmentPair { s32 values[2]; } statusMenuCrewAssignmentPair;
typedef struct statusMenuCrewAssignmentGrid { statusMenuCrewAssignmentPair rows[11]; u32 activeRowsMask, pairedRowsMask; } statusMenuCrewAssignmentGrid;
typedef struct statusMenuWeaponElementSelection { statusMenuNavigationView *menu; s8 availableElements; u8 reserved[3]; } statusMenuWeaponElementSelection;
typedef struct statusMenuWeaponElementIcon { s16 x, y; f32 alpha, depth; s8 elementIndex; u8 reserved[3]; } statusMenuWeaponElementIcon;
typedef struct statusMenuListEntryView {
    u8 reserved; s8 count; u8 enabled, iconIndex; s32 entryId; const u8 *text; s32 helpTextId;
} statusMenuListEntryView;
typedef struct statusMenuListPageView { s8 scope, category, characterIndex; u8 valid; statusMenuListEntryView rows[6]; } statusMenuListPageView;

#ifdef __MWERKS__
typedef char statusMenuWidgetTaskViewSize[sizeof(statusMenuWidgetTaskView) == 0x40 ? 1 : -1];
typedef char statusMenuEquipmentDetailConfigSize[sizeof(statusMenuEquipmentDetailConfig) == 0xC ? 1 : -1];
typedef char statusMenuCrewAssignmentGridSize[sizeof(statusMenuCrewAssignmentGrid) == 0x60 ? 1 : -1];
typedef char statusMenuWeaponElementSelectionSize[sizeof(statusMenuWeaponElementSelection) == 8 ? 1 : -1];
typedef char statusMenuWeaponElementIconSize[sizeof(statusMenuWeaponElementIcon) == 0x10 ? 1 : -1];
typedef char statusMenuListPageViewSize[sizeof(statusMenuListPageView) == 0x64 ? 1 : -1];
#endif

s32 wantedPosterViewerUpdate(void);
void statusMenuAnimateWantedViewerExit(void), statusMenuFreeWantedViewerResources(void);
void statusMenuDrawWantedPoster(s16, s16, s32), statusMenuLoadWantedViewerResources(void);
void statusMenuCrewSelectionCursorTask(statusMenuWidgetTaskView *), statusMenuInitCrewSelectionCursorSprites(statusMenuWidgetSprites *);
void statusMenuCopyCrewAssignmentGrid(statusMenuCrewAssignmentGrid *, statusMenuCrewAssignmentPair *), statusMenuCrewAssignmentGridTask(statusMenuWidgetTaskView *);
void statusMenuDrawCrewAssignmentGrid(s16, s16, statusMenuCrewAssignmentGrid *), statusMenuInitCrewAssignmentGridSprites(statusMenuWidgetSprites *);
void statusMenuInitEquipmentDetailConfig(statusMenuEquipmentDetailConfig *, s8, s8, s8, f32);
void statusMenuEquipmentDetailTask(statusMenuWidgetTaskView *), drawEquipmentStatsPanel(statusMenuWidgetView *), statusMenuDrawEquipmentCharacterAvailability(statusMenuWidgetView *);
void statusMenuInitEquipmentDetailSprites(statusMenuWidgetSprites *, f32), statusMenuInitEquipmentAvailabilitySprites(statusMenuWidgetSprites *);
void statusMenuInitWeaponElementSelector(statusMenuWeaponElementSelection *, statusMenuNavigationView *);
s8 statusMenuGetAvailableWeaponElementMask(void);
void statusMenuWeaponElementSelectorTask(statusMenuWidgetTaskView *), statusMenuDrawWeaponElementSelector(statusMenuWidgetView *);
void statusMenuDrawWeaponElementIcon(statusMenuWeaponElementIcon *, statusMenuWidgetSprites *), statusMenuInitWeaponElementSelectorSprites(statusMenuWidgetSprites *);
void statusMenuListSelectionCursorTask(statusMenuWidgetTaskView *), statusMenuInitListSelectionCursorSprites(statusMenuWidgetSprites *);
void statusMenuDisplayListTask(statusMenuWidgetTaskView *), statusMenuDrawDisplayList(statusMenuWidgetView *);
void statusMenuInitCategoryListSprites(statusMenuListPageView *, statusMenuWidgetSprites *, s8, f32);
void statusMenuInitAbilityCategoryOneSprites(void *, statusMenuWidgetSprites *, f32);
void statusMenuInitAbilityCategoryZeroSprites(void *, statusMenuWidgetSprites *, s32, s8, f32);
void statusMenuInitPlainListPageSprites(void *, statusMenuWidgetSprites *, f32), statusMenuInitListHeaderSprites(statusMenuWidgetSprites *, f32);

#endif
