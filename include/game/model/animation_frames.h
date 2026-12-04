#ifndef GAME_MODEL_ANIMATION_FRAMES_H
#define GAME_MODEL_ANIMATION_FRAMES_H

#include "game/graphics/texture_animation.h"

/* [V] Offsets and 0x50/0x14 strides checked in the reference instructions.
 * [I] Original field names and the complete drawing context remain unknown. */
typedef struct animPathColor {
    f32 values[4];
} animPathColor;

typedef struct animPathFrame {
    f32 position[3];
    f32 positionOffset[3];
    f32 scale[3];
    f32 scaleOffset[3];
    animPathColor color;
    animPathColor colorOffset;
} animPathFrame;

typedef struct animPathSequence {
    animPathFrame *frames;
    s32 frameCount;
} animPathSequence;

typedef struct animPathKey {
    f32 position[3];
    f32 scale;
    f32 alpha;
} animPathKey;

typedef struct animPathKeyList {
    s16 keyCount;
    s16 frameCount;
    animPathKey keys[1];
} animPathKeyList;

typedef struct animPathActorView {
    u8 unk0[0x1C];
    f32 color[4];
    u8 unk2C[0x24];
    f32 scale[3];
    u8 unk5C[0x58];
    f32 pivot[3];
} animPathActorView;

void texAnimDrawFrameWithMotion(s32, texAnimBinding *, s16, void *, f32);
void texAnimDrawFrame(s32, texAnimBinding *, s16);
s32 animPathSampleFrameLerp(f32 *, f32 *, f32 *, animPathSequence *, f32);
void animPathDrawFrames(animPathActorView *, animPathSequence *);
void animPathComputeFrameOffsets(animPathSequence *, f32);
void animPathBakeScaleKeys(animPathSequence *, f32 *, s32);
void animPathBakeAlphaKeys(animPathSequence *, f32 *, s32);
s32 animPathBuildFrames(animPathSequence *, animPathKeyList *, s32);
animPathSequence *animPathCreateSequence(animPathKeyList *, s32);

#endif
