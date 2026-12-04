#ifndef GAME_BATTLE_B_LIGHT_SCENE_CONTROL_H
#define GAME_BATTLE_B_LIGHT_SCENE_CONTROL_H

#include "game/battle/b_light_scene_control_task.h"

/* [V] bLightApplySceneControl disassembly reloads each shared bound before its comparison. */
extern const volatile f32 lbl_803489B8;
extern const volatile f32 lbl_803489BC;

void bLightApplySceneControl(bSceneControlParams *);

#endif
