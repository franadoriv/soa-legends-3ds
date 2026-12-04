#ifndef GAME_SHOP_WSHOP_CREATE_H
#define GAME_SHOP_WSHOP_CREATE_H

#include "game/task.h"

/* [V] Factory allocation sizes and stores in 801BEB10. These views name
 * only the fields used here; historical field meanings remain [I]. */
typedef struct wshopMenuWorkBuffer {
    u8 unk0[0x128];
    u32 unk128;
    u8 unk12C[0xCC];
    UnkTask *children[19];
    u8 unk244[0x7C];
} wshopMenuWorkBuffer;

typedef struct wshopMenuListBuffer {
    s32 shopIndex;
    u16 pageCount, entryCount;
    u8 unk8[0x21C];
} wshopMenuListBuffer;

typedef union wshopMenuRootTaskView {
    UnkTask task;
    struct {
        u8 unk0[0x24];
        wshopMenuWorkBuffer *work;
        void *comparisons;
        wshopMenuListBuffer *list;
        void *inventory;
        u8 unk34[0xC];
    } fields;
} wshopMenuRootTaskView;

UnkTask *wshopCreateDiscoveryShop(UnkTask *parent, u32 shopIndex, u8 progress);
UnkTask *wshopCreateItemShop(UnkTask *parent, u32 shopIndex);
UnkTask *wshopCreateMenuTask(UnkTask *parent, u8 menuMode, u16 shopIndex, u8 option);

#ifdef __MWERKS__
typedef char wshopMenuWorkBufferSize[sizeof(wshopMenuWorkBuffer)==0x2C0?1:-1];
typedef char wshopMenuListBufferSize[sizeof(wshopMenuListBuffer)==0x224?1:-1];
typedef char wshopMenuRootTaskViewSize[sizeof(wshopMenuRootTaskView)==0x40?1:-1];
#endif

#endif
