#include "game/field/fld_drop.h"
#include "game/memory.h"

extern void calcForwardOffsetFromAngles(fldDropVector *out, fldDropAngles *angles, f32 value);
extern s32 angleDiffWrapped16(s32 a, s32 b);
extern s32 collisionSnapPointToSurface(fldDropVector *point, void *area);
extern s32 fldEnvUpdateActorVisibility(fldDropWork *work);
extern void actorDrawStaticModel(fldDropWork *work);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void fn_802968BC(void *context);
extern void fn_8029681C(fldDropVector *points, s16 count, f32 value);
extern void fn_802968B8(void);
extern void njPopMatrixEx(void);
extern s32 rand(void);
extern void vecAnglesFromDirection(fldDropAngles *out, fldDropVector *vector);
extern void vecRotatedUpOffset(fldDropVector *out, fldDropAngles *angles, s32 angle, f32 distance);
extern f32 fn_80291A5C(f32 value);
extern void *collisionContactCreate(u16 a, u16 b, s32 mode);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern f32 njCos(s32 angle);
extern f32 njSin(s32 angle);
extern UnkTask *fldCreateObjectTask(UnkTask *parent, UnkTaskCallback callback);
extern void memCopy(void *dst, void *src, u32 size);
extern void fldActorLoadTextures(fldDropWork *work);
extern void fldDispatchParameterBlocks(UnkTask *task, fldDropParameterHandler *commands, s32 count);
extern s32 scptTskConsumeActorTaskRequest(fldDropWork *work);
extern void fldActorReleaseTaskResources(UnkTask *task);

#define RANDOM_UNIT (0.000030517578125f * rand())

fldDropParameterHandler fldDropParameterHandlers[] = {
    {2, 8, fldDropSetEmitterParameters}, {3, 3, fldDropSetLinearParameters}, {4, 8, fldDropSetPointCloudParameters},
    {5, 5, fldDropSetAcceleratedParameters}, {6, -1, fldDropSetSpawnSequence}
};

#pragma dont_inline on
void fldDropStepAcceleratedChild(fldDropWork *work)
{
    fldDropVector vector;
    s32 alignmentDelta, threeQuarterTurnDelta, threeQuarterTurnDistance, quarterTurnDistance;
    work->position.x += work->driftAndAcceleration.x * work->driftBlendOrPointSize + work->velocity.x;
    work->position.y += work->velocity.y;
    work->position.z += work->driftAndAcceleration.z * work->driftBlendOrPointSize + work->velocity.z;
    work->angles.x += work->angularVelocity.x;
    work->angles.y += work->angularVelocity.y;
    calcForwardOffsetFromAngles(&vector, &work->angles, work->velocity.y);
    if (0.0f > vector.y) {
        vector.x = -vector.x;
        vector.y = -vector.y;
        vector.z = -vector.z;
    }
    if (0.0001f < vector.y) {
        work->velocity.x = vector.x;
        work->velocity.y += vector.y;
        work->velocity.z = vector.z;
    }
    work->velocity.y += work->driftAndAcceleration.y;
    alignmentDelta = angleDiffWrapped16(0x4000, work->angles.x);
    threeQuarterTurnDelta = angleDiffWrapped16(0xC000, work->angles.x);
    quarterTurnDistance = alignmentDelta;
    if (quarterTurnDistance < 0) {
        quarterTurnDistance = -quarterTurnDistance;
    }
    threeQuarterTurnDistance = threeQuarterTurnDelta;
    if (threeQuarterTurnDistance < 0) {
        threeQuarterTurnDistance = -threeQuarterTurnDistance;
    }
    if (quarterTurnDistance > threeQuarterTurnDistance) {
        alignmentDelta = threeQuarterTurnDelta;
    }
    if (alignmentDelta != 0) {
        work->pitchAcceleration = alignmentDelta / 32;
    }
    work->angularVelocity.x += work->pitchAcceleration;
    if (1.0f > work->driftBlendOrPointSize) {
        work->driftBlendOrPointSize += 0.016666668f;
    }
    if (work->surfaceContact != 0) {
        vector.x = work->position.x;
        vector.y = work->position.y;
        vector.z = work->position.z;
        if (collisionSnapPointToSurface(&vector, work->surfaceContact) == 0) {
            work->position.x = vector.x = work->previousPosition.x;
            work->position.z = vector.z = work->previousPosition.z;
            if (collisionSnapPointToSurface(&vector, work->surfaceContact) == 0) {
                work->position.y = work->previousPosition.y;
                work->angles.x += alignmentDelta;
                work->pitchAcceleration = 0;
                work->angularVelocity.x = 0;
                work->angularVelocity.y = 0;
                work->velocity.x = work->velocity.y = work->velocity.z = 0.0f;
                work->driftAndAcceleration.x = work->driftAndAcceleration.y = work->driftAndAcceleration.z = 0.0f;
                memFree(work->surfaceContact);
                work->surfaceContact = 0;
            }
        }
    }
    fldEnvUpdateActorVisibility(work);
    actorDrawStaticModel(work);
}

