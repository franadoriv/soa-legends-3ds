#ifndef GAME_SHOP_WSHOP_BOUNTY_POSTER_H
#define GAME_SHOP_WSHOP_BOUNTY_POSTER_H

#include "types.h"

/* [V] wshopDrawBountyNameAndReward loads signed status bytes at 0x64 + the signed index. */
typedef struct wshopBountyProgressView {
    u8 unk0[0x64];
    s8 bountyStatuses[8];
} wshopBountyProgressView;

void wshopDrawBountyNameAndReward(s16, s16, s16, s16, s32);

#endif
