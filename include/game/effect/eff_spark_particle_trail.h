#ifndef GAME_EFFECT_EFF_SPARK_PARTICLE_TRAIL_H
#define GAME_EFFECT_EFF_SPARK_PARTICLE_TRAIL_H

#include "game/effect/eff_particle_tasks.h"
#include "game/effect/eff_particle_draw.h"
#include "game/graphics/presentation.h"

/* [V] Offsets, signed loads and strides checked in 800A4924-800A619C.
 * [I] Descriptive names identify the observed uses, not original declarations. */
typedef struct effSparkParticleTrailParameters {
    s32 wordCount;
    u8 pad4[0xC];
    u32 sortDepthMode;
    u8 pad14[0x30];
    s32 attachmentMode;
    u32 useModel;
    s32 blendMode;
    u32 unk50;
    u8 pad54[4];
    f32 motionSpeed;
    u8 pad5C[4];
    u32 loopTexture, groupCount;
    f32 speed, speedVariation;
    u32 enableCustomColor;
    u8 pad74[4];
    u32 fadeFrames, lifetimeFrames, lifetimeVariationFrames, spreadReductionPercent;
    f32 gravityAcceleration;
    u32 ignoreGround, scaleVelocity;
    f32 velocityScaleX, velocityScaleY, velocityScaleZ, randomScaleEndpoint;
    u32 randomizeRotation;
    effParticleDrawAngles initialRotation, rotationStep;
    u8 padC0[0x208];
    u32 red, green, blue;
} effSparkParticleTrailParameters;

typedef struct effSparkParticleTrailConfig {
    u8 pad0[0x10];
    effSparkParticleTrailParameters *parameters;
} effSparkParticleTrailConfig;

typedef struct effSparkParticleTrailGroup {
    u32 unk0;
    s32 inactive, pointCount, lifetimeFrames, fadeFrames, age;
    f32 groundHeight, radius;
    effParticleDrawVector velocity;
    u8 pad2C[0xC];
    f32 gravityVelocity;
    u8 pad3C[0xC];
    u8 alpha, pad49[3];
} effSparkParticleTrailGroup;

/* The drawing helper does not use the timer at +24; its existing particle
 * view leaves those four bytes opaque. This callback reads/writes an s32. */
typedef struct effSparkParticleTrailPoint {
    effParticleDrawVector position;
    effParticleDrawAngles rotation;
    effParticleDrawVector scale;
    s32 textureFrameTimer, textureFrameIndex;
    u8 alpha, pad2D[3];
    f32 motionFrame;
} effSparkParticleTrailPoint;

typedef struct effSparkParticleTrailWork {
    u8 pad0[0x18];
    u32 flags;
    f32 alphaOffset;
    effParticleDrawVector color;
    s32 renderMode;
    u8 pad30[0x20];
    effParticleDrawVector scale;
    u8 pad5C[0x88];
    void *model;
    u8 padE8[0x18];
    effParticleDrawTextureList *texture;
    u8 pad104[0x72];
    u16 drawFlags;
    u8 pad178[0x14];
    f32 motionFrame;
    u8 pad190[0x38];
    effSparkParticleTrailConfig *config;
    u8 pad1CC[0xC];
    EffectScript *script;
    u8 pad1DC[0x10];
    s8 groundId;
    u8 pad1ED[0x19];
    s16 groupCount;
    u8 pad208[4];
    effParticleDrawAngles rotation;
    s32 textureFrameCount;
    u8 opacity, pad21D, red, green, blue, colored, sprite;
    u8 pad223[0xF];
    u16 childCount, trailPointCount;
    u8 pad236[2];
    u16 poolIndex;
    u8 pad23A[0x12];
    effParticleDrawVector position;
    f32 radius;
    GfxDrawState *renderState;
    effSparkParticleTrailGroup *groups;
    union {
        effSparkParticleTrailPoint *particles;
        EffectPool *pool;
    } storage;
    effSparkParticleTrailPoint *drawPoints;
} effSparkParticleTrailWork;

#ifdef __MWERKS__
typedef char effSparkParticleTrailParametersSize[sizeof(effSparkParticleTrailParameters) == 0x2D4 ? 1 : -1];
typedef char effSparkParticleTrailGroupSize[sizeof(effSparkParticleTrailGroup) == 0x4C ? 1 : -1];
typedef char effSparkParticleTrailPointSize[sizeof(effSparkParticleTrailPoint) == 0x34 ? 1 : -1];
typedef char effSparkParticleTrailWorkSize[sizeof(effSparkParticleTrailWork) == 0x26C ? 1 : -1];
#endif

void effSparkParticleTrailTask(EffectTask *);

#endif
