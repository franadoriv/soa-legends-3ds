#include "game/shop/wshop_panels.h"
#include "game/system/game_state.h"

typedef wshopPanelTask Task;
typedef wshopPanelAnimation Animation;
typedef wshopPanelCursor Cursor;
typedef wshopPanelSelector Selector;
typedef wshopPanelControl Control;
typedef struct Vec2 { f32 x, y; } Vec2;
typedef struct Item { s16 itemId; s8 count; u8 unk3; } Item;
typedef struct Actor {
    const char *nameText; s8 characterId; u8 statusBytes[5]; s16 equipment[3]; s16 currentHP,maximumHP; u8 unk14[0x10];
} Actor;
typedef struct Gear { s16 itemId; u8 unk2[8]; } Gear;
typedef struct wshopRoster {
    u8 unk0,unk1,unk2,unk3; s16 unk4; u16 selectedItemOrEntry; u8 unk8[4],compareMode[4],unk10[0x25]; u8 memberCount; u8 unk36[2];
    Actor actors[4]; const char *shipNameText; u8 unkCC[0xC]; Gear gear[4]; u8 unk100[0xA]; s16 accessories[3];
    u8 unk110[0xC]; u32 pendingMoney,resultingMoney,moneyTransferStep; u8 unk128[0xD0];
    Task *children[19];
} wshopRoster;
typedef struct ItemCategory { u32 count; Item *items[80]; } ItemCategory;
typedef struct Inventory { ItemCategory first[4]; u32 count; Item *items[110]; } Inventory;
typedef struct wshopStockEntry { s8 status,disabled; s16 itemOrEntryId; u16 unk4; } wshopStockEntry;
typedef struct ShopList { u8 unk0[4]; u16 pageCount,entryCount; wshopStockEntry slots[]; } ShopList;
typedef struct wshopItemDescriptor { s16 itemId,category,unk4,unk6,unk8,unkA,unkC,unkE,unk10,unk12,unk14,unk16; } wshopItemDescriptor;
typedef struct ShipValues { s16 unk0,unk2,unk4,values[9]; u32 colors[9]; } ShipValues;
typedef struct ShipPanel { ShipValues before,after; wshopItemDescriptor oldItem,newItem; } ShipPanel;
typedef struct ActorValues { s16 itemId,unk2,weaponElement,values[7]; u8 unk14[4]; u32 colors[7]; } ActorValues;
typedef struct ActorPanel { u8 memberIndex,unk1[3]; wshopItemDescriptor oldItem,newItem; ActorValues before,after; } ActorPanel;
typedef struct wshopComparisons { ActorPanel actors[4]; ShipPanel ship[4]; } wshopComparisons;
typedef struct wshopRootView {
    u8 unk0[0x24]; wshopRoster *roster; wshopComparisons *comparisons; ShopList *stock; Inventory *inventory;
} wshopRootView;
typedef struct TextRecord { const char *unk0,*unk4,*unk8; u8 unkC[0x1C]; } TextRecord;
typedef struct DetailRecord { u8 unk0[4]; const char *titleText; u8 unk8[0x60]; } DetailRecord;
typedef struct ShortRecord { const char *titleText; u8 unk4[0xC]; } ShortRecord;
typedef struct FloatPair { f32 y,priority; } FloatPair;
typedef struct LabelRecord { const char *text; f32 xOffset; } LabelRecord;
typedef struct Sprite { u8 unk0[8]; u32 partCount; } Sprite;
typedef struct MenuSpriteResources { void *model,*unk4,*textureBank,*secondaryTextureBank,*auxiliaryTextureBank,*spriteArchive0,*spriteArchive1,*spriteArchive2,*spriteArchive3; } MenuSpriteResources;
typedef struct Labels { const char *unk0[6]; const char *emptyMemberText; } Labels;
typedef struct Controller { u32 unk0,unk4,unk8; } Controller;

#ifdef __MWERKS__
typedef char ItemSize[sizeof(Item) == 0x4 ? 1 : -1];
typedef char ActorSize[sizeof(Actor) == 0x24 ? 1 : -1];
typedef char GearSize[sizeof(Gear) == 0xA ? 1 : -1];
typedef char RosterSize[sizeof(wshopRoster) == 0x244 ? 1 : -1];
typedef char InventorySize[sizeof(Inventory) == 0x6CC ? 1 : -1];
typedef char StockSize[sizeof(wshopStockEntry) == 0x6 ? 1 : -1];
typedef char ShopListSize[sizeof(ShopList) == 0x8 ? 1 : -1];
typedef char DescriptorSize[sizeof(wshopItemDescriptor) == 0x18 ? 1 : -1];
typedef char ShipValuesSize[sizeof(ShipValues) == 0x3C ? 1 : -1];
typedef char ShipPanelSize[sizeof(ShipPanel) == 0xA8 ? 1 : -1];
typedef char ActorValuesSize[sizeof(ActorValues) == 0x34 ? 1 : -1];
typedef char ActorPanelSize[sizeof(ActorPanel) == 0x9C ? 1 : -1];
typedef char StatsUISize[sizeof(wshopComparisons) == 0x510 ? 1 : -1];
typedef char TextRecordSize[sizeof(TextRecord) == 0x28 ? 1 : -1];
typedef char DetailRecordSize[sizeof(DetailRecord) == 0x68 ? 1 : -1];
typedef char ShortRecordSize[sizeof(ShortRecord) == 0x10 ? 1 : -1];
#endif

extern wshopRootView *lbl_803471B8;
extern MenuSpriteResources lbl_803082D0;
extern Labels lbl_802EBF60;
extern TextRecord lbl_802ED258[];
extern DetailRecord lbl_802EC0A0[];
extern ShortRecord lbl_802ED218[];
extern FloatPair lbl_802B8F20[];
extern f32 lbl_802B8F40[],lbl_802B8F58[],lbl_802B8EDC[];
extern LabelRecord lbl_802EC01C[];
extern const char *lbl_80346810[];
extern const char *lbl_802EC04C[];
extern Controller *lbl_80311A60[];
extern u16 lbl_803473BC;
extern u8 lbl_803473BF;
extern s32 lbl_803475D8;
#define ROSTER (lbl_803471B8->roster)

extern Task *taskCreateAfterParent(Task *, wshopPanelCallback);
extern void *fn_801E1A74(s32,u32);
extern void menuAnimSetCollapsed(Animation *), menuAnimSetExpanded(Animation *);
extern void menuAnimUpdateEdgePoints(Animation *), animationUpdate(Animation *);
extern void animationFinishImmediately(Animation *), fn_801C3A8C(Task *);
extern s32 menuAnimIsActive(Animation *);
extern void menuAnimSetMoveTarget(Animation *,u16,s32,f32,f32);
extern void menuAnimSetMoveTargetX(Animation *,u16,s32,f32);
extern void animSetStateAndDelay(Animation *,u16,u16);
extern s8 wshopGetDiscoveryInfoTier(s16),inventoryGetItemCount(s16);
extern u8 itemGetSellRatePercent(s16);
extern u16 itemGetPrice(s16);
extern s16 itemGetCategory(s16);
extern const char *itemGetName(s16);
extern s16 wshopGetShipSlotEquipStatus(s32,s32);
extern u32 wshopPlaySound(s16);
extern s32 inputGetButtonPressWithRepeat(s32,s32);
extern void textSetPriority(f32),textSetColor(u32),textPopColor(s32),textPushColor(void);
extern f32 textGetPriority(void),njCos(s32),njSin(s32);
extern void *textQueueString(s16,s16,const char *);
extern void *textQueueDecimalNumber(s16,s16,u32,u16);
extern void menuDrawAuxBankSprite(f32,f32,f32);
extern void menuDrawLayout(void *,const void *,u32,const void *,f32,f32,f32);
extern void drawLayoutEntry(void *,const void *,u32,const void *,u16,f32,f32,f32);
extern Sprite *spriteImageArchiveGetImage(void *,s32);
extern void spriteDrawParts(void *);
extern void menuDrawSpriteGroupWithColor(void *,const void *);
extern char *strcpy(char *,const char *);

#pragma dont_inline on

extern f32 lbl_8034B91C;
extern f32 lbl_8034B920;
extern f32 lbl_8034B924;
extern f32 lbl_8034B928;
extern f32 lbl_8034B92C;
extern f32 lbl_8034B930;
extern f32 lbl_8034B934;
extern f32 lbl_8034B938;
extern f32 lbl_8034B93C;
extern f32 lbl_8034B940;
extern f32 lbl_8034B948;
extern f32 lbl_8034B95C;
extern f32 lbl_8034B960;
extern f32 lbl_8034B964;
extern f32 lbl_8034B968;
extern f32 lbl_8034B96C;
extern f32 lbl_8034B970;
extern f32 lbl_8034B974;
extern f32 lbl_8034B978;
extern f32 lbl_8034B97C;
extern f32 lbl_8034B980;
extern f32 lbl_8034B988;
extern f32 lbl_8034B98C;
extern f32 lbl_8034B990;
extern f32 lbl_8034B994;
extern f32 lbl_8034B998;
extern f32 lbl_8034B99C;
extern f32 lbl_8034B9A0;
extern f32 lbl_8034B9A4;
extern f32 lbl_8034B9A8;
extern f32 lbl_8034B9AC;
extern f32 lbl_8034B9B0;
extern f32 lbl_8034B9B4;
extern f32 lbl_8034B9B8;
extern f32 lbl_8034B9BC;
extern f32 lbl_8034B9C0;
extern f32 lbl_8034B9C4;
extern f32 lbl_8034B9C8;
extern f32 lbl_8034B9CC;
extern f32 lbl_8034B9D0;
extern f32 lbl_8034B9D4;
extern f32 lbl_8034B9D8;
extern f64 lbl_8034B9E0;
extern f32 lbl_8034B9E8;
extern f32 lbl_8034B9EC;
extern f32 lbl_8034B9F0;
extern f32 lbl_8034B9F4;
extern f32 lbl_8034B9F8;
extern f32 lbl_8034B9FC;
extern f32 lbl_8034BA00;
extern f32 lbl_8034BA04;
extern f32 lbl_8034BA08;
extern f32 lbl_8034BA0C;
extern f32 lbl_8034BA10;
extern f32 lbl_8034BA14;
extern f32 lbl_8034BA18;
extern f32 lbl_8034BA1C;
extern f32 lbl_8034BA20;
extern f32 lbl_8034BA2C;
extern f32 lbl_8034BA30;

extern f32 lbl_8034BAC8;
extern f32 lbl_8034BACC;
extern f32 lbl_8034BAD0;
extern f32 lbl_8034BAD4;
extern f32 lbl_8034BAD8;
extern f32 lbl_8034BADC;
extern f32 lbl_8034BAE0;
extern f32 lbl_8034BAE4;
extern f32 lbl_8034BAE8;
extern f32 lbl_8034BAEC;

typedef struct Vec3 { f32 x,y,z; } Vec3;
typedef struct LayoutEntry { u16 bank,entry; f32 x,y,priority; u16 textureBank,flags; } LayoutEntry;
typedef struct LayoutGroup { const LayoutEntry *entries; u32 count; } LayoutGroup;
typedef struct SelectorLayout { const LayoutEntry *entries; u16 unk4,pulseEnabled; u8 unk8[8]; } SelectorLayout;
typedef struct wshopLayoutPool {
    u8 unk0[0x4C]; LayoutEntry arrow;
    u8 unk60[0x6C8]; LayoutEntry compareBase[2],comparePulse;
    LayoutGroup comparisonFrames[4]; LayoutEntry comparisonIcons[4]; LayoutEntry categoryBase[3];
    u8 unk810[0xC8]; LayoutEntry emptyCategory;
    LayoutGroup categories[5];
    u8 unk914[0x3D4]; LayoutGroup detailFrames[5]; u8 unkD10[0x84]; LayoutEntry characterFooter;
    u8 unkDA8[0x3C]; LayoutEntry characterIcons[7]; u8 unkE70[0xC];
    LayoutGroup characterLabels[6]; u8 unkEAC[0x130];
    LayoutEntry characterBase[2]; u8 unk1004[0x104];
    LayoutGroup choices[6]; LayoutEntry choiceFooter;
    u8 unk114C[0x12D0]; u32 iconColors[6];
    Vec2 overviewPositions[7],statPositions[7];
    s16 shipColumns[8],accessoryColumns[8];
} wshopLayoutPool;
#ifdef __MWERKS__
typedef char LayoutEntrySize[sizeof(LayoutEntry) == 0x14 ? 1 : -1];
typedef char LayoutGroupSize[sizeof(LayoutGroup) == 8 ? 1 : -1];
typedef char LayoutPoolSize[sizeof(wshopLayoutPool) == 0x24C4 ? 1 : -1];
#endif
extern wshopLayoutPool lbl_802B6A18;
extern LayoutEntry lbl_802B6A64[],lbl_802B6B0C[],lbl_802B6B5C[],lbl_802B6D8C[],lbl_802B6DD0[];
extern LayoutEntry lbl_802B6DF8[],lbl_802B6E48[],lbl_802B6EE8[],lbl_802B7720[],lbl_802B77AC[];
extern LayoutEntry lbl_802B7BC4[],lbl_802B7C00[],lbl_802B7C14[];
extern LayoutGroup lbl_802B6DA0[],lbl_802B79E4[],lbl_802B7B64[],lbl_802B7B94[];
extern SelectorLayout lbl_802B73A4[];
extern const char lbl_8034B984[];
extern s8 inventoryGetOwnedItemMask(void);
extern void drawNumberDigits(const Vec3 *,u16,u16,u32,f32);
s32 wshopBountySelectionState[2];


extern const char lbl_8034B944[],lbl_8034B94C[],lbl_8034B954[];
extern void menuDrawSignedNumber(s32,u16,f32,f32);

extern s32 wshopAnyChildAnimationActive(Task *);
extern void finishAllChildAnimations(Task *),wshopUpdateListCursorPosition(Task *),menuDestroyChildAtIndex(Task *,u16);
extern void wshopResetButtonRepeat(void),wshopLoadPartyAndShipStatus(void),wshopSetMoneyTransferStep(Task *),wshopReplaceSound(s16);
extern void itemRemoveFromInventory(s32,s32),wshopDrawTransactionQuantity(Task *,u16,f32);
extern const char *itemGetHelpText(s16);
Task *wshopCreateEntryStatusBanner(Task *parent);
Task *wshopCreatePurchaseResultBackdrop(Task *parent);
Task *wshopCreatePurchaseResultNamePanel(Task *parent);
Task *wshopCreateBountyList(Task *parent, u16 listMode);
Task *wshopCreateSpecialEntryList(Task *parent, u16 transactionMode);
Task *wshopCreateEquipmentComparisonPair(Task *parent, u8 panelKind, s16 memberOrCannonIndex);
Task *wshopCreateShipSlotPanel(Task *parent, s16 slotIndex, u16 accessoryMode, f32 brightness);
Task *wshopCreateEmptyMemberPanel(Task *parent);
Task *wshopCreateMemberStatusPanel(Task *parent, s16 rowIndex, u16 memberIndex);
Task *wshopCreateMemberStatusPanelWithBrightness(Task *parent, s16 rowIndex, u16 memberIndex, f32 brightness);
Task *wshopCreateElementSelector(Task *parent);
Task *wshopCreateItemQuantityPanel(Task *parent);
Task *wshopCreateItemDetailsPanel(Task *parent);
Task *wshopCreateSellInventoryPanel(Task *parent);
Task *wshopCreateTransactionTotalsPanel(Task *parent, u16 transactionMode);
Task *wshopCreateItemComparisonPanel(Task *parent);
Task *wshopCreateBuyItemList(Task *parent);
Task *wshopCreateBountyDetailsPanel(Task *parent, f32 priority);
Task *wshopCreateHelpPanel(Task *parent, f32 priority);
Task *wshopCreateMenuOption(Task *parent, s16 optionIndex, f32 y);
Task *wshopCreateTitlePanel(Task *parent);
Task *wshopCreateCurrencyPanel(Task *parent);
void wshopBackdropTask(Task *);
void wshopEntryStatusBannerTask(Task *);
void wshopPurchaseResultBackdropTask(Task *);
void wshopPurchaseResultNameTask(Task *);
void wshopBountyListTask(Task *);
void wshopSpecialEntryListTask(Task *);
void wshopDrawSpecialEntryPage(Task *);
void wshopEquipmentComparisonPairTask(Task *);
void wshopDrawEquipmentComparisonPair(Task *);
void wshopShipSlotPanelTask(Task *);
void wshopDrawShipAccessorySlot(Task *);
void drawShipWeaponSlot(Task *);
void wshopMemberPanelTask(Task *);
void wshopDrawMemberStatus(Task *);
void wshopDrawEmptyMemberText(Task *);
void wshopElementSelectorTask(Task *);
void wshopItemQuantityPanelTask(Task *);
void wshopItemDetailsTask(Task *);
void wshopSellInventoryTask(Task *);
void inventoryDrawItemPage(Task *);
void wshopTransactionTotalsTask(Task *);
void wshopItemComparisonTask(Task *);
void wshopDrawItemComparison(Task *);
void wshopDrawShipAccessorySlotStats(Task *);
void wshopDrawShipAccessorySlotDiffs(Task *);
void wshopDrawShipWeaponSlotStats(Task *);
void wshopDrawShipWeaponSlotDiffs(Task *);
void wshopBuyItemListTask(Task *);
void wshopDrawPulsingSelector(Task *);
void wshopBountyDetailsTask(Task *);
void wshopHelpPanelTask(Task *);
void wshopDrawHelpContinueArrow(Task *);
void wshopMenuOptionTask(Task *);
void wshopTitlePanelTask(Task *);
void currencyDisplayTaskUpdate(Task *);
void drawBountyEntryInfo(Task *);
void wshopDrawBountyListEntries(Task *);
void payoutPendingCurrencyStep(Task *);
s32 itemSellAdjustQuantity(s32,s16 *,s16);
s32 itemGetSellPrice(u16);
void wshopStepSellCategory(Task *,u8);
s16 wshopGetSelectedSellItemId(Task *);
s32 wshopHasSellableItems(void);
u16 wshopGetSellCategoryCount(u16),itemCountEquipped(s16);
s32 wshopCollectSellableMiscItems(Item **),wshopCollectSellableEquipment(Item *,Item **,u32);
s32 wshopGetItemPanelKind(s16);
void itemDrawIcon(Animation *,const Vec2 *,s16,s32,s16,s16,f32);
void wshopSlideInItemComparison(Task *,s16),wshopSetComparisonItem(Task *,s16);
void wshopSetHelpText(const char *);
void wshopDrawBountyStatusText(s16,s16,s16),wshopDrawBountyNameAndReward(s16,s16,s16,s16,s16);
void wshopDrawShipItemStatDiffs(s16,s16,s16,s16);





































































































typedef struct wshopSpriteDraw { Sprite *sprite; f32 priority,brightness,alpha; void *textureBank; u32 color; u16 flags; } wshopSpriteDraw;
typedef struct Vertex { f32 x,y,z; u32 color; } Vertex;
typedef struct WeaponInfo { u8 unk0[0x11]; s8 unk11; u8 unk12[0xE]; } WeaponInfo;
typedef struct ShipInfo { u8 unk0[0x12]; s8 unk12; u8 unk13[0x11]; } ShipInfo;
typedef struct Progress { u8 unk0[0x64]; s8 statuses[8]; } Progress;
typedef struct ProgressFlags {
    u32 unk0,unk4; u8 unk8[0x10]; u32 unk18,unk1C; u8 unk20[0x10]; u32 unk30;
    u8 unk34[0x134]; u32 unk168,unk16C,unk170;
} ProgressFlags;
typedef struct TextPair { const char *activeText,*completedText; } TextPair;
typedef struct ProgressLabels { const char *names[8],*captions[8]; } ProgressLabels;
extern Progress lbl_80310A1C;
extern ProgressFlags lbl_80310B3C;
extern ProgressLabels lbl_802EBF7C;
extern u32 wshopBountyRewards[];
extern TextPair lbl_802EBFDC[];
extern const char lbl_802B8F70[],lbl_802B8F80[],lbl_802B8F94[],lbl_8034BA24[],lbl_8034B86C[];
extern const Vertex lbl_802B8EF0[3];
extern const WeaponInfo lbl_802C5790[];
extern const ShipInfo lbl_802D7E4C[];
extern const u16 lbl_8034B808[],lbl_802B6AF0[],lbl_802B6B00[];
extern f32 priorityToDepth(f32);
extern void fn_80290ED4(const Vertex *,u32,u32);
extern void menuDrawSpriteGroup(Sprite *,void *,u16,f32,f32,f32,f32,f32);



















typedef struct StatColumns { s16 first[4],second[4]; } StatColumns;
extern const StatColumns lbl_802B8EBC,lbl_802B8ECC;
extern s32 wshopFillShipItemDescriptor(wshopItemDescriptor *,s32),wshopFillMemberItemDescriptor(wshopItemDescriptor *,s32);
extern const char *itemGetDisplayName(s32);
extern u32 wshopGetDiscoveryTransactionAmount(u16,u16);
extern const char *wshopGetDiscoveryInfoText(u16);
















extern void WshopEquipMakeParametaS(s32,s32);
extern const char lbl_8034B914[],lbl_8034B918[];

/* [V] Every caller of 801B4F78 passes ship equipment kinds 5/6 or the
 * -1 empty slot. 801C2CF4 initializes all eight fields read below there. */

















extern void WshopEquipMakeParameta(s32,s32);
extern s32 itemGetEquipAvailability(s32,s32),wshopSlotHasEquippedItem(s16,u8);




typedef struct RootTask {
wshopPanelCallback unk0;
Task *unk4,*unk8;
u8 unkC[4]; u32 unk10; s32 unk14;
u8 unk18,unk19,unk1A,unk1B; u32 unk1C; f32 unk20;
wshopRoster *unk24; Animation *unk28,*unk2C; Inventory *unk30;
void *unk34; Selector *unk38; void *unk3C;
} RootTask;


