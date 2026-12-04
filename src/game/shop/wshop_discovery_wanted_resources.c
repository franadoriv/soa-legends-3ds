#include "game/shop/wshop_discovery_wanted_resources.h"
#include "game/memory.h"
#include "game/model/mld_loader.h"
#include "game/system/mll_and_crew_flags.h"
#include "game/system/game_state.h"

typedef struct MenuSpriteArchive {
    void *images;
    s32 imageCount;
    void *offsets, *cache, *allocation;
} MenuSpriteArchive;


extern const char lbl_802C39A0[];
extern wshopDiscoveryRecord lbl_802ED258[];
extern u32 lbl_80310B3C[];
extern MenuSpriteArchive *lbl_803471A8;
extern mldContainer *lbl_803471B4;
extern u16 lbl_803473BC;
extern u8 lbl_803473BE;
extern void spriteImageArchiveReleaseCache(MenuSpriteArchive *), spriteImageArchiveInitFromBuffer(MenuSpriteArchive *, void *);
extern void *memCopy(void *, const void *, u32), *fn_801E1584(void *, u32);
extern s32 texListRelease(mldFileTextureList *, s32), texLoadTexList(mldFileTextureList *);

MenuSpriteArchive *wshopWantedEntry0SpriteArchive;
mllArchive *wshopWantedArchiveBuffer;

static BOOL test_flag(u32 bit)
{
    return (lbl_80310B3C[bit >> 5] & (1U << (bit & 31))) != 0;
}

static s8 entry_status(s16 discoveryIndex)
{
    s8 infoTier = 0;
    if (discoveryIndex == -1 || lbl_803473BE >= 24) return -1;
    if (lbl_803473BE >= lbl_802ED258[discoveryIndex].tier2ProgressThreshold) infoTier = 2;
    else if (lbl_803473BE >= lbl_802ED258[discoveryIndex].tier1ProgressThreshold) infoTier = 1;
    return infoTier;
}

/* NON_MATCHING: wshopReleaseWantedResources - pass 1: typed resource cleanup scheduling. */
void wshopReleaseWantedResources(void)
{
    if (lbl_803471A8 != 0) {
        spriteImageArchiveReleaseCache(lbl_803471A8);
        memFree(lbl_803471A8);
        lbl_803471A8 = 0;
    }
    if (wshopWantedEntry0SpriteArchive != 0) {
        spriteImageArchiveReleaseCache(wshopWantedEntry0SpriteArchive);
        memFree(wshopWantedEntry0SpriteArchive);
        wshopWantedEntry0SpriteArchive = 0;
    }
    if (lbl_803471B4 != 0) {
        texListRelease(lbl_803471B4->records->textures, 0);
        memFree(lbl_803471B4);
        lbl_803471B4 = 0;
    }
    if (wshopWantedArchiveBuffer != 0) {
        memFree(wshopWantedArchiveBuffer);
        wshopWantedArchiveBuffer = 0;
    }
}

/* NON_MATCHING: wshopLoadWantedResources - pass 1: archive extraction temporaries and typed resource fields. */
void wshopLoadWantedResources(void)
{
    u32 textureDataSize, archiveSize;
    mldContainer *textureContainer;
    wshopWantedArchiveBuffer = mllLoadFile(lbl_802C39A0);
    textureDataSize = mllGetEntrySize(wshopWantedArchiveBuffer, 2);
    archiveSize = mllCalcTotalSize(wshopWantedArchiveBuffer);
    textureContainer = fn_801E1C7C(textureDataSize);
    memCopy(textureContainer, mllGetEntryData(wshopWantedArchiveBuffer, 2), textureDataSize);
    wshopWantedArchiveBuffer = fn_801E1584(wshopWantedArchiveBuffer, archiveSize - textureDataSize);
    lbl_803471B4 = mldLoadTexturesAndRelocate(textureContainer);
    texLoadTexList(lbl_803471B4->records->textures);
    wshopWantedEntry0SpriteArchive = fn_801E1C7C(0x14);
    spriteImageArchiveInitFromBuffer(wshopWantedEntry0SpriteArchive, mllGetEntryData(wshopWantedArchiveBuffer, 0));
    lbl_803471A8 = fn_801E1C7C(0x14);
    spriteImageArchiveInitFromBuffer(lbl_803471A8, mllGetEntryData(wshopWantedArchiveBuffer, 1));
}

