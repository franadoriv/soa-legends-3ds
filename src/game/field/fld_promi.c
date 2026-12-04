#include "game/field/fld_promi.h"

extern s32 rand(void);
extern void vecAnglesFromDirection(fldPromiAngles3 *angles, fldPromiVector3 *vector);
extern void vecRotatedUpOffset(fldPromiVector3 *vector, fldPromiAngles3 *angles, s32 rollAngle, f32 distance);
extern void actorSetModelByIndex(fldPromiWork *work, s32 index);
extern s32 fldActorLoadTextures(fldPromiWork *work);
extern u32 lbl_803474EC;
extern fldPromiTextureBinding *texAnimCacheAcquireBinding(void *context, void *model, void *modelTextures, void *frameTextures, s16 *tileSize);
extern fldPromiFrameSequence *animAllocFrameSequence(void);
extern void actorDrawAndStepSequence(fldPromiWork *work);
extern void actorDrawStaticModel(fldPromiWork *work);
extern void fldActorReleaseTaskResources(UnkTask *task);
extern void modelClearTextureClamp(void *model);
extern void modelOffsetUv(void *model, s16 uOffset, s32 vOffset, s32 mode);
extern f32 fn_80291A5C(f32 value);
extern UnkTask *mapCreateTaskFromRecord(UnkTask *parent, UnkTaskCallback callback, u16 recordIndex, fldPromiRecord *record);
extern void sndCreateOwnerEmitterTask(s32 group, s32 bank, s32 sequence, s32 volume, UnkTask *task, f32 x, f32 y, f32 z, f32 radius);
extern void *fldActorGetRecordMotion(fldPromiWork *work, s32 index);
extern void actorDrawMotion(fldPromiWork *work);
extern s32 fldEnvUpdateActorVisibility(fldPromiWork *work);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);

#define RANDOM_UNIT (0.000030517578125f * rand())

static inline void initialize_velocity(fldPromiWork *work)
{
    fldPromiParameters *parameters = work->record->parameters;
    f32 duration;
    work->targetPosition.x = 0.01f * parameters->targetXHundredths;
    work->targetPosition.y = 0.01f * parameters->targetYHundredths;
    work->targetPosition.z = 0.01f * parameters->targetZHundredths;
    duration = 0.01f * parameters->launchHeightHundredths;
    duration = 0.4f * duration;
    work->velocity.y = fn_80291A5C(duration);
    duration = 10.0f * work->velocity.y;
    work->velocity.x = (work->targetPosition.x - work->position.x) / duration;
    work->velocity.z = (work->targetPosition.z - work->position.z) / duration;
}


#pragma dont_inline on
/* NON_MATCHING: fldPromiInitParticle - Instructions match after binding original float symbols; six compiler-generated signed-conversion bias loads retain a different .sdata2 offset. */
void fldPromiInitParticle(fldPromiWork *work)
{
    fldPromiAngles3 angles;
    s16 tileSize[2];
    f32 speed = fldPromiParticleSpeedRange * (fldPromiRandomUnitScale * rand()) + fldPromiParticleMinSpeed;
    f32 factor;
    work->particleSpeed = speed;
    vecAnglesFromDirection(&angles, &work->emitterDirection);
    vecRotatedUpOffset(&work->velocity, &angles, work->particleLaunchAngle, speed);
    factor = fldPromiParticleSpawnOffset / speed;
    work->position.x += work->velocity.x * factor;
    work->position.y += work->velocity.y * factor;
    work->position.z += work->velocity.z * factor;
    work->scale.x = fldPromiRandomUnitScale * rand();
    work->scale.y = fldPromiRandomUnitScale * rand();
    work->scale.z = fldPromiRandomUnitScale * rand();
    work->scaleStep.x = (fldPromiParticleTargetScale - work->scale.x) / fldPromiParticleScaleTicks;
    work->scaleStep.y = (fldPromiParticleTargetScale - work->scale.y) / fldPromiParticleScaleTicks;
    work->scaleStep.z = (fldPromiParticleTargetScale - work->scale.z) / fldPromiParticleScaleTicks;
    work->rotation.z = (s32)(fldPromiFullTurn * (fldPromiRandomUnitScale * rand()));
    if (fldPromiZero < work->velocity.y) {
        actorSetModelByIndex(work, 8);
        if (fldActorLoadTextures(work) != 0) {
            tileSize[0] = tileSize[1] = 32;
            work->textureBinding = texAnimCacheAcquireBinding(&lbl_803474EC, work->model, work->textureList, work->textureList, tileSize);
            work->frameSequence = animAllocFrameSequence();
        }
        work->ticksRemaining = 10;
        work->billboardMode = 1;
        work->gravity = fldPromiZero;
        work->rollStep = 0;
        work->scale.y = work->scale.z = work->scale.x;
    } else {
        actorSetModelByIndex(work, work->particleVariantIndex % 3 + 9);
        fldActorLoadTextures(work);
        work->gravity = fldPromiGravity;
        work->rollStep = (s32)(fldPromiParticleSpinRange * (fldPromiRandomUnitScale * rand()));
        if (32768 < work->rotation.z) work->rollStep = -work->rollStep;
    }
    work->billboardMode = 5;
    work->ticksRemaining = 30;
}

