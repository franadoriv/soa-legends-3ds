#ifndef GAME_BATTLE_B_ACTION_BANNER_H
#define GAME_BATTLE_B_ACTION_BANNER_H

#include "types.h"

/* [V] Field widths and the 16-byte action stride follow the reference.
 * [I] The historical names and full display allocation remain unknown. */
typedef struct bActionBannerActionView {
    s32 commandKind;
    s8 targetSlot;
    u8 unk5;
    s16 actionId;
    s8 hitResult;
    u8 unk9[7];
} bActionBannerActionView;

typedef struct bActionBannerDisplay {
    s16 state, unk2, commandKind, actionId, failureDelayFrames;
    u8 useSpiritGaugeTiming;
    s8 text[19];
} bActionBannerDisplay;

typedef struct bActionBannerSkillOrItemNameView {
    s8 name[36];
} bActionBannerSkillOrItemNameView;

typedef struct bActionBannerAbilityNameView {
    s8 name[48];
} bActionBannerAbilityNameView;

bActionBannerDisplay *battleUpdateActionBanner(void);
void bSetActionBannerCommandText(s32, s32, s32);
void bSetActionBannerTextCentered(s8 *);

#endif
