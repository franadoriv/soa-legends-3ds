#include "game/effect/eff_model.h"
#include "game/effect/eff_screen_edges.h"
#include "game/memory.h"

/* [V] Two private state words at 80346D10, observed in 800BC960/800BD9E4.
 * The private numeric tail is emitted from the literals in the bodies below. */
s32 lbl_80346D10[2];

f64 fabs(f64);

void *effCreateUvSnapshot(void *);
f64 ceil(f64);
void * mldFindMotionWithAppends(void *, s32);
u32 fldScrollEffectModelUV(void *, s32, s32, s32);
void effDrawModelAndAdvanceMotion(void *, s32, u32);
void effSetControllerTransform(void *, void *);
f32 effCalcScaledModelRadius(s32, void *, void *);
f32 effColorByteToSignedFloat(s32);
void taskPoolDestroyTasks(void *, s32);
void taskPoolReleaseSlot(void *, s32);
void setBlendModeFactors(void *, s32, u8 *);
void effUpdateWorldTransformAndMatrix(void *, void *);
void calcCirclePointXZ(void *, void *, s32, f32);
void effMatrixToAnglesYXZ(void *, void *);
void vecCalcDirectionAnglesMasked(void *, void *, void *, s32, s32);
void * eff_getTexture(void *);
void effInitAttachmentFromParameters(void *);
void disableFog(void);
void fogSetColorAndDistance(u32, f32);
s32 fldEnvUpdateActorVisibility(void *);
void mapReleaseTaskRecordAndCollider(EffectTask *);
s32 scptTskUpdateActor(void *);
void scptTskReleaseActor(void *);
s32 scptTskConsumeActorTaskRequest(void *);
s32 actorIsAttachmentActive(void *);
void actorSetSecondaryMotionById(s32, void *);
void * mldGetChunkPayload(void *);
void gfxPopClipZ(void);
void gfxPushClipZ(void);
void drawStatePop(void *);
s32 drawStatePush(void *);
void drawStateInitDefault(void *);
void lightSetPointParams(s32, s32, f32, f32, f32, f32, f32, f32, f32, f32);
void lightSetDirectionalParams(s32, f32, f32, f32, f32, f32, f32);
void lightSetAmbientParams(s32, f32, f32, f32);
void lightSetPrimaryParams(s32, f32, f32, f32, f32, f32, f32, f32, f32);
void debugPrintf(const char *format, ...);
u32 motionSampleTransformAtFrame(void *, void *, void *, void *, f32);
void modelClearTextureClamp(void *);
void modelRestoreUvAndFreeSnapshot(void *);
s32 texListRelease(void *, s32);
s32 texLoadTexList(void *);
void fn_80286EE8(void);
void fn_8028B498(void);
f32 njCos(s32);
f32 njSin(s32);
f32 fn_80291A5C(f32);
void njCalcPoint(void *, const void *, void *);
void njProjectScreen(s32, void *, void *);
void njRotateXYZ(void *, s32, s32, s32);
void njTranslate(void *, f32, f32, f32);
void njUnitMatrix(void *);
void njPopMatrixEx(void);
void njPushMatrixEx(void);
void njRotateEx(void *, s32);
void njTranslateEx(void *);
void fn_80296E4C(u32);
void fn_80296EEC(s32, s32, s32);
void fn_80299040(void *);
void njClipZ(f32, f32);
extern s32 lbl_80311AD4[11];
extern f32 lbl_80347560;
void * memcpy(void *, const void *, u32);
s32 rand(void);
s32 scptTskInit(EffectTask *);

/* NON_MATCHING: eff_smoke3clip - Typed spawning loop and stack/register allocation remain different. */
void eff_smoke3clip(EffectTask *task) {
    EffectContext *context2;
    EffectParticleEmitterController *emitter2;
    EffectParameters *parameters;
    EffectPoint *point;
    EffectPoint *emissionPoint;
    EffectPool *pool;
    EffectTask *particleTask;
    EffectTexture *texture2;
    EffectTexture *texture3;
    EffectWork *work;
    EffectWork *particleWork;
    f32 scaleX;
    f32 scaleY;
    f32 scaleZ;
    f32 spawnRadius;
    s16 emissionFrames;
    s32 pointsAreNull;
    s32 controllerIsNull;
    s32 attachmentMode;
    s32 spawnDelay;
    s32 spawnIntervalRange;
    s32 pointIndex;
    /* [V] 800B98C4-9978: a skipped assignment has area 500..599;
     * the identical, call-free area recheck exits before the R28 read. */
    s32 scriptUpdated;
    s32 isBattleArea;
    s32 isBattleAreaWithoutPool;
    s32 isBattleAreaForStart;
    u8 state;
    EffectParticleEmitterController *emitter;
    void *emitterBuffer;
    EffectParticleEmitterController *activeEmitter;
    EffectParticle *particle;
    EffectParticle *spawnedParticle;

    work = task->work;
    parameters = work->resource->parameters;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if ((u32) work->resource->parameters->count < 0x37U) {
            task->state = 4;
        } else {
            scptTskInit(task);
            context2 = work->context;
            if (context2 != 0) {
                context2->unk1A0 = 0;
                context2->unk260[0] = effScriptDrawNoOp;
                context2->unk31C = effFinishEffectCycle;
            }
            effInitAttachmentFromParameters(work);
            motionSetByIndex(work, 0, lbl_80348F70);
            motionSetSecondaryByIndex(work, 1);
            work->texture = eff_getTexture(work);
            texture2 = work->texture;
            if (texture2 != 0) {
                texLoadTexList(texture2);
            }
            emitter2 = memCallocField(1, 0x108U);
            effInitSmokeEmitterController(work, emitter2);
            work->unk260 = emitter2;
            if ((u32) parameters->values[0x11].s != 0U) {
                task->work->startPending = 1;
                task->state = 2;
            } else {
                task->work->stopPending = 1;
                task->state = 1;
            }
        case 0x1:
            pool = work->taskPool;
            emitter = work->unk260;
            if (pool != 0) {
                if ((u32) pool->count != 0) {
                    task->state = 2;
                    scriptUpdated = scptTskUpdateActor(work);
                    effUpdateWorldTransformAndMatrix(work, &emitter->particleTemplate.emitterMatrix);
                    task->state = 1;
                    if (emitter->flags & 2) {
                        work->processedParticles = 0;
                        fn_80299040(work->texture);
                        drawStatePush(&emitter->drawState);
                    }
                } else {
                    isBattleArea = 0;
                    if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                        isBattleArea = 1;
                    }
                    if (((u32) (-isBattleArea | isBattleArea) >> 0x1FU) == 0) {
                        scriptUpdated = scptTskUpdateActor(work);
                    }
                }
            } else {
                isBattleAreaWithoutPool = 0;
                if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                    isBattleAreaWithoutPool = 1;
                }
                if (((u32) (-isBattleAreaWithoutPool | isBattleAreaWithoutPool) >> 0x1FU) == 0) {
                    scriptUpdated = scptTskUpdateActor(work);
                }
            }
            isBattleAreaForStart = 0;
            if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                isBattleAreaForStart = 1;
            }
            if ((((u32) (-isBattleAreaForStart | isBattleAreaForStart) >> 0x1FU) == 0) && (scriptUpdated != 0) && ((u32) parameters->values[0x11].s != 0U) && (scptTskConsumeActorTaskRequest(work) == 1)) {
                task->work->startPending = 1;
                task->state = 2;
            }
        }
        break;
    case 0x2:
        activeEmitter = work->unk260;
        if ((s8) (u8) work->startPending != 0) {
            attachmentMode = (s32)((f32)fabs((f32)parameters->values[0x10].s));
            if (attachmentMode == 1) {
                effSetControllerTransform(work, &parameters->values[8]);
            } else if (attachmentMode == 0) {
                work->context->unk178 = 0;
            }
            taskPoolDestroyTasks(work->taskPool, (s32) work->poolCapacity);
            effResetEmissionPoints(work);
            work->startPending = 0;
        }
        scptTskUpdateActor(work);
        effUpdateWorldTransformAndMatrix(work, &activeEmitter->particleTemplate.emitterMatrix);
        scaleX = work->scale.x;
        work->scaleModifier.x = (scaleX * activeEmitter->scaleRatio) - scaleX;
        scaleY = work->scale.y;
        work->scaleModifier.y = (scaleY * activeEmitter->scaleRatio) - scaleY;
        scaleZ = work->scale.z;
        work->scaleModifier.z = (scaleZ * activeEmitter->scaleRatio) - scaleZ;
        emissionFrames = work->remainingFrames;
        if (emissionFrames > 0) {
            work->remainingFrames = emissionFrames - 1;
            goto block_55;
        }
        if (emissionFrames == 0) {
            task->work->stopPending = 1;
            task->state = 1;
            if (activeEmitter->flags & 2) {
                work->processedParticles = 0;
                fn_80299040(work->texture);
                drawStatePush(&activeEmitter->drawState);
            }
        } else {
block_55:
            emissionPoint = work->unk25C;
            pointIndex = 0;
            while (pointIndex < (s32) work->emissionPointCount) {
                spawnDelay = emissionPoint->spawnDelay;
                if (spawnDelay == 0) {
                    particleTask = effFindReusableTask(work->taskPool, (s32) work->poolCapacity);
                    if (particleTask != 0) {
                        particleTask->state = 6;
                    } else {
                        particleTask = effCreateParticleTask(task, effSmoke3ClipParticleTask, work->unk178, work->resource);
                        particleTask->work->poolSlot = taskPoolInsertFirstFree(work->taskPool, particleTask, work->poolCapacity);
                    }
                    particleTask->work->unk260 = memCallocField(1, 0x80U);
                    particle = particleTask->work->unk260;
                    *particle = activeEmitter->particleTemplate;
                    particle->speed = (f32) ((activeEmitter->speedRandomRange * (lbl_80348F78 * (f32) rand())) + particle->speed);
                    particle->acceleration = (f32) ((activeEmitter->accelerationRandomRange * (lbl_80348F78 * (f32) rand())) + particle->acceleration);
                    spawnRadius = parameters->values[0x19].f;
                    spawnedParticle = particleTask->work->unk260;
                    if ((u32) parameters->values[0x1F].s != 0U) {
                        if (spawnRadius != lbl_80348F80) {
                            calcCirclePointXZ(emissionPoint, &lbl_802B127C, (s32)(((f32) (s32)(work->unk25C->arcDegrees) * (lbl_80348F78 * (f32) rand()))), spawnRadius);
                            spawnedParticle->heading = (s32)((lbl_80348F88 * (-work->unk25C->arcDegrees - 90.0f)));
                        }
                    } else {
                        spawnedParticle->heading = (s32)(0xFFFFC000U - (u32)emissionPoint->angle);
                    }
                    particleWork = particleTask->work;
                    particleWork->position.x = emissionPoint->position.x;
                    particleWork->position.y = emissionPoint->position.y;
                    particleWork->position.z = emissionPoint->position.z;
                    if (spawnRadius != lbl_80348F80) {
                        effOffsetPointRadially(&particleTask->work->position, &lbl_802B127C, 1, work->spawnRadiusRandomRange * (lbl_80348F78 * (f32) rand()));
                    }
                    spawnIntervalRange = (s32)(parameters->values[0x2C].u - parameters->values[0x2D].u);
                    if (spawnIntervalRange < 0) {
                        spawnIntervalRange = 0;
                    }
                    emissionPoint->spawnDelay = (s32)(parameters->values[0x2D].u + (u32)(s32)(((f32) spawnIntervalRange * (lbl_80348F78 * (f32) rand()))));
                    if ((s32) emissionPoint->spawnDelay == 0) {
                        emissionPoint->spawnDelay = 1;
                    }
                } else {
                    emissionPoint->spawnDelay = (s32)((u32)spawnDelay - 1U);
                }
                emissionPoint++;
                pointIndex += 1;
            }
            if (activeEmitter->flags & 2) {
                work->processedParticles = 0;
                fn_80299040(work->texture);
                drawStatePush(&activeEmitter->drawState);
            }
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        if ((s32) work->unk1DC == 0) {
            texture3 = work->texture;
            if ((texture3 != 0) && ((void *) texture3->unk0->unk8 != 0)) {
                texListRelease(texture3, 0);
            }
        }
        point = work->unk25C;
        emitterBuffer = work->unk260;
        pointsAreNull = point == 0;
        if ((pointsAreNull == 0) && (pointsAreNull == 0)) {
            memFreeField(point);
        }
        controllerIsNull = emitterBuffer == 0;
        if ((controllerIsNull == 0) && (controllerIsNull == 0)) {
            memFreeField(emitterBuffer);
        }
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->resource->parameters->count >= 0x37U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

void effConfigureModelExColor(EffectWork *work, EffectModelController *controller) {
    EffectParameters *parameters;

    parameters = work->resource->parameters;
    if (controller->flags & 4) {
        controller->spriteAlpha = 0;
        setBlendModeFactors(&controller->drawState, parameters->values[0x13].s, &controller->spriteAlpha);
        if ((u32) parameters->values[0x27].s == 3U) {
            controller->sprite.unkC = 1;
        } else {
            controller->sprite.unkC = 0;
        }
        controller->sprite.color.r = (u8) parameters->values[0x14].s;
        controller->sprite.color.g = (u8) parameters->values[0x15].s;
        controller->sprite.color.b = (u8) parameters->values[0x16].s;
        if (((u8) controller->sprite.color.r != 0) || ((u8) controller->sprite.color.g != 0) || ((u8) controller->sprite.color.b != 0)) {
            controller->sprite.unk10 = 1;
        } else {
            controller->sprite.unk10 = 0;
        }
        controller->sprite.texture = work->texture;
        controller->sprite.unkA = (s16) parameters->values[0x4F].s;
        return;
    }
    work->colorOffsets.red = effColorByteToSignedFloat((s32) (u8) parameters->values[0x14].s);
    work->colorOffsets.green = effColorByteToSignedFloat((s32) (u8) parameters->values[0x15].s);
    work->colorOffsets.blue = effColorByteToSignedFloat((s32) (u8) parameters->values[0x16].s);
    if ((lbl_80348F7C == work->colorOffsets.red) && (lbl_80348F7C == work->colorOffsets.green) && (lbl_80348F7C == work->colorOffsets.blue)) {
        work->colorOffsets.red = work->colorOffsets.green = work->colorOffsets.blue = lbl_80348F80;
    }
    if ((u32) parameters->values[0x18].s != 0U) {
        work->unk176 = 0;
        return;
    }
    work->unk176 = 3;
}

/* NON_MATCHING: effAdvanceModelExLifetimeAndMotion - pass 1: ordered motion-limit comparisons and branch layout remain different. */
void effAdvanceModelExLifetimeAndMotion(EffectWork *work, EffectModelController *controller) {
    EffectMotion *motion;
    f32 motionFrame;
    f32 motionSpeed;
    f32 forwardFrame;
    u32 flags;
    u32 frameCount;
    u32 lifetimeFlags;
    u8 motionEndState;

    if (((s32) controller->age >= (s16) controller->lifetime) && ((s16) work->remainingFrames == 0)) {
        lifetimeFlags = controller->flags;
        if (lifetimeFlags & 0x400) {
            controller->age = 0;
            controller->textureIndex = 0;
            controller->textureTicks = 0;
            work->motionEndState = 0;
            controller->flags &= 0xFFFFFF7F;
            controller->flags &= 0xFFFFDFFF;
            work->animatedScale.x = work->scale.x;
            work->animatedScale.y = work->scale.y;
            work->animatedScale.z = work->scale.z;
        } else {
            controller->flags = lifetimeFlags | 1;
        }
    } else {
        controller->age = (s32)((u32)controller->age + 1U);
    }
    flags = controller->flags;
    if (!(flags & 1) && !(flags & 0x200) && (motion = work->motion, ((motion == 0) == 0)) && (motionEndState = work->motionEndState, ((motionEndState == 3) == 0))) {
        if (motionEndState == 1) {
            work->motionFrame = lbl_80348F80;
        } else if (motionEndState == 2) {
            work->motionFrame = (f32) motion->frameCount - lbl_80348F70;
        }
        motionSpeed = work->motionSpeed;
        if (lbl_80348F80 < motionSpeed) {
            frameCount = work->motion->frameCount;
            forwardFrame = work->motionFrame;
                        if (forwardFrame >= ((f32) frameCount - 1.001f)) {
                work->motionSpeed = lbl_80348F80;
                work->motionEndState = 3;
                return;
            }
            if ((forwardFrame + motionSpeed) > ((f32) frameCount - lbl_80348F70)) {
                work->motionEndState = 2;
            }
        } else {
            motionFrame = work->motionFrame;
            if (motionFrame < fabs(motionSpeed)) {
                if (lbl_80348F80 != motionFrame) {
                    work->motionEndState = 1;
                    return;
                }
                work->motionSpeed = lbl_80348F80;
                work->motionEndState = 3;
                return;
            }
            if ((motionFrame + motionSpeed) < lbl_80348F80) {
                work->motionEndState = 1;
            }
        }
    }
}

/* NON_MATCHING: effDrawModelTrail - pass 1: typed trail snapshots and structured list traversal change saved registers. */
void effDrawModelTrail(EffectWork *work, EffectModelController *controller) {
    EffectVec savedScale;
    EffectAngles savedAngles;
    EffectVec savedPosition;
    f32 fogDistance;
    f32 savedAlpha;
    EffectTrail *previousTrail;
    EffectTrail *trail;

    previousTrail = 0;
    savedAlpha = work->colorOffsets.alpha;
    trail = work->unk260;
    work->unk2C = 0;
    fogDistance = controller->trailFogDistance;
    savedPosition.x = work->position.x;
    savedPosition.y = work->position.y;
    savedPosition.z = work->position.z;
    savedAngles.x = work->angles.x;
    savedAngles.y = work->angles.y;
    savedAngles.z = work->angles.z;
    savedScale.x = work->scale.x;
    savedScale.y = work->scale.y;
    savedScale.z = work->scale.z;
    if (fogDistance != lbl_80348F80) {
        fogSetColorAndDistance(controller->trailFogColor.u, fogDistance);
    }
    while (trail != 0) {
        trail->remainingFrames = (s16) (trail->remainingFrames - 1);
        if ((s16) trail->remainingFrames <= (s16) controller->trailFadeFrames) {
            work->position.x = trail->position.x;
            work->position.y = trail->position.y;
            work->position.z = trail->position.z;
            work->angles.x = trail->angles.x;
            work->angles.y = trail->angles.y;
            work->angles.z = trail->angles.z;
            work->scale.x = trail->scale.x;
            work->scale.y = trail->scale.y;
            work->scale.z = trail->scale.z;
            work->motionFrame = trail->motionFrame;
            work->colorOffsets.alpha = trail->alpha;
            effDrawModelAndAdvanceMotion(work, (s32) trail->textureIndex, work->texture->unk4);
            if ((s16) trail->remainingFrames <= 0) {
                if (trail != 0) {
                    memFreeField(trail);
                    trail = 0;
                }
                if (previousTrail != 0) {
                    previousTrail->next = 0;
                } else {
                    work->unk260 = 0;
                }
            } else {
                previousTrail = trail;
                trail->alpha = (f32) (trail->alpha - trail->alphaStep);
                trail = trail->next;
            }
        } else {
            previousTrail = trail;
            trail = trail->next;
        }
    }
    if (controller->trailFogDistance != lbl_80348F80) {
        disableFog();
    }
    work->colorOffsets.alpha = savedAlpha;
    work->position.x = savedPosition.x;
    work->position.y = savedPosition.y;
    work->position.z = savedPosition.z;
    work->angles.x = savedAngles.x;
    work->angles.y = savedAngles.y;
    work->angles.z = savedAngles.z;
    work->scale.x = savedScale.x;
    work->scale.y = savedScale.y;
    work->scale.z = savedScale.z;
}

/* NON_MATCHING: effDrawSpriteTrail - pass 1: structured trail traversal and typed render arguments change register allocation. */
void effDrawSpriteTrail(EffectWork *work, EffectModelController *controller) {
    f32 fogDistance;
    EffectTrail *previousTrail;
    EffectTrail *trail;

    previousTrail = 0;
    fogDistance = controller->trailFogDistance;
    trail = work->unk260;
    if (fogDistance != lbl_80348F80) {
        fogSetColorAndDistance(controller->trailFogColor.u, fogDistance);
    }
    while (trail != 0) {
        trail->remainingFrames = (s16) (trail->remainingFrames - 1);
        if ((s16) trail->remainingFrames <= (s16) controller->trailFadeFrames) {
            controller->sprite.width = trail->scale.x;
            controller->sprite.height = trail->scale.y;
            controller->sprite.color.a = effSignedColorFloatToByte(trail->alpha);
            effDrawSpriteQuad(&controller->sprite, (EffectVec *) trail, &trail->angles);
            if ((s16) trail->remainingFrames <= 0) {
                if (trail != 0) {
                    memFreeField(trail);
                    trail = 0;
                }
                if (previousTrail != 0) {
                    previousTrail->next = 0;
                } else {
                    work->unk260 = 0;
                }
            } else {
                previousTrail = trail;
                trail->alpha = (f32) (trail->alpha - trail->alphaStep);
                trail = trail->next;
            }
        } else {
            previousTrail = trail;
            trail = trail->next;
        }
    }
    if (controller->trailFogDistance != lbl_80348F80) {
        disableFog();
    }
}

/* NON_MATCHING: effDrawModelExWithTrail - pass 1: explicit signed mode cases and typed trail copies change branch layout. */
void effDrawModelExWithTrail(EffectWork *work, EffectModelController *controller) {
    EffectTexture *texture;
    f32 savedMotionFrame;
    f32 trailAlpha;
    s16 spawnTicks;
    u32 trailFlags;
    u32 textureFlags;
    u8 billboardMode;
    EffectTrail *trail;
    EffectTrail *allocatedTrail;

    billboardMode = (u8) controller->billboardMode;
    switch ((s8) billboardMode) {
    case 1:
    case 2:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 3);
        break;
    case 3:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 1);
        break;
    case 4:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 2);
        break;
    case 5:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 4);
        break;
    default:
        break;
    }
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    if ((s8) (u8) controller->billboardMode == 0) {
        njRotateEx(&controller->baseAngles, 0);
        njRotateEx(&work->angles, 1);
        effMatrixToAnglesYXZ(0, &work->angles);
    }
    njRotateEx(&work->worldAngles, 0);
    njRotateEx(&work->angles, 1);
    effMatrixToAnglesZYX(0, &work->matrixAngles);
    njPopMatrixEx();
    controller->textureIndex = effGetTextureFrameId(controller->textureFrames, controller->textureIndex, controller->textureFrameCount);
    if ((controller->flags & 0x100) && ((savedMotionFrame = work->motionFrame, effDrawModelTrail(work, controller), work->motionFrame = savedMotionFrame, trailFlags = controller->flags, (((trailFlags & 0x1000) == 0) == 0)) || (trailFlags & 0x2000))) {
        spawnTicks = controller->trailSpawnTicks;
        if (spawnTicks == 0) {
            allocatedTrail = memCallocField(1, 0x38U);
            trail = allocatedTrail;
            if (trail == 0) {
                debugPrintf(lbl_802B1294);
            }
            trail->position.x = (f32) work->position.x;
            trail->position.y = (f32) work->position.y;
            trail->position.z = (f32) work->position.z;
            trail->angles.x = (s32) work->angles.x;
            trail->angles.y = (s32) work->angles.y;
            trail->angles.z = (s32) work->angles.z;
            trail->scale.x = (f32) work->scale.x;
            trail->scale.y = (f32) work->scale.y;
            trail->scale.z = (f32) work->scale.z;
            trailAlpha = controller->trailAlphaFactor * (lbl_80348F70 + work->colorOffsets.alpha);
            trail->alpha = (f32) (trailAlpha - lbl_80348F70);
            trail->alphaStep = (f32) (trailAlpha / (f32) controller->trailFadeFrames);
            trail->textureIndex = (s16) controller->textureIndex;
            trail->remainingFrames = (s16) (controller->trailFadeFrames + controller->trailDelay);
            trail->motionFrame = (f32) work->motionFrame;
            trail->next = (void *) work->unk260;
            work->unk260 = trail;
            controller->trailSpawnTicks = controller->trailSpawnInterval;
        } else {
            controller->trailSpawnTicks = spawnTicks - 1;
        }
    }
    texture = work->texture;
    if (texture != 0) {
        textureFlags = texture->unk4;
    } else {
        textureFlags = 0;
    }
    if ((s32) controller->textureTicks >= 0) {
        effDrawModelAndAdvanceMotion(work, controller->textureIndex, textureFlags);
        return;
    }
    effDrawModelAndAdvanceMotion(work, 0, textureFlags);
}

