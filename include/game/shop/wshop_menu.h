#ifndef GAME_SHOP_WSHOP_MENU_H
#define GAME_SHOP_WSHOP_MENU_H

#include "game/shop/wshop_buy.h"

/* [V] Added views checked against the complete entry task and the factories.
 * [I] Original declarations and the cleared word/byte meanings are unknown. */
typedef union WshopMenuTaskWorkView {
    WshopMenuWork prefix;
    struct {
        u8 unk0[0x12C]; u8 unk12C; u8 unk12D[0xC7]; UnkTask *backdropTask;
        WshopMenuChild *children[19];
    } fields;
} WshopMenuTaskWorkView;
typedef union WshopMenuTaskView {
    UnkTask task;
    struct { u8 unk0[0x1C]; u32 unk1C; u8 unk20[0x20]; } fields;
} WshopMenuTaskView;

#ifdef __MWERKS__
typedef char WshopMenuTaskWorkViewSize[sizeof(WshopMenuTaskWorkView)==0x244?1:-1];
typedef char WshopMenuTaskViewSize[sizeof(WshopMenuTaskView)==0x40?1:-1];
#endif

void wshopMenuTask(UnkTask *);

#endif
