#ifndef GAME_STATUS_MENU_STATUS_MENU_DISPLAY_WIDGETS_H
#define GAME_STATUS_MENU_STATUS_MENU_DISPLAY_WIDGETS_H

#include "game/status_menu/status_menu_widgets.h"

/* [V] Widths and strides checked in the entire 80189900-8018DEFC range.
 * [I] Original declarations and field meanings are unknown. */
typedef struct statusMenuCharacterPanelConfig {
    u8 displayMode,panelIndex,detailGroup,characterIndex,level,unk5[3];
    s32 battleStat0,battleStat0Comparison,battleStat1,battleStat1Comparison,baseStat1,baseStat1Comparison,battleStat2,battleStat2Comparison,battleStat3,battleStat3Comparison,battleStat4,battleStat4Comparison,baseStat4,baseStat4Comparison;
    s32 weaponId,armorId,accessoryId; const u8 *weaponName,*armorName,*accessoryName;
    s32 experience,experienceRemaining,maximumHp,maximumMp,unk68,unk6C,baseStat0,baseStat2,baseStat3;
    void *rankRecord; s32 skillLevel0,skillLevel1,skillLevel2,skillLevel3,skillLevel4,skillLevel5,skillExperienceRemaining0,skillExperienceRemaining1,skillExperienceRemaining2,skillExperienceRemaining3,skillExperienceRemaining4,skillExperienceRemaining5;
} statusMenuCharacterPanelConfig;
typedef struct statusMenuDisplayListRow {
    u8 unk0,count,enabled,iconIndex; s32 entryId; void *text; s32 unkC;
} statusMenuDisplayListRow;
typedef struct statusMenuDisplayList {
    u8 scope,category,characterIndex,valid; statusMenuDisplayListRow rows[6];
} statusMenuDisplayList;
typedef struct statusMenuCharacterDataView {
    u8 name[0xB],level,unkC[2]; s8 maximumMp,weaponElement; s16 weaponId,armorId,accessoryId;
    u8 unk16[4]; s16 maximumHp,unk1C,unk1E; u8 unk20[4]; s32 experience;
    u8 unk28[0xC]; s8 skillLevel0,skillLevel1,skillLevel2,skillLevel3,skillLevel4,skillLevel5; u8 unk3A[0x22];
} statusMenuCharacterDataView;
typedef struct statusMenuCharacterStatsView {
    u8 unk0[0x48]; s16 baseStat0,baseStat1,baseStat2,baseStat3,baseStat4,battleStat0,battleStat1,battleStat2,battleStat3,battleStat4;
    u8 unk5C[0x1C];
} statusMenuCharacterStatsView;
typedef struct statusMenuEquipmentNameView { u8 bytes[0x28]; } statusMenuEquipmentNameView;
typedef struct statusMenuOptionLabels { u32 unk0; const u8 *label,*firstChoice,*secondChoice; u32 unk10; } statusMenuOptionLabels;

#ifdef __MWERKS__
typedef char statusMenuCharacterPanelConfigSize[sizeof(statusMenuCharacterPanelConfig)==0xB0?1:-1];
typedef char statusMenuDisplayListSize[sizeof(statusMenuDisplayList)==0x64?1:-1];
typedef char statusMenuCharacterDataViewSize[sizeof(statusMenuCharacterDataView)==0x5C?1:-1];
typedef char statusMenuCharacterStatsViewSize[sizeof(statusMenuCharacterStatsView)==0x78?1:-1];
#endif

void statusMenuInitDisplayList(statusMenuDisplayList *,s32,s32,u32,s32);
void statusMenuFillDisplayList(statusMenuDisplayList *,void *,s32,s32,s32,s32);
s32 statusMenuGetEquippedWeaponColor(s32,u32 *);
void statusMenuHelpTextTask(UnkTask *),statusMenuInitHelpTextSprites(StatusMenuSpriteLayout *),statusMenuInitOptionConfig(s32 *,s32);
void statusMenuOptionTask(UnkTask *),statusMenuDrawOption(StatusMenuWidget *);
void statusMenuInitOptionSprites(StatusMenuSpriteLayout *,s32),statusMenuCharacterPanelTask(UnkTask *),statusMenuDrawCharacterDetailPanel(StatusMenuWidget *);
void statusMenuInitCharacterDetailSprites(StatusMenuWidget *,s32,s32,f32);
void statusMenuInitPartyStatGridSprites(StatusMenuWidget *,s32,s32,f32);
void statusMenuInitCharacterComparisonSprites(StatusMenuWidget *,f32),statusMenuDrawCharacterComparisonStats(StatusMenuWidget *),statusMenuDrawPartyStatGridCell(StatusMenuWidget *);
void equipPreviewStatChanges(statusMenuCharacterPanelConfig *),statusMenuRefreshCharacterPanelConfig(statusMenuCharacterPanelConfig *,s32,u32,u32,u32);
void statusMenuSelectionCursorTask(UnkTask *,s32,s32,s32);

#endif