void fldDropStepLinearChild(fldDropWork *work)
{
    fldDropVector vector;
    work->position.x += work->velocity.x;
    work->position.y += work->velocity.y;
    work->position.z += work->velocity.z;
    work->angles.x += work->angularVelocity.x;
    work->angles.y += work->angularVelocity.y;
    if (work->surfaceContact != 0) {
        vector.x = work->position.x;
        vector.y = work->position.y;
        vector.z = work->position.z;
        if (collisionSnapPointToSurface(&vector, work->surfaceContact) == 0) {
            work->position.x = vector.x = work->previousPosition.x;
            work->position.z = vector.z = work->previousPosition.z;
            if (collisionSnapPointToSurface(&vector, work->surfaceContact) == 0) {
                work->position.y = work->previousPosition.y;
                work->angularVelocity.x = work->angularVelocity.y = 0;
                work->velocity.x = work->velocity.y = work->velocity.z = 0.0f;
                memFree(work->surfaceContact);
                work->surfaceContact = 0;
            }
        }
    }
    if (fldEnvUpdateActorVisibility(work) != 0) {
        if (work->particles != 0) {
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            fn_802968BC(work->pointColor);
            fn_8029681C(work->spawnData.points, work->sequenceIndexOrPointCount, work->driftBlendOrPointSize);
            fn_802968B8();
            njPopMatrixEx();
        }
        if (work->model != 0) {
            actorDrawStaticModel(work);
        }
    }
}

void fldDropUpdatePointRelease(fldDropWork *work)
{
    fldDropAngles angles;
    fldDropParticle *start;
    fldDropParticle *particle = work->particles;
    fldDropParticle *last;
    fldDropVector *point = work->spawnData.points;
    s32 count = work->sequenceIndexOrPointCount;
    s32 batch;
    f32 magnitude;
    if (count > 0) {
        f32 x = work->velocity.x;
        f32 y = work->velocity.y;
        f32 z = work->velocity.z;
        do {
            if (particle->remainingFrames != 0) {
                break;
            }
            point->x += x;
            point->y += y;
            point->z += z;
            particle++;
            point++;
        } while (--count > 0);
        start = particle;
        if (count > 0) {
            last = particle + (count - 1);
            do {
                point->x += particle->velocity.x;
                point->y += particle->velocity.y;
                point->z += particle->velocity.z;
                particle++;
                point++;
            } while (--count > 0);
            last->remainingFrames--;
            if (last->remainingFrames <= 0) {
                work->sequenceIndexOrPointCount--;
            }
        }
        work->timer--;
        if (work->timer <= 0) {
            batch = (s32)(work->childLimitOrReleaseBatchRange * RANDOM_UNIT);
            batch++;
            do {
                start--;
                if (work->particles <= start) {
                    start->remainingFrames = (s32)(work->childCountOrLifetimeRange * RANDOM_UNIT);
                    magnitude = work->releaseSpeedRange * RANDOM_UNIT;
                    vecAnglesFromDirection(&angles, &work->velocity);
                    vecRotatedUpOffset(&start->velocity, &angles, (s32)(65536.0f * RANDOM_UNIT), magnitude);
                }
            } while (--batch > 0);
            work->timer = (s32)(work->intervalRange * RANDOM_UNIT);
        }
    }
}
#pragma dont_inline reset