/* NON_MATCHING: effDrawModelExSpriteWithTrail - Typed trail copies and instruction scheduling remain different. */
void effDrawModelExSpriteWithTrail(EffectWork *work, EffectModelController *controller) {
    f32 scaleFactorX;
    f32 scaleFactorY;
    f32 trailAlpha;
    s16 scrollUForLowerWrap;
    s16 scrollUForUpperWrap;
    s16 scrollVForLowerWrap;
    s16 scrollVForUpperWrap;
    s16 spawnTicks;
    u32 trailFlags;
    u8 billboardMode;
    EffectTrail *trail;
    EffectTrail *allocatedTrail;

    work->scrollU = work->scrollU + work->scrollStepU;
    work->scrollV += work->scrollStepV;
    scrollUForLowerWrap = work->scrollU;
    if (scrollUForLowerWrap < -0xFF) {
        work->scrollU = scrollUForLowerWrap + 0x1FF;
    }
    scrollUForUpperWrap = work->scrollU;
    if (scrollUForUpperWrap > 0xFF) {
        work->scrollU = scrollUForUpperWrap - 0x1FF;
    }
    scrollVForLowerWrap = work->scrollV;
    if (scrollVForLowerWrap < -0xFF) {
        work->scrollV = scrollVForLowerWrap + 0x1FF;
    }
    scrollVForUpperWrap = work->scrollV;
    if (scrollVForUpperWrap > 0xFF) {
        work->scrollV = scrollVForUpperWrap - 0x1FF;
    }
    controller->sprite.scrollU = work->scrollU;
    controller->sprite.scrollV = work->scrollV;
    billboardMode = (u8) controller->billboardMode;
    switch ((s8) billboardMode) {
    case 1:
    case 2:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 3);
        break;
    case 3:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 1);
        break;
    case 4:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 2);
        break;
    case 5:
        effCopyCameraAnglesMasked(&work->position, &work->angles, 4);
        break;
    default:
        break;
    }
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    if ((s8) (u8) controller->billboardMode == 0) {
        njRotateEx(&controller->baseAngles, 0);
        njRotateEx(&work->angles, 1);
        effMatrixToAnglesYXZ(0, &work->angles);
    }
    njRotateEx(&work->worldAngles, 0);
    njRotateEx(&work->angles, 1);
    effMatrixToAnglesZYX(0, &work->matrixAngles);
    njPopMatrixEx();
    controller->sprite.width = work->scale.x;
    controller->sprite.height = work->scale.y;
    scaleFactorX = work->scaleModifier.x;
    if (scaleFactorX != lbl_80348F80) {
        controller->sprite.width *= scaleFactorX;
    }
    scaleFactorY = work->scaleModifier.y;
    if (scaleFactorY != lbl_80348F80) {
        controller->sprite.height *= scaleFactorY;
    }
    if ((s32) controller->textureTicks >= 0) {
        controller->sprite.textureFrame = effGetTextureFrameId(controller->textureFrames, controller->textureIndex, controller->textureFrameCount);
    } else {
        controller->sprite.textureFrame = 0;
    }
    controller->sprite.color.a = (u8)(s32)((lbl_80348F70 + work->colorOffsets.alpha) * (f32) controller->spriteAlpha);
    drawStatePush(&controller->drawState);
    fn_80296E4C(0U);
    effDrawSpriteQuad(&controller->sprite, &work->position, &work->angles);
    if ((controller->flags & 0x100) && ((effDrawSpriteTrail(work, controller), trailFlags = controller->flags, (((trailFlags & 0x1000) == 0) == 0)) || (trailFlags & 0x2000))) {
        spawnTicks = controller->trailSpawnTicks;
        if (spawnTicks == 0) {
            allocatedTrail = memCallocField(1, 0x38U);
            trail = allocatedTrail;
            if (trail == 0) {
                debugPrintf(lbl_802B1294);
            }
            trail->position.x = (f32) work->position.x;
            trail->position.y = (f32) work->position.y;
            trail->position.z = (f32) work->position.z;
            trail->angles.x = (s32) work->angles.x;
            trail->angles.y = (s32) work->angles.y;
            trail->angles.z = (s32) work->angles.z;
            trail->scale.x = (f32) work->scale.x;
            trail->scale.y = (f32) work->scale.y;
            trail->scale.z = (f32) work->scale.z;
            trailAlpha = controller->trailAlphaFactor * (lbl_80348F70 + work->colorOffsets.alpha);
            trail->alpha = (f32) (trailAlpha - lbl_80348F70);
            trail->alphaStep = (f32) (trailAlpha / (f32) controller->trailFadeFrames);
            trail->textureIndex = (s16) controller->textureIndex;
            trail->remainingFrames = (s16) (controller->trailFadeFrames + controller->trailDelay);
            trail->motionFrame = (f32) work->motionFrame;
            trail->next = (void *) work->unk260;
            work->unk260 = trail;
            controller->trailSpawnTicks = controller->trailSpawnInterval;
        } else {
            controller->trailSpawnTicks = spawnTicks - 1;
        }
    }
    if ((EffectMotion *) work->motion != 0) {
        work->motionFrame += work->motionSpeed;
        if (lbl_80348F80 > work->motionSpeed) {
            if (lbl_80348F80 > work->motionFrame) {
                work->unk198 = 1;
                work->motionFrame = (f32) work->motion->frameCount - lbl_80348F70;
            }
        } else if (work->motionFrame > ((f32) work->motion->frameCount - lbl_80348F70)) {
            work->unk198 = 1;
            work->motionFrame = lbl_80348F80;
        }
    }
    drawStatePop(0);
}

/* NON_MATCHING: effUpdateModelExAnimation - pass 1: typed animation vectors change stack layout and register allocation. */
void effUpdateModelExAnimation(EffectWork *work, EffectModelController *controller) {
    EffectVec rotatedOffset;
    EffectVec motionScale;
    EffectAngles motionAngles;
    EffectVec motionPosition;
    EffectVec radialOrigin;
    EffectVec scaleFactor;
    EffectVec translation;
    EffectMotion *motion;
    f32 radialOffset;
    s16 fadeOutStart;
    s16 rotationEnd;
    s16 scrollStepU;
    s16 scaleStart1;
    s16 scaleStart2;
    s16 fadeStart;
    s32 translationAge;
    s32 textureTicks;
    s32 finalTextureIndex;
    s32 textureIndex;
    s32 finalTextureCount;
    s32 rotationAge;
    s32 translationFrames;
    s32 completedTranslationFrames;
    s32 fadeOutAge;
    s32 scaleAge1;
    s32 scaleAge2;
    s32 fadeAge;
    s32 nextTextureIndex;
    s32 trailAge;
    s32 textureFrameCount;
    s32 scrollAxes;
    u16 translationEnd;
    u16 translationStart;
    u32 trailFlags;
    u32 scaleFlags;
    u32 flags;

    translation.x = lbl_802B1168[0x33].f;
    translation.y = lbl_802B1168[0x34].f;
    translation.z = lbl_802B1168[0x35].f;
    flags = controller->flags;
    scaleFactor.x = lbl_802B1168[0x36].f;
    scaleFactor.y = lbl_802B1168[0x37].f;
    scaleFactor.z = lbl_802B1168[0x38].f;
    if (!(flags & 1) || (flags & 2)) {
        updateWorkWorldTransform(work);
        controller->basePosition.x = work->worldPosition.x;
        controller->basePosition.y = work->worldPosition.y;
        controller->basePosition.z = work->worldPosition.z;
        controller->baseAngles.x = work->worldAngles.x;
        controller->baseAngles.y = work->worldAngles.y;
        controller->baseAngles.z = work->worldAngles.z;
    }
    controller->position.x = controller->basePosition.x;
    controller->position.y = controller->basePosition.y;
    controller->position.z = controller->basePosition.z;
    radialOrigin.x = lbl_803119E0.x;
    radialOrigin.y = lbl_803119E0.y;
    radialOrigin.z = lbl_803119E0.z;
    radialOffset = controller->radialOffset;
    if (radialOffset != lbl_80348F80) {
        vecExtendFromOrigin(&controller->position, (EffectVec *) &radialOrigin, -radialOffset);
    }
    if (controller->flags & 4) {
        motion = work->motion;
        if (motion != 0) {
            motionPosition.x = lbl_802B1168[0x3C].f;
            motionPosition.y = lbl_802B1168[0x3D].f;
            motionPosition.z = lbl_802B1168[0x3E].f;
            motionAngles.x = lbl_802B1168[0x3F].s;
            motionAngles.y = lbl_802B1168[0x40].s;
            motionAngles.z = lbl_802B1168[0x41].s;
            motionScale.x = lbl_802B1168[0x42].f;
            motionScale.y = lbl_802B1168[0x43].f;
            motionScale.z = lbl_802B1168[0x44].f;
            motionSampleTransformAtFrame(motion, &motionPosition, &motionAngles, &motionScale, work->motionFrame);
            translation.x = motionPosition.x;
            translation.y = motionPosition.y;
            translation.z = motionPosition.z;
            scaleFactor.x = motionScale.x;
            scaleFactor.y = motionScale.y;
            scaleFactor.z = motionScale.z;
        }
    }
    if (controller->flags & 8) {
        translationAge = controller->age;
        translationStart = controller->translationStart;
        if (translationAge >= (s32) translationStart) {
            translationEnd = controller->translationEnd;
            if ((translationAge < (s32) translationEnd) || (translationEnd == 0)) {
                translationFrames = (s32)((u32)translationAge - translationStart + 1U);
                translation.x += controller->translationStep.x * (f32) translationFrames;
                translation.y += controller->translationStep.y * (f32) translationFrames;
                translation.z += controller->translationStep.z * (f32) translationFrames;
            } else if ((translationAge >= (s32) translationEnd) && (translationEnd != 0)) {
                completedTranslationFrames = (translationEnd - translationStart) + 1;
                translation.x = (controller->translationStep.x * (f32) completedTranslationFrames) + translation.x;
                translation.y = (controller->translationStep.y * (f32) completedTranslationFrames) + translation.y;
                translation.z = (controller->translationStep.z * (f32) completedTranslationFrames) + translation.z;
            }
        }
    }
    if (controller->flags & 0x20) {
        scaleAge1 = controller->age;
        scaleStart1 = controller->scaleStart1;
        if ((scaleAge1 >= scaleStart1) && (scaleAge1 < (s32) (scaleStart1 + controller->scaleFrames1))) {
            work->animatedScale.x += controller->scaleStep1.x;
            work->animatedScale.y += controller->scaleStep1.y;
            work->animatedScale.z += controller->scaleStep1.z;
        }
    }
    if (controller->flags & 0x40) {
        scaleAge2 = controller->age;
        scaleStart2 = controller->scaleStart2;
        if ((scaleAge2 >= scaleStart2) && (scaleAge2 < (s32) (scaleStart2 + controller->scaleFrames2))) {
            work->animatedScale.x += controller->scaleStep2.x;
            work->animatedScale.y += controller->scaleStep2.y;
            work->animatedScale.z += controller->scaleStep2.z;
        }
    }
    scaleFlags = controller->flags;
    if ((scaleFlags & 0x20) || (scaleFlags & 0x40)) {
        if (work->animatedScale.x < lbl_80348F80) {
            work->animatedScale.x = lbl_80348F80;
        }
        if (work->animatedScale.y < lbl_80348F80) {
            work->animatedScale.y = lbl_80348F80;
        }
        if (work->animatedScale.z < lbl_80348F80) {
            work->animatedScale.z = lbl_80348F80;
        }
    }
    if (!(controller->flags & 0x80)) {
        fadeAge = controller->age;
        fadeStart = controller->fadeInStart;
        if (fadeAge >= fadeStart) {
            if (fadeAge < (s32) (fadeStart + controller->fadeInFrames)) {
                work->colorOffsets.alpha = (controller->fadeInStep * (f32) ((fadeAge - fadeStart) + 1)) + lbl_80348F7C;
            } else {
                work->colorOffsets.alpha = lbl_80348F80;
                controller->flags |= 0x80;
            }
        } else {
            work->colorOffsets.alpha = lbl_80348F7C;
        }
    } else {
        fadeOutStart = controller->fadeOutStart;
        if (fadeOutStart > 1) {
            fadeOutAge = controller->age;
            if (fadeOutAge > fadeOutStart) {
                work->colorOffsets.alpha = controller->fadeOutStep * (f32) (fadeOutAge - fadeOutStart);
            }
        }
    }
    if (work->colorOffsets.alpha < lbl_80348F7C) {
        work->colorOffsets.alpha = lbl_80348F7C;
    }
    if ((EffectTexture *) work->texture != 0) {
        textureTicks = controller->textureTicks;
        if (textureTicks >= 0) {
            if ((textureTicks == 0) && (textureIndex = controller->textureIndex, ((textureIndex < (s32) controller->textureFrameCount) != 0))) {
                controller->textureIndex = textureIndex + 1;
                if (((s32) controller->textureIndex == (s32) controller->textureFrameCount) && (controller->flags & 2)) {
                    controller->textureIndex = 0;
                }
                nextTextureIndex = controller->textureIndex;
                textureFrameCount = controller->textureFrameCount;
                if (nextTextureIndex < textureFrameCount) {
                    controller->textureTicks = (s32)((u32)effGetTextureFrameDuration(controller->textureFrames, nextTextureIndex, textureFrameCount) - 1U);
                }
            } else if ((s32) controller->textureIndex != (s32) controller->textureFrameCount) {
                controller->textureTicks -= 1;
            }
            finalTextureIndex = controller->textureIndex;
            finalTextureCount = controller->textureFrameCount;
            if ((finalTextureIndex == finalTextureCount) && (finalTextureIndex > 0)) {
                controller->textureIndex = finalTextureCount - 1;
            }
        }
    }
    if (controller->flags & 0x10) {
        rotationAge = controller->age;
        if ((rotationAge >= (s16) controller->rotationStart) && ((rotationEnd = controller->rotationEnd, ((rotationAge < rotationEnd) != 0)) || (rotationEnd == 0))) {
            controller->accumulatedAngles.z = (s32)((u32)controller->accumulatedAngles.z + (u32)controller->rotationStep.z);
            if ((s8) (u8) controller->billboardMode == 0) {
                controller->accumulatedAngles.x = (s32)((u32)controller->accumulatedAngles.x + (u32)controller->rotationStep.x);
                controller->accumulatedAngles.y = (s32)((u32)controller->accumulatedAngles.y + (u32)controller->rotationStep.y);
            }
        }
    }
    scrollAxes = -1;
    if (!(controller->flags & 4)) {
        scrollStepU = work->scrollStepU;
        if ((scrollStepU != 0) && ((s16) work->scrollStepV != 0)) {
            scrollAxes = 2;
        } else if (scrollStepU != 0) {
            scrollAxes = 0;
        } else if ((s16) work->scrollStepV != 0) {
            scrollAxes = 1;
        }
        if (scrollAxes != -1) {
            modelClearTextureClamp(work->modelNode);
            fldScrollEffectModelUV(work->modelNode, (s32) work->scrollStepU, (s32) work->scrollStepV, scrollAxes);
        }
    }
    trailFlags = controller->flags;
    if ((trailFlags & 0x100) && !(trailFlags & 0x1000)) {
        trailAge = controller->age;
        if (trailAge >= (s16) controller->trailStart) {
            if (trailAge >= (s16) controller->trailEnd) {
                controller->flags = trailFlags & 0xFFFFDFFF;
            } else {
                controller->flags = trailFlags | 0x2000;
            }
        }
    }
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njRotateEx(&controller->baseAngles, 0);
    njCalcPoint(0, &translation, &rotatedOffset);
    controller->position.x += rotatedOffset.x;
    controller->position.y += rotatedOffset.y;
    controller->position.z += rotatedOffset.z;
    work->animationOffset.x = translation.x;
    work->animationOffset.y = translation.y;
    work->animationOffset.z = translation.z;
    njPopMatrixEx();
    njRotateEx(&controller->accumulatedAngles, 0);
    effMatrixToAnglesYXZ(0, &controller->angles);
    work->scaleModifier.x = scaleFactor.x;
    work->scaleModifier.y = scaleFactor.y;
    work->scaleModifier.z = scaleFactor.z;
    njPopMatrixEx();
}

/* NON_MATCHING: effResetModelExAnimation - pass 1: full-word frame lookup and typed vector copies change scheduling. */
void effResetModelExAnimation(EffectTask *task, EffectModelController *controller) {
    EffectNode *modelNode;
    EffectParameters *parameters;
    EffectWork *work;
    s32 textureFrameCount;

    work = task->work;
    parameters = work->resource->parameters;
    if (controller->flags & 0x800) {
        work->unk176 = 0;
    } else {
        work->unk176 = 3;
    }
    controller->flags &= 0xFFFFFF7F;
    controller->flags &= 0xFFFFFFFE;
    controller->flags &= 0xFFFFDFFF;
    controller->textureIndex = 0;
    controller->age = 0;
    textureFrameCount = controller->textureFrameCount;
    if (textureFrameCount > 1) {
        controller->textureTicks = (s32)((u32)effGetTextureFrameDuration(controller->textureFrames, controller->textureIndex, controller->textureFrameCount) + 1U);
    } else {
        controller->textureTicks = -1;
    }
    work->motionEndState = 0;
    updateWorkWorldTransform(work);
    work->animatedScale.x = work->scale.x;
    work->animatedScale.y = work->scale.y;
    work->animatedScale.z = work->scale.z;
    controller->basePosition.x = work->worldPosition.x;
    controller->basePosition.y = work->worldPosition.y;
    controller->basePosition.z = work->worldPosition.z;
    controller->baseAngles.x = work->worldAngles.x;
    controller->baseAngles.y = work->worldAngles.y;
    controller->baseAngles.z = work->worldAngles.z;
    controller->accumulatedAngles.z = 0;
    controller->accumulatedAngles.y = 0;
    controller->accumulatedAngles.x = 0;
    work->scrollV = 0;
    work->scrollU = 0;
    controller->drawState.unk24 = work->unk2C;
    work->motionSpeed = parameters->values[0x1C].f;
    work->motionFrame = lbl_80348F80;
    work->unk198 = 0;
    if ((s16) controller->fadeOutStart == 1) {
        work->remainingFrames = -1;
    } else {
        work->remainingFrames = 0;
    }
    if (!(controller->flags & 4)) {
        modelNode = work->modelNode;
        if ((modelNode != 0) && ((EffectPoint *) work->unk25C == 0)) {
            work->unk25C = effCreateUvSnapshot(mldGetChunkPayload(modelNode));
        }
    }
}

