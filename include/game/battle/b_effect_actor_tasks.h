#ifndef GAME_BATTLE_B_EFFECT_ACTOR_TASKS_H
#define GAME_BATTLE_B_EFFECT_ACTOR_TASKS_H

#include "game/task.h"

/* [V] Callbacks use task +0x19 as a byte state and +0x24 as work.
 * [I] Work layouts remain offset-based until the shared engine types are known. */
typedef struct bEffectVector3 { f32 x, y, z; } bEffectVector3;
typedef struct bEffectAngles3 { s32 x, y, z; } bEffectAngles3;

typedef struct bEffectRandomActorPlacementParams {
    u8 unk0[0x10];
    u16 mode, positionCount;
    bEffectVector3 positions[4];
    f32 firstYawDegrees;
} bEffectRandomActorPlacementParams;

void bEffectSameSideOriginArrangementTask(UnkTask *);
void bEffectSmokeSpriteParticleTask(UnkTask *);
void bEffectSmokeSpriteEmitterTask(UnkTask *);
s32 bEffectTryPreloadTargetResources(UnkTask *);
void bEffectPreloadTargetResourcesTask(UnkTask *);
void bEffectCallActorTask(UnkTask *);
void bEffectPlacedModelOrSpriteTask(UnkTask *);
void bEffectActorNodeUvScrollTask(UnkTask *);
void bEffectSpinningModelParticleTask(UnkTask *);
void bEffectActorIdMotionBindTask(UnkTask *);
void bEffectActorMaterialAlphaTask(UnkTask *);
void bEffectActorTextureCopyFadeTask(UnkTask *);
void bEffectScreenBlurTask(UnkTask *);
void bEffectResourceMotionPauseTask(UnkTask *);
void bEffectTargetMotionBindTask(UnkTask *);
void bEffectDampedCameraShakeTask(UnkTask *);
void bEffectIdleMotionOverrideTask(UnkTask *);
void bEffectRandomActorPlacementTask(UnkTask *);
void bEffectPreparedActorStreamTask(UnkTask *);
void bEffectArrangeActorsInRingTask(UnkTask *);
void bActorCheckInputModelNodeHide(u8);
void fn_8005CBA4(UnkTask *);

#endif
