#include "game/effect/actor_burst_and_ship_projectiles.h"
#include "game/memory.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

typedef struct effBurstDrawState { u8 unk0[0x1C]; s32 sourceBlend, destinationBlend; u8 unk24[4]; } effBurstDrawState;
typedef struct sbTamaProjection { u8 unk0[0xC]; f32 viewHeight; u8 unk10[8]; f32 projectionScale; u8 unk1C[4]; f32 projectionDistance; } sbTamaProjection;
typedef struct effBurstVertexColors { u32 vertices[4]; } effBurstVertexColors;
extern sbTamaProjection lbl_80345878;
extern s32 rand(void);
extern void *memset(void *, s32, u32);
extern f64 __fabs(f64);
extern f32 njCos(s32);
extern f32 njSin(s32);
extern f32 fn_80291A5C(f32);
extern void bsplineEvalScalar(f32 *, s32, s32, f32 *, f32);
extern void drawStateInitDefault(effBurstDrawState *);
extern s32 drawStatePush(effBurstDrawState *);
extern void drawStatePop(s32);
extern void fn_8028A3E0(s32);
extern void fn_8028A2A8(effBurstQuad *, s32);
extern void fn_8028A2A4(void);
extern void scptTskInit(UnkTask *);
extern void scptTskSetActorCallback(sbTamaActorWork *, s32, s32 (*)(void));
extern void scptTskUpdateActor(sbTamaActorWork *);
extern void scptTskReleaseActor(sbTamaActorWork *);
extern void sbGetShipHitBounds(s32, sbTamaHitBounds *);
extern s32 sbGetTargetHitPoint(s32);
extern s32 sbGetShipHitPlacementMode(s32);
extern void njUnitMatrix(void *);
extern void njTranslate(void *, f32, f32, f32);
extern void njRotateZXY(void *, s32, s32, s32);
extern void njGetTranslation(void *, effBurstVec3 *);
extern void njCalcVector(void *, effBurstVec3 *, effBurstVec3 *);
extern void fn_80291C44(void *);
extern void sbSampleShipTrackPose(effBurstPose *, s32, f32);
extern void sbSampleEnemyTrackPose(effBurstPose *, s32, f32);
extern void directionVectorToAngles(effBurstVec3 *, effBurstAngles *);
extern sbTamaActorWork *taskGetWorkById(u16);
extern void scptRequestTaskOn(u16);
extern void scptRequestTaskOff(u16);
extern f32 vecDistanceWithDeadzone(effBurstVec3 *, effBurstVec3 *);
extern void *shipFindIndexById(u16);
extern void sbSampleShipTrackPathPose(effBurstPose *, void *, f32);
extern void vec3Sub(effBurstVec3 *, effBurstPose *, effBurstVec3 *);
extern void vecAnglesFromDirection(effBurstAngles *, effBurstVec3 *);
extern sbTamaActorWork *scptTskGetControlledActor(sbTamaActorWork *);

/* [V] Curve, color and direction tables checked against their typed consumers. */
const f32 effBurstGrowthCurve[5] = {0, 50, 60, 90, 100};
const f32 effBurstHorizontalWobbleCurve[9] = {-20, -15, 0, 25, 30, 25, 0, -15, -20};
const f32 effBurstVerticalWobbleCurve[9] = {30, 25, 0, -15, -20, -15, 0, 25, 30};
const effBurstVertexColors effBurstStreakColors = {{0x30FFFFFF, 0x30FFFFFF, 0xA0FFFFFF, 0xA0FFFFFF}};
__declspec(section ".rodata") effBurstVec3 effBurstAcceleration[1] = {{0.0f, -0.12f, 0.0f}};
__declspec(section ".rodata") effBurstVec3 effBurstDriftDirection[1] = {{0.0f, 1.0f, 0.0f}};
__declspec(section ".rodata") effBurstVec3 effBurstQuadDrift[1] = {{0.0f, 0.1f, 0.0f}};
const struct { effBurstVec3 velocity; f32 unkC; } effBurstBaseVelocity = {{0.0f, 1.8f, 0.0f}, 0.0f};
__declspec(section ".sdata2") const u32 effBurstDefaultColor = 0xFFFFFFFF;
__declspec(section ".sdata2") const s32 effBurstParticleCount = 250;

#pragma dont_inline on

s32 scptCmdActorParticleBurst(sbTamaActorWork *owner, effBurstRequest *container)
{
    effBurstDrawState state;
    sbTamaActorWork *work = owner->root->actor;
    effBurstState *effect = work->state.effect;
    effBurstQuad *quad;
    effBurstState *created;
    s32 count, i;
    if (work == 0) return 0;
    switch (work->burstPhase) {
    case 0:
        created = container->effect;
        work->state.effect = created;
        created->flags = 0x011E0105;
        created->mode = 2;
        effect = created;
        created->age = 0; created->unkC = 0; created->scaleFrame = 0; created->wobbleAge = 0; created->particleFrame = 0;
        created->particleCount = 250;
        created->growthCurve = (f32 *)effBurstGrowthCurve;
        created->wobblePeriod = 8; created->periodReduction = 0; created->actor = work;
        work->burstPhase = 1;
        work->unk1C = 0.0f;
        /* fall through */
    case 1:
        if (effect != 0) {
            effect->age++;
            if (effect->flags & 1) effUpdateAndDrawBurstStreaks(effect);
            if (effect->flags & 2) {
                if (effect->particleFrame != 0) effUpdateQuadParticleWobble(effect);
                else effectInitRandomQuadParticles(effect);
                effectUpdateParticleQuads(effect);
                if (effect->flags & 0x80000) {
                    drawStateInitDefault(&state); state.sourceBlend = 8; state.destinationBlend = 10; drawStatePush(&state);
                }
                count = effect->particleCount; quad = effect->quads;
                fn_8028A3E0(1);
                for (i = 0; i < count; i++) fn_8028A2A8(quad++, 4);
                fn_8028A2A4();
                if (effect->flags & 0x80000) drawStatePop(0);
                if (++effect->particleFrame >= 30) effect->flags &= ~2;
            }
            if (effect->flags & 4) effUpdateBurstScaleGrowth(effect);
            if (effect->flags & 8) effUpdateBurstScaleWobble(effect);
            if (effect->age >= 35 && !(effect->flags & 7)) effect->flags = 0x80000000;
            if (effect->flags & 0x80000000) {
                work->burstPhase = 2;
                work->scale.x = work->scale.y = work->scale.z = 1.0f;
            }
        }
        break;
    case 2: return 0;
    case 256:
        if (--work->delayFrames <= 0) { work->burstPhase = work->resumeBurstPhase; work->resumeBurstPhase = -1; }
        break;
    default: work->burstPhase = 0; break;
    }
    return 1;
}