/* NON_MATCHING: effInitModelExController - pass 1: typed parameter views and ordered magnitude tests change flags and pool placement. */
void effInitModelExController(EffectWork *work, EffectModelController *controller) {
    EffectParameters *parameters;
    s32 modelMode;
    s32 cameraAngleMode;
    s32 useSprite;

    parameters = work->resource->parameters;
    controller->flags = 0;
    effInitParameterFlags(work);
    useSprite = 0;
    work->animatedScale.x = work->scale.x;
    work->animatedScale.y = work->scale.y;
    work->animatedScale.z = work->scale.z;
    modelMode = work->resource->parameters->values[0x12].s;
    if (((u32) modelMode == 0U) || (((u32) modelMode == 1U) && ((EffectNode *) work->modelNode == 0))) {
        useSprite = 1;
    }
    if (useSprite != 0) {
        controller->flags |= 4;
    }
    drawStateInitDefault(&controller->drawState);
    effConfigureModelExColor(work, controller);
    if ((u32) parameters->values[0x17].s != 0U) {
        controller->flags |= 0x100;
    }
    if ((u32) parameters->values[0x18].s != 0U) {
        controller->flags |= 0x800;
    }
    if ((u32) parameters->values[0x19].s != 0U) {
        controller->billboardMode = 1;
    } else {
        cameraAngleMode = parameters->values[7].s;
        if ((u32) cameraAngleMode != 0U) {
            controller->billboardMode = (s8)((u32)cameraAngleMode + 1U);
        } else {
            controller->billboardMode = 0;
        }
    }
    if ((u32) parameters->values[0x1A].s != 0U) {
        controller->flags |= 2;
    }
    controller->textureFrameCount = effCountTextureFrameEntries(work, 0x3B);
    controller->textureFrames = effGetParameterWord(work, 0x3B);
    if ((EffectMotion *) work->motion != 0) {
        if ((u32) parameters->values[0x1B].s != 0U) {
            controller->flags |= 0x200;
        }
        work->motionSpeed = parameters->values[0x1C].f;
    }
    controller->fadeInStart = (s16) parameters->values[0x1D].s;
    controller->fadeInFrames = parameters->values[0x1e].u + 1U;
    controller->fadeOutFrames = (s16) parameters->values[0x1f].s;
    controller->fadeOutStart = (s16) parameters->values[0x20].s;
    controller->lifetime = controller->fadeOutStart + controller->fadeOutFrames;
    controller->fadeOutFrames += 1;
    controller->fadeOutStart += 1;
    controller->fadeInStep = lbl_80348F70 / (f32) controller->fadeInFrames;
    controller->fadeOutStep = lbl_80348F7C / (f32) controller->fadeOutFrames;
    if ((u32) parameters->values[0x21].s != 0U) {
        controller->flags |= 0x400;
    }
    controller->translationStart = (u16) parameters->values[0x22].s;
    controller->translationEnd = (u16) parameters->values[0x23].s;
    controller->scaleStart1 = (s16) parameters->values[0x24].s;
    controller->scaleFrames1 = parameters->values[0x25].u + 1U;
    controller->scaleStart2 = (s16) parameters->values[0x26].s;
    controller->scaleFrames2 = parameters->values[0x27].u + 1U;
    controller->rotationStart = (s16) parameters->values[0x28].s;
    controller->rotationEnd = (s16) parameters->values[0x29].s;
    controller->radialOffset = (f32) fabs(parameters->values[0x2a].f);
    if (controller->radialOffset < lbl_80348F74) {
        controller->radialOffset = lbl_80348F80;
    }
    controller->translationStep.x = parameters->values[0x2b].f;
    controller->translationStep.y = parameters->values[0x2c].f;
    controller->translationStep.z = parameters->values[0x2d].f;
        if ((fabs(controller->translationStep.x) >= lbl_80348F98) || (((fabs(controller->translationStep.y) >= lbl_80348F98) != 0)) || (((fabs(controller->translationStep.z) >= lbl_80348F98) != 0))) {
        controller->flags |= 8;
    }
    controller->rotationStep.x = parameters->values[0x2e].s;
    controller->rotationStep.y = parameters->values[0x2f].s;
    controller->rotationStep.z = parameters->values[0x30].s;
    if (((s32) controller->rotationStep.z != 0) || ((s32) controller->rotationStep.y != 0) || ((s32) controller->rotationStep.x != 0)) {
        controller->flags |= 0x10;
    }
    controller->scaleStep1.x = parameters->values[0x31].f;
    controller->scaleStep1.y = parameters->values[0x32].f;
    controller->scaleStep1.z = parameters->values[0x33].f;
        if ((fabs(controller->scaleStep1.x) >= lbl_80348F98) || (((fabs(controller->scaleStep1.y) >= lbl_80348F98) != 0)) || (((fabs(controller->scaleStep1.z) >= lbl_80348F98) != 0))) {
        controller->flags |= 0x20;
    }
    controller->scaleStep2.x = parameters->values[0x34].f;
    controller->scaleStep2.y = parameters->values[0x35].f;
    controller->scaleStep2.z = parameters->values[0x36].f;
        if ((fabs(controller->scaleStep2.x) >= lbl_80348F98) || (((fabs(controller->scaleStep2.y) >= lbl_80348F98) != 0)) || (((fabs(controller->scaleStep2.z) >= lbl_80348F98) != 0))) {
        controller->flags |= 0x40;
    }
    work->scrollStepU = (s16) parameters->values[0x37].s;
    work->scrollStepV = (s16) parameters->values[0x38].s;
    if (controller->flags & 0x100) {
        controller->trailStart = (s16) parameters->values[0xBB].s;
        controller->trailEnd = (s16) parameters->values[0xBC].s;
        controller->trailFadeFrames = (s16) parameters->values[0xBD].s;
        controller->trailDelay = (s16) parameters->values[0xBE].s;
        controller->trailSpawnInterval = (s16) parameters->values[0xBF].s;
        controller->trailSpawnTicks = 0;
        controller->trailAlphaFactor = 0.01f * parameters->values[0xC0].f;
        controller->trailFogDistance = parameters->values[0xC1].f;
        controller->trailFogColor.c.a = 0xFF;
        controller->trailFogColor.c.r = (u8) parameters->values[0xC2].s;
        controller->trailFogColor.c.g = (u8) parameters->values[0xC3].s;
        controller->trailFogColor.c.b = (u8) parameters->values[0xC4].s;
        if ((s16) controller->trailFadeFrames == 0) {
            controller->trailFadeFrames = 1;
        }
        if (controller->trailAlphaFactor == lbl_80348F80) {
            controller->trailAlphaFactor = 100.0f;
        }
        if ((controller->trailStart + controller->trailEnd) == 0) {
            controller->flags |= 0x1000;
        }
    }
}

#pragma dont_inline on
void effUpdateModelExActive(EffectTask *task, EffectWork *work) {
    EffectAngles angles;
    EffectVec scale, position;
    EffectContext *context;
    EffectContext *drawContext;
    u32 drawSuppressed;
    EffectModelController *controller;

    context = work->context;
    controller = work->unk268;
    if ((s8) (u8) work->startPending != 0) {
        effUpdateAttachmentFromParameters(work, context);
    }
    scptTskUpdateActor(work);
    if ((s8) (u8) work->startPending != 0) {
        effResetModelExAnimation(task, (EffectModelController *) controller);
        work->startPending = 0;
    }
    effUpdateModelExAnimation(work, (EffectModelController *) controller);
    drawContext = work->context;
    if (drawContext != 0) {
        drawSuppressed = drawContext->unk1A0;
    } else {
        drawSuppressed = 1;
    }
    if ((s32) drawSuppressed == 0) {
        position = work->position;
        angles = work->angles;
        scale = work->scale;
        work->position = controller->position;
        work->angles = controller->angles;
        work->scale = work->animatedScale;
        if (controller->flags & 4) {
            effDrawModelExSpriteWithTrail(work, (EffectModelController *) controller);
        } else {
            effDrawModelExWithTrail(work, (EffectModelController *) controller);
        }
        work->position = position;
        work->angles = angles;
        work->scale = scale;
    }
    effAdvanceModelExLifetimeAndMotion(work, (EffectModelController *) controller);
    if (controller->flags & 1) {
        task->state = 1;
    }
}
#pragma dont_inline reset

/* NON_MATCHING: effUpdateModelExIdle - pass 1: structured cleanup traversal changes branch and register allocation. */
#pragma dont_inline on
void effUpdateModelExIdle(EffectTask *task, EffectWork *work) {
    EffectPoint *uvSnapshot;
    s32 isBattleArea;
    EffectTrail *nextTrail;
    EffectTrail *trail;

    if ((s8) (u8) work->stopPending != 0) {
        uvSnapshot = work->unk25C;
        if (uvSnapshot != 0) {
            modelRestoreUvAndFreeSnapshot(uvSnapshot);
            work->unk25C = 0;
        }
        trail = work->unk260;
        if (trail != 0) {
            while (trail != 0) {
                nextTrail = trail->next;
                if (trail != 0) {
                    memFreeField(trail);
                }
                trail = nextTrail;
            }
            work->unk260 = 0;
        }
        work->stopPending = 0;
    }
    isBattleArea = 0;
    if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
        isBattleArea = 1;
    }
    if ((((u32) (-isBattleArea | isBattleArea) >> 0x1FU) == 0) && (scptTskUpdateActor(work) != 0) && (work->unk23A & 4) && (scptTskConsumeActorTaskRequest(work) == 1)) {
        task->work->startPending = 1;
        task->state = 2;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void effInitModelExTask(EffectTask *task, EffectWork *work) {
    EffectContext *context;
    EffectParameters *parameters;
    EffectTexture *texture;

    parameters = work->resource->parameters;
    task->unk1B = 0xFA;
    work->unk26C = 1;
    if ((u32) work->resource->parameters->count < 0x3CU) {
        task->state = 4;
        return;
    }
    scptTskInit(task);
    context = work->context;
    if (context != 0) {
        context->unk1A0 = 0;
        context->unk260[0] = effScriptDrawNoOp;
        context->unk31C = effFinishEffectCycle;
    }
    work->unk268 = memCallocField(1, 0x124U);
    work->texture = eff_getTexture(work);
    texture = work->texture;
    if (texture != 0) {
        texLoadTexList(texture);
    }
    if (mldFindMotionWithAppends(work, 0) != 0) {
        actorRestartMotionById(0, work, lbl_80348F80);
    }
    if (mldFindMotionWithAppends(work, 1) != 0) {
        actorSetSecondaryMotionById(1, work);
    }
    work->flags |= 0x1800;
    effInitModelExController(work, (EffectModelController *) work->unk268);
    if ((u32) parameters->values[0x11].s != 0U) {
        task->work->startPending = 1;
        task->state = 2;
        return;
    }
    task->work->stopPending = 1;
    task->state = 1;
}
#pragma dont_inline reset

/* NON_MATCHING: eff_putmodelEx - Cleanup branch layout and register allocation remain different. */
void eff_putmodelEx(EffectTask *task) {
    EffectPoint *uvSnapshot;
    EffectTexture *texture;
    EffectWork *work;
    s32 controllerIsNull;
    u8 state;
    EffectTrail *nextTrail;
    void *controllerBuffer;
    EffectTrail *trail;

    work = task->work;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {
    case 0x0:
        effInitModelExTask(task, work);
        /* fallthrough */
    case 0x1:
        effUpdateModelExIdle(task, work);
        return;
    case 0x2:
        effUpdateModelExActive(task, work);
        return;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        uvSnapshot = work->unk25C;
        if (uvSnapshot != 0) {
            modelRestoreUvAndFreeSnapshot(uvSnapshot);
        }
        texture = work->texture;
        if ((texture != 0) && ((void *) texture->unk0->unk8 != 0)) {
            texListRelease(texture, 0);
        }
        controllerBuffer = work->unk268;
        controllerIsNull = controllerBuffer == 0;
        if ((controllerIsNull == 0) && (controllerIsNull == 0)) {
            memFreeField(controllerBuffer);
            work->unk268 = 0;
        }
        trail = work->unk260;
        if (trail != 0) {
            while (trail != 0) {
                nextTrail = trail->next;
                if (trail != 0) {
                    memFreeField(trail);
                }
                trail = nextTrail;
            }
        }
        work->unk268 = 0;
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->count >= 0x3CU) {
            task->state = 0;
        }
        return;
    }
}

#pragma dont_inline on
void effConfigureModel3Sprite(EffectWork *work, EffectModelController *controller) {
    EffectParameters *parameters;

    parameters = work->resource->parameters;
    controller->sprite.texture = work->texture;
    controller->sprite.color.r = (u8) parameters->values[0x14].s;
    controller->sprite.color.g = (u8) parameters->values[0x15].s;
    controller->sprite.color.b = (u8) parameters->values[0x16].s;
    if (((u8) controller->sprite.color.r != 0) || ((u8) controller->sprite.color.g != 0) || ((u8) controller->sprite.color.b != 0)) {
        controller->sprite.unk10 = 1;
    } else {
        controller->sprite.unk10 = 0;
    }
    controller->sprite.unkA = (s16) parameters->values[0x39].s;
    if ((u32) parameters->values[0x13].s == 3U) {
        controller->sprite.unkC = 1;
        return;
    }
    controller->sprite.unkC = 0;
}
#pragma dont_inline reset

/* NON_MATCHING: effUpdateModel3Animation - pass 1: typed animation vectors and explicit angle normalization change stack layout. */
void effUpdateModel3Animation(EffectWork *work, EffectWork *parentWork, EffectModelController *controller) {
    EffectVec rotatedOffset;
    EffectVec motionScale;
    EffectAngles motionAngles;
    EffectVec motionPosition;
    EffectAngles baseAngles;
    EffectVec radialOrigin;
    EffectVec scaleFactor;
    EffectVec translation;
    EffectMotion *motion;
    EffectParameters *parameters;
    f32 radialOffset;
    f64 radialOffsetMagnitude;
    s16 fadeOutStart;
    s16 rotationEnd;
    s16 scaleStart1;
    s16 scaleStart2;
    s16 fadeStart;
    s32 modelMode;
    s32 translationAge;
    s32 finalTextureIndex;
    s32 scrollStepV;
    s32 angleX;
    s32 angleY;
    s32 angleZ;
    s32 fadeOutAge;
    s32 textureIndex;
    s32 finalTextureCount;
    s32 rotationAge;
    s32 scrollStepU;
    s32 translationFrames;
    s32 completedTranslationFrames;
    s32 scaleAge1;
    s32 scaleAge2;
    s32 fadeAge;
    s32 nextTextureIndex;
    s32 textureFrameCount;
    s32 scrollAxes;
    s32 useSprite;
    u16 translationEnd;
    u16 completedTranslationEnd;
    u16 translationStart;
    u32 scaleFlags;

    parameters = work->resource->parameters;
    translation.x = lbl_802B1168[0x21].f;
    translation.y = lbl_802B1168[0x22].f;
    translation.z = lbl_802B1168[0x23].f;
    radialOffsetMagnitude = fabs(parameters->values[0x2A].f);
    scaleFactor.x = lbl_802B1168[0x24].f;
    scaleFactor.y = lbl_802B1168[0x25].f;
    radialOffset = (f32) radialOffsetMagnitude;
    scaleFactor.z = lbl_802B1168[0x26].f;
    if ((s32) parameters->values[0x10].s <= 0) {
        controller->basePosition.x = parentWork->worldPosition.x;
        controller->basePosition.y = parentWork->worldPosition.y;
        controller->basePosition.z = parentWork->worldPosition.z;
        controller->baseAngles.x = parentWork->worldAngles.x;
        controller->baseAngles.y = parentWork->worldAngles.y;
        controller->baseAngles.z = parentWork->worldAngles.z;
    }
    work->position.x = controller->basePosition.x;
    work->position.y = controller->basePosition.y;
    work->position.z = controller->basePosition.z;
    baseAngles.x = controller->baseAngles.x;
    baseAngles.y = controller->baseAngles.y;
    baseAngles.z = controller->baseAngles.z;
    radialOrigin.x = lbl_803119E0.x;
    radialOrigin.y = lbl_803119E0.y;
    radialOrigin.z = lbl_803119E0.z;
    if (radialOffset != lbl_80348F80) {
        vecExtendFromOrigin(&work->position, (EffectVec *) &radialOrigin, -radialOffset);
    }
    useSprite = 0;
    modelMode = work->resource->parameters->values[0x12].s;
    if (((u32) modelMode == 0U) || (((u32) modelMode == 1U) && ((EffectNode *) work->modelNode == 0))) {
        useSprite = 1;
    }
    if (useSprite != 0) {
        motion = work->motion;
        if (motion != 0) {
            motionPosition.x = lbl_802B1168[0x2A].f;
            motionPosition.y = lbl_802B1168[0x2B].f;
            motionPosition.z = lbl_802B1168[0x2C].f;
            motionAngles.x = lbl_802B1168[0x2D].s;
            motionAngles.y = lbl_802B1168[0x2E].s;
            motionAngles.z = lbl_802B1168[0x2F].s;
            motionScale.x = lbl_802B1168[0x30].f;
            motionScale.y = lbl_802B1168[0x31].f;
            motionScale.z = lbl_802B1168[0x32].f;
            motionSampleTransformAtFrame(motion, &motionPosition, &motionAngles, &motionScale, work->motionFrame);
            translation.x = motionPosition.x;
            translation.y = motionPosition.y;
            translation.z = motionPosition.z;
            scaleFactor.x = motionScale.x;
            scaleFactor.y = motionScale.y;
            scaleFactor.z = motionScale.z;
        }
    }
    if (controller->flags & 8) {
        translationAge = controller->age;
        translationStart = controller->translationStart;
        if ((translationAge >= (s32) translationStart) && ((translationEnd = controller->translationEnd, ((translationAge < (s32) translationEnd) != 0)) || (translationEnd == 0))) {
            translationFrames = (s32)((u32)translationAge - translationStart + 1U);
            translation.x = (controller->translationStep.x * (f32) translationFrames) + translation.x;
            translation.y = (controller->translationStep.y * (f32) translationFrames) + translation.y;
            translation.z = (controller->translationStep.z * (f32) translationFrames) + translation.z;
        } else if (translationAge >= (s32) translationStart) {
            completedTranslationEnd = controller->translationEnd;
            if ((translationAge >= (s32) completedTranslationEnd) && (completedTranslationEnd != 0)) {
                completedTranslationFrames = (completedTranslationEnd - translationStart) + 1;
                translation.x += controller->translationStep.x * (f32) completedTranslationFrames;
                translation.y += controller->translationStep.y * (f32) completedTranslationFrames;
                translation.z += controller->translationStep.z * (f32) completedTranslationFrames;
            }
        }
    }
    if (controller->flags & 0x20) {
        scaleAge1 = controller->age;
        scaleStart1 = controller->scaleStart1;
        if ((scaleAge1 >= scaleStart1) && (scaleAge1 < (s32) (scaleStart1 + controller->scaleFrames1))) {
            work->scale.x += controller->scaleStep1.x;
            work->scale.y += controller->scaleStep1.y;
            work->scale.z += controller->scaleStep1.z;
        }
    }
    if (controller->flags & 0x40) {
        scaleAge2 = controller->age;
        scaleStart2 = controller->scaleStart2;
        if ((scaleAge2 >= scaleStart2) && (scaleAge2 < (s32) (scaleStart2 + controller->scaleFrames2))) {
            work->scale.x += controller->scaleStep2.x;
            work->scale.y += controller->scaleStep2.y;
            work->scale.z += controller->scaleStep2.z;
        }
    }
    scaleFlags = controller->flags;
    if ((scaleFlags & 0x20) || (scaleFlags & 0x40)) {
        if (work->scale.x < lbl_80348F80) {
            work->scale.x = lbl_80348F80;
        }
        if (work->scale.y < lbl_80348F80) {
            work->scale.y = lbl_80348F80;
        }
        if (work->scale.z < lbl_80348F80) {
            work->scale.z = lbl_80348F80;
        }
    }
    if (!(controller->flags & 0x80)) {
        fadeAge = controller->age;
        fadeStart = controller->fadeInStart;
        if (fadeAge >= fadeStart) {
            if (fadeAge < (s32) (fadeStart + controller->fadeInFrames)) {
                work->colorOffsets.alpha = (controller->fadeInStep * (f32) ((fadeAge - fadeStart) + 1)) + lbl_80348F7C;
            } else {
                work->colorOffsets.alpha = lbl_80348F80;
                controller->flags |= 0x80;
            }
        } else {
            work->colorOffsets.alpha = lbl_80348F7C;
        }
    } else {
        fadeOutStart = controller->fadeOutStart;
        if (fadeOutStart > 1) {
            fadeOutAge = controller->age;
            if (fadeOutAge > fadeOutStart) {
                work->colorOffsets.alpha = controller->fadeOutStep * (f32) (fadeOutAge - fadeOutStart);
            }
        }
    }
    if (work->colorOffsets.alpha < lbl_80348F7C) {
        work->colorOffsets.alpha = lbl_80348F7C;
    }
    if (((EffectTexture *) work->texture != 0) || ((s32) controller->textureFrameCount != 0)) {
        if (((s32) controller->textureTicks == 0) && (textureIndex = controller->textureIndex, ((textureIndex < (s32) controller->textureFrameCount) != 0))) {
            controller->textureIndex = textureIndex + 1;
            if (((s32) controller->textureIndex == (s32) controller->textureFrameCount) && (controller->flags & 2)) {
                controller->textureIndex = 0;
            }
            nextTextureIndex = controller->textureIndex;
            textureFrameCount = controller->textureFrameCount;
            if (nextTextureIndex < textureFrameCount) {
                controller->textureTicks = (s32)((u32)effGetTextureFrameDuration(controller->textureFrames, nextTextureIndex, textureFrameCount) - 1U);
            }
        } else if ((s32) controller->textureIndex != (s32) controller->textureFrameCount) {
            controller->textureTicks = (s32)((u32)controller->textureTicks - 1U);
        }
        finalTextureIndex = controller->textureIndex;
        finalTextureCount = controller->textureFrameCount;
        if ((finalTextureIndex == finalTextureCount) && (finalTextureIndex > 0)) {
            controller->textureIndex = finalTextureCount - 1;
        }
    }
    if (controller->flags & 0x10) {
        rotationAge = controller->age;
        if ((rotationAge >= (s16) controller->rotationStart) && ((rotationEnd = controller->rotationEnd, ((rotationAge < rotationEnd) != 0)) || (rotationEnd == 0))) {
            controller->accumulatedAngles.z = (s32)((u32)controller->accumulatedAngles.z + (u32)controller->rotationStep.z);
            if ((u32) parameters->values[0x19].s != 0U) {
                controller->accumulatedAngles.y = 0;
                controller->accumulatedAngles.x = 0;
            } else {
                controller->accumulatedAngles.x = (s32)((u32)controller->accumulatedAngles.x + (u32)controller->rotationStep.x);
                controller->accumulatedAngles.y = (s32)((u32)controller->accumulatedAngles.y + (u32)controller->rotationStep.y);
            }
        }
    }
    scrollStepU = parameters->values[0x37].s;
    scrollStepV = parameters->values[0x38].s;
    scrollAxes = -1;
    if (useSprite == 0) {
        if (((u16) scrollStepU != 0) && ((u16) scrollStepV != 0)) {
            scrollAxes = 2;
        } else if ((u16) scrollStepU != 0) {
            scrollAxes = 0;
        } else if ((u16) scrollStepV != 0) {
            scrollAxes = 1;
        }
        if (scrollAxes != -1) {
            modelClearTextureClamp(work->modelNode);
            fldScrollEffectModelUV(work->modelNode, (s32) (s16) (u16) scrollStepU, (s32) (s16) (u16) scrollStepV, scrollAxes);
        }
    }
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njUnitMatrix(0);
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njRotateEx(&controller->baseAngles, 0);
    njCalcPoint(0, &translation, &rotatedOffset);
    work->position.x += rotatedOffset.x;
    work->position.y += rotatedOffset.y;
    work->position.z += rotatedOffset.z;
    work->worldPosition.x = translation.x;
    work->worldPosition.y = translation.y;
    work->worldPosition.z = translation.z;
    njPopMatrixEx();
    if (((s32) controller->accumulatedAngles.z == 0) || (((s32) controller->accumulatedAngles.x == 0) && ((s32) controller->accumulatedAngles.y == 0))) {
        work->angles.x = controller->accumulatedAngles.x;
        work->angles.y = controller->accumulatedAngles.y;
        work->angles.z = controller->accumulatedAngles.z;
        angleX = work->angles.x;
        if (angleX >= 0x8000) {
            do {
                work->angles.x = (s32)((u32)work->angles.x + (u32)(0xFFFF0000));
            } while ((s32) work->angles.x >= 0x8000);
        } else if (angleX < -0x8000) {
            do {
                work->angles.x = (s32)((u32)work->angles.x + (u32)(0x10000));
            } while ((s32) work->angles.x < -0x8000);
        }
        angleY = work->angles.y;
        if (angleY >= 0x8000) {
            do {
                work->angles.y = (s32)((u32)work->angles.y + (u32)(0xFFFF0000));
            } while ((s32) work->angles.y >= 0x8000);
        } else if (angleY < -0x8000) {
            do {
                work->angles.y = (s32)((u32)work->angles.y + (u32)(0x10000));
            } while ((s32) work->angles.y < -0x8000);
        }
        angleZ = work->angles.z;
        if (angleZ >= 0x8000) {
            do {
                work->angles.z = (s32)((u32)work->angles.z + (u32)(0xFFFF0000));
            } while ((s32) work->angles.z >= 0x8000);
        } else if (angleZ < -0x8000) {
            do {
                work->angles.z = (s32)((u32)work->angles.z + (u32)(0x10000));
            } while ((s32) work->angles.z < -0x8000);
        }
    } else {
        njRotateEx(&controller->accumulatedAngles, 0);
        effMatrixToAnglesYXZ(0, &work->angles);
    }
    work->scaleModifier.x = scaleFactor.x;
    work->scaleModifier.y = scaleFactor.y;
    work->scaleModifier.z = scaleFactor.z;
    njPopMatrixEx();
}

