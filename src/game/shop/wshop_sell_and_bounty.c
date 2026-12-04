#include "game/shop/wshop_sell_and_bounty.h"
#include "game/system/game_state.h"

typedef wshopPanelTask Task;
typedef wshopPanelAnimation Animation;
typedef wshopPanelCursor Cursor;
typedef wshopPanelSelector Selector;
typedef wshopPanelControl Control;
typedef struct Vec2 { f32 x, y; } Vec2;
typedef struct Item { s16 itemId; s8 count; u8 unk3; } Item;
typedef struct Actor {
    const char *nameText; s8 characterId; u8 unk5[5]; s16 equipment[3]; s16 unk10,unk12; u8 unk14[0x10];
} Actor;
typedef struct Gear { s16 itemId; u8 unk2[8]; } Gear;
typedef struct wshopSellWork {
    u8 unk0,unk1,unk2,menuState; s16 quantity; u16 selectedItemOrEntry; u8 unk8[4],compareMode[4],unk10[0x25]; u8 memberCount; u8 unk36[2];
    Actor actors[4]; const char *unkC8; u8 unkCC[0xC]; Gear gear[4]; u8 unk100[0xA]; s16 accessories[3];
    u8 unk110[0xC]; u32 pendingMoney,resultingMoney,moneyTransferStep; u8 unk128[0xD0];
    Task *children[19];
} wshopSellWork;
typedef struct wshopSellCategory { u32 count; Item *items[80]; } wshopSellCategory;
typedef struct wshopSellInventory { wshopSellCategory first[4]; u32 count; Item *items[110]; } wshopSellInventory;
typedef struct Stock { s8 unk0,unk1; s16 unk2; u16 unk4; } Stock;
typedef struct ShopList { u8 unk0[4]; u16 unk4,unk6; Stock slots[]; } ShopList;
typedef struct Descriptor { s16 unk0,unk2,unk4,unk6,unk8,unkA,unkC,unkE,unk10,unk12,unk14,unk16; } Descriptor;
typedef struct ShipValues { s16 unk0,unk2,unk4,values[9]; u32 colors[9]; } ShipValues;
typedef struct ShipPanel { ShipValues before,after; Descriptor oldItem,newItem; } ShipPanel;
typedef struct ActorValues { s16 unk0,unk2,unk4,values[7]; u8 unk14[4]; u32 colors[7]; } ActorValues;
typedef struct ActorPanel { u8 unk0,unk1[3]; Descriptor oldItem,newItem; ActorValues before,after; } ActorPanel;
typedef struct StatsUI { ActorPanel actors[4]; ShipPanel ship[4]; } StatsUI;
typedef struct ShopRoot {
    u8 unk0[0x24]; wshopSellWork *work; StatsUI *comparisons; ShopList *stock; wshopSellInventory *inventory;
} ShopRoot;
typedef struct TextRecord { const char *unk0,*unk4,*unk8; u8 unkC[0x1C]; } TextRecord;
typedef struct DetailRecord { u8 unk0[4]; const char *unk4; u8 unk8[0x60]; } DetailRecord;
typedef struct ShortRecord { const char *unk0; u8 unk4[0xC]; } ShortRecord;
typedef struct FloatPair { f32 unk0,unk4; } FloatPair;
typedef struct LabelRecord { const char *unk0; f32 unk4; } LabelRecord;
typedef struct Sprite { u8 unk0[8]; u32 unk8; } Sprite;
typedef struct MenuSpriteResources { void *unk0,*unk4,*unk8,*unkC,*unk10,*unk14,*unk18,*unk1C,*unk20; } MenuSpriteResources;
typedef struct Labels { const char *unk0[6]; const char *unk18; } Labels;
typedef struct Controller { u32 unk0,unk4,pressedButtons; } Controller;

#ifdef __MWERKS__
typedef char ItemSize[sizeof(Item) == 0x4 ? 1 : -1];
typedef char ActorSize[sizeof(Actor) == 0x24 ? 1 : -1];
typedef char GearSize[sizeof(Gear) == 0xA ? 1 : -1];
typedef char wshopSellWorkSize[sizeof(wshopSellWork) == 0x244 ? 1 : -1];
typedef char wshopSellInventorySize[sizeof(wshopSellInventory) == 0x6CC ? 1 : -1];
typedef char StockSize[sizeof(Stock) == 0x6 ? 1 : -1];
typedef char ShopListSize[sizeof(ShopList) == 0x8 ? 1 : -1];
typedef char DescriptorSize[sizeof(Descriptor) == 0x18 ? 1 : -1];
typedef char ShipValuesSize[sizeof(ShipValues) == 0x3C ? 1 : -1];
typedef char ShipPanelSize[sizeof(ShipPanel) == 0xA8 ? 1 : -1];
typedef char ActorValuesSize[sizeof(ActorValues) == 0x34 ? 1 : -1];
typedef char ActorPanelSize[sizeof(ActorPanel) == 0x9C ? 1 : -1];
typedef char StatsUISize[sizeof(StatsUI) == 0x510 ? 1 : -1];
typedef char TextRecordSize[sizeof(TextRecord) == 0x28 ? 1 : -1];
typedef char DetailRecordSize[sizeof(DetailRecord) == 0x68 ? 1 : -1];
typedef char ShortRecordSize[sizeof(ShortRecord) == 0x10 ? 1 : -1];
#endif

extern ShopRoot *lbl_803471B8;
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
#define ROSTER (lbl_803471B8->work)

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

typedef struct Vec3 { f32 unk0,unk4,unk8; } Vec3;
typedef struct LayoutEntry { u16 unk0,unk2; f32 unk4,unk8,unkC; u16 unk10,unk12; } LayoutEntry;
typedef struct LayoutGroup { const LayoutEntry *unk0; u32 unk4; } LayoutGroup;
typedef struct SelectorLayout { const LayoutEntry *unk0; u16 unk4,unk6; u8 unk8[8]; } SelectorLayout;
typedef struct LayoutPool {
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
} LayoutPool;
#ifdef __MWERKS__
typedef char LayoutEntrySize[sizeof(LayoutEntry) == 0x14 ? 1 : -1];
typedef char LayoutGroupSize[sizeof(LayoutGroup) == 8 ? 1 : -1];
typedef char LayoutPoolSize[sizeof(LayoutPool) == 0x24C4 ? 1 : -1];
#endif
extern LayoutPool lbl_802B6A18;
extern LayoutEntry lbl_802B6A64[],lbl_802B6B0C[],lbl_802B6B5C[],lbl_802B6D8C[],lbl_802B6DD0[];
extern LayoutEntry lbl_802B6DF8[],lbl_802B6E48[],lbl_802B6EE8[],lbl_802B7720[],lbl_802B77AC[];
extern LayoutEntry lbl_802B7BC4[],lbl_802B7C00[],lbl_802B7C14[];
extern LayoutGroup lbl_802B6DA0[],lbl_802B79E4[],lbl_802B7B64[],lbl_802B7B94[];
extern SelectorLayout lbl_802B73A4[];
extern const char lbl_8034B984[];
extern s8 inventoryGetOwnedItemMask(void);
extern void drawNumberDigits(const Vec3 *,u16,u16,u32,f32);
extern s32 wshopBountySelectionState[2];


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





































































































