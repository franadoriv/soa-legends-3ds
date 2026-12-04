#ifndef GAME_BATTLE_B_RESOURCE_LOAD_START_H
#define GAME_BATTLE_B_RESOURCE_LOAD_START_H

#include "game/battle/b_mlk_loader.h"

s32 bTryStartStdCacheLoad(void);
s32 bTryStartResourceRequestLoad(void);
s32 bTryStartActionMlkLoad(UnkTask *, s32, s32);

#endif
