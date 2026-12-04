#ifndef GAME_BATTLE_B_MLD_RESOURCE_INIT_H
#define GAME_BATTLE_B_MLD_RESOURCE_INIT_H

#include "game/battle/b_mld_resource_cleanup.h"
#include "game/model/mld_resource_acquire.h"

/* [V] Typed views follow accesses in 8006EB04-8006EDA0.
 * [I] Padding represents fields not interpreted by these functions. */
typedef struct bResourceFileRequestView {
    s32 fileId;
    void *fileData;
    char fileName[0x10];
    u32 resourceId;
} bResourceFileRequestView;

typedef struct bMldLoadContextView {
    u32 unk0;
    u8 unk4[0xF4];
    void *pendingMldData;
    u8 unkFC[0xD4];
} bMldLoadContextView;

extern bMldLoadContextView lbl_8030A10C;
extern bResourceFileRequestView *lbl_80347398;

void bInitMldResourceStorage(void);

#endif
