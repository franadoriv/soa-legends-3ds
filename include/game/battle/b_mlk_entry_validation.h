#ifndef GAME_BATTLE_B_MLK_ENTRY_VALIDATION_H
#define GAME_BATTLE_B_MLK_ENTRY_VALIDATION_H

#include "game/battle/b_mlk_loader.h"

s32 bLoadMlkTailBatch(bMlkPackage *, s16 *, s32, bMlkPackage **);
s32 bMlkHasUniqueResourceIds(bMlkPackage *);

#endif
