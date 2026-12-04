#ifndef GAME_SHIP_BATTLE_SB_CAMERA_MOTION_POSE_H
#define GAME_SHIP_BATTLE_SB_CAMERA_MOTION_POSE_H

#include "game/ship_battle/sb_camera_motion.h"
#include "game/ship_battle/sb_trajectory.h"

/* [V] Three angle words and one alignment word at 802B3B28-802B3B38. */
typedef struct sbCameraRotationInitializer {
    sbAngles angles;
    s32 unkC;
} sbCameraRotationInitializer;

extern const sbCameraRotationInitializer sbCameraZeroRotation;

#endif
