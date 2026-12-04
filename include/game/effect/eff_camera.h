#ifndef GAME_EFFECT_EFF_CAMERA_H
#define GAME_EFFECT_EFF_CAMERA_H

#include "game/task.h"

/* [V] Field offsets and access widths checked against eff_camera.
 * [I] Partial views; original names and complete extents are unknown. */
typedef struct effCameraParameters {
    u32 wordCount;
    u8 unk4[0x20];
    f32 motionSpeed;
    u32 restoreDelayFrames;
} effCameraParameters;

typedef struct effCameraMotion {
    u32 unk0;
    u32 frameCount;
} effCameraMotion;

typedef struct effCameraMotionTable {
    s32 count;
    effCameraMotion *positionMotion;
    effCameraMotion *targetMotion;
} effCameraMotionTable;

typedef struct effCameraResource {
    u8 unk0[0x10];
    effCameraParameters *parameters;
    u8 unk14[8];
    effCameraMotionTable *motions;
} effCameraResource;

typedef struct effCameraWork {
    u8 unk0[0x170];
    u16 playbackState;
    u8 unk172[8];
    u16 objectId;
    u8 unk17C[0x4C];
    effCameraResource *resource;
    u8 unk1CC[0x2F];
    s8 cycleComplete;
    u8 unk1FC[0x50];
    f32 framesRemaining;
    u8 unk250[0x1C];
    u8 unk26C;
} effCameraWork;

void eff_camera(UnkTask *task);

#endif
