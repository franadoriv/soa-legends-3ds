#ifndef GAME_BATTLE_B_STD_CACHE_LOADER_H
#define GAME_BATTLE_B_STD_CACHE_LOADER_H

#include "game/task.h"

/* [V] Access offsets checked in 8006DDBC-8006E244 and cache reader80035D4C.
 * [I] Padding describes uninterpreted storage, not historical declarations. */
typedef struct bResourceLoadRequestView {
    s32 fileId;
    void *fileData;
    char fileName[0x10];
    u32 resourceId;
} bResourceLoadRequestView;

typedef struct bResourceLoadWorkView {
    u8 unk0[4];
    bResourceLoadRequestView *requests;
    void *loadRequest;
    char fileName[0x80];
    s16 requestIndex;
    u8 unk8E[0x1E];
} bResourceLoadWorkView;

typedef struct bStdCacheLoaderContextView {
    u8 unk0[0x68];
    UnkTask *loaderTask;
    u32 flags;
    u8 unk70[0x98];
    void *cachedEntries[12];
    u32 cachedResourceIds[12];
    u8 unk168[0x68];
} bStdCacheLoaderContextView;

extern bStdCacheLoaderContextView lbl_8030A10C;
extern bResourceLoadRequestView *lbl_80347398;

void bLoadStdCacheTask(UnkTask *);

#endif