s32 fldDropSetSpawnSequence(UnkTask *task, fldDropWork *work, void *parameter, s16 length)
{
    fldDropSpawnSequence *sequence = parameter;
    s32 result = 0;
    s32 expectedWords = ((sequence->stepCount - 1) * 8 + 12) / 4;
    if (expectedWords == length) {
        work->spawnData.sequence = sequence;
        result = 1;
    } else {
        work->spawnData.sequence = 0;
    }
    return result;
}

s32 fldDropSetAcceleratedParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length)
{
    work->childKind = 2;
    work->childParameters = parameter;
    return 1;
}

s32 fldDropSetPointCloudParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length)
{
    work->childKind = 1;
    work->childParameters = parameter;
    return 1;
}

s32 fldDropSetLinearParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length)
{
    work->childKind = 0;
    work->childParameters = parameter;
    return 1;
}

s32 fldDropSetEmitterParameters(UnkTask *task, fldDropWork *work, void *parameter, s16 length)
{
    fldDropEmitterParameters *data = parameter;
    work->emitterParameters = data;
    work->missingEmitterParameters = 0;
    work->flags = data->flags;
    work->spawnDelayOrPointCapacity = data->spawnDelay;
    work->intervalRange = data->spawnDelayRange;
    work->baseChildCount = data->childCount;
    work->childCountRange = data->childCountRange;
    work->childLimitOrReleaseBatchRange = data->childLimit;
    return 1;
}

#pragma dont_inline on
/* NON_MATCHING: fldDropInitPointCloud - conversion scheduling and allocation/angle temporaries differ after count, loop and local-order probes. */
void fldDropInitPointCloud(fldDropWork *sourceWork)
{
    fldDropAngles angles;
    s32 ring, layers;
    fldDropWork *work = sourceWork;
    s16 count;
    s32 column;
    fldDropParticle *particles;
    fldDropVector *points;
    s32 yawStep, yaw, pitchStep, outer, row;
    f32 root, step, radius, x, y, z;
    root = fn_80291A5C(work->sequenceIndexOrPointCount);
    ring = (s32)root;
    layers = (s32)fn_80291A5C(root);
    count = work->spawnDelayOrPointCapacity = work->sequenceIndexOrPointCount = ring * (layers * layers);
    radius = work->cloudRadius / layers;
    step = radius;
    particles = fn_801E1C7C(count * sizeof(*particles) + count * sizeof(*points));
    if (particles != 0) {
        work->particles = particles;
        points = (fldDropVector *)(particles + count);
        work->spawnData.points = points;
        yawStep = 65536 / ring;
        pitchStep = 32768 / layers;
        x = work->position.x;
        y = work->position.y;
        z = work->position.z;
        angles.x = angles.y = angles.z = 0;
        yaw = 0;
        outer = layers;
        do {
            row = layers;
            do {
                column = ring;
                do {
                    vecRotatedUpOffset(points, &angles, yaw, radius);
                    points->x += x;
                    points->y += y;
                    points->z += z;
                    points++;
                    particles->remainingFrames = 0;
                    particles++;
                    yaw += yawStep;
                } while (--column > 0);
                angles.x += pitchStep;
            } while (--row > 0);
            radius += step;
            angles.z += pitchStep;
        } while (--outer > 0);
    } else {
        work->particles = 0;
        work->spawnData.points = 0;
    }
    work->timer = (s32)(work->intervalRange * RANDOM_UNIT);
}
#pragma dont_inline reset

static inline void choose_model(fldDropWork *work)
{
    fldDropModelTable *models = work->resourceRecord->models;
    if (models->count > 1) {
        s32 index;
        f32 random = RANDOM_UNIT;
        fldDropModelEntry *model;
        index = (s32)((0.2f + (f32)models->count) * random);
        if ((s32)models->count > index) {
            model = models->entries[index];
        } else {
            model = 0;
        }
        if (model != 0) {
            work->model = model->model;
        }
    }
}