/* NON_MATCHING: wshopAppendUnreportedDiscoveries - pass 1: typed loops replace unrolled initialization, sorting and copying. */
u32 wshopAppendUnreportedDiscoveries(UnkTask *task, wshopDiscoveryEntry *sortedEntries, u32 nextEntryIndex)
{
    s32 entryIndex, compareIndex, entryCount = 0;
    wshopDiscoveryTaskView *shop = (wshopDiscoveryTaskView *)task;
    for (entryIndex = 0; entryIndex < 88; entryIndex++) {
        sortedEntries[entryIndex].discoveryIndex = -1;
        sortedEntries[entryIndex].infoTier = -1;
        sortedEntries[entryIndex].disabled = 0;
        sortedEntries[entryIndex].journalOrder = 0;
    }
    for (entryIndex = 0; entryIndex < 88; entryIndex++) {
        if (!test_flag((u32)entryIndex + 0xC62) && test_flag((u32)entryIndex + 0xB54)) {
            sortedEntries[entryCount].discoveryIndex = entryIndex;
            sortedEntries[entryCount].infoTier = entry_status(entryIndex);
            sortedEntries[entryCount].journalOrder = (s16)lbl_802ED258[entryIndex].journalOrder;
            entryCount++;
        }
    }
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        for (compareIndex = entryIndex + 1; compareIndex < entryCount; compareIndex++) {
            if (sortedEntries[compareIndex].journalOrder < sortedEntries[entryIndex].journalOrder) {
                s16 journalOrder = sortedEntries[compareIndex].journalOrder;
                s16 discoveryIndex = sortedEntries[compareIndex].discoveryIndex;
                s8 infoTier = sortedEntries[compareIndex].infoTier;
                sortedEntries[compareIndex].journalOrder = sortedEntries[entryIndex].journalOrder;
                sortedEntries[compareIndex].infoTier = sortedEntries[entryIndex].infoTier;
                sortedEntries[compareIndex].discoveryIndex = sortedEntries[entryIndex].discoveryIndex;
                sortedEntries[entryIndex].journalOrder = journalOrder;
                sortedEntries[entryIndex].infoTier = infoTier;
                sortedEntries[entryIndex].discoveryIndex = discoveryIndex;
            }
        }
    }
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++, nextEntryIndex++) {
        shop->fields.discoveryList->entries[nextEntryIndex].discoveryIndex = sortedEntries[entryIndex].discoveryIndex;
        shop->fields.discoveryList->entries[nextEntryIndex].infoTier = sortedEntries[entryIndex].infoTier;
        shop->fields.discoveryList->entries[nextEntryIndex].journalOrder = sortedEntries[entryIndex].journalOrder;
    }
    return nextEntryIndex;
}