typedef struct Draw { Sprite *unk0; f32 unk4,unk8,unkC; void *unk10; u32 unk14; u16 unk18; } Draw;
typedef struct Vertex { f32 unk0,unk4,unk8; u32 unkC; } Vertex;
typedef struct WeaponInfo { u8 unk0[0x11]; s8 unk11; u8 unk12[0xE]; } WeaponInfo;
typedef struct ShipInfo { u8 unk0[0x12]; s8 unk12; u8 unk13[0x11]; } ShipInfo;
typedef struct Progress { u8 unk0[0x64]; s8 bountyStatuses[8]; } Progress;
typedef struct ProgressFlags {
    u32 unk0,unk4; u8 unk8[0x10]; u32 unk18,unk1C; u8 unk20[0x10]; u32 unk30;
    u8 unk34[0x134]; u32 unk168,unk16C,unk170;
} ProgressFlags;
typedef struct TextPair { const char *unk0,*unk4; } TextPair;
extern Progress lbl_80310A1C;
extern ProgressFlags lbl_80310B3C;
extern const char *lbl_802EBF7C[];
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
extern s32 wshopFillShipItemDescriptor(Descriptor *,s32),wshopFillMemberItemDescriptor(Descriptor *,s32);
extern const char *itemGetDisplayName(s32);
extern u32 wshopGetDiscoveryTransactionAmount(u16,u16);
extern const char *wshopGetDiscoveryInfoText(u16);
















extern void WshopEquipMakeParametaS(s32,s32);
extern const char lbl_8034B914[],lbl_8034B918[];

/* [V] Every caller of 801B4F78 passes ship equipment kinds 5/6 or the
 * -1 empty slot. 801C2CF4 initializes all eight fields read below there. */
static void drawDelta(s16 x,s16 y,s16 value,u16 format)
{
    if (value != 0) {
        if (value < 0) {
            textSetColor(0xFFA00000);
            textQueueString(x,y,lbl_8034B914);
            textQueueDecimalNumber(x,y,(u16)-value,format);
        } else {
            textSetColor(0xFF00A000);
            textQueueString(x,y,lbl_8034B918);
            textQueueDecimalNumber(x,y,(u32)value,format);
        }
    }
}












static void descriptorValues(const Descriptor *stats,f32 x,f32 y,const Vec2 *positions)
{
    s16 values[7];
    s32 i;
    values[0] = stats->unk6; values[1] = stats->unk8; values[2] = stats->unkA;
    values[3] = stats->unkC; values[4] = stats->unkE;
    values[5] = stats->unk10; values[6] = stats->unk12;
    for (i = 0; i < 7; ++i)
        menuDrawSignedNumber(values[i],0xC004,x + positions[i].x,y + positions[i].y);
}



extern void WshopEquipMakeParameta(s32,s32);
extern s32 itemGetEquipAvailability(s32,s32),wshopSlotHasEquippedItem(s16,u8);
static void actorValues(const ActorValues *stats,const u32 *colors,f32 x,f32 y)
{
    s32 i;
    for (i = 0; i < 7; ++i) {
        if (colors != 0) textSetColor(colors[i]);
        menuDrawSignedNumber(stats->values[i],0xC004,
            x + lbl_802B6A18.overviewPositions[i].x,y + lbl_802B6A18.overviewPositions[i].y);
    }
}
static void actorDeltas(const ActorPanel *panel,s16 x,s16 y)
{
    s16 deltas[7];
    s32 i;
    for (i = 0; i < 7; ++i) deltas[i] = panel->after.values[i] - panel->before.values[i];
    if (panel->before.unk0 != -1)
        deltas[5] = panel->before.values[5] - panel->after.values[5];
    textPushColor();
    for (i = 0; i < 7; ++i)
        drawDelta((s16)((f32)x + lbl_802B6A18.overviewPositions[i].x),
                  (s16)((f32)y + lbl_802B6A18.overviewPositions[i].y),deltas[i],0xC004);
    textPopColor(1);
}


typedef struct wshopSellTask {
wshopPanelCallback callback;
Task *unk4,*unk8;
u8 unkC[4]; u32 unk10; s32 unk14;
u8 flags,state,unk1A,unk1B; u32 unk1C; f32 unk20;
wshopSellWork *work; Animation *animation,*secondaryAnimation; wshopSellInventory *inventory;
void *unk34; Selector *selector; void *unk3C;
} wshopSellTask;


void payoutPendingCurrencyStep(Task *task)
{
    wshopSellWork *work = (wshopSellWork *)task->control;
    u32 pending = work->pendingMoney;
    if (work->pendingMoney != 0) {
        if (lbl_80311A60[0]->pressedButtons & 0x100) {
            gameState.money += pending;
            work->pendingMoney = 0;
            if ((s32)((u32)gameState.money) >= 99999999)
                gameState.money = 99999999;
        } else if (work->pendingMoney <= work->moneyTransferStep) {
            gameState.money += work->pendingMoney;
            work->pendingMoney = 0;
            if ((s32)((u32)gameState.money) >= 99999999)
                gameState.money = 99999999;
        } else {
            work->pendingMoney = work->pendingMoney - work->moneyTransferStep;
            gameState.money += ((wshopSellWork *)task->control)->moneyTransferStep;
            if ((s32)((u32)gameState.money) >= 99999999)
                gameState.money = 99999999;
        }
    }
}

/* NON_MATCHING: itemSellAdjustQuantity - pass 1: unsigned availability comparisons and explicit narrowing change register allocation. */
s32 itemSellAdjustQuantity(s32 direction, s16 *quantity, s16 item)
{
    u8 rate = itemGetSellRatePercent(item);
    u32 price;
    s8 owned;
    s32 available;
    s16 previous;
    if (rate == 0) price = 0;
    else price = ((u32)rate * itemGetPrice(item)) / 100U;
    if (price == 0) return -1;
    owned = inventoryGetItemCount(item);
    available = owned - itemCountEquipped(item);
    previous = *quantity;
    switch (direction) {
    case 4:
        if (previous > 1) *quantity = previous - 1;
        break;
    case 8:
        if ((u32)previous < (u32)available) *quantity = previous + 1;
        break;
    case 1:
        if ((u32)(available + 1) < 10U) *quantity = 1;
        else {
            if (previous < 10) *quantity = 1;
            else *quantity = previous - 10;
            if (*quantity == 0) *quantity = 1;
        }
        break;
    case 2:
        if ((u32)(available + 1) < 10U) *quantity = available;
        else {
            *quantity = previous + 10;
            if ((u32)*quantity >= (u32)(available + 1)) *quantity = available;
            if (*quantity == 0) *quantity = 1;
        }
        break;
    }
    if (previous != *quantity) wshopPlaySound(0);
    return (s32)(price * (u16)*quantity);
}