Task *wshopCreateEntryStatusBanner(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopEntryStatusBannerTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = lbl_8034B89C;
    child->animation->unkC = lbl_8034B89C;
    child->animation->y = lbl_8034B8A0;
    child->animation->unk10 = lbl_8034B8A0;
    child->animation->unk1C = lbl_8034B8A4;
    child->animation->unk20 = lbl_8034B8A4;
    child->animation->unk38 = lbl_8034B878;
    child->animation->unk34 = lbl_8034B878;
    child->animation->priority = lbl_8034B8A8;
    child->secondaryAnimation = 0;
    menuAnimSetCollapsed(child->animation);
    menuAnimUpdateEdgePoints(child->animation);
    return child;
}

Task *wshopCreatePurchaseResultBackdrop(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopPurchaseResultBackdropTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = lbl_8034B8B8;
    child->animation->unkC = lbl_8034B8B8;
    child->animation->y = lbl_8034B8BC;
    child->animation->unk10 = lbl_8034B8BC;
    child->animation->unk1C = lbl_8034B8A4;
    child->animation->unk20 = lbl_8034B8A4;
    child->animation->unk38 = lbl_8034B878;
    child->animation->unk34 = lbl_8034B878;
    child->animation->priority = lbl_8034B8C0;
    child->secondaryAnimation = 0;
    menuAnimSetCollapsed(child->animation);
    return child;
}

Task *wshopCreatePurchaseResultNamePanel(Task *parent) {
    Task *child;
    s8 entryStage;

    child = taskCreateAfterParent(parent, wshopPurchaseResultNameTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    entryStage = wshopGetDiscoveryInfoTier((s16) ROSTER->selectedItemOrEntry);
    switch (entryStage) {                              
    case 0:
        child->animation->unk4C = lbl_802ED258[ROSTER->selectedItemOrEntry].unk0;
        break;
    case 1:
        child->animation->unk4C = lbl_802ED258[ROSTER->selectedItemOrEntry].unk8;
        break;
    case 2:
        child->animation->unk4C = lbl_802ED258[ROSTER->selectedItemOrEntry].unk4;
        break;
    default:
        child->animation->unk4C = 0;
        break;
    }
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = lbl_8034B8C4;
    child->animation->unkC = lbl_8034B8C4;
    child->animation->y = lbl_8034B8C8;
    child->animation->unk10 = lbl_8034B8C8;
    child->animation->unk1C = lbl_8034B8A4;
    child->animation->unk20 = lbl_8034B8A4;
    child->animation->unk38 = lbl_8034B878;
    child->animation->unk34 = lbl_8034B878;
    child->animation->priority = lbl_8034B8CC;
    child->secondaryAnimation = 0;
    menuAnimSetCollapsed(child->animation);
    menuAnimUpdateEdgePoints(child->animation);
    return child;
}

Task *wshopCreateBountyList(Task *parent, u16 listMode) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopBountyListTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->cursor = fn_801E1A74(1, 0x20U);
    child->selector = fn_801E1A74(1, 0x18U);
    child->secondaryAnimation = 0;
    child->control->unk8 = (s32) listMode;
    child->cursor->imageIndex = 4;
    child->cursor->flags = 3;
    child->cursor->pageIndex = 0;
    child->cursor->rowIndex = 0;
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = lbl_8034B8E4;
    child->animation->unkC = lbl_8034B8E4;
    child->animation->y = lbl_8034B8E8;
    child->animation->unk10 = lbl_8034B8E8;
    child->animation->unk1C = lbl_8034B8A4;
    child->animation->unk20 = lbl_8034B8A4;
    child->animation->unk38 = lbl_8034B878;
    child->animation->unk34 = lbl_8034B878;
    child->animation->priority = lbl_8034B8EC;
    menuAnimSetCollapsed(child->animation);
    return child;
}

Task *wshopCreateSpecialEntryList(Task *parent, u16 transactionMode) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopSpecialEntryListTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->cursor = fn_801E1A74(1, 0x20U);
    child->selector = fn_801E1A74(1, 0x18U);
    child->secondaryAnimation = 0;
    child->control->unk8 = (s32) transactionMode;
    child->cursor->imageIndex = 4;
    child->cursor->flags = 3;
    child->cursor->pageIndex = 0;
    child->cursor->rowIndex = 0;
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = lbl_8034B8E4;
    child->animation->unkC = lbl_8034B8E4;
    child->animation->y = lbl_8034B8E8;
    child->animation->unk10 = lbl_8034B8E8;
    child->animation->unk1C = lbl_8034B8A4;
    child->animation->unk20 = lbl_8034B8A4;
    child->animation->unk38 = lbl_8034B878;
    child->animation->unk34 = lbl_8034B878;
    child->animation->priority = lbl_8034B8EC;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateEquipmentComparisonPair - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateEquipmentComparisonPair(Task *parent, u8 panelKind, s16 memberOrCannonIndex) {
    Task *child;
    Animation *animation;
    Animation *secondaryAnimation;
    f32 primaryY;
    f32 secondaryY;
    f32 primaryPriority;
    f32 secondaryPriority;
    f32 primaryBrightness;
    f32 secondaryBrightness;
    s32 isAlternatePanel;
    s32 layoutByteOffset;

    child = taskCreateAfterParent(parent, wshopEquipmentComparisonPairTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    layoutByteOffset = (panelKind * 4) & 0x3FC;
    animation = child->animation;
    animation->unk40 = 0;
    primaryY = lbl_802B8F40[panelKind];
    child->animation->x = 648.0f;
    child->animation->unkC = 648.0f;
    child->animation->y = primaryY;
    child->animation->unk10 = primaryY;
    menuAnimSetCollapsed(child->animation);
    if (panelKind == 0) {
        primaryPriority = -4600.0f;
    } else {
        primaryPriority = -4700.0f;
    }
    isAlternatePanel = panelKind & 1;
    child->animation->priority = primaryPriority;
    if (isAlternatePanel == 0) {
        primaryBrightness = 0.7f;
    } else {
        primaryBrightness = 1.0f;
    }
    child->animation->unk34 = primaryBrightness;
    child->animation->unk38 = 1.0f;
    child->animation->unk52 = 1;
    child->animation->unk54 = (s16) panelKind;
    child->animation->unk56 = memberOrCannonIndex;
    child->secondaryAnimation = fn_801E1A74(1, 0x6CU);
    secondaryAnimation = child->secondaryAnimation;
    secondaryAnimation->unk40 = 0;
    secondaryY = lbl_802B8F58[panelKind];
    child->secondaryAnimation->x = 648.0f;
    child->secondaryAnimation->unkC = 648.0f;
    child->secondaryAnimation->y = secondaryY;
    child->secondaryAnimation->unk10 = secondaryY;
    menuAnimSetCollapsed(child->secondaryAnimation);
    if (panelKind == 0) {
        secondaryPriority = -4650.0f;
    } else {
        secondaryPriority = -4750.0f;
    }
    child->secondaryAnimation->priority = secondaryPriority;
    if (isAlternatePanel == 0) {
        secondaryBrightness = 0.7f;
    } else {
        secondaryBrightness = 1.0f;
    }
    child->secondaryAnimation->unk34 = secondaryBrightness;
    child->secondaryAnimation->unk38 = 1.0f;
    child->secondaryAnimation->unk52 = 1;
    child->secondaryAnimation->unk54 = (s16) panelKind;
    child->control->hidden = 0;
    return child;
}

/* NON_MATCHING: wshopCreateShipSlotPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateShipSlotPanel(Task *parent, s16 slotIndex, u16 accessoryMode, f32 brightness) {
    Task *child;
    f32 rowY;
    s32 layoutByteOffset;

    child = taskCreateAfterParent(parent, wshopShipSlotPanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    layoutByteOffset = (slotIndex * 8) & 0x7FFF8;
    child->animation->unk38 = 1.0f;
    rowY = lbl_802B8F20[(u16)slotIndex].y;
    child->secondaryAnimation = 0;
    child->animation->unk56 = slotIndex;
    child->animation->unk54 = accessoryMode;
    child->animation->unk40 = 0;
    child->animation->unk34 = brightness;
    child->control->hidden = 0;
    child->animation->x = -348.0f;
    child->animation->unkC = -348.0f;
    child->animation->y = rowY;
    child->animation->unk10 = rowY;
    child->animation->priority = lbl_802B8F20[(u16)slotIndex].priority;
    child->animation->unk52 = 1;
    if (accessoryMode != 0) {
        child->control->unk48 = wshopDrawShipAccessorySlot;
    } else {
        child->control->unk48 = drawShipWeaponSlot;
    }
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateEmptyMemberPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateEmptyMemberPanel(Task *parent) {
    Task *child;
    Animation *animation;

    child = taskCreateAfterParent(parent, wshopMemberPanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->animation->unk54 = 4;
    child->control->unk6 = 6;
    child->secondaryAnimation = 0;
    child->control->unk48 = wshopDrawEmptyMemberText;
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = -348.0f;
    child->animation->unkC = -348.0f;
    child->animation->y = (f32) lbl_8034B930;
    child->animation->unk10 = (f32) lbl_8034B930;
    child->animation->priority = lbl_8034B934;
    animation = child->animation;
    animation->unk52 = 1;
    child->animation->unk4C = lbl_802EBF60.emptyMemberText;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateMemberStatusPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateMemberStatusPanel(Task *parent, s16 rowIndex, u16 memberIndex) {
    Task *child;
    Actor *member;
    f32 rowY;
    s32 memberByteOffset;
    s32 layoutByteOffset;
    u8 characterId;

    child = taskCreateAfterParent(parent, wshopMemberPanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    layoutByteOffset = (rowIndex * 8) & 0x7FFF8;
    child->animation->unk38 = 1.0f;
    rowY = lbl_802B8F20[(u16)rowIndex].y;
    memberByteOffset = memberIndex * 0x24;
    child->animation->unk34 = 1.0f;
    child->animation->unk56 = memberIndex;
    child->animation->unk54 = rowIndex;
    characterId = ROSTER->actors[memberIndex].characterId;
    child->control->unk6 = (s16) (s8) characterId;
    child->control->unk48 = wshopDrawMemberStatus;
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = -348.0f;
    child->animation->unkC = -348.0f;
    child->animation->y = rowY;
    child->animation->unk10 = rowY;
    child->animation->priority = lbl_802B8F20[(u16)rowIndex].priority;
    child->animation->unk52 = 1;
    member = &ROSTER->actors[memberIndex];
    child->animation->unk4C = member->nameText;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateMemberStatusPanelWithBrightness - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateMemberStatusPanelWithBrightness(Task *parent, s16 rowIndex, u16 memberIndex, f32 brightness) {
    Task *child;
    Actor *member;
    f32 rowY;
    s32 memberByteOffset;
    s32 layoutByteOffset;
    u8 characterId;

    child = taskCreateAfterParent(parent, wshopMemberPanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->animation->unk38 = 1.0f;
    layoutByteOffset = (rowIndex * 8) & 0x7FFF8;
    child->secondaryAnimation = 0;
    rowY = lbl_802B8F20[(u16)rowIndex].y;
    memberByteOffset = memberIndex * 0x24;
    child->animation->unk56 = memberIndex;
    child->animation->unk54 = rowIndex;
    characterId = ROSTER->actors[memberIndex].characterId;
    child->control->unk6 = (s16) (s8) characterId;
    child->control->unk48 = wshopDrawMemberStatus;
    child->animation->unk40 = 0;
    child->animation->unk34 = brightness;
    child->control->hidden = 0;
    child->animation->x = -348.0f;
    child->animation->unkC = -348.0f;
    child->animation->y = rowY;
    child->animation->unk10 = rowY;
    child->animation->priority = lbl_802B8F20[(u16)rowIndex].priority;
    child->animation->unk52 = 1;
    member = &ROSTER->actors[memberIndex];
    child->animation->unk4C = member->nameText;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateElementSelector - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateElementSelector(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopElementSelectorTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->cursor = fn_801E1A74(1, 0x20U);
    child->selector = fn_801E1A74(1, 0x18U);
    child->secondaryAnimation = 0;
    child->selector->layoutIndex = 3;
    child->selector->state = 0;
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->animation->priority = -4300.0f;
    child->animation->unk40 = 0;
    child->animation->unk54 = 0;
    child->animation->unk52 = 0;
    child->control->hidden = 0;
    child->animation->x = -348.0f;
    child->animation->unkC = -348.0f;
    child->animation->y = (f32) lbl_8034B978;
    child->animation->unk10 = (f32) lbl_8034B978;
    menuAnimSetCollapsed(child->animation);
    child->selector->state = 1;
    return child;
}

/* NON_MATCHING: wshopCreateItemQuantityPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateItemQuantityPanel(Task *parent) {
    Task *child;
    Animation *animation;

    child = taskCreateAfterParent(parent, wshopItemQuantityPanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->secondaryAnimation = 0;
    child->animation->unk54 = 0;
    child->control->hidden = 0;
    child->animation->x = -348.0f;
    child->animation->unkC = -348.0f;
    child->animation->y = 36.0f;
    child->animation->unk10 = 36.0f;
    child->animation->priority = lbl_8034B988;
    child->animation->unk52 = 0;
    animation = child->animation;
    animation->unk4C = itemGetName((s16) ROSTER->selectedItemOrEntry);
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateItemDetailsPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateItemDetailsPanel(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopItemDetailsTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->secondaryAnimation = 0;
    child->control->hidden = 0;
    child->animation->x = 648.0f;
    child->animation->unkC = 648.0f;
    child->animation->y = (f32) lbl_8034B990;
    child->animation->unk10 = (f32) lbl_8034B990;
    child->animation->unk54 = 0;
    child->animation->unk52 = 0;
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->animation->priority = (f32) lbl_8034B994;
    return child;
}

/* NON_MATCHING: wshopCreateSellInventoryPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateSellInventoryPanel(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopSellInventoryTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->cursor = fn_801E1A74(1, 0x20U);
    child->selector = fn_801E1A74(1, 0x18U);
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->selector->state = 0;
    child->secondaryAnimation = 0;
    child->cursor->imageIndex = 0;
    child->cursor->categoryIndex = 0;
    child->cursor->pageIndex = 0;
    child->cursor->rowIndex = 0;
    child->cursor->flags = 3;
    child->animation->unk54 = 0;
    child->animation->unk56 = 0;
    child->control->hidden = 0;
    child->animation->x = 648.0f;
    child->animation->unkC = 648.0f;
    child->animation->y = (f32) lbl_8034B9AC;
    child->animation->unk10 = (f32) lbl_8034B9AC;
    child->animation->priority = -4500.0f;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateTransactionTotalsPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateTransactionTotalsPanel(Task *parent, u16 transactionMode) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopTransactionTotalsTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->animation->priority = lbl_8034B994;
    child->animation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->secondaryAnimation = 0;
    child->animation->unk54 = 0;
    child->control->hidden = 0;
    child->animation->x = (f32) lbl_8034B9C8;
    child->animation->unkC = (f32) lbl_8034B9C8;
    child->animation->y = (f32) lbl_8034B9CC;
    child->animation->unk10 = (f32) lbl_8034B9CC;
    if (transactionMode == 0) {
        child->animation->unk4C = lbl_802EC04C[3];
    } else {
        child->animation->unk4C = lbl_802EC04C[4];
    }
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateItemComparisonPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateItemComparisonPanel(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopItemComparisonTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->secondaryAnimation = fn_801E1A74(1, 0x6CU);
    child->unk3C = fn_801E1A74(1, 0x9CU);
    child->control->hidden = 0;
    child->control->unk4 = 0;
    child->secondaryAnimation->unk54 = 0;
    child->animation->unk54 = 0;
    child->secondaryAnimation->unk52 = 4;
    child->animation->unk52 = 4;
    child->animation->priority = -4700.0f;
    child->secondaryAnimation->priority = -4750.0f;
    child->secondaryAnimation->unk40 = 0;
    child->animation->unk40 = 0;
    child->secondaryAnimation->unk34 = 1.0f;
    child->secondaryAnimation->unk38 = 1.0f;
    child->animation->unk34 = 1.0f;
    child->animation->unk38 = 1.0f;
    child->secondaryAnimation->x = (f32) lbl_8034B9EC;
    child->secondaryAnimation->unkC = (f32) lbl_8034B9EC;
    child->animation->x = (f32) lbl_8034B9EC;
    child->animation->unkC = (f32) lbl_8034B9EC;
    child->secondaryAnimation->y = (f32) lbl_8034B9F0;
    child->secondaryAnimation->unk10 = (f32) lbl_8034B9F0;
    child->animation->y = (f32) lbl_8034B9F0;
    child->animation->unk10 = (f32) lbl_8034B9F0;
    menuAnimSetCollapsed(child->animation);
    child->control->unk8 = -1;
    child->control->unkC = 0;
    child->control->unk10 = 0;
    return child;
}

Task *wshopCreateBuyItemList(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopBuyItemListTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->cursor = fn_801E1A74(1, 0x20U);
    child->selector = fn_801E1A74(1, 0x18U);
    child->secondaryAnimation = 0;
    child->selector->layoutIndex = 0;
    child->selector->state = 0;
    child->cursor->imageIndex = 0;
    child->cursor->flags = 3;
    child->animation->unk40 = 0;
    child->control->hidden = 0;
    child->animation->x = lbl_8034B8E4;
    child->animation->unkC = lbl_8034B8E4;
    child->animation->y = lbl_8034B8E8;
    child->animation->unk10 = lbl_8034B8E8;
    child->animation->unk1C = lbl_8034B8A4;
    child->animation->unk20 = lbl_8034B8A4;
    child->animation->unk38 = lbl_8034B878;
    child->animation->unk34 = lbl_8034B878;
    child->animation->priority = lbl_8034B8EC;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateBountyDetailsPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateBountyDetailsPanel(Task *parent, f32 priority) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopBountyDetailsTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->secondaryAnimation = 0;
    child->control->hidden = 0;
    child->animation->unk40 = 0;
    child->animation->x = 640.0f;
    child->animation->unkC = 640.0f;
    child->animation->y = (f32) lbl_8034BA0C;
    child->animation->unk10 = (f32) lbl_8034BA0C;
    child->animation->unk1C = 0.0f;
    child->animation->unk20 = 0.0f;
    child->animation->unk34 = 1.0f;
    child->animation->priority = priority;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateHelpPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateHelpPanel(Task *parent, f32 priority) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopHelpPanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->secondaryAnimation = 0;
    child->control->hidden = 0;
    child->animation->unk40 = 0;
    child->animation->x = 640.0f;
    child->animation->unkC = 640.0f;
    child->animation->y = (f32) lbl_8034BA0C;
    child->animation->unk10 = (f32) lbl_8034BA0C;
    child->animation->unk1C = 0.0f;
    child->animation->unk20 = 0.0f;
    child->animation->unk34 = 1.0f;
    child->animation->priority = priority;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateMenuOption - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateMenuOption(Task *parent, s16 optionIndex, f32 y) {
    Task *child;
    Animation *animation;
    f32 priority;

    child = taskCreateAfterParent(parent, wshopMenuOptionTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->secondaryAnimation = 0;
    child->secondaryAnimation = 0;
    priority = lbl_802B8EDC[(u16)optionIndex];
    child->animation->unk54 = optionIndex;
    child->control->hidden = 0;
    child->animation->unk40 = 1;
    child->animation->x = -260.0f;
    child->animation->unkC = -260.0f;
    child->animation->y = y;
    child->animation->unk10 = y;
    child->animation->priority = priority;
    child->animation->unk1C = 0.0f;
    child->animation->unk20 = 0.0f;
    animation = child->animation;
    animation->unk34 = 1.0f;
    child->animation->unk4C = lbl_802EC01C[(u16)optionIndex].text;
    child->animation->unk56 = optionIndex;
    menuAnimSetCollapsed(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateTitlePanel - Literal loads remain scheduled differently after the bounded permuter and three manual trials; initialization stores and branches were reviewed. */
Task *wshopCreateTitlePanel(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, wshopTitlePanelTask);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->control->hidden = 0;
    child->animation->unk40 = 0;
    child->animation->priority = (f32) lbl_8034BA10;
    child->animation->x = -260.0f;
    child->animation->unkC = -260.0f;
    child->animation->y = 36.0f;
    child->animation->unk10 = 36.0f;
    child->animation->unk1C = 0.0f;
    child->animation->unk20 = 0.0f;
    child->animation->unk34 = 1.0f;
    if ((u8) lbl_803473BF == 0) {
        child->animation->unk4C = lbl_802EC0A0[lbl_803473BC].titleText;
    } else {
        child->animation->unk4C = lbl_802ED218[lbl_803473BC].titleText;
    }
    menuAnimSetExpanded(child->animation);
    return child;
}

/* NON_MATCHING: wshopCreateCurrencyPanel - pass 1: constructor instruction scheduling and literal placement. */
Task *wshopCreateCurrencyPanel(Task *parent) {
    Task *child;

    child = taskCreateAfterParent(parent, currencyDisplayTaskUpdate);
    child->control = fn_801E1A74(1, 0x58U);
    child->animation = fn_801E1A74(1, 0x6CU);
    child->control->hidden = 0;
    child->animation->unk40 = 0;
    child->animation->priority = (f32) lbl_8034B994;
    child->animation->x = -260.0f;
    child->animation->unkC = -260.0f;
    child->animation->y = (f32) lbl_8034B9AC;
    child->animation->unk10 = (f32) lbl_8034B9AC;
    child->animation->unk1C = 0.0f;
    child->animation->unk20 = 0.0f;
    child->animation->unk34 = 1.0f;
    menuAnimSetExpanded(child->animation);
    return child;
}

/* NON_MATCHING: wshopGetItemPanelKind - pass 1: normal switch replaces the original category decision tree. */
s32 wshopGetItemPanelKind(s16 item)
{
    s16 category = itemGetCategory(item);
    switch (category) {
    case 0: case 1: case 2: return 0;
    case 5: return 2;
    case 6: return 1;
    case 3: case 4: case 7: return 3;
    default: return 4;
    }
}

