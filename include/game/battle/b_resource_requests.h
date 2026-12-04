#ifndef GAME_BATTLE_B_RESOURCE_REQUESTS_H
#define GAME_BATTLE_B_RESOURCE_REQUESTS_H

#include "game/battle/b_mlk_loader.h"
#include "game/model/mld_model_roots.h"

void bAddUniqueNamedFileRequest(bResourceFileRequest *, char *, u32);
mldResource *bFindLoadedMldById(s32);
s32 bIsMldLoadedByName(char *);

#endif
