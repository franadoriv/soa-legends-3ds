#ifndef GAME_SHOP_WSHOP_UTILS_H
#define GAME_SHOP_WSHOP_UTILS_H

#include "game/task.h"

/* [V] Access widths, record strides and field positions checked throughout
 * 801C0814-801C3050 and the called inventory/equipment interfaces.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct WshopInventoryEntry { s16 item; u8 count,unk3; } WshopInventoryEntry;
typedef struct WshopCharacterView {
    u8 unk0[0xB]; s8 level,unkC,currentMP,maximumMP,weaponElement; s16 weapon,armor,accessory;
    u8 unk16[2]; s16 currentHP,maximumHP; u8 unk1C[0x40];
} WshopCharacterView;
typedef struct WshopShipView {
    s8 shipId; u8 unk1; s16 unk2[9]; u32 unk14; s16 cannons[5],accessories[3];
} WshopShipView;
typedef struct WshopPlayerView {
    WshopCharacterView characters[8]; u8 unk2E0[0x48]; s8 party[4];
    u8 unk32C[0x28]; WshopInventoryEntry weaponInventory[80],armorInventory[80],accessoryInventory[80],category3Inventory[80],category4Inventory[80];
    WshopInventoryEntry category7Inventory[30],cannonInventory[40],shipAccessoryInventory[40];
    u8 unkB4C[0xA1C]; WshopShipView ship;
} WshopPlayerView;
typedef struct WshopCharacterStatsView {
    u8 unk0[0x4A]; s16 unk4A,unk4C,unk4E,unk50,unk52,unk54,unk56,unk58,unk5A;
    u8 unk5C[0x1C];
} WshopCharacterStatsView;
typedef struct WshopCannonStatsView { s16 unk0,unk2; s8 unk4,unk5; } WshopCannonStatsView;
typedef struct WshopShipStatsView {
    u32 unk0; s16 unk4,unk6,unk8; u8 unkA[0x10]; s16 unk1A,unk1C;
    u8 unk1E[6]; WshopCannonStatsView cannons[5];
} WshopShipStatsView;
typedef struct WshopBattleView {
    WshopCharacterStatsView characterStats[6]; u32 unk2D0; s8 memberCount;
    u8 unk2D5[7]; WshopShipStatsView shipStats;
} WshopBattleView;
typedef struct WshopMemberStatus {
    WshopCharacterView *character; s8 characterId; u8 level,currentMP,maximumMP,weaponElement,unk9;
    s16 weapon,armor,accessory,currentHP,maximumHP,stats[7]; u8 unk22[2];
} WshopMemberStatus;
typedef struct WshopCannonStatus {
    s16 item,unk2,unk4,unk6; s8 unk8,unk9;
} WshopCannonStatus;
typedef struct WshopAnimationView { u8 unk0[0x46]; u16 state; } WshopAnimationView;
typedef struct WshopChildView {
    u8 unk0[0x28]; WshopAnimationView *firstAnimation,*secondAnimation;
} WshopChildView;
typedef struct WshopWork {
    u8 unk0[9]; u8 availableCount; u8 unkA[0x2B]; u8 memberCount; u8 unk36[2];
    WshopMemberStatus members[4]; s16 *unkC8; s8 shipId; u8 unkCD;
    s16 unkCE,unkD0; u8 unkD2[2]; u32 unkD4; WshopCannonStatus cannons[5];
    s16 shipAccessories[3]; u8 unk110[2]; s16 unk112,unk114,unk116; u8 unk118[4];
    u32 moneyRemaining; u8 unk120[4]; u32 moneyTransferStep; u8 unk128[0xD0]; WshopChildView *children[19];
} WshopWork;
typedef struct WshopItemDescriptor { s16 item,category,unk4,stats[9]; } WshopItemDescriptor;
typedef struct WshopMemberStatValues {
    s16 item,unk2,weaponElement,stats[7]; u8 unk14[4]; u32 colors[7];
} WshopMemberStatValues;
typedef struct WshopMemberComparison {
    u8 memberIndex,unk1[3]; WshopItemDescriptor equippedItem,candidateItem;
    WshopMemberStatValues before,after;
} WshopMemberComparison;
typedef struct WshopShipStatValues {
    s16 unk0,unk2,unk4,stats[9]; u32 colors[9];
} WshopShipStatValues;
typedef struct WshopShipComparison {
    WshopShipStatValues before,after; WshopItemDescriptor equippedItem,candidateItem;
} WshopShipComparison;
typedef struct WshopComparisons {
    WshopMemberComparison members[4]; WshopShipComparison shipSlots[4];
} WshopComparisons;
typedef struct WshopTaskView {
    u8 unk0[0x24]; WshopWork *work; WshopComparisons *comparisons;
} WshopTaskView;
typedef struct WshopInputView { u32 unk0,unk4,unk8; } WshopInputView;
typedef union WshopSignedByteView { s8 s; u8 u; } WshopSignedByteView;
typedef struct WshopCannonDefinitionView {
    u8 unk0[0x11]; s8 shipMask; WshopSignedByteView cannonType; u8 unk13[5]; s8 unk18,unk19; u8 unk1A[0xA];
} WshopCannonDefinitionView;
typedef struct WshopShipAccessoryDefinitionView {
    u8 unk0[0x11]; s8 shipMask; u8 unk12[0x16];
} WshopShipAccessoryDefinitionView;

#ifdef __MWERKS__
typedef char WshopWorkSize[sizeof(WshopWork)==0x244 ? 1 : -1];
typedef char WshopComparisonsSize[sizeof(WshopComparisons)==0x510 ? 1 : -1];
typedef char WshopPlayerViewSize[sizeof(WshopPlayerView)==0x1590 ? 1 : -1];
typedef char WshopTaskViewSize[sizeof(WshopTaskView)==0x2C ? 1 : -1];
typedef char WshopChildViewSize[sizeof(WshopChildView)==0x30 ? 1 : -1];
typedef char WshopInventoryEntrySize[sizeof(WshopInventoryEntry)==4 ? 1 : -1];
typedef char WshopCharacterViewSize[sizeof(WshopCharacterView)==0x5C ? 1 : -1];
typedef char WshopShipViewSize[sizeof(WshopShipView)==0x28 ? 1 : -1];
typedef char WshopCharacterStatsViewSize[sizeof(WshopCharacterStatsView)==0x78 ? 1 : -1];
typedef char WshopCannonStatsViewSize[sizeof(WshopCannonStatsView)==6 ? 1 : -1];
typedef char WshopMemberStatusSize[sizeof(WshopMemberStatus)==0x24 ? 1 : -1];
typedef char WshopCannonStatusSize[sizeof(WshopCannonStatus)==0xA ? 1 : -1];
typedef char WshopItemDescriptorSize[sizeof(WshopItemDescriptor)==0x18 ? 1 : -1];
typedef char WshopMemberStatValuesSize[sizeof(WshopMemberStatValues)==0x34 ? 1 : -1];
typedef char WshopMemberComparisonSize[sizeof(WshopMemberComparison)==0x9C ? 1 : -1];
typedef char WshopShipStatValuesSize[sizeof(WshopShipStatValues)==0x3C ? 1 : -1];
typedef char WshopShipComparisonSize[sizeof(WshopShipComparison)==0xA8 ? 1 : -1];
typedef char WshopCannonDefinitionViewSize[sizeof(WshopCannonDefinitionView)==0x24 ? 1 : -1];
typedef char WshopShipAccessoryDefinitionViewSize[sizeof(WshopShipAccessoryDefinitionView)==0x28 ? 1 : -1];
#endif

void wshopSetMoneyTransferStep(UnkTask *),wshopReplaceSound(s16);
u32 wshopPlaySound(s16);
void wshopResetButtonRepeat(void);
s32 inputGetButtonPressWithRepeat(s32,s32);
void wshopEquipMemberItem(s16,u8);
s32 wshopSlotHasEquippedItem(s16,u8);
u8 wshopFindEquippableMember(s32),wshopCountEquippableMembers(s32),wshopGetAvailableItemCount(s32);
void wshopRefreshAvailableItemCount(s32),itemRemoveFromInventory(s32,s32),itemAddToInventory(s32,s32),wshopLoadPartyAndShipStatus(void),WshopGetPlayerStatusS(u8);
s16 wshopGetShipSlotEquipStatus(s32,s32);
s32 wshopGetCannonType(s32);
void WshopEquipMakeParametaS(s32,s32),wshopRefreshShipStatus(void),WshopEquipMakeParameta(s32,s32),wshopSetMemberWeaponElement(u8,s8);
u8 wshopGetMemberWeaponElement(u8);
void *itemGetDisplayName(s32);
s32 wshopFillShipItemDescriptor(WshopItemDescriptor *,s32),wshopFillMemberItemDescriptor(WshopItemDescriptor *,s32),wshopAnyChildAnimationActive(UnkTask *);

#endif