#ifdef PORT_GUEST
/* The columns of light around the figures shown in scene 28 (objects 16003, 16013 and 16022) grow around the camera
 * until they reach 64 pixels past the console's picture on each side: across a wider one their edges stood upright near its
 * sides. How much wider they are drawn there. */
static f32 effColumnWidth(const EffectWork *work) {
    if (lbl_80311AC0.unk4 != 28 || (work->unk17A != 0x3E83 && work->unk17A != 0x3E8D && work->unk17A != 0x3E96)) return 1.0f;
    return port_hud_shift(100) > 64 ? 1.0f + (f32)(port_hud_shift(100) - 64) * 0.004f : 1.0f;
}
#endif

/* NON_MATCHING: effModel3ChildTask - pass 1: typed draw state, explicit FE case and defined alpha conversions change code generation. */
void effModel3ChildTask(EffectTask *task) {
    EffectVec viewPosition;
    EffectAngles savedAngles;
    EffectDrawState drawState;
    u8 blendAlpha;
    EffectContext *context2;
    EffectMotion *motion2;
    EffectParameters *parameters;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectParameters *parameters4;
    EffectParameters *parameters5;
    EffectParameters *parameters6;
    EffectParameters *parameters7;
    EffectQuad *sprite;
    EffectTask *parentTask;
    EffectTexture *texture2;
    EffectWork *work;
    EffectWork *contextWork;
    /* [V] 800BC998-9A30: skipping the parent load forces state FF;
     * its cleanup never reads the inherited R29. */
    EffectWork *parentWork;
    f32 scaleFactorX;
    f32 scaleFactorY;
    f32 motionFrame;
    f32 motionSpeed;
    f32 endpointSpeed;
    f32 forwardFrame;
    s16 lifetime;
    s16 scrollUForLowerWrap;
    s16 scrollUForUpperWrap;
    s16 scrollVForLowerWrap;
    s16 scrollVForUpperWrap;
    s32 modelMode;
    s32 spriteCameraAngleMode;
    s32 modelCameraAngleMode;
    s32 savedModelDrawMode;
    s32 initialFlags;
    s32 priorityFlags;
    s32 nearPriorityFlags;
    s32 depthMode;
    s32 spriteDrawFlags;
    s32 modelDrawFlags;
    s32 clipFlags;
    s32 restoreClipFlags;
    s32 useSprite;
    s32 isBattleArea;
    u16 effectId;
    u32 *modelTextureFrames;
    u32 *spriteTextureFrames;
    u32 frameCount;
    u32 parameterCount;
    u32 drawSuppressed;
    u32 textureFlags;
    u8 state;
    u8 motionEndState;
    EffectModelController *controller;
    EffectTrail *controllerBuffer;

    parentTask = task->parent;
    work = task->work;
    controller = work->unk260;
    parameters = work->resource->parameters;
    if (parentTask->flags & 0x40) {
        task->state = 0xFF;
    } else {
        parentWork = parentTask->work;
        fldEnvUpdateActorVisibility(parentWork);
    }
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    effectId = work->unk17A;
    if (effectId == 0x32C8) {
        lbl_80346D10[0] = 0x32C8;
    } else if (effectId == 0x32CD) {
        lbl_80346D10[0] = 0x32CD;
    } else {
        lbl_80346D10[0] = 0;
    }
    state = task->state;
    switch ((s32) state) {
    case 0x0:
        task->unk1B = 0xFB;
        work->texture = parentWork->texture;
        work->flags |= 0x1800;
        /* fallthrough */
    case 0x6:
        work->unk2C = parentWork->unk2C;
        work->scale.x = parentWork->scale.x;
        work->scale.y = parentWork->scale.y;
        work->scale.z = parentWork->scale.z;
        controller->accumulatedAngles.z = 0;
        controller->accumulatedAngles.y = 0;
        controller->accumulatedAngles.x = 0;
        work->angles.z = 0;
        work->angles.y = 0;
        work->angles.x = 0;
        controller->basePosition.x = (f32) parentWork->worldPosition.x;
        controller->basePosition.y = (f32) parentWork->worldPosition.y;
        controller->basePosition.z = (f32) parentWork->worldPosition.z;
        controller->baseAngles.x = (s32) parentWork->worldAngles.x;
        controller->baseAngles.y = (s32) parentWork->worldAngles.y;
        controller->baseAngles.z = (s32) parentWork->worldAngles.z;
        work->scrollV = 0;
        work->scrollU = 0;
        motionSpeed = parameters->values[0x1C].f;
        if (mldFindMotionWithAppends(work, 0) != 0) {
            actorRestartMotionById(0, work, motionSpeed);
        }
        if (mldFindMotionWithAppends(work, 1) != 0) {
            actorSetSecondaryMotionById(1, work);
        }
        work->colorOffsets.red = effColorByteToSignedFloat((s32) (u8) parameters->values[0x14].s);
        work->colorOffsets.green = effColorByteToSignedFloat((s32) (u8) parameters->values[0x15].s);
        work->colorOffsets.blue = effColorByteToSignedFloat((s32) (u8) parameters->values[0x16].s);
        if ((lbl_80348F7C == work->colorOffsets.red) && (lbl_80348F7C == work->colorOffsets.green) && (lbl_80348F7C == work->colorOffsets.blue)) {
            work->colorOffsets.blue = lbl_80348F80;
            work->colorOffsets.green = lbl_80348F80;
            work->colorOffsets.red = lbl_80348F80;
        }
        work->unk176 &= 0xFF00;
        if ((u32) parameters->values[0x18].s == 0U) {
            work->unk176 |= 3;
        }
        task->state = 1;
        parameters2 = work->resource->parameters;
        parameterCount = parameters2->count;
        if ((s32) parameterCount > 4) {
            initialFlags = parameters2->values[4].s;
        } else {
            initialFlags = 0;
        }
        if (!(initialFlags & 4)) {
            task->sortDepth = -100.0f;
            return;
        }
        if ((s32) parameterCount > 4) {
            priorityFlags = parameters2->values[4].s;
        } else {
            priorityFlags = 0;
        }
        if (priorityFlags & 8) {
            task->sortDepth = -240.0f;
            return;
        }
        if ((s32) parameterCount > 4) {
            nearPriorityFlags = parameters2->values[4].s;
        } else {
            nearPriorityFlags = 0;
        }
        if (nearPriorityFlags & 0x10) {
            task->sortDepth = -16.0f;
            return;
        }
    case 0x1:
        if ((u8) parentTask->state == 1) {
            task->state = 2;
            return;
        }
        effUpdateModel3Animation(work, parentWork, (EffectModelController *) controller);
        parameters6 = work->resource->parameters;
        if ((s32) parameters6->count > 3) {
            depthMode = parameters6->values[3].s;
        } else {
            depthMode = 0;
        }
        if (depthMode > 0) {
            task->sortDepth = -16.0f;
        } else if (depthMode == 0) {
            njCalcPoint(0, &work->position.x, &viewPosition);
            task->sortDepth = viewPosition.z;
        }
        context2 = parentWork->context;
        if (context2 != 0) {
            drawSuppressed = context2->unk1A0;
        } else {
            drawSuppressed = 1;
        }
        if ((s32) drawSuppressed == 0) {
            useSprite = 0;
            modelMode = work->resource->parameters->values[0x12].s;
            if (((u32) modelMode == 0U) || (((u32) modelMode == 1U) && ((EffectNode *) work->modelNode == 0))) {
                useSprite = 1;
            }
            if (useSprite != 0) {
                if ((EffectTexture *) work->texture != 0) {
                    sprite = &controller->sprite;
                    blendAlpha = 0;
                    work->scrollU += (s16) parameters->values[0x37].s;
                    work->scrollV += (s16) parameters->values[0x38].s;
                    scrollUForLowerWrap = work->scrollU;
                    if (scrollUForLowerWrap < -0xFF) {
                        work->scrollU = scrollUForLowerWrap + 0x1FF;
                    }
                    scrollUForUpperWrap = work->scrollU;
                    if (scrollUForUpperWrap > 0xFF) {
                        work->scrollU = scrollUForUpperWrap - 0x1FF;
                    }
                    scrollVForLowerWrap = work->scrollV;
                    if (scrollVForLowerWrap < -0xFF) {
                        work->scrollV = scrollVForLowerWrap + 0x1FF;
                    }
                    scrollVForUpperWrap = work->scrollV;
                    if (scrollVForUpperWrap > 0xFF) {
                        work->scrollV = scrollVForUpperWrap - 0x1FF;
                    }
                    if ((u32) parameters->values[0x19].s != 0U) {
                        effCopyCameraAnglesMasked(&work->position, &work->angles, 3);
                    } else {
                        spriteCameraAngleMode = parameters->values[7].s;
                        if ((u32) spriteCameraAngleMode != 0U) {
                            switch (spriteCameraAngleMode) {
                            case 1:
                                effCopyCameraAnglesMasked(&work->position, &work->angles, 3);
                                break;
                            case 2:
                                effCopyCameraAnglesMasked(&work->position, &work->angles, 1);
                                break;
                            case 3:
                                effCopyCameraAnglesMasked(&work->position, &work->angles, 2);
                                break;
                            case 4:
                                effCopyCameraAnglesMasked(&work->position, &work->angles, 4);
                                break;
                            }
                        }
                    }
                    njPushMatrixEx();
                    fn_80286EE8();
                    fn_8028B498();
                    njUnitMatrix(0);
                    njPushMatrixEx();
                    fn_80286EE8();
                    fn_8028B498();
                    if ((u32) parameters->values[0x19].s == 0U) {
                        njRotateEx(&controller->baseAngles, 0);
                    }
                    njRotateEx(&work->angles, 1);
                    effMatrixToAnglesYXZ(0, &work->angles);
                    njPopMatrixEx();
                    njRotateEx(&parentWork->worldAngles, 0);
                    njRotateEx(&work->angles, 1);
                    effMatrixToAnglesZYX(0, &work->worldAngles);
                    njPopMatrixEx();
                    controller->sprite.width = (f32) work->scale.x;
                    sprite->height = work->scale.y;
                    scaleFactorX = work->scaleModifier.x;
                    if (lbl_80348F80 != scaleFactorX) {
                        controller->sprite.width = (f32) (controller->sprite.width * scaleFactorX);
                    }
                    scaleFactorY = work->scaleModifier.y;
                    if (lbl_80348F80 != scaleFactorY) {
                        sprite->height *= scaleFactorY;
                    }
                    sprite->scrollU = work->scrollU;
                    sprite->scrollV = work->scrollV;
                    spriteTextureFrames = controller->textureFrames;
                    if (spriteTextureFrames != 0) {
                        sprite->textureFrame = effGetTextureFrameId(spriteTextureFrames, controller->textureIndex, controller->textureFrameCount);
                    } else {
                        sprite->textureFrame = 0;
                    }
                    sprite->color.a = (s8)(s32)((255.0f * (lbl_80348F70 + work->colorOffsets.alpha)));
                    drawStateInitDefault(&drawState);
                    setBlendModeFactors(&drawState, parameters->values[0x13].s, &blendAlpha);
                    sprite->color.a = (s8)(s32)((0.003921569f * (f32) ((u8) sprite->color.a * blendAlpha)));
                    if ((u32) parameters->values[0x13].s == 3U) {
                        sprite->unkC = 1;
                    } else {
                        sprite->unkC = 0;
                    }
                    drawState.unk24 = work->unk2C;
                    drawStatePush(&drawState);
                    fn_80296E4C(0U);
                    isBattleArea = 0;
                    if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                        isBattleArea = 1;
                    }
                    if (((u32) (-isBattleArea | isBattleArea) >> 0x1FU) == 0) {
                        parameters7 = work->resource->parameters;
                        if ((s32) parameters7->count > 4) {
                            spriteDrawFlags = parameters7->values[4].s;
                        } else {
                            spriteDrawFlags = 0;
                        }
                        if (spriteDrawFlags & 1) {
                            goto block_109;
                        }
                        if (parameters7->values[5].s & 0x80000) {
                            effDrawOrientedSprite(sprite, &work->position, &work->angles, work->angles.z, &work->scale, work->unk176, 1);
                        } else {
                            effDrawOrientedSprite(sprite, &work->position, &work->angles, work->angles.z, &work->scale, work->unk176, 0);
                        }
                    } else {
block_109:
                        fn_80296EEC(1, 3, 0);
                        effDrawOrientedSprite(sprite, &work->position, &work->angles, work->angles.z, &work->scale, work->unk176, work->resource->parameters->values[5].s & 0x80000);
                        fn_80296EEC(1, 3, 1);
                    }
                    if ((EffectMotion *) work->motion != 0) {
                        work->motionFrame += work->motionSpeed;
                        if (lbl_80348F80 > work->motionSpeed) {
                            if (lbl_80348F80 > work->motionFrame) {
                                work->unk198 = 1;
                                work->motionFrame = (f32) work->motion->frameCount - lbl_80348F70;
                            }
                        } else if (work->motionFrame > ((f32) work->motion->frameCount - lbl_80348F70)) {
                            work->unk198 = 1;
                            work->motionFrame = lbl_80348F80;
                        }
                    }
                    drawStatePop(0);
                }
            } else {
                if ((u32) parameters->values[0x19].s != 0U) {
                    effCopyCameraAnglesMasked(&work->position, &work->angles, 3);
                } else {
                    modelCameraAngleMode = parameters->values[7].s;
                    if ((u32) modelCameraAngleMode != 0U) {
                        switch (modelCameraAngleMode) {
                        case 1:
                            effCopyCameraAnglesMasked(&work->position, &work->angles, 3);
                            break;
                        case 2:
                            effCopyCameraAnglesMasked(&work->position, &work->angles, 1);
                            break;
                        case 3:
                            effCopyCameraAnglesMasked(&work->position, &work->angles, 2);
                            break;
                        case 4:
                            effCopyCameraAnglesMasked(&work->position, &work->angles, 4);
                            break;
                        }
                    }
                }
                savedAngles.x = work->angles.x;
                savedAngles.y = work->angles.y;
                savedAngles.z = work->angles.z;
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njUnitMatrix(0);
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                if ((u32) parameters->values[0x19].s == 0U) {
                    njRotateEx(&controller->baseAngles, 0);
                }
                njRotateEx(&work->angles, 1);
                effMatrixToAnglesYXZ(0, &work->angles);
                njPopMatrixEx();
                njRotateEx(&parentWork->worldAngles, 0);
                njRotateEx(&work->angles, 1);
                effMatrixToAnglesZYX(0, &work->worldAngles);
                njPopMatrixEx();
                savedModelDrawMode = lbl_80347530;
                lbl_80347530 = 1;
                texture2 = work->texture;
                if (texture2 != 0) {
                    textureFlags = texture2->unk4;
                } else {
                    textureFlags = 0;
                }
                parameters3 = work->resource->parameters;
                if ((s32) parameters3->count > 4) {
                    modelDrawFlags = parameters3->values[4].s;
                } else {
                    modelDrawFlags = 0;
                }
                if (modelDrawFlags & 1) {
                    fn_80296EEC(1, 3, 0);
                }
                parameters4 = work->resource->parameters;
                if ((s32) parameters4->count > 4) {
                    clipFlags = parameters4->values[4].s;
                } else {
                    clipFlags = 0;
                }
                if (clipFlags & 0x40) {
                    gfxPushClipZ();
                    lbl_80346788 = lbl_80347560;
                    lbl_8034678C = -61000.0f;
                    njClipZ(lbl_80347560, -61000.0f);
                }
                modelTextureFrames = controller->textureFrames;
#ifdef PORT_GUEST
                scaleFactorX = work->scale.x, scaleFactorY = work->scale.z;
                work->scale.x *= effColumnWidth(work), work->scale.z *= effColumnWidth(work);
#endif
                if (modelTextureFrames != 0) {
                    effDrawModelAndAdvanceMotion(work, effGetTextureFrameId(modelTextureFrames, controller->textureIndex, controller->textureFrameCount), textureFlags);
                } else {
                    effDrawModelAndAdvanceMotion(work, 0, textureFlags);
                }
#ifdef PORT_GUEST
                work->scale.x = scaleFactorX, work->scale.z = scaleFactorY;
#endif
                fn_80296EEC(1, 3, 1);
                parameters5 = work->resource->parameters;
                if ((s32) parameters5->count > 4) {
                    restoreClipFlags = parameters5->values[4].s;
                } else {
                    restoreClipFlags = 0;
                }
                if (restoreClipFlags & 0x40) {
                    gfxPopClipZ();
                }
                lbl_80347530 = savedModelDrawMode;
                work->angles.x = savedAngles.x;
                work->angles.y = savedAngles.y;
                work->angles.z = savedAngles.z;
            }
        }
        lifetime = controller->lifetime;
        if ((lifetime != 0) && ((s32) controller->age > lifetime)) {
            if ((u32) parameters->values[0x21].s != 0U) {
                controller->age = 0;
                controller->flags = (s32) (controller->flags & 0xFFFFFF7F);
                work->scale.x = parentWork->scale.x;
                work->scale.y = parentWork->scale.y;
                work->scale.z = parentWork->scale.z;
            } else {
                task->state = 3;
            }
        } else {
            controller->age = (s32)((u32)controller->age + 1U);
        }
        motion2 = work->motion;
        if ((motion2 != 0) && ((u32) parameters->values[0x1B].s == 0U)) {
            motionEndState = work->motionEndState;
            if (motionEndState != 3) {
                if (motionEndState == 1) {
                    work->motionFrame = lbl_80348F80;
                } else if (motionEndState == 2) {
                    work->motionFrame = (f32) motion2->frameCount - lbl_80348F70;
                }
                endpointSpeed = work->motionSpeed;
                if (lbl_80348F80 < endpointSpeed) {
                    frameCount = work->motion->frameCount;
                    forwardFrame = work->motionFrame;
                    if (forwardFrame >= ((f32) frameCount - 1.001f)) {
                        work->motionSpeed = lbl_80348F80;
                        work->motionEndState = 3;
                    } else if ((forwardFrame + endpointSpeed) > ((f32) frameCount - lbl_80348F70)) {
                        work->motionEndState = 2;
                    }
                } else {
                    motionFrame = work->motionFrame;
                    if (motionFrame < fabs(endpointSpeed)) {
                        if (motionFrame != lbl_80348F80) {
                            work->motionEndState = 1;
                        } else {
                            work->motionSpeed = lbl_80348F80;
                            work->motionEndState = 3;
                        }
                    } else if ((motionFrame + endpointSpeed) < lbl_80348F80) {
                        work->motionEndState = 1;
                    }
                }
            }
        }
        parentWork->motionFrame = work->motionFrame;
        parentWork->motionSpeed = work->motionSpeed;
        parentWork->unk19C = work->unk19C;
        parentWork->unk198 = work->unk198;
        contextWork = parentWork->context->unk8;
        if (contextWork != 0) {
            contextWork->motionFrame = work->motionFrame;
            contextWork->motionSpeed = work->motionSpeed;
            contextWork->unk19C = work->unk19C;
            contextWork->unk198 = work->unk198;
            return;
        }
        return;
    case 0x2:
        taskPoolReleaseSlot(parentWork->taskPool, (s32) work->poolSlot);
        /* fallthrough */
    case 0xFF:
        controllerBuffer = work->unk260;
        if (controllerBuffer != 0) {
            memFreeField(controllerBuffer);
            work->unk260 = 0;
        }
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        effClearTaskCallback(task);
        return;
    case 0xFE:
        break;
    default:
        if ((u8) parentTask->state == 1) {
            task->state = 2;
        }
        break;
    }
}

