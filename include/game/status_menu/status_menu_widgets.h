#ifndef GAME_STATUS_MENU_STATUS_MENU_WIDGETS_H
#define GAME_STATUS_MENU_STATUS_MENU_WIDGETS_H

#include "game/task.h"
#include "game/system/character_record.h"

/* [V] Access widths, allocation sizes and strides checked against the entire
 * 80194F88-8019AE84 reference. [I] Original declarations are unknown. */
typedef struct StatusMenuSpritePosition { f32 x,y; } StatusMenuSpritePosition;
typedef struct StatusMenuSpriteColorView {
    u8 unk0[0x14]; u32 unk14; u8 unk18[0x30]; u32 unk48;
} StatusMenuSpriteColorView;
typedef struct StatusMenuSpriteView {
    u32 unk0; StatusMenuSpriteColorView *unk4; u8 unk8[0xC]; f32 unk14,unk18;
} StatusMenuSpriteView;
typedef struct StatusMenuSpriteLayout {
    f32 unk0,unk4; s32 unk8,unkC; f32 unk10,unk14,unk18,unk1C;
    StatusMenuSpriteView **unk20; StatusMenuSpritePosition *unk24;
    s8 unk28; u8 unk29[3]; StatusMenuSpriteView **unk2C;
    StatusMenuSpritePosition *unk30; s8 unk34; u8 unk35[3];
    StatusMenuSpriteView **unk38; StatusMenuSpritePosition *unk3C;
    s8 unk40; u8 unk41[3]; StatusMenuSpriteView *unk44;
} StatusMenuSpriteLayout;
typedef struct StatusMenuAnimation {
    u32 unk0; f32 unk4,unk8,unkC,unk10,unk14,unk18,unk1C,unk20;
    f32 unk24,unk28,unk2C,unk30,unk34,unk38; s32 unk3C;
    u8 unk40,unk41; s16 unk42,unk44,unk46; u8 unk48[0x24];
} StatusMenuAnimation;
typedef struct StatusMenuWidget {
    s32 unk0,unk4; StatusMenuAnimation unk8;
    StatusMenuSpriteLayout unk74; void *unkBC;
} StatusMenuWidget;
typedef struct StatusMenuState {
    s32 unk0,unk4,unk8,unkC,unk10,unk14,unk18,unk1C,unk20;
    s32 unk24,unk28,unk2C,unk30,unk34,unk38,unk3C,unk40,unk44;
    s32 unk48,unk4C,unk50,unk54,unk58,unk5C,unk60,unk64,unk68,unk6C,unk70;
    f32 unk74;
} StatusMenuState;
typedef struct StatusMenuParentWork { StatusMenuState *unk0; } StatusMenuParentWork;
typedef struct StatusMenuContext {
    s8 *party; void *ship,*shipStats; s8 partyCount; u8 unkD[3];
    UnkTask *tasks[185]; s32 unk2F4[22]; f32 unk34C,unk350,unk354,unk358;
} StatusMenuContext;
typedef struct StatusMenuListRow {
    u8 unk0; s8 unk1; u16 unk2; s16 unk4,unk6,unk8,unkA; void *unkC; s32 unk10;
} StatusMenuListRow;
typedef struct StatusMenuListQuery {
    s32 unk0,unk4; u8 unk8; s8 unk9,unkA; u8 unkB[5]; StatusMenuListRow unk10[6];
} StatusMenuListQuery;
typedef union StatusMenuPlayerView {
    CharacterRecord entries[8];
    struct { u8 unk0[0x328]; s8 party[8]; u8 unk330[0x1C]; s32 money; u8 unk350[0x1218]; u8 ship[0x2C]; } fields;
} StatusMenuPlayerView;
typedef struct StatusMenuDerivedStatsView {
    u8 unk0[0x2D0]; s16 unk2D0; u8 unk2D2[2]; u8 partyCount; u8 unk2D5[7]; u8 shipStats[4];
} StatusMenuDerivedStatsView;
typedef struct StatusMenuGameModeView { u8 unk0[6]; s8 unk6; u8 unk7[0x71]; } StatusMenuGameModeView;
typedef struct StatusMenuItemIconView { u8 unk0[0x12]; s8 unk12; u8 unk13[0x11]; } StatusMenuItemIconView;
typedef struct StatusMenuItemDetail {
    u8 equipmentCategory,itemCategory,unk2[2]; s32 itemId; void *name; u32 equippableCharacters; s32 effect16,effect17,effect1,effect18,effect19,effect20,effect4;
} StatusMenuItemDetail;
typedef struct StatusMenuLabelConfig {
    s32 primaryText,primaryValue,secondaryText,secondaryValue,crewIndex; s8 labelSelector; u8 unk15[3]; s32 labelKind;
} StatusMenuLabelConfig;
typedef struct StatusMenuPairConfig { s32 mode,value; } StatusMenuPairConfig;
typedef struct StatusMenuCharacterConfigView { u8 unk0[3],characterIndex; } StatusMenuCharacterConfigView;
typedef struct StatusMenuDrawState { u32 controlFlags,attributeAndMask,attributeOrMask,materialR,materialG,materialB,materialA,sourceBlend,destinationBlend; } StatusMenuDrawState;