/* NON_MATCHING: wshopBuildDiscoveryInfoList - pass 1: availability predicates and typed sort loops replace repeated inline tests. */
void wshopBuildDiscoveryInfoList(UnkTask *task)
{
    wshopDiscoveryTaskView *shop = (wshopDiscoveryTaskView *)task;
    wshopDiscoveryEntry *sortedEntries = fn_801E1A74(1, 0x21C);
    s32 entryIndex, compareIndex, entryCount = 0;
    for (entryIndex = 0; entryIndex < 90; entryIndex++) {
        shop->fields.discoveryList->entries[entryIndex].discoveryIndex = -1;
        sortedEntries[entryIndex].discoveryIndex = -1;
        shop->fields.discoveryList->entries[entryIndex].infoTier = -1;
        sortedEntries[entryIndex].infoTier = -1;
        shop->fields.discoveryList->entries[entryIndex].disabled = 0;
        sortedEntries[entryIndex].disabled = 0;
        shop->fields.discoveryList->entries[entryIndex].journalOrder = 0;
        sortedEntries[entryIndex].journalOrder = 0;
    }
    shop->fields.discoveryList->shopIndex = lbl_803473BC;
    shop->fields.discoveryList->pageCount = 0;
    shop->fields.discoveryList->entryCount = 0;
    for (entryIndex = 0; entryIndex < 88; entryIndex++) {
        s8 infoTier = entry_status(entryIndex);
        if ((infoTier == 0 && test_flag((u32)entryIndex + 0xC62)) || infoTier == 1 || infoTier == 2) {
            sortedEntries[entryCount].discoveryIndex = entryIndex;
            sortedEntries[entryCount].journalOrder = (s16)lbl_802ED258[entryIndex].journalOrder;
            entryCount++;
        }
    }
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        for (compareIndex = entryIndex + 1; compareIndex < entryCount; compareIndex++) {
            if (sortedEntries[compareIndex].journalOrder < sortedEntries[entryIndex].journalOrder) {
                s16 journalOrder = sortedEntries[compareIndex].journalOrder;
                s16 discoveryIndex = sortedEntries[compareIndex].discoveryIndex;
                sortedEntries[compareIndex].journalOrder = sortedEntries[entryIndex].journalOrder;
                sortedEntries[compareIndex].discoveryIndex = sortedEntries[entryIndex].discoveryIndex;
                sortedEntries[entryIndex].journalOrder = journalOrder;
                sortedEntries[entryIndex].discoveryIndex = discoveryIndex;
            }
        }
    }
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        shop->fields.discoveryList->entries[entryIndex].discoveryIndex = sortedEntries[entryIndex].discoveryIndex;
        shop->fields.discoveryList->entries[entryIndex].journalOrder = sortedEntries[entryIndex].journalOrder;
        wshopUpdateDiscoveryInfoEntry(&shop->fields.discoveryList->entries[entryIndex], 0);
    }
    shop->fields.discoveryList->entries[entryCount].disabled = 255;
    shop->fields.discoveryList->entries[entryCount].discoveryIndex = -1;
    shop->fields.discoveryList->entries[entryCount].infoTier = -1;
    shop->fields.discoveryList->entryCount = entryCount;
    /* entryCount is in [0,88]; signed division by six cannot overflow. */
    shop->fields.discoveryList->pageCount = entryCount / 6 + (entryCount % 6 != 0);
    memFree(sortedEntries);
}

/* NON_MATCHING: wshopGetDiscoveryTransactionAmount - pass 1: shared flag/infoTier expressions replace repeated inline availability trees. */
u32 wshopGetDiscoveryTransactionAmount(u16 discoveryIndex, u16 rewardMode)
{
    s8 infoTier;
    if (rewardMode == 0) {
        if (test_flag((u32)discoveryIndex + 0xBAE) || test_flag((u32)discoveryIndex + 0xC62))
            return lbl_802ED258[discoveryIndex].tier2InfoPrice;
        infoTier = entry_status((s16)discoveryIndex);
        switch (infoTier) {
        case 0: case 1: return lbl_802ED258[discoveryIndex].tier1InfoPrice;
        case 2: return lbl_802ED258[discoveryIndex].tier2InfoPrice;
        default: return 0;
        }
    }
    if (test_flag((u32)discoveryIndex + 0xBAE)) return lbl_802ED258[discoveryIndex].knownReward;
    infoTier = entry_status((s16)discoveryIndex);
    switch (infoTier) {
    case 0: return lbl_802ED258[discoveryIndex].unavailableReward;
    case 1: return lbl_802ED258[discoveryIndex].availableReward;
    case 2: return lbl_802ED258[discoveryIndex].availableReward;
    default: return 0;
    }
}