void effUpdateBurstScaleWobble(effBurstState *effect)
{
    f32 value;
    f32 period = effect->wobblePeriod;
    f32 ratio = effect->scaleFrame / period;
    f32 attenuation = 1.0f - effect->wobbleAge / 20.0f;
    f32 horizontalScale, verticalScale;
    sbTamaActorWork *work = effect->actor;
    bsplineEvalScalar((f32 *)effBurstHorizontalWobbleCurve, 9, 3, &value, ratio);
    value *= attenuation;
    horizontalScale = 0.01f * (100.0f + value);
    bsplineEvalScalar((f32 *)effBurstVerticalWobbleCurve, 9, 3, &value, ratio);
    value *= attenuation;
    verticalScale = 0.01f * (100.0f + value);
    work->scale.x = horizontalScale; effect->scale.x = horizontalScale;
    work->scale.y = verticalScale; effect->scale.y = verticalScale;
    work->scale.z = horizontalScale; effect->scale.z = horizontalScale;
    if ((f32)++effect->scaleFrame >= period) { effect->scaleFrame = 0; effect->wobblePeriod = period - effect->periodReduction; }
    if (++effect->wobbleAge >= 20) effect->flags &= ~8;
}

void effUpdateBurstScaleGrowth(effBurstState *effect)
{
    f32 value;
    f32 ratio, scale;
    sbTamaActorWork *work = effect->actor;
    /* [V] The negative-age branch leaves the reference's scale register unset. */
    if (effect->age < 0) ratio = 0.0f;
    else {
        ratio = effect->scaleFrame / 15.0f;
        if (effect->flags & 0x100) {
            bsplineEvalScalar(effect->growthCurve, 5, 3, &value, ratio);
            scale = 0.01f * (0.8f * value);
        } else scale = 0.0f;
    }
    work->scale.x = scale;
    work->scale.y = 0.5f * ratio + scale;
    work->scale.z = scale;
    if (effect->age >= 0) {
        if (++effect->scaleFrame >= 15) { effect->scaleFrame = 0; effect->flags |= 8; effect->flags &= ~4; }
    }
}

/* NON_MATCHING: effUpdateQuadParticleWobble - Phase/sum iteration and floating-register lifetimes differ after pointer-loop, trig-temporary and direction-table constness probes. */
void effUpdateQuadParticleWobble(effBurstState *effect)
{
    s32 sums[3];
    s32 count = effect->particleCount;
    effBurstParticle *particle = effect->particles;
    s32 i, amount;
    s32 *phases, *sum;
    f32 magnitude, wave, sine, cosine;
    do {
        sums[0] = sums[1] = sums[2] = 0;
        magnitude = 0.0f;
        phases = particle->wobblePhases;
        for (i = 3; i < 9; i++, phases++) *phases = 910.0f * (0.000030517578125f * rand()) + *phases;
        phases = particle->wobblePhases; sum = sums;
        for (i = 0; i < 3; i++) {
            sine = njCos(phases[0]); cosine = njSin(phases[1]);
            wave = sine + cosine;
            amount = (s32)(182.04445f * (2.0f + wave));
            if (amount < 0) amount = -amount;
            *sum += amount;
            if (wave < 0.0f) wave = -wave;
            magnitude += wave;
            phases += 2; sum++;
        }
        switch (effect->mode) {
        case 0:
            magnitude = 2.8f * magnitude + 1.0f;
            particle->rotation[0] = sums[0] = (s32)(5.0f * sums[0]);
            particle->rotation[1] = sums[1] = (s32)(5.0f * sums[1]);
            particle->rotation[2] = sums[2] = (s32)(5.0f * sums[2]);
            break;
        case 1:
            magnitude = 1.8f * magnitude + 0.2f;
            particle->rotation[0] = sums[0] *= 3; particle->rotation[1] = sums[1] *= 3; particle->rotation[2] = sums[2] *= 3;
            break;
        case 2:
            magnitude += 0.1f;
            particle->rotation[0] = sums[0] *= 2; particle->rotation[1] = sums[1] *= 2; particle->rotation[2] = sums[2] *= 2;
            break;
        }
        particle->motionVector.x = magnitude * effBurstDriftDirection[0].x;
        particle->motionVector.y = magnitude * effBurstDriftDirection[0].y;
        particle->motionVector.z = magnitude * effBurstDriftDirection[0].z;
        particle++;
    } while (--count != 0);
}