/* NON_MATCHING: fldDropAcceleratedChildTask - model count conversion and index scratch registers differ after the bounded permuter and local/register probes. */
void fldDropAcceleratedChildTask(UnkTask *task)
{
    fldDropWork *work = task->unk24;
    fldDropAcceleratedParameters *parameter;
    fldDropWork *parent;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0:
        parameter = work->childParameters;
        work->driftAndAcceleration.y = work->velocity.y = parameter->verticalMotionRange * RANDOM_UNIT + parameter->baseVerticalMotion;
        work->driftAndAcceleration.x = parameter->driftX;
        work->driftAndAcceleration.z = parameter->driftZ;
        work->driftBlendOrPointSize = 0.0f;
        work->timer = parameter->lifetimeFrames;
        if (parent->flags & 1) {
            work->surfaceContact = collisionContactCreate(0xFFFF, parameter->collisionObjectId, 1);
        } else {
            work->surfaceContact = 0;
        }
        {
            fldDropModelTable *models = work->resourceRecord->models;
            if (models->count > 1) {
                s32 index;
                f32 random = RANDOM_UNIT;
                fldDropModelEntry *model;
                index = (s32)((0.2f + (f32)models->count) * random);
                if ((s32)models->count > index) {
                    model = models->entries[index];
                } else {
                    model = 0;
                }
                if (model != 0) {
                    work->model = model->model;
                }
            }
        }
        work->pitchAcceleration = 0;
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        task->unk19[0] = 1;
        break;
    case 1:
        fldDropStepAcceleratedChild(work);
        work->timer--;
        if (work->timer <= 0) {
            task->unk19[0] = 2;
        }
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        break;
    case 2:
        work->fadeOffset -= 0.033333335f;
        if (-1.0f > work->fadeOffset) {
            task->unk19[0] = 255;
        } else if (fldEnvUpdateActorVisibility(work) != 0) {
            actorDrawStaticModel(work);
        }
        break;
    case 254:
        break;
    default:
        if (parent != 0) {
            parent->childCountOrLifetimeRange--;
        }
        work->resourceRecord = 0;
        if (work->surfaceContact != 0) {
            memFree(work->surfaceContact);
            work->surfaceContact = 0;
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: fldDropPointCloudChildTask - model count conversion and index scratch registers differ after signedness and expression-order probes. */
void fldDropPointCloudChildTask(UnkTask *task)
{
    fldDropWork *work = task->unk24;
    fldDropWork *parent;
    fldDropPointCloudParameters *parameter;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0:
        parameter = work->childParameters;
        work->velocity.y = parameter->verticalSpeedRange * RANDOM_UNIT + parameter->baseVerticalSpeed;
        work->cloudRadius = parameter->radius;
        work->driftBlendOrPointSize = parameter->pointSize;
        work->releaseSpeedRange = parameter->releaseSpeedRange;
        work->pointColor = parameter->pointColor;
        work->sequenceIndexOrPointCount = parameter->pointCount;
        work->intervalRange = parameter->releaseDelayRange;
        work->childCountOrLifetimeRange = parameter->particleLifetimeRange;
        work->childLimitOrReleaseBatchRange = parameter->releaseBatchRange;
        fldDropInitPointCloud(work);
        choose_model(work);
        if (parent->flags & 1) {
            work->surfaceContact = collisionContactCreate(0xFFFF, 0xFFFF, 1);
        } else {
            work->surfaceContact = 0;
        }
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        task->unk19[0] = 1;
        break;
    case 1:
        fldDropUpdatePointRelease(work);
        fldDropStepLinearChild(work);
        if (work->particles->remainingFrames > 0) {
            task->unk19[0] = 2;
        }
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        break;
    case 2:
        fldDropUpdatePointRelease(work);
        if (-1.0f < work->fadeOffset) {
            work->fadeOffset -= 0.033333335f;
        }
        if (work->sequenceIndexOrPointCount <= 0) {
            task->unk19[0] = 255;
        } else {
            fldDropStepLinearChild(work);
        }
        break;
    case 254:
        break;
    default:
        if (work->particles != 0) {
            memFree(work->particles);
        }
        if (parent != 0) {
            parent->childCountOrLifetimeRange--;
        }
        work->resourceRecord = 0;
        if (work->surfaceContact != 0) {
            memFree(work->surfaceContact);
            work->surfaceContact = 0;
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

/* NON_MATCHING: fldDropLinearChildTask - model count/index scratch registers differ after the bounded permuter and inline, register and local-type probes. */
void fldDropLinearChildTask(UnkTask *task)
{
    fldDropWork *work = task->unk24;
    fldDropLinearParameters *parameter;
    fldDropWork *parent;
    if (!(task->unk8->unk18 & 0x40)) {
        parent = task->unk8->unk24;
    } else {
        task->unk19[0] = 255;
        parent = 0;
    }
    switch (task->unk19[0]) {
    case 0:
        parameter = work->childParameters;
        work->velocity.y = parameter->verticalSpeedRange * RANDOM_UNIT + parameter->baseVerticalSpeed;
        work->timer = parameter->lifetimeFrames;
        if (parent->flags & 1) {
            work->surfaceContact = collisionContactCreate(0xFFFF, parameter->collisionObjectId, 1);
        } else {
            work->surfaceContact = 0;
        }
        {
            fldDropModelTable *models = work->resourceRecord->models;
            if (models->count > 1) {
                s32 index;
                f32 random = RANDOM_UNIT;
                fldDropModelEntry *model;
                index = (s32)((0.2f + (f32)models->count) * random);
                if ((s32)models->count > index) {
                    model = models->entries[index];
                } else {
                    model = 0;
                }
                if (model != 0) {
                    work->model = model->model;
                }
            }
        }
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        task->unk19[0] = 1;
        break;
    case 1:
        fldDropStepLinearChild(work);
        work->timer--;
        if (work->timer <= 0) {
            task->unk19[0] = 2;
        }
        work->previousPosition.x = work->position.x;
        work->previousPosition.y = work->position.y;
        work->previousPosition.z = work->position.z;
        break;
    case 2:
        work->fadeOffset -= 0.033333335f;
        if (-1.0f > work->fadeOffset) {
            task->unk19[0] = 255;
        } else {
            fldDropStepLinearChild(work);
        }
        break;
    case 254:
        break;
    default:
        if (parent != 0) {
            parent->childCountOrLifetimeRange--;
        }
        work->resourceRecord = 0;
        if (work->surfaceContact != 0) {
            memFree(work->surfaceContact);
            work->surfaceContact = 0;
        }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void fldDropRandomizeChildTransform(fldDropWork *work, fldDropWork *child)
{
    fldDropEmitterParameters *parameter = work->emitterParameters;
    s32 angle = (s32)(65536.0f * RANDOM_UNIT);
    f32 magnitude = parameter->spawnRadius * RANDOM_UNIT;
    child->position.x = magnitude * njCos(angle) + child->position.x;
    child->position.z = magnitude * njSin(angle) + child->position.z;
    child->scale.x = child->scale.y = child->scale.z = parameter->scaleRange * RANDOM_UNIT + parameter->baseScale;
    if (0.4f < RANDOM_UNIT) {
        magnitude = -parameter->pitchSpinDegrees;
    } else {
        magnitude = parameter->pitchSpinDegrees;
    }
    child->angularVelocity.x = (s32)(182.04445f * (magnitude * RANDOM_UNIT));
    if (0.4f < RANDOM_UNIT) {
        magnitude = -parameter->yawSpinDegrees;
    } else {
        magnitude = parameter->yawSpinDegrees;
    }
    child->angularVelocity.y = (s32)(182.04445f * (magnitude * RANDOM_UNIT));
    child->angles.x = (s32)(182.04445f * (360.0f * RANDOM_UNIT));
    child->angles.y = (s32)(182.04445f * (360.0f * RANDOM_UNIT));
}

#pragma dont_inline on
s32 fldDropAdvanceSpawnSequence(fldDropWork *work, fldDropSpawnSequence *sequence)
{
    s32 result = 1;
    fldDropSpawnStep *entry;
    work->sequenceIndexOrPointCount++;
    if (sequence->stepCount <= work->sequenceIndexOrPointCount) {
        switch (sequence->endMode) {
        case 0:
            work->sequenceIndexOrPointCount = sequence->stepCount - 1;
            break;
        case 1:
            work->sequenceIndexOrPointCount = 0;
            break;
        default:
            work->sequenceIndexOrPointCount = sequence->stepCount - 1;
            result = 0;
            break;
        }
    }
    entry = sequence->steps;
    entry += work->sequenceIndexOrPointCount;
    work->timer = entry->delayFrames;
    if (entry->delayRange != 0) {
        work->timer += (s32)(entry->delayRange * RANDOM_UNIT);
    }
    return result;
}

void fldDropUpdateEmitter(UnkTask *task, fldDropWork *work)
{
    s32 count, capacity;
    UnkTask *child;
    work->timer--;
    if (work->timer <= 0) {
        if (fldEnvUpdateActorVisibility(work) != 0) {
            if (work->spawnData.sequence != 0) {
                fldDropSpawnStep *entry = work->spawnData.sequence->steps;
                entry += work->sequenceIndexOrPointCount;
                count = entry->childCount + (s32)(entry->childCountRange * RANDOM_UNIT);
            } else {
                count = work->baseChildCount + (s32)(work->childCountRange * RANDOM_UNIT);
            }
            capacity = work->childLimitOrReleaseBatchRange - work->childCountOrLifetimeRange;
            while (count-- > 0 && capacity-- > 0) {
                switch (work->childKind) {
                case 0:
                    child = fldCreateObjectTask(task, fldDropLinearChildTask);
                    break;
                case 1:
                    child = fldCreateObjectTask(task, fldDropPointCloudChildTask);
                    break;
                case 2:
                    child = fldCreateObjectTask(task, fldDropAcceleratedChildTask);
                    break;
                default:
                    child = 0;
                    break;
                }
                if (child != 0) {
                    memCopy(child->unk24, work, 0x270);
                    fldDropRandomizeChildTransform(work, child->unk24);
                    work->childCountOrLifetimeRange++;
                }
            }
        }
        if (work->spawnData.sequence != 0) {
            if (fldDropAdvanceSpawnSequence(work, work->spawnData.sequence) == 0) {
                task->unk19[0] = 3;
            }
        } else {
            work->timer = work->spawnDelayOrPointCapacity + (s32)(work->intervalRange * RANDOM_UNIT);
        }
    }
}
#pragma dont_inline reset

void drop(UnkTask *task)
{
    fldDropWork *work = task->unk24;
    fldDropSpawnSequence *sequence;
    switch (task->unk19[0]) {
    case 0:
        fldActorLoadTextures(work);
        work->missingEmitterParameters = 1;
        work->childKind = 3;
        fldDispatchParameterBlocks(task, fldDropParameterHandlers, 5);
        if ((s32)work->missingEmitterParameters != 1 && work->childKind != 3) {
            work->velocity.x = work->velocity.z = 0.0f;
            switch (scptTskConsumeActorTaskRequest(work)) {
            case 0:
                task->unk19[0] = (work->flags & 2) ? 1 : 3;
                break;
            case 1:
                task->unk19[0] = 1;
                break;
            case 2:
                task->unk19[0] = 3;
                break;
            }
        } else {
            task->unk19[0] = 4;
        }
        break;
    case 1:
        sequence = work->spawnData.sequence;
        if (sequence != 0) {
            work->sequenceIndexOrPointCount = 0;
            work->timer = sequence->steps[0].delayFrames;
            if (sequence->steps[0].delayRange != 0) {
                work->timer += (s32)(sequence->steps[0].delayRange * RANDOM_UNIT);
            }
        } else {
            work->timer = work->baseChildCount + (s32)(work->childCountRange * RANDOM_UNIT);
        }
        task->unk19[0] = 2;
        /* fall through */
    case 2:
        if (scptTskConsumeActorTaskRequest(work) == 2) {
            task->unk19[0] = 3;
        } else {
            fldDropUpdateEmitter(task, work);
        }
        break;
    case 3:
        if (scptTskConsumeActorTaskRequest(work) == 1) {
            task->unk19[0] = 1;
        }
        break;
    case 4: case 254:
        break;
    default:
        fldActorReleaseTaskResources(task);
        break;
    }
}