/* NON_MATCHING: effLoadModel3AnimationParameters - pass 1: ordered magnitude tests and typed parameter reads change branch layout. */
void effLoadModel3AnimationParameters(EffectWork *work, EffectModelController *controller) {
    EffectParameters *parameters;

    parameters = work->resource->parameters;
    controller->fadeOutStart = parameters->values[0x20].u + 1U;
    controller->lifetime = parameters->values[0x20].u + parameters->values[0x1F].u;
    controller->fadeInStart = (s16) parameters->values[0x1D].s;
    controller->fadeInFrames = parameters->values[0x1E].u + 1U;
    controller->fadeOutFrames = parameters->values[0x1F].u + 1U;
    controller->fadeInStep = lbl_80348F70 / (f32) controller->fadeInFrames;
    controller->fadeOutStep = lbl_80348F7C / (f32) controller->fadeOutFrames;
    controller->translationStart = (u16) parameters->values[0x22].s;
    controller->translationEnd = (u16) parameters->values[0x23].s;
    controller->translationStep.x = parameters->values[0x2B].f;
    controller->translationStep.y = parameters->values[0x2C].f;
    controller->translationStep.z = parameters->values[0x2D].f;
        if ((fabs(controller->translationStep.x) >= lbl_80348F98) || (((fabs(controller->translationStep.y) >= lbl_80348F98) != 0)) || (((fabs(controller->translationStep.z) >= lbl_80348F98) != 0))) {
        controller->flags |= 8;
    } else {
        controller->flags &= 0xFFFFFFF7;
    }
    controller->rotationStart = (s16) parameters->values[0x28].s;
    controller->rotationEnd = (s16) parameters->values[0x29].s;
    controller->rotationStep.x = parameters->values[0x2E].s;
    controller->rotationStep.y = parameters->values[0x2F].s;
    controller->rotationStep.z = parameters->values[0x30].s;
    if (((s32) controller->rotationStep.z != 0) || ((s32) controller->rotationStep.y != 0) || ((s32) controller->rotationStep.x != 0)) {
        controller->flags |= 0x10;
    } else {
        controller->flags &= 0xFFFFFFEF;
    }
    controller->scaleStart1 = (s16) parameters->values[0x24].s;
    controller->scaleFrames1 = parameters->values[0x25].u + 1U;
    controller->scaleStep1.x = parameters->values[0x31].f;
    controller->scaleStep1.y = parameters->values[0x32].f;
    controller->scaleStep1.z = parameters->values[0x33].f;
        if ((fabs(controller->scaleStep1.x) >= lbl_80348F98) || (((fabs(controller->scaleStep1.y) >= lbl_80348F98) != 0)) || (((fabs(controller->scaleStep1.z) >= lbl_80348F98) != 0))) {
        controller->flags |= 0x20;
    } else {
        controller->flags &= 0xFFFFFFDF;
    }
    controller->scaleStart2 = (s16) parameters->values[0x26].s;
    controller->scaleFrames2 = parameters->values[0x27].u + 1U;
    controller->scaleStep2.x = parameters->values[0x34].f;
    controller->scaleStep2.y = parameters->values[0x35].f;
    controller->scaleStep2.z = parameters->values[0x36].f;
        if ((fabs(controller->scaleStep2.x) >= lbl_80348F98) || (((fabs(controller->scaleStep2.y) >= lbl_80348F98) != 0)) || (((fabs(controller->scaleStep2.z) >= lbl_80348F98) != 0))) {
        controller->flags |= 0x40;
        return;
    }
    controller->flags &= 0xFFFFFFBF;
}

/* NON_MATCHING: effResetModel3ChildController - pass 1: typed scale copies and full-word frame lookup change register allocation. */
#pragma dont_inline on
void effResetModel3ChildController(EffectTask *task, EffectModelController *controller) {
    EffectWork *work;

    work = task->work;
    if ((work != 0) && (controller != 0)) {
        if ((u32) work->resource->parameters->values[0x1A].s != 0U) {
            controller->flags |= 2;
        } else {
            controller->flags &= 0xFFFFFFFD;
        }
        controller->textureFrameCount = effCountTextureFrameEntries(work, 0x3B);
        controller->textureFrames = effGetParameterWord(work, 0x3B);
        controller->textureIndex = 0;
        controller->age = 0;
        controller->textureTicks = (s32)((u32)effGetTextureFrameDuration(controller->textureFrames, controller->textureIndex, controller->textureFrameCount) + 1U);
        controller->unk1C.x = (f32) work->scale.x;
        controller->unk1C.y = (f32) work->scale.y;
        controller->flags &= 0xFFFFFF7F;
        effConfigureModel3Sprite(work, controller);
    }
}
#pragma dont_inline reset

/* NON_MATCHING: eff_putmodel3 - pass 1: typed controller copy and task state dispatch change register allocation. */
void eff_putmodel3(EffectTask *task) {
    EffectContext *context2;
    EffectNode *modelNode2;
    EffectNode *modelNode3;
    EffectParameters *parameters;
    EffectPoint *point;
    EffectPoint *point2;
    EffectPool *pool;
    EffectTexture *texture2;
    EffectTexture *texture3;
    EffectWork *work;
    EffectWork *childWork;
    s32 controllerIsNull;
    EffectModelController *childController;
    s32 isBattleArea;
    u16 effectId;
    u16 childEffectId;
    u16 poolCapacity;
    u8 state;
    void *templateControllerBuffer;
    EffectTask *childTask;

    work = task->work;
    effectId = work->unk17A;
    parameters = work->resource->parameters;
    if (effectId == 0x4E17) {
        lbl_80346D10[0] = 0x4E17;
    } else if (effectId == 0x7562) {
        lbl_80346D10[0] = 0x7562;
    } else {
        lbl_80346D10[0] = 0;
    }
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if ((u32) work->resource->parameters->count < 0x3CU) {
            task->state = 4;
        } else {
            work->remainingFrames = 0;
            work->startPending = 0;
            work->stopPending = 0;
            work->unk232 = 0;
            work->unk21C = 0;
            modelNode2 = work->modelNode;
            if ((modelNode2 != 0) && ((EffectPoint *) work->unk25C == 0)) {
                work->unk25C = effCreateUvSnapshot(modelNode2->unk8);
            }
            scptTskInit(task);
            context2 = work->context;
            if (context2 != 0) {
                context2->unk1A0 = 0;
                context2->unk260[0] = effScriptDrawNoOp;
                context2->unk31C = effFinishEffectCycle;
            }
            effInitAttachmentFromParameters(work);
            work->poolCapacity = 1;
            /* [V] BDB5C-68 stores 1 then zero-extends the halfword. */
            work->taskPool = effAllocTaskPool((s32) work->poolCapacity);
            work->unk268 = memCallocField(1, 0x124U);
            work->texture = eff_getTexture(work);
            texture2 = work->texture;
            if (texture2 != 0) {
                texLoadTexList(texture2);
            }
            effLoadModel3AnimationParameters(work, (EffectModelController *) work->unk268);
            if ((u32) parameters->values[0x11].s != 0U) {
                task->work->startPending = 1;
                task->state = 2;
            } else {
                task->work->stopPending = 1;
                task->state = 1;
            }
        case 0x1:
            if ((s8) (u8) work->stopPending != 0) {
                motionSetByIndex(work, 0, parameters->values[0x1C].f);
                motionSetSecondaryByIndex(work, 1);
                point = work->unk25C;
                if (point != 0) {
                    modelRestoreUvAndFreeSnapshot(point);
                    work->unk25C = 0;
                }
                work->unk260 = 0;
                work->stopPending = 0;
            }
            isBattleArea = 0;
            if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                isBattleArea = 1;
            }
            if ((((u32) (-isBattleArea | isBattleArea) >> 0x1FU) == 0) && (scptTskUpdateActor(work) != 0) && ((u32) parameters->values[0x11].s != 0U) && (scptTskConsumeActorTaskRequest(work) == 1)) {
                task->work->startPending = 1;
                task->state = 2;
            }
        }
        break;
    case 0x2:
        childTask = work->unk260;
        if ((s8) (u8) work->startPending != 0) {
            effUpdateAttachmentFromParameters(work, work->context);
        }
        scptTskUpdateActor(work);
        updateWorkWorldTransform(work);
        if ((s8) (u8) work->startPending != 0) {
            work->remainingFrames = 0;
            work->startPending = 0;
            work->stopPending = 0;
            work->unk232 = 0;
            work->unk21C = 0;
            modelNode3 = work->modelNode;
            if ((modelNode3 != 0) && ((EffectPoint *) work->unk25C == 0)) {
                work->unk25C = effCreateUvSnapshot(modelNode3->unk8);
            }
            childTask = effFindReusableTask(work->taskPool, (s32) work->poolCapacity);
            if (childTask == 0) {
                pool = work->taskPool;
                poolCapacity = work->poolCapacity;
                if ((u32) pool->count >= poolCapacity) {
                    taskPoolDestroyTasks(pool, (s32) poolCapacity);
                }
                childTask = effCreateParticleTask(task, effModel3ChildTask, work->unk178, work->resource);
                childTask->work->unk260 = memCallocField(1, 0x124U);
                childTask->work->poolSlot = taskPoolInsertFirstFree(work->taskPool, childTask, work->poolCapacity);
                childWork = childTask->work;
                childWork->unk176 = (u16) childWork->resource->parameters->values[5].s;
                childEffectId = childTask->work->unk17A;
                if (childEffectId == 0x32C8) {
                    lbl_80346D10[0] = 0x32C8;
                } else if (childEffectId == 0x32CD) {
                    lbl_80346D10[0] = 0x32CD;
                } else {
                    lbl_80346D10[0] = 0;
                }
            } else {
                childTask->state = 6;
            }
            childController = childTask->work->unk260;
            *childController = *(EffectModelController *)work->unk268;
            effResetModel3ChildController(task, (EffectModelController *) childController);
            work->startPending = 0;
            work->unk260 = childTask;
        }
        if ((u8) childTask->state == 3) {
            task->work->stopPending = 1;
            task->state = 1;
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        point2 = work->unk25C;
        if (point2 != 0) {
            modelRestoreUvAndFreeSnapshot(point2);
        }
        texture3 = work->texture;
        if ((texture3 != 0) && ((void *) texture3->unk0->unk8 != 0)) {
            texListRelease(texture3, 0);
        }
        templateControllerBuffer = work->unk268;
        controllerIsNull = templateControllerBuffer == 0;
        if ((controllerIsNull == 0) && (controllerIsNull == 0)) {
            memFreeField(templateControllerBuffer);
            work->unk268 = 0;
        }
        work->unk268 = 0;
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->resource->parameters->count >= 0x3CU) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

/* NON_MATCHING: effDrawSmokeParticle - pass 1: typed render views and defined alpha conversions change scheduling. */
void effDrawSmokeParticle(EffectWork *work, EffectWork *emitterWork) {
    EffectAngles modelRadialAngles;
    EffectAngles modelPitchAngles;
    EffectAngles spriteRadialAngles;
    EffectAngles spritePitchAngles;
    EffectParameters *parameters2;
    EffectParameters *parameters3;
    EffectQuad *sprite;
    EffectTexture *texture2;
    s16 spriteOrientationMode;
    s16 modelOrientationMode;
    s32 animatedRoll;
    s32 savedRoll;
    s32 spriteModeFlags;
    s32 spriteDrawFlags;
    s32 modelDrawFlags;
    u32 *textureFrames;
    u32 textureFlags;
    EffectParticle *particle;
    EffectParticleEmitterController *emitter;

    emitter = emitterWork->unk260;
    particle = work->unk260;
    savedRoll = work->angles.z;
    animatedRoll = (s32)((u32)savedRoll + (u32)emitter->rollStep * (u32)(s32)particle->age);
    if (emitter->flags & 2) {
        if ((EffectTexture *) work->texture != 0) {
            sprite = &emitter->sprite;
            emitter->sprite.width = (f32) work->scale.x;
            emitter->sprite.height = (f32) work->scale.y;
            sprite->textureFrame = effGetTextureFrameId(emitter->textureFrames, particle->textureIndex, emitter->textureFrameCount);
            sprite->color.a = (s8)(s32)((255.0f * (lbl_80348F70 + work->colorOffsets.alpha)));
            sprite->color.a = (s8)(s32)(((f32) (u8) sprite->color.a * emitter->alphaFactor));
            spriteOrientationMode = emitter->orientationMode;
            switch (spriteOrientationMode) {
            default:
                work->angles.x = lbl_80311970[7].s;
                work->angles.y = lbl_80311970[8].s;
                work->angles.z = animatedRoll;
                break;
            case 1:
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                spritePitchAngles.z = 0;
                spritePitchAngles.y = particle->heading;
                spritePitchAngles.x = emitter->pitch;
                njUnitMatrix(0);
                njRotateEx(&work->worldAngles, 0);
                njRotateEx(&spritePitchAngles, 0);
                effMatrixToAnglesYXZ(0, &work->angles);
                work->angles.z = (s32)((u32)work->angles.z + (u32)(animatedRoll));
                njPopMatrixEx();
                break;
            case 2:
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                spriteRadialAngles.z = 0;
                spriteRadialAngles.x = 0;
                spriteRadialAngles.y = particle->heading;
                njUnitMatrix(0);
                njRotateEx(&work->worldAngles, 0);
                njRotateEx(&spriteRadialAngles, 0);
                effMatrixToAnglesYXZ(0, &work->angles);
                work->angles.z = (s32)((u32)work->angles.z + (u32)(animatedRoll));
                njPopMatrixEx();
                break;
            case 3:
                work->angles.x = particle->orientation.x;
                work->angles.y = particle->orientation.y;
                work->angles.z = particle->orientation.z;
                work->angles.z = (s32)((u32)work->angles.z + (u32)(animatedRoll));
                break;
            case 4:
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njUnitMatrix(0);
                njTranslateEx(&work->worldPosition);
                njRotateEx(&work->worldAngles, 0);
                vecCalcDirectionAnglesMasked(&work->position, &work->worldPosition, &work->angles, 0, 2);
                work->angles.x = emitter->pitch;
                work->angles.z = animatedRoll;
                njPopMatrixEx();
                break;
            }
            parameters2 = work->resource->parameters;
            if ((s32) parameters2->count > 4) {
                spriteDrawFlags = parameters2->values[4].s;
            } else {
                spriteDrawFlags = 0;
            }
            if (spriteDrawFlags & 1) {
                fn_80296EEC(1, 3, 0);
            }
            spriteModeFlags = work->resource->parameters->values[5].s;
            if (spriteModeFlags & 0x80000) {
                work->unk176 = (u16) spriteModeFlags;
                effDrawTexturedSpriteStrip(sprite, &work->position, &work->angles, work->unk176);
            } else {
                effDrawTexturedSpriteStrip(sprite, &work->position, &work->angles, 0x4000U);
            }
            fn_80296EEC(1, 3, 1);
        }
    } else {
        modelOrientationMode = emitter->orientationMode;
        switch (modelOrientationMode) {
        default:
            work->angles.x = lbl_80311970[7].s;
            work->angles.y = lbl_80311970[8].s;
            work->angles.z = animatedRoll;
            break;
        case 1:
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            modelPitchAngles.z = 0;
            modelPitchAngles.y = particle->heading;
            modelPitchAngles.x = emitter->pitch;
            njUnitMatrix(0);
            njRotateEx(&work->worldAngles, 0);
            njRotateEx(&modelPitchAngles, 0);
            effMatrixToAnglesYXZ(0, &work->angles);
            work->angles.z = (s32)((u32)work->angles.z + (u32)(animatedRoll));
            njPopMatrixEx();
            break;
        case 2:
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            modelRadialAngles.z = 0;
            modelRadialAngles.x = 0;
            modelRadialAngles.y = particle->heading;
            njUnitMatrix(0);
            njRotateEx(&work->worldAngles, 0);
            njRotateEx(&modelRadialAngles, 0);
            effMatrixToAnglesYXZ(0, &work->angles);
            work->angles.z = (s32)((u32)work->angles.z + (u32)(animatedRoll));
            njPopMatrixEx();
            break;
        case 3:
            work->angles.x = particle->orientation.x;
            work->angles.y = particle->orientation.y;
            work->angles.z = (s32)((u32)particle->orientation.z + (u32)animatedRoll);
            break;
        case 4:
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            njUnitMatrix(0);
            njTranslateEx(&work->worldPosition);
            njRotateEx(&work->worldAngles, 0);
            vecCalcDirectionAnglesMasked(&work->position, &work->worldPosition, &work->angles, 0, 2);
            work->angles.x = emitter->pitch;
            work->angles.z = animatedRoll;
            njPopMatrixEx();
            break;
        }
        texture2 = work->texture;
        if (texture2 != 0) {
            textureFlags = texture2->unk4;
        } else {
            textureFlags = 0;
        }
        parameters3 = work->resource->parameters;
        if ((s32) parameters3->count > 4) {
            modelDrawFlags = parameters3->values[4].s;
        } else {
            modelDrawFlags = 0;
        }
        if (modelDrawFlags & 1) {
            fn_80296EEC(1, 3, 0);
        }
        textureFrames = emitter->textureFrames;
        if (textureFrames != 0) {
            effDrawModelAndAdvanceMotion(work, effGetTextureFrameId(textureFrames, particle->textureIndex, emitter->textureFrameCount), textureFlags);
        } else {
            effDrawModelAndAdvanceMotion(work, 0, textureFlags);
        }
        fn_80296EEC(1, 3, 1);
    }
    work->angles.z = savedRoll;
}

/* NON_MATCHING: effUsesSpriteParticle - pass 1: the reviewed zero-mode or missing-model predicate has a different branch layout. */
s32 effUsesSpriteParticle(EffectWork *work) {
    s32 zeroModelMode;
    s32 useSprite;

    useSprite = 0;
    zeroModelMode = (u32) work->resource->parameters->values[0x12].s == 0U;
    if ((zeroModelMode != 0) || ((zeroModelMode == 0) && ((EffectNode *) work->modelNode == 0))) {
        useSprite = 1;
    }
    return useSprite;
}