/* NON_MATCHING: fldPromiParticleTask - Instructions and signed timer conversion match; the compiler-generated conversion bias remains at a different .sdata2 offset after binding the original -1.0f symbol. */
void fldPromiParticleTask(UnkTask *task)
{
    fldPromiWork *work = task->unk24;
    if (task->unk8->unk18 & 0x40) task->unk19[0] = 255;
    switch (task->unk19[0]) {
    case 0: case 254:
        fldPromiInitParticle(work);
        task->unk19[0] = 1;
        break;
    case 1:
        if (work->frameSequence != 0) {
            actorDrawAndStepSequence(work);
            work->frameSequence->currentFrame++;
            if (work->frameSequence->currentFrame >= work->textureBinding->frameCount) work->frameSequence->currentFrame = 0;
        } else {
            actorDrawStaticModel(work);
        }
        if (work->ticksRemaining > 0) {
            work->position.x += work->velocity.x;
            work->position.y += work->velocity.y;
            work->position.z += work->velocity.z;
            work->velocity.y += work->gravity;
            work->fadeOffset += (fldPromiParticleFadeTarget - work->fadeOffset) / work->ticksRemaining;
            work->scale.x += work->scaleStep.x;
            work->scale.y += work->scaleStep.y;
            work->scale.z += work->scaleStep.z;
            work->rotation.z += work->rollStep;
            work->ticksRemaining--;
        } else {
            task->unk19[0] = 3;
        }
        break;
    default:
        fldActorReleaseTaskResources(task);
        break;
    }
}
#pragma dont_inline reset

/* NON_MATCHING: fldPromiAnimatedAttachmentTask - Instructions and signed frame/random conversions match; the compiler-generated conversion bias remains at a different .sdata2 offset after binding the original random-scale symbol. */
void fldPromiAnimatedAttachmentTask(UnkTask *task)
{
    s16 tileSize[2];
    fldPromiWork *work = task->unk24;
    fldPromiWork *parent;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
        if (parent->hidden != 0) task->unk19[0] = 255;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0: case 254:
        actorSetModelByIndex(work, work->attachmentIndex + 4);
        if (fldActorLoadTextures(work) != 0) {
            tileSize[0] = tileSize[1] = 32;
            work->textureBinding = texAnimCacheAcquireBinding(&lbl_803474EC, work->model, work->textureList, work->textureList, tileSize);
            work->frameSequence = animAllocFrameSequence();
            if (work->textureBinding != 0 && work->frameSequence != 0) {
                work->frameSequence->currentFrame = (s32)((work->textureBinding->frameCount - 1) * (fldPromiRandomUnitScale * rand()));
            }
        }
        work->billboardMode = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        work->position.x = parent->position.x;
        work->position.y = parent->position.y;
        work->position.z = parent->position.z;
        work->rotation.x = parent->rotation.x;
        work->rotation.y = parent->rotation.y;
        work->rotation.z = parent->rotation.z;
        actorDrawAndStepSequence(work);
        if (work->textureBinding != 0 && work->frameSequence != 0) {
            work->frameSequence->currentFrame++;
            if (work->frameSequence->currentFrame >= work->textureBinding->frameCount) work->frameSequence->currentFrame = 0;
        }
        break;
    default:
        fldActorReleaseTaskResources(task);
        break;
    }
}