/* NON_MATCHING: effectUpdateParticleQuads - Opacity branch merging and velocity/color registers differ after duplicated factors, union/word colors and direction-table probes. */
void effectUpdateParticleQuads(effBurstState *effect)
{
    s32 count = effect->particleCount;
    effBurstParticle *particle = effect->particles;
    effBurstQuad *quad = effect->quads;
    f32 dx, dy, dz, swayX, swayZ, opacity;
    u32 color;
    do {
        dx = particle->motionVector.x * 0.016666668f;
        dy = -particle->motionVector.y * 0.016666668f;
        dz = particle->motionVector.z * 0.016666668f;
        swayX = njCos(particle->wobblePhases[0]);
        swayZ = njCos(particle->wobblePhases[2]);
        switch (effect->mode) {
        case 0: dx += swayX; dz += swayZ; break;
        case 1: case 2: dx = 3.0f * swayX + dx; dz += swayZ; break;
        }
        if (effect->flags & 0x1000000) {
            if (effect->particleFrame < 15) opacity = effect->particleFrame / 15.0f;
            else opacity = 1.0f - (effect->particleFrame - 15) / 15.0f;
            color = particle->color.word;
        } else {
            if (effect->particleFrame < 15) opacity = effect->particleFrame / 15.0f;
            else opacity = 1.0f - (effect->particleFrame - 15) / 15.0f;
            color = effBurstDefaultColor;
        }
        color = (color & 0xFFFFFF) | ((u32)(opacity * (color >> 24)) << 24);
        dx = (f32)(dx * 0.1); dz = (f32)(dz * 0.1); dy *= 10.0f;
        dx += effBurstQuadDrift[0].x; dy += effBurstQuadDrift[0].y; dz += effBurstQuadDrift[0].z;
        particle->position.x += dx; particle->position.y += dy; particle->position.z += dz;
        quad->vertices[0].position.x += dx; quad->vertices[0].position.y += dy; quad->vertices[0].position.z += dz; quad->vertices[0].color = color;
        quad->vertices[1].position.x += dx; quad->vertices[1].position.y += dy; quad->vertices[1].position.z += dz; quad->vertices[1].color = color;
        quad->vertices[2].position.x += dx; quad->vertices[2].position.y += dy; quad->vertices[2].position.z += dz; quad->vertices[2].color = color;
        quad->vertices[3].position.x += dx; quad->vertices[3].position.y += dy; quad->vertices[3].position.z += dz; quad->vertices[3].color = color;
        particle++; quad++;
    } while (--count != 0);
    effectRotateQuadsAroundParticleCenters(effect);
}

/* NON_MATCHING: effectInitRandomQuadParticles - Corner/float register allocation differs after current-quad lifetime and separate zero-store probes. */
void effectInitRandomQuadParticles(effBurstState *input)
{
    effBurstColor color;
    s32 count = input->particleCount;
    effBurstParticle *particle = input->particles;
    effBurstQuad *current;
    effBurstQuad *quad = input->quads;
    effBurstState *effect = input;
    f32 x, y, z, radius;
    s32 i;
    color.word = effBurstDefaultColor; color.bytes[0] = 0;
    do {
        current = quad++;
        if (effect->flags & 0x1000000) {
            color.bytes[0] = rand() % 127 + 128;
            color.bytes[1] = rand(); color.bytes[2] = rand(); color.bytes[3] = rand();
            particle->color = color; color.bytes[0] = 0;
        }
        x = particle->position.x; y = particle->position.y; z = particle->position.z;
        particle->size = 2.0f - 0.000030517578125f * rand();
        radius = (f32)(0.5 * particle->size);
        current->vertices[0].position.x = x - radius; current->vertices[0].position.y = y; current->vertices[0].position.z = z - radius; current->vertices[0].color = color.word;
        current->vertices[1].position.x = x - radius; current->vertices[1].position.y = y; current->vertices[1].position.z = z + radius; current->vertices[1].color = color.word;
        current->vertices[2].position.x = x + radius; current->vertices[2].position.y = y; current->vertices[2].position.z = z - radius; current->vertices[2].color = color.word;
        current->vertices[3].position.x = x + radius; current->vertices[3].position.y = y; current->vertices[3].position.z = z + radius; current->vertices[3].color = color.word;
        for (i = 0; i < 3; i++) particle->rotation[i] = rand();
        particle->motionVector.x = 0.0f; particle->motionVector.y = 0.0f; particle->motionVector.z = 0.0f; particle->fadeProgress = 0.0f;
        particle++;
    } while (--count != 0);
    effectRotateQuadsAroundParticleCenters(effect);
}

/* NON_MATCHING: effectRotateQuadsAroundParticleCenters - Rotation registers and coordinate scheduling differ after cached centers, postincrement iterators and statement-order probes. */
void effectRotateQuadsAroundParticleCenters(effBurstState *effect)
{
    s32 count = effect->particleCount;
    effBurstQuad *quad = effect->quads;
    effBurstParticle *particle = effect->particles;
    f32 sinX, cosX, sinY, cosY, sinZ, cosZ, x, y, z, rotatedZ, rotatedX, rotatedY, tiltedZ;
    f32 centerX, centerY, centerZ;
    effBurstVertex *vertex;
    s32 i;
    do {
        sinX = njSin(particle->rotation[0]); cosX = njCos(particle->rotation[0]);
        sinY = njSin(particle->rotation[1]); cosY = njCos(particle->rotation[1]);
        sinZ = njSin(particle->rotation[2]); cosZ = njCos(particle->rotation[2]);
        centerX = particle->position.x; centerY = particle->position.y; centerZ = particle->position.z;
        vertex = (quad++)->vertices;
        for (i = 0; i < 4; i++, vertex++) {
            x = vertex->position.x - centerX;
            z = vertex->position.z - centerZ;
            y = vertex->position.y - centerY;
            rotatedZ = z * cosY - x * sinY;
            rotatedX = z * sinY + x * cosY;
            rotatedY = y * cosX - rotatedZ * sinX;
            tiltedZ = y * sinX + rotatedZ * cosX;
            vertex->position.z = centerZ + tiltedZ;
            vertex->position.x = centerX + (rotatedX * cosZ - rotatedY * sinZ);
            vertex->position.y = centerY + (rotatedX * sinZ + rotatedY * cosZ);
        }
        particle++;
    } while (--count != 0);
}

