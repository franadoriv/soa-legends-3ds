#ifndef GAME_EFFECT_ACTOR_BURST_AND_SHIP_PROJECTILES_H
#define GAME_EFFECT_ACTOR_BURST_AND_SHIP_PROJECTILES_H

#include "game/task.h"

/* [V] Layouts, access widths and strides checked in 8011F000-80122768.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct effBurstVec3 { f32 x, y, z; } effBurstVec3;
typedef struct effBurstAngles { s32 x, y, z; } effBurstAngles;
typedef struct effBurstPose {
    effBurstVec3 position;
    effBurstAngles rotation;
    effBurstVec3 scale;
} effBurstPose;
typedef union effBurstColor { u32 word; u8 bytes[4]; } effBurstColor;
typedef struct effBurstVertex { effBurstVec3 position; u32 color; } effBurstVertex;
typedef struct effBurstQuad { effBurstVertex vertices[4]; } effBurstQuad;
typedef struct effBurstParticle {
    effBurstVec3 position, motionVector;
    f32 fadeProgress;
    effBurstVec3 velocity;
    s32 startDelay;
    s32 rotation[3], wobblePhases[6];
    f32 size;
    effBurstColor color;
} effBurstParticle;
typedef struct sbTamaActorWork sbTamaActorWork;
typedef struct effBurstState {
    u32 flags;
    s32 mode, age, unkC, scaleFrame, wobbleAge, particleFrame;
    effBurstQuad *quads;
    effBurstParticle *particles;
    s32 particleCount;
    f32 *growthCurve;
    effBurstVec3 scale;
    s32 wobblePeriod, periodReduction;
    sbTamaActorWork *actor;
} effBurstState;
typedef struct sbTamaHitEntry { u32 unk0, unk4, unk8, unkC; s32 hit, completedCount, remainingCount; } sbTamaHitEntry;
typedef struct sbTamaHitPacket { u8 unk0[0x10]; UnkTask *targetTask; sbTamaHitEntry entries[4]; } sbTamaHitPacket;
typedef struct sbTamaActorParameters { u8 unk0[0x3C]; s32 shipKind; } sbTamaActorParameters;
typedef struct sbTamaActorResource { u8 unk0[0x10]; sbTamaActorParameters *parameters; } sbTamaActorResource;
typedef struct sbTamaActorRoot {
    u32 unk0;
    UnkTask *task;
    sbTamaActorWork *actor;
    u8 unkC[0x194];
    s32 unk1A0;
} sbTamaActorRoot;
typedef struct sbTamaHitFace { f32 positiveY, negativeY, sideExtentA, sideExtentB; } sbTamaHitFace;
typedef struct sbTamaHitBounds {
    f32 positiveZ, negativeZ, positiveX, negativeX, centerY;
    sbTamaHitFace faces[4];
} sbTamaHitBounds;
typedef struct sbTama00State {
    u32 flags;
    s32 frame, flightFrames, targetSide, hitFace;
    u16 projectileTaskId, impactTaskId;
    effBurstVec3 startPosition;
    effBurstPose targetPose;
    effBurstVec3 impactOffset;
    sbTamaHitFace *face;
    sbTamaHitBounds *bounds;
    sbTamaActorWork *targetShip;
    sbTamaHitEntry *hitEntry;
    s32 *shipKind;
    sbTamaActorWork *projectile, *impact, *owner;
    u8 unk74[8];
} sbTama00State;
typedef struct sbTama01State {
    u32 flags;
    s32 frame, flightFrames, targetSide, hitFace;
    effBurstVec3 startPosition, impactOffset;
    effBurstVec3 *impactPosition;
    void *unk30;
    u8 unk34[4];
    effBurstPose targetPose;
    sbTamaHitFace *face;
    sbTamaHitBounds *bounds;
    u16 projectileTaskId, impactTaskId;
    sbTamaActorWork *targetShip, *projectile, *impact;
    sbTamaHitEntry *hitEntry;
    s32 *shipKind;
    sbTamaActorWork *owner;
    u8 unk80[4];
} sbTama01State;
struct sbTamaActorWork {
    u8 unk0[0x1C];
    f32 unk1C;
    u8 unk20[0x18];
    effBurstVec3 position;
    effBurstAngles rotation;
    effBurstVec3 scale;
    u8 unk5C[0x10C];
    s16 burstPhase;
    u8 unk16A[0x10];
    u16 actorId;
    u8 unk17C[4];
    s32 delayFrames;
    u8 unk184[0x44];
    sbTamaActorResource *resource;
    u8 unk1CC[0xC];
    sbTamaActorRoot *root;
    u8 unk1DC[8];
    sbTamaHitPacket *hitPacket;
    u8 unk1E8[4];
    s8 shotRequested, hitEntryIndex, suppressProjectile, flightComplete, suppressImpact, targetSide;
    u8 unk1F2[8], startPending, resetPending;
    u8 unk1FC[0xC];
    s16 resumeBurstPhase;
    u8 unk20A[0x22];
    u16 projectileTaskId, impactTaskId;
    u8 unk230[0x2C];
    union { effBurstState *effect; sbTama00State *action; sbTama01State *actionB; void *pointer; } state;
    u8 unk260[0xC], unk26C, unk26D[3];
};
typedef struct effBurstRequest { u8 unk0[0x1C]; effBurstState *effect; } effBurstRequest;

#ifdef __MWERKS__
typedef char sbTamaActorWorkSize[sizeof(sbTamaActorWork) == 0x270 ? 1 : -1];
typedef char effBurstStateSize[sizeof(effBurstState) == 0x44 ? 1 : -1];
typedef char effBurstParticleSize[sizeof(effBurstParticle) == 0x58 ? 1 : -1];
typedef char effBurstQuadSize[sizeof(effBurstQuad) == 0x40 ? 1 : -1];
typedef char sbTama00StateSize[sizeof(sbTama00State) == 0x7C ? 1 : -1];
typedef char sbTama01StateSize[sizeof(sbTama01State) == 0x84 ? 1 : -1];
typedef char sbTamaHitBoundsSize[sizeof(sbTamaHitBounds) == 0x54 ? 1 : -1];
#endif

s32 scptCmdActorParticleBurst(sbTamaActorWork *, effBurstRequest *);
void effUpdateBurstScaleWobble(effBurstState *);
void effUpdateBurstScaleGrowth(effBurstState *);
void effUpdateQuadParticleWobble(effBurstState *);
void effectUpdateParticleQuads(effBurstState *);
void effectInitRandomQuadParticles(effBurstState *);
void effectRotateQuadsAroundParticleCenters(effBurstState *);
void particleBuildStreakQuad(effBurstVec3 *, effBurstVec3 *, effBurstQuad *, u32 *, f32);
void effAdvanceBurstParticles(effBurstState *);
void effUpdateBurstStreakQuads(effBurstState *);
void effInitBurstParticles(effBurstState *);
void effUpdateAndDrawBurstStreaks(effBurstState *);
void vecLerp(effBurstVec3 *, effBurstVec3 *, effBurstVec3 *, f32);
void sb_tama00(UnkTask *);
void sbTama00PlaceImpact(sbTama00State *, sbTamaActorWork *);
s32 sbTama00NoopCallback(void);
void sbTama00InitFlight(sbTama00State *, sbTamaActorWork *);
s32 sbTama00UpdateFlight(sbTamaActorWork *);
void sb_tama01(UnkTask *);
s32 sbTama01NoopCallback(void);
void sbTama01PlaceImpact(sbTama01State *, sbTamaActorWork *);
void sbTama01SetRaisedStart(sbTama01State *, sbTamaActorWork *);
void sbTama01InitFlight(sbTama01State *, sbTamaActorWork *);
s32 sbTama01UpdateFlight(sbTamaActorWork *);

#endif