/* NON_MATCHING: itemGetSellPrice - pass 1: unsigned constant-100 division and literal scheduling. */
s32 itemGetSellPrice(u16 item)
{
    u8 rate = itemGetSellRatePercent((s16)item);
    if (rate == 0) return 0;
    return ((u32)rate * itemGetPrice((s16)item)) / 100U;
}

void wshopStepSellCategory(Task *task, u8 direction)
{
    Task *child = ((wshopSellWork *)task->control)->children[8];
    u16 previous = child->cursor->categoryIndex;
    u16 count;
    s32 remaining;
    switch (direction) {
    case 0:
        child->cursor->categoryIndex = 0;
        goto forward_categories;
    case 2:
        if (child->cursor->categoryIndex == 4) child->cursor->categoryIndex = 0;
        else child->cursor->categoryIndex = child->cursor->categoryIndex + 1;
    case 1:
forward_categories:
        for (remaining = 5; remaining != 0; --remaining) {
            switch (((wshopSellWork *)task->control)->children[8]->cursor->categoryIndex) {
            case 0: count = lbl_803471B8->inventory->first[3].count; break;
            case 1: count = lbl_803471B8->inventory->first[0].count; break;
            case 2: count = lbl_803471B8->inventory->first[1].count; break;
            case 3: count = lbl_803471B8->inventory->first[2].count; break;
            case 4: count = lbl_803471B8->inventory->count; break;
            default: count = 0; break;
            }
            if (count != 0) break;
            ++child->cursor->categoryIndex;
            if (child->cursor->categoryIndex == 5) child->cursor->categoryIndex = 0;
        }
        if ((s32)previous != (s32)child->cursor->categoryIndex) {
            child->cursor->pageIndex = 0;
            child->cursor->rowIndex = 0;
            child->selector->pulseAngle = 0;
        }
        return;
    case 3:
        if (previous == 0) child->cursor->categoryIndex = 5;
        --child->cursor->categoryIndex;
        for (remaining = 5; remaining != 0; --remaining) {
            switch (((wshopSellWork *)task->control)->children[8]->cursor->categoryIndex) {
            case 0: count = lbl_803471B8->inventory->first[3].count; break;
            case 1: count = lbl_803471B8->inventory->first[0].count; break;
            case 2: count = lbl_803471B8->inventory->first[1].count; break;
            case 3: count = lbl_803471B8->inventory->first[2].count; break;
            case 4: count = lbl_803471B8->inventory->count; break;
            default: count = 0; break;
            }
            if (count != 0) break;
            if (child->cursor->categoryIndex == 0) child->cursor->categoryIndex = 5;
            --child->cursor->categoryIndex;
        }
        if ((s32)previous != (s32)child->cursor->categoryIndex) {
            child->cursor->pageIndex = 0;
            child->cursor->rowIndex = 0;
            child->selector->pulseAngle = 0;
        }
        break;
    }
}

s16 wshopGetSelectedSellItemId(Task *task)
{
    Cursor *cursor = ((wshopSellWork *)task->control)->children[8]->cursor;
    u16 index = cursor->rowIndex + cursor->pageIndex * 6;
    Item *item;
    s16 result = -1;
    switch (cursor->categoryIndex) {
    case 0:
        item = lbl_803471B8->inventory->first[3].items[index];
        if (item != 0) result = item->itemId;
        break;
    case 1:
        item = lbl_803471B8->inventory->first[0].items[index];
        if (item != 0) result = item->itemId;
        break;
    case 2:
        item = lbl_803471B8->inventory->first[1].items[index];
        if (item != 0) result = item->itemId;
        break;
    case 3:
        item = lbl_803471B8->inventory->first[2].items[index];
        if (item != 0) result = item->itemId;
        break;
    case 4:
        item = lbl_803471B8->inventory->items[index];
        if (item != 0) result = item->itemId;
        break;
    }
    return result;
}

/* NON_MATCHING: wshopHasSellableItems - pass 1: typed category fields and unsigned sum preserve the original word wrap. */
s32 wshopHasSellableItems(void)
{
    wshopSellInventory *inventory = lbl_803471B8->inventory;
    return (inventory->first[3].count + inventory->first[0].count +
            inventory->first[1].count + inventory->first[2].count +
            inventory->count) != 0;
}

/* NON_MATCHING: wshopGetSellCategoryCount - pass 1: category switch uses typed arrays. */
u16 wshopGetSellCategoryCount(u16 category)
{
    switch (category) {
    case 0: return lbl_803471B8->inventory->first[3].count;
    case 1: return lbl_803471B8->inventory->first[0].count;
    case 2: return lbl_803471B8->inventory->first[1].count;
    case 3: return lbl_803471B8->inventory->first[2].count;
    case 4: return lbl_803471B8->inventory->count;
    default: return 0;
    }
}

/* NON_MATCHING: wshopCollectSellableMiscItems - pass 1: structured clear/filter loops replace the original eight-store unrolling. */
s32 wshopCollectSellableMiscItems(Item **output)
{
    u32 i, price;
    s32 count = 0;
    u8 rate;
    Item *item;
    for (i = 0; i < 110; ++i) output[i] = 0;
    for (i = 0; i < 40; ++i) {
        item = (Item *)(&gameState.inventory.groups.shipWeapons[i]);
        if (item->itemId != -1) {
            rate = itemGetSellRatePercent(item->itemId);
            if (rate == 0) price = 0;
            else price = ((u32)rate * itemGetPrice(item->itemId)) / 100U;
            if (price != 0 && item->count - itemCountEquipped(item->itemId) > 0)
                output[count++] = item;
        }
    }
    for (i = 0; i < 40; ++i) {
        item = (Item *)(&gameState.inventory.groups.shipAccessories[i]);
        if (item->itemId != -1) {
            rate = itemGetSellRatePercent(item->itemId);
            if (rate == 0) price = 0;
            else price = ((u32)rate * itemGetPrice(item->itemId)) / 100U;
            if (price != 0 && item->count - itemCountEquipped(item->itemId) > 0)
                output[count++] = item;
        }
    }
    for (i = 0; i < 30; ++i) {
        item = (Item *)(&gameState.inventory.groups.shipItems[i]);
        if (item->itemId != -1) {
            rate = itemGetSellRatePercent(item->itemId);
            if (rate == 0) price = 0;
            else price = ((u32)rate * itemGetPrice(item->itemId)) / 100U;
            if (price != 0) output[count++] = item;
        }
    }
    return count;
}

