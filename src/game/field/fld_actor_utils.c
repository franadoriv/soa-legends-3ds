/* UNIT_STATUS: Matching */
#include "game/field/fld_actor_utils.h"

extern f32 njInnerProduct(fldUtilVector3 *, fldUtilVector3 *);
extern f32 njScalor(fldUtilVector3 *);
extern void directionVectorToAngles(fldUtilVector3 *, fldUtilAngles3 *);
extern void njUnitMatrix(f32 (*)[4]);
extern void njRotateXYZ(f32 (*)[4], s32, s32, s32);
extern void njCalcPoint(f32 (*)[4], fldUtilVector3 *, fldUtilVector3 *);
extern void actorDrawMotion(fldActorUtilWork *);
extern void actorDrawMotionBlend(fldActorUtilWork *);
extern void colliderUpdateWorldShapes(fldActorColliderTransformView *);
extern s16 lbl_80347548;
__declspec(section ".sdata2") extern const f32 fldActorFadeOffsetMinimum[2];

/* [V] Numeric literals below generate the owned .sdata2 pool, including
 * the compiler's signed-integer conversion bias and alignment padding. */
BOOL hasPassedTargetXZ(fldUtilVector3 *position, fldUtilVector3 *target,
                 fldUtilVector3 *heading)
{
    BOOL result = 1;
    fldUtilVector3 delta;
    fldUtilVector3 direction;
    if (heading != 0 && position != 0 && target != 0) {
        delta.x = target->x - position->x;
        delta.y = 0.0f;
        delta.z = target->z - position->z;
        direction.x = heading->x;
        direction.y = 0.0f;
        direction.z = heading->z;
        if (njInnerProduct(&delta, &direction) > 0.0f) {
            result = 0;
        }
    }
    return result;
}

BOOL vecIsWithinDistanceXZ(fldUtilVector3 *firstPoint, fldUtilVector3 *secondPoint, f32 maximumDistance)
{
    BOOL result = 1;
    if (firstPoint != 0 && secondPoint != 0) {
        f32 distance = 0.0f;
        fldUtilVector3 delta;
        if (firstPoint != 0 && secondPoint != 0) {
            delta.x = firstPoint->x - secondPoint->x;
            delta.y = 0.0f;
            delta.z = firstPoint->z - secondPoint->z;
            distance = njScalor(&delta);
        }
        result = distance <= maximumDistance;
    }
    return result;
}

void calcAnglesFromPointToPoint(fldUtilVector3 *origin, fldUtilVector3 *target,
                 fldUtilAngles3 *outputAngles)
{
    fldUtilVector3 delta;
    if (origin != 0 && target != 0 && outputAngles != 0) {
        delta.x = target->x - origin->x;
        delta.y = target->y - origin->y;
        delta.z = target->z - origin->z;
        directionVectorToAngles(&delta, outputAngles);
    }
}

void vecRotateXYZ(fldUtilVector3 *input, fldUtilVector3 *output,
                 s32 angleX, s32 angleY, s32 angleZ)
{
    f32 matrix[4][4];
    if (input != 0 && output != 0) {
        fldUtilVector3 value;
        njUnitMatrix(matrix);
        njRotateXYZ(matrix, angleX, angleY, angleZ);
        if (matrix != 0 && input != 0 && output != 0) {
            value.x = input->x;
            value.y = input->y;
            value.z = input->z;
            njCalcPoint(matrix, &value, output);
        }
    }
}

f32 vecDistanceXZOrZero(fldUtilVector3 *firstPoint, fldUtilVector3 *secondPoint)
{
    f32 result = 0.0f;
    fldUtilVector3 delta;
    if (firstPoint != 0 && secondPoint != 0) {
        delta.x = firstPoint->x - secondPoint->x;
        delta.y = 0.0f;
        delta.z = firstPoint->z - secondPoint->z;
        result = njScalor(&delta);
    }
    return result;
}

f32 vec3DistanceOrZero(fldUtilVector3 *firstPoint, fldUtilVector3 *secondPoint)
{
    f32 result = 0.0f;
    fldUtilVector3 delta;
    if (firstPoint != 0 && secondPoint != 0) {
        delta.x = firstPoint->x - secondPoint->x;
        delta.y = firstPoint->y - secondPoint->y;
        delta.z = firstPoint->z - secondPoint->z;
        result = njScalor(&delta);
    }
    return result;
}