/* NON_MATCHING: wshopEntryStatusBannerTask - pass 1: typed drawing state and literal/layout relocations remain different. */
void wshopEntryStatusBannerTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    f32 savedTextPriority;
    u8 taskState;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6B0C, 4U, &animation2->x, animation2->priority, 1.0f, 1.0f);
            savedTextPriority = textGetPriority();
            textSetPriority(-4027.5f);
            textPushColor();
            textSetColor(0xFF201008U);
            animation = task->animation;
            textQueueString((s16)(24.0f + animation->x), (s16)(20.0f + animation->y), lbl_80346810[animation->unk56]);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

void wshopPurchaseResultBackdropTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    f32 savedTextPriority;
    u8 taskState;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B7C14, 4U, &animation2->x, animation2->priority, lbl_8034B878, lbl_8034B878);
            animation = task->animation;
            menuDrawAuxBankSprite(lbl_8034B8AC + animation->x, lbl_8034B8B0 + animation->y, lbl_8034B8B4 + animation->priority);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            textSetPriority(lbl_8034B8B4 + task->animation->priority);
            textPopColor(1);
            textSetPriority(savedTextPriority);
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

void wshopPurchaseResultNameTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    f32 savedTextPriority;
    const char *panelText;
    u8 taskState;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            menuAnimUpdateEdgePoints(task->animation);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B7BC4, 3U, &animation2->unk24, animation2->priority, lbl_8034B878, lbl_8034B878);
            animation3 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B7C00, 1U, &animation3->unk2C, animation3->priority, lbl_8034B878, lbl_8034B878);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            textSetPriority(lbl_8034B8B4 + task->animation->priority);
            animation = task->animation;
            panelText = animation->unk4C;
            if (panelText != 0) {
                textQueueString((s16)(lbl_8034B894 + animation->unk24), (s16)(lbl_8034B898 + animation->unk28), panelText);
            }
            textPopColor(1);
            textSetPriority(savedTextPriority);
        }
        break;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopBountyListTask - pass 1: typed drawing state, defined coordinate conversion, and literal/layout relocations. */
void wshopBountyListTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Cursor *cursor;
    Cursor *cursor2;
    f32 savedTextPriority;
    f32 cursorBrightness;
    u8 taskState;
    u8 cursorFlags;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6EE8, 4U, &animation2->x, animation2->priority, 1.0f, 1.0f);
            wshopBountySelectionState[0] = (s32) task->cursor->rowIndex;
            cursor2 = task->cursor;
            cursor2->offsetY = (f32) (cursor2->rowIndex * 0x18);
            cursor = task->cursor;
            animation = task->animation;
            cursorFlags = cursor->flags;
            if ((cursorFlags & 1) && ((u8) cursor->imageIndex != 0xFF)) {
                cursorBrightness = 0.0f;
                if (cursorFlags & 2) {
                    cursor->x = animation->x + cursor->offsetX;
                    cursor->y = animation->y + cursor->offsetY;
                    cursor->brightness = (0.3f * njCos((s32) cursor->pulseAngle)) + 1.0f;
                    cursor->pulseAngle += 0x800;
                    cursorBrightness = cursor->brightness;
                }
                drawLayoutEntry(&lbl_803082D0.textureBank, &lbl_802B6A64, 1U, cursor, (u16) cursor->imageIndex, animation->priority, cursorBrightness, 1.0f);
            }
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            wshopDrawBountyListEntries(task);
            textSetPriority(-27.5f + task->animation->priority);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopSpecialEntryListTask - pass 1: typed drawing state, defined coordinate conversion, and literal/layout relocations. */
void wshopSpecialEntryListTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Cursor *cursor;
    f32 savedTextPriority;
    f32 cursorBrightness;
    u8 taskState;
    u8 cursorFlags;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6E48, 4U, &animation2->x, animation2->priority, 1.0f, 1.0f);
            if ((u16) lbl_803471B8->stock->entryCount != 0) {
                cursor = task->cursor;
                animation = task->animation;
                cursorFlags = cursor->flags;
                if ((cursorFlags & 1) && ((u8) cursor->imageIndex != 0xFF)) {
                    cursorBrightness = 0.0f;
                    if (cursorFlags & 2) {
                        cursor->x = animation->x + cursor->offsetX;
                        cursor->y = animation->y + cursor->offsetY;
                        cursor->brightness = (0.3f * njCos((s32) cursor->pulseAngle)) + 1.0f;
                        cursor->pulseAngle += 0x800;
                        cursorBrightness = cursor->brightness;
                    }
                    drawLayoutEntry(&lbl_803082D0.textureBank, &lbl_802B6A64, 1U, cursor, (u16) cursor->imageIndex, animation->priority, cursorBrightness, 1.0f);
                }
            }
            if ((u16) lbl_803471B8->stock->pageCount != 0) {
                task->selector->layoutIndex = 2;
                task->selector->x = task->animation->x;
                task->selector->y = task->animation->y;
                wshopDrawPulsingSelector(task);
            }
            savedTextPriority = textGetPriority();
            textPushColor();
            wshopDrawSpecialEntryPage(task);
            textSetPriority(-27.5f + task->animation->priority);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopEquipmentComparisonPairTask - pass 1: typed drawing state, defined coordinate conversion, and literal/layout relocations. */
void wshopEquipmentComparisonPairTask(Task *task) {
    Animation *secondaryAnimation;
    Animation *animation;
    Control *control;
    Control *control2;
    f32 savedTextPriority;
    s32 primaryLayoutByteOffset;
    s32 secondaryLayoutByteOffset;
    u8 taskState;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animationUpdate(task->secondaryAnimation);
            menuAnimUpdateEdgePoints(task->animation);
            menuAnimUpdateEdgePoints(task->secondaryAnimation);
            animation = task->animation;
            primaryLayoutByteOffset = animation->unk54 * 8;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B7B64[primaryLayoutByteOffset / 8].entries, lbl_802B7B64[primaryLayoutByteOffset / 8].count, &animation->unk24, animation->priority, animation->unk34, 1.0f);
            secondaryAnimation = task->secondaryAnimation;
            secondaryLayoutByteOffset = secondaryAnimation->unk54 * 8;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B7B94[secondaryLayoutByteOffset / 8].entries, lbl_802B7B94[secondaryLayoutByteOffset / 8].count, &secondaryAnimation->unk24, secondaryAnimation->priority, secondaryAnimation->unk34, 1.0f);
            savedTextPriority = textGetPriority();
            textPushColor();
            wshopDrawEquipmentComparisonPair(task);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            if ((s32) task->animation->unk54 != 1) {
                return;
            }
            if (inputGetButtonPressWithRepeat(0, 0xA) != 0) {
                control2 = task->control;
                control2->unk10 += 1;
                control = task->control;
                control->unk10 &= 1;
                wshopPlaySound(4);
                return;
            }
        } else {
            return;
        }
        break;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopShipSlotPanelTask - pass 1: typed drawing state, defined coordinate conversion, and literal/layout relocations. */
void wshopShipSlotPanelTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    f32 savedTextPriority;
    s32 layoutByteOffset;
    u8 taskState;
    void (*drawCallback)(Task *);

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            menuAnimUpdateEdgePoints(task->animation);
            animation2 = task->animation;
            layoutByteOffset = animation2->unk54 * 8;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B79E4[layoutByteOffset / 8].entries, lbl_802B79E4[layoutByteOffset / 8].count, &animation2->unk24, animation2->priority, animation2->unk34, 1.0f);
            animation = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B77AC, 1U, &animation->unk2C, animation->priority, 1.0f, 1.0f);
            drawCallback = task->control->unk48;
            if (drawCallback != 0) {
                savedTextPriority = textGetPriority();
                textPushColor();
                drawCallback(task);
                textPopColor(1);
                textSetPriority(savedTextPriority);
                return;
            }
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopMemberPanelTask - pass 1: typed drawing state, defined coordinate conversion, and literal/layout relocations. */
void wshopMemberPanelTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    f32 savedTextPriority;
    s32 characterLayoutByteOffset;
    u8 taskState;
    void (*drawCallback)(Task *);
    const LayoutGroup *layoutGroup;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            menuAnimUpdateEdgePoints(task->animation);
            animation = task->animation;
            drawLayoutEntry(&lbl_803082D0.textureBank, lbl_802B6A18.characterIcons, 1U, &animation->unk24, (u16) task->control->unk6, animation->priority, animation->unk34, 1.0f);
            layoutGroup = lbl_802B6A18.characterLabels;
            animation3 = task->animation;
            characterLayoutByteOffset = (u16) task->control->unk6 * 8;
            menuDrawLayout(&lbl_803082D0.textureBank, layoutGroup[characterLayoutByteOffset / 8].entries, layoutGroup[characterLayoutByteOffset / 8].count, &animation3->unk24, animation3->priority, animation3->unk34, 1.0f);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6A18.characterFooter, 1U, &animation2->unk2C, animation2->priority, 1.0f, 1.0f);
            drawCallback = task->control->unk48;
            if (drawCallback != 0) {
                savedTextPriority = textGetPriority();
                textPushColor();
                drawCallback(task);
                textPopColor(1);
                textSetPriority(savedTextPriority);
                return;
            }
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopElementSelectorTask - pass 1: typed drawing state and literal/layout relocations remain different. */
void wshopElementSelectorTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    f32 savedTextPriority;
    f32 choiceBrightness;
    s8 availableElementMask;
    u32 availableElementCount;
    u32 elementIndex;
    u8 taskState;
    const LayoutGroup *layoutGroup;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            menuAnimUpdateEdgePoints(task->animation);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B6A18.characterBase, 2U, &animation2->unk24, animation2->priority, animation2->unk34, 1.0f);
            availableElementCount = 0U;
            availableElementMask = inventoryGetOwnedItemMask();
            elementIndex = 0;
            layoutGroup = lbl_802B6A18.choices;
            do {
                if (availableElementMask & (1 << elementIndex)) {
                    animation4 = task->animation;
                    if (elementIndex == (u16) task->cursor->pageIndex) {
                        choiceBrightness = animation4->unk34;
                    } else {
                        choiceBrightness = animation4->unk34 - lbl_8034B970;
                    }
                    menuDrawLayout(&lbl_803082D0.textureBank, layoutGroup->entries, layoutGroup->count, &animation4->unk24, animation4->priority, choiceBrightness, animation4->unk38);
                    availableElementCount += 1;
                }
                elementIndex += 1;
                ++layoutGroup;
            } while (elementIndex < 6U);
            if (availableElementCount == 0U) {
                animation = task->animation;
                textQueueString((s16)(24.0f + (lbl_8034B974 + animation->unk24)), (s16)(17.0f + animation->unk28), lbl_802EC04C[8]);
            } else if (availableElementCount >= 2U) {
                task->selector->layoutIndex = 3;
                task->selector->x = task->animation->unk24 + (f32) (task->cursor->pageIndex * 0x30);
                task->selector->y = task->animation->unk28;
                wshopDrawPulsingSelector(task);
            }
            animation3 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6A18.choiceFooter, 1U, &animation3->unk2C, animation3->priority, 1.0f, 1.0f);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopItemQuantityPanelTask - pass 1: typed drawing state and literal/layout relocations remain different. */
void wshopItemQuantityPanelTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    Animation *animation5;
    f32 savedTextPriority;
    u8 taskState;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            animation5 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B7720, 4U, &animation5->x, animation5->priority, 1.0f, 1.0f);
            animation = task->animation;
            itemDrawIcon(animation, (Vec2 *) &animation->x, (s16) ROSTER->selectedItemOrEntry, -1, 0x18, 0x14, 1.0f);
            textSetPriority(-27.5f + task->animation->priority);
            animation2 = task->animation;
            textQueueString((s16)(lbl_8034B97C + animation2->x), (s16)(20.0f + animation2->y), animation2->unk4C);
            animation3 = task->animation;
            textQueueString((s16)(lbl_8034B980 + animation3->x), (s16)(20.0f + animation3->y), lbl_8034B984);
            animation4 = task->animation;
            textQueueDecimalNumber((s16)(288.0f + animation4->x), (s16)(20.0f + animation4->y), (u32) ROSTER->unk8[1], 0xC002U);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

void wshopTransactionTotalsTask(Task *task) {
    Vec3 position;
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    Animation *animation5;
    f32 animationY;
    f32 animationY2;
    f32 savedTextPriority;
    u8 taskState;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation3 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6DF8, 4U, &animation3->x, animation3->priority, lbl_8034B878, lbl_8034B878);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            textSetPriority(lbl_8034B8B4 + task->animation->priority);
            animation = task->animation;
            textQueueString((s16)(lbl_8034B898 + animation->x), (s16)(lbl_8034B908 + animation->y), animation->unk4C);
            animation2 = task->animation;
            textQueueString((s16)(lbl_8034B898 + animation2->x), (s16)(lbl_8034B9B0 + animation2->y), lbl_802EC04C[5]);
            textPopColor(1);
            animation4 = task->animation;
            position.x = lbl_8034B8BC + (lbl_8034B9B4 + (animation4->x + animation4->unk1C));
            animationY = animation4->y;
            position.y = lbl_8034B9B8 + (animationY - animation4->unk20);
            position.z = lbl_8034B9BC + animation4->priority;
            drawNumberDigits(&position, 0, 8, lbl_803471B8->roster->pendingMoney, animation4->unk34);
            animation5 = task->animation;
            animationY2 = animation5->y;
            position.y = lbl_8034B9C0 + (animationY2 - animation5->unk20);
            position.z = lbl_8034B9C4 + animation5->priority;
            drawNumberDigits(&position, 0, 8, lbl_803471B8->roster->resultingMoney, animation5->unk34);
            textSetPriority(savedTextPriority);
        }
        break;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopItemComparisonTask - pass 1: typed drawing state, defined coordinate conversion, and literal/layout relocations. */
void wshopItemComparisonTask(Task *task) {
    Control *control;
    Control *control2;
    Control *control3;
    Control *control4;
    u16 panelKind;
    u8 taskState;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:                                      
    case 0x0:                                       
        if ((u8) task->control->hidden != 1) {
            menuAnimUpdateEdgePoints(task->animation);
            animationUpdate(task->animation);
            if ((u16) task->animation->unk52 != 4) {
                wshopDrawItemComparison(task);
            }
            panelKind = task->animation->unk52;
            switch (panelKind) {                    
            case 0:                                 
                if (inputGetButtonPressWithRepeat(0, 0xA) != 0) {
                    control2 = task->control;
                    control2->unk10 += 1;
                    control = task->control;
                    if ((u32) control->unk10 == 3) {
                        control->unk10 = 0;
                    }
                    wshopPlaySound(4);
                    return;
                }
                break;
            case 1:                                 
            case 2:                                 
                if (inputGetButtonPressWithRepeat(0, 0xA) != 0) {
                    control4 = task->control;
                    control4->unk10 += 1;
                    control3 = task->control;
                    control3->unk10 &= 1;
                    wshopPlaySound(4);
                    return;
                }
                break;
            }
        } else {
            return;
        }
        break;
    case 0xFF:                                      
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

void wshopDrawPulsingSelector(Task *task) {
    Selector *selector;
    Selector *selector2;
    Selector *selector3;
    Selector *selector4;
    Selector *selector5;
    u16 selectorState;

    selector = task->selector;
    if (selector != 0) {
        selectorState = selector->state;
        switch ((s32) selectorState) {                    
        case 0:
            selector->unk10 = 0;
            task->selector->pulseAngle = 0;
            task->selector->brightness = lbl_8034B878;
            return;
        case 1:
            selector->brightness = lbl_8034B878;
            task->selector->state = 2;
            task->selector->pulseAngle = 0;
            
        case 2:
            selector3 = task->selector;
            if ((u16) lbl_802B73A4[selector3->layoutIndex].pulseEnabled != 0) {
                task->selector->brightness = -((lbl_8034B8F8 * njSin((s32) selector3->pulseAngle)) - lbl_8034B878);
                selector4 = task->selector;
                selector4->pulseAngle += 0x400;
                selector2 = task->selector;
                selector2->pulseAngle &= 0x7F00;
            }
            selector5 = task->selector;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B73A4[selector5->layoutIndex].entries, 2U, selector5, lbl_8034B9FC + task->animation->priority, lbl_8034B878, selector5->brightness);
            break;
        }
    }
}

void wshopBountyDetailsTask(Task *task) {
    Animation *animation;
    f32 savedTextPriority;
    u8 taskState;

    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6DD0, 2U, &animation->x, task->animation->priority, lbl_8034B878, lbl_8034B878);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            drawBountyEntryInfo(task);
            textSetPriority(lbl_8034B8B4 + task->animation->priority);
            textPopColor(1);
            textSetPriority(savedTextPriority);
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

void wshopHelpPanelTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    f32 savedTextPriority;
    u8 taskState;

    taskState = task->state;
    switch ((s32) taskState) {
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            animation3 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6DD0, 2U, &animation3->x, animation3->priority, lbl_8034B878, lbl_8034B878);
            animation = task->animation;
            if ((s8 *) animation->unk4C != 0) {
                textSetPriority(lbl_8034B8B4 + animation->priority);
                animation2 = task->animation;
                textQueueString((s16)(lbl_8034BA00 + animation2->x), (s16)(lbl_8034B8D8 + animation2->y), animation2->unk4C);
                textSetPriority(savedTextPriority);
            }
            textPopColor(1);
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopMenuOptionTask - pass 1: typed drawing state and literal/layout relocations remain different. */
void wshopMenuOptionTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    f32 savedTextPriority;
    s32 layoutByteOffset;
    u8 taskState;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            menuAnimUpdateEdgePoints(task->animation);
            animation3 = task->animation;
            layoutByteOffset = animation3->unk54 * 8;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B6DA0[layoutByteOffset / 8].entries, lbl_802B6DA0[layoutByteOffset / 8].count, &animation3->unk24, animation3->priority, animation3->unk34, 1.0f);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6D8C, 1U, &animation2->unk2C, animation2->priority, 1.0f, 1.0f);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            textSetPriority(-27.5f + task->animation->priority);
            animation = task->animation;
            textQueueString((s16)(animation->unk24 + lbl_802EC01C[animation->unk56].xOffset), (s16)(17.0f + animation->unk28), animation->unk4C);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

void wshopTitlePanelTask(Task *task) {
    Animation *animation;
    f32 savedTextPriority;
    u8 taskState;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6B0C, 4U, &animation->x, animation->priority, lbl_8034B878, lbl_8034B878);
            savedTextPriority = textGetPriority();
            textSetPriority(lbl_8034B890);
            textPushColor();
            textSetColor(0xFF201008U);
            animation = task->animation;
            textQueueString((s16)(lbl_8034B898 + animation->x), (s16)(lbl_8034B898 + animation->y), animation->unk4C);
            textPopColor(1);
            textSetPriority(savedTextPriority);
        }
        break;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: currencyDisplayTaskUpdate - pass 1: typed drawing state and literal/layout relocations remain different. */
void currencyDisplayTaskUpdate(Task *task) {
    Vec3 position;
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    f32 savedTextPriority;
    u8 taskState;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation2 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6B5C, 4U, &animation2->x, animation2->priority, 1.0f, 1.0f);
            savedTextPriority = textGetPriority();
            textSetPriority(lbl_8034BA14);
            textPushColor();
            textSetColor(0xFF201008U);
            animation = task->animation;
            textQueueString((s16)(20.0f + animation->x), (s16)(lbl_8034B920 + animation->y), lbl_802EC04C[9]);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            animation3 = task->animation;
            position.x = lbl_8034BA18 + animation3->x;
            position.z = lbl_8034BA1C;
            position.y = 14.0f + animation3->y;
            drawNumberDigits(&position, 0, 8, ((u32)gameState.money), animation3->unk34);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopBackdropTask - pass 1: typed draw descriptors and structured grid loops change scheduling and literal slots. */
void wshopBackdropTask(Task *task)
{
    wshopSpriteDraw draw;
    Vec2 position;
    f32 depth;
    s32 row,column,x,y;
    if (lbl_803475D8 != 0) task->state = 255;
    switch (task->state) {
    case 0: case 254:
        depth = -10100.0f;
        y = 0;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive1,0);
        draw.priority = -10100.0f;
        draw.brightness = 1.0f;
        draw.alpha = 1.0f;
        draw.textureBank = lbl_803082D0.secondaryTextureBank;
        draw.flags = 1;
        draw.color = 0;
        for (row = 0; row < 8; ++row,y += 64) {
            for (column = 0,x = 0; column < 10; ++column,x += 64) {
                draw.priority = depth;
                position.x = (f32)x;
                position.y = (f32)y;
                menuDrawSpriteGroupWithColor(&draw,&position);
                depth += 0.05f;
            }
        }
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive0,0);
        depth += 0.05f;
        draw.flags = 3;
        draw.priority = depth;
        draw.textureBank = lbl_803082D0.secondaryTextureBank;
        spriteDrawParts(&draw);
        draw.flags = 1;
        draw.textureBank = lbl_803082D0.textureBank;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,0);
        depth += 0.05f;
        draw.priority = depth;
        spriteDrawParts(&draw);
        depth = 0.05f * (f32)spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,0)->partCount + depth;
        draw.priority = depth;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,3);
        spriteDrawParts(&draw);
        depth = 0.05f * (f32)spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,3)->partCount + depth;
        draw.priority = depth;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,1);
        spriteDrawParts(&draw);
        draw.priority = 0.05f * (f32)spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,1)->partCount + depth;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive2,2);
        spriteDrawParts(&draw);
        draw.textureBank = lbl_803082D0.textureBank;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive3,13);
        spriteDrawParts(&draw);
        if (task->unk8->flags & 0x40) task->flags |= 0x40;
        break;
    case 255:
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopSlideInItemComparison - Restored the original local category switch; instruction scheduling and literal relocations still differ. */
void wshopSlideInItemComparison(Task *task,s16 item)
{
    u8 category;
    menuAnimSetMoveTargetX(task->animation,6,-1,lbl_8034B9F4);
    animSetStateAndDelay(task->animation,15,0);
    task->animation->priority = -4700.0f;
    switch (itemGetCategory(item)) {
    case 0: case 1: case 2:
        category = 0;
        break;
    case 5:
        category = 2;
        break;
    case 6:
        category = 1;
        break;
    case 3: case 4: case 7:
        category = 3;
        break;
    default:
        category = 4;
        break;
    }
    task->animation->unk52 = category;
    task->animation->unk56 = item;
}

