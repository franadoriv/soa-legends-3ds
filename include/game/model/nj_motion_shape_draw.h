#ifndef GAME_MODEL_NJ_MOTION_SHAPE_DRAW_H
#define GAME_MODEL_NJ_MOTION_SHAPE_DRAW_H

#include "types.h"

/* [V] The wrappers forward r3-r5 and f1, install one callback in r6, and
 * leave the callee's r3 result intact. Relevant rendering callees were read.
 * [I] The opaque names describe observed roles, not historical declarations. */
typedef struct njDrawNode njDrawNode;
typedef struct njSkeletalAnimationInput njSkeletalAnimationInput;
typedef struct njShapeAnimationInput njShapeAnimationInput;
typedef s32 (*njModelDrawCallback)(njDrawNode *);

u32 njDrawMotionShapeLinksMode4(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeMode4(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeLinksMode2(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeMode2(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeLinksMode0(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeMode0(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeLinksMode1(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);
u32 njDrawMotionShapeMode1(njDrawNode *, njSkeletalAnimationInput *, njShapeAnimationInput *, f32);

#endif