void mathTransformPointChecked(f32 (*matrix)[4], fldUtilVector3 *input, fldUtilVector3 *output)
{
    fldUtilVector3 value;
    if (matrix != 0 && input != 0 && output != 0) {
        value.x = input->x;
        value.y = input->y;
        value.z = input->z;
        njCalcPoint(matrix, &value, output);
    }
}

void fldActorGetRecordAngles(fldActorUtilWork *actor, fldUtilAngles3 *outputAngles)
{
    BOOL valid = 0;
    if (actor != 0 && actor->record != 0) {
        valid = 1;
    }
    if (valid && outputAngles != 0) {
        outputAngles->x = 182.04445f * actor->record->rotationDegrees.x;
        outputAngles->y = 182.04445f * actor->record->rotationDegrees.y;
        outputAngles->z = 182.04445f * actor->record->rotationDegrees.z;
    }
}

void fldActorGetRecordPosition(fldActorUtilWork *actor, fldUtilVector3 *outputPosition)
{
    BOOL valid = 0;
    if (actor != 0 && actor->record != 0) {
        valid = 1;
    }
    if (valid && outputPosition != 0) {
        outputPosition->x = actor->record->position.x;
        outputPosition->y = actor->record->position.y;
        outputPosition->z = actor->record->position.z;
    }
}

void fldActorDrawCurrentMotion(fldActorUtilWork *actor)
{
    if (actor != 0) {
        if (actor->motionBlendComplete != 0) {
            actorDrawMotion(actor);
        } else {
            actorDrawMotionBlend(actor);
        }
    }
}

void fldActorResetMotionBlendState(fldActorUtilWork *actor)
{
    if (actor != 0) {
        actor->motionBlend = 0.0f;
        actor->motionBlendComplete = actor->motionWrapped = 0;
    }
}

/* [V] This body is expanded in animStartMotion in the reference. Keeping a
 * separate inline scope preserves the compiler's shared zero assignment. */
static inline void *fldActorGetRecordMotionInline(fldActorUtilWork *actor, u32 motionIndex)
{
    void *result;
    BOOL valid;
    fldActorRecordView *record;
    fldActorMotionListView *motions;
    result = 0;
    valid = 0;
    if (actor != 0 && (record = actor->record) != 0 && (motions = record->motions) != 0 &&
        motions->count != 0 && motions->count > motionIndex) {
        valid = 1;
    }
    if (valid) {
        result = actor->record->motions->entries[motionIndex];
    }
    return result;
}

void animStartMotion(fldActorUtilWork *actor, u32 motionIndex)
{
    if (actor != 0) {
        actor->previousMotionFrame = actor->motionFrame;
        actor->motionBlend = actor->motionFrame = 0.0f;
        actor->motionBlendComplete = actor->motionWrapped = 0;
        actor->previousMotion = actor->motion;
        actor->motion = fldActorGetRecordMotionInline(actor, motionIndex);
    }
}

f32 fldActorGetScaledParameter(fldActorUtilWork *actor, u32 parameterIndex)
{
    f32 result = 0.0f;
    BOOL valid = 0;
    if (actor != 0 && actor->record != 0 && actor->record->parameters != 0 &&
        actor->record->parameters->count > parameterIndex) {
        valid = 1;
    }
    if (valid) {
        result = (f32)actor->record->parameters->values[parameterIndex] / 100.0f;
    }
    return result;
}

f32 fldActorGetScaledParameterAlt(fldActorUtilWork *actor, u32 parameterIndex)
{
    f32 result = 0.0f;
    BOOL valid = 0;
    if (actor != 0 && actor->record != 0 && actor->record->parameters != 0 &&
        actor->record->parameters->count > parameterIndex) {
        valid = 1;
    }
    if (valid) {
        result = (f32)actor->record->parameters->values[parameterIndex] / 100.0f;
    }
    return result;
}

