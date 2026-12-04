#ifndef GAME_SHOP_WSHOP_BUY_H
#define GAME_SHOP_WSHOP_BUY_H

#include "game/task.h"
#include "game/shop/wshop_utils.h"

/* [V] Widths, strides and accesses checked in the complete unit. The
 * 801B5C4C/801B54D4 factories allocate 0x6C animations and 0x58 states.
 * [I] Historical declarations and unnamed field meanings are unknown. */
typedef struct WshopMenuAnimation {
    f32 priority,x,y; u8 unkC[0x10]; f32 offsetX,offsetY;
    u8 unk24[0x10]; f32 brightness; u8 unk38[0x1E]; s16 unk56; u8 unk58[0x14];
} WshopMenuAnimation;
typedef struct WshopPanelState { u8 hidden,unk1[7]; u32 unk8; u8 unkC[0x4C]; } WshopPanelState;
typedef struct WshopMenuGrid {
    u8 unk0[8]; f32 cursorX,cursorY; u8 unk10[4]; u16 pulseAngle,unk16,pageOrElementIndex,selectedRow;
    u8 unk1C,unk1D,highlightStyle,unk1F;
} WshopMenuGrid;
typedef struct WshopMenuCursor { u8 unk0[0xA]; u16 state,pulseAngle; u8 unkE[0xA]; } WshopMenuCursor;
typedef struct WshopMenuChild {
    u8 unk0[0x24]; WshopPanelState *panelState;
    WshopMenuAnimation *primaryAnimation,*secondaryAnimation; WshopMenuGrid *grid;
    void *unk34; WshopMenuCursor *cursor; void *unk3C;
} WshopMenuChild;
typedef struct WshopMenuWork {
    u8 unk0,menuSelection,menuState,submenuState; s16 quantityOrEntryIndex; u16 selectedItemOrEntryId; u8 unk8,availableCount,selectedEquipRow,equippableMemberCount;
    u8 equipmentChanged[4]; s8 equippableMembers[4]; s16 originalEquipment[4][4]; s8 originalWeaponElement; u8 unk35,unk36,shipAccessoryMode;
    u8 unk38[0xE4]; u32 pendingMoney,resultingMoney,moneyTransferStep; u8 unk128[0xD0];
    WshopMenuChild *children[19];
} WshopMenuWork;
typedef struct WshopBuyEntry { s8 unavailable,category; s16 itemId; u8 unk4[2]; } WshopBuyEntry;
typedef struct WshopBuyList { u8 unk0[4]; u16 pageCount,entryCount; WshopBuyEntry entries[48]; } WshopBuyList;
typedef union WshopBuyTaskView {
    UnkTask task;
    struct { u8 unk0[0x2C]; WshopBuyList *buyList; u8 unk30[0x10]; } fields;
} WshopBuyTaskView;
typedef struct WshopEquipRowLayout { u16 childIndex,unk2; f32 openX,closedX; } WshopEquipRowLayout;
typedef struct WshopStockView { u8 unk0[8]; s16 itemIds[48]; } WshopStockView;
/* [V] The type5 setup also reads the halfword immediately after the three
 * ordinary secondary slots. Its meaning is unknown; the view includes it. */
typedef union WshopBuyShipView {
    WshopShipView prefix;
    struct { s8 shipId; u8 unk1[0x17]; s16 cannons[5],accessoriesWithExtraSlot[4]; } fields;
} WshopBuyShipView;
typedef struct WshopBuyPlayerView {
    u8 unk0[0x34C]; u32 currency; u8 unk350[0x1218]; WshopBuyShipView ship;
} WshopBuyPlayerView;
/* [V] The factory reads the first signed halfword of the shared 0x2D0 word. */
typedef union WshopBuyBattleView {
    WshopBattleView prefix;
    struct { u8 unk0[0x2D0]; s16 unk2D0; } fields;
} WshopBuyBattleView;

typedef struct WshopBackdropWork { u8 unk0[4]; s8 unk4; u8 unk5; } WshopBackdropWork;

#ifdef __MWERKS__
typedef char WshopMenuAnimationSize[sizeof(WshopMenuAnimation)==0x6C?1:-1];
typedef char WshopPanelStateSize[sizeof(WshopPanelState)==0x58?1:-1];
typedef char WshopMenuGridSize[sizeof(WshopMenuGrid)==0x20?1:-1];
typedef char WshopMenuCursorSize[sizeof(WshopMenuCursor)==0x18?1:-1];
typedef char WshopMenuChildSize[sizeof(WshopMenuChild)==0x40?1:-1];
typedef char WshopMenuWorkSize[sizeof(WshopMenuWork)==0x244?1:-1];
typedef char WshopBuyEntrySize[sizeof(WshopBuyEntry)==6?1:-1];
typedef char WshopBuyListSize[sizeof(WshopBuyList)==0x128?1:-1];
typedef char WshopBuyTaskViewSize[sizeof(WshopBuyTaskView)==0x40?1:-1];
typedef char WshopEquipRowLayoutSize[sizeof(WshopEquipRowLayout)==0xC?1:-1];
typedef char WshopStockViewSize[sizeof(WshopStockView)==0x68?1:-1];
typedef char WshopBuyPlayerViewSize[sizeof(WshopBuyPlayerView)==0x1594?1:-1];
typedef char WshopBuyBattleViewSize[sizeof(WshopBuyBattleView)==sizeof(WshopBattleView)?1:-1];
typedef char WshopBackdropWorkSize[sizeof(WshopBackdropWork)==6?1:-1];
#endif

void wshopDrawTransactionQuantity(UnkTask *,u16,f32),shopBuyMenuUpdate(UnkTask *);
s32 wshopUpdateShipEquipRowBrightness(UnkTask *),wshopUpdateMemberEquipRowBrightness(UnkTask *),wshopUpdateMemberEquipSelection(UnkTask *);
void wshopRestoreBuyPanels(UnkTask *),wshopBuildBuyItemList(UnkTask *);
u8 wshopStepOwnedWeaponElement(s8,u8),itemAdjustPurchaseQuantity(s32,u8,u16);
void wshopUpdateListCursorPosition(WshopMenuChild *);
UnkTask *wshopCreateBackdrop(UnkTask *);

#endif
