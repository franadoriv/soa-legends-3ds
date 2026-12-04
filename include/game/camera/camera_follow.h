#ifndef GAME_CAMERA_CAMERA_FOLLOW_H
#define GAME_CAMERA_CAMERA_FOLLOW_H
#include "game/camera/camera_control.h"

/* [V] Original cameraInitFirstPersonMode SDA21 loads; values checked in main.dol. */
__declspec(section ".sdata2") extern const f32 lbl_80348B58;
__declspec(section ".sdata2") extern const f32 lbl_80348BC8;
__declspec(section ".sdata2") extern const f32 lbl_80348B84;
__declspec(section ".sdata2") extern const f32 lbl_80348BA4;
/* [V] cameraUpdateAdjustedPitch loads these original literals; types and values checked in main.dol. */
__declspec(section ".sdata2") extern const f32 lbl_80348BB4;
__declspec(section ".sdata2") extern const f64 lbl_80348BB8;
__declspec(section ".sdata2") extern const f32 lbl_80348B94;
/* [V] cameraFindFloorBoundaryEdge SDA21 loads; main.dol contains 1.0f and 6.0f. */
__declspec(section ".sdata2") extern const f32 lbl_80348B80;
__declspec(section ".sdata2") extern const f32 lbl_80348B8C;
#endif
