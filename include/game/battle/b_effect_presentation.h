#ifndef GAME_BATTLE_B_EFFECT_PRESENTATION_H
#define GAME_BATTLE_B_EFFECT_PRESENTATION_H

#include "game/task.h"

/* [V] bEffectActorNodeTransparencyTask uses this 0x14-byte prefix; allocation and other fields are
 * caller-owned. [I] The unused unk2 field retains its offset name. */
typedef struct bEffectActorNodeTransparencyWork {
    s16 frame, unk2;
    UnkTask *owner;
    void *savedColors;
    s16 diffuseColorCount, ambientColorCount;
    void *request;
} bEffectActorNodeTransparencyWork;

/* [V] Callback and helper argument use checked in 8005CCB0-800608C8.
 * [I] Unnamed records retain byte-offset access in the implementation. */
void bEffectTimedScreenFadeTask(UnkTask *);
void bCameraTimedRequestShotTask(UnkTask *);
void bCameraUpdateRequestOrbitShot(void *);
void bCameraUpdateRequestPointPairShot(void *);
void bEffectActorDrawOverrideTask(UnkTask *);
void bEffectDrawActorMotionOverride(void *);
void bEffectScreenCaptureTransformTask(UnkTask *);
void bEffectRumbleTask(UnkTask *);
void bEffectHighShadowTask(UnkTask *);
void bEffectTimedModelOrSpriteTask(UnkTask *);
void bEffectActorGeometryOverrideTask(UnkTask *);
void bEffectStageLightSequenceTask(UnkTask *);
void bEffectArrangeActorsInOriginRingTask(UnkTask *);
void bEffectActorNodeTransparencyTask(UnkTask *);

#endif
