#ifndef GAME_SHOP_WSHOP_SELL_AND_BOUNTY_H
#define GAME_SHOP_WSHOP_SELL_AND_BOUNTY_H

#include "types.h"

typedef struct wshopPanelTask wshopPanelTask;
typedef void (*wshopPanelCallback)(wshopPanelTask *);

/* [V] Access widths and offsets checked in the constructors and the complete
 * animation helpers 801C30E0-801C3A8C. [I] Original type names are unknown. */
typedef struct wshopPanelAnimation {
    f32 priority, x, y, unkC, unk10, unk14, unk18, unk1C, unk20;
    f32 unk24, unk28, unk2C, unk30, unk34, unk38, unk3C;
    u8 unk40, unk41; u16 unk42, unk44, unk46; s16 unk48; u16 unk4A;
    const char *unk4C; u16 unk50, unk52, unk54, unk56;
    u8 unk58[0x14];
} wshopPanelAnimation;

typedef struct wshopPanelControl {
    u8 hidden, unk1, unk2, unk3; u16 unk4; s16 unk6;
    u32 unk8, unkC, unk10; u8 unk14[0x34];
    wshopPanelCallback unk48; u8 unk4C[0xC];
} wshopPanelControl;

typedef struct wshopPanelCursor {
    f32 x, y, offsetX, offsetY, brightness; u16 pulseAngle, unk16;
    u16 pageIndex, rowIndex, categoryIndex; u8 imageIndex, flags;
} wshopPanelCursor;

typedef struct wshopPanelSelector {
    f32 x, y; u16 layoutIndex, state, pulseAngle, unkE; u32 unk10; f32 brightness;
} wshopPanelSelector;

struct wshopPanelTask {
    wshopPanelCallback callback;
    wshopPanelTask *unk4, *unk8;
    u8 unkC[4]; u32 unk10; s32 unk14;
    u8 flags, state, unk1A, unk1B; u32 unk1C; f32 unk20;
    wshopPanelControl *control;
    wshopPanelAnimation *animation, *secondaryAnimation;
    wshopPanelCursor *cursor;
    void *unk34;
    wshopPanelSelector *selector;
    void *unk3C;
};

#ifdef __MWERKS__
typedef char wshopPanelAnimationSize[sizeof(wshopPanelAnimation) == 0x6C ? 1 : -1];
typedef char wshopPanelControlSize[sizeof(wshopPanelControl) == 0x58 ? 1 : -1];
typedef char wshopPanelCursorSize[sizeof(wshopPanelCursor) == 0x20 ? 1 : -1];
typedef char wshopPanelSelectorSize[sizeof(wshopPanelSelector) == 0x18 ? 1 : -1];
typedef char wshopPanelTaskSize[sizeof(wshopPanelTask) == 0x40 ? 1 : -1];
#endif

#endif
