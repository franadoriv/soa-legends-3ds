#ifndef GAME_CAMERA_CAMERA_UPDATE_H
#define GAME_CAMERA_CAMERA_UPDATE_H

#include "game/camera/camera_request.h"

/* [V] 803118AC is 0x30 bytes; distance/width are accessed at 0x18/0x28. */
typedef struct cameraProjectionParams {
    f32 scaleXY[2], centerX, centerY, inverseScaleXY[2], distance;
    f32 aspectFactors[3], width, height;
} cameraProjectionParams;

s32 cameraUpdateFromMode(void);

#endif