void *fldActorGetRecordMotion(fldActorUtilWork *actor, u32 motionIndex)
{
    BOOL valid;
    void *result = 0;
    valid = 0;
    if (actor != 0 && actor->record != 0 && actor->record->motions != 0 &&
        actor->record->motions->count != 0 && actor->record->motions->count > motionIndex) {
        valid = 1;
    }
    if (valid) {
        result = actor->record->motions->entries[motionIndex];
    }
    return result;
}

void fldActorSyncColliderTransform(fldActorUtilWork *actor)
{
    if (actor != 0 && actor->collider != 0) {
        actor->collider->position->x = actor->position.x;
        actor->collider->position->y = actor->position.y;
        actor->collider->position->z = actor->position.z;
        actor->collider->angles->x = actor->angles.x;
        actor->collider->angles->y = actor->angles.y;
        actor->collider->angles->z = actor->angles.z;
        colliderUpdateWorldShapes(actor->collider);
    }
}

BOOL fldActorAcceptColliderIdOne(void *collider, fldActorColliderIdView *otherCollider)
{
    return otherCollider->id == 1;
}

BOOL fn_801C5E94(fldActorUtilWork *actor)
{
    BOOL valid;
    BOOL result = 0;
    valid = 0;
    if (actor != 0 && actor->record != 0 && actor->record->parameters != 0 &&
        actor->record->parameters->count >= 8) {
        valid = 1;
    }
    if (valid) {
        switch (actor->record->parameters->values[4]) {
        case 0:
            result = 1;
            break;
        case 1:
            if (lbl_80347548 == 1) {
                result = 1;
            }
            break;
        case 2:
            if (lbl_80347548 == 0) {
                result = 1;
            }
            break;
        default:
            result = 1;
            break;
        }
    }
    return result;
}

BOOL fldActorHasRecordMotionIndex(fldActorUtilWork *actor, u32 motionIndex)
{
    BOOL result = 0;
    if (actor != 0 && actor->record != 0 && actor->record->motions != 0 &&
        actor->record->motions->count != 0 && actor->record->motions->count > motionIndex) {
        result = 1;
    }
    return result;
}

BOOL fldActorHasRecordMotions(fldActorUtilWork *actor)
{
    BOOL result = 0;
    if (actor != 0 && actor->record != 0 && actor->record->motions != 0 &&
        actor->record->motions->count != 0) {
        result = 1;
    }
    return result;
}

BOOL fldActorHasRecordTextures(fldActorUtilWork *actor)
{
    BOOL result = 0;
    if (actor != 0 && actor->record != 0 && actor->record->textures != 0 &&
        actor->record->textures->textureCount != 0) {
        result = 1;
    }
    return result;
}

BOOL fldActorHasTextures(fldActorUtilWork *actor)
{
    BOOL result = 0;
    if (actor != 0 && actor->textureList != 0 && actor->textureList->textureCount != 0) {
        result = 1;
    }
    return result;
}

BOOL fldActorHasParameterIndex(fldActorUtilWork *actor, u32 parameterIndex)
{
    BOOL result = 0;
    if (actor != 0 && actor->record != 0 && actor->record->parameters != 0 &&
        actor->record->parameters->count > parameterIndex) {
        result = 1;
    }
    return result;
}

BOOL fldActorHasParameterCount(fldActorUtilWork *actor, u32 minimumCount)
{
    BOOL result = 0;
    if (actor != 0 && actor->record != 0 && actor->record->parameters != 0 &&
        actor->record->parameters->count >= minimumCount) {
        result = 1;
    }
    return result;
}

BOOL fldActorHasRecord(fldActorUtilWork *actor)
{
    BOOL result = 0;
    if (actor != 0 && actor->record != 0) {
        result = 1;
    }
    return result;
}

f32 fldActorStepFadeOffset(f32 fadeOffset, f32 step)
{
    fadeOffset += step;
    if (step >= 0.0f && fadeOffset > 0.0f) {
        fadeOffset = 0.0f;
    } else if (step < 0.0f && fadeOffset < fldActorFadeOffsetMinimum[0]) {
        fadeOffset = fldActorFadeOffsetMinimum[0];
    }
    return fadeOffset;
}

/* [V] The final scalar symbol includes four trailing zero bytes. */
const f32 fldActorFadeOffsetMinimum[2] = {-1.0f, 0.0f};
