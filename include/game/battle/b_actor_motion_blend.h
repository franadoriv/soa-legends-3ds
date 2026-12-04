#ifndef GAME_BATTLE_B_ACTOR_MOTION_BLEND_H
#define GAME_BATTLE_B_ACTOR_MOTION_BLEND_H

#include "game/task.h"
#include "game/model/motion_keyframe_reader.h"

typedef motionTrack motionBlendTrack;
typedef union motionTransformSample {
    motionKeyValue value;
    f32 floatComponents[3];
    s32 angleComponents[3];
} motionTransformSample;
typedef struct motionBlendRotationKey {
    u32 frame;
    motionTransformSample value;
} motionBlendRotationKey;

/* [V] Four complete functions establish the descriptor/bitset/work accesses.
 * [I] Historical types and uninterpreted padding remain unknown. */
typedef struct bActorRotationBlendState {
    u8 unk0[0x74];
    motionBlendTrack *sourceTrack;
    motionBlendTrack *targetTrack;
    f32 sourceFrame;
    f32 targetFrame;
    u8 unk84[0x10];
    u32 ownedRotationKeys[15];
    motionBlendTrack adjustedTargetTrack;
    u8 unkDC[0x78];
    void *modelNodes;
} bActorRotationBlendState;
typedef struct bActorRotationBlendWork {
    u8 unk0[0x14];
    s16 nodeCount;
    u8 unk16[0x36];
    bActorRotationBlendState *actor;
} bActorRotationBlendWork;

void bActorFreeMotionBlendRotationKeys(UnkTask *);
void motionCopyTrackChannels(motionBlendTrack *, motionBlendTrack *, s16);
void motionUnwrapRotationBlend(UnkTask *);
u32 animSampleJointTransform(void *, motionBlendTrack *, motionTransformSample *,
    motionTransformSample *, motionTransformSample *, s16, f32);

#endif
