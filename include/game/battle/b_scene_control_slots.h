#ifndef GAME_BATTLE_B_SCENE_CONTROL_SLOTS_H
#define GAME_BATTLE_B_SCENE_CONTROL_SLOTS_H

#include "game/battle/b_light_scene_control_task.h"

s32 bSceneControlReleaseTaskSlot(UnkTask *);
s32 bSceneControlIsSlotFree(s16);
void bSceneControlSetPauseState(s16, u32);
u32 bSceneControlGetPauseState(s16);
bSceneControlParams *bSceneControlGetParams(s16);

#endif
