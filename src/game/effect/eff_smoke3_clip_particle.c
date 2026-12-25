#include "game/effect/eff_smoke3_clip_particle.h"
#include "game/effect/eff_screen_edges.h"
#include "game/memory.h"

extern EffectVec lbl_802B1288;
extern EffectProjectionState lbl_803118AC;
extern f32 lbl_80348F8C;
void *memcpy(void *, const void *, u32);
s32 rand(void);
f64 __fabs(f64);
EffectPool *taskPoolReleaseSlot(EffectPool *, s32);
void drawStatePop(s32);
void njPushMatrixEx(void);
void fn_80286EE8(void);
void fn_8028B498(void);
void njSetMatrix(void *, const void *);
void njUnitTransPortion(void *);
void njCalcPoint(void *, const void *, void *);
void njPopMatrixEx(void);
void fn_80291C44(void *);
void njCalcVector(const void *, const void *, void *);
void njGetTranslation(const void *, void *);
void njProjectScreen(void *, const void *, void *);
f32 njSin(s32);
f32 njCos(s32);

/* ORIGINAL_BUG: effSmoke3ClipParticleTask - skipping movement leaves the result local (r24) unassigned before rotation tests it; stop paths skip assigning the parent work/controller pointers (r28/r27) used after the state switch. */
/* NON_MATCHING: effSmoke3ClipParticleTask - two forms reviewed; the typed state machine has different register/stack allocation and conversion-constant relocations. */
void effSmoke3ClipParticleTask(EffectTask *task)
{
    f32 screenPosition[2];
    EffectVec radialOrigin, viewTranslation, viewPosition, localPosition;
    EffectMatrix viewMatrix;
    EffectWork *particleWork, *emitterWork;
    EffectParticleEmitterController *emitter;
    EffectParticle *particle;
    EffectParameters *parameters;
    EffectTask *emitterTask;
    s32 callbackCleared, hasRadialDirection, state, orbitAngle, particleAge, lifetime, drawSuppressed;
    f32 randomScale, cameraDepth, screenClipRadius, radialDistance, offsetX, offsetZ, orbitSine, orbitCosine;

    particleWork = task->work;
    callbackCleared = 0;
    particle = particleWork->unk260;
    parameters = particleWork->resource->parameters;
    emitterTask = task->parent;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    } else if (emitterTask->flags & 0x40) {
        if (task->state == 3) {
            task->state = 5;
        } else {
            task->state = 0xFF;
        }
    } else {
        emitterWork = emitterTask->work;
        emitter = emitterWork->unk260;
    }
    state = task->state;
    switch (state) {
    case 0:
        task->unk1B = 0xFB;
        particleWork->texture = emitterWork->texture;
        particleWork->unk176 = emitterWork->unk176;
        particleWork->flags |= 0x1000;
        task->state = 6;
        /* fallthrough */
    case 6:
        memcpy(&particle->emitterMatrix, &emitter->particleTemplate.emitterMatrix, 0x40);
        particle->localPosition = particleWork->position;
        particleWork->worldPosition = emitterWork->worldPosition;
        particleWork->worldAngles = emitterWork->worldAngles;
        if (emitter->orientationMode == 3) {
            particle->orientation = emitterWork->angles;
        }
        particleWork->scale = emitterWork->scale;
        particleWork->colorOffsets = emitterWork->colorOffsets;
        particle->clipRadiusStep = (emitter->scaleRatio - lbl_80348F70) * particle->clipRadius;
        randomScale = parameters->values[0x2F].f;
        if (randomScale >= lbl_80348F74) {
            randomScale = (randomScale - lbl_80348F70) * (lbl_80348F78 * (f32)rand()) + lbl_80348F70;
            particleWork->scale.x *= randomScale;
            particleWork->scale.y *= randomScale;
            particleWork->scale.z *= randomScale;
            particle->clipRadius *= randomScale;
        }
        if (emitter->fadeInFrames > 0) {
            particleWork->colorOffsets.alpha = lbl_80348F7C;
        } else {
            particleWork->colorOffsets.alpha = lbl_80348F80;
        }
        particleWork->remainingFrames = parameters->values[0x28].s;
        if (parameters->values[0x31].u != 0) {
            particleWork->angles.z = (s32)(lbl_80348F84 * (lbl_80348F78 * (f32)rand()));
        } else {
            particleWork->angles.z = (s32)(lbl_80348F88 * parameters->values[0x32].f);
        }
        if (emitterWork->motion != 0) {
            particleWork->motion = emitterWork->motion;
            particleWork->motionFrame = lbl_80348F80;
            particleWork->motionSpeed = emitterWork->motionSpeed;
            particleWork->unk19C = 1;
        }
        if (emitterWork->unkEC != 0) {
            particleWork->unkEC = emitterWork->unkEC;
        }
        task->state = 1;
        /* fallthrough */
    case 1:
        if (parameters->values[0x10].s <= -1) {
            memcpy(&particle->emitterMatrix, &emitter->particleTemplate.emitterMatrix, 0x40);
            particleWork->worldPosition = emitterWork->worldPosition;
            particleWork->worldAngles = emitterWork->worldAngles;
            if (emitter->orientationMode == 3) {
                particle->orientation = emitterWork->angles;
            }
        }
        particleAge = particle->age;
        if (particleAge < emitter->fadeInFrames) {
            particleWork->colorOffsets.alpha = emitter->fadeInStep * (f32)particleAge + lbl_80348F7C;
        } else if (particleAge == emitter->fadeInFrames) {
            particleWork->colorOffsets.alpha = lbl_80348F80;
        } else {
            lifetime = emitter->lifetime;
            if (particleAge > lifetime - emitter->fadeOutFrames) {
                particleWork->colorOffsets.alpha = emitter->fadeOutStep * (f32)(lifetime - particleAge) + lbl_80348F7C;
            } else if (particleAge == lifetime) {
                particleWork->colorOffsets.alpha = lbl_80348F7C;
            }
        }
        if (emitterWork->context != 0) {
            drawSuppressed = emitterWork->context->unk1A0;
        } else {
            drawSuppressed = 1;
        }
        if (drawSuppressed == 0) {
            if (particleWork->unk184 == 0) {
                localPosition = particle->localPosition;
                if (parameters->values[0x1B].u != 0) {
                    localPosition.x *= parameters->values[0x1C].f;
                    localPosition.z *= parameters->values[0x1D].f;
                }
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njSetMatrix(0, &particle->emitterMatrix);
                njUnitTransPortion(0);
                njCalcPoint(0, &localPosition, &particleWork->position);
                njPopMatrixEx();
                particleWork->position.x += particleWork->worldPosition.x;
                particleWork->position.y += particleWork->worldPosition.y;
                particleWork->position.z += particleWork->worldPosition.z;
            }
            if (particleWork->remainingFrames == 0) {
                fn_80291C44(&viewMatrix);
                njCalcVector(&viewMatrix, &particleWork->position, &viewPosition);
                njGetTranslation(&viewMatrix, &viewTranslation);
                cameraDepth = viewPosition.z + viewTranslation.z;
                screenClipRadius = lbl_80348F8C * (lbl_803118AC.distance * (particle->clipRadius * (lbl_80348F70 / cameraDepth)));
                njProjectScreen(0, &particleWork->position, screenPosition);
                screenPosition[0] = effScreenPlace(screenPosition[0]);
                if (screenPosition[0] < lbl_80348F90 + screenClipRadius && screenPosition[0] > -screenClipRadius &&
                    screenPosition[1] < lbl_80348F94 + screenClipRadius && screenPosition[1] > -screenClipRadius &&
                    cameraDepth >= lbl_80348F80) {
                    effDrawSmokeParticle(particleWork, emitterWork);
                }
            }
        }
        radialOrigin = lbl_802B1288;
        particle->localPosition.y = particle->speed * emitter->verticalSpeedFactor + particle->localPosition.y;
        radialDistance = particle->speed * emitter->radialSpeedFactor;
        if (__fabs(radialDistance) >= lbl_80348F98) {
            if (parameters->values[0x18].u == 0 || parameters->values[0x18].u == 4) {
                hasRadialDirection = effOffsetPointRadially(&particle->localPosition, &radialOrigin, 0, radialDistance);
            } else {
                radialOrigin.y = particle->localPosition.y;
                hasRadialDirection = effOffsetPointRadially(&particle->localPosition, &radialOrigin, 1, radialDistance);
            }
        }
        particle->speed += particle->acceleration;
        orbitAngle = particle->orbitStep;
        if ((orbitAngle != 0 || emitter->orbitAcceleration != 0) && hasRadialDirection != 0) {
            offsetX = particle->localPosition.x - radialOrigin.x;
            offsetZ = particle->localPosition.z - radialOrigin.z;
            if (offsetX != lbl_80348F80 || offsetZ != lbl_80348F80) {
                orbitSine = njSin(orbitAngle);
                orbitCosine = njCos(orbitAngle);
                particle->localPosition.x = offsetX * orbitCosine - offsetZ * orbitSine;
                particle->localPosition.z = offsetX * orbitSine + offsetZ * orbitCosine;
                particle->localPosition.x += radialOrigin.x;
                particle->localPosition.z += radialOrigin.z;
            }
            particle->heading = (s32)((u32)particle->heading - (u32)particle->orbitStep);
            particle->orbitStep = (s32)((u32)particle->orbitStep + (u32)emitter->orbitAcceleration);
        }
        particleWork->scale.x += emitterWork->scaleModifier.x;
        particleWork->scale.y += emitterWork->scaleModifier.y;
        particleWork->scale.z += emitterWork->scaleModifier.z;
        particle->clipRadius += particle->clipRadiusStep;
        if (particleWork->scale.x < lbl_80348F80) particleWork->scale.x = lbl_80348F80;
        if (particleWork->scale.y < lbl_80348F80) particleWork->scale.y = lbl_80348F80;
        if (particleWork->scale.z < lbl_80348F80) particleWork->scale.z = lbl_80348F80;
        if (particleWork->scale.x == lbl_80348F80 && particleWork->scale.y == lbl_80348F80 &&
            particleWork->scale.z == lbl_80348F80) {
            task->state = 4;
            break;
        }
        if ((emitter->flags & 4) && particleWork->remainingFrames == 0) {
            if (particle->textureTicks == 0 && particle->textureIndex < emitter->textureFrameCount) {
                particle->textureIndex = (s32)((u32)particle->textureIndex + 1);
                if (particle->textureIndex == emitter->textureFrameCount && (emitter->flags & 1)) {
                    particle->textureIndex = 0;
                }
                if (particle->textureIndex < emitter->textureFrameCount) {
                    particle->textureTicks = (u32)effGetTextureFrameDuration(emitter->textureFrames, particle->textureIndex, emitter->textureFrameCount) - 1;
                }
            } else if (particle->textureIndex != emitter->textureFrameCount) {
                particle->textureTicks--;
            }
            if (particle->textureIndex == emitter->textureFrameCount && particle->textureIndex > 0) {
                particle->textureIndex = (s32)((u32)emitter->textureFrameCount - 1);
            }
        }
        if (particle->age == emitter->lifetime) {
            if (emitterTask->state != 1) {
                task->state = 4;
            } else {
                task->state = 2;
            }
        } else if (particleWork->remainingFrames == 0) {
            particle->age++;
        } else {
            particleWork->remainingFrames--;
        }
        break;
    case 4:
        if (particle != 0) memFreeField(particle);
        particleWork->taskPool = 0;
        particleWork->unk260 = 0;
        particleWork->unk25C = 0;
        task->state = 3;
        break;
    case 2:
        taskPoolReleaseSlot(emitterWork->taskPool, particleWork->poolSlot);
        /* fallthrough */
    case 0xFF:
        if (particle != 0) memFreeField(particle);
        particleWork->taskPool = 0;
        particleWork->unk260 = 0;
        particleWork->unk25C = 0;
        task->state = 5;
        /* fallthrough */
    case 5:
        effClearTaskCallback(task);
        callbackCleared = 1;
        break;
    case 0xFE:
        break;
    default:
        if (emitterTask->state == 1) {
            taskPoolReleaseSlot(emitterWork->taskPool, particleWork->poolSlot);
            task->state = 5;
        }
        break;
    }
    if (emitter != 0 && callbackCleared == 0) {
        emitterWork->processedParticles++;
    }
    if (emitter != 0 && (u32)emitterWork->processedParticles == emitterWork->taskPool->count && (emitter->flags & 2)) {
        drawStatePop(0);
    }
}