/* NON_MATCHING: wshopSetComparisonItem - Restored both original local category switches; register allocation remains different. */
void wshopSetComparisonItem(Task *task,s16 item)
{
    u8 category;
    if (menuAnimIsActive(task->animation)) animationFinishImmediately(task->animation);
    switch (itemGetCategory(item)) {
    case 0: case 1: case 2:
        category = 0;
        break;
    case 5:
        category = 2;
        break;
    case 6:
        category = 1;
        break;
    case 3: case 4: case 7:
        category = 3;
        break;
    default:
        category = 4;
        break;
    }
    if (task->animation->unk52 != category) task->control->unk10 = 0;
    switch (itemGetCategory(item)) {
    case 0: case 1: case 2:
        category = 0;
        break;
    case 5:
        category = 2;
        break;
    case 6:
        category = 1;
        break;
    case 3: case 4: case 7:
        category = 3;
        break;
    default:
        category = 4;
        break;
    }
    task->animation->unk52 = category;
    task->animation->unk56 = item;
}

/* NON_MATCHING: wshopSetHelpText - pass 1: typed child slot changes address scheduling. */
void wshopSetHelpText(const char *text)
{
    Task *child = ROSTER->children[7];
    if (child != 0) child->animation->unk4C = text;
}

/* NON_MATCHING: wshopDrawHelpContinueArrow - pass 1: typed three-vertex copy and floating evaluation order retain different scheduling. */
void wshopDrawHelpContinueArrow(Task *task)
{
    Vertex vertices[3];
    f32 depth;
    f32 x,y;
    vertices[0] = lbl_802B8EF0[0];
    vertices[1] = lbl_802B8EF0[1];
    vertices[2] = lbl_802B8EF0[2];
    depth = priorityToDepth(lbl_8034BA04);
    x = task->animation->x;
    y = task->animation->y;
    vertices[0].x = (lbl_8034B980 + (lbl_8034BA00 + vertices[0].x)) + x;
    vertices[0].y = (lbl_8034BA08 + (16.0f + vertices[0].y)) + y;
    vertices[0].z = depth;
    vertices[1].x = (lbl_8034B980 + (lbl_8034BA00 + vertices[1].x)) + x;
    vertices[1].y = (lbl_8034BA08 + (16.0f + vertices[1].y)) + y;
    vertices[1].z = depth;
    vertices[2].x = (lbl_8034B980 + (lbl_8034BA00 + vertices[2].x)) + x;
    vertices[2].y = (lbl_8034BA08 + (16.0f + vertices[2].y)) + y;
    vertices[2].z = depth;
    fn_80290ED4(vertices,3,0);
}

/* NON_MATCHING: itemDrawIcon - pass 1: typed item records and draw descriptors alter stack allocation and literal relocations. */
void itemDrawIcon(Animation *animation,const Vec2 *origin,s16 item,s32 color,s16 x,s16 y,f32 brightness)
{
    wshopSpriteDraw draw;
    Vec2 position;
    s16 category;
    Sprite *sprite;
    if (item == -1) return;
    category = itemGetCategory(item);
    switch (category) {
    case 0:
        position.x = origin->x + (f32)x;
        position.y = origin->y + (f32)y;
        draw.brightness = brightness;
        draw.alpha = animation->unk38;
        draw.textureBank = lbl_803082D0.secondaryTextureBank;
        draw.color = color;
        draw.flags = 13;
        draw.priority = lbl_8034B9FC + animation->priority;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive0,lbl_802B6B00[lbl_802C5790[item].unk11]);
        menuDrawSpriteGroupWithColor(&draw,&position);
        break;
    case 5:
        position.x = origin->x + (f32)x;
        position.y = origin->y + (f32)y;
        draw.brightness = brightness;
        draw.alpha = animation->unk38;
        draw.textureBank = lbl_803082D0.secondaryTextureBank;
        draw.color = color;
        draw.flags = 13;
        draw.priority = lbl_8034B9FC + animation->priority;
        draw.sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive0,lbl_8034B808[lbl_802D7E4C[item - 400].unk12]);
        menuDrawSpriteGroupWithColor(&draw,&position);
        break;
    default:
        sprite = spriteImageArchiveGetImage(lbl_803082D0.spriteArchive0,lbl_802B6AF0[category]);
        menuDrawSpriteGroup(sprite,lbl_803082D0.secondaryTextureBank,1,origin->x + (f32)x,
                      origin->y + (f32)y,lbl_8034B9FC + animation->priority,
                      brightness,animation->unk38);
        break;
    }
}

void wshopDrawBountyStatusText(s16 x,s16 y,s16 index)
{
    switch (lbl_80310A1C.statuses[(s16)index]) {
    case 1: case 2:
        textQueueString(x,y,lbl_802EBFDC[index].activeText);
        break;
    case 3:
        textQueueString(x,y,lbl_802EBFDC[index].completedText);
        break;
    default:
        textQueueString(x,y,lbl_802B8F80);
        break;
    }
}

/* NON_MATCHING: drawBountyEntryInfo - Restored separate status rendering cases and native coordinate casts; code generation remains different. */
void drawBountyEntryInfo(Task *task)
{
    char text[32];
    u16 index;
    task->animation->unk56 = wshopBountySelectionState[0];
    index = task->animation->unk56;
    switch (lbl_80310A1C.statuses[index]) {
    case 1: case 2:
        strcpy(text,lbl_802EBF7C.names[index]);
        textQueueString((s16)(16.0f + task->animation->x),
            (s16)(36.0f + task->animation->y),lbl_802EBF7C.captions[task->animation->unk56]);
        textQueueString((s16)(16.0f + task->animation->x),
            (s16)(12.0f + task->animation->y),text);
        textQueueString((s16)(lbl_8034BA20 + (16.0f + task->animation->x)),
            (s16)(12.0f + task->animation->y),lbl_8034BA24);
        textQueueDecimalNumber((s16)(lbl_8034BA2C + (24.0f + task->animation->x)),
            (s16)(12.0f + task->animation->y),wshopBountyRewards[task->animation->unk56],0xC005);
        textQueueString((s16)(lbl_8034BA30 + (lbl_8034B974 + task->animation->x)),
            (s16)(12.0f + task->animation->y),lbl_8034B86C);
        break;
    case 3:
        if (index != 5) strcpy(text,lbl_802EBF7C.names[index]);
        else strcpy(text,lbl_802B8F70);
        textQueueString((s16)(16.0f + task->animation->x),
            (s16)(36.0f + task->animation->y),lbl_802EBF7C.captions[task->animation->unk56]);
        textQueueString((s16)(16.0f + task->animation->x),
            (s16)(12.0f + task->animation->y),text);
        textQueueString((s16)(lbl_8034BA20 + (16.0f + task->animation->x)),
            (s16)(12.0f + task->animation->y),lbl_8034BA24);
        textQueueDecimalNumber((s16)(lbl_8034BA2C + (24.0f + task->animation->x)),
            (s16)(12.0f + task->animation->y),wshopBountyRewards[task->animation->unk56],0xC005);
        textQueueString((s16)(lbl_8034BA30 + (lbl_8034B974 + task->animation->x)),
            (s16)(12.0f + task->animation->y),lbl_8034B86C);
        break;
    case 0:
        break;
    }
}

/* NON_MATCHING: wshopDrawSpecialEntryPage - Typed stock rows still change register allocation, scheduling and relocations. */
void wshopDrawSpecialEntryPage(Task *task)
{
    s32 i,y;
    s16 item;
    wshopStockEntry *stock;
    Animation *animation;
    if (task->control->unk8 == 0) {
        if (lbl_803471B8->stock->entryCount == 0) {
            textSetColor(0xFF201008);
            textQueueString((s16)(40.0f + task->animation->x),
                        (s16)(12.0f + task->animation->y),lbl_802EC04C[11]);
            return;
        }
        for (i = 0,y = 0; i < 6; ++i,y += 24) {
            stock = &lbl_803471B8->stock->slots[i + task->cursor->pageIndex * 6];
            item = stock->itemOrEntryId;
            if (item != -1) {
                if (stock->disabled != 0 || (u8)stock->status == 3) textSetColor(0x40201008);
                else textSetColor(0xFF201008);
                animation = task->animation;
                textQueueString((s16)(16.0f + animation->x),
                    (s16)((12.0f + animation->y) + (f32)y),wshopGetDiscoveryInfoText((u16)item));
                animation = task->animation;
                textQueueDecimalNumber((s16)(288.0f + animation->x),
                    (s16)((12.0f + animation->y) + (f32)y),wshopGetDiscoveryTransactionAmount((u16)item,0),0xC008);
            }
        }
        return;
    }
    if (lbl_803471B8->stock->entryCount == 0) {
        textSetColor(0xFF201008);
        textQueueString((s16)(40.0f + task->animation->x),
                    (s16)(12.0f + task->animation->y),lbl_802EC04C[12]);
        return;
    }
    textSetColor(0xFF201008);
    for (i = 0,y = 0; i < 6; ++i,y += 24) {
        item = lbl_803471B8->stock->slots[i + task->cursor->pageIndex * 6].itemOrEntryId;
        if (item != -1) {
            animation = task->animation;
            textQueueString((s16)(16.0f + animation->x),
                (s16)((12.0f + animation->y) + (f32)y),lbl_802ED258[item].unk4);
            animation = task->animation;
            textQueueDecimalNumber((s16)(288.0f + animation->x),
                (s16)((12.0f + animation->y) + (f32)y),wshopGetDiscoveryTransactionAmount((u16)item,1),0xC008);
        }
    }
}

void wshopDrawShipAccessorySlot(Task *task)
{
    wshopItemDescriptor stats;
    s16 item = gameState.ship.accessories[task->animation->unk56];
    s16 position[2];
    Animation *animation;
    textSetColor(0xFF201008);
    textSetPriority(lbl_8034B8B4 + task->animation->priority);
    wshopFillShipItemDescriptor(&stats,item);
    animation = task->animation;
    itemDrawIcon(animation,(const Vec2 *)&animation->unk24,item,-1,20,6,animation->unk34);
    if (item != -1) {
        animation = task->animation;
        textQueueString((s16)(lbl_8034B928 + animation->unk24),
            (s16)(lbl_8034B908 + animation->unk28),itemGetDisplayName(item));
        animation = task->animation;
        position[0] = (s16)(animation->unk24 - lbl_8034B92C);
        position[1] = (s16)(lbl_8034B90C + animation->unk28);
        textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[0],position[1],(u32)stats.unk8,0xC004);
        textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[1],position[1],(u32)stats.unkA,0xC004);
        textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[2],position[1],(u32)stats.unkE,0xC004);
        textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[3],position[1],(u32)stats.unk14,0xC004);
        return;
    }
    animation = task->animation;
    textQueueString((s16)(lbl_8034B928 + animation->unk24),
        (s16)(lbl_8034B908 + animation->unk28),lbl_802EC04C[0]);
    animation = task->animation;
    position[0] = (s16)(animation->unk24 - lbl_8034B92C);
    position[1] = (s16)(lbl_8034B90C + animation->unk28);
    textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[0],position[1],(u32)stats.unk8,0xC004);
    textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[1],position[1],(u32)stats.unkA,0xC004);
    textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[2],position[1],(u32)stats.unkE,0xC004);
    textQueueDecimalNumber(position[0] + lbl_802B8ECC.second[3],position[1],(u32)stats.unk14,0xC004);
}

void drawShipWeaponSlot(Task *task)
{
    wshopItemDescriptor stats;
    s16 item = gameState.ship.cannons[task->animation->unk56];
    s16 position[2];
    Animation *animation;
    textSetColor(0xFF201008);
    textSetPriority(lbl_8034B8B4 + task->animation->priority);
    wshopFillShipItemDescriptor(&stats,item);
    animation = task->animation;
    itemDrawIcon(animation,(const Vec2 *)&animation->unk24,item,-1,20,6,animation->unk34);
    if (item != -1) {
        animation = task->animation;
        textQueueString((s16)(lbl_8034B928 + animation->unk24),
            (s16)(lbl_8034B908 + animation->unk28),itemGetDisplayName(item));
        animation = task->animation;
        position[0] = (s16)(animation->unk24 - lbl_8034B92C);
        position[1] = (s16)(lbl_8034B90C + animation->unk28);
        textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[0],position[1],(u32)stats.unk6,0xC004);
        textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[1],position[1],(u32)stats.unkC,0xC004);
        textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[2],position[1],(u32)stats.unk10,0xC004);
        textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[3],position[1],(u32)stats.unk12,0xC001);
        return;
    }
    animation = task->animation;
    textQueueString((s16)(lbl_8034B928 + animation->unk24),
        (s16)(lbl_8034B908 + animation->unk28),lbl_802EC04C[0]);
    animation = task->animation;
    position[0] = (s16)(animation->unk24 - lbl_8034B92C);
    position[1] = (s16)(lbl_8034B90C + animation->unk28);
    textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[0],position[1],(u32)stats.unk6,0xC004);
    textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[1],position[1],(u32)stats.unkC,0xC004);
    textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[2],position[1],(u32)stats.unk10,0xC004);
    textQueueDecimalNumber(position[0] + lbl_802B8EBC.second[3],position[1],(u32)stats.unk12,0xC001);
}

/* NON_MATCHING: wshopDrawMemberStatus - pass 1: typed stock/category traversal, coordinate conversion, and drawing relocations. */
void wshopDrawMemberStatus(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    Animation *animation5;
    Animation *animation6;
    Animation *animation7;
    Animation *animation8;
    Animation *animation9;

    textSetColor(0xFF201008U);
    animation = task->animation;
    textQueueString((s16)(lbl_8034B938 + animation->unk24), (s16)(lbl_8034B93C + animation->unk28), animation->unk4C);
    animation2 = task->animation;
    textQueueString((s16)(lbl_8034B940 + animation2->unk24), (s16)(lbl_8034B93C + animation2->unk28), lbl_8034B944);
    animation3 = task->animation;
    textQueueString((s16)(lbl_8034B938 + animation3->unk24), (s16)(lbl_8034B948 + animation3->unk28), lbl_8034B94C);
    animation4 = task->animation;
    textQueueString((s16)(lbl_8034B940 + animation4->unk24), (s16)(lbl_8034B948 + animation4->unk28), lbl_8034B954);
    animation5 = task->animation;
    if ((u16) animation5->unk54 != 4) {
        textQueueDecimalNumber((s16)(lbl_8034B95C + animation5->unk24), (s16)(lbl_8034B93C + animation5->unk28), (u32) (s8) ROSTER->actors[animation5->unk56].statusBytes[0], 0xC002U);
        animation6 = task->animation;
        textQueueDecimalNumber((s16)(lbl_8034B95C + animation6->unk24), (s16)(lbl_8034B948 + animation6->unk28), (u32) (s8) ROSTER->actors[animation6->unk56].statusBytes[1], 0xC002U);
        animation7 = task->animation;
        textQueueDecimalNumber((s16)(lbl_8034B960 + animation7->unk24), (s16)(lbl_8034B948 + animation7->unk28), (u32) (s8) ROSTER->actors[animation7->unk56].statusBytes[2], 0xC002U);
        animation8 = task->animation;
        textQueueDecimalNumber((s16)(lbl_8034B964 + animation8->unk24), (s16)(lbl_8034B948 + animation8->unk28), (u32) ROSTER->actors[animation8->unk56].currentHP, 0xC004U);
        animation9 = task->animation;
        textQueueDecimalNumber((s16)(lbl_8034B968 + animation9->unk24), (s16)(lbl_8034B948 + animation9->unk28), (u32) ROSTER->actors[animation9->unk56].maximumHP, 0xC004U);
    }
}

void wshopDrawEmptyMemberText(Task *task) {
    Animation *animation;

    textSetColor(0xFF201008U);
    animation = task->animation;
    textQueueString((s16)(lbl_8034B96C + animation->unk24), (s16)(lbl_8034B8B0 + animation->unk28), animation->unk4C);
}

/* NON_MATCHING: wshopBuyItemListTask - pass 1: typed stock/category traversal, coordinate conversion, and drawing relocations. */
void wshopBuyItemListTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    Animation *animation5;
    Cursor *cursor;
    f32 savedTextPriority;
    f32 itemBrightness;
    f32 cursorBrightness;
    s16 itemId;
    s16 iconY;
    u32 rowIndex;
    u32 textYOffset;
    u8 taskState;
    u8 cursorFlags;
    wshopStockEntry *stockEntry;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0xFE:
    case 0x0:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation5 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6E48, 4U, &animation5->x, animation5->priority, 1.0f, 1.0f);
            cursor = task->cursor;
            animation3 = task->animation;
            cursorFlags = cursor->flags;
            if ((cursorFlags & 1) && ((u8) cursor->imageIndex != 0xFF)) {
                cursorBrightness = 0.0f;
                if (cursorFlags & 2) {
                    cursor->x = animation3->x + cursor->offsetX;
                    cursor->y = animation3->y + cursor->offsetY;
                    cursor->brightness = (0.3f * njCos((s32) cursor->pulseAngle)) + 1.0f;
                    cursor->pulseAngle += 0x800;
                    cursorBrightness = cursor->brightness;
                }
                drawLayoutEntry(&lbl_803082D0.textureBank, &lbl_802B6A64, 1U, cursor, (u16) cursor->imageIndex, animation3->priority, cursorBrightness, 1.0f);
            }
            task->selector->x = task->animation->x;
            task->selector->y = task->animation->y;
            wshopDrawPulsingSelector(task);
            savedTextPriority = textGetPriority();
            textPushColor();
            textSetColor(0xFF201008U);
            textSetPriority(-27.5f + task->animation->priority);
            rowIndex = 0U;
            iconY = 0xC;
            textYOffset = 0;
            stockEntry = &lbl_803471B8->stock->slots[task->cursor->pageIndex * 6];
            do {
                if ((s16) stockEntry->itemOrEntryId != -1) {
                    if ((s8) stockEntry->status == 0) {
                        textSetColor(0xFF201008U);
                    } else {
                        textSetColor(0x40201008U);
                    }
                    animation4 = task->animation;
                    if ((s8) stockEntry->status == 0) {
                        itemBrightness = 1.0f;
                    } else {
                        itemBrightness = lbl_8034B9F8;
                    }
                    itemDrawIcon(animation4, (Vec2 *) &animation4->x, stockEntry->itemOrEntryId, -1, 0x10, iconY, itemBrightness);
                    itemId = stockEntry->itemOrEntryId;
                    if (itemId != -1) {
                        animation = task->animation;
                        textQueueString((s16)(lbl_8034B98C + (animation->x + animation->unk1C)), (s16)(12.0f + (animation->y - animation->unk20) + (f32) textYOffset), itemGetName(itemId));
                    }
                    animation2 = task->animation;
                    textQueueDecimalNumber((s16)(lbl_8034B9A0 + (animation2->x + animation2->unk1C)), (s16)(12.0f + (animation2->y - animation2->unk20) + (f32) textYOffset), (u32) itemGetPrice(stockEntry->itemOrEntryId), 0xC008U);
                }
                rowIndex += 1;
                iconY += 0x18;
                textYOffset += 0x18;
                ++stockEntry;
            } while (rowIndex < 6U);
            textPopColor(1);
            textSetPriority(savedTextPriority);
            return;
        }
        return;
    case 0xFF:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopSellInventoryTask - pass 1: typed stock/category traversal, coordinate conversion, and drawing relocations. */
