#ifndef GAME_BATTLE_B_MODE_H
#define GAME_BATTLE_B_MODE_H

#include "game/task.h"

/* [V] Entry points and argument registers checked in GEAE8P assembly.
 * [I] Ground-battle mode names describe the source control flow. */
void bUpdateRetryPrompt(void);
void bDrawRetrySelectionHighlight(f32, f32);
void bRootTaskUpdate(UnkTask *);
void bFinishMode(void);
void bUpdateMode(void);

#endif