void fldPromiScrollingAttachmentTask(UnkTask *task)
{
    fldPromiWork *work = task->unk24;
    fldPromiWork *parent;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
        if (parent->hidden != 0) task->unk19[0] = 255;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0: case 254:
        actorSetModelByIndex(work, 7);
        fldActorLoadTextures(work);
        work->billboardMode = 0;
        modelClearTextureClamp(work->model);
        task->unk19[0] = 1;
        break;
    case 1:
        work->position.x = parent->position.x;
        work->position.y = parent->position.y;
        work->position.z = parent->position.z;
        work->rotation.x = parent->rotation.x;
        work->rotation.y = parent->rotation.y;
        actorDrawStaticModel(work);
        modelOffsetUv(work->model, 0, -8, 1);
        break;
    default:
        fldActorReleaseTaskResources(task);
        break;
    }
}


/* NON_MATCHING: fldPromiProjectileTask - Instructions match after binding original float symbols; three compiler-generated signed-conversion bias loads retain a different .sdata2 offset. */
void fldPromiProjectileTask(UnkTask *task)
{
    s32 layerIndex, particlesToSpawn;
    fldPromiWork *work = task->unk24;
    fldPromiWork *parent;
    UnkTask *child;
    s32 rollAngle;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0: case 254:
        actorSetModelByIndex(work, 3);
        fldActorLoadTextures(work);
        {
            fldPromiParameters *parameters = work->record->parameters;
            f32 duration;
            work->targetPosition.x = fldPromiParameterScale * parameters->targetXHundredths;
            work->targetPosition.y = fldPromiParameterScale * parameters->targetYHundredths;
            work->targetPosition.z = fldPromiParameterScale * parameters->targetZHundredths;
            duration = fldPromiParameterScale * parameters->launchHeightHundredths;
            duration = fldPromiLaunchHeightFactor * duration;
            work->velocity.y = fn_80291A5C(duration);
            duration = fldPromiFlightTimeFactor * work->velocity.y;
            work->velocity.x = (work->targetPosition.x - work->position.x) / duration;
            work->velocity.z = (work->targetPosition.z - work->position.z) / duration;
        }
        work->gravity = fldPromiGravity;
        work->billboardMode = 0;
        mapCreateTaskFromRecord(task, fldPromiScrollingAttachmentTask, work->recordIndex, work->record);
        for (layerIndex = 0; layerIndex < 3; layerIndex++) {
            child = mapCreateTaskFromRecord(task, fldPromiAnimatedAttachmentTask, work->recordIndex, work->record);
            if (child != 0 && child->unk24 != 0) ((fldPromiWork *)child->unk24)->attachmentIndex = layerIndex;
        }
        task->unk19[0] = 1;
        work->ticksRemaining = 2;
        break;
    case 1:
        if (parent->hidden == 0) {
            rollAngle = work->rotation.z;
            vecAnglesFromDirection(&work->rotation, &work->velocity);
            work->rotation.z = rollAngle + 0x1000;
            actorDrawStaticModel(work);
            if (work->position.y < work->targetPosition.y) {
                task->unk19[0] = 2;
                for (layerIndex = 0; layerIndex < 3; layerIndex++) {
                    child = mapCreateTaskFromRecord(task, fldPromiBurstTask, work->recordIndex, work->record);
                    if (child != 0 && child->unk24 != 0) {
                        ((fldPromiWork *)child->unk24)->position.x = work->position.x;
                        ((fldPromiWork *)child->unk24)->position.y = work->position.y;
                        ((fldPromiWork *)child->unk24)->position.z = work->position.z;
                        ((fldPromiWork *)child->unk24)->burstLayerIndex = layerIndex;
                        work->activeBurstCount++;
                        if (layerIndex == 0) {
                            sndCreateOwnerEmitterTask(1, 5, 8, 0, child, fldPromiZero,
                                        fldPromiZero, fldPromiZero, fldPromiSoundRadius);
                        }
                    }
                }
            } else {
                work->ticksRemaining--;
                if (work->ticksRemaining == 0) {
                    particlesToSpawn = (s32)(fldPromiParticleBatchRange * (fldPromiRandomUnitScale * rand()));
                    particlesToSpawn++;
                    do {
                        child = mapCreateTaskFromRecord(task, fldPromiParticleTask, work->recordIndex, work->record);
                        if (child != 0 && child->unk24 != 0) {
                            ((fldPromiWork *)child->unk24)->particleVariantIndex = work->particleVariantIndex;
                            ((fldPromiWork *)child->unk24)->particleLaunchAngle = (s32)(fldPromiFullTurn * (fldPromiRandomUnitScale * rand()));
                            ((fldPromiWork *)child->unk24)->position.x = work->position.x;
                            ((fldPromiWork *)child->unk24)->position.y = work->position.y;
                            ((fldPromiWork *)child->unk24)->position.z = work->position.z;
                            ((fldPromiWork *)child->unk24)->emitterDirection.x = work->velocity.x;
                            ((fldPromiWork *)child->unk24)->emitterDirection.y = work->velocity.y;
                            ((fldPromiWork *)child->unk24)->emitterDirection.z = work->velocity.z;
                            work->particleVariantIndex = (work->particleVariantIndex + 1) % 3;
                        }
                    } while (--particlesToSpawn > 0);
                    work->ticksRemaining = 2;
                }
            }
        } else {
            task->unk19[0] = 4;
        }
        work->position.x += work->velocity.x;
        work->position.y += work->velocity.y;
        work->position.z += work->velocity.z;
        work->velocity.y += work->gravity;
        break;
    case 2:
        if (work->unk204 <= 0 && work->activeBurstCount <= 0) {
            task->unk19[0] = 4;
            work->hidden = 1;
        }
        break;
    default:
        if (parent != 0) parent->activeProjectileCount--;
        fldActorReleaseTaskResources(task);
        break;
    }
}