/* NON_MATCHING: wshopGetDiscoveryInfoText - pass 1: shared flag/infoTier expressions replace repeated inline availability trees. */
const u8 *wshopGetDiscoveryInfoText(u16 discoveryIndex)
{
    if (test_flag((u32)discoveryIndex + 0xBAE) || test_flag((u32)discoveryIndex + 0xC62))
        return lbl_802ED258[discoveryIndex].knownName;
    switch (entry_status((s16)discoveryIndex)) {
    case 0: return lbl_802ED258[discoveryIndex].baseName;
    case 1: return lbl_802ED258[discoveryIndex].informationName;
    case 2: return lbl_802ED258[discoveryIndex].informationName;
    default: return 0;
    }
}

/* NON_MATCHING: wshopUpdateDiscoveryInfoEntry - pass 1: shared availability helper and unsigned flag expressions. */
void wshopUpdateDiscoveryInfoEntry(wshopDiscoveryEntry *entry, u8 ignoreAvailability)
{
    u32 cost;
    entry->infoTier = entry_status(entry->discoveryIndex);
    if (ignoreAvailability != 0) {
        entry->disabled = 0;
        return;
    }
    switch (entry->infoTier) {
    case 0: entry->disabled = 1; return;
    case 1: cost = lbl_802ED258[entry->discoveryIndex].tier1InfoPrice; break;
    case 2: cost = lbl_802ED258[entry->discoveryIndex].tier2InfoPrice; break;
    default: return;
    }
    if (test_flag((u32)(s32)entry->discoveryIndex + 0xC08U) ||
        test_flag((u32)(s32)entry->discoveryIndex + 0xC62U)) {
        entry->disabled = 1;
    } else {
        entry->disabled = ((u32)gameState.money) < cost;
    }
}

/* NON_MATCHING: wshopRefreshDiscoveryTradeFlags - pass 1: typed flag-word loops replace repeated inline infoTier trees. */
void wshopRefreshDiscoveryTradeFlags(void)
{
    s32 entryIndex;
    for (entryIndex = 0; entryIndex < 88; entryIndex++) {
        if (entry_status(entryIndex) == 2 && test_flag((u32)entryIndex + 0x8A2)) {
            u32 bit = (u32)entryIndex + 0xC08;
            lbl_80310B3C[bit >> 5] &= ~(1U << (bit & 31));
            bit = (u32)entryIndex + 0x8A2;
            lbl_80310B3C[bit >> 5] &= ~(1U << (bit & 31));
        }
    }
    if (lbl_80310B3C[0x80 / 4] & 0x400000) return;
    for (entryIndex = 0; entryIndex < 88; entryIndex++) {
        if (!test_flag((u32)entryIndex + 0xC62)) {
            u32 bit = (u32)entryIndex + 0xBAE;
            u32 mask = 1U << (bit & 31);
            if (lbl_803473BE >= lbl_802ED258[entryIndex].knownProgressThreshold) lbl_80310B3C[bit >> 5] |= mask;
            else lbl_80310B3C[bit >> 5] &= ~mask;
        }
    }
}

/* NON_MATCHING: wshopGetDiscoveryInfoTier - pass 1: factored availability expression and external table loads. */
s8 wshopGetDiscoveryInfoTier(s16 discoveryIndex)
{
    s8 infoTier = 0;
    if (discoveryIndex == -1) return -1;
    if (lbl_803473BE >= 24) return -1;
    if (lbl_803473BE >= lbl_802ED258[discoveryIndex].tier2ProgressThreshold) infoTier = 2;
    else if (lbl_803473BE >= lbl_802ED258[discoveryIndex].tier1ProgressThreshold) infoTier = 1;
    return infoTier;
}