/* NON_MATCHING: particleBuildStreakQuad - Coordinate/color register lifetimes differ after cached inputs, structure-copy/pointer and word-color probes. */
void particleBuildStreakQuad(effBurstVec3 *start, effBurstVec3 *end, effBurstQuad *quad, u32 *colorOverride, f32 opacity)
{
    effBurstVertexColors colors;
    u32 color;
    u32 *lastColor;
    f32 x, y, z, lengthSquared, inverseLength;
    f32 startX, startY, startZ, endX, endY, endZ;
    if (colorOverride != 0) colors.vertices[0] = colors.vertices[1] = colors.vertices[2] = colors.vertices[3] = *colorOverride;
    else colors = effBurstStreakColors;
    lastColor = &colors.vertices[3];
    if (opacity < 0.0f) opacity = 0.0f;
    startX = start->x; startY = start->y; startZ = start->z;
    endX = end->x; endY = end->y; endZ = end->z;
    x = startX - endX; y = startY - endY; z = startZ - endZ;
    lengthSquared = x * x + y * y + z * z;
    inverseLength = 0.0f;
    if (lengthSquared != 0.0f) inverseLength = 1.0f / fn_80291A5C(lengthSquared);
    inverseLength = 0.04f * inverseLength;
    x *= inverseLength; y *= inverseLength; z *= inverseLength;
    color = lastColor[-3]; color = (color & 0xFFFFFF) | ((u32)(opacity * (color >> 24)) << 24);
    quad->vertices[0].position.x = startX + x; quad->vertices[0].position.y = startY - y; quad->vertices[0].position.z = startZ + z; quad->vertices[0].color = color;
    color = lastColor[-2]; color = (color & 0xFFFFFF) | ((u32)(opacity * (color >> 24)) << 24);
    quad->vertices[1].position.x = startX - x; quad->vertices[1].position.y = startY + y; quad->vertices[1].position.z = startZ - z; quad->vertices[1].color = color;
    x *= 15.0f; y *= 15.0f; z *= 15.0f;
    color = lastColor[-1]; color = (color & 0xFFFFFF) | ((u32)(opacity * (color >> 24)) << 24);
    quad->vertices[2].position.x = endX + x; quad->vertices[2].position.y = endY - y; quad->vertices[2].position.z = endZ + z; quad->vertices[2].color = color;
    color = lastColor[0]; color = (color & 0xFFFFFF) | ((u32)(opacity * (color >> 24)) << 24);
    quad->vertices[3].position.x = endX - x; quad->vertices[3].position.y = endY + y; quad->vertices[3].position.z = endZ - z; quad->vertices[3].color = color;
}

/* NON_MATCHING: effAdvanceBurstParticles - Per-axis conversion and stack reuse differ after cached age/delay and separate axis-value probes. */
void effAdvanceBurstParticles(effBurstState *effect)
{
    effBurstParticle *particle = effect->particles;
    s32 count = effect->particleCount, valueX, valueY, valueZ, age, delay;
    f32 ratio;
    if (effect->flags & 0x40000) {
        do {
            delay = particle->startDelay; age = effect->particleFrame;
            if (age < delay) particle->fadeProgress = 0.0f;
            else {
                ratio = (f32)(age - delay) / (f32)(15 - delay);
                particle->fadeProgress = ratio;
                valueX = particle->velocity.x; particle->position.x += (f32)(-valueX) * ratio + (f32)valueX;
                valueY = particle->velocity.y; particle->position.y += (f32)(-valueY) * ratio + (f32)valueY;
                valueZ = particle->velocity.z; particle->position.z += (f32)(-valueZ) * ratio + (f32)valueZ;
            }
            particle++;
        } while (--count != 0);
    } else {
        do {
            if (effect->particleFrame >= particle->startDelay) {
                particle->position.x += particle->velocity.x;
                particle->position.y += particle->velocity.y;
                particle->position.z += particle->velocity.z;
            }
            particle++;
        } while (--count != 0);
    }
}

/* NON_MATCHING: effUpdateBurstStreakQuads - Endpoint and velocity address materialization differs after cached flags and typed-vector alias probes. */
void effUpdateBurstStreakQuads(effBurstState *effect)
{
    effBurstVec3 end;
    s32 count = effect->particleCount, distance;
    effBurstParticle *particle = effect->particles;
    effBurstQuad *quad = effect->quads;
    f32 opacity;
    u32 *color;
    u32 flags;
    effBurstVec3 *position, *velocity, *acceleration;
    do {
        position = &particle->position;
        velocity = &particle->velocity;
        acceleration = &particle->motionVector;
        flags = effect->flags;
        if (flags & 0x100000) {
            distance = effect->particleFrame - 14;
            if (distance < 0) distance = -distance;
            if (distance <= 10) opacity = distance / 10.0f;
            else opacity = 1.0f;
        } else opacity = 1.0f - particle->fadeProgress;
        color = (flags & 0x1000000) ? &particle->color.word : 0;
        if (flags & 2) {
            end.x = velocity->x * 5.0f + position->x;
            end.y = velocity->y * 5.0f + position->y;
            end.z = velocity->z * 5.0f + position->z;
        } else {
            end.x = position->x + velocity->x;
            end.y = position->y + velocity->y;
            end.z = position->z + velocity->z;
        }
        velocity->x += acceleration->x;
        velocity->y += acceleration->y;
        velocity->z += acceleration->z;
        particleBuildStreakQuad(position, &end, quad, color, opacity);
        quad++; particle++;
    } while (--count != 0);
}