/* NON_MATCHING: wshopCollectSellableEquipment - pass 1: structured clear/filter loops and typed item traversal. */
s32 wshopCollectSellableEquipment(Item *input, Item **output, u32 capacity)
{
    u32 i, price;
    s32 count = 0;
    u8 rate;
    for (i = 0; i < capacity; ++i) output[i] = 0;
    for (i = 0; i < capacity; ++i, ++input) {
        if (input->itemId != -1 && input->count - itemCountEquipped(input->itemId) > 0) {
            rate = itemGetSellRatePercent(input->itemId);
            if (rate == 0) price = 0;
            else price = ((u32)rate * itemGetPrice(input->itemId)) / 100U;
            if (price != 0) output[count++] = input;
        }
    }
    return count;
}

/* NON_MATCHING: itemCountEquipped - Separate category loops are restored; register allocation and field-load scheduling differ. */
u16 itemCountEquipped(s16 item)
{
    s16 category = itemGetCategory(item);
    u32 count;
    u32 i;
    switch (category) {
    case 0:
        count = 0;
        for (i = 0; i < ROSTER->memberCount; ++i)
            if (ROSTER->actors[i].equipment[0] == item) ++count;
        break;
    case 1:
        count = 0;
        for (i = 0; i < ROSTER->memberCount; ++i)
            if (ROSTER->actors[i].equipment[1] == item) ++count;
        break;
    case 2:
        count = 0;
        for (i = 0; i < ROSTER->memberCount; ++i)
            if (ROSTER->actors[i].equipment[2] == item) ++count;
        break;
    case 5:
        count = 0;
        if (ROSTER->gear[0].itemId == item) count = 1;
        if (ROSTER->gear[1].itemId == item) ++count;
        if (ROSTER->gear[2].itemId == item) ++count;
        if (ROSTER->gear[3].itemId == item) ++count;
        break;
    case 6:
        count = 0;
        if (ROSTER->accessories[0] == item) count = 1;
        if (ROSTER->accessories[1] == item) ++count;
        if (ROSTER->accessories[2] == item) ++count;
        break;
    default:
        count = 0;
        break;
    }
    return count;
}

/* NON_MATCHING: wshopDrawBountyListEntries - pass 1: normal C switch and typed progress flags replace private jump-table dispatch. */
void wshopDrawBountyListEntries(Task *task)
{
    char text[32];
    s32 i,y,available;
    for (i = 0,y = 0; i < 8; ++i,y += 24) {
        available = 0;
        switch (i) {
        case 0:
            strcpy(text,lbl_802EBF7C[i]);
            available = 1;
            break;
        case 1:
            if (lbl_80310B3C.unk4 & 0x10000000) {
                strcpy(text,lbl_802EBF7C[i]); available = 1;
            }
            break;
        case 2:
            if (lbl_80310B3C.unk18 & 0x100) {
                strcpy(text,lbl_802EBF7C[i]); available = 1;
            }
            break;
        case 3:
            if (lbl_80310B3C.unk1C & 0x04000000) {
                strcpy(text,lbl_802EBF7C[i]); available = 1;
            }
            break;
        case 4:
            if (lbl_80310B3C.unk168 & 0x40000000) {
                strcpy(text,lbl_802EBF7C[i]); available = 1;
            }
            break;
        case 5:
            if ((lbl_80310B3C.unk30 & 0x10000) || lbl_80310A1C.bountyStatuses[5] > 0) {
                available = 1;
                if (lbl_80310A1C.bountyStatuses[5] > 1) strcpy(text,lbl_802B8F70);
                else strcpy(text,lbl_802EBF7C[i]);
            }
            break;
        case 6:
            if (lbl_80310B3C.unk170 & 0x80) {
                strcpy(text,lbl_802EBF7C[i]); available = 1;
            }
            break;
        case 7:
            if (lbl_80310B3C.unk30 & 0x01000000) {
                strcpy(text,lbl_802EBF7C[i]); available = 1;
            }
            break;
        }
        if (!available) {
            textSetColor(0x40201008);
            textQueueString((s16)(16.0f + task->animation->x),
                        (s16)((12.0f + task->animation->y) + (f32)y),lbl_802B8F94);
            textSetColor(0xFF201008);
        } else {
            textQueueString((s16)(16.0f + task->animation->x),
                        (s16)((12.0f + task->animation->y) + (f32)y),text);
        }
        if (lbl_80310A1C.bountyStatuses[i] == 0 && available == 1)
            lbl_80310A1C.bountyStatuses[i] = 1;
    }
}

