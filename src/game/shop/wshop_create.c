#include "game/shop/wshop_create.h"
#include "game/memory.h"

#pragma dont_inline on

extern const u32 lbl_8034BAC0;
extern wshopMenuRootTaskView *lbl_803471B8;
extern u16 lbl_803473BC;
extern u8 lbl_803473BE, lbl_803473BF;
extern u32 lbl_803473C0;
extern UnkTask *taskCreateAfterParent(UnkTask *, UnkTaskCallback);
extern void wshopMenuTask(UnkTask *);

/* NON_MATCHING: wshopCreateDiscoveryShop - pass 1: progress clamp and external address-loaded count scheduling. */
UnkTask *wshopCreateDiscoveryShop(UnkTask *parent, u32 shopIndex, u8 progress)
{
    lbl_803473BE = progress < 24 ? progress : 0;
    if (shopIndex > lbl_8034BAC0 - 1U) {
        return wshopCreateMenuTask(parent, 1, 0, 0);
    }
    return wshopCreateMenuTask(parent, 1, (u16)shopIndex, 0);
}

/* NON_MATCHING: wshopCreateItemShop - pass 1: wrapper argument scheduling. */
UnkTask *wshopCreateItemShop(UnkTask *parent, u32 shopIndex)
{
    return wshopCreateMenuTask(parent, 0, (u16)shopIndex, 0);
}

UnkTask *wshopCreateMenuTask(UnkTask *parent, u8 menuMode, u16 shopIndex, u8 option)
{
    u32 childIndex;
    lbl_803473C0 = 1;
    lbl_803471B8 = (wshopMenuRootTaskView *)taskCreateAfterParent(parent, wshopMenuTask);
    lbl_803471B8->fields.work = fn_801E1A74(1, 0x2C0);
    lbl_803471B8->fields.list = fn_801E1A74(1, 0x224);
    lbl_803471B8->fields.inventory = fn_801E1A74(1, 0x6CC);
    lbl_803471B8->fields.comparisons = fn_801E1A74(1, 0x5B8);
    lbl_803471B8->fields.list->shopIndex = 0;
    lbl_803471B8->fields.list->pageCount = 0;
    lbl_803471B8->fields.list->entryCount = 0;
    for (childIndex = 0; childIndex < 19; childIndex++) {
        lbl_803471B8->fields.work->children[childIndex] = 0;
    }
    lbl_803471B8->fields.work->unk128 = option;
    lbl_803473BF = menuMode;
    childIndex = shopIndex;
    lbl_803473BC = childIndex;
    return &lbl_803471B8->task;
}

#pragma dont_inline reset
