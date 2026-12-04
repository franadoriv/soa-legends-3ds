#ifndef GAME_STATUS_MENU_STATUS_MENU_SHIP_EQUIPMENT_AND_ABILITIES_H
#define GAME_STATUS_MENU_STATUS_MENU_SHIP_EQUIPMENT_AND_ABILITIES_H

#include "game/status_menu/status_menu_widgets.h"
#include "game/shop/wshop_utils.h"

/* [V] Views checked against 8017CC70-80181318, 80195EA4/801F2518,
 * and the animation setters at 801C3618-801C3888. Original names are [I]. */
typedef struct StatusMenuAbilityListQuery {
    s32 subjectIndex,category; u8 pageIndex; s8 pageCount,listMode,unlockCost; s32 nextUnlockRow;
    StatusMenuListRow rows[6];
} StatusMenuAbilityListQuery;

typedef struct StatusMenuUpgradeCounterConfig {
    const char *primaryText; s32 primaryValue; const char *secondaryText; s32 secondaryValue,unk10;
    s8 labelSelector; u8 unk15[3];
} StatusMenuUpgradeCounterConfig;

typedef struct StatusMenuEquipmentAbilityWidgetView {
    s32 visible,widgetIndex; StatusMenuAnimation animation;
    f32 depth; u8 unk78[0x44]; void *config;
} StatusMenuEquipmentAbilityWidgetView;

typedef struct StatusMenuAbilityCharacterView {
    u8 unk0[0x16]; s16 tier; u8 unk18[0x44];
} StatusMenuAbilityCharacterView;

typedef struct StatusMenuEquipmentAbilityContext {
    void *party; WshopShipView *ship; void *shipStats; s8 partyCount; u8 unkD[3];
    UnkTask *tasks[185]; s32 states[22]; f32 unk34C,unk350,unk354,unk358;
} StatusMenuEquipmentAbilityContext;

#ifdef __MWERKS__
typedef char StatusMenuAbilityListQuerySize[sizeof(StatusMenuAbilityListQuery)==0x88?1:-1];
typedef char StatusMenuUpgradeCounterConfigSize[sizeof(StatusMenuUpgradeCounterConfig)==0x18?1:-1];
typedef char StatusMenuEquipmentAbilityWidgetViewSize[sizeof(StatusMenuEquipmentAbilityWidgetView)==0xC0?1:-1];
typedef char StatusMenuAbilityCharacterViewSize[sizeof(StatusMenuAbilityCharacterView)==0x5C?1:-1];
typedef char StatusMenuEquipmentAbilityContextSize[sizeof(StatusMenuEquipmentAbilityContext)==0x35C?1:-1];
#endif

void statusMenuDrawShipSlotCategoryMarkers(void); s32 statusMenuHandleShipSlotInput(void);
void statusMenuInitShipSlotSelection(void),statusMenuSlideShipSlotsOutForItemSelection(void),statusMenuSlideShipSlotsInFromItemSelection(void),statusMenuSlideShipSlotSelectionOut(void);
void statusMenuSlideShipSlotsInFromCategorySelection(void),statusMenuPositionShipSlotsForItemReturn(void),statusMenuPositionShipSlotsForCategoryEntry(void),statusMenuShowShipSlotWidgets(void);
s32 statusMenuUpdateShipEquipmentCategorySelection(void); void statusMenuDrawShipEquipmentCategoryMarkers(void); s32 statusMenuHandleShipEquipmentCategoryInput(void);
void statusMenuInitShipEquipmentCategorySelection(void),statusMenuSlideShipCategoriesOutForSlotSelection(void),statusMenuSlideShipEquipmentCategoriesOut(void),statusMenuSlideShipEquipmentCategoriesIn(void);
void statusMenuPositionShipEquipmentCategoryWidgets(void),statusMenuShowShipEquipmentCategoryWidgets(void); s32 statusMenuUpdateAbilityUpgrade(void);
void statusMenuDrawAbilityUpgradeNavigationMarkers(void); s32 statusMenuHandleAbilityUpgradeInput(void);
void statusMenuUpdateAbilityUpgradePromptTransition(s8),statusMenuSlideAbilityUpgradePrompt(s8,s8),statusMenuUpdateAbilityUpgradeCharacterTransition(void),statusMenuRefreshAbilityUpgradeCharacter(void);
void statusMenuSlideAbilityUpgradeCharacterPanels(s8,s8),statusMenuSlideAbilityUpgradeOut(void),statusMenuSlideAbilityUpgradeIn(void),statusMenuPositionAbilityUpgradeWidgets(void);
void statusMenuShowAbilityUpgradeWidgets(void),statusMenuInitAbilityUpgradeSelection(void); s32 statusMenuGetNextAbilityUpgradeRow(void),statusMenuGetAbilityUpgradeCost(void);

#endif