/* NON_MATCHING: effInitBurstParticles - Random/vector temporaries differ after per-component stores, cached origin and table-constness probes. */
void effInitBurstParticles(effBurstState *effect)
{
    effBurstParticle *particle = effect->particles;
    s32 count = effect->particleCount;
    f32 x, y, z, length, inverse, amount;
    effBurstVec3 *origin = &effect->actor->position;
    do {
        particle->position.x = origin->x;
        particle->position.y = origin->y;
        particle->position.z = origin->z;
        x = 5.0f * (0.000030517578125f * rand()) - (f32)(0.5 * 5.0f);
        y = 5.0f * (0.000030517578125f * rand()) - (f32)(0.5 * 5.0f);
        z = 5.0f * (0.000030517578125f * rand()) - (f32)(0.5 * 5.0f);
        length = fn_80291A5C(x * x + y * y + z * z);
        if (length != 0.0f) inverse = 1.0f / length;
        else inverse = 1.0f;
        if (effect->flags & 0x10000) amount = 5.0f * inverse;
        else amount = inverse * (5.0f * (0.000030517578125f * rand()));
        particle->velocity.x = amount * x + effBurstBaseVelocity.velocity.x;
        particle->velocity.y = amount * y + effBurstBaseVelocity.velocity.y;
        particle->velocity.z = amount * z + effBurstBaseVelocity.velocity.z;
        if (effect->flags & 0x20000) particle->startDelay = 0;
        else { particle->startDelay = rand() % 15; if (particle->startDelay < 0) particle->startDelay = 0; }
        particle->motionVector.x = effBurstAcceleration[0].x;
        particle->motionVector.y = effBurstAcceleration[0].y;
        particle->motionVector.z = effBurstAcceleration[0].z;
        if (effect->flags & 0x1000000) {
            particle->color.bytes[0] = rand() % 127 + 128;
            particle->color.bytes[1] = rand(); particle->color.bytes[2] = rand(); particle->color.bytes[3] = rand();
        }
        particle++;
    } while (--count != 0);
}

void effUpdateAndDrawBurstStreaks(effBurstState *effect)
{
    effBurstDrawState state;
    effBurstQuad *quad;
    s32 count, i;
    if (effect->particleFrame != 0) effAdvanceBurstParticles(effect);
    else effInitBurstParticles(effect);
    effUpdateBurstStreakQuads(effect);
    if (effect->flags & 0x80000) { drawStateInitDefault(&state); state.sourceBlend = 8; state.destinationBlend = 10; drawStatePush(&state); }
    count = effect->particleCount; quad = effect->quads;
    fn_8028A3E0(1);
    for (i = 0; i < count; i++) fn_8028A2A8(quad++, 4);
    fn_8028A2A4();
    if (effect->flags & 0x80000) drawStatePop(0);
    if (++effect->particleFrame >= 15) {
        effect->flags |= 2;
        effect->flags &= 0xFFFBFFFE;
        effAdvanceBurstParticles(effect); effUpdateBurstStreakQuads(effect);
        effect->particleFrame = 0;
    }
}

/* NON_MATCHING: vecLerp - Floating-register allocation differs after staged-input, intermediate/in-place and declaration-order probes. */
void vecLerp(effBurstVec3 *out, effBurstVec3 *start, effBurstVec3 *end, f32 ratio)
{
    f32 startX, startY, startZ, endX, endY, endZ, x, y, z;
    startZ = start->z; endZ = end->z; startY = start->y; endY = end->y; startX = start->x; endX = end->x;
    z = ratio * (endZ - startZ) + startZ;
    y = ratio * (endY - startY) + startY;
    x = ratio * (endX - startX) + startX;
    out->z = z; out->y = y; out->x = x;
}

void sb_tama00(UnkTask *task)
{
    sbTamaActorWork *work = task->unk24;
    sbTama00State *action = work->state.action;
    if (task->unk18 & 0x20) task->unk19[0] = 255;
    switch (task->unk19[0]) {
    case 0:
        task->unk1B = 250; work->unk26C = 1;
        action = memCallocField(1, 0x7C); memset(action, 0, 0x7C);
        work->state.action = action; work->startPending = 0;
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, sbTama00NoopCallback); scptTskSetActorCallback(work, 13, sbTama00NoopCallback);
        work->root->unk1A0 = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        scptTskUpdateActor(work);
        if ((s32)work->resetPending == 1) { memset(action, 0, 0x7C); work->resetPending = 0; }
        if (work->shotRequested != 0) {
            work->startPending = 1; task->unk19[0] = 2;
            action->targetSide = work->targetSide;
        }
        break;
    case 2:
        if ((s32)work->startPending == 1) { action->owner = work; work->startPending = 0; }
        scptTskUpdateActor(work); sbTama00UpdateFlight(work);
        if (action->flags & 0x80000000) { work->shotRequested = 0; work->resetPending = 1; task->unk19[0] = 1; }
        break;
    case 255:
        if (work->state.pointer != 0) { memFreeField(work->state.pointer); work->state.pointer = 0; }
        scptTskReleaseActor(work);
        task->unk18 |= 0x40;
        break;
    case 254:
        break;
    }
}

/* [V] Both geometry bodies use the same bounds/face operations with different
 * record fields, activation bits and random spread. Each macro expansion is
 * a complete body; its local bounds pointers have the reference's lifetime. */