/* NON_MATCHING: shopSellMenuUpdate - Pass 2: instruction scheduling, cursor/child registers and call argument extensions differ; conversion pool ownership remains unresolved. */
void shopSellMenuUpdate(wshopSellTask *task) {
    wshopSellInventory *inventoryAtConfirm;
    wshopSellInventory *inventoryAtPreviousTab;
    wshopSellInventory *inventoryAtNextTab;
    wshopSellWork *workAtNextRow;
    wshopSellWork *workAtPayout;
    wshopSellWork *workAtRemoval;
    wshopSellWork *workAtInitialPreviewLimit;
    wshopSellWork *workAtQuantityPreviewLimit;
    wshopSellWork *work;
    wshopSellWork *workAtInitialPreview;
    wshopSellWork *workAtQuantityPreview;
    Cursor *cursorAtTabEntry;
    Cursor *cursorAtPreviousPage;
    Cursor *cursorAfterSale;
    Cursor *cursorAtPreviousRow;
    Cursor *cursorBeforePageAdvance;
    Cursor *cursorAtBrowse;
    Cursor *cursorAtRowCount;
    Cursor *cursorAtNextRow;
    Cursor *cursorAfterPageAdvance;
    Task *tabPanel;
    Task *itemPanel;
    Task *panelAfterOpening;
    Task *panelAfterQuantityCancel;
    u16 categoryAtFirstRow;
    u16 categoryAtConfirm;
    u16 categoryAfterOpening;
    u16 categoryAtNextRow;
    u16 categoryAtPreviousPage;
    u16 categoryAtNextPage;
    u16 categoryAfterPageAdvance;
    u16 categoryAfterQuantityCancel;
    u16 categoryBeforePreviousTab;
    u16 categoryBeforeNextTab;
    u16 previousPage;
    u16 previousRow;
    u16 rowBeforeDecrement;
    u16 rowAfterSale;
    u16 pageAfterSale;
    u16 rowBeforeIncrement;
    u16 pageBeforeDecrement;
    u16 categoryAtLastRow;
    u16 countAtLastRow;
    u16 countAfterPageAdvance;
    u16 countAfterQuantityCancel;
    u16 countForLastRow;
    u16 countAtFirstRow;
    u16 countAtConfirm;
    u16 countAfterOpening;
    u16 countAtNextRow;
    u16 rowsOnPage;
    u16 countAtPreviousPage;
    u16 countAtNextPage;
    u16 rowsAtTabEntry;
    u32 total;
    u32 shipCount;
    u32 weaponCount;
    u32 armorCount;
    u32 accessoryCount;
    u32 miscCount;
    u8 menuState;
    f32 transition;

    work = task->work;
    menuState = work->menuState;
    switch (menuState) {                              
    case 0:                                         
        transition = lbl_8034BAC8;
        work->children[3]->control->hidden = 1;
        task->work->children[5]->control->hidden = 1;
        task->work->children[7] = wshopCreateHelpPanel((Task *) task, transition);
        task->work->children[8] = wshopCreateSellInventoryPanel((Task *) task);
        task->work->children[9] = wshopCreateItemDetailsPanel((Task *) task);
        task->work->menuState = 1;
        task->work->children[2] = wshopCreateTransactionTotalsPanel((Task *) task, 1U);
        task->work->children[2]->control->hidden = 1;
        wshopResetButtonRepeat();
        wshopLoadPartyAndShipStatus();
        task->inventory->first[3].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.items), task->inventory->first[3].items, 0x50U);
        task->inventory->first[0].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.weapons), task->inventory->first[0].items, 0x50U);
        task->inventory->first[1].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.armor), task->inventory->first[1].items, 0x50U);
        task->inventory->first[2].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.accessories), task->inventory->first[2].items, 0x50U);
        task->inventory->count = wshopCollectSellableMiscItems(task->inventory->items);
        return;
    case 1:                                         
        menuAnimSetMoveTarget(work->children[7]->animation, 6U, 4, lbl_8034BACC, lbl_8034BAD0);
        animSetStateAndDelay(task->work->children[7]->animation, 0xFU, 0U);
        menuAnimSetMoveTargetX(task->work->children[8]->animation, 6U, 4, lbl_8034BAD4);
        animSetStateAndDelay(task->work->children[8]->animation, 0xFU, 0U);
        task->work->menuState = 2;
        wshopStepSellCategory((Task *) task, 0U);
        return;
    case 2:                                         
        if ((wshopAnyChildAnimationActive((Task *) task) == 0) || (inputGetButtonPressWithRepeat(0, 2) != 0)) {
            finishAllChildAnimations((Task *) task);
            task->work->menuState = 3;
            task->work->children[8]->selector->state = 1;
            return;
        }
        break;
    case 3:                                         
        tabPanel = work->children[8];
        if (inputGetButtonPressWithRepeat(0, 1) != 0) {
            task->work->menuState = 0xF;
            task->work->children[8]->selector->state = 0;
            return;
        }
        if (inputGetButtonPressWithRepeat(0, 6) != 0) {
            inventoryAtPreviousTab = lbl_803471B8->inventory;
            total = inventoryAtPreviousTab->first[3].count;
            total += inventoryAtPreviousTab->first[0].count;
            total += inventoryAtPreviousTab->first[1].count;
            total += inventoryAtPreviousTab->first[2].count;
            total += inventoryAtPreviousTab->count;
            if (total != 0) {
                categoryBeforePreviousTab = tabPanel->cursor->categoryIndex;
                wshopStepSellCategory((Task *) task, 3U);
                if (categoryBeforePreviousTab != (u16) tabPanel->cursor->categoryIndex) {
                    wshopPlaySound(4);
                    return;
                }
            }
        } else if (inputGetButtonPressWithRepeat(0, 7) != 0) {
            inventoryAtNextTab = lbl_803471B8->inventory;
            total = inventoryAtNextTab->first[3].count;
            total += inventoryAtNextTab->first[0].count;
            total += inventoryAtNextTab->first[1].count;
            total += inventoryAtNextTab->first[2].count;
            total += inventoryAtNextTab->count;
            if (total != 0) {
                categoryBeforeNextTab = tabPanel->cursor->categoryIndex;
                wshopStepSellCategory((Task *) task, 2U);
                if (categoryBeforeNextTab != (u16) tabPanel->cursor->categoryIndex) {
                    wshopPlaySound(4);
                    return;
                }
            }
        } else if (inputGetButtonPressWithRepeat(0, 4) != 0) {
            cursorAtTabEntry = task->work->children[8]->cursor;
            categoryAtLastRow = cursorAtTabEntry->categoryIndex;
            switch ((s32) categoryAtLastRow) {              
            case 0:                                 
                countAtLastRow = (u16) lbl_803471B8->inventory->first[3].count;
                break;
            case 1:                                 
                countAtLastRow = (u16) lbl_803471B8->inventory->first[0].count;
                break;
            case 2:                                 
                countAtLastRow = (u16) lbl_803471B8->inventory->first[1].count;
                break;
            case 3:                                 
                countAtLastRow = (u16) lbl_803471B8->inventory->first[2].count;
                break;
            case 4:                                 
                countAtLastRow = (u16) lbl_803471B8->inventory->count;
                break;
            default:                                
                countAtLastRow = 0;
                break;
            }
            if (countAtLastRow != 0) {
                switch ((s32) categoryAtLastRow) {          
                case 0:                             
                    countForLastRow = (u16) lbl_803471B8->inventory->first[3].count;
                    break;
                case 1:                             
                    countForLastRow = (u16) lbl_803471B8->inventory->first[0].count;
                    break;
                case 2:                             
                    countForLastRow = (u16) lbl_803471B8->inventory->first[1].count;
                    break;
                case 3:                             
                    countForLastRow = (u16) lbl_803471B8->inventory->first[2].count;
                    break;
                case 4:                             
                    countForLastRow = (u16) lbl_803471B8->inventory->count;
                    break;
                default:                            
                    countForLastRow = 0;
                    break;
                }
                if ((s32) countForLastRow >= (s32) ((cursorAtTabEntry->pageIndex + 1) * 6)) {
                    rowsAtTabEntry = 6;
                } else {
                    rowsAtTabEntry = countForLastRow % 6;
                }
                tabPanel->cursor->rowIndex = rowsAtTabEntry - 1;
                goto openItemDetails;
            }
        } else if (inputGetButtonPressWithRepeat(0, 5) != 0) {
            categoryAtFirstRow = task->work->children[8]->cursor->categoryIndex;
            switch ((s32) categoryAtFirstRow) {              
            case 0:                                 
                countAtFirstRow = (u16) lbl_803471B8->inventory->first[3].count;
                break;
            case 1:                                 
                countAtFirstRow = (u16) lbl_803471B8->inventory->first[0].count;
                break;
            case 2:                                 
                countAtFirstRow = (u16) lbl_803471B8->inventory->first[1].count;
                break;
            case 3:                                 
                countAtFirstRow = (u16) lbl_803471B8->inventory->first[2].count;
                break;
            case 4:                                 
                countAtFirstRow = (u16) lbl_803471B8->inventory->count;
                break;
            default:                                
                countAtFirstRow = 0;
                break;
            }
            if (countAtFirstRow != 0) {
                tabPanel->cursor->rowIndex = 0;
                goto openItemDetails;
            }
        } else if ((*lbl_80311A60)->pressedButtons & 0x100) {
            inventoryAtConfirm = lbl_803471B8->inventory;
            shipCount = inventoryAtConfirm->first[3].count;
            weaponCount = inventoryAtConfirm->first[0].count;
            armorCount = inventoryAtConfirm->first[1].count;
            accessoryCount = inventoryAtConfirm->first[2].count;
            miscCount = inventoryAtConfirm->count;
            total = shipCount + weaponCount;
            total += armorCount;
            total += accessoryCount;
            total += miscCount;
            if (total == 0) {
                task->work->menuState = 0xF;
                task->work->children[8]->selector->state = 0;
                return;
            }
            categoryAtConfirm = task->work->children[8]->cursor->categoryIndex;
            switch ((s32) categoryAtConfirm) {              
            case 0:                                 
                countAtConfirm = (u16) shipCount;
                break;
            case 1:                                 
                countAtConfirm = (u16) weaponCount;
                break;
            case 2:                                 
                countAtConfirm = (u16) armorCount;
                break;
            case 3:                                 
                countAtConfirm = (u16) accessoryCount;
                break;
            case 4:                                 
                countAtConfirm = (u16) miscCount;
                break;
            default:                                
                countAtConfirm = 0;
                break;
            }
            if (countAtConfirm != 0) {
                wshopReplaceSound(2);
openItemDetails:
                task->work->menuState = 4;
                task->work->children[9]->animation->unk52 = (u8) wshopGetItemPanelKind(wshopGetSelectedSellItemId((Task *) task));
                return;
            }
            wshopReplaceSound(3);
            return;
        }
        break;
    case 4:                                         
        menuAnimSetMoveTargetX(work->children[9]->animation, 3U, 4, lbl_8034BAD8);
        animSetStateAndDelay(task->work->children[9]->animation, 0xFU, 0U);
        task->work->menuState = 5;
        wshopUpdateListCursorPosition(task->work->children[8]);
        return;
    case 5:                                         
        if ((wshopAnyChildAnimationActive((Task *) task) == 0) || ((*lbl_80311A60)->pressedButtons & 0x100)) {
            finishAllChildAnimations((Task *) task);
            task->work->menuState = 6;
            task->work->children[8]->state = 1;
            panelAfterOpening = task->work->children[8];
            categoryAfterOpening = panelAfterOpening->cursor->categoryIndex;
            switch ((s32) categoryAfterOpening) {              
            case 0:                                 
                countAfterOpening = (u16) lbl_803471B8->inventory->first[3].count;
                break;
            case 1:                                 
                countAfterOpening = (u16) lbl_803471B8->inventory->first[0].count;
                break;
            case 2:                                 
                countAfterOpening = (u16) lbl_803471B8->inventory->first[1].count;
                break;
            case 3:                                 
                countAfterOpening = (u16) lbl_803471B8->inventory->first[2].count;
                break;
            case 4:                                 
                countAfterOpening = (u16) lbl_803471B8->inventory->count;
                break;
            default:                                
                countAfterOpening = 0;
                break;
            }
            panelAfterOpening->selector->state = (u16) ((u32) (1 - (u16) ((countAfterOpening / 6) + ((countAfterOpening % 6) != 0))) >> 0x1FU);
            task->work->children[8]->cursor->imageIndex = 2;
            return;
        }
        break;
    case 6:                                         
        itemPanel = work->children[8];
        cursorAtBrowse = itemPanel->cursor;
        previousRow = cursorAtBrowse->rowIndex;
        previousPage = cursorAtBrowse->pageIndex;
        if (inputGetButtonPressWithRepeat(0, 1) != 0) {
            menuAnimSetMoveTargetX(task->work->children[9]->animation, 3U, 5, lbl_8034BADC);
            animSetStateAndDelay(task->work->children[9]->animation, 0xFU, 0U);
            wshopSetHelpText(0);
            task->work->menuState = 7;
            return;
        }
        if (inputGetButtonPressWithRepeat(0, 4) != 0) {
            cursorAtPreviousRow = itemPanel->cursor;
            rowBeforeDecrement = cursorAtPreviousRow->rowIndex;
            if (rowBeforeDecrement == 0) {
                menuAnimSetMoveTargetX(task->work->children[9]->animation, 3U, 5, lbl_8034BADC);
                animSetStateAndDelay(task->work->children[9]->animation, 0xFU, 0U);
                wshopSetHelpText(0);
                task->work->menuState = 7;
                return;
            }
            cursorAtPreviousRow->rowIndex = rowBeforeDecrement - 1;
            goto updateRowSelection;
        }
        if (inputGetButtonPressWithRepeat(0, 5) != 0) {
            workAtNextRow = task->work;
            cursorAtRowCount = workAtNextRow->children[8]->cursor;
            categoryAtNextRow = cursorAtRowCount->categoryIndex;
            switch ((s32) categoryAtNextRow) {              
            case 0:                                 
                countAtNextRow = (u16) lbl_803471B8->inventory->first[3].count;
                break;
            case 1:                                 
                countAtNextRow = (u16) lbl_803471B8->inventory->first[0].count;
                break;
            case 2:                                 
                countAtNextRow = (u16) lbl_803471B8->inventory->first[1].count;
                break;
            case 3:                                 
                countAtNextRow = (u16) lbl_803471B8->inventory->first[2].count;
                break;
            case 4:                                 
                countAtNextRow = (u16) lbl_803471B8->inventory->count;
                break;
            default:                                
                countAtNextRow = 0;
                break;
            }
            if ((s32) countAtNextRow >= (s32) ((cursorAtRowCount->pageIndex + 1) * 6)) {
                rowsOnPage = 6;
            } else {
                rowsOnPage = countAtNextRow % 6;
            }
            cursorAtNextRow = itemPanel->cursor;
            rowBeforeIncrement = cursorAtNextRow->rowIndex;
            if ((s32) rowBeforeIncrement == (s32) (rowsOnPage - 1)) {
                menuAnimSetMoveTargetX(workAtNextRow->children[9]->animation, 3U, 5, lbl_8034BADC);
                animSetStateAndDelay(task->work->children[9]->animation, 0xFU, 0U);
                wshopSetHelpText(0);
                task->work->menuState = 7;
                return;
            }
            cursorAtNextRow->rowIndex = rowBeforeIncrement + 1;
updateRowSelection:
            itemPanel->cursor->pulseAngle = 0;
            if ((u16) itemPanel->cursor->rowIndex != previousRow) {
                wshopPlaySound(4);
            }
            goto refreshSelectedItem;
        }
        if (inputGetButtonPressWithRepeat(0, 6) != 0) {
            cursorAtPreviousPage = itemPanel->cursor;
            pageBeforeDecrement = cursorAtPreviousPage->pageIndex;
            if (pageBeforeDecrement == 0) {
                categoryAtPreviousPage = task->work->children[8]->cursor->categoryIndex;
                switch ((s32) categoryAtPreviousPage) {          
                case 0:                             
                    countAtPreviousPage = (u16) lbl_803471B8->inventory->first[3].count;
                    break;
                case 1:                             
                    countAtPreviousPage = (u16) lbl_803471B8->inventory->first[0].count;
                    break;
                case 2:                             
                    countAtPreviousPage = (u16) lbl_803471B8->inventory->first[1].count;
                    break;
                case 3:                             
                    countAtPreviousPage = (u16) lbl_803471B8->inventory->first[2].count;
                    break;
                case 4:                             
                    countAtPreviousPage = (u16) lbl_803471B8->inventory->count;
                    break;
                default:                            
                    countAtPreviousPage = 0;
                    break;
                }
                cursorAtPreviousPage->pageIndex = (u16) ((countAtPreviousPage / 6) + ((countAtPreviousPage % 6) != 0)) - 1;
            } else {
                cursorAtPreviousPage->pageIndex = pageBeforeDecrement - 1;
            }
            if (previousPage != (u16) itemPanel->cursor->pageIndex) {
                wshopPlaySound(4);
                itemPanel->cursor->pulseAngle = 0;
                itemPanel->cursor->rowIndex = 0;
                itemPanel->selector->pulseAngle = 0;
            }
            goto refreshSelectedItem;
        }
        if (inputGetButtonPressWithRepeat(0, 7) != 0) {
            categoryAtNextPage = task->work->children[8]->cursor->categoryIndex;
            switch ((s32) categoryAtNextPage) {              
            case 0:                                 
                countAtNextPage = (u16) lbl_803471B8->inventory->first[3].count;
                break;
            case 1:                                 
                countAtNextPage = (u16) lbl_803471B8->inventory->first[0].count;
                break;
            case 2:                                 
                countAtNextPage = (u16) lbl_803471B8->inventory->first[1].count;
                break;
            case 3:                                 
                countAtNextPage = (u16) lbl_803471B8->inventory->first[2].count;
                break;
            case 4:                                 
                countAtNextPage = (u16) lbl_803471B8->inventory->count;
                break;
            default:                                
                countAtNextPage = 0;
                break;
            }
            if ((u16) ((countAtNextPage / 6) + ((countAtNextPage % 6) != 0)) != 1) {
                cursorBeforePageAdvance = itemPanel->cursor;
                cursorBeforePageAdvance->pageIndex += 1;
                categoryAfterPageAdvance = task->work->children[8]->cursor->categoryIndex;
                switch ((s32) categoryAfterPageAdvance) {          
                case 0:                             
                    countAfterPageAdvance = (u16) lbl_803471B8->inventory->first[3].count;
                    break;
                case 1:                             
                    countAfterPageAdvance = (u16) lbl_803471B8->inventory->first[0].count;
                    break;
                case 2:                             
                    countAfterPageAdvance = (u16) lbl_803471B8->inventory->first[1].count;
                    break;
                case 3:                             
                    countAfterPageAdvance = (u16) lbl_803471B8->inventory->first[2].count;
                    break;
                case 4:                             
                    countAfterPageAdvance = (u16) lbl_803471B8->inventory->count;
                    break;
                default:                            
                    countAfterPageAdvance = 0;
                    break;
                }
                cursorAfterPageAdvance = itemPanel->cursor;
                if ((s32) cursorAfterPageAdvance->pageIndex > (s32) ((u16) ((countAfterPageAdvance / 6) + ((countAfterPageAdvance % 6) != 0)) - 1)) {
                    cursorAfterPageAdvance->pageIndex = 0;
                    itemPanel->cursor->rowIndex = 0;
                }
                if (previousPage != (u16) itemPanel->cursor->pageIndex) {
                    wshopPlaySound(4);
                    itemPanel->cursor->pulseAngle = 0;
                    itemPanel->cursor->rowIndex = 0;
                    itemPanel->selector->pulseAngle = 0;
                }
                goto refreshSelectedItem;
            }
        } else {
            if ((*lbl_80311A60)->pressedButtons & 0x100) {
                task->work->quantity = 1;
                if (itemSellAdjustQuantity(0, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task)) != -1) {
                    transition = lbl_8034BAE0;
                    task->work->children[2]->control->hidden = 0;
                    menuAnimSetMoveTargetX(task->work->children[2]->animation, 6U, 4, transition);
                    animSetStateAndDelay(task->work->children[2]->animation, 0xFU, 3U);
                    lbl_803471B8->work->pendingMoney = itemSellAdjustQuantity(0, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task));
                    workAtInitialPreview = lbl_803471B8->work;
                    workAtInitialPreview->resultingMoney = workAtInitialPreview->pendingMoney + ((u32)gameState.money);
                    workAtInitialPreviewLimit = lbl_803471B8->work;
                    if ((u32) workAtInitialPreviewLimit->resultingMoney >= 0x05F5E0FFU) {
                        workAtInitialPreviewLimit->resultingMoney = 0x3B9AC9FF;
                    }
                    task->work->menuState = 8;
                    task->work->children[8]->selector->state = 0;
                    wshopReplaceSound(2);
                } else {
                    wshopReplaceSound(3);
                }
            }
