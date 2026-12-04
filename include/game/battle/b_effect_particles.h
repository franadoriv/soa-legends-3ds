#ifndef GAME_BATTLE_B_EFFECT_PARTICLES_H
#define GAME_BATTLE_B_EFFECT_PARTICLES_H

#include "game/task.h"

/* [V] Table entries are two signed halfwords, read at a four-byte stride.
 * [I] The source types and historical names remain unknown. */
typedef struct bEffectFrameDuration { s16 frameIndex, duration; } bEffectFrameDuration;

void bEffectApplyDrawState(void *, u32, u8 *, f32);
void bEffectFreePlacementMatrix(u32, UnkTask *, s16, void **);
void bEffectCreatePlacementMatrix(u32, UnkTask *, s16, void **);
void bEffectFreeNodeMatrix(void *, s16, void **);
void bEffectAllocNodeMatrix(void *, s16, void **);
s16 animLookupFrameIndex(s16, bEffectFrameDuration *, s16, s16);
void bEffectSpawnParticleTrail(void *, s16);
void bEffectSmokeRingTask(UnkTask *);
void bEffectTargetSpriteEmitterTask(UnkTask *);
void bEffectTargetSpriteParticleTask(UnkTask *);
void bEffectTargetModelEmitterTask(UnkTask *);
void bEffectFadeModelTask(UnkTask *);
void bEffectSmokeBurstTask(UnkTask *);
void bEffectSmokeBurstParticleTask(UnkTask *);
void bEffectSetCommandTask(UnkTask *);
void bEffectSparkEmitterTask(UnkTask *);
void bEffectPolygonFragmentTask(UnkTask *);
void bEffectParticleTask(UnkTask *);
void bEffectUpCircleExTask(UnkTask *);
void bEffectUpCircleTask(UnkTask *);
void bEffectUpSmokeParticleTask(UnkTask *);
void bEffectMoveModelTask(UnkTask *);
void bEffectPutModelExTask(UnkTask *);
void bEffectPutModelTask(UnkTask *);

#endif
