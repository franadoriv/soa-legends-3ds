#ifndef GAME_EFFECT_EFF_SHIELD_RING_MESH_H
#define GAME_EFFECT_EFF_SHIELD_RING_MESH_H

#include "game/effect/eff_screen_sprite_shield.h"

/* [V] Field widths checked against 800B45D4. [I] Partial parameter view. */
typedef struct effShieldMeshParameters {
    u8 unknown0[0x48];
    f32 radius;
    s32 halfPolarDivisions, requestedRingCount;
    u32 firstRed, firstGreen, firstBlue, secondRed, secondGreen, secondBlue, firstPulseAlpha, secondPulseAlpha, pulseHalfPeriod;
    u32 useAlternateDrawMode, holdFrames, assembleEnabled, disperseMode;
    f32 verticalSpeedMax, verticalSpeedMin, verticalAcceleration;
    u32 accelerationFrames;
    s32 rotationSpeedXRange, rotationSpeedYRange, rotationSpeedZRange;
    u32 disperseInterval, disperseNodesPerStep;
    s32 disperseDelayFrames, disperseScaleFrames;
    u32 assembleRotationSpace;
    s32 assembleScaleFrames;
    u32 assembleInterval, assembleNodesPerStep, assembleBlendFrames, assembleFinishFrames, keepBlendAlpha;
    f32 assembleStartScale;
    u32 assembleRotationDegrees;
    f32 assembleOffsetRange;
} effShieldMeshParameters;

/* [V] The shared effShieldEffect leaves these two float fields opaque. */
typedef union effShieldMeshEffect {
    effShieldEffect common;
    struct { u8 unknown0[0x1C]; f32 radius, height; } geometry;
} effShieldMeshEffect;

#ifdef __MWERKS__
typedef char effShieldMeshParametersSize[sizeof(effShieldMeshParameters) == 0xDC ? 1 : -1];
typedef char effShieldMeshEffectSize[sizeof(effShieldMeshEffect) == 0x114 ? 1 : -1];
#endif

void effShieldInitRingMesh(BWork *, effShieldEffect *);

#endif