void wshopSellInventoryTask(Task *task) {
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    Cursor *cursor;
    Selector *selector;
    f32 tabPriority;
    f32 tabPriorityStep;
    f32 cursorBrightness;
    f32 otherTabPriority;
    s32 categoryLayoutByteOffset;
    s32 categoryIndex;
    u8 taskState;
    u8 selectorMode;
    u8 cursorFlags;
    const LayoutGroup *layoutGroup;
    const LayoutGroup *layoutGroup2;

    if ((s32) lbl_803475D8 != 0) {
        task->state = 0xFF;
    }
    taskState = task->state;
    switch ((s32) taskState) {                        
    case 0x0:
    case 0x1:
    case 0xFE:
        if ((u8) task->control->hidden != 1) {
            animationUpdate(task->animation);
            animation4 = task->animation;
            menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B6A18.categoryBase, 3U, &animation4->x, animation4->priority, 1.0f, 1.0f);
            tabPriority = lbl_8034B998 + task->animation->priority;
            if (wshopHasSellableItems() != 0) {
                layoutGroup2 = lbl_802B6A18.categories;
                categoryLayoutByteOffset = task->cursor->categoryIndex * 8;
                menuDrawLayout(&lbl_803082D0.textureBank, layoutGroup2[categoryLayoutByteOffset / 8].entries, layoutGroup2[categoryLayoutByteOffset / 8].count, &task->animation->x, tabPriority, 1.0f, 1.0f);
                tabPriorityStep = lbl_8034B99C;
                layoutGroup = lbl_802B6A18.categories;
                categoryIndex = 0;
                otherTabPriority = tabPriority - tabPriorityStep;
                do {
                    if (((s32) task->cursor->categoryIndex != categoryIndex) && (wshopGetSellCategoryCount((u16) categoryIndex) != 0)) {
                        menuDrawLayout(&lbl_803082D0.textureBank, layoutGroup->entries, 2U, &task->animation->x, otherTabPriority, 0.7f, 1.0f);
                        otherTabPriority -= tabPriorityStep;
                    }
                    categoryIndex += 1;
                    ++layoutGroup;
                } while (categoryIndex < 5);
            } else {
                menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6A18.emptyCategory, 1U, &task->animation->x, tabPriority, 1.0f, 1.0f);
            }
            selectorMode = task->state;
            switch ((s32) selectorMode) {              
            case 0:                                 
                if (wshopHasSellableItems() != 0) {
                    selector = task->selector;
                    if ((u16) selector->state == 0) {
                        selector->state = 1;
                    }
                    task->selector->layoutIndex = 1;
                    animation2 = task->animation;
                    task->selector->x = animation2->x + animation2->unk1C + (f32) (task->cursor->categoryIndex * 0x30);
                    animation3 = task->animation;
                    task->selector->y = animation3->y + animation3->unk20;
                } else {
                    task->selector->state = 0;
                }
                break;
            case 1:                                 
                task->selector->layoutIndex = 2;
                task->selector->x = task->animation->x;
                task->selector->y = task->animation->y;
                cursor = task->cursor;
                animation = task->animation;
                cursorFlags = cursor->flags;
                if ((cursorFlags & 1) && ((u8) cursor->imageIndex != 0xFF)) {
                    cursorBrightness = 0.0f;
                    if (cursorFlags & 2) {
                        cursor->x = animation->x + cursor->offsetX;
                        cursor->y = animation->y + cursor->offsetY;
                        cursor->brightness = (0.3f * njCos((s32) cursor->pulseAngle)) + 1.0f;
                        cursor->pulseAngle += 0x800;
                        cursorBrightness = cursor->brightness;
                    }
                    drawLayoutEntry(&lbl_803082D0.textureBank, &lbl_802B6A18.arrow, 1U, cursor, (u16) cursor->imageIndex, animation->priority, cursorBrightness, 1.0f);
                }
                break;
            }
            wshopDrawPulsingSelector(task);
            inventoryDrawItemPage(task);
            return;
        }
        return;
    case 0xFF:                                      
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: inventoryDrawItemPage - pass 1: typed stock/category traversal, coordinate conversion, and drawing relocations. */
void inventoryDrawItemPage(Task *task) {
    Inventory *inventory;
    Inventory *inventory2;
    Inventory *inventory3;
    Inventory *inventory4;
    Inventory *inventory5;
    Item **itemSlot;
    Item **itemSlot2;
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *animation4;
    Animation *animation5;
    Animation *animation6;
    Cursor *cursor;
    f32 savedTextPriority;
    f32 itemBrightness;
    s16 itemId;
    s16 iconY;
    s32 sellPrice;
    u16 categoryIndex;
    u16 pageIndex;
    u32 unequippedCount;
    u32 itemCount;
    u32 rowIndex;
    u32 textYOffset;
    u32 rowsOnPage;

    /* [V] Constructor 801B2310 and category selector 801B914C keep unk1C in 0..4. */
    savedTextPriority = textGetPriority();
    textPushColor();
    textSetColor(0xFF201008U);
    textSetPriority(-27.5f + task->animation->priority);
    if (wshopHasSellableItems() != 0) {
        cursor = task->cursor;
        categoryIndex = cursor->categoryIndex;
        switch ((s32) categoryIndex) {                    
        case 0:
            inventory = lbl_803471B8->inventory;
            itemCount = inventory->first[3].count;
            itemSlot = inventory->first[3].items;
            break;
        case 1:
            inventory2 = lbl_803471B8->inventory;
            itemCount = inventory2->first[0].count;
            itemSlot = inventory2->first[0].items;
            break;
        case 2:
            inventory3 = lbl_803471B8->inventory;
            itemCount = inventory3->first[1].count;
            itemSlot = inventory3->first[1].items;
            break;
        case 3:
            inventory4 = lbl_803471B8->inventory;
            itemCount = inventory4->first[2].count;
            itemSlot = inventory4->first[2].items;
            break;
        case 4:
            inventory5 = lbl_803471B8->inventory;
            itemCount = inventory5->count;
            itemSlot = inventory5->items;
            break;
        }
        if (itemCount != 0) {
            pageIndex = cursor->pageIndex;
            rowsOnPage = 6;
            if (itemCount < (u32) ((pageIndex + 1) * 6)) {
                rowsOnPage = itemCount % 6;
            }
            itemSlot2 = &itemSlot[pageIndex * 6];
            rowIndex = 0;
            iconY = 0xC;
            textYOffset = 0;
            while (rowIndex < rowsOnPage) {
                textSetPriority((5.0f * (f32) rowIndex) + (-27.5f + task->animation->priority));
                itemId = (*itemSlot2)->itemId;
                if (itemId != -1) {
                    sellPrice = itemGetSellPrice((u16) itemId);
                    animation6 = task->animation;
                    unequippedCount = (s8) (u8) (*itemSlot2)->count - itemCountEquipped((*itemSlot2)->itemId);
                    if ((u32) sellPrice == 0U) {
                        itemBrightness = 0.7f;
                    } else {
                        itemBrightness = 1.0f;
                    }
                    itemDrawIcon(animation6, (Vec2 *) &animation6->x, itemId, -1, 0x10, iconY, itemBrightness);
                    if ((u32) sellPrice != 0U) {
                        textSetColor(0xFF201008U);
                    } else {
                        textSetColor(0x40201008U);
                    }
                    animation = task->animation;
                    textQueueString((s16)(lbl_8034B98C + (animation->x + animation->unk1C)), (s16)(12.0f + (animation->y - animation->unk20) + (f32) textYOffset), itemGetDisplayName(itemId));
                    if ((u32) sellPrice != 0U) {
                        animation3 = task->animation;
                        textQueueDecimalNumber((s16)(lbl_8034B9A0 + animation3->x), (s16)(12.0f + animation3->y + (f32) textYOffset), (u32) sellPrice, 0xC008U);
                    }
                    animation2 = task->animation;
                    if ((u16) animation2->unk56 == 0) {
                        textQueueString((s16)(lbl_8034B9A4 + animation2->x), (s16)(12.0f + animation2->y + (f32) textYOffset), lbl_8034B984);
                        animation4 = task->animation;
                        textQueueDecimalNumber((s16)(lbl_8034B9A8 + animation4->x), (s16)(12.0f + animation4->y + (f32) textYOffset), unequippedCount, 0xC002U);
                    }
                }
                iconY += 0x18;
                textYOffset += 0x18;
                rowIndex += 1;
                ++itemSlot2;
            }
            goto block_33;
        }
    } else {
        animation5 = task->animation;
        textQueueString((s16)(lbl_8034B98C + (animation5->x + animation5->unk1C)), (s16)(12.0f + (animation5->y - animation5->unk20)), lbl_802EC04C[7]);
block_33:
        textPopColor(1);
        textSetPriority(savedTextPriority);
    }
}

/* NON_MATCHING: wshopDrawShipItemStatDiffs - Restored the original per-case rendering calls; typed descriptor loads and register allocation still differ. */
void wshopDrawShipItemStatDiffs(s16 x,s16 y,s16 candidate,s16 previous)
{
    wshopItemDescriptor a,b;
    s16 d6,d8,dA,dC,dE,d10,d12,d14;
    s16 category,positionX;
    wshopFillShipItemDescriptor(&a,candidate);
    wshopFillShipItemDescriptor(&b,previous);
    d6 = a.unk6 - b.unk6;
    d8 = a.unk8 - b.unk8;
    dA = a.unkA - b.unkA;
    dC = a.unkC - b.unkC;
    dE = a.unkE - b.unkE;
    d10 = b.unk10 - a.unk10;
    d12 = a.unk12 - b.unk12;
    d14 = a.unk14 - b.unk14;
    textPushColor();
    category = itemGetCategory(candidate);
    switch (category) {
    case 5:
        if (d6 != 0) {
            if (d6 < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 240;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-d6,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 240;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)d6,0xC004);
            }
        }
        if (dC != 0) {
            if (dC < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 294;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-dC,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 294;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)dC,0xC004);
            }
        }
        if (d10 != 0) {
            if (d10 < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 348;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-d10,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 348;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)d10,0xC004);
            }
        }
        if (d12 != 0) {
            if (d12 < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 420;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-d12,0xC002);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 420;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)d12,0xC002);
            }
        }
        break;
    case 6:
        if (d8 != 0) {
            if (d8 < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 240;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-d8,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 240;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)d8,0xC004);
            }
        }
        if (dA != 0) {
            if (dA < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 294;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-dA,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 294;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)dA,0xC004);
            }
        }
        if (dE != 0) {
            if (dE < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 348;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-dE,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 348;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)dE,0xC004);
            }
        }
        if (d14 != 0) {
            if (d14 < 0) {
                textSetColor(0xFFA00000);
                positionX = x + 402;
                textQueueString(positionX,y,lbl_8034B914);
                textQueueDecimalNumber(positionX,y,(u16)-d14,0xC004);
            } else {
                textSetColor(0xFF00A000);
                positionX = x + 402;
                textQueueString(positionX,y,lbl_8034B918);
                textQueueDecimalNumber(positionX,y,(u32)d14,0xC004);
            }
        }
        break;
    }
    textPopColor(1);
}

/* NON_MATCHING: wshopDrawShipAccessorySlotStats - Structured ship rows and typed descriptors still change register allocation and scheduling. */
void wshopDrawShipAccessorySlotStats(Task *task)
{
    Animation *animation = task->animation;
    s32 i,row = 0,line = 0;
    s16 x,y,item;
    wshopItemDescriptor *stats;
    for (i = 0; i < 3; ++i) WshopEquipMakeParametaS((s16)animation->unk56,(u16)i);
    for (i = 0; i < 3; ++i,row += 25,line += 24) {
        item = ROSTER->accessories[i];
        if (item != -1) {
            if (item == animation->unk56) {
                textSetColor(0x40201008);
                textQueueString((s16)(lbl_8034B9E8 + animation->unk24),
                    (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[2]);
            } else {
                textSetColor(0xFF201008);
                x = (s16)(animation->unk24);
                y = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)line);
                stats = &((wshopComparisons *)lbl_803471B8->comparisons)->ship[i].oldItem;
                textQueueDecimalNumber(x + lbl_802B8ECC.first[0],y,(u32)stats->unk8,0xC004);
                textQueueDecimalNumber(x + lbl_802B8ECC.first[1],y,(u32)stats->unkA,0xC004);
                textQueueDecimalNumber(x + lbl_802B8ECC.first[2],y,(u32)stats->unkE,0xC004);
                textQueueDecimalNumber(x + lbl_802B8ECC.first[3],y,(u32)stats->unk14,0xC004);
            }
            textQueueString((s16)(44.0f + animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetName(ROSTER->accessories[i]));
            itemDrawIcon(animation,(const Vec2 *)&animation->unk24,ROSTER->accessories[i],-1,16,(s16)(60 + row),animation->unk34);
        } else {
            textSetColor(0xFF201008);
            textQueueString((s16)(44.0f + animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[0]);
            x = (s16)(animation->unk24);
            y = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)line);
            stats = &((wshopComparisons *)lbl_803471B8->comparisons)->ship[i].oldItem;
            textQueueDecimalNumber(x + lbl_802B8ECC.first[0],y,(u32)stats->unk8,0xC004);
            textQueueDecimalNumber(x + lbl_802B8ECC.first[1],y,(u32)stats->unkA,0xC004);
            textQueueDecimalNumber(x + lbl_802B8ECC.first[2],y,(u32)stats->unkE,0xC004);
            textQueueDecimalNumber(x + lbl_802B8ECC.first[3],y,(u32)stats->unk14,0xC004);
        }
    }
}