/* NON_MATCHING: effVecRotateXZAroundPoint - coordinate-difference temporary register allocation remains different. */
void effVecRotateXZAroundPoint(EffectVec *point, EffectVec *pivot, s32 angle) {
    f32 pivotX;
    f32 cosine;
    f32 offsetZ;
    f32 offsetX;
    f32 deltaZ;
    f32 sine;

    deltaZ = point->z - pivot->z;
    offsetX = point->x - pivot->x;
    offsetZ = deltaZ;
    if ((offsetX != lbl_80348F80) || (offsetZ != lbl_80348F80)) {
        sine = njSin(angle);
        cosine = njCos(angle);
        point->x = (offsetX * cosine) - (offsetZ * sine);
        point->z = (offsetX * sine) + (offsetZ * cosine);
        pivotX = pivot->x;
        point->x += pivotX;
        point->z += pivot->z;
    }
}

/* NON_MATCHING: effOffsetPointRadially - pass 1: explicit single rounding of the three-dimensional norm changes stack layout. */
s32 effOffsetPointRadially(EffectVec *point, EffectVec *origin, s32 xzOnly, f32 distance) {
    EffectVec offset;
    volatile f32 squareX, squareY, squareZ;
    f32 offsetZ2D;
    f32 length2D;
    f32 factor2D;
    f32 offsetZ3D;
    f32 length3D;
    f32 offsetX2D;
    f32 offsetY3D;
    f32 offsetX3D;
    f32 factor3D;

    if (xzOnly != 0) {
        offsetX2D = point->x - origin->x;
        offsetZ2D = point->z - origin->z;
        offset.x = offsetX2D;
        offset.z = offsetZ2D;
        if ((offsetX2D == lbl_80348F80) && (offsetZ2D == lbl_80348F80)) {
            return 0;
        }
        length2D = fn_80291A5C((offsetX2D * offsetX2D) + (offset.z * offset.z));
        factor2D = (length2D + distance) / length2D;
        point->x = (offset.x * factor2D) + origin->x;
        point->z = (offset.z * factor2D) + origin->z;
        goto block_12;
    }
    offsetX3D = point->x - origin->x;
    offsetY3D = point->y - origin->y;
    offset.x = offsetX3D;
    offsetZ3D = point->z - origin->z;
    offset.y = offsetY3D;
    offset.z = offsetZ3D;
    if ((offsetX3D == lbl_80348F80) && (offsetY3D == lbl_80348F80) && (offsetZ3D == lbl_80348F80)) {
        return 0;
    }
    /* [V] BE648-664 has three fmuls and two fadds, without contraction. */
    squareY = offset.y * offset.y;
    squareX = offset.x * offset.x;
    squareZ = offset.z * offset.z;
    length3D = fn_80291A5C(squareZ + (squareX + squareY));
    factor3D = (lbl_80348F70 / length3D) * (length3D + distance);
    point->z = (offset.z * factor3D) + origin->z;
    point->y = (offset.y * factor3D) + origin->y;
    point->x = (offset.x * factor3D) + origin->x;
    if ((offset.x == lbl_80348F80) && (offset.z == lbl_80348F80)) {
        return 0;
    }
block_12:
    return 1;
}

/* NON_MATCHING: effSmoke3ParticleTask - pass 1: typed particle views, explicit FE state and ordered magnitude tests change code generation. */
void effSmoke3ParticleTask(EffectTask *task) {
    EffectVec screenPosition;
    EffectVec radialOrigin;
    EffectVec localPosition;
    EffectContext *context2;
    EffectMotion *parentMotion;
    EffectParameters *parameters;
    EffectTask *parentTask;
    EffectWork *work;
    /* [V] 800BE73C-7DC: skipped parent load selects FF or 5;
     * both bypass all parent reads, and the R26 tail is guarded. */
    EffectWork *parentWork;
    f32 randomScale;
    f32 clipRadius;
    f32 radialDistance;
    f32 cosine;
    f32 randomScaleLimit;
    f32 offsetZ;
    f32 offsetX;
    f32 sine;
    f32 negativeClipRadius;
    s16 fadeInFrames;
    s16 fadeAge;
    s16 delayFrames;
    s16 lifetime;
    s16 age;
    s32 orientationMode;
    s32 finalTextureIndex;
    s32 orbitStep;
    s32 textureIndex;
    s32 finalTextureCount;
    s32 nextTextureIndex;
    s32 textureFrameCount;
    s32 removed;
    s32 hasRadialDirection;
    s32 isBattleArea;
    u32 parentSecondaryMotion;
    u32 drawSuppressed;
    u8 state;
    EffectParticle *particle;
    EffectParticleEmitterController *emitter;

    work = task->work;
    emitter = 0;
    removed = 0;
    parentTask = task->parent;
    parameters = work->resource->parameters;
    particle = work->unk260;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    } else if (parentTask->flags & 0x40) {
        if ((u8) task->state == 3) {
            task->state = 5;
        } else {
            task->state = 0xFF;
        }
    } else {
        parentWork = parentTask->work;
        emitter = parentWork->unk260;
    }
    state = task->state;
    switch ((s32) state) {
    case 0x0:
        task->unk1B = 0xFB;
        work->texture = parentWork->texture;
        work->unk176 = parentWork->unk176;
        work->flags |= 0x1000;
        task->state = 6;
        /* fallthrough */
    case 0x6:
        memcpy(&particle->emitterMatrix, &emitter->particleTemplate.emitterMatrix, 0x40U);
        particle->localPosition.x = (f32) work->position.x;
        particle->localPosition.y = (f32) work->position.y;
        particle->localPosition.z = (f32) work->position.z;
        work->worldPosition = parentWork->worldPosition;
        work->worldAngles = parentWork->worldAngles;
        if ((s16) emitter->orientationMode == 3) {
            particle->orientation.x = parentWork->angles.x;
            particle->orientation.y = parentWork->angles.y;
            particle->orientation.z = parentWork->angles.z;
        }
        work->scale.x = parentWork->scale.x;
        work->scale.y = parentWork->scale.y;
        work->scale.z = parentWork->scale.z;
        work->colorOffsets = parentWork->colorOffsets;
        particle->clipRadiusStep = (f32) ((emitter->scaleRatio - lbl_80348F70) * particle->clipRadius);
        randomScaleLimit = parameters->values[0x2F].f;
                if (randomScaleLimit >= lbl_80348F74) {
            randomScale = ((randomScaleLimit - lbl_80348F70) * (lbl_80348F78 * (f32) rand())) + lbl_80348F70;
            work->scale.x *= randomScale;
            work->scale.y *= randomScale;
            work->scale.z *= randomScale;
            particle->clipRadius = (f32) (particle->clipRadius * randomScale);
        }
        if ((s16) emitter->fadeInFrames > 0) {
            work->colorOffsets.alpha = lbl_80348F7C;
        } else {
            work->colorOffsets.alpha = lbl_80348F80;
        }
        work->remainingFrames = (s16) parameters->values[0x28].s;
        if ((u32) parameters->values[0x31].s != 0U) {
            work->angles.z = (s32)((lbl_80348F84 * (lbl_80348F78 * (f32) rand())));
        } else {
            work->angles.z = (s32)((lbl_80348F88 * parameters->values[0x32].f));
        }
        parentMotion = parentWork->motion;
        if (parentMotion != 0) {
            work->motion = parentMotion;
            work->motionFrame = lbl_80348F80;
            work->motionSpeed = parentWork->motionSpeed;
            work->unk19C = 1;
        }
        parentSecondaryMotion = parentWork->unkEC;
        if (parentSecondaryMotion != 0) {
            work->unkEC = parentSecondaryMotion;
        }
        task->state = 1;
        /* fallthrough */
    case 0x1:
        if ((s32) parameters->values[0x10].s <= -1) {
            memcpy(&particle->emitterMatrix, &emitter->particleTemplate.emitterMatrix, 0x40U);
            work->worldPosition = parentWork->worldPosition;
            work->worldAngles = parentWork->worldAngles;
            if ((s16) emitter->orientationMode == 3) {
                particle->orientation.x = parentWork->angles.x;
                particle->orientation.y = parentWork->angles.y;
                particle->orientation.z = parentWork->angles.z;
            }
        }
        fadeAge = particle->age;
        fadeInFrames = emitter->fadeInFrames;
        if (fadeAge < fadeInFrames) {
            work->colorOffsets.alpha = (emitter->fadeInStep * (f32) fadeAge) + lbl_80348F7C;
        } else if (fadeAge == fadeInFrames) {
            work->colorOffsets.alpha = lbl_80348F80;
        } else {
            lifetime = emitter->lifetime;
            if (fadeAge > (s32) (lifetime - emitter->fadeOutFrames)) {
                work->colorOffsets.alpha = (emitter->fadeOutStep * (f32) (lifetime - fadeAge)) + lbl_80348F7C;
            } else if (fadeAge == lifetime) {
                work->colorOffsets.alpha = lbl_80348F7C;
            }
        }
        context2 = parentWork->context;
        if (context2 != 0) {
            drawSuppressed = context2->unk1A0;
        } else {
            drawSuppressed = 1;
        }
        if ((s32) drawSuppressed == 0) {
            if ((s32) work->unk184 == 0) {
                localPosition.x = particle->localPosition.x;
                localPosition.y = particle->localPosition.y;
                localPosition.z = particle->localPosition.z;
                if ((u32) parameters->values[0x1B].s != 0U) {
                    localPosition.x *= parameters->values[0x1C].f;
                    localPosition.z *= parameters->values[0x1D].f;
                }
                njCalcPoint(&particle->emitterMatrix, &localPosition, &work->position.x);
                work->position.x += work->worldPosition.x;
                work->position.y += work->worldPosition.y;
                work->position.z += work->worldPosition.z;
            }
            if ((s16) work->remainingFrames == 0) {
                isBattleArea = 0;
                if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                    isBattleArea = 1;
                }
                if (((u32) (-isBattleArea | isBattleArea) >> 0x1FU) == 0) {
                    njProjectScreen(0, &work->position.x, &screenPosition);
                    screenPosition.x = effScreenPlace(screenPosition.x);
                    clipRadius = particle->clipRadius;
                    if (!(screenPosition.x > (lbl_80348F90 + clipRadius))) {
                        negativeClipRadius = -clipRadius;
                        if (!(screenPosition.x < negativeClipRadius) && !(screenPosition.y > (lbl_80348F94 + clipRadius)) && !(screenPosition.y < negativeClipRadius)) {
                            effDrawSmokeParticle(work, parentWork);
                        }
                    }
                } else {
                    effDrawSmokeParticle(work, parentWork);
                }
            }
        }
        hasRadialDirection = 1;
        radialOrigin.x = lbl_802B11D4.x;
        radialOrigin.y = lbl_802B11D4.y;
        radialOrigin.z = lbl_802B11D4.z;
        particle->localPosition.y = (f32) ((particle->speed * emitter->verticalSpeedFactor) + particle->localPosition.y);
        radialDistance = particle->speed * emitter->radialSpeedFactor;
                if (fabs(radialDistance) >= lbl_80348F98) {
            orientationMode = parameters->values[0x18].s;
            if (((u32) orientationMode == 0U) || ((u32) orientationMode == 4U)) {
                hasRadialDirection = effOffsetPointRadially((EffectVec *) particle, (EffectVec *) &radialOrigin, 0, radialDistance);
            } else {
                radialOrigin.y = particle->localPosition.y;
                hasRadialDirection = effOffsetPointRadially((EffectVec *) particle, (EffectVec *) &radialOrigin, 1, radialDistance);
            }
        }
        particle->speed = (f32) (particle->speed + particle->acceleration);
        orbitStep = particle->orbitStep;
        if (((orbitStep != 0) || ((s32) emitter->orbitAcceleration != 0)) && (hasRadialDirection != 0)) {
            offsetX = particle->localPosition.x - radialOrigin.x;
            offsetZ = particle->localPosition.z - radialOrigin.z;
            if ((offsetX != lbl_80348F80) || (offsetZ != lbl_80348F80)) {
                sine = njSin(orbitStep);
                cosine = njCos(orbitStep);
                particle->localPosition.x = (f32) ((offsetX * cosine) - (offsetZ * sine));
                particle->localPosition.z = (f32) ((offsetX * sine) + (offsetZ * cosine));
                particle->localPosition.x = (f32) (particle->localPosition.x + radialOrigin.x);
                particle->localPosition.z = (f32) (particle->localPosition.z + radialOrigin.z);
            }
            particle->heading = (s32)((u32)particle->heading - (u32)particle->orbitStep);
            particle->orbitStep = (s32)((u32)particle->orbitStep + (u32)emitter->orbitAcceleration);
        }
        work->scale.x += parentWork->scaleModifier.x;
        work->scale.y += parentWork->scaleModifier.y;
        work->scale.z += parentWork->scaleModifier.z;
        particle->clipRadius = (f32) (particle->clipRadius + particle->clipRadiusStep);
        if (work->scale.x < lbl_80348F80) {
            work->scale.x = lbl_80348F80;
        }
        if (work->scale.y < lbl_80348F80) {
            work->scale.y = lbl_80348F80;
        }
        if (work->scale.z < lbl_80348F80) {
            work->scale.z = lbl_80348F80;
        }
        if ((work->scale.x == lbl_80348F80) && (work->scale.y == lbl_80348F80) && (work->scale.z == lbl_80348F80)) {
            task->state = 4;
        } else {
            if ((emitter->flags & 4) && ((s16) work->remainingFrames == 0)) {
                if (((s16) particle->textureTicks == 0) && (textureIndex = particle->textureIndex, ((textureIndex < (s32) emitter->textureFrameCount) != 0))) {
                    particle->textureIndex = (s32) (textureIndex + 1);
                    if (((s32) particle->textureIndex == (s32) emitter->textureFrameCount) && (emitter->flags & 1)) {
                        particle->textureIndex = 0;
                    }
                    nextTextureIndex = particle->textureIndex;
                    textureFrameCount = emitter->textureFrameCount;
                    if (nextTextureIndex < textureFrameCount) {
                        particle->textureTicks = (s16) ((s16)effGetTextureFrameDuration(emitter->textureFrames, nextTextureIndex, textureFrameCount) - 1);
                    }
                } else if ((s32) particle->textureIndex != (s32) emitter->textureFrameCount) {
                    particle->textureTicks = (s16) (particle->textureTicks - 1);
                }
                finalTextureIndex = particle->textureIndex;
                finalTextureCount = emitter->textureFrameCount;
                if ((finalTextureIndex == finalTextureCount) && (finalTextureIndex > 0)) {
                    particle->textureIndex = (s32) (finalTextureCount - 1);
                }
            }
            age = particle->age;
            if (age == (s16) emitter->lifetime) {
                if ((u8) parentTask->state != 1) {
                    task->state = 4;
                } else {
                    task->state = 2;
                }
            } else {
                delayFrames = work->remainingFrames;
                if (delayFrames == 0) {
                    particle->age = (s16) (age + 1);
                } else {
                    work->remainingFrames = delayFrames - 1;
                }
            }
        }
        break;
    case 0x4:
        if (particle != 0) {
            memFreeField(particle);
        }
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        task->state = 3;
        break;
    case 0x2:
        taskPoolReleaseSlot(parentWork->taskPool, (s32) work->poolSlot);
        /* fallthrough */
    case 0xFF:
        if (particle != 0) {
            memFreeField(particle);
        }
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        task->state = 5;
        /* fallthrough */
    case 0x5:
        effClearTaskCallback(task);
        removed = 1;
        break;
    case 0xFE:
        break;
    default:
        if ((u8) parentTask->state == 1) {
            taskPoolReleaseSlot(parentWork->taskPool, (s32) work->poolSlot);
            task->state = 5;
        }
        break;
    }
    if ((emitter != 0) && (removed == 0)) {
        parentWork->processedParticles += 1;
    }
    if ((emitter != 0) && ((u32) parentWork->processedParticles == (u32) parentWork->taskPool->count) && (emitter->flags & 2)) {
        drawStatePop(0);
    }
}

/* NON_MATCHING: effInitParticleFromEmitterTemplate - pass 1: the particle copy matches structurally but numeric literal relocations differ. */
void effInitParticleFromEmitterTemplate(EffectParticleEmitterController *emitter, EffectParticle *particle) {
    *particle = emitter->particleTemplate;
    particle->speed += emitter->speedRandomRange * (lbl_80348F78 * (f32) rand());
    particle->acceleration += emitter->accelerationRandomRange * (lbl_80348F78 * (f32) rand());
}

/* NON_MATCHING: effInitSmokeEmitterController - Unsigned rate conversion and register allocation remain different. */
void effInitSmokeEmitterController(EffectWork *work, EffectParticleEmitterController *emitter) {
    u8 blendAlpha;
    EffectParameters *parameters;
    EffectParameters *particleParameters;
    EffectPoint *oldPoints;
    EffectPoint *points;
    f32 configuredArc;
    f32 scaleYSquared;
    f32 fadeInStep;
    f32 fadeOutStep;
    f32 limitedLifetime;
    f32 minimumSpawnInterval;
    f32 effectiveLifetime;
    f32 arcDegrees;
    s16 particleLifetime;
    s16 fadeOutFrames;
    s16 fadeInFrames;
    s32 zeroModelMode;
    s32 red;
    s32 green;
    s32 blue;
    s32 pitchAngle;
    s32 emissionFrames;
    s32 pitchDegrees;
    s32 poolCapacity;
    s32 useSprite;
    u16 pointCount;
    u16 requiredPointSlots;

    oldPoints = work->unk25C;
    parameters = work->resource->parameters;
    if (oldPoints != 0) {
        memFreeField(oldPoints);
        work->unk25C = 0;
    }
    drawStateInitDefault(&emitter->drawState);
    setBlendModeFactors(&emitter->drawState, parameters->values[0x13].s, &blendAlpha);
    red = parameters->values[0x14].s;
    emitter->sprite.color.r = (u8) red;
    green = parameters->values[0x15].s;
    emitter->sprite.color.g = (u8) green;
    blue = parameters->values[0x16].s;
    emitter->sprite.color.b = (u8) blue;
    if (((u8) emitter->sprite.color.r == 0) && ((u8) emitter->sprite.color.g == 0) && ((u8) emitter->sprite.color.b == 0)) {
        emitter->sprite.unk10 = 0;
    } else {
        emitter->sprite.unk10 = 1;
    }
    work->colorOffsets.red = effColorByteToSignedFloat((s32) (u8) red);
    work->colorOffsets.green = effColorByteToSignedFloat((s32) (u8) green);
    work->colorOffsets.blue = effColorByteToSignedFloat((s32) (u8) blue);
    if ((lbl_80348F7C == work->colorOffsets.red) && (lbl_80348F7C == work->colorOffsets.green) && (lbl_80348F7C == work->colorOffsets.blue)) {
        work->colorOffsets.blue = lbl_80348F80;
        work->colorOffsets.green = lbl_80348F80;
        work->colorOffsets.red = lbl_80348F80;
    }
    if ((u32) parameters->values[0x17].s != 0U) {
        work->unk176 = 0;
    } else {
        work->unk176 = 3;
    }
    emitter->orientationMode = (s16) parameters->values[0x18].s;
    configuredArc = parameters->values[0x1A].f;
    if (configuredArc == lbl_80348F80) {
        arcDegrees = 360.0f;
    } else {
        arcDegrees = configuredArc;
    }
    work->emissionPointCount = (u16) parameters->values[0x1E].s;
    pointCount = work->emissionPointCount;
    if (pointCount != 0) {
        work->unk25C = memCallocField(1, pointCount * 0x18);
    } else {
        work->unk25C = 0;
    }
    points = work->unk25C;
    if (points != 0) {
        points->arcDegrees = arcDegrees;
        work->spawnRadiusRandomRange = parameters->values[0x20].f;
        emitter->particleTemplate.speed = parameters->values[0x21].f;
        emitter->speedRandomRange = parameters->values[0x22].f;
        emitter->particleTemplate.acceleration = parameters->values[0x23].f;
        emitter->accelerationRandomRange = parameters->values[0x24].f;
        emitter->particleTemplate.orbitStep = (s32)((lbl_80348F88 * parameters->values[0x25].f));
        emitter->orbitAcceleration = (s32)((lbl_80348F88 * parameters->values[0x26].f));
        pitchDegrees = parameters->values[0x27].s;
        emitter->pitch = (s32)((lbl_80348F88 * -(f32) pitchDegrees));
        emitter->fadeInFrames = (s16) parameters->values[0x29].s;
        emitter->lifetime = (s16) parameters->values[0x2A].s;
        emitter->fadeOutFrames = (s16) parameters->values[0x2B].s;
        fadeInFrames = emitter->fadeInFrames;
        if (fadeInFrames == 0) {
            fadeInStep = lbl_80348F70;
        } else {
            fadeInStep = lbl_80348F70 / (f32) fadeInFrames;
        }
        emitter->fadeInStep = fadeInStep;
        fadeOutFrames = emitter->fadeOutFrames;
        if (fadeOutFrames == 0) {
            fadeOutStep = lbl_80348F70;
        } else {
            fadeOutStep = lbl_80348F70 / (f32) fadeOutFrames;
        }
        emitter->fadeOutStep = fadeOutStep;
        emitter->scaleRatio = parameters->values[0x30].f;
        if (emitter->scaleRatio == lbl_80348F80) {
            emitter->scaleRatio = lbl_80348F70;
        }
        emitter->rollStep = (s32)((lbl_80348F88 * parameters->values[0x33].f));
        if ((u32) parameters->values[0x34].s != 0U) {
            emitter->flags |= 1;
        }
        pitchAngle = (s32)((lbl_80348F88 * (f32) pitchDegrees));
        emitter->verticalSpeedFactor = njCos(pitchAngle);
        emitter->radialSpeedFactor = njSin(pitchAngle);
        emitter->textureFrames = (u32 *) &parameters->values[0x36];
        emitter->textureFrameCount = effCountTextureFrameEntries(work, 0x36);
        emitter->particleTemplate.textureIndex = 0;
        emitter->particleTemplate.age = 0;
        emitter->particleTemplate.textureTicks = effGetTextureFrameDuration(emitter->textureFrames, emitter->particleTemplate.textureIndex, emitter->textureFrameCount);
        if ((s32) emitter->textureFrameCount >= 1) {
            emitter->flags |= 4;
        }
        emitter->sprite.scrollV = 0;
        emitter->sprite.scrollU = 0;
        emitter->sprite.texture = work->texture;
        emitter->sprite.unkA = 0;
        particleParameters = work->resource->parameters;
        emitter->alphaFactor = 0.003921569f * (f32) blendAlpha;
        emitter->drawState.unk24 = work->unk2C;
        if ((u32) particleParameters->values[0x13].s == 3U) {
            emitter->sprite.unkC = 1;
        } else {
            emitter->sprite.unkC = 0;
        }
        useSprite = 0;
        zeroModelMode = (u32) work->resource->parameters->values[0x12].s == 0U;
        if ((zeroModelMode != 0) || ((zeroModelMode == 0) && ((EffectNode *) work->modelNode == 0))) {
            useSprite = 1;
        }
        if (useSprite != 0) {
            emitter->flags |= 2;
        }
        if (emitter->flags & 2) {
            scaleYSquared = (f32) pow((f64) work->scale.y, 2.0);
            emitter->particleTemplate.clipRadius = fn_80291A5C((f32) pow((f64) work->scale.x, 2.0) + scaleYSquared);
        } else {
            emitter->particleTemplate.clipRadius = effCalcScaledModelRadius(7, mldGetChunkPayload(work->modelNode), &work->scale);
        }
        work->initialSpawnDelayRange = (s16) particleParameters->values[0x2E].s;
        minimumSpawnInterval = (f32) particleParameters->values[0x2D].u;
        if ((s32)(minimumSpawnInterval) <= 0) {
            minimumSpawnInterval = lbl_80348F70;
        }
        emissionFrames = particleParameters->values[0x35].s;
        if ((u32) emissionFrames != 0U) {
            particleLifetime = emitter->lifetime;
            if ((u32) particleLifetime > (u32) emissionFrames) {
                limitedLifetime = (f32) (u32) emissionFrames;
            } else {
                limitedLifetime = (f32) particleLifetime;
            }
            effectiveLifetime = limitedLifetime;
        } else {
            effectiveLifetime = (f32) emitter->lifetime;
        }
        requiredPointSlots = work->emissionPointCount;
        poolCapacity = (s32)((lbl_80348F70 + (f32) ceil((f64) ((lbl_80348F70 / minimumSpawnInterval) * ((f32) (work->emissionPointCount + 1) * (2.0f + ((f32) (s16) particleParameters->values[0x28].s + effectiveLifetime)))))));
        if (poolCapacity < (s32) requiredPointSlots) {
            poolCapacity = (s32) requiredPointSlots;
        }
        /* [V] BF2FC/BF774-77C: the nonzero u16 count guards this body,
         * and the signed clamp keeps the full-word argument positive. */
        work->taskPool = effAllocTaskPool(poolCapacity);
        work->poolCapacity = (u16) poolCapacity;
    }
}