#define place_action(action, other, target, offset, face, bounds, kind, activeBit, spread, halfSpread) do { \
    sbTamaHitBounds limits; \
    f32 matrix[16]; \
    effBurstPose auxiliary, after, before; \
    effBurstAngles angles; \
    effBurstVec3 delta; \
    sbTamaHitFace *selected; \
    s32 angle = (action)->target.rotation.y - (other)->rotation.y; \
    s32 category, frame, metadata = *(action)->kind; \
    s8 direction; \
    f32 minimum, maximum, value, x, y, z; \
    while (angle >= 32768) angle -= 65536; \
    while (angle < -32768) angle += 65536; \
    sbGetShipHitBounds((action)->targetSide, &limits); \
    direction = sbGetTargetHitPoint((action)->targetSide) & 3; \
    category = sbGetShipHitPlacementMode(metadata); \
    if (category != 0) direction = 2; \
    (action)->bounds = &limits; \
    if ((action)->flags & (activeBit)) { \
        njUnitMatrix(matrix); \
        njTranslate(matrix, (action)->target.position.x, (action)->target.position.y, (action)->target.position.z); \
        njRotateZXY(matrix, (action)->target.rotation.x, (action)->target.rotation.y, (action)->target.rotation.z); \
        if (direction == 0) { \
            (action)->face = &limits.faces[2]; \
            (action)->offset.x = (action)->bounds->positiveX; \
            selected = (action)->face; \
            minimum = selected->negativeY; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->positiveY; \
            (action)->offset.y = -minimum + (minimum + maximum) * value; \
            minimum = selected->sideExtentB; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->sideExtentA; \
            (action)->offset.z = -minimum + (minimum + maximum) * value; \
            (action)->hitFace = 1; \
            if ((action)->offset.y > 0.0f) rand(); else rand(); \
            if ((action)->offset.z > 0.0f) rand(); else rand(); \
        } \
        if (direction == 1) { \
            (action)->face = &limits.faces[3]; \
            (action)->offset.x = -(action)->bounds->negativeX; \
            selected = (action)->face; \
            minimum = selected->negativeY; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->positiveY; \
            (action)->offset.y = -minimum + (minimum + maximum) * value; \
            minimum = selected->sideExtentA; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->sideExtentB; \
            (action)->offset.z = -minimum + (minimum + maximum) * value; \
            (action)->hitFace = 2; \
            if ((action)->offset.y > 0.0f) rand(); else rand(); \
            if ((action)->offset.z > 0.0f) rand(); else rand(); \
        } \
        if (direction == 2) { \
            (action)->face = &limits.faces[0]; \
            selected = (action)->face; \
            minimum = selected->sideExtentA; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->sideExtentB; \
            (action)->offset.x = -minimum + (minimum + maximum) * value; \
            minimum = selected->negativeY; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->positiveY; \
            (action)->offset.y = -minimum + (minimum + maximum) * value; \
            (action)->offset.z = (action)->bounds->positiveZ; \
            (action)->hitFace = 3; \
            if ((action)->offset.y > 0.0f) rand(); else rand(); \
            if ((action)->offset.z > 0.0f) rand(); else rand(); \
        } \
        if (direction == 3) { \
            (action)->face = &limits.faces[1]; \
            selected = (action)->face; \
            minimum = selected->sideExtentB; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->sideExtentA; \
            (action)->offset.x = -minimum + (minimum + maximum) * value; \
            minimum = selected->negativeY; \
            value = 0.000030517578125f * rand(); \
            maximum = selected->positiveY; \
            (action)->offset.y = -minimum + (minimum + maximum) * value; \
            (action)->offset.z = -(action)->bounds->negativeZ; \
            (action)->hitFace = 4; \
            if ((action)->offset.y > 0.0f) rand(); else rand(); \
            if ((action)->offset.z > 0.0f) rand(); else rand(); \
        } \
        if (((action)->hitFace == 3) | ((action)->hitFace == 4)) \
            (action)->offset.x += ((action)->bounds->positiveX - (action)->bounds->negativeX) * 0.5f; \
        if (((action)->hitFace == 1) | ((action)->hitFace == 2)) \
            (action)->offset.z += ((action)->bounds->positiveZ - (action)->bounds->negativeZ) * 0.5f; \
        (action)->offset.y += (action)->bounds->centerY; \
        if (category == 1) { \
            frame = (action)->flightFrames; \
            sbSampleShipTrackPose(&auxiliary, 1, (f32)frame); \
            sbSampleEnemyTrackPose(&before, 0, (f32)frame); sbSampleEnemyTrackPose(&after, 1, (f32)frame); \
            delta.x = before.position.x - after.position.x; delta.y = before.position.y - after.position.y; delta.z = before.position.z - after.position.z; \
            directionVectorToAngles(&delta, &angles); \
            njTranslate(matrix, auxiliary.position.x, auxiliary.position.y, auxiliary.position.z); \
            njRotateZXY(matrix, angles.x, angles.y, angles.z); \
            njTranslate(matrix, (action)->offset.x, (action)->offset.y, (action)->offset.z); \
        } \
        if (category == 2) { \
            x = (action)->offset.x; y = (action)->offset.y; \
            if ((s8)sbGetTargetHitPoint((action)->targetSide) == 3) z = -(action)->bounds->negativeZ; \
            else z = (action)->offset.z; \
            njTranslate(matrix, x, y, z); \
        } \
        if (category == 0) njTranslate(matrix, (action)->offset.x, (action)->offset.y, (action)->offset.z); \
        njGetTranslation(matrix, &(action)->target.position); \
    } else { \
        value = (spread) * (0.000030517578125f * rand()) - (halfSpread); \
        if (direction == 0) { (action)->face = &limits.faces[2]; (action)->hitFace = 1; } \
        if (direction == 1) { (action)->face = &limits.faces[3]; (action)->hitFace = 2; } \
        if (direction == 2) { (action)->face = &limits.faces[0]; (action)->hitFace = 3; } \
        if (direction == 3) { (action)->face = &limits.faces[1]; (action)->hitFace = 4; } \
        selected = (action)->face; \
        if (value >= 0.0f) value = 1.5f * selected->positiveY + value; \
        else value = value - 1.5f * selected->negativeY; \
        (action)->target.position.y += value; \
    } \
} while (0)

/* NON_MATCHING: sbTama00PlaceImpact - Face/plane scratch registers and random-call scheduling differ after operand, signedness and lifetime probes. */
void sbTama00PlaceImpact(sbTama00State *action, sbTamaActorWork *other)
{
    place_action(action, other, targetPose, impactOffset, face, bounds, shipKind, 0x100, 5.0f, 2.5f);
}

s32 sbTama00NoopCallback(void) { return 1; }