/* NON_MATCHING: wshopDrawShipAccessorySlotDiffs - Structured accessory rows still change stack allocation and scheduling. */
void wshopDrawShipAccessorySlotDiffs(Task *task)
{
    Animation *animation = task->animation;
    s32 i,row = 0,line = 0;
    s16 item;
    for (i = 0; i < 3; ++i,row += 25,line += 24) {
        item = ROSTER->accessories[i];
        if (item != -1) {
            if (item == animation->unk56) {
                textSetColor(0x40201008);
                textQueueString((s16)(lbl_8034B9E8 + animation->unk24),
                    (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[2]);
            } else {
                textSetColor(0xFF201008);
                wshopDrawShipItemStatDiffs((s16)(animation->unk24),
                    (s16)((lbl_8034B9D8 + animation->unk28) + (f32)line),(s16)animation->unk56,ROSTER->accessories[i]);
            }
            textQueueString((s16)(44.0f + animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetName(ROSTER->accessories[i]));
            itemDrawIcon(animation,(const Vec2 *)&animation->unk24,ROSTER->accessories[i],-1,16,(s16)(60 + row),animation->unk34);
        } else {
            textSetColor(0xFF201008);
            textQueueString((s16)(44.0f + animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[0]);
            wshopDrawShipItemStatDiffs((s16)(animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)line),(s16)animation->unk56,ROSTER->accessories[i]);
        }
    }
}

/* NON_MATCHING: wshopDrawShipWeaponSlotStats - pass 1: structured ship slots and typed descriptor reads change scheduling. */
void wshopDrawShipWeaponSlotStats(Task *task)
{
    Animation *animation = task->animation;
    s32 i,row = 0,line = 0,message;
    s16 x,y,availability;
    u32 color;
    f32 brightness;
    wshopItemDescriptor *stats;
    for (i = 0; i < 4; ++i) WshopEquipMakeParametaS((s16)animation->unk56,(u16)i);
    for (i = 0; i < 4; ++i,row += 25,line += 24) {
        availability = wshopGetShipSlotEquipStatus((s16)i,(s16)animation->unk56);
        /* [V] The complete callee returns only 0, 1, or 2. */
        switch (availability) {
        case 0:
            brightness = animation->unk34; color = 0xFF201008; message = -1;
            textSetColor(0xFF201008);
            x = (s16)(animation->unk24);
            y = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)line);
            stats = &((wshopComparisons *)lbl_803471B8->comparisons)->ship[i].oldItem;
            textQueueDecimalNumber(x + lbl_802B8EBC.first[0],y,(u32)stats->unk6,0xC004);
            textQueueDecimalNumber(x + lbl_802B8EBC.first[1],y,(u32)stats->unkC,0xC004);
            textQueueDecimalNumber(x + lbl_802B8EBC.first[2],y,(u32)stats->unk10,0xC004);
            textQueueDecimalNumber(x + lbl_802B8EBC.first[3],y,(u32)stats->unk12,0xC001);
            break;
        case 1:
            color = 0x40201008; message = 2; brightness = 0.7f * animation->unk34; break;
        case 2:
            color = 0x40201008; message = 1; brightness = 0.7f * animation->unk34; break;
        }
        textSetColor(color);
        itemDrawIcon(animation,(const Vec2 *)&animation->unk24,ROSTER->gear[i].itemId,-1,16,(s16)(60 + row),brightness);
        textQueueString((s16)(44.0f + animation->unk24),
            (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetName(ROSTER->gear[i].itemId));
        if (message != -1)
            textQueueString((s16)(lbl_8034B9A0 + animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[message]);
    }
}

/* NON_MATCHING: wshopDrawShipWeaponSlotDiffs - Structured ship slots still change stack allocation and scheduling. */
void wshopDrawShipWeaponSlotDiffs(Task *task)
{
    Animation *animation = task->animation;
    s32 i,row = 0,line = 0,message;
    s16 availability;
    u32 color;
    f32 brightness;
    for (i = 0; i < 4; ++i,row += 25,line += 24) {
        availability = wshopGetShipSlotEquipStatus((s16)i,(s16)animation->unk56);
        /* [V] The complete callee returns only 0, 1, or 2. */
        switch (availability) {
        case 0:
            color = 0xFF201008; message = -1; brightness = animation->unk34;
            wshopDrawShipItemStatDiffs((s16)(animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)line),(s16)animation->unk56,ROSTER->gear[i].itemId);
            break;
        case 1:
            color = 0x40201008; message = 2; brightness = 0.7f * animation->unk34; break;
        case 2:
            color = 0x40201008; message = 1; brightness = 0.7f * animation->unk34; break;
        }
        textSetColor(color);
        itemDrawIcon(animation,(const Vec2 *)&animation->unk24,ROSTER->gear[i].itemId,-1,16,(s16)(60 + row),brightness);
        textQueueString((s16)(44.0f + animation->unk24),
            (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetName(ROSTER->gear[i].itemId));
        if (message != -1)
            textQueueString((s16)(lbl_8034B9A0 + animation->unk24),
                (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[message]);
    }
}

/* NON_MATCHING: wshopDrawEquipmentComparisonPair - Typed comparison panels and local arrays still change stack allocation, scheduling and relocations. */
void wshopDrawEquipmentComparisonPair(Task *task) {
    s16 deltas[7],reverse[7];
    Vec2 pulse0,pulse1,pulse2;
    ActorPanel *memberComparison;
    ActorPanel *memberComparison2;
    ActorPanel *memberComparison3;
    ActorPanel *memberComparison4;
    ActorPanel *memberComparison5;
    ActorPanel *memberComparison6;
    ActorValues *memberStats;
    ActorValues *memberStats2;
    wshopItemDescriptor *itemStats;
    wshopItemDescriptor *itemStats2;
    wshopItemDescriptor *itemStats3;
    wshopItemDescriptor *itemStats4;
    wshopItemDescriptor *itemStats5;
    ShipPanel *shipComparison;
    ShipPanel *shipComparison2;
    ShipValues *shipStats;
    ShipValues *shipStats2;
    wshopComparisons *comparisons;
    wshopComparisons *comparisons2;
    wshopComparisons *comparisons3;
    wshopComparisons *comparisons4;
    wshopComparisons *comparisons5;
    wshopComparisons *comparisons6;
    wshopComparisons *comparisons7;
    wshopComparisons *comparisons8;
    wshopComparisons *comparisons9;
    wshopComparisons *comparisons10;
    wshopComparisons *comparisons11;
    wshopComparisons *comparisons12;
    wshopComparisons *comparisons13;
    wshopComparisons *comparisons14;
    Animation *secondaryAnimation;
    Animation *secondaryAnimation2;
    Animation *secondaryAnimation3;
    Animation *secondaryAnimation4;
    Animation *secondaryAnimation5;
    Animation *secondaryAnimation6;
    Animation *secondaryAnimation7;
    Animation *secondaryAnimation8;
    Animation *secondaryAnimation9;
    Animation *secondaryAnimation10;
    Animation *secondaryAnimation11;
    Animation *secondaryAnimation12;
    Animation *secondaryAnimation13;
    Animation *animation;
    Animation *animation2;
    Animation *animation3;
    Animation *secondaryAnimation14;
    Animation *animation4;
    Animation *secondaryAnimation15;
    Animation *animation5;
    Animation *animation6;
    Animation *animation7;
    Animation *animation8;
    Animation *animation9;
    Animation *animation10;
    Animation *secondaryAnimation16;
    Animation *animation11;
    Animation *animation12;
    Animation *secondaryAnimation17;
    Animation *secondaryAnimation18;
    Animation *animation13;
    Animation *secondaryAnimation19;
    Animation *animation14;
    Animation *secondaryAnimation20;
    Animation *secondaryAnimation21;
    Animation *animation15;
    Control *control;
    Control *control2;
    Control *control3;
    Control *control4;
    Control *control5;
    Control *control6;
    Control *control7;
    Control *control8;
    Control *control9;
    Control *control10;
    Control *control11;
    Control *control12;
    f32 panelY;
    f32 statX;
    f32 statX2;
    f32 statX3;
    f32 statX4;
    f32 statX5;
    f32 statX6;
    f32 statX7;
    f32 panelX;
    f32 panelX2;
    f32 statX8;
    f32 statX9;
    f32 statX10;
    f32 statX11;
    f32 statX12;
    f32 statX13;
    f32 statX14;
    f32 statX15;
    f32 statX16;
    f32 statX17;
    f32 statX18;
    f32 statX19;
    f32 statX20;
    f32 statX21;
    f32 statX22;
    f32 statX23;
    f32 statX24;
    f32 statX25;
    f32 statX26;
    f32 statX27;
    f32 statX28;
    f32 statX29;
    f32 statX30;
    f32 statX31;
    f32 statX32;
    f32 statX33;
    f32 panelX3;
    f32 panelX4;
    f32 statY;
    f32 statY2;
    f32 statY3;
    f32 statY4;
    f32 statY5;
    f32 statY6;
    f32 statY7;
    f32 panelY2;
    f32 panelY3;
    f32 statY8;
    f32 statY9;
    f32 statY10;
    f32 statY11;
    f32 statY12;
    f32 statY13;
    f32 statY14;
    f32 panelY4;
    s16 *deltaEntry;
    s16 *deltaEntry2;
    s16 statDelta;
    s16 statX34;
    s16 statValue;
    s16 statValue2;
    s16 statValue3;
    s16 statValue4;
    s16 statValue5;
    s16 statValue6;
    s16 statValue7;
    s16 statValue8;
    s16 statValue9;
    s16 statValue22;
    s16 statValue32;
    s16 statX35;
    s16 statValue10;
    s16 statValue11;
    s16 statValue12;
    s16 statValue13;
    s16 statValue14;
    s16 statValue15;
    s16 statValue16;
    s16 statValue17;
    s16 statValue18;
    s16 statValue19;
    s16 statValue20;
    s16 statValue21;
    s16 statValue23;
    s16 statValue24;
    s16 statValue25;
    s16 statY15;
    s16 statY22;
    s16 statValue42;
    s16 statX210;
    s16 statDelta2;
    s16 statValue26;
    s16 panelX5;
    s16 panelY5;
    s16 panelY6;
    s16 statValue27;
    s16 statValue28;
    s16 statValue29;
    s16 statValue30;
    s16 statValue31;
    s16 statValue33;
    s16 panelX6;
    s16 panelY7;
    s16 panelY8;
    s16 panelY9;
    s16 panelY10;
    s16 panelY11;
    s16 panelX7;
    s16 panelY12;
    s16 panelY13;
    s16 panelY14;
    s16 panelX8;
    s16 panelX9;
    s16 panelY15;
    s16 panelY16;
    s16 panelY17;
    s16 panelY18;
    s16 panelX10;
    s16 panelX11;
    s16 panelY19;
    s16 panelX12;
    s16 panelY20;
    s16 panelX13;
    s16 itemId;
    s16 panelX14;
    s16 panelX15;
    s16 panelX16;
    s16 panelX17;
    s16 panelX18;
    s16 panelX19;
    s16 itemId2;
    s16 panelX20;
    s16 statIndex;
    s16 statIndex2;
    u16 panelKind;
    u16 entryIndex;
    u16 entryIndex2;
    u16 entryIndex3;
    u16 entryIndex4;
    u16 entryIndex5;
    u16 entryIndex6;
    u16 entryIndex7;
    u16 entryIndex8;
    u16 entryIndex9;
    u16 entryIndex10;
    u16 entryIndex11;
    u16 entryIndex12;
    const Vec2 *statPosition;
    const Vec2 *statPosition2;

    textSetPriority(-27.5f + task->animation->priority);
    panelKind = task->animation->unk54;
    switch ((s32) panelKind) {                        
    case 0:
        textSetColor(0xFF201008U);
        animation = task->animation;
        textQueueString((s16)(44.0f + animation->x), (s16)(5.0f + animation->y), lbl_803471B8->roster->actors[animation->unk56].nameText);
        animation7 = task->animation;
        entryIndex11 = animation7->unk56;
        if ((u8) lbl_803471B8->roster->compareMode[entryIndex11] == 0) {
            panelY = 31.0f + animation7->y;
            panelX4 = animation7->x - 14.0f;
            comparisons2 = lbl_803471B8->comparisons;
            memberStats2 = &comparisons2->actors[entryIndex11].before;
            menuDrawSignedNumber((s32) comparisons2->actors[entryIndex11].before.values[0], 0xC004U, panelX4 + lbl_802B6A18.statPositions[0].x, panelY + lbl_802B6A18.statPositions[0].y);
            menuDrawSignedNumber((s32) memberStats2->values[1], 0xC004U, panelX4 + lbl_802B6A18.statPositions[1].x, panelY + lbl_802B6A18.statPositions[1].y);
            menuDrawSignedNumber((s32) memberStats2->values[2], 0xC004U, panelX4 + lbl_802B6A18.statPositions[2].x, panelY + lbl_802B6A18.statPositions[2].y);
            menuDrawSignedNumber((s32) memberStats2->values[3], 0xC004U, panelX4 + lbl_802B6A18.statPositions[3].x, panelY + lbl_802B6A18.statPositions[3].y);
            menuDrawSignedNumber((s32) memberStats2->values[4], 0xC004U, panelX4 + lbl_802B6A18.statPositions[4].x, panelY + lbl_802B6A18.statPositions[4].y);
            menuDrawSignedNumber((s32) memberStats2->values[5], 0xC004U, panelX4 + lbl_802B6A18.statPositions[5].x, panelY + lbl_802B6A18.statPositions[5].y);
            menuDrawSignedNumber((s32) memberStats2->values[6], 0xC004U, panelX4 + lbl_802B6A18.statPositions[6].x, panelY + lbl_802B6A18.statPositions[6].y);
        } else if ((u32) task->control->unk10 == 1) {
            memberComparison3 = &lbl_803471B8->comparisons->actors[entryIndex11];
            panelY9 = (s16)(31.0f + animation7->y);
            panelX8 = (s16)(animation7->x - 14.0f);
            statValue26 = memberComparison3->before.values[0];
            statY8 = (f32) panelY9 + lbl_802B6A18.statPositions[0].y;
            statX19 = (f32) panelX8 + lbl_802B6A18.statPositions[0].x;
            textSetColor(memberComparison3->after.colors[0]);
            menuDrawSignedNumber((s32) statValue26, 0xC004U, statX19, statY8);
            statValue27 = memberComparison3->before.values[1];
            statY9 = (f32) panelY9 + lbl_802B6A18.statPositions[1].y;
            statX28 = (f32) panelX8 + lbl_802B6A18.statPositions[1].x;
            textSetColor(memberComparison3->after.colors[1]);
            menuDrawSignedNumber((s32) statValue27, 0xC004U, statX28, statY9);
            statValue28 = memberComparison3->before.values[2];
            statY10 = (f32) panelY9 + lbl_802B6A18.statPositions[2].y;
            statX29 = (f32) panelX8 + lbl_802B6A18.statPositions[2].x;
            textSetColor(memberComparison3->after.colors[2]);
            menuDrawSignedNumber((s32) statValue28, 0xC004U, statX29, statY10);
            statValue29 = memberComparison3->before.values[3];
            statY11 = (f32) panelY9 + lbl_802B6A18.statPositions[3].y;
            statX30 = (f32) panelX8 + lbl_802B6A18.statPositions[3].x;
            textSetColor(memberComparison3->after.colors[3]);
            menuDrawSignedNumber((s32) statValue29, 0xC004U, statX30, statY11);
            statValue30 = memberComparison3->before.values[4];
            statY12 = (f32) panelY9 + lbl_802B6A18.statPositions[4].y;
            statX31 = (f32) panelX8 + lbl_802B6A18.statPositions[4].x;
            textSetColor(memberComparison3->after.colors[4]);
            menuDrawSignedNumber((s32) statValue30, 0xC004U, statX31, statY12);
            statValue31 = memberComparison3->before.values[5];
            statY13 = (f32) panelY9 + lbl_802B6A18.statPositions[5].y;
            statX32 = (f32) panelX8 + lbl_802B6A18.statPositions[5].x;
            textSetColor(memberComparison3->after.colors[5]);
            menuDrawSignedNumber((s32) statValue31, 0xC004U, statX32, statY13);
            statValue33 = memberComparison3->before.values[6];
            statY14 = (f32) panelY9 + lbl_802B6A18.statPositions[6].y;
            statX33 = (f32) panelX8 + lbl_802B6A18.statPositions[6].x;
            textSetColor(memberComparison3->after.colors[6]);
            menuDrawSignedNumber((s32) statValue33, 0xC004U, statX33, statY14);
            textSetColor(0xFF201008U);
        } else {
            memberComparison = &lbl_803471B8->comparisons->actors[entryIndex11];
            panelY7 = (s16)(31.0f + animation7->y);
            deltas[0] = memberComparison->before.values[0] - memberComparison->after.values[0];
            panelX6 = (s16)(animation7->x - 14.0f);
            deltas[1] = memberComparison->before.values[1] - memberComparison->after.values[1];
            deltas[2] = memberComparison->before.values[2] - memberComparison->after.values[2];
            deltas[3] = memberComparison->before.values[3] - memberComparison->after.values[3];
            deltas[4] = memberComparison->before.values[4] - memberComparison->after.values[4];
            deltas[5] = memberComparison->before.values[5] - memberComparison->after.values[5];
            deltas[6] = memberComparison->before.values[6] - memberComparison->after.values[6];
            textPushColor();
            deltaEntry = &deltas[0];
            statPosition = lbl_802B6A18.statPositions;
            statIndex = 0;
            while (statIndex < 7) {
                statDelta = *deltaEntry;
                statY15 = (s16)((f32) panelY7 + statPosition->y);
                statX210 = (s16)((f32) panelX6 + statPosition->x);
                if (statDelta != 0) {
                    if (statDelta < 0) {
                        textSetColor(0xFFA00000U);
                        textQueueString(statX210, statY15, lbl_8034B914);
                        textQueueDecimalNumber(statX210, statY15, (u32) (u16) (statDelta * -1), 0xC004U);
                    } else {
                        textSetColor(0xFF00A000U);
                        textQueueString(statX210, statY15, lbl_8034B918);
                        textQueueDecimalNumber(statX210, statY15, (u32) statDelta, 0xC004U);
                    }
                }
                ++deltaEntry;
                ++statPosition;
                statIndex += 1;
            }
            textPopColor(1);
        }
        textSetColor(0xFF201008U);
        itemId = lbl_803471B8->comparisons->actors[task->animation->unk56].oldItem.itemId;
        if (itemId == -1) {
            secondaryAnimation14 = task->secondaryAnimation;
            textQueueString((s16)(44.0f + secondaryAnimation14->x), (s16)(5.0f + secondaryAnimation14->y), *lbl_802EC04C);
        } else {
            secondaryAnimation4 = task->secondaryAnimation;
            textQueueString((s16)(44.0f + secondaryAnimation4->x), (s16)(5.0f + secondaryAnimation4->y), itemGetDisplayName((s32) itemId));
            secondaryAnimation10 = task->secondaryAnimation;
            memberComparison5 = &lbl_803471B8->comparisons->actors[task->animation->unk56];
            itemDrawIcon(secondaryAnimation10, (Vec2 *) &secondaryAnimation10->x, memberComparison5->oldItem.itemId, (s32) lbl_802B6A18.iconColors[memberComparison5->before.weaponElement], 0xA, 6, secondaryAnimation10->unk34);
        }
        secondaryAnimation17 = task->secondaryAnimation;
        entryIndex3 = task->animation->unk56;
        panelY4 = 31.0f + secondaryAnimation17->y;
        comparisons3 = lbl_803471B8->comparisons;
        panelX3 = secondaryAnimation17->x - 14.0f;
        itemStats = &comparisons3->actors[entryIndex3].oldItem;
        menuDrawSignedNumber((s32) comparisons3->actors[entryIndex3].oldItem.unk6, 0xC004U, panelX3 + lbl_802B6A18.statPositions[0].x, panelY4 + lbl_802B6A18.statPositions[0].y);
        menuDrawSignedNumber((s32) itemStats->unk8, 0xC004U, panelX3 + lbl_802B6A18.statPositions[1].x, panelY4 + lbl_802B6A18.statPositions[1].y);
        menuDrawSignedNumber((s32) itemStats->unkA, 0xC004U, panelX3 + lbl_802B6A18.statPositions[2].x, panelY4 + lbl_802B6A18.statPositions[2].y);
        menuDrawSignedNumber((s32) itemStats->unkC, 0xC004U, panelX3 + lbl_802B6A18.statPositions[3].x, panelY4 + lbl_802B6A18.statPositions[3].y);
        menuDrawSignedNumber((s32) itemStats->unkE, 0xC004U, panelX3 + lbl_802B6A18.statPositions[4].x, panelY4 + lbl_802B6A18.statPositions[4].y);
        menuDrawSignedNumber((s32) itemStats->unk10, 0xC004U, panelX3 + lbl_802B6A18.statPositions[5].x, panelY4 + lbl_802B6A18.statPositions[5].y);
        menuDrawSignedNumber((s32) itemStats->unk12, 0xC004U, panelX3 + lbl_802B6A18.statPositions[6].x, panelY4 + lbl_802B6A18.statPositions[6].y);
        return;
    case 1:
        textSetColor(0xFF201008U);
        animation4 = task->animation;
        textQueueString((s16)(44.0f + animation4->x), (s16)(5.0f + animation4->y), lbl_803471B8->roster->actors[animation4->unk56].nameText);
        animation8 = task->animation;
        entryIndex12 = animation8->unk56;
        if ((u8) lbl_803471B8->roster->compareMode[entryIndex12] == 0) {
            if ((u32) task->control->unk10 == 1) {
                memberComparison4 = &lbl_803471B8->comparisons->actors[entryIndex12];
                panelY17 = (s16)(31.0f + animation8->y);
                panelX7 = (s16)(animation8->x - 14.0f);
                statValue18 = memberComparison4->after.values[0];
                statY = (f32) panelY17 + lbl_802B6A18.statPositions[0].y;
                statX = (f32) panelX7 + lbl_802B6A18.statPositions[0].x;
                textSetColor(memberComparison4->before.colors[0]);
                menuDrawSignedNumber((s32) statValue18, 0xC004U, statX, statY);
                statValue19 = memberComparison4->after.values[1];
                statY2 = (f32) panelY17 + lbl_802B6A18.statPositions[1].y;
                statX2 = (f32) panelX7 + lbl_802B6A18.statPositions[1].x;
                textSetColor(memberComparison4->before.colors[1]);
                menuDrawSignedNumber((s32) statValue19, 0xC004U, statX2, statY2);
                statValue20 = memberComparison4->after.values[2];
                statY3 = (f32) panelY17 + lbl_802B6A18.statPositions[2].y;
                statX3 = (f32) panelX7 + lbl_802B6A18.statPositions[2].x;
                textSetColor(memberComparison4->before.colors[2]);
                menuDrawSignedNumber((s32) statValue20, 0xC004U, statX3, statY3);
                statValue21 = memberComparison4->after.values[3];
                statY4 = (f32) panelY17 + lbl_802B6A18.statPositions[3].y;
                statX4 = (f32) panelX7 + lbl_802B6A18.statPositions[3].x;
                textSetColor(memberComparison4->before.colors[3]);
                menuDrawSignedNumber((s32) statValue21, 0xC004U, statX4, statY4);
                statValue23 = memberComparison4->after.values[4];
                statY5 = (f32) panelY17 + lbl_802B6A18.statPositions[4].y;
                statX5 = (f32) panelX7 + lbl_802B6A18.statPositions[4].x;
                textSetColor(memberComparison4->before.colors[4]);
                menuDrawSignedNumber((s32) statValue23, 0xC004U, statX5, statY5);
                statValue24 = memberComparison4->after.values[5];
                statY6 = (f32) panelY17 + lbl_802B6A18.statPositions[5].y;
                statX6 = (f32) panelX7 + lbl_802B6A18.statPositions[5].x;
                textSetColor(memberComparison4->before.colors[5]);
                menuDrawSignedNumber((s32) statValue24, 0xC004U, statX6, statY6);
                statValue25 = memberComparison4->after.values[6];
                statY7 = (f32) panelY17 + lbl_802B6A18.statPositions[6].y;
                statX7 = (f32) panelX7 + lbl_802B6A18.statPositions[6].x;
                textSetColor(memberComparison4->before.colors[6]);
                menuDrawSignedNumber((s32) statValue25, 0xC004U, statX7, statY7);
                textSetColor(0xFF201008U);
            } else {
                memberComparison2 = &lbl_803471B8->comparisons->actors[entryIndex12];
                panelY8 = (s16)(31.0f + animation8->y);
                reverse[0] = memberComparison2->after.values[0] - memberComparison2->before.values[0];
                panelX5 = (s16)(animation8->x - 14.0f);
                reverse[1] = memberComparison2->after.values[1] - memberComparison2->before.values[1];
                reverse[2] = memberComparison2->after.values[2] - memberComparison2->before.values[2];
                reverse[3] = memberComparison2->after.values[3] - memberComparison2->before.values[3];
                reverse[4] = memberComparison2->after.values[4] - memberComparison2->before.values[4];
                reverse[5] = memberComparison2->after.values[5] - memberComparison2->before.values[5];
                reverse[6] = memberComparison2->after.values[6] - memberComparison2->before.values[6];
                textPushColor();
                deltaEntry2 = &reverse[0];
                statPosition2 = lbl_802B6A18.statPositions;
                statIndex2 = 0;
                while (statIndex2 < 7) {
                    statDelta2 = *deltaEntry2;
                    statY22 = (s16)((f32) panelY8 + statPosition2->y);
                    statX34 = (s16)((f32) panelX5 + statPosition2->x);
                    if (statDelta2 != 0) {
                        if (statDelta2 < 0) {
                            textSetColor(0xFFA00000U);
                            textQueueString(statX34, statY22, lbl_8034B914);
                            textQueueDecimalNumber(statX34, statY22, (u32) (u16) (statDelta2 * -1), 0xC004U);
                        } else {
                            textSetColor(0xFF00A000U);
                            textQueueString(statX34, statY22, lbl_8034B918);
                            textQueueDecimalNumber(statX34, statY22, (u32) statDelta2, 0xC004U);
                        }
                    }
                    ++deltaEntry2;
                    ++statPosition2;
                    statIndex2 += 1;
                }
                textPopColor(1);
            }
            secondaryAnimation11 = task->secondaryAnimation;
            itemDrawIcon(secondaryAnimation11, (Vec2 *) &secondaryAnimation11->x, lbl_803471B8->comparisons->actors[task->animation->unk56].newItem.itemId, -1, 0xA, 6, secondaryAnimation11->unk34);
        } else {
            panelY2 = 31.0f + animation8->y;
            panelX = animation8->x - 14.0f;
            comparisons4 = lbl_803471B8->comparisons;
            memberStats = &comparisons4->actors[entryIndex12].after;
            menuDrawSignedNumber((s32) comparisons4->actors[entryIndex12].after.values[0], 0xC004U, panelX + lbl_802B6A18.statPositions[0].x, panelY2 + lbl_802B6A18.statPositions[0].y);
            menuDrawSignedNumber((s32) memberStats->values[1], 0xC004U, panelX + lbl_802B6A18.statPositions[1].x, panelY2 + lbl_802B6A18.statPositions[1].y);
            menuDrawSignedNumber((s32) memberStats->values[2], 0xC004U, panelX + lbl_802B6A18.statPositions[2].x, panelY2 + lbl_802B6A18.statPositions[2].y);
            menuDrawSignedNumber((s32) memberStats->values[3], 0xC004U, panelX + lbl_802B6A18.statPositions[3].x, panelY2 + lbl_802B6A18.statPositions[3].y);
            menuDrawSignedNumber((s32) memberStats->values[4], 0xC004U, panelX + lbl_802B6A18.statPositions[4].x, panelY2 + lbl_802B6A18.statPositions[4].y);
            menuDrawSignedNumber((s32) memberStats->values[5], 0xC004U, panelX + lbl_802B6A18.statPositions[5].x, panelY2 + lbl_802B6A18.statPositions[5].y);
            menuDrawSignedNumber((s32) memberStats->values[6], 0xC004U, panelX + lbl_802B6A18.statPositions[6].x, panelY2 + lbl_802B6A18.statPositions[6].y);
            secondaryAnimation12 = task->secondaryAnimation;
            memberComparison6 = &lbl_803471B8->comparisons->actors[task->animation->unk56];
            itemDrawIcon(secondaryAnimation12, (Vec2 *) &secondaryAnimation12->x, memberComparison6->oldItem.itemId, (s32) lbl_802B6A18.iconColors[memberComparison6->after.weaponElement], 0xA, 6, secondaryAnimation12->unk34);
        }
        textSetColor(0xFF201008U);
        itemId2 = lbl_803471B8->comparisons->actors[task->animation->unk56].newItem.itemId;
        if (itemId2 == -1) {
            secondaryAnimation15 = task->secondaryAnimation;
            textQueueString((s16)(44.0f + secondaryAnimation15->x), (s16)(5.0f + secondaryAnimation15->y), *lbl_802EC04C);
        } else {
            secondaryAnimation = task->secondaryAnimation;
            textQueueString((s16)(44.0f + secondaryAnimation->x), (s16)(5.0f + secondaryAnimation->y), itemGetDisplayName((s32) itemId2));
        }
        secondaryAnimation18 = task->secondaryAnimation;
        entryIndex4 = task->animation->unk56;
        panelY3 = 31.0f + secondaryAnimation18->y;
        comparisons5 = lbl_803471B8->comparisons;
        panelX2 = secondaryAnimation18->x - 14.0f;
        itemStats4 = &comparisons5->actors[entryIndex4].newItem;
        menuDrawSignedNumber((s32) comparisons5->actors[entryIndex4].newItem.unk6, 0xC004U, panelX2 + lbl_802B6A18.statPositions[0].x, panelY3 + lbl_802B6A18.statPositions[0].y);
        menuDrawSignedNumber((s32) itemStats4->unk8, 0xC004U, panelX2 + lbl_802B6A18.statPositions[1].x, panelY3 + lbl_802B6A18.statPositions[1].y);
        menuDrawSignedNumber((s32) itemStats4->unkA, 0xC004U, panelX2 + lbl_802B6A18.statPositions[2].x, panelY3 + lbl_802B6A18.statPositions[2].y);
        menuDrawSignedNumber((s32) itemStats4->unkC, 0xC004U, panelX2 + lbl_802B6A18.statPositions[3].x, panelY3 + lbl_802B6A18.statPositions[3].y);
        menuDrawSignedNumber((s32) itemStats4->unkE, 0xC004U, panelX2 + lbl_802B6A18.statPositions[4].x, panelY3 + lbl_802B6A18.statPositions[4].y);
        menuDrawSignedNumber((s32) itemStats4->unk10, 0xC004U, panelX2 + lbl_802B6A18.statPositions[5].x, panelY3 + lbl_802B6A18.statPositions[5].y);
        menuDrawSignedNumber((s32) itemStats4->unk12, 0xC004U, panelX2 + lbl_802B6A18.statPositions[6].x, panelY3 + lbl_802B6A18.statPositions[6].y);
        menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B6A18.compareBase, 2U, &task->animation->unk24, lbl_8034B91C, 1.0f, 1.0f);
        control10 = task->control;
        if ((u32) control10->unkC <= 0x18U) {
            animation13 = task->animation;
            pulse0.x = animation13->unk24;
            pulse0.y = animation13->unk28 + (f32) control10->unk8;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6A18.comparePulse, 1U, &pulse0.x, lbl_8034B91C, 1.0f, 1.0f);
        }
        control9 = task->control;
        control9->unkC += 1;
        control5 = task->control;
        if ((u32) control5->unkC >= 0x1EU) {
            control5->unkC = 0;
        }
        control6 = task->control;
        control6->unk8 = (u32) control6->unkC >> 1U;
        return;
    case 2:
        textSetColor(0xFF201008U);
        animation5 = task->animation;
        textQueueString((s16)(38.0f + animation5->x), (s16)(5.0f + animation5->y), lbl_803471B8->roster->shipNameText);
        animation9 = task->animation;
        entryIndex9 = animation9->unk56;
        if ((u8) lbl_803471B8->roster->compareMode[entryIndex9] == 0) {
            shipComparison2 = &lbl_803471B8->comparisons->ship[entryIndex9];
            panelX20 = (s16)(animation9->x - lbl_8034B920);
            panelY18 = (s16)(31.0f + animation9->y);
            textQueueDecimalNumber((s16) (panelX20 + lbl_802B6A18.accessoryColumns[4]), panelY18, (u32) shipComparison2->before.values[1], 0xC004U);
            textQueueDecimalNumber((s16) (panelX20 + lbl_802B6A18.accessoryColumns[5]), panelY18, (u32) shipComparison2->before.values[2], 0xC004U);
            textQueueDecimalNumber((s16) (panelX20 + lbl_802B6A18.accessoryColumns[6]), panelY18, (u32) shipComparison2->before.values[4], 0xC004U);
            textQueueDecimalNumber((s16) (panelX20 + lbl_802B6A18.accessoryColumns[7]), panelY18, (u32) shipComparison2->before.values[7], 0xC004U);
        } else {
            comparisons10 = lbl_803471B8->comparisons;
            panelX10 = (s16)(animation9->x - lbl_8034B920);
            statValue = comparisons10->ship[entryIndex9].before.values[1];
            panelY12 = (s16)(31.0f + animation9->y);
            statX8 = (f32) (panelX10 + lbl_802B6A18.accessoryColumns[4]);
            textSetColor(comparisons10->ship[entryIndex9].after.colors[1]);
            menuDrawSignedNumber((s32) statValue, 0xC004U, statX8, (f32) panelY12);
            statValue2 = comparisons10->ship[entryIndex9].before.values[2];
            statX9 = (f32) (panelX10 + lbl_802B6A18.accessoryColumns[5]);
            textSetColor(comparisons10->ship[entryIndex9].after.colors[2]);
            menuDrawSignedNumber((s32) statValue2, 0xC004U, statX9, (f32) panelY12);
            statValue3 = comparisons10->ship[entryIndex9].before.values[4];
            statX10 = (f32) (panelX10 + lbl_802B6A18.accessoryColumns[6]);
            textSetColor(comparisons10->ship[entryIndex9].after.colors[4]);
            menuDrawSignedNumber((s32) statValue3, 0xC004U, statX10, (f32) panelY12);
            statValue4 = comparisons10->ship[entryIndex9].before.values[7];
            statX11 = (f32) (panelX10 + lbl_802B6A18.accessoryColumns[7]);
            textSetColor(comparisons10->ship[entryIndex9].after.colors[7]);
            menuDrawSignedNumber((s32) statValue4, 0xC004U, statX11, (f32) panelY12);
        }
        textSetColor(0xFF201008U);
        secondaryAnimation13 = task->secondaryAnimation;
        itemDrawIcon(secondaryAnimation13, (Vec2 *) &secondaryAnimation13->x, lbl_803471B8->comparisons->ship[task->animation->unk56].oldItem.itemId, -1, 7, 6, secondaryAnimation13->unk34);
        secondaryAnimation2 = task->secondaryAnimation;
        textQueueString((s16)(38.0f + secondaryAnimation2->x), (s16)(5.0f + secondaryAnimation2->y), itemGetDisplayName((s32) lbl_803471B8->comparisons->ship[task->animation->unk56].oldItem.itemId));
        secondaryAnimation19 = task->secondaryAnimation;
        entryIndex5 = task->animation->unk56;
        comparisons11 = lbl_803471B8->comparisons;
        itemStats5 = &comparisons11->ship[entryIndex5].oldItem;
        panelX14 = (s16)(secondaryAnimation19->x - lbl_8034B924);
        panelY5 = (s16)(31.0f + secondaryAnimation19->y);
        textQueueDecimalNumber((s16) (panelX14 + lbl_802B6A18.shipColumns[4]), panelY5, (u32) comparisons11->ship[entryIndex5].oldItem.unk6, 0xC004U);
        textQueueDecimalNumber((s16) (panelX14 + lbl_802B6A18.shipColumns[5]), panelY5, (u32) itemStats5->unkC, 0xC004U);
        textQueueDecimalNumber((s16) (panelX14 + lbl_802B6A18.shipColumns[6]), panelY5, (u32) itemStats5->unk10, 0xC004U);
        textQueueDecimalNumber((s16) (panelX14 + lbl_802B6A18.shipColumns[7]), panelY5, (u32) itemStats5->unk12, 0xC001U);
        return;
    case 3:
        textSetColor(0xFF201008U);
        animation6 = task->animation;
        textQueueString((s16)(38.0f + animation6->x), (s16)(5.0f + animation6->y), lbl_803471B8->roster->shipNameText);
        animation10 = task->animation;
        entryIndex10 = animation10->unk56;
        if ((u8) lbl_803471B8->roster->compareMode[entryIndex10] == 0) {
            comparisons12 = lbl_803471B8->comparisons;
            panelX11 = (s16)(animation10->x - lbl_8034B920);
            statValue5 = comparisons12->ship[entryIndex10].after.values[1];
            panelY13 = (s16)(31.0f + animation10->y);
            statX12 = (f32) (panelX11 + lbl_802B6A18.accessoryColumns[4]);
            textSetColor(comparisons12->ship[entryIndex10].before.colors[1]);
            menuDrawSignedNumber((s32) statValue5, 0xC004U, statX12, (f32) panelY13);
            statValue6 = comparisons12->ship[entryIndex10].after.values[2];
            statX13 = (f32) (panelX11 + lbl_802B6A18.accessoryColumns[5]);
            textSetColor(comparisons12->ship[entryIndex10].before.colors[2]);
            menuDrawSignedNumber((s32) statValue6, 0xC004U, statX13, (f32) panelY13);
            statValue7 = comparisons12->ship[entryIndex10].after.values[4];
            statX14 = (f32) (panelX11 + lbl_802B6A18.accessoryColumns[6]);
            textSetColor(comparisons12->ship[entryIndex10].before.colors[4]);
            menuDrawSignedNumber((s32) statValue7, 0xC004U, statX14, (f32) panelY13);
            statValue8 = comparisons12->ship[entryIndex10].after.values[7];
            statX15 = (f32) (panelX11 + lbl_802B6A18.accessoryColumns[7]);
            textSetColor(comparisons12->ship[entryIndex10].before.colors[7]);
            menuDrawSignedNumber((s32) statValue8, 0xC004U, statX15, (f32) panelY13);
        } else {
            comparisons6 = lbl_803471B8->comparisons;
            shipStats2 = &comparisons6->ship[entryIndex10].after;
            panelX15 = (s16)(animation10->x - lbl_8034B920);
            panelY19 = (s16)(31.0f + animation10->y);
            textQueueDecimalNumber((s16) (panelX15 + lbl_802B6A18.accessoryColumns[4]), panelY19, (u32) comparisons6->ship[entryIndex10].after.values[1], 0xC004U);
            textQueueDecimalNumber((s16) (panelX15 + lbl_802B6A18.accessoryColumns[5]), panelY19, (u32) shipStats2->values[2], 0xC004U);
            textQueueDecimalNumber((s16) (panelX15 + lbl_802B6A18.accessoryColumns[6]), panelY19, (u32) shipStats2->values[4], 0xC004U);
            textQueueDecimalNumber((s16) (panelX15 + lbl_802B6A18.accessoryColumns[7]), panelY19, (u32) shipStats2->values[7], 0xC004U);
        }
        textSetColor(0xFF201008U);
        secondaryAnimation7 = task->secondaryAnimation;
        itemDrawIcon(secondaryAnimation7, (Vec2 *) &secondaryAnimation7->x, lbl_803471B8->comparisons->ship[task->animation->unk56].newItem.itemId, -1, 7, 6, secondaryAnimation7->unk34);
        secondaryAnimation3 = task->secondaryAnimation;
        textQueueString((s16)(38.0f + secondaryAnimation3->x), (s16)(5.0f + secondaryAnimation3->y), itemGetDisplayName((s32) lbl_803471B8->comparisons->ship[task->animation->unk56].newItem.itemId));
        secondaryAnimation16 = task->secondaryAnimation;
        entryIndex6 = task->animation->unk56;
        comparisons13 = lbl_803471B8->comparisons;
        panelX12 = (s16)(secondaryAnimation16->x - lbl_8034B920);
        statValue9 = comparisons13->ship[entryIndex6].newItem.unk6;
        panelY14 = (s16)(31.0f + secondaryAnimation16->y);
        statX16 = (f32) (panelX12 + lbl_802B6A18.shipColumns[4]);
        textSetColor(comparisons13->ship[entryIndex6].before.colors[0]);
        menuDrawSignedNumber((s32) statValue9, 0xC004U, statX16, (f32) panelY14);
        statValue22 = comparisons13->ship[entryIndex6].newItem.unkC;
        statX17 = (f32) (panelX12 + lbl_802B6A18.shipColumns[5]);
        textSetColor(comparisons13->ship[entryIndex6].before.colors[3]);
        menuDrawSignedNumber((s32) statValue22, 0xC004U, statX17, (f32) panelY14);
        statValue32 = comparisons13->ship[entryIndex6].newItem.unk10;
        statX18 = (f32) (panelX12 + lbl_802B6A18.shipColumns[6]);
        textSetColor(comparisons13->ship[entryIndex6].before.colors[5]);
        menuDrawSignedNumber((s32) statValue32, 0xC004U, statX18, (f32) panelY14);
        statValue42 = comparisons13->ship[entryIndex6].newItem.unk12;
        statX35 = panelX12 + lbl_802B6A18.shipColumns[7];
        textSetColor(comparisons13->ship[entryIndex6].before.colors[6]);
        textQueueDecimalNumber(statX35, panelY14, (u32) statValue42, 0xC001U);
        menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B6A18.compareBase, 2U, &task->animation->unk24, lbl_8034B91C, 1.0f, 1.0f);
        control11 = task->control;
        if ((u32) control11->unkC <= 0x18U) {
            animation14 = task->animation;
            pulse1.x = animation14->unk24;
            pulse1.y = animation14->unk28 + (f32) control11->unk8;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6A18.comparePulse, 1U, &pulse1.x, lbl_8034B91C, 1.0f, 1.0f);
        }
        control7 = task->control;
        control7->unkC += 1;
        control = task->control;
        if ((u32) control->unkC >= 0x1EU) {
            control->unkC = 0;
        }
        control2 = task->control;
        control2->unk8 = (u32) control2->unkC >> 1U;
        return;
    case 4:
        textSetColor(0xFF201008U);
        animation2 = task->animation;
        textQueueString((s16)(38.0f + animation2->x), (s16)(5.0f + animation2->y), lbl_803471B8->roster->shipNameText);
        animation11 = task->animation;
        entryIndex7 = animation11->unk56;
        if ((u8) lbl_803471B8->roster->compareMode[entryIndex7] == 0) {
            shipComparison = &lbl_803471B8->comparisons->ship[entryIndex7];
            panelX16 = (s16)(animation11->x - lbl_8034B920);
            panelY20 = (s16)(31.0f + animation11->y);
            textQueueDecimalNumber((s16) (panelX16 + lbl_802B6A18.accessoryColumns[4]), panelY20, (u32) shipComparison->before.values[1], 0xC004U);
            textQueueDecimalNumber((s16) (panelX16 + lbl_802B6A18.accessoryColumns[5]), panelY20, (u32) shipComparison->before.values[2], 0xC004U);
            textQueueDecimalNumber((s16) (panelX16 + lbl_802B6A18.accessoryColumns[6]), panelY20, (u32) shipComparison->before.values[4], 0xC004U);
            textQueueDecimalNumber((s16) (panelX16 + lbl_802B6A18.accessoryColumns[7]), panelY20, (u32) shipComparison->before.values[7], 0xC004U);
        } else {
            comparisons14 = lbl_803471B8->comparisons;
            panelX13 = (s16)(animation11->x - lbl_8034B920);
            statValue10 = comparisons14->ship[entryIndex7].before.values[1];
            panelY10 = (s16)(31.0f + animation11->y);
            statX20 = (f32) (panelX13 + lbl_802B6A18.accessoryColumns[4]);
            textSetColor(comparisons14->ship[entryIndex7].after.colors[1]);
            menuDrawSignedNumber((s32) statValue10, 0xC004U, statX20, (f32) panelY10);
            statValue11 = comparisons14->ship[entryIndex7].before.values[2];
            statX21 = (f32) (panelX13 + lbl_802B6A18.accessoryColumns[5]);
            textSetColor(comparisons14->ship[entryIndex7].after.colors[2]);
            menuDrawSignedNumber((s32) statValue11, 0xC004U, statX21, (f32) panelY10);
            statValue12 = comparisons14->ship[entryIndex7].before.values[4];
            statX22 = (f32) (panelX13 + lbl_802B6A18.accessoryColumns[6]);
            textSetColor(comparisons14->ship[entryIndex7].after.colors[4]);
            menuDrawSignedNumber((s32) statValue12, 0xC004U, statX22, (f32) panelY10);
            statValue13 = comparisons14->ship[entryIndex7].before.values[7];
            statX23 = (f32) (panelX13 + lbl_802B6A18.accessoryColumns[7]);
            textSetColor(comparisons14->ship[entryIndex7].after.colors[7]);
            menuDrawSignedNumber((s32) statValue13, 0xC004U, statX23, (f32) panelY10);
        }
        textSetColor(0xFF201008U);
        secondaryAnimation8 = task->secondaryAnimation;
        itemDrawIcon(secondaryAnimation8, (Vec2 *) &secondaryAnimation8->x, lbl_803471B8->comparisons->ship[task->animation->unk56].oldItem.itemId, -1, 7, 6, secondaryAnimation8->unk34);
        secondaryAnimation5 = task->secondaryAnimation;
        textQueueString((s16)(38.0f + secondaryAnimation5->x), (s16)(5.0f + secondaryAnimation5->y), itemGetDisplayName((s32) lbl_803471B8->comparisons->ship[task->animation->unk56].oldItem.itemId));
        secondaryAnimation20 = task->secondaryAnimation;
        entryIndex = task->animation->unk56;
        comparisons7 = lbl_803471B8->comparisons;
        itemStats2 = &comparisons7->ship[entryIndex].oldItem;
        panelX17 = (s16)(secondaryAnimation20->x - lbl_8034B920);
        panelY6 = (s16)(31.0f + secondaryAnimation20->y);
        textQueueDecimalNumber((s16) (panelX17 + lbl_802B6A18.accessoryColumns[4]), panelY6, (u32) comparisons7->ship[entryIndex].oldItem.unk8, 0xC004U);
        textQueueDecimalNumber((s16) (panelX17 + lbl_802B6A18.accessoryColumns[5]), panelY6, (u32) itemStats2->unkA, 0xC004U);
        textQueueDecimalNumber((s16) (panelX17 + lbl_802B6A18.accessoryColumns[6]), panelY6, (u32) itemStats2->unkE, 0xC004U);
        textQueueDecimalNumber((s16) (panelX17 + lbl_802B6A18.accessoryColumns[7]), panelY6, (u32) itemStats2->unk14, 0xC004U);
        return;
    case 5:
        textSetColor(0xFF201008U);
        animation3 = task->animation;
        textQueueString((s16)(38.0f + animation3->x), (s16)(5.0f + animation3->y), lbl_803471B8->roster->shipNameText);
        animation12 = task->animation;
        entryIndex8 = animation12->unk56;
        if ((u8) lbl_803471B8->roster->compareMode[entryIndex8] == 0) {
            comparisons8 = lbl_803471B8->comparisons;
            panelX9 = (s16)(animation12->x - lbl_8034B920);
            statValue14 = comparisons8->ship[entryIndex8].after.values[1];
            panelY11 = (s16)(31.0f + animation12->y);
            statX24 = (f32) (panelX9 + lbl_802B6A18.accessoryColumns[4]);
            textSetColor(comparisons8->ship[entryIndex8].before.colors[1]);
            menuDrawSignedNumber((s32) statValue14, 0xC004U, statX24, (f32) panelY11);
            statValue15 = comparisons8->ship[entryIndex8].after.values[2];
            statX25 = (f32) (panelX9 + lbl_802B6A18.accessoryColumns[5]);
            textSetColor(comparisons8->ship[entryIndex8].before.colors[2]);
            menuDrawSignedNumber((s32) statValue15, 0xC004U, statX25, (f32) panelY11);
            statValue16 = comparisons8->ship[entryIndex8].after.values[4];
            statX26 = (f32) (panelX9 + lbl_802B6A18.accessoryColumns[6]);
            textSetColor(comparisons8->ship[entryIndex8].before.colors[4]);
            menuDrawSignedNumber((s32) statValue16, 0xC004U, statX26, (f32) panelY11);
            statValue17 = comparisons8->ship[entryIndex8].after.values[7];
            statX27 = (f32) (panelX9 + lbl_802B6A18.accessoryColumns[7]);
            textSetColor(comparisons8->ship[entryIndex8].before.colors[7]);
            menuDrawSignedNumber((s32) statValue17, 0xC004U, statX27, (f32) panelY11);
        } else {
            comparisons = lbl_803471B8->comparisons;
            shipStats = &comparisons->ship[entryIndex8].after;
            panelX18 = (s16)(animation12->x - lbl_8034B920);
            panelY15 = (s16)(31.0f + animation12->y);
            textQueueDecimalNumber((s16) (panelX18 + lbl_802B6A18.accessoryColumns[4]), panelY15, (u32) comparisons->ship[entryIndex8].after.values[1], 0xC004U);
            textQueueDecimalNumber((s16) (panelX18 + lbl_802B6A18.accessoryColumns[5]), panelY15, (u32) shipStats->values[2], 0xC004U);
            textQueueDecimalNumber((s16) (panelX18 + lbl_802B6A18.accessoryColumns[6]), panelY15, (u32) shipStats->values[4], 0xC004U);
            textQueueDecimalNumber((s16) (panelX18 + lbl_802B6A18.accessoryColumns[7]), panelY15, (u32) shipStats->values[7], 0xC004U);
        }
        textSetColor(0xFF201008U);
        secondaryAnimation9 = task->secondaryAnimation;
        itemDrawIcon(secondaryAnimation9, (Vec2 *) &secondaryAnimation9->x, lbl_803471B8->comparisons->ship[task->animation->unk56].newItem.itemId, -1, 7, 6, secondaryAnimation9->unk34);
        secondaryAnimation6 = task->secondaryAnimation;
        textQueueString((s16)(38.0f + secondaryAnimation6->x), (s16)(5.0f + secondaryAnimation6->y), itemGetDisplayName((s32) lbl_803471B8->comparisons->ship[task->animation->unk56].newItem.itemId));
        secondaryAnimation21 = task->secondaryAnimation;
        entryIndex2 = task->animation->unk56;
        comparisons9 = lbl_803471B8->comparisons;
        itemStats3 = &comparisons9->ship[entryIndex2].newItem;
        panelX19 = (s16)(secondaryAnimation21->x - lbl_8034B920);
        panelY16 = (s16)(31.0f + secondaryAnimation21->y);
        textQueueDecimalNumber((s16) (panelX19 + lbl_802B6A18.accessoryColumns[4]), panelY16, (u32) comparisons9->ship[entryIndex2].newItem.unk8, 0xC004U);
        textQueueDecimalNumber((s16) (panelX19 + lbl_802B6A18.accessoryColumns[5]), panelY16, (u32) itemStats3->unkA, 0xC004U);
        textQueueDecimalNumber((s16) (panelX19 + lbl_802B6A18.accessoryColumns[6]), panelY16, (u32) itemStats3->unkE, 0xC004U);
        textQueueDecimalNumber((s16) (panelX19 + lbl_802B6A18.accessoryColumns[7]), panelY16, (u32) itemStats3->unk14, 0xC004U);
        menuDrawLayout(&lbl_803082D0.textureBank, lbl_802B6A18.compareBase, 2U, &task->animation->unk24, lbl_8034B91C, 1.0f, 1.0f);
        control12 = task->control;
        if ((u32) control12->unkC <= 0x18U) {
            animation15 = task->animation;
            pulse2.x = animation15->unk24;
            pulse2.y = animation15->unk28 + (f32) control12->unk8;
            menuDrawLayout(&lbl_803082D0.textureBank, &lbl_802B6A18.comparePulse, 1U, &pulse2.x, lbl_8034B91C, 1.0f, 1.0f);
        }
        control8 = task->control;
        control8->unkC += 1;
        control3 = task->control;
        if ((u32) control3->unkC >= 0x1EU) {
            control3->unkC = 0;
        }
        control4 = task->control;
        control4->unk8 = (u32) control4->unkC >> 1U;
        return;
    }
}

