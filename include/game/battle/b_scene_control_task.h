#ifndef GAME_BATTLE_B_SCENE_CONTROL_TASK_H
#define GAME_BATTLE_B_SCENE_CONTROL_TASK_H

#include "game/battle/b_scene_control_requests.h"

extern UnkTaskCallback bSceneControlTaskCallbacks[6];

s32 bSceneControlCreateTask(s16, UnkTask **, bSceneControlRequest *, void *);

#endif