/* NON_MATCHING: sbTama00InitFlight - Work/packet registers and literal mapping differ after cached lookup IDs/results and staged API arguments. */
void sbTama00InitFlight(sbTama00State *inputAction, sbTamaActorWork *inputWork)
{
    effBurstVec3 delta;
    register sbTamaActorWork *anchor;
    register sbTamaHitPacket *packet = inputWork->hitPacket;
    register sbTamaActorWork *work = inputWork;
    sbTama00State *action = inputAction;
    effBurstVec3 *position;
    s8 entryIndex;
    u16 projectileId, impactId;
    s32 frames;
    void *track;
    sbTamaActorWork *linkedActor;
    if (packet == 0) return;
    impactId = work->impactTaskId; action->impactTaskId = impactId;
    linkedActor = taskGetWorkById(impactId); action->impact = linkedActor;
    if (linkedActor == 0) return;
    projectileId = work->projectileTaskId; action->projectileTaskId = projectileId;
    linkedActor = taskGetWorkById(projectileId); action->projectile = linkedActor;
    if (linkedActor == 0) return;
    entryIndex = work->hitEntryIndex;
    if (entryIndex != 0) action->flags |= 0x10200;
    else if (work->suppressProjectile != 0) action->flags |= 0x10000;
    else scptRequestTaskOn(projectileId);
    if (work->suppressImpact != 0) action->flags |= 0x20000;
    action->hitEntry = &packet->entries[entryIndex];
    anchor = packet->targetTask->unk24;
    action->targetShip = anchor;
    action->shipKind = &anchor->resource->parameters->shipKind;
    position = &work->position;
    frames = (s32)(0.1f * vecDistanceWithDeadzone(&anchor->position, position) + 1.0f);
    if (frames > 50) frames = 50;
    action->flightFrames = frames;
    if (packet->entries[entryIndex].hit == 0) {
        if (rand() & 1) frames = (s32)((f32)frames + (20.0f * (0.000030517578125f * rand()) + 10.0f));
        else frames = (s32)((f32)frames - (20.0f * (0.000030517578125f * rand()) + 10.0f));
#ifdef PORT_GUEST
        if (port_naval_scene()) frames = action->flightFrames + (frames - action->flightFrames) / 3; /* over it or under it, not far beside */
#endif
    } else action->flags |= 0x100;
    track = shipFindIndexById(anchor->actorId);
    sbSampleShipTrackPathPose(&action->targetPose, track, (f32)frames);
    vec3Sub(&delta, &action->targetPose, position);
    vecAnglesFromDirection(&action->projectile->rotation, &delta);
    sbTama00PlaceImpact(action, action->projectile);
#ifdef PORT_GUEST
    if (port_naval_scene())
        navalPlaceShell(action->targetSide, frames, action->flags & 0x100, &work->rotation.x, &position->x, &action->impactOffset.x,
                        &action->targetPose.position.x, &action->projectile->rotation.x);
#endif
    action->startPosition.z = position->z; action->startPosition.y = position->y; action->startPosition.x = position->x;
    action->flags |= 1;
}

#define attach_position(matrix, anchor, localOffset, secondary) do { \
    sbTamaActorWork *base = (anchor); \
    sbTamaActorWork *destination = (secondary); \
    njUnitMatrix(matrix); \
    njTranslate(matrix, base->position.x, base->position.y, base->position.z); \
    njRotateZXY(matrix, base->rotation.x, base->rotation.y, base->rotation.z); \
    njTranslate(matrix, (localOffset).x, (localOffset).y, (localOffset).z); \
    njGetTranslation(matrix, &destination->position); \
} while (0)

/* NON_MATCHING: sbTama00UpdateFlight - Signed-conversion literal-pool mapping differs after cached attachment records and entry-load timing probes. */
s32 sbTama00UpdateFlight(sbTamaActorWork *work)
{
    f32 matrixA[16], matrixB[16];
    sbTamaActorWork *current = scptTskGetControlledActor(work);
    sbTama00State *action;
    sbTamaHitEntry *entry;
    effBurstVec3 *target;
    if (current->root->task->unk19[0] != 2) return 0;
    action = work->state.action;
    if (action == 0) return 0;
    if (!(action->flags & 1)) { sbTama00InitFlight(action, current); return 0; }
    entry = action->hitEntry; target = &action->targetPose.position;
    action->frame++;
    if (action->flags & 2) {
        if (action->frame >= 60) action->flags |= 0x80000000;
        attach_position(matrixA, action->targetShip, action->impactOffset, action->impact);
    } else {
        if (action->flags & 0x100) {
            if (action->frame >= action->flightFrames) {
                action->frame = 0; entry->completedCount++; entry->remainingCount--;
                action->owner->flightComplete = 1;
                if (!(action->flags & 0x20000)) {
                    action->flags |= 2;
                    scptRequestTaskOff(action->projectileTaskId); scptRequestTaskOn(action->impactTaskId);
                    attach_position(matrixB, action->targetShip, action->impactOffset, action->impact);
                } else { action->flags |= 0x80000000; scptRequestTaskOff(action->projectileTaskId); }
            }
        } else if (action->frame >= action->flightFrames + 30) {
            action->frame = 0; action->flags |= 0x80000000;
            scptRequestTaskOff(action->projectileTaskId);
            action->owner->flightComplete = 1;
        }
        if (!(action->flags & 0x10000)) vecLerp(&action->projectile->position, &action->startPosition, target, (f32)action->frame / (f32)action->flightFrames);
    }
    return 1;
}

void sb_tama01(UnkTask *task)
{
    sbTamaActorWork *work = task->unk24;
    sbTama01State *action = work->state.actionB;
    if (task->unk18 & 0x20) task->unk19[0] = 255;
    switch (task->unk19[0]) {
    case 0:
        task->unk1B = 250; work->unk26C = 1;
        action = memCallocField(1, 0x84); memset(action, 0, 0x84);
        action->targetSide = work->targetSide;
        work->state.actionB = action; work->startPending = 0;
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, sbTama01NoopCallback); scptTskSetActorCallback(work, 13, sbTama01NoopCallback);
        task->unk19[0] = 1;
        break;
    case 1:
        scptTskUpdateActor(work);
        if ((s32)work->resetPending == 1) { memset(action, 0, 0x84); work->resetPending = 0; }
        if (work->shotRequested != 0) {
            work->startPending = 1; task->unk19[0] = 2;
            action->targetSide = work->targetSide;
        }
        break;
    case 2:
        if ((s32)work->startPending == 1) { action->owner = work; work->startPending = 0; }
        scptTskUpdateActor(work); sbTama01UpdateFlight(work);
        if (action->flags & 0x80000000) {
            if (action->unk30 != 0) { memFreeField(action->unk30); action->unk30 = 0; }
            work->shotRequested = 0; work->resetPending = 1; task->unk19[0] = 1;
        }
        break;
    case 255:
        if (action != 0) {
            if (action->unk30 != 0) { memFreeField(action->unk30); action->unk30 = 0; }
            if (work->state.pointer != 0) { memFreeField(work->state.pointer); work->state.pointer = 0; }
        }
        task->unk18 |= 0x40;
        break;
    case 254:
        break;
    }
}