/* NON_MATCHING: wshopItemDetailsTask - Restored task, category and separate panel switches; typed descriptor loads and scheduling still differ. */
void wshopItemDetailsTask(Task *task)
{
    wshopItemDescriptor ship,actor;
    Animation *animation;
    f32 saved;
    s16 item,x,y;
    u16 panel;
    f32 drawX,drawY;
    if (lbl_803475D8) task->state = 255;
    switch (task->state) {
    case 0: case 1: case 254:
        if (task->control->hidden == 1) return;
        animationUpdate(task->animation);
        saved = textGetPriority();
        textPushColor();
        textSetColor(0xFF201008);
        animation = task->animation;
        menuDrawLayout(&lbl_803082D0.textureBank,lbl_802B6A18.detailFrames[animation->unk52].entries,
            lbl_802B6A18.detailFrames[animation->unk52].count,&animation->x,animation->priority,1.0f,1.0f);
        textSetPriority(-27.5f + task->animation->priority);
        item = wshopGetSelectedSellItemId((Task *)lbl_803471B8);
        switch (itemGetCategory(item)) {
        case 0: case 1: case 2: case 3: case 7:
            wshopFillMemberItemDescriptor(&actor,item);
            break;
        case 5: case 6:
            wshopFillShipItemDescriptor(&ship,item);
            break;
        }
        textSetColor(0xFF201008);
        animation = task->animation;
        panel = animation->unk52;
        switch (panel) {
        case 0:
            itemDrawIcon(animation,(const Vec2 *)&animation->x,item,-1,8,6,1.0f);
            if (item != -1)
                textQueueString((s16)(lbl_8034B98C + task->animation->x),
                    (s16)(lbl_8034B93C + task->animation->y),itemGetName(item));
            textQueueString((s16)(lbl_8034B95C + task->animation->x),
                (s16)(lbl_8034B93C + task->animation->y),lbl_8034B984);
            textQueueDecimalNumber((s16)(20.0f + (lbl_8034B95C + task->animation->x)),
                (s16)(lbl_8034B93C + task->animation->y),(u32)inventoryGetItemCount(item),0xC002);
            animation = task->animation;
            drawY = lbl_8034B948 + animation->y;
            drawX = animation->x - 14.0f;
            menuDrawSignedNumber(actor.unk6,0xC004,drawX + lbl_802B6A18.statPositions[0].x,drawY + lbl_802B6A18.statPositions[0].y);
            menuDrawSignedNumber(actor.unk8,0xC004,drawX + lbl_802B6A18.statPositions[1].x,drawY + lbl_802B6A18.statPositions[1].y);
            menuDrawSignedNumber(actor.unkA,0xC004,drawX + lbl_802B6A18.statPositions[2].x,drawY + lbl_802B6A18.statPositions[2].y);
            menuDrawSignedNumber(actor.unkC,0xC004,drawX + lbl_802B6A18.statPositions[3].x,drawY + lbl_802B6A18.statPositions[3].y);
            menuDrawSignedNumber(actor.unkE,0xC004,drawX + lbl_802B6A18.statPositions[4].x,drawY + lbl_802B6A18.statPositions[4].y);
            menuDrawSignedNumber(actor.unk10,0xC004,drawX + lbl_802B6A18.statPositions[5].x,drawY + lbl_802B6A18.statPositions[5].y);
            menuDrawSignedNumber(actor.unk12,0xC004,drawX + lbl_802B6A18.statPositions[6].x,drawY + lbl_802B6A18.statPositions[6].y);
            break;
        case 2:
            itemDrawIcon(animation,(const Vec2 *)&animation->x,item,-1,8,6,1.0f);
            if (item != -1)
                textQueueString((s16)(lbl_8034B98C + task->animation->x),
                    (s16)(lbl_8034B93C + task->animation->y),itemGetName(item));
            textQueueString((s16)(lbl_8034B95C + task->animation->x),
                (s16)(lbl_8034B93C + task->animation->y),lbl_8034B984);
            textQueueDecimalNumber((s16)(20.0f + (lbl_8034B95C + task->animation->x)),
                (s16)(lbl_8034B93C + task->animation->y),(u32)inventoryGetItemCount(item),0xC002);
            animation = task->animation;
            x = (s16)(animation->x - 14.0f);
            y = (s16)(lbl_8034B948 + animation->y);
            textQueueDecimalNumber(x + lbl_802B6A18.shipColumns[4],y,(u32)ship.unk6,0xC004);
            textQueueDecimalNumber(x + lbl_802B6A18.shipColumns[5],y,(u32)ship.unkC,0xC004);
            textQueueDecimalNumber(x + lbl_802B6A18.shipColumns[6],y,(u32)ship.unk10,0xC004);
            textQueueDecimalNumber(x + lbl_802B6A18.shipColumns[7],y,(u32)ship.unk12,0xC001);
            break;
        case 1:
            itemDrawIcon(animation,(const Vec2 *)&animation->x,item,-1,8,6,1.0f);
            if (item != -1)
                textQueueString((s16)(lbl_8034B98C + task->animation->x),
                    (s16)(lbl_8034B93C + task->animation->y),itemGetName(item));
            textQueueString((s16)(lbl_8034B95C + task->animation->x),
                (s16)(lbl_8034B93C + task->animation->y),lbl_8034B984);
            textQueueDecimalNumber((s16)(20.0f + (lbl_8034B95C + task->animation->x)),
                (s16)(lbl_8034B93C + task->animation->y),(u32)inventoryGetItemCount(item),0xC002);
            animation = task->animation;
            x = (s16)(animation->x - 14.0f);
            y = (s16)(lbl_8034B948 + animation->y);
            textQueueDecimalNumber(x + lbl_802B6A18.accessoryColumns[4],y,(u32)ship.unk8,0xC004);
            textQueueDecimalNumber(x + lbl_802B6A18.accessoryColumns[5],y,(u32)ship.unkA,0xC004);
            textQueueDecimalNumber(x + lbl_802B6A18.accessoryColumns[6],y,(u32)ship.unkE,0xC004);
            textQueueDecimalNumber(x + lbl_802B6A18.accessoryColumns[7],y,(u32)ship.unk14,0xC004);
            break;
        case 3:
            itemDrawIcon(animation,(const Vec2 *)&animation->x,item,-1,8,6,1.0f);
            if (item != -1)
                textQueueString((s16)(lbl_8034B98C + task->animation->x),
                    (s16)(lbl_8034B93C + task->animation->y),itemGetName(item));
            textQueueString((s16)(lbl_8034B95C + task->animation->x),
                (s16)(lbl_8034B93C + task->animation->y),lbl_8034B984);
            textQueueDecimalNumber((s16)(20.0f + (lbl_8034B95C + task->animation->x)),
                (s16)(lbl_8034B93C + task->animation->y),(u32)inventoryGetItemCount(item),0xC002);
            break;
        }
        textPopColor(1);
        textSetPriority(saved);
        break;
    case 255:
        fn_801C3A8C(task);
        task->flags |= 0x40;
        break;
    }
}