/* NON_MATCHING: effFreeWorkBuffers - pass 1: typed private-state cleanup changes branch and register allocation. */
void effFreeWorkBuffers(EffectWork *work) {
    EffectPoint *points;
    s32 pointsAreNull;
    s32 controllerIsNull;
    void *controllerBuffer;

    points = work->unk25C;
    controllerBuffer = work->unk260;
    pointsAreNull = points == 0;
    if ((pointsAreNull == 0) && (pointsAreNull == 0)) {
        memFreeField(points);
    }
    controllerIsNull = controllerBuffer == 0;
    if ((controllerIsNull == 0) && (controllerIsNull == 0)) {
        memFreeField(controllerBuffer);
    }
}

/* NON_MATCHING: effResetEmissionPoints - Only integer-to-float conversion bias literal relocations differ; point traversal instructions match. */
#pragma dont_inline on
void effResetEmissionPoints(EffectWork *work) {
    EffectParameters *parameters;
    EffectPoint *points;
    EffectPoint *point;
    f32 radius;
    /* [V] The three call sites are 800B9A3C, 800BFE1C and 80149D14.
     * BF194 / 8014A1FC set count zero with a null point array or allocate
     * the positive count. 801E194C dereferences the allocation before
     * returning; a successfully initialized positive count has F30 defined. */
    f32 angleStepDegrees;
    s32 pointIndex;
    s32 randomLayout;
    s32 emissionFrames;
    s32 configuredEmissionFrames;
    s32 angleDegrees;
    s16 initialDelayRange;

    emissionFrames = -1;
    parameters = work->resource->parameters;
    configuredEmissionFrames = parameters->values[0x35].s;
    if ((u32) configuredEmissionFrames != 0U) {
        emissionFrames = configuredEmissionFrames;
    }
    work->remainingFrames = (s16) emissionFrames;
    pointIndex = 0;
    angleDegrees = 0;
    points = work->unk25C;
    radius = parameters->values[0x19].f;
    emissionFrames = parameters->values[0x1F].s;
    randomLayout = emissionFrames;
    initialDelayRange = work->initialSpawnDelayRange;
    point = points;
    if (points != 0) {
        angleStepDegrees = points->arcDegrees / (f32) work->emissionPointCount;
    }
    while (pointIndex < (s32) work->emissionPointCount) {
        if (pointIndex == 0) {
            point->spawnDelay = 0;
        } else {
            point->spawnDelay = (s32)(((f32) initialDelayRange * (lbl_80348F78 * (f32) rand())));
        }
        if (randomLayout == 0) {
            calcCirclePointXZ(point, &lbl_802B11C8, angleDegrees, radius);
            point->angle = (s32)((lbl_80348F88 * (f32) angleDegrees));
            angleDegrees = (s32)(((f32) angleDegrees + angleStepDegrees));
        }
        pointIndex += 1;
        point++;
    }
}
#pragma dont_inline reset

/* NON_MATCHING: eff_smoke3 - Word-sized pool search and typed particle copies change stack/register allocation. */
void eff_smoke3(EffectTask *task) {
    EffectVec viewPosition;
    EffectContext *context2;
    EffectParticleEmitterController *emitter2;
    EffectParameters *parameters;
    EffectParameters *parameters2;
    EffectPoint *point;
    EffectPoint *emissionPoint;
    EffectPool *pool;
    EffectPool *pool2;
    EffectPool *pool3;
    EffectPool *pool4;
    EffectTask **poolEntry;
    EffectTask *particleTask;
    EffectTexture *texture2;
    EffectTexture *texture3;
    EffectWork *work;
    EffectWork *particleWork;
    EffectWork *originParticleWork;
    f32 scaleDeltaRatio;
    f32 spawnAngleDegrees;
    f32 spawnRadius;
    s16 emissionFrames;
    s32 pointsAreNull;
    s32 controllerIsNull;
    s32 attachmentMode;
    s32 randomLayout;
    s32 spawnDelay;
    s32 textureLoadResult;
    /* [V] 800BFC8C-FD40 repeats the unchanged area guard before
     * reading R24; the skipped definition cannot reach that read. */
    s32 scriptUpdated;
    s32 pointIndex;
    s32 spawnIntervalRange;
    s32 depthMode;
    s32 isBattleArea;
    s32 isBattleAreaWithoutPool;
    s32 isBattleAreaForStart;
    s32 isBattleAreaForAttachment;
    u16 poolCapacity;
    u16 reuseCapacity;
    u16 remainingSlots;
    u16 freeSlot;
    u8 state;
    u8 taskFlags;
    EffectParticleEmitterController *idleEmitter;
    void *emitterBuffer;
    EffectParticle *particle;
    EffectParticle *spawnedParticle;
    EffectParticleEmitterController *emitter;

    work = task->work;
    taskFlags = task->flags;
    parameters = work->resource->parameters;
    if ((taskFlags & 0x20) || (taskFlags & 0x40)) {
        task->state = 0xFF;
    }
    if ((s32) lbl_80311AD4[6] == 0xF) {
        task->state = 0xFF;
    }
    state = task->state;
    switch ((s32) state) {
    case 0x0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if ((u32) work->resource->parameters->count < 0x37U) {
            task->state = 4;
        } else {
            scptTskInit(task);
            context2 = work->context;
            if (context2 != 0) {
                context2->unk1A0 = 0;
                context2->unk260[0] = effScriptDrawNoOp;
                context2->unk31C = effFinishEffectCycle;
            }
            effInitAttachmentFromParameters(work);
            motionSetByIndex(work, 0, lbl_80348F70);
            motionSetSecondaryByIndex(work, 1);
            work->texture = eff_getTexture(work);
            texture2 = work->texture;
            if (texture2 != 0) {
                textureLoadResult = texLoadTexList(texture2);
                if (textureLoadResult == -1) {
                    debugPrintf(lbl_802B12BC);
                }
            }
            emitter2 = memCallocField(1, 0x108U);
            effInitSmokeEmitterController(work, emitter2);
            work->unk260 = emitter2;
            parameters2 = work->resource->parameters;
            if ((s32) parameters2->count > 3) {
                depthMode = parameters2->values[3].s;
            } else {
                depthMode = 0;
            }
            if (depthMode == 0) {
                njCalcPoint(0, &work->position.x, &viewPosition);
                task->sortDepth = -100.0f + viewPosition.z;
                if (task->sortDepth > -32.0f) {
                    task->sortDepth = -32.0f;
                }
            } else if (depthMode == 0xFF) {
                task->sortDepth = -16.0f;
            } else if (depthMode >= 0x100) {
                task->sortDepth = -240.0f - (f32) (depthMode - 0x100);
            } else if (depthMode > 0) {
                task->sortDepth = -200.0f;
            }
            if ((u32) parameters->values[0x11].s != 0U) {
                task->work->startPending = 1;
                task->state = 2;
            } else {
                task->work->stopPending = 1;
                task->state = 1;
            }
        case 0x1:
            pool = work->taskPool;
            if (pool != 0) {
                if ((u32) pool->count != 0) {
                    idleEmitter = work->unk260;
                    task->state = 2;
                    scriptUpdated = scptTskUpdateActor(work);
                    effUpdateWorldTransformAndMatrix(work, &idleEmitter->particleTemplate.emitterMatrix);
                    task->state = 1;
                    if (idleEmitter->flags & 2) {
                        work->processedParticles = 0;
                        fn_80299040(work->texture);
                        drawStatePush(&idleEmitter->drawState);
                    }
                } else {
                    isBattleArea = 0;
                    if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                        isBattleArea = 1;
                    }
                    if (((u32) (-isBattleArea | isBattleArea) >> 0x1FU) == 0) {
                        scriptUpdated = scptTskUpdateActor(work);
                    }
                }
            } else {
                isBattleAreaWithoutPool = 0;
                if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                    isBattleAreaWithoutPool = 1;
                }
                if (((u32) (-isBattleAreaWithoutPool | isBattleAreaWithoutPool) >> 0x1FU) == 0) {
                    scriptUpdated = scptTskUpdateActor(work);
                }
            }
            isBattleAreaForStart = 0;
            if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
                isBattleAreaForStart = 1;
            }
            if ((((u32) (-isBattleAreaForStart | isBattleAreaForStart) >> 0x1FU) == 0) && (scriptUpdated != 0) && ((u32) parameters->values[0x11].s != 0U) && (scptTskConsumeActorTaskRequest(work) == 1)) {
                task->work->startPending = 1;
                task->state = 2;
            }
        }
        break;
    case 0x2:
        emitter = work->unk260;
        if ((s8) (u8) work->startPending != 0) {
            attachmentMode = (s32)((f32)fabs((f32)parameters->values[0x10].s));
            if (attachmentMode == 1) {
                effSetControllerTransform(work, &parameters->values[8]);
            } else if (attachmentMode == 0) {
                work->context->unk178 = 0;
            }
            pool2 = work->taskPool;
            if ((pool2 != 0) && ((u32) pool2->count != 0)) {
                taskPoolDestroyTasks(pool2, (s32) work->poolCapacity);
            }
            work->unk1EC = 0;
            effResetEmissionPoints(work);
            work->startPending = 0;
        }
        isBattleAreaForAttachment = 0;
        if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
            isBattleAreaForAttachment = 1;
        }
        if (((u32) (-isBattleAreaForAttachment | isBattleAreaForAttachment) >> 0x1FU) != 0) {
            attachWorkToTargetNode(work);
        } else {
            scptTskUpdateActor(work);
        }
        effUpdateWorldTransformAndMatrix(work, &emitter->particleTemplate.emitterMatrix);
        scaleDeltaRatio = emitter->scaleRatio - lbl_80348F70;
        work->scaleModifier.x = work->scale.x * scaleDeltaRatio;
        work->scaleModifier.y = work->scale.y * scaleDeltaRatio;
        work->scaleModifier.z = work->scale.z * scaleDeltaRatio;
        emissionFrames = work->remainingFrames;
        if (emissionFrames > 0) {
            work->remainingFrames = emissionFrames - 1;
            goto block_81;
        }
        if (emissionFrames == 0) {
            task->state = 1;
            if (emitter->flags & 2) {
                work->processedParticles = 0;
                fn_80299040(work->texture);
                drawStatePush(&emitter->drawState);
            }
        } else {
block_81:
            emissionPoint = work->unk25C;
            pointIndex = 0;
            randomLayout = parameters->values[0x1F].s;
            spawnIntervalRange = (s32)(parameters->values[0x2C].u - parameters->values[0x2D].u);
            if (spawnIntervalRange < 0) {
                spawnIntervalRange = 0;
            }
            spawnRadius = parameters->values[0x19].f;
            while (pointIndex < (s32) work->emissionPointCount) {
                spawnDelay = emissionPoint->spawnDelay;
                if (spawnDelay == 0) {
                    pool3 = work->taskPool;
                    particleTask = 0;
                    reuseCapacity = work->poolCapacity;
                    if ((u32) pool3->count >= (u32) (reuseCapacity - 1)) {
                        particleTask = effFindReusableTask(pool3, (s32) reuseCapacity);
                    }
                    if (particleTask != 0) {
                        particleTask->state = 6;
                    } else {
                        particleTask = effCreateParticleTask(task, effSmoke3ParticleTask, work->unk178, work->resource);
                        poolCapacity = work->poolCapacity;
                        freeSlot = 0;
                        poolEntry = work->taskPool->tasks;
                        for (remainingSlots = poolCapacity; remainingSlots != 0; remainingSlots--) {
                            if (*poolEntry == 0) {
                                particleTask->work->poolSlot = freeSlot;
                                *poolEntry = particleTask;
                                work->taskPool->count++;
                                break;
                            }
                            poolEntry++;
                            freeSlot++;
                        }
                        if ((s32) freeSlot == (s32) work->poolCapacity) {
                            particleTask->state = 0xFF;
                        }
                    }
                    particleTask->work->unk260 = memCallocField(1, 0x80U);
                    particle = particleTask->work->unk260;
                    *particle = emitter->particleTemplate;
                    particle->speed = (f32) ((emitter->speedRandomRange * (lbl_80348F78 * (f32) rand())) + particle->speed);
                    particle->acceleration = (f32) ((emitter->accelerationRandomRange * (lbl_80348F78 * (f32) rand())) + particle->acceleration);
                    spawnedParticle = particleTask->work->unk260;
                    if (spawnRadius != lbl_80348F80) {
                        if (randomLayout != 0) {
                            spawnAngleDegrees = work->unk25C->arcDegrees * (lbl_80348F78 * (f32) rand());
                            calcCirclePointXZ(emissionPoint, &lbl_802B11BC, (s32)(spawnAngleDegrees), spawnRadius);
                            spawnedParticle->heading = (s32)((lbl_80348F88 * (-spawnAngleDegrees - 90.0f)));
                        } else {
                            spawnedParticle->heading = (s32)(0xFFFFC000U - (u32)emissionPoint->angle);
                        }
                        particleWork = particleTask->work;
                        particleWork->position.x = emissionPoint->position.x;
                        particleWork->position.y = emissionPoint->position.y;
                        particleWork->position.z = emissionPoint->position.z;
                        effOffsetPointRadially(&particleTask->work->position, &lbl_802B11BC, 1, work->spawnRadiusRandomRange * (lbl_80348F78 * (f32) rand()));
                    } else {
                        if (randomLayout == 0) {
                            spawnedParticle->heading = (s32)(0xFFFFC000U - (u32)emissionPoint->angle);
                        }
                        originParticleWork = particleTask->work;
                        originParticleWork->position.x = lbl_802B11BC.x;
                        originParticleWork->position.y = lbl_802B11BC.y;
                        originParticleWork->position.z = lbl_802B11BC.z;
                    }
                    emissionPoint->spawnDelay = (s32)((u32)(s32)(s16)parameters->values[0x2D].s + (u32)(s32)(((f32) spawnIntervalRange * (lbl_80348F78 * (f32) rand()))));
                    if ((s32) emissionPoint->spawnDelay == 0) {
                        emissionPoint->spawnDelay = 1;
                    }
                } else {
                    emissionPoint->spawnDelay = (s32)((u32)spawnDelay - 1U);
                }
                pointIndex += 1;
                emissionPoint++;
            }
            if (emitter->flags & 2) {
                work->processedParticles = 0;
                fn_80299040(work->texture);
                drawStatePush(&emitter->drawState);
            }
        }
        break;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effDestroyTaskPool(work->taskPool, work->poolCapacity);
        texture3 = work->texture;
        if ((texture3 != 0) && ((void *) texture3->unk0->unk8 != 0)) {
            texListRelease(texture3, 0);
        }
        point = work->unk25C;
        emitterBuffer = work->unk260;
        pointsAreNull = point == 0;
        if ((pointsAreNull == 0) && (pointsAreNull == 0)) {
            memFreeField(point);
        }
        controllerIsNull = emitterBuffer == 0;
        if ((controllerIsNull == 0) && (controllerIsNull == 0)) {
            memFreeField(emitterBuffer);
        }
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 0x4:
        if ((u32) work->resource->parameters->count >= 0x37U) {
            task->state = 0;
        }
        break;
    }
    taskRunList(task->children);
}

/* NON_MATCHING: effResetLightAnimation - pass 1: structured typed C; register allocation and literal placement remain different. */
#pragma dont_inline on
void effResetLightAnimation(EffectWork *work) {
    EffectParameters *parameters;
    EffectPoint *oldLightBuffer;
    s32 lightBufferIsNull;

    parameters = work->resource->parameters;
    work->startPending = 0;
    work->stopPending = 0;
    work->remainingFrames = 0;
    oldLightBuffer = work->unk25C;
    lightBufferIsNull = oldLightBuffer == 0;
    if (lightBufferIsNull == 0) {
        if (lightBufferIsNull == 0) {
            memFreeField(oldLightBuffer);
        }
        work->unk25C = 0;
    }
    effMotLightCreate(work);
    motionSetByIndex(work, 0, parameters->values[0x19].f);
    if ((u32) parameters->values[0x10].s == 1U) {
        work->attachmentOffset.x = parameters->values[0xA].f;
        work->attachmentOffset.y = parameters->values[0xB].f;
        work->attachmentOffset.z = parameters->values[0xC].f;
        work->attachmentAngles.x = parameters->values[0xD].s;
        work->attachmentAngles.y = parameters->values[0xE].s;
        work->attachmentAngles.z = parameters->values[0xF].s;
        work->unk16C = 1;
        return;
    }
    work->attachmentOffset.z = lbl_80348F80;
    work->attachmentOffset.y = lbl_80348F80;
    work->attachmentOffset.x = lbl_80348F80;
    work->attachmentAngles.z = 0;
    work->attachmentAngles.y = 0;
    work->attachmentAngles.x = 0;
    work->unk16C = 0;
}
#pragma dont_inline reset

/* NON_MATCHING: effLightTrackSample - pass 1: typed key arena and explicit zero-count net index change code generation. */
#pragma dont_inline on
void effLightTrackSample(s32 index, EffectVec *position, f32 *attenuation)
{
    s32 key = 0, next;
    /* [V] The only callers, C16A0/C1758, pass type-1 with type 0..5. */
    u32 remaining = lbl_8030CEA0.interpolation.frame[index + 3];
    s32 count = lbl_8030CEA0.interpolation.count[index + 3];
    EffectLightKey *keys = &lbl_8030CEA0.tracks.key[(index + 3) * 8];
    f32 fraction;
    while (key < count && remaining > keys[key + 1].duration) {
        remaining -= keys[key + 1].duration;
        key++;
    }
    if (key == count) {
        key = 1;
    }
    if (key == count - 1) {
        next = 1;
    } else if (count == 0) {
        /* [V] 800C03F4-03FC: divw's quotient is killed by mullw by zero.
         * R3 remains key+1 (2 after the key==count adjustment above). */
        next = key + 1;
    } else {
        next = (key + 1) % count;
    }
    fraction = (f32)(s32)remaining / (f32)keys[key + 1].duration;
    position->x = fraction * (keys[next].position.x - keys[key].position.x) + keys[key].position.x;
    position->y = fraction * (keys[next].position.y - keys[key].position.y) + keys[key].position.y;
    position->z = fraction * (keys[next].position.z - keys[key].position.z) + keys[key].position.z;
    if (attenuation != 0) {
        attenuation[0] = fraction * (keys[next + 1].a - keys[key + 1].a) + keys[key + 1].a;
        attenuation[1] = fraction * (keys[next + 1].b - keys[key + 1].b) + keys[key + 1].b;
    }
}
#pragma dont_inline reset

