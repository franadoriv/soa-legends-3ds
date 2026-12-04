#ifndef GAME_SHOP_WSHOP_DISCOVERY_WANTED_H
#define GAME_SHOP_WSHOP_DISCOVERY_WANTED_H
#include "game/shop/wshop_buy.h"
#include "game/model/mld_loader.h"
#include "game/graphics/text_font.h"

/* [V] Ninety six-byte records and their eight-byte header are cleared by
 * both list builders. Existing work, child and animation views are reused.
 * [I] Historical declarations and unnamed field meanings remain unknown. */
typedef struct wshopDiscoveryEntryView { s8 infoTier,disabled; s16 discoveryIndex; u16 journalOrder; } wshopDiscoveryEntryView;
typedef struct wshopDiscoveryListView {
    u32 shopIndex; u16 pageCount,entryCount; wshopDiscoveryEntryView entries[90];
} wshopDiscoveryListView;
typedef union wshopDiscoveryMenuTaskView {
    UnkTask task;
    struct { u8 unk0[0x2C]; wshopDiscoveryListView *discoveryList; u8 unk30[0x10]; } fields;
} wshopDiscoveryMenuTaskView;
typedef struct wshopWantedProgressView { u8 unk0[0x64]; s8 bountyStatuses[8]; u8 unk6C[0xB4]; } wshopWantedProgressView;
typedef struct wshopDiscoveryTierView {
    u8 unk0[0xE]; u8 tier2ProgressThreshold,tier1ProgressThreshold; u32 tier2InfoPrice,tier1InfoPrice,knownReward,availableReward,unavailableReward,journalOrder;
} wshopDiscoveryTierView;
typedef struct wshopDiscoveryRewardTextView { const u8 *unk0,*knownDiscoveryText,*availableDiscoveryText,*unavailableDiscoveryText; } wshopDiscoveryRewardTextView;
typedef struct wshopDiscoveryInfoTextView { const u8 *knownInfoText,*tier1InfoText,*unk8; } wshopDiscoveryInfoTextView;
typedef union wshopWantedSpriteUvView {
    struct { f32 unk0,u0,v0,u1,v1; } record;
    f32 values[5];
} wshopWantedSpriteUvView;
typedef struct wshopWantedSpriteQuadView { s32 uvIndex; u8 unk4[0x30]; } wshopWantedSpriteQuadView;
typedef struct wshopWantedSpriteView {
    wshopWantedSpriteUvView *uv; wshopWantedSpriteQuadView *quads;
    u8 unk8[0xC]; f32 x,y;
} wshopWantedSpriteView;
typedef struct wshopWantedSpriteKinds { s32 values[15]; } wshopWantedSpriteKinds;
typedef struct wshopWantedPosterSpriteIds { s32 values[6]; } wshopWantedPosterSpriteIds;
typedef struct wshopWantedDetailsSpriteIds { s32 values[4]; } wshopWantedDetailsSpriteIds;
typedef struct wshopWantedPosterLayoutData {
    wshopWantedSpriteKinds flags; wshopWantedPosterSpriteIds top; wshopWantedDetailsSpriteIds bottom;
} wshopWantedPosterLayoutData;
#ifdef __MWERKS__
typedef char wshopDiscoveryEntryViewSize[sizeof(wshopDiscoveryEntryView)==6?1:-1];
typedef char wshopDiscoveryListViewSize[sizeof(wshopDiscoveryListView)==0x224?1:-1];
typedef char wshopDiscoveryMenuTaskViewSize[sizeof(wshopDiscoveryMenuTaskView)==0x40?1:-1];
typedef char wshopWantedProgressViewSize[sizeof(wshopWantedProgressView)==0x120?1:-1];
typedef char wshopDiscoveryTierViewSize[sizeof(wshopDiscoveryTierView)==0x28?1:-1];
typedef char wshopWantedSpriteUvViewSize[sizeof(wshopWantedSpriteUvView)==0x14?1:-1];
typedef char wshopWantedSpriteQuadViewSize[sizeof(wshopWantedSpriteQuadView)==0x34?1:-1];
typedef char wshopWantedSpriteViewSize[sizeof(wshopWantedSpriteView)==0x1C?1:-1];
typedef char wshopWantedPosterLayoutDataSize[sizeof(wshopWantedPosterLayoutData)==0x64?1:-1];
#endif
void wshopReportDiscoveryUpdate(UnkTask *),wshopBuyDiscoveryInfoUpdate(UnkTask *),wshopWantedPosterBrowseUpdate(UnkTask *),wshopWantedSelectUpdate(UnkTask *);
void wshopDrawWantedPoster(s32,s32,s32,s32,f32);
void wshopSetWantedSpriteRightU(wshopWantedSpriteView *,s32);
#endif
