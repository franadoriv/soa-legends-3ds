#ifndef GAME_BATTLE_B_MAGIC_MENU_H
#define GAME_BATTLE_B_MAGIC_MENU_H

#include "game/battle/battle_setup.h"

/* [V] Field widths and 0x30/0x24/0x10/0x20 strides were checked against
 * every path in bBuildMagicMenu, bReserveMenuActionCost and bMagicMenuTask.
 * [I] Names describe the observed menu and reservation behavior. */
typedef struct bMagicMenuSpellView {
    u8 unk0[0x11];
    s8 category;
    s16 sortKey;
    u8 unk14[5];
    s8 spiritCost;
    u8 unk1A[0x16];
} bMagicMenuSpellView;

typedef struct bMenuConsumableItemView {
    u8 unk0[0x14];
    s8 consumedOnUse;
    u8 unk15[0xF];
} bMenuConsumableItemView;

typedef struct bMagicMenuEntry {
    s8 enabled;
    s8 spiritCost;
    s16 sortKey;
    s16 actionId;
    u8 unk6[2];
    bMagicMenuSpellView *definition;
    void *description;
} bMagicMenuEntry;

typedef struct bMagicMenuState {
    s8 count;
    s8 category;
    s8 categoryMask;
    s8 selectedIndex;
    u8 pageIndex;
    u8 pageCount;
    s8 movement;
    u8 flags;
    bMagicMenuEntry entries[8];
} bMagicMenuState;

typedef struct bMenuActionReservationView {
    s32 actionKind;
    u8 unk4[2];
    s16 actionId;
    u8 unk8[5];
    s8 reservedCost;
    u8 unkE[0x12];
} bMenuActionReservationView;

typedef char bMagicMenuSpellSizeCheck[sizeof(bMagicMenuSpellView) == 0x30 ? 1 : -1];
typedef char bMenuConsumableItemSizeCheck[sizeof(bMenuConsumableItemView) == 0x24 ? 1 : -1];
typedef char bMagicMenuEntrySizeCheck[sizeof(bMagicMenuEntry) == 0x10 ? 1 : -1];
typedef char bMagicMenuStateSizeCheck[sizeof(bMagicMenuState) == 0x88 ? 1 : -1];
typedef char bMenuActionReservationSizeCheck[sizeof(bMenuActionReservationView) == 0x20 ? 1 : -1];

void bBuildMagicMenu(bMagicMenuState *);
void bReserveMenuActionCost(s32, s8, s32);
void bMagicMenuTask(UnkTask *);

#endif