/* Keep the caller's original zero-pool reference throughout initialization. */
#define STATUS_MENU_WIDGETS_INITIALIZE_POOL(w,x,y,flag,scale,zero) do { \
    (w)->unk8.unkC=(x); (w)->unk8.unk10=(y); \
    (w)->unk8.unk4=(x); (w)->unk8.unk8=(y); \
    (w)->unk8.unk24=(zero); (w)->unk8.unk28=(zero); \
    (w)->unk8.unk2C=(zero); (w)->unk8.unk30=(zero); \
    (w)->unk8.unk14=(zero); (w)->unk8.unk18=(zero); \
    (w)->unk8.unk1C=(zero); (w)->unk8.unk20=(zero); \
    (w)->unk8.unk42=0; (w)->unk8.unk46=0; (w)->unk8.unk44=0; \
    (w)->unk8.unk40=(flag); (w)->unk8.unk34=(scale); \
    (w)->unk8.unk38=1.0f; (w)->unk8.unk3C=0; (w)->unk8.unk41=0; \
} while(0)

#ifdef __MWERKS__
typedef char StatusMenuAnimationSize[sizeof(StatusMenuAnimation)==0x6C?1:-1];
typedef char StatusMenuWidgetSize[sizeof(StatusMenuWidget)==0xC0?1:-1];
typedef char StatusMenuSpriteLayoutSize[sizeof(StatusMenuSpriteLayout)==0x48?1:-1];
typedef char StatusMenuStateSize[sizeof(StatusMenuState)==0x78?1:-1];
typedef char StatusMenuContextSize[sizeof(StatusMenuContext)==0x35C?1:-1];
typedef char StatusMenuListQuerySize[sizeof(StatusMenuListQuery)==0x88?1:-1];
typedef char StatusMenuItemIconViewSize[sizeof(StatusMenuItemIconView)==0x24?1:-1];
typedef char StatusMenuItemDetailSize[sizeof(StatusMenuItemDetail)==0x2C?1:-1];
typedef char StatusMenuLabelConfigSize[sizeof(StatusMenuLabelConfig)==0x1C?1:-1];
#endif

