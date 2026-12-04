#ifndef GAME_BATTLE_B_MLD_RESOURCE_RELEASE_H
#define GAME_BATTLE_B_MLD_RESOURCE_RELEASE_H

#include "game/model/mld_model_roots.h"

typedef struct bMldResourceContextView {
    u32 unk0;
    u8 unk4[0x1CC];
} bMldResourceContextView;

extern bMldResourceContextView lbl_8030A10C;

s32 bReleaseMldResource(mldResource *, s32);
void bDestroyMldResource(mldResource *, s32);

#endif
