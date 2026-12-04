#ifndef GAME_BATTLE_B_SCENE_CONTROL_REQUESTS_H
#define GAME_BATTLE_B_SCENE_CONTROL_REQUESTS_H

#include "game/battle/b_light_scene_control_task.h"

typedef struct bSceneControlRequest {
    bSceneControlParams control;
    void *unk64;
} bSceneControlRequest;

s32 bSceneControlSpawnRequestTasks(bSceneControlRequest *);

#endif