s32 sbTama01NoopCallback(void) { return 1; }

/* NON_MATCHING: sbTama01PlaceImpact - Face/plane scratch registers and random-call scheduling differ after operand, signedness and lifetime probes. */
void sbTama01PlaceImpact(sbTama01State *action, sbTamaActorWork *other)
{
    place_action(action, other, targetPose, impactOffset, face, bounds, shipKind, 1, 10.0f, 5.0f);
}

/* NON_MATCHING: sbTama01SetRaisedStart - Projection temporary/rounding lifetimes differ after cached-position and staged-displacement probes. */
void sbTama01SetRaisedStart(sbTama01State *action, sbTamaActorWork *work)
{
    f32 matrix[16];
    effBurstVec3 projected, translation;
    f32 height = lbl_80345878.viewHeight;
    f32 inverse, scale, displacement;
    effBurstVec3 *position = &work->position;
    fn_80291C44(matrix);
    njCalcVector(matrix, position, &projected);
    njGetTranslation(matrix, &translation);
    projected.z += translation.z;
    inverse = 1.0f / projected.z;
    scale = inverse * lbl_80345878.projectionDistance;
    scale = lbl_80345878.projectionScale * scale;
    inverse = 1.0f / scale;
    projected.x += translation.x; projected.y += translation.y;
    action->startPosition.x = position->x;
    action->startPosition.z = position->z;
    displacement = -height * inverse;
    action->startPosition.y = (f32)((f64)position->y + __fabs(displacement));
}

/* NON_MATCHING: sbTama01InitFlight - Work/packet scratch registers and three literal relocations remain after one permuter search and three local probes; early-outs, calls and signed frame clamp reviewed. */
void sbTama01InitFlight(sbTama01State *inputAction, sbTamaActorWork *inputWork)
{
    effBurstVec3 delta;
    register sbTama01State *action = inputAction;
    u16 projectileId;
    u32 impactId;
    s32 frames;
    register sbTamaActorWork *work = inputWork;
    sbTamaHitPacket *packet = work->hitPacket;
    sbTamaActorWork *anchor;
    void *track;
    sbTamaActorWork *linkedActor;
    effBurstVec3 *start;
    effBurstPose *target;
    if (packet == 0) return;
    impactId = work->impactTaskId; action->impactTaskId = impactId;
    linkedActor = taskGetWorkById(impactId); action->impact = linkedActor;
    if (linkedActor == 0) return;
    projectileId = work->projectileTaskId; action->projectileTaskId = projectileId;
    linkedActor = taskGetWorkById(projectileId); action->projectile = linkedActor;
    if (linkedActor == 0) return;
    action->impactPosition = &action->impact->position;
    scptRequestTaskOn(projectileId);
    action->hitEntry = &packet->entries[3];
    if (packet->entries[3].hit != 0) action->flags |= 1;
    anchor = action->targetShip = packet->targetTask->unk24;
    action->shipKind = &anchor->resource->parameters->shipKind;
    sbTama01SetRaisedStart(action, work);
    start = &action->startPosition;
    frames = (s32)(0.2f * vecDistanceWithDeadzone(&anchor->position, start) + 1.0f);
    if (frames > 50) frames = 50;
    inputAction->flightFrames = frames;
    target = &action->targetPose;
    track = shipFindIndexById(anchor->actorId);
    sbSampleShipTrackPathPose(target, track, (f32)frames);
    vec3Sub(&delta, target, start);
    vecAnglesFromDirection(&inputAction->projectile->rotation, &delta);
    sbTama01PlaceImpact(inputAction, inputAction->projectile);
    inputAction->flags |= 0x40000000;
}

/* NON_MATCHING: sbTama01UpdateFlight - Only the signed-conversion pool relocation differs after one permuter search and three local-allocation probes; all instructions and other operands match. */
s32 sbTama01UpdateFlight(sbTamaActorWork *work)
{
    f32 matrixA[16], matrixB[16];
    sbTamaActorWork *current = scptTskGetControlledActor(work);
    sbTama01State *action;
    if (current->root->task->unk19[0] != 2) return 0;
    action = work->state.actionB;
    if (action == 0) return 0;
    if (!(action->flags & 0x40000000)) { sbTama01InitFlight(action, current); return 0; }
    action->frame++;
    if (action->flags & 0x100) {
        if (action->frame >= 20) { scptRequestTaskOff(action->projectileTaskId); action->flags |= 0x80000000; }
        attach_position(matrixA, action->targetShip, action->impactOffset, action->impact);
    } else {
        sbTamaActorWork *attachment = action->projectile;
        sbTamaHitEntry *entry = action->hitEntry;
        vecLerp(&attachment->position, &action->startPosition, &action->targetPose.position, (f32)action->frame / (f32)action->flightFrames);
        if (action->flags & 1) {
            if (action->frame >= action->flightFrames) {
                action->frame = 0; entry->completedCount++; entry->remainingCount--;
                action->owner->flightComplete = 1;
                action->flags |= 0x100;
                scptRequestTaskOn(action->impactTaskId);
                attach_position(matrixB, action->targetShip, action->impactOffset, action->impact);
            }
        } else if (action->frame >= action->flightFrames + 150) {
            action->flags |= 0x80000000;
            scptRequestTaskOff(action->projectileTaskId);
            action->owner->flightComplete = 1;
        }
    }
    return 1;
}

#pragma dont_inline reset