/* NON_MATCHING: wshopDrawItemComparison - Restored separate comparison switches, local delta arrays and rendering calls; stack allocation and layout relocations still differ. */
void wshopDrawItemComparison(Task *task)
{
    Animation *animation = task->animation;
    wshopItemDescriptor stats;
    ActorPanel *panel;
    f32 saved = textGetPriority();
    s16 baseX,baseY,deltaX,deltaY,value,statIndex;
    s16 deltas[7],alternateDeltas[7];
    f32 drawX,drawY;
    s32 unavailable;
    u32 i,row;
    s32 compatible;
    s8 mapState;
    textPushColor();
    textSetColor(0xFF201008);
    menuDrawLayout(&lbl_803082D0.textureBank,lbl_802B6A18.comparisonFrames[animation->unk52].entries,
        lbl_802B6A18.comparisonFrames[animation->unk52].count,&animation->unk24,animation->priority,1.0f,1.0f);
    drawLayoutEntry(&lbl_803082D0.textureBank,lbl_802B6A18.comparisonIcons,1,&animation->unk2C,
        animation->unk52,animation->priority,animation->unk34,1.0f);
    textSetPriority(-27.5f + animation->priority);
    textQueueString((s16)(44.0f + animation->unk24),(s16)(lbl_8034B9D0 + animation->unk28),
        itemGetDisplayName((s16)animation->unk56));
    textQueueString((s16)(lbl_8034B938 + animation->unk24),
        (s16)(31.0f + animation->unk28),lbl_802EC04C[6]);
    textQueueDecimalNumber((s16)(lbl_8034B9CC + animation->unk24),
        (s16)(31.0f + animation->unk28),(u32)inventoryGetItemCount((s16)animation->unk56),0xC002);
    switch (animation->unk52) {
    case 0:
        itemDrawIcon(animation,(const Vec2 *)&animation->unk24,(s16)animation->unk56,-1,18,4,animation->unk34);
        wshopFillMemberItemDescriptor(&stats,(s16)animation->unk56);
        textSetColor(0xFF201008);
        drawX = animation->unk24;
        drawY = 31.0f + animation->unk28;
        menuDrawSignedNumber(stats.unk6,0xC004,drawX + lbl_802B6A18.overviewPositions[0].x,drawY + lbl_802B6A18.overviewPositions[0].y);
        menuDrawSignedNumber(stats.unk8,0xC004,drawX + lbl_802B6A18.overviewPositions[1].x,drawY + lbl_802B6A18.overviewPositions[1].y);
        menuDrawSignedNumber(stats.unkA,0xC004,drawX + lbl_802B6A18.overviewPositions[2].x,drawY + lbl_802B6A18.overviewPositions[2].y);
        menuDrawSignedNumber(stats.unkC,0xC004,drawX + lbl_802B6A18.overviewPositions[3].x,drawY + lbl_802B6A18.overviewPositions[3].y);
        menuDrawSignedNumber(stats.unkE,0xC004,drawX + lbl_802B6A18.overviewPositions[4].x,drawY + lbl_802B6A18.overviewPositions[4].y);
        menuDrawSignedNumber(stats.unk10,0xC004,drawX + lbl_802B6A18.overviewPositions[5].x,drawY + lbl_802B6A18.overviewPositions[5].y);
        menuDrawSignedNumber(stats.unk12,0xC004,drawX + lbl_802B6A18.overviewPositions[6].x,drawY + lbl_802B6A18.overviewPositions[6].y);
        if (animation->unk56 != task->control->unk8) {
            task->control->unk8 = animation->unk56;
            for (i = 0; i < ROSTER->memberCount; ++i) WshopEquipMakeParameta((s16)animation->unk56,(u16)i);
        }
        for (i = 0,row = 0; i < ROSTER->memberCount; ++i,row += 25) {
            switch (task->control->unk10) {
            case 0:
                compatible = itemGetEquipAvailability(ROSTER->actors[i].characterId,(s16)animation->unk56);
                if (compatible) {
                    textSetColor(0xFF201008);
                    textQueueString((s16)(lbl_8034B9D4 + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),ROSTER->actors[i].nameText);
                    panel = &lbl_803471B8->comparisons->actors[i];
                    if (panel->before.itemId == -1) {
                        deltas[0] = panel->after.values[0] - panel->before.values[0];
                        baseY = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row);
                        deltas[1] = panel->after.values[1] - panel->before.values[1];
                        baseX = (s16)animation->unk24;
                        deltas[2] = panel->after.values[2] - panel->before.values[2];
                        deltas[3] = panel->after.values[3] - panel->before.values[3];
                        deltas[4] = panel->after.values[4] - panel->before.values[4];
                        deltas[5] = panel->after.values[5] - panel->before.values[5];
                        deltas[6] = panel->after.values[6] - panel->before.values[6];
                        textPushColor();
                        for (statIndex = 0; statIndex < 7; ++statIndex) {
                            value = deltas[statIndex];
                            deltaY = (s16)((f32)baseY + lbl_802B6A18.overviewPositions[statIndex].y);
                            deltaX = (s16)((f32)baseX + lbl_802B6A18.overviewPositions[statIndex].x);
                            if (value != 0) {
                                if (value < 0) {
                                    textSetColor(0xFFA00000);
                                    textQueueString(deltaX,deltaY,lbl_8034B914);
                                    textQueueDecimalNumber(deltaX,deltaY,(u16)-value,0xC004);
                                } else {
                                    textSetColor(0xFF00A000);
                                    textQueueString(deltaX,deltaY,lbl_8034B918);
                                    textQueueDecimalNumber(deltaX,deltaY,(u32)value,0xC004);
                                }
                            }
                        }
                        textPopColor(1);
                    } else if (wshopSlotHasEquippedItem((s16)animation->unk56,(u8)i)) {
                        textQueueString((s16)(288.0f + animation->unk24),
                            (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[2]);
                    } else {
                        alternateDeltas[0] = panel->after.values[0] - panel->before.values[0];
                        baseY = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row);
                        alternateDeltas[1] = panel->after.values[1] - panel->before.values[1];
                        baseX = (s16)animation->unk24;
                        alternateDeltas[2] = panel->after.values[2] - panel->before.values[2];
                        alternateDeltas[3] = panel->after.values[3] - panel->before.values[3];
                        alternateDeltas[4] = panel->after.values[4] - panel->before.values[4];
                        alternateDeltas[5] = panel->after.values[5] - panel->before.values[5];
                        alternateDeltas[6] = panel->after.values[6] - panel->before.values[6];
                        textPushColor();
                        for (statIndex = 0; statIndex < 7; ++statIndex) {
                            value = alternateDeltas[statIndex];
                            deltaY = (s16)((f32)baseY + lbl_802B6A18.overviewPositions[statIndex].y);
                            deltaX = (s16)((f32)baseX + lbl_802B6A18.overviewPositions[statIndex].x);
                            if (value != 0) {
                                if (value < 0) {
                                    textSetColor(0xFFA00000);
                                    textQueueString(deltaX,deltaY,lbl_8034B914);
                                    textQueueDecimalNumber(deltaX,deltaY,(u16)-value,0xC004);
                                } else {
                                    textSetColor(0xFF00A000);
                                    textQueueString(deltaX,deltaY,lbl_8034B918);
                                    textQueueDecimalNumber(deltaX,deltaY,(u32)value,0xC004);
                                }
                            }
                        }
                        textPopColor(1);
                    }
                } else {
                    textSetColor(0x40201008);
                    textQueueString((s16)(lbl_8034B9D4 + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),ROSTER->actors[i].nameText);
                    textQueueString((s16)(288.0f + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[1]);
                }
                break;
            case 1:
                compatible = itemGetEquipAvailability(ROSTER->actors[i].characterId,(s16)animation->unk56);
                if (compatible) {
                    textSetColor(0xFF201008);
                    textQueueString((s16)(lbl_8034B9D4 + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),ROSTER->actors[i].nameText);
                    panel = &lbl_803471B8->comparisons->actors[i];
                    if (panel->before.itemId == -1) {
                        baseX = (s16)animation->unk24;
                        baseY = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row);
                        value = panel->after.values[0];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[0].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[0].y;
                        textSetColor(panel->before.colors[0]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[1];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[1].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[1].y;
                        textSetColor(panel->before.colors[1]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[2];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[2].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[2].y;
                        textSetColor(panel->before.colors[2]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[3];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[3].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[3].y;
                        textSetColor(panel->before.colors[3]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[4];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[4].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[4].y;
                        textSetColor(panel->before.colors[4]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[5];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[5].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[5].y;
                        textSetColor(panel->before.colors[5]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[6];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[6].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[6].y;
                        textSetColor(panel->before.colors[6]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        textSetColor(0xFF201008);
                    } else if (wshopSlotHasEquippedItem((s16)animation->unk56,(u8)i)) {
                        textQueueString((s16)(288.0f + animation->unk24),
                            (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[2]);
                    } else {
                        baseX = (s16)animation->unk24;
                        baseY = (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row);
                        value = panel->after.values[0];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[0].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[0].y;
                        textSetColor(panel->before.colors[0]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[1];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[1].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[1].y;
                        textSetColor(panel->before.colors[1]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[2];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[2].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[2].y;
                        textSetColor(panel->before.colors[2]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[3];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[3].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[3].y;
                        textSetColor(panel->before.colors[3]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[4];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[4].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[4].y;
                        textSetColor(panel->before.colors[4]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[5];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[5].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[5].y;
                        textSetColor(panel->before.colors[5]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        value = panel->after.values[6];
                        drawX = (f32)baseX + lbl_802B6A18.overviewPositions[6].x;
                        drawY = (f32)baseY + lbl_802B6A18.overviewPositions[6].y;
                        textSetColor(panel->before.colors[6]);
                        menuDrawSignedNumber(value,0xC004,drawX,drawY);
                        textSetColor(0xFF201008);
                    }
                } else {
                    textSetColor(0x40201008);
                    textQueueString((s16)(lbl_8034B9D4 + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),ROSTER->actors[i].nameText);
                    textQueueString((s16)(288.0f + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[1]);
                }
                break;
            case 2:
                panel = &lbl_803471B8->comparisons->actors[i];
                compatible = itemGetEquipAvailability(ROSTER->actors[i].characterId,(s16)animation->unk56);
                if (compatible) {
                    textSetColor(0xFF201008);
                    itemDrawIcon(animation,(const Vec2 *)&animation->unk24,panel->before.itemId,-1,18,(s16)(60 + row),animation->unk34);
                    textQueueString((s16)(44.0f + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetDisplayName(panel->before.itemId));
                    if (wshopSlotHasEquippedItem((s16)animation->unk56,(u8)i)) {
                        textQueueString((s16)(44.0f + animation->unk24),
                            (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetDisplayName(panel->before.itemId));
                        textQueueString((s16)(288.0f + animation->unk24),
                            (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[2]);
                    } else {
                        wshopFillMemberItemDescriptor(&stats,panel->before.itemId);
                        textSetColor(0xFF201008);
                        drawX = animation->unk24;
                        drawY = (lbl_8034B9D8 + animation->unk28) + (f32)row;
                        menuDrawSignedNumber(stats.unk6,0xC004,drawX + lbl_802B6A18.overviewPositions[0].x,drawY + lbl_802B6A18.overviewPositions[0].y);
                        menuDrawSignedNumber(stats.unk8,0xC004,drawX + lbl_802B6A18.overviewPositions[1].x,drawY + lbl_802B6A18.overviewPositions[1].y);
                        menuDrawSignedNumber(stats.unkA,0xC004,drawX + lbl_802B6A18.overviewPositions[2].x,drawY + lbl_802B6A18.overviewPositions[2].y);
                        menuDrawSignedNumber(stats.unkC,0xC004,drawX + lbl_802B6A18.overviewPositions[3].x,drawY + lbl_802B6A18.overviewPositions[3].y);
                        menuDrawSignedNumber(stats.unkE,0xC004,drawX + lbl_802B6A18.overviewPositions[4].x,drawY + lbl_802B6A18.overviewPositions[4].y);
                        menuDrawSignedNumber(stats.unk10,0xC004,drawX + lbl_802B6A18.overviewPositions[5].x,drawY + lbl_802B6A18.overviewPositions[5].y);
                        menuDrawSignedNumber(stats.unk12,0xC004,drawX + lbl_802B6A18.overviewPositions[6].x,drawY + lbl_802B6A18.overviewPositions[6].y);
                    }
                } else {
                    textSetColor(0x40201008);
                    textQueueString((s16)(44.0f + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),itemGetDisplayName(panel->before.itemId));
                    itemDrawIcon(animation,(const Vec2 *)&animation->unk24,panel->before.itemId,-1,18,(s16)(60 + row),
                        (f32)(lbl_8034B9E0 * (f64)animation->unk34));
                    textQueueString((s16)(288.0f + animation->unk24),
                        (s16)((lbl_8034B9D8 + animation->unk28) + (f32)row),lbl_802EC04C[1]);
                }
                break;
            }
        }
        break;
    case 2:
        textSetColor(0xFF201008);
        wshopFillShipItemDescriptor(&stats,(s16)animation->unk56);
        baseX = (s16)animation->unk24;
        baseY = (s16)(31.0f + animation->unk28);
        textQueueDecimalNumber(baseX + lbl_802B6A18.shipColumns[0],baseY,(u32)stats.unk6,0xC004);
        textQueueDecimalNumber(baseX + lbl_802B6A18.shipColumns[1],baseY,(u32)stats.unkC,0xC004);
        textQueueDecimalNumber(baseX + lbl_802B6A18.shipColumns[2],baseY,(u32)stats.unk10,0xC004);
        textQueueDecimalNumber(baseX + lbl_802B6A18.shipColumns[3],baseY,(u32)stats.unk12,0xC001);
        itemDrawIcon(animation,(const Vec2 *)&animation->unk24,(s16)animation->unk56,-1,16,4,animation->unk34);
        mapState = (s8)lbl_80310A1C.unk0[6];
        switch (mapState) {
        case 0: case 1: case 2: case 3: case 4: case 12:
            unavailable = 1;
            break;
        default:
            unavailable = gameState.ship.id == -1;
            break;
        }
        if (unavailable) {
            textQueueString((s16)(lbl_8034B9D4 + animation->unk24),
                (s16)(lbl_8034B9D8 + animation->unk28),lbl_802EC04C[10]);
        } else {
            switch (task->control->unk10) {
            case 0:
                wshopDrawShipWeaponSlotDiffs(task);
                break;
            case 1:
                wshopDrawShipWeaponSlotStats(task);
                break;
            }
        }
        break;
    case 1:
        textSetColor(0xFF201008);
        wshopFillShipItemDescriptor(&stats,(s16)animation->unk56);
        baseX = (s16)animation->unk24;
        baseY = (s16)(31.0f + animation->unk28);
        textQueueDecimalNumber(baseX + lbl_802B6A18.accessoryColumns[0],baseY,(u32)stats.unk8,0xC004);
        textQueueDecimalNumber(baseX + lbl_802B6A18.accessoryColumns[1],baseY,(u32)stats.unkA,0xC004);
        textQueueDecimalNumber(baseX + lbl_802B6A18.accessoryColumns[2],baseY,(u32)stats.unkE,0xC004);
        textQueueDecimalNumber(baseX + lbl_802B6A18.accessoryColumns[3],baseY,(u32)stats.unk14,0xC004);
        itemDrawIcon(animation,(const Vec2 *)&animation->unk24,(s16)animation->unk56,-1,16,4,animation->unk34);
        mapState = (s8)lbl_80310A1C.unk0[6];
        switch (mapState) {
        case 0: case 1: case 2: case 3: case 4: case 12:
            unavailable = 1;
            break;
        default:
            unavailable = gameState.ship.id == -1;
            break;
        }
        if (unavailable) {
            textQueueString((s16)(lbl_8034B9D4 + animation->unk24),
                (s16)(lbl_8034B9D8 + animation->unk28),lbl_802EC04C[10]);
        } else {
            switch (task->control->unk10) {
            case 0:
                wshopDrawShipAccessorySlotDiffs(task);
                break;
            case 1:
                wshopDrawShipAccessorySlotStats(task);
                break;
            }
        }
        break;
    case 3:
        itemDrawIcon(animation,(const Vec2 *)&animation->unk24,(s16)animation->unk56,-1,16,4,animation->unk34);
        break;
    }
    textPopColor(1);
    textSetPriority(saved);
}
