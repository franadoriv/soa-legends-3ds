#ifndef GAME_BATTLE_B_MLK_TAIL_LOADER_H
#define GAME_BATTLE_B_MLK_TAIL_LOADER_H

#include "game/battle/b_mlk_entry_validation.h"

s32 bLoadMlkTailBatch(bMlkPackage *package, s16 *processedEntryCount, s32 entryIndexSpan,
                bMlkPackage **resizedPackage);

#endif