/* NON_MATCHING: effMotLightCreate - Typed lighting defaults and indexed key loops change register allocation. */
void effMotLightCreate(EffectWork *work)
{
    EffectParameters *parameters = work->resource->parameters;
    EffectValue *value = parameters->values;
    EffectLight *light = memCallocField(1, 0x1E0);
    s32 count = value[0x1A].s;
    u32 type = value[0x12].u;
    u32 total = 0;
    s32 i;
    if (light == 0) {
        debugPrintf(lbl_802B12E0);
    }
    /* [V] The allocation's first argument 1 clears all 0x1E0 bytes in
     * 801E196C-19AC. No uninitialized duration is introduced at count zero. */
    if (count <= 0) {
        light->restore = 1;
        count = (s32)(0U - (u32)count);
    } else {
        light->restore = 0;
    }
    if (count > 8) {
        count = 8;
    }
    light->type = type <= 5 ? type : 0;
    light->count = (u8)count;
    light->unk3 = 0;
    switch (light->type) {
    case 0:
        light->count++;
        light->color[0].r = effColorFloatToByte(lbl_8030E830.ambientColor.x);
        light->color[0].g = effColorFloatToByte(lbl_8030E830.ambientColor.y);
        light->color[0].b = effColorFloatToByte(lbl_8030E830.ambientColor.z);
        for (i = 0; i < (s32)light->count - 1; i++) {
            EffectValue *key = &value[0x1B + i * 9];
            light->color[i + 1].r = key[5].u;
            light->color[i + 1].g = key[6].u;
            light->color[i + 1].b = key[7].u;
            light->duration[i] = key[8].u;
            if (light->duration[i] == 0) {
                light->duration[i] = 1;
            }
            total += light->duration[i];
        }
        break;
    case 1:
        light->count++;
        light->position[0] = lbl_8030E830.directionPosition;
        light->color[0].r = effColorFloatToByte(lbl_8030E830.directionColor.x);
        light->color[0].g = effColorFloatToByte(lbl_8030E830.directionColor.y);
        light->color[0].b = effColorFloatToByte(lbl_8030E830.directionColor.z);
        for (i = 0; i < (s32)light->count - 1; i++) {
            EffectValue *key = &value[0x1B + i * 9];
            light->position[i + 1].x = key[0].f;
            light->position[i + 1].y = key[1].f;
            light->position[i + 1].z = key[2].f;
            light->color[i + 1].r = key[5].u;
            light->color[i + 1].g = key[6].u;
            light->color[i + 1].b = key[7].u;
            light->duration[i] = key[8].u;
            if (light->duration[i] == 0) {
                light->duration[i] = 1;
            }
            total += light->duration[i];
        }
        break;
    case 5:
        light->count++;
        light->position[0] = lbl_8030E830.spotPosition;
        light->color[0].r = effColorFloatToByte(lbl_8030E830.spotColor.x);
        light->color[0].g = effColorFloatToByte(lbl_8030E830.spotColor.y);
        light->color[0].b = effColorFloatToByte(lbl_8030E830.spotColor.z);
        light->a[0] = lbl_8030E830.spotA;
        light->b[0] = lbl_8030E830.spotB;
        for (i = 0; i < (s32)light->count - 1; i++) {
            EffectValue *key = &value[0x1B + i * 9];
            light->position[i + 1].x = key[0].f;
            light->position[i + 1].y = key[1].f;
            light->position[i + 1].z = key[2].f;
            light->color[i + 1].r = key[5].u;
            light->color[i + 1].g = key[6].u;
            light->color[i + 1].b = key[7].u;
            light->duration[i] = key[8].u;
            if (light->duration[i] == 0) {
                light->duration[i] = 1;
            }
            light->a[i + 1] = key[3].f;
            light->b[i + 1] = key[4].f;
            total += light->duration[i];
        }
        break;
    default: {
        EffectLightDefault *defaults = &lbl_8030E830.point[light->type - 2];
        light->count++;
        light->position[0] = defaults->position;
        light->color[0].r = effColorFloatToByte(defaults->color.x);
        light->color[0].g = effColorFloatToByte(defaults->color.y);
        light->color[0].b = effColorFloatToByte(defaults->color.z);
        light->a[0] = defaults->a;
        light->b[0] = defaults->b;
        for (i = 0; i < (s32)light->count - 1; i++) {
            EffectValue *key = &value[0x1B + i * 9];
            light->position[i + 1].x = key[0].f;
            light->position[i + 1].y = key[1].f;
            light->position[i + 1].z = key[2].f;
            light->color[i + 1].r = key[5].u;
            light->color[i + 1].g = key[6].u;
            light->color[i + 1].b = key[7].u;
            light->duration[i] = key[8].u;
            if (light->duration[i] == 0) {
                light->duration[i] = 1;
            }
            light->a[i + 1] = key[3].f;
            light->b[i + 1] = key[4].f;
            total += light->duration[i];
        }
        break;
    }
    }
    light->duration[light->count - 1] = light->duration[0];
    if (value[0x13].u != 0 || light->type <= 1 || light->type >= 5) {
        total += light->duration[0];
    }
    light->total = total;
    work->unk25C = (EffectPoint *)light;
}

/* NON_MATCHING: eff_motLight - Typed light channels and motion vectors change stack/register allocation. */
void eff_motLight(EffectTask *task)
{
    EffectWork *work = task->work;
    EffectValue *value = work->resource->parameters->values;
    EffectLight *light;
    EffectLightKey *keys;
    EffectVec position, origin;
    EffectAngles angles;
    EffectMatrix matrix;
    f32 attenuation[2];
    f32 intensity;
    s32 i, slot;
    if (task->flags & 0x20) {
        task->state = 0xFF;
    }
    switch (task->state) {
    case 0:
        task->unk1B = 0xFA;
        work->unk26C = 1;
        if (work->resource->parameters->count < 0x1B) {
            task->state = 4;
            break;
        }
        scptTskInit(task);
        if (work->context != 0) {
            work->context->unk1A0 = 0;
            work->context->unk260[0] = effScriptDrawNoOp;
            work->context->unk31C = effFinishEffectCycle;
        }
        effInitAttachmentFromParameters(work);
        if (value[0x11].u == 1) {
            task->work->startPending = 1;
            task->state = 2;
        } else {
            task->state = 1;
        }
        /* fallthrough */
    case 1:
        if (work->stopPending == 1) {
            light = (EffectLight *)work->unk25C;
            if (light != 0) {
                switch (light->type) {
                case 0:
                    lbl_8030CEA0.control.active[1] = 0;
                    if (light->restore) {
                        lightSetAmbientParams(1, lbl_8030CEA0.tracks.key[8].color.x, lbl_8030CEA0.tracks.key[8].color.y, lbl_8030CEA0.tracks.key[8].color.z);
                    }
                    break;
                case 1:
                    lbl_8030CEA0.control.active[2] = 0;
                    if (light->restore) {
                        lightSetDirectionalParams(1, lbl_8030CEA0.tracks.key[16].position.x, lbl_8030CEA0.tracks.key[16].position.y, lbl_8030CEA0.tracks.key[16].position.z, lbl_8030CEA0.tracks.key[16].color.x, lbl_8030CEA0.tracks.key[16].color.y, lbl_8030CEA0.tracks.key[16].color.z);
                    }
                    break;
                case 5:
                    lbl_8030CEA0.control.active[0] = 0;
                    if (light->restore) {
                        lightSetPrimaryParams(1, lbl_8030CEA0.tracks.key[0].position.x, lbl_8030CEA0.tracks.key[0].position.y, lbl_8030CEA0.tracks.key[0].position.z, lbl_8030CEA0.tracks.key[1].a, lbl_8030CEA0.tracks.key[1].b, lbl_8030CEA0.tracks.key[0].color.x, lbl_8030CEA0.tracks.key[0].color.y, lbl_8030CEA0.tracks.key[0].color.z);
                    }
                    break;
                default: {
                    EffectLightDefault *defaults = &lbl_8030E830.point[light->type - 2];
                    lbl_8030CEA0.control.active[light->type + 2] = 0;
                    lightSetPointParams(light->type - 1, 0, defaults->position.x, defaults->position.y, defaults->position.z,
                        defaults->a, defaults->b, defaults->color.x, defaults->color.y, defaults->color.z);
                    break;
                }
                }
            }
            work->stopPending = 0;
        }
        if (scptTskUpdateActor(work) == 0 || scptTskConsumeActorTaskRequest(work) != 1) {
            break;
        }
        task->work->startPending = 1;
        task->state = 2;
        /* fallthrough */
    case 2:
        effUpdateAttachmentFromParameters(work, work->context);
        if (scptTskUpdateActor(work) != 0 && scptTskConsumeActorTaskRequest(work) == 2) {
            task->work->stopPending = 1;
            task->state = 1;
            break;
        }
        updateWorkWorldTransform(work);
        if (work->startPending == 1) {
            effResetLightAnimation(work);
            light = (EffectLight *)work->unk25C;
            switch (light->type) {
            case 0: {
                u8 count = light->count;
                slot = 1;
                keys = &lbl_8030CEA0.tracks.key[slot * 8];
                lbl_8030CEA0.control.count[slot] = count;
                lbl_8030CEA0.control.frame[slot] = 0;
                keys[0].color.x = effColorByteToFloat(light->color[0].r);
                keys[0].color.y = effColorByteToFloat(light->color[0].g);
                keys[0].color.z = effColorByteToFloat(light->color[0].b);
                for (i = 0; i < (s32)count - 1; i++) {
                    keys[i + 1].color.x = effColorByteToFloat(light->color[i + 1].r);
                    keys[i + 1].color.y = effColorByteToFloat(light->color[i + 1].g);
                    keys[i + 1].color.z = effColorByteToFloat(light->color[i + 1].b);
                    keys[i + 1].duration = light->duration[i];
                }
                keys[count].duration = light->duration[0];
                lbl_8030CEA0.control.total[slot] = light->total;
                if (count == 2) {
                    lbl_8030CEA0.control.active[slot] = 0;
                    lightSetAmbientParams(1, keys[1].color.x, keys[1].color.y, keys[1].color.z);
                } else {
                    lbl_8030CEA0.control.active[slot] = 1;
                }
                work->remainingFrames = light->total - light->duration[0] + 1;
                break;
            }
            case 1: {
                u8 count = light->count;
                slot = 2;
                keys = &lbl_8030CEA0.tracks.key[slot * 8];
                lbl_8030CEA0.control.count[slot] = count;
                lbl_8030CEA0.control.frame[slot] = 0;
                keys[0].color.x = effColorByteToFloat(light->color[0].r);
                keys[0].color.y = effColorByteToFloat(light->color[0].g);
                keys[0].color.z = effColorByteToFloat(light->color[0].b);
                keys[0].position = light->position[0];
                for (i = 0; i < (s32)count - 1; i++) {
                    keys[i + 1].color.x = effColorByteToFloat(light->color[i + 1].r);
                    keys[i + 1].color.y = effColorByteToFloat(light->color[i + 1].g);
                    keys[i + 1].color.z = effColorByteToFloat(light->color[i + 1].b);
                    keys[i + 1].position = light->position[i + 1];
                    keys[i + 1].duration = light->duration[i];
                }
                keys[count].duration = light->duration[0];
                lbl_8030CEA0.control.total[slot] = light->total;
                if (count == 2) {
                    lbl_8030CEA0.control.active[slot] = 0;
                    lightSetDirectionalParams(1, keys[1].position.x, keys[1].position.y, keys[1].position.z, keys[1].color.x, keys[1].color.y, keys[1].color.z);
                } else {
                    lbl_8030CEA0.control.active[slot] = 1;
                }
                work->remainingFrames = light->total - light->duration[0] + 1;
                break;
            }
            case 5: {
                u8 count = light->count;
                intensity = value[0x17].f;
                if (intensity == lbl_80348F80) {
                    intensity = lbl_80348F70;
                }
                slot = 0;
                keys = &lbl_8030CEA0.tracks.key[slot * 8];
                lbl_8030CEA0.control.count[slot] = count;
                lbl_8030CEA0.control.frame[slot] = 0;
                keys[1].a = light->a[0];
                keys[1].b = light->b[0];
                keys[0].position = light->position[0];
                keys[0].color.x = intensity * effColorByteToFloat(light->color[0].r);
                keys[0].color.y = intensity * effColorByteToFloat(light->color[0].g);
                keys[0].color.z = intensity * effColorByteToFloat(light->color[0].b);
                for (i = 0; i < (s32)count - 1; i++) {
                    keys[i + 2].a = light->a[i + 1];
                    keys[i + 2].b = light->b[i + 1];
                    keys[i + 1].position = light->position[i + 1];
                    keys[i + 1].color.x = intensity * effColorByteToFloat(light->color[i + 1].r);
                    keys[i + 1].color.y = intensity * effColorByteToFloat(light->color[i + 1].g);
                    keys[i + 1].color.z = intensity * effColorByteToFloat(light->color[i + 1].b);
                    keys[i + 1].duration = light->duration[i];
                }
                keys[count].duration = light->duration[0];
                lbl_8030CEA0.control.total[slot] = light->total;
                if (count == 2) {
                    lbl_8030CEA0.control.active[slot] = 0;
                    lightSetPrimaryParams(1, keys[1].position.x, keys[1].position.y, keys[1].position.z, keys[2].a, keys[2].b, keys[1].color.x, keys[1].color.y, keys[1].color.z);
                } else {
                    lbl_8030CEA0.control.active[slot] = 1;
                }
                work->remainingFrames = light->total - light->duration[0];
                break;
            }
            default: {
                u8 count = light->count;
                intensity = value[0x17].f;
                if (intensity == lbl_80348F80) {
                    intensity = lbl_80348F70;
                }
                slot = light->type + 2;
                keys = &lbl_8030CEA0.tracks.key[slot * 8];
                lbl_8030CEA0.control.count[slot] = count;
                lbl_8030CEA0.control.frame[slot] = 0;
                keys[1].a = light->a[0];
                keys[1].b = light->b[0];
                keys[0].position = light->position[0];
                keys[0].color.x = intensity * effColorByteToFloat(light->color[0].r);
                keys[0].color.y = intensity * effColorByteToFloat(light->color[0].g);
                keys[0].color.z = intensity * effColorByteToFloat(light->color[0].b);
                for (i = 0; i < (s32)count - 1; i++) {
                    keys[i + 2].a = light->a[i + 1];
                    keys[i + 2].b = light->b[i + 1];
                    keys[i + 1].position = light->position[i + 1];
                    keys[i + 1].color.x = intensity * effColorByteToFloat(light->color[i + 1].r);
                    keys[i + 1].color.y = intensity * effColorByteToFloat(light->color[i + 1].g);
                    keys[i + 1].color.z = intensity * effColorByteToFloat(light->color[i + 1].b);
                    keys[i + 1].duration = light->duration[i];
                }
                lbl_8030CEA0.control.frame[slot] = light->duration[0];
                keys[count].duration = light->duration[0];
                lbl_8030CEA0.control.total[slot] = light->total;
                if (count == 2) {
                    lbl_8030CEA0.control.active[slot] = 0;
                    lightSetPointParams(light->type - 1, 1, keys[1].position.x, keys[1].position.y, keys[1].position.z, keys[2].a, keys[2].b, keys[1].color.x, keys[1].color.y, keys[1].color.z);
                } else {
                    lbl_8030CEA0.control.active[slot] = 1;
                }
                work->remainingFrames = light->total - light->duration[0];
                break;
            }
            }
            work->startPending = 0;
        }
        light = (EffectLight *)work->unk25C;
        switch (light->type) {
        case 0:
            slot = 1;
            break;
        case 1:
            slot = 2;
            break;
        case 5:
            slot = 0;
            break;
        default:
            slot = light->type + 2;
            break;
        }
        lbl_8030CEA0.transform.enabled[slot] = value[0x15].u == 1;
        if (value[0x15].u == 1) {
            lbl_8030CEA0.transform.mode[slot] = value[0x16].u;
        }
        if (actorIsAttachmentActive(work) == 1) {
            lbl_8030CEA0.transform.transformed[slot] = 1;
            lbl_8030CEA0.transform.position[slot] = work->worldPosition;
        } else {
            lbl_8030CEA0.transform.transformed[slot] = 0;
        }
        if (value[0x18].u == 1 && work->motion != 0) {
            origin.x = lbl_802B1168[0xC].f;
            origin.y = lbl_802B1168[0xD].f;
            origin.z = lbl_802B1168[0xE].f;
            if (motionSampleTranslationRotationAtFrame(work->motion, &position, &angles, work->motionFrame) & 1) {
                if (actorIsAttachmentActive(work) == 1) {
                    njUnitMatrix(&matrix);
                    njTranslate(&matrix, work->worldPosition.x, work->worldPosition.y, work->worldPosition.z);
                    njRotateXYZ(&matrix, work->worldAngles.x, work->worldAngles.y, work->worldAngles.z);
                    njTranslate(&matrix, position.x, position.y, position.z);
                    njCalcPoint(&matrix, &origin, &position);
                }
                lbl_8030CEA0.transform.transformed[slot] = 1;
                lbl_8030CEA0.transform.position[slot] = position;
            }
            work->motionFrame += work->motionSpeed;
            if (lbl_80348F80 > work->motionSpeed) {
                if (lbl_80348F80 > work->motionFrame) {
                    work->motionFrame = (f32)work->motion->frameCount - lbl_80348F70;
                }
            } else if (work->motionFrame > (f32)work->motion->frameCount - lbl_80348F70) {
                work->motionFrame = lbl_80348F80;
            }
        } else {
            origin.x = lbl_802B1168[0xF].f;
            origin.y = lbl_802B1168[0x10].f;
            origin.z = lbl_802B1168[0x11].f;
            if (actorIsAttachmentActive(work) == 1) {
                njUnitMatrix(&matrix);
                effLightTrackSample(light->type - 1, &position, 0);
                njTranslate(&matrix, work->worldPosition.x, work->worldPosition.y, work->worldPosition.z);
                njRotateXYZ(&matrix, work->worldAngles.x, work->worldAngles.y, work->worldAngles.z);
                njTranslate(&matrix, position.x, position.y, position.z);
                njCalcPoint(&matrix, &origin, &position);
                lbl_8030CEA0.transform.transformed[slot] = 1;
                lbl_8030CEA0.transform.position[slot] = position;
            }
        }
        if (light->type != 0 && light->type != 1 && light->type != 5) {
            position.x = lbl_802B1168[0x12].f;
            position.y = lbl_802B1168[0x13].f;
            position.z = lbl_802B1168[0x14].f;
            effLightTrackSample(light->type - 1, &position, attenuation);
            if (lbl_8030CEA0.transform.transformed[slot] == 1 && light->type > 1) {
                position = lbl_8030CEA0.transform.position[slot];
            }
            work->position = position;
        }
        if (work->remainingFrames == 0) {
            if (value[0x14].u == 1) {
                work->remainingFrames = light->total - light->duration[0];
            } else {
                switch (light->type) {
                case 0:
                    lbl_8030CEA0.control.active[1] = 0;
                    break;
                case 1:
                    lbl_8030CEA0.control.active[2] = 0;
                    break;
                case 5:
                    lbl_8030CEA0.control.active[0] = 0;
                    break;
                default: {
                    EffectLightDefault *defaults = &lbl_8030E830.point[light->type - 2];
                    lbl_8030CEA0.control.active[light->type + 2] = 0;
                    lightSetPointParams(light->type - 1, 0, defaults->position.x, defaults->position.y, defaults->position.z,
                        defaults->a, defaults->b, defaults->color.x, defaults->color.y, defaults->color.z);
                    break;
                }
                }
                task->work->stopPending = 1;
                task->state = 1;
            }
        }
        work->remainingFrames--;
        break;
    case 3:
    case 0xFF:
        light = (EffectLight *)work->unk25C;
        if (light != 0) {
            switch (light->type) {
            case 0:
                lbl_8030CEA0.control.active[1] = 0;
                break;
            case 1:
                lbl_8030CEA0.control.active[2] = 0;
                break;
            case 5:
                lbl_8030CEA0.control.active[0] = 0;
                lightSetPrimaryParams(1, lbl_8030CEA0.tracks.key[0].position.x, lbl_8030CEA0.tracks.key[0].position.y, lbl_8030CEA0.tracks.key[0].position.z, lbl_8030CEA0.tracks.key[1].a, lbl_8030CEA0.tracks.key[1].b, lbl_8030CEA0.tracks.key[0].color.x, lbl_8030CEA0.tracks.key[0].color.y, lbl_8030CEA0.tracks.key[0].color.z);
                break;
            default: {
                EffectLightDefault *defaults = &lbl_8030E830.point[light->type - 2];
                lbl_8030CEA0.control.active[light->type + 2] = 0;
                lightSetPointParams(light->type - 1, 0, defaults->position.x, defaults->position.y, defaults->position.z,
                    defaults->a, defaults->b, defaults->color.x, defaults->color.y, defaults->color.z);
                break;
            }
            }
        }
        if (work->unk25C != 0) {
            memFreeField(work->unk25C);
            work->unk25C = 0;
        }
        work->taskPool = 0;
        work->unk260 = 0;
        work->unk25C = 0;
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 4:
        if (work->resource->parameters->count >= 0x1B) {
            task->state = 0;
        }
        break;
    }
}
