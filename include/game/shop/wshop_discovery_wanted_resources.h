#ifndef GAME_SHOP_WSHOP_DISCOVERY_WANTED_RESOURCES_H
#define GAME_SHOP_WSHOP_DISCOVERY_WANTED_RESOURCES_H

#include "game/task.h"

/* [V] Six-byte entries, signed sort halfwords and 90-entry allocation
 * checked in 801BD748/801BDAC8; meanings of unnamed fields are [I]. */
typedef struct wshopDiscoveryEntry {
    s8 infoTier;
    u8 disabled;
    s16 discoveryIndex;
    s16 journalOrder;
} wshopDiscoveryEntry;

typedef struct wshopDiscoveryList {
    s32 shopIndex;
    u16 pageCount, entryCount;
    wshopDiscoveryEntry entries[90];
} wshopDiscoveryList;

typedef union wshopDiscoveryTaskView {
    UnkTask task;
    struct {
        u8 unk0[0x2C];
        wshopDiscoveryList *discoveryList;
        u8 unk30[0x10];
    } fields;
} wshopDiscoveryTaskView;

typedef struct wshopDiscoveryRecord {
    const u8 *baseName, *knownName, *informationName;
    u16 knownProgressThreshold;
    u8 tier2ProgressThreshold, tier1ProgressThreshold;
    u32 tier2InfoPrice, tier1InfoPrice, knownReward, availableReward, unavailableReward, journalOrder;
} wshopDiscoveryRecord;

void wshopReleaseWantedResources(void), wshopLoadWantedResources(void);
u32 wshopAppendUnreportedDiscoveries(UnkTask *, wshopDiscoveryEntry *, u32);
void wshopBuildDiscoveryInfoList(UnkTask *);
u32 wshopGetDiscoveryTransactionAmount(u16, u16);
const u8 *wshopGetDiscoveryInfoText(u16);
void wshopUpdateDiscoveryInfoEntry(wshopDiscoveryEntry *, u8), wshopRefreshDiscoveryTradeFlags(void);
s8 wshopGetDiscoveryInfoTier(s16);

#ifdef __MWERKS__
typedef char wshopDiscoveryEntrySize[sizeof(wshopDiscoveryEntry)==6?1:-1];
typedef char wshopDiscoveryListSize[sizeof(wshopDiscoveryList)==0x224?1:-1];
typedef char wshopDiscoveryRecordSize[sizeof(wshopDiscoveryRecord)==0x28?1:-1];
typedef char wshopDiscoveryTaskViewSize[sizeof(wshopDiscoveryTaskView)==0x40?1:-1];
#endif

#endif