void statusMenuDrawAnimatedComparisonMarker(StatusMenuWidget *);
s32 statusMenuGetItemEffect6(s32),statusMenuGetItemEffect4(s32),statusMenuGetItemEffect3(s32),statusMenuGetItemEffect2(s32),statusMenuGetShipEquipmentIconKind(s32);
void personTintSprite(s32,StatusMenuSpriteView *);
s8 countSetBits(u32); s32 fn_801953B0(void),statusMenuCanShowShipPanels(void);
void fn_8019540C(void),statusMenuRefreshEquipmentComparisonCache(void),statusMenuSetHelpText(s32);
s8 statusMenuGetSelectedEntryEnabled(StatusMenuListQuery *);
StatusMenuState *statusMenuQueryCurrentActionList(StatusMenuListQuery *);
void statusMenuFinishAnimationsAndHideWidgets(void); s32 statusMenuGetCharacterActionMask(s32),actorHasAnyLearnedSkill(s32);
void statusMenuSetComparisonCharacter(s32),statusMenuSetStatPanelCharacter(s32),statusMenuFinishWidgetAnimations(void); s32 statusMenuHasActiveWidgetAnimation(void);
void statusMenuSetCurrentMenu(s32),statusMenuResetMenus(void);
void statusMenuSetControlFlags(StatusMenuState *,s32,s32,s32,s32,s32);
void *fn_80195B34(void *); void statusMenuLoadItemDetailCache(s32,s32,s32);
s32 statusMenuGetListPageCount(s32,s32,s32,s32),statusMenuCountListPageEntries(s32,s32,s32,s32);
void statusMenuQueryListPage(StatusMenuListQuery *,s32,s32,s32,s32);
void statusMenuUpdate(void),statusMenuRequestClose(void),statusMenuDrawBackgroundAndCounters(void),statusMenuRequestWidgetShutdown(void),statusMenuCreateWidgets(void);
void statusMenuCreateRankLabel(void),statusMenuCreateCompanionDetailWidgets(void),statusMenuCreateTextCountLabels(void),statusMenuCreateCharacterComparisonPanels(s32);
void statusMenuCreateIconSelector(void),statusMenuCreateHelpTextWidget(void),statusMenuCreateCharacterStatPanels(s32),statusMenuCreateEquipmentComparisonDetails(s32),statusMenuCreateEquippedItemDetails(s32),statusMenuCreateSelectionCursor(s32);
void statusMenuCreateEquipmentListWidgets(s32),statusMenuCreateScope2ListWidgets(s32),statusMenuCreateScope1ListWidgets(s32),statusMenuCreateInventoryListWidgets(s32),statusMenuCreateOptionWidgets(void);
void fn_80198118(void),fn_8019844C(void),statusMenuCreateCrewComparisonWidgets(void),statusMenuCreateEmptyGridWidget(void),fn_80198A0C(void);
void fn_80198B80(void),fn_80198CF4(void),fn_80198E90(void),statusMenuCreatePartyStatGrid(void),statusMenuCreateScope4ListWidgets(s32);
void fn_8019936C(void),statusMenuCreateShipEquipmentSlotPanels(void),statusMenuCreateShipStatAndComparisonPanels(void),statusMenuCreateShipOverviewPanel(void),statusMenuCreatePartyMemberWidgets(void),statusMenuBindPlayerAndShipContext(void);
void statusMenuSetWidgetOpacity(StatusMenuAnimation *,f32),statusMenuSetWidgetFadeEnabled(StatusMenuAnimation *,s32);
void statusMenuSetWidgetPosition(StatusMenuAnimation *,f32,f32),statusMenuSetWidgetTargetPosition(StatusMenuAnimation *,f32,f32);
void statusMenuDrawWidgetFrame(StatusMenuWidget *),statusMenuUpdateWidgetAnimation(StatusMenuAnimation *),widgetFreeBuffers(StatusMenuWidget *);
StatusMenuSpriteView *spriteSetSlotInGroup(StatusMenuSpriteLayout *,s32,StatusMenuSpriteView *,s32,s32,s32);
void initAllocSpriteGroupArrays(StatusMenuSpriteLayout *,s32,s32,s32);
s32 menuFindNextEnabledItem(u32,s32,s32,s32,s32);
void statusMenuDrawSignedNumber(s32,u32,s32,f32,f32,f32);
void drawDigitSprite(void *,s32,s32,u32,s32,f32,f32,f32);
StatusMenuSpriteView *statusMenuGetWideDigitSprite(s32),*statusMenuGetNarrowDigitSprite(s32);
void statusMenuInitPairConfig(StatusMenuPairConfig *,s32,s32),statusMenuProgressWidgetTask(UnkTask *);

#endif