refreshSelectedItem:
            task->work->children[9]->animation->unk52 = (u8) wshopGetItemPanelKind(wshopGetSelectedSellItemId((Task *) task));
            wshopUpdateListCursorPosition(itemPanel);
            if (wshopGetSelectedSellItemId((Task *) task) != -1) {
                wshopSetHelpText(itemGetHelpText(wshopGetSelectedSellItemId((Task *) task)));
                return;
            }
            wshopSetHelpText(0);
            return;
        }
        break;
    case 7:                                         
        if ((menuAnimIsActive(work->children[9]->animation) == 0) || (inputGetButtonPressWithRepeat(0, 1) != 0)) {
            finishAllChildAnimations((Task *) task);
            task->work->menuState = 3;
            task->work->children[8]->selector->state = 1;
            task->work->children[8]->state = 0;
            return;
        }
        break;
    case 8:                                         
        if ((wshopAnyChildAnimationActive((Task *) task) == 0) || ((*lbl_80311A60)->pressedButtons & 0x100)) {
            finishAllChildAnimations((Task *) task);
            task->work->menuState = 9;
            task->work->children[8]->cursor->imageIndex = 3;
            task->work->children[8]->animation->unk56 = 1;
            return;
        }
        break;
    case 9:                                         
        if (inputGetButtonPressWithRepeat(0, 1) != 0) {
            transition = lbl_8034BAE4;
            task->work->children[8]->cursor->imageIndex = 2;
            menuAnimSetMoveTargetX(task->work->children[2]->animation, 6U, 5, transition);
            animSetStateAndDelay(task->work->children[2]->animation, 0xFU, 0U);
            task->work->menuState = 0xA;
            task->work->quantity = 1;
            return;
        }
        if (inputGetButtonPressWithRepeat(0, 4) != 0) {
            itemSellAdjustQuantity(8, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task));
        } else if (inputGetButtonPressWithRepeat(0, 5) != 0) {
            itemSellAdjustQuantity(4, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task));
        } else if (inputGetButtonPressWithRepeat(0, 6) != 0) {
            itemSellAdjustQuantity(1, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task));
        } else if (inputGetButtonPressWithRepeat(0, 7) != 0) {
            itemSellAdjustQuantity(2, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task));
        } else if ((*lbl_80311A60)->pressedButtons & 0x100) {
            transition = lbl_8034BADC;
            task->work->menuState = 0xB;
            task->work->children[8]->cursor->imageIndex = 0xFF;
            menuAnimSetMoveTargetX(task->work->children[9]->animation, 6U, 5, transition);
            animSetStateAndDelay(task->work->children[9]->animation, 0xFU, 0U);
            wshopPlaySound(2);
            wshopReplaceSound(0x19);
            wshopSetMoneyTransferStep((Task *) task);
        }
        task->work->selectedItemOrEntry = wshopGetSelectedSellItemId((Task *) task);
        lbl_803471B8->work->pendingMoney = itemSellAdjustQuantity(0, &task->work->quantity, (s16) wshopGetSelectedSellItemId((Task *) task));
        workAtQuantityPreview = lbl_803471B8->work;
        workAtQuantityPreview->resultingMoney = workAtQuantityPreview->pendingMoney + ((u32)gameState.money);
        workAtQuantityPreviewLimit = lbl_803471B8->work;
        if ((u32) workAtQuantityPreviewLimit->resultingMoney >= 0x05F5E0FFU) {
            workAtQuantityPreviewLimit->resultingMoney = 0x3B9AC9FF;
        }
        wshopDrawTransactionQuantity((Task *) task, 8U, (f32) ((task->work->children[8]->cursor->rowIndex * 0x18) + 0xC));
        return;
    case 10:                                        
        if ((wshopAnyChildAnimationActive((Task *) task) == 0) || (inputGetButtonPressWithRepeat(0, 1) != 0)) {
            finishAllChildAnimations((Task *) task);
            panelAfterQuantityCancel = task->work->children[8];
            categoryAfterQuantityCancel = panelAfterQuantityCancel->cursor->categoryIndex;
            switch ((s32) categoryAfterQuantityCancel) {              
            case 0:                                 
                countAfterQuantityCancel = (u16) lbl_803471B8->inventory->first[3].count;
                break;
            case 1:                                 
                countAfterQuantityCancel = (u16) lbl_803471B8->inventory->first[0].count;
                break;
            case 2:                                 
                countAfterQuantityCancel = (u16) lbl_803471B8->inventory->first[1].count;
                break;
            case 3:                                 
                countAfterQuantityCancel = (u16) lbl_803471B8->inventory->first[2].count;
                break;
            case 4:                                 
                countAfterQuantityCancel = (u16) lbl_803471B8->inventory->count;
                break;
            default:                                
                countAfterQuantityCancel = 0;
                break;
            }
            panelAfterQuantityCancel->selector->state = (u16) ((u32) (1 - (u16) ((countAfterQuantityCancel / 6) + ((countAfterQuantityCancel % 6) != 0))) >> 0x1FU);
            task->work->children[2]->control->hidden = 1;
            task->work->menuState = 6;
            task->work->children[8]->animation->unk56 = 0;
            return;
        }
        break;
    case 11:                                        
        payoutPendingCurrencyStep((Task *) task);
        workAtPayout = task->work;
        if ((u32) workAtPayout->pendingMoney == 0) {
            if (menuAnimIsActive(workAtPayout->children[9]->animation) != 0) {
                finishAllChildAnimations((Task *) task);
            }
            workAtRemoval = task->work;
            itemRemoveFromInventory((s32) (s16) workAtRemoval->selectedItemOrEntry, (s32) (u8) workAtRemoval->quantity);
            task->inventory->first[3].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.items), task->inventory->first[3].items, 0x50U);
            task->inventory->first[0].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.weapons), task->inventory->first[0].items, 0x50U);
            task->inventory->first[1].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.armor), task->inventory->first[1].items, 0x50U);
            task->inventory->first[2].count = wshopCollectSellableEquipment((Item *)(gameState.inventory.groups.accessories), task->inventory->first[2].items, 0x50U);
            task->inventory->count = wshopCollectSellableMiscItems(task->inventory->items);
            if (wshopGetSelectedSellItemId((Task *) task) == -1) {
                cursorAfterSale = task->work->children[8]->cursor;
                rowAfterSale = cursorAfterSale->rowIndex;
                if (rowAfterSale == 0) {
                    pageAfterSale = cursorAfterSale->pageIndex;
                    if (pageAfterSale != 0) {
                        cursorAfterSale->pageIndex = pageAfterSale - 1;
                    }
                } else {
                    cursorAfterSale->rowIndex = rowAfterSale - 1;
                }
            }
            wshopSetHelpText(0);
            wshopStepSellCategory((Task *) task, 1U);
            task->work->menuState = 0xC;
            wshopReplaceSound(0x18);
            task->work->moneyTransferStep = 0;
            return;
        }
        break;
    case 12:                                        
        work->menuState = 0xD;
        return;
    case 13:                                        
        menuAnimSetMoveTargetX(work->children[2]->animation, 6U, 5, lbl_8034BAE4);
        animSetStateAndDelay(task->work->children[2]->animation, 0xFU, 0U);
        menuAnimSetMoveTargetX(task->work->children[9]->animation, 6U, 5, lbl_8034BADC);
        animSetStateAndDelay(task->work->children[9]->animation, 0xFU, 0U);
        task->work->menuState = 0xE;
        task->work->quantity = 1;
        return;
    case 14:                                        
        if (wshopAnyChildAnimationActive((Task *) task) == 0) {
            task->work->children[2]->control->hidden = 1;
            task->work->children[8]->selector->state = 1;
            task->work->children[8]->state = 0;
            task->work->menuState = 3;
            task->work->children[8]->animation->unk56 = 0;
            return;
        }
        break;
    case 15:                                        
        menuAnimSetMoveTarget(work->children[7]->animation, 6U, 5, lbl_8034BAE8, lbl_8034BAEC);
        animSetStateAndDelay(task->work->children[7]->animation, 0xFU, 0U);
        menuAnimSetMoveTargetX(task->work->children[8]->animation, 6U, 5, lbl_8034BADC);
        animSetStateAndDelay(task->work->children[8]->animation, 0xFU, 0U);
        task->work->menuState = 0x10;
        return;
    case 16:                                        
        if ((wshopAnyChildAnimationActive((Task *) task) == 0) || (inputGetButtonPressWithRepeat(0, 1) != 0)) {
            finishAllChildAnimations((Task *) task);
            menuDestroyChildAtIndex((Task *) task, 9U);
            menuDestroyChildAtIndex((Task *) task, 7U);
            menuDestroyChildAtIndex((Task *) task, 8U);
            menuDestroyChildAtIndex((Task *) task, 2U);
            task->work->children[3]->control->hidden = 0;
            task->work->children[5]->control->hidden = 0;
            task->work->menuState = 0x11;
            return;
        }
        break;
    case 17:                                        
        task->state = 5;
        break;
    default:
        break;
    }
}
