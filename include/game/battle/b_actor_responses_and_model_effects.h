#ifndef GAME_BATTLE_B_ACTOR_RESPONSES_AND_MODEL_EFFECTS_H
#define GAME_BATTLE_B_ACTOR_RESPONSES_AND_MODEL_EFFECTS_H

#include "types.h"
#include "game/task.h"

/* [V] Access widths/layouts checked in 8008DEEC-8008F084.
 * [I] Names and opaque regions describe observed uses, not original types. */
typedef struct bModelEffectVec3 {
    f32 x, y, z;
} bModelEffectVec3;

typedef struct bModelEffectAngles3 {
    s32 x, y, z;
} bModelEffectAngles3;

typedef struct bResponseActorStatsView {
    u8 pad0[0x1C];
    u32 statusFlags;
    u8 pad20[0x8E];
    s16 attributes;
} bResponseActorStatsView;

typedef struct bResponseActionWorkView {
    s16 actorSlot;
    u8 pad2[6];
    bResponseActorStatsView *actorStats;
    u8 padC[4];
    UnkTaskCallback savedCallback;
} bResponseActionWorkView;

typedef struct bModelEffectActorRenderView {
    u8 actorSlot;
    u8 pad1[0x5B];
    void *motion;
    u8 pad60[8];
    f32 motionFrame;
    u8 pad6C[0x80];
    u32 actionFlags, motionFlags;
    u8 padF4[0x60];
    void *modelRoot;
    u8 pad158[0xC];
    f32 alphaOffset;
    u8 pad168[0x2C];
    s32 fogEnabled;
    u32 fogColor;
    f32 fogDistanceScale;
    u8 pad1A0[0x5C];
    f32 *drawMatrix;
} bModelEffectActorRenderView;

typedef struct bModelEffectOwnerWorkView {
    u8 pad0[0x14];
    s16 modelNodeCount;
    u8 pad16[6];
    bModelEffectVec3 position;
    bModelEffectAngles3 rotation;
    u8 pad34[0x18];
    bModelEffectActorRenderView *render;
} bModelEffectOwnerWorkView;

typedef struct bModelEffectObject {
    void *modelNode;
    u8 pad4[4];
    void *textureList;
    u8 padC[0x10];
    bModelEffectVec3 position;
    bModelEffectAngles3 rotation;
    bModelEffectVec3 scale;
    u8 pad40[4];
    u8 drawMode;
    u8 pad45[7];
} bModelEffectObject;

typedef struct bModelEffectDrawState {
    u32 flags;
    u8 pad4[4];
    u32 attributeOrMask;
    f32 alphaOffset;
    u8 pad10[0x18];
} bModelEffectDrawState;

typedef struct bModelEffectPartMotionParams {
    u8 pad0[0x10];
    s16 partIndex, delayFrames;
    bModelEffectVec3 launchVelocityScale;
} bModelEffectPartMotionParams;

typedef struct bModelEffectShrinkFadeWork {
    UnkTask *owner;
    bModelEffectPartMotionParams *params;
    bModelEffectObject object;
    f32 nodeMatrix[16];
    void *motion;
    u8 renderParameters[0x30];
    s32 fogEnabled;
    u32 fogColor;
    f32 fogDistanceScale;
    bModelEffectDrawState drawState;
    s16 elapsedFrames, motionFrame;
} bModelEffectShrinkFadeWork;

typedef struct bModelEffectPartBounceWork {
    UnkTask *owner;
    bModelEffectPartMotionParams *params;
    bModelEffectObject object;
    f32 nodeMatrix[16];
    u8 renderParameters[0x30];
    s32 fogEnabled;
    u32 fogColor;
    f32 fogDistanceScale;
    bModelEffectDrawState drawState;
    bModelEffectVec3 velocity, bounceVelocity;
    s16 elapsedFrames, bounceCount;
} bModelEffectPartBounceWork;

typedef struct bModelEffectTargetFadeParams {
    u8 pad0[0x10];
    s16 fadeOutStartFrame, fadeOutEndFrame, targetHoldEndFrame, targetFadeInEndFrame, targetPauseEndFrame;
    s16 returnFadeOutStartFrame, returnFadeOutEndFrame, returnFadeInStartFrame, returnFadeInEndFrame;
} bModelEffectTargetFadeParams;

typedef struct bModelEffectTargetFadeWork {
    UnkTask *owner;
    bModelEffectTargetFadeParams *params;
    bModelEffectVec3 originalPosition, targetPosition;
    s16 elapsedFrames;
    u8 pad22[2];
    f32 *targetMatrix;
} bModelEffectTargetFadeWork;

typedef char bModelEffectObjectSizeCheck[sizeof(bModelEffectObject) == 0x4C ? 1 : -1];
typedef char bModelEffectShrinkFadeSizeCheck[sizeof(bModelEffectShrinkFadeWork) == 0x100 ? 1 : -1];
typedef char bModelEffectPartBounceSizeCheck[sizeof(bModelEffectPartBounceWork) == 0x114 ? 1 : -1];
typedef char bModelEffectTargetFadeSizeCheck[sizeof(bModelEffectTargetFadeWork) == 0x28 ? 1 : -1];

void bActorSelectActionResponse(UnkTask *);
void bActorSetOtherResumeTargetCallbacks(s32);
void bActorQueueOtherActionResponses(s32);
void effShrinkFadeTask(UnkTask *);
void bEffectDetachedPartBounceTask(UnkTask *);
void bEffectTargetFadeSequenceTask(UnkTask *);

#endif
