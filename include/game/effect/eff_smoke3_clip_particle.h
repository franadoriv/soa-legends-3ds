#ifndef GAME_EFFECT_EFF_SMOKE3_CLIP_PARTICLE_H
#define GAME_EFFECT_EFF_SMOKE3_CLIP_PARTICLE_H

#include "game/effect/eff_model.h"

/* [V] 800B9228 reads the float at +18 of the shared projection state. */
typedef struct EffectProjectionState {
    u8 unknown0[0x18];
    f32 distance;
} EffectProjectionState;

#ifdef __MWERKS__
typedef char EffectProjectionStateSize[sizeof(EffectProjectionState) == 0x1C ? 1 : -1];
#endif

void effSmoke3ClipParticleTask(EffectTask *);

#endif