/* NON_MATCHING: fldPromiBurstTask - Instructions and signed parameter conversion match; the compiler-generated conversion bias remains at a different .sdata2 offset after binding the original 0.01f symbol. */
void fldPromiBurstTask(UnkTask *task)
{
    fldPromiWork *work = task->unk24;
    fldPromiWork *parent;
    s32 index;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0: case 254:
        index = work->burstLayerIndex % 3;
        actorSetModelByIndex(work, index);
        work->motion = fldActorGetRecordMotion(work, index);
        work->secondaryMotion = fldActorGetRecordMotion(work, index + 3);
        work->motionSpeed = fldPromiParameterScale * work->record->parameters->burstMotionSpeedPercent;
        fldActorLoadTextures(work);
        task->unk19[0] = 1;
        break;
    case 1:
        if (parent->hidden == 0) {
            actorDrawMotion(work);
            if (work->motionWrapped != 0) task->unk19[0] = 3;
        } else {
            task->unk19[0] = 3;
        }
        break;
    default:
        if (parent != 0) parent->activeBurstCount--;
        fldActorReleaseTaskResources(task);
        break;
    }
}

void promi(UnkTask *task)
{
    s32 hasRequiredResources;
    fldPromiWork *work = task->unk24;
    fldPromiRecord *record;
    UnkTask *child;
    s32 launchTimer, layerIndex, nextState;
    switch (task->unk19[0]) {
    case 0: case 254:
        record = work->record;
        hasRequiredResources = 0;
        if (record != 0 && record->parameters->count >= 14 &&
            record->models->count >= 12 && record->motions->count >= 6) hasRequiredResources = 1;
        nextState = 1;
        if (!hasRequiredResources) nextState = 3;
        task->unk19[0] = nextState;
        break;
    case 1:
        work->ticksRemaining = work->record->parameters->launchIntervalTicks;
        task->unk19[0] = 2;
        /* fall through */
    case 2:
        if (fldEnvUpdateActorVisibility(work) != 0) {
            launchTimer = work->ticksRemaining;
            if (launchTimer > 0) launchTimer--;
            work->ticksRemaining = launchTimer;
            if (launchTimer <= 0) {
                if (work->activeBurstCount == 0 && work->activeProjectileCount == 0 && work->particleVariantIndex == 0) {
                    task->unk19[0] = 1;
                    for (layerIndex = 0; layerIndex < 3; layerIndex++) {
                        child = mapCreateTaskFromRecord(task, fldPromiBurstTask, work->recordIndex, work->record);
                        if (child != 0 && child->unk24 != 0) {
                            ((fldPromiWork *)child->unk24)->position.x = work->position.x;
                            ((fldPromiWork *)child->unk24)->position.y = work->position.y;
                            ((fldPromiWork *)child->unk24)->position.z = work->position.z;
                            ((fldPromiWork *)child->unk24)->burstLayerIndex = layerIndex;
                            work->activeBurstCount++;
                            if (layerIndex == 0) {
                                sndCreateOwnerEmitterTask(1, 5, 7, 0, child, fldPromiZero,
                                            fldPromiZero, fldPromiZero, fldPromiSoundRadius);
                            }
                        }
                    }
                    child = mapCreateTaskFromRecord(task, fldPromiProjectileTask, work->recordIndex, work->record);
                    if (child != 0 && child->unk24 != 0) work->activeProjectileCount++;
                } else {
                    work->ticksRemaining = 1;
                }
            }
        }
        break;
    case 4: case 255:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
