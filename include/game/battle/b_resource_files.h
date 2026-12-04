#ifndef GAME_BATTLE_B_RESOURCE_FILES_H
#define GAME_BATTLE_B_RESOURCE_FILES_H

#include "game/battle/b_mld_resource_cleanup.h"
#include "game/battle/b_mlk_loader.h"

s32 bRetainMldFileId(s32);
s32 bShouldKeepMldFileId(s32);
bMlkPackage *bFindPreloadedFileByName(char *);

#endif
