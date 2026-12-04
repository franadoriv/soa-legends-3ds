#include "game/field/fld_fstone.h"

typedef struct fldFstoneCommandWork { s32 status; u8 unk4[0x18]; s32 directionRequest; } fldFstoneCommandWork;
typedef struct fldFstoneCommand { u32 kind, objectId, subtypeOrder; fldFstoneCommandWork *work; } fldFstoneCommand;
typedef struct fldShipMenuModeView { u8 unk0[0x11]; s8 menuMode; } fldShipMenuModeView;
typedef struct fldLockfstnWaypoint {
    fldFstoneVector position;
    u8 unkC[0xC];
    f32 speed;
    u32 motionId, secondaryMotionId;
    f32 motionRateDivisor;
    s32 groundObjectId;
    u32 motionFlags;
} fldLockfstnWaypoint;

extern fldFstoneWork *lbl_80347450;
extern s8 lbl_8030A5D4[];
extern fldShipMenuModeView lbl_80310A1C;
extern fldFstoneCollisionObject *collisionFindObjectById(u16 group, u16 id);
extern void collisionObjectSampleAnimationOffset(fldFstoneCollisionObject *motion);
extern void collisionObjectSaveTransform(fldFstoneCollisionObject *motion);
extern void collisionObjectCommitTransformChanges(fldFstoneCollisionObject *motion);
extern void collisionObjectRemapPointFromSavedTransform(fldFstoneVector *out, fldFstoneVector *in, fldFstoneCollisionObject *motion);
extern s32 colliderTestOverlap(fldLockfstnCollider *a, fldLockfstnCollider *b);
extern fldLockfstnCollider *colliderFindOverlapById(s32 kind, fldLockfstnCollider *pair);
extern void colliderUpdateWorldShapes(fldLockfstnCollider *pair);
extern fldFstoneCommand *scptEventFindLowestOrderRecord(s32 kind, u32 id);
extern void scptEventRemoveRecordByKey(s32 kind, u32 id, u32 flags);
extern void scptEventTryAddRecord(s32 kind, u32 id, u32 flags, s32 value);
extern void memCopy(void *out, void *in, u32 size);
extern s32 memEqual(void *a, void *b, u32 size);
extern void scptMoveAlongPath(s32 id, s32 mode, fldLockfstnWaypoint *effect, ...);
extern void scptStartActorRelease(s32 id);
extern s32 scptTskHasControlledActor(fldFstoneWork *work);
extern void actorSetMotionByIndex(s32 mode, fldFstoneWork *work, f32 value);
extern void motionCalcPositionDelta(fldFstoneVector *out, fldFstonePathMotion *path, f32 time, f32 previous);
extern void njUnitMatrix(void *matrix);
extern void njRotateXYZ(void *matrix, s32 x, s32 y, s32 z);
extern void njTranslate(void *matrix, f32 x, f32 y, f32 z);
extern void njCalcVector(void *matrix, fldFstoneVector *point, fldFstoneVector *out);
extern void njCalcPoint(void *matrix, fldFstoneVector *point, fldFstoneVector *out);
extern f32 njInnerProduct(fldFstoneVector *a, fldFstoneVector *b);
extern void fldActorLoadTextures(fldFstoneWork *work);
extern s32 fldEnvUpdateActorVisibility(fldFstoneWork *work);
extern void actorDrawMotion(fldFstoneWork *work);
extern void fldActorReleaseTaskResources(UnkTask *task);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern const f32 fldFstoneSortKeyConstants[2];

const struct { fldFstoneVector vector; u32 unkC; } fldFstoneZeroVectorData = {{0.0f, 0.0f, 0.0f}, 0};

#pragma dont_inline on

/* NON_MATCHING: fldLockfstnPairTriggersByPlayerDistance - Floating-register allocation differs after staged sums, declaration and coordinate-order probes. */
void fldLockfstnPairTriggersByPlayerDistance(fldLockfstnCollider *a, fldLockfstnCollider *b)
{
    f32 distanceA, distanceB;
    f32 ax, by, bx, ay, az, bz;
    ay = a->position->y - lbl_80347450->position.y;
    by = b->position->y - lbl_80347450->position.y;
    ax = a->position->x - lbl_80347450->position.x;
    bx = b->position->x - lbl_80347450->position.x;
    az = a->position->z - lbl_80347450->position.z;
    bz = b->position->z - lbl_80347450->position.z;
    distanceA = ax * ax + ay * ay + az * az;
    distanceB = bx * bx + by * by + bz * bz;
    if (distanceA > distanceB) {
        a->pairRole = 1;
        b->pairRole = 2;
        a->pairedTrigger = b;
    } else {
        a->pairRole = 2;
        b->pairRole = 1;
        b->pairedTrigger = a;
    }
}

void lockfstn(UnkTask *task)
{
    fldLockfstnWaypoint waypoint;
    fldFstoneWork *work = task->unk24;
    s32 active;
    fldLockfstnCollider *pair = work->triggerCollider;
    fldLockfstnCollider *other;
    fldFstoneParameters *parameters;
    switch (task->unk19[0]) {
    case 0:
        active = 0;
        if (work->resource != 0) {
            parameters = work->resource->parameters;
            if (parameters->count >= 9) {
                if (parameters->carrierObjectId >= 0) work->collisionObject = collisionFindObjectById(0xFFFF, (u16)parameters->carrierObjectId);
                if (work->triggerCollider != 0) {
                    work->triggerCollider->pairRole = 0;
                    active = 1;
                }
            }
        }
        if (active != 0) task->unk19[0] = 2;
        else task->unk19[0] = 7;
        break;
    case 1:
        scptEventRemoveRecordByKey(8, work->resource->parameters->targetObjectId, 0x50000);
        task->unk19[0] = 2;
        /* fall through */
    case 2:
        if (work->collisionObject != 0) {
            memCopy(&work->previousPosition, &work->position, 12);
            collisionObjectRemapPointFromSavedTransform(&work->position, &work->position, work->collisionObject);
            if (memEqual(&work->previousPosition, &work->position, 12) == 0) colliderUpdateWorldShapes(work->triggerCollider);
        }
        if (pair->pairRole == 0 && lbl_80347450 != 0 && lbl_80347450->triggerCollider != 0 &&
            colliderTestOverlap(pair, lbl_80347450->triggerCollider) != 0) {
            other = colliderFindOverlapById(0x15, pair);
            if (other != 0 && colliderTestOverlap(other, lbl_80347450->triggerCollider) != 0) fldLockfstnPairTriggersByPlayerDistance(pair, other);
        }
        if (pair->pairRole != 0) {
            pair->flags = -32768;
            if (pair->pairRole == 1) {
                parameters = work->resource->parameters;
                scptEventTryAddRecord(8, parameters->targetObjectId, 0x40000, 0);
                waypoint.position.x = work->position.x;
                waypoint.position.y = 1.1754944e-38f;
                waypoint.position.z = work->position.z;
                waypoint.speed = 0.7f;
                waypoint.motionId = 2;
                waypoint.secondaryMotionId = 0x7FFFFFFF;
                waypoint.motionRateDivisor = 1.0f;
                waypoint.groundObjectId = parameters->carrierObjectId;
                waypoint.motionFlags = 1;
                scptMoveAlongPath(-1, 1, &waypoint);
                scptStartActorRelease(-1);
                task->unk19[0] = 3;
            } else task->unk19[0] = 6;
        }
        break;
    case 3:
        scptEventRemoveRecordByKey(8, work->resource->parameters->targetObjectId, 0x40000);
        task->unk19[0] = 4;
        /* fall through */
    case 4:
        if (scptTskHasControlledActor(lbl_80347450) != 0) task->unk19[0] = 5;
        break;
    case 5:
        if (scptTskHasControlledActor(lbl_80347450) == 0) {
            pair = work->triggerCollider;
            pair->pairRole = 0;
            pair->flags = 0;
            pair->pairedTrigger->pairRole = 0;
            pair->pairedTrigger = 0;
            scptEventTryAddRecord(8, work->resource->parameters->targetObjectId, 0x50000, 0);
            task->unk19[0] = 1;
        }
        break;
    case 6:
        if (pair->pairRole == 0) {
            pair->flags = 0;
            task->unk19[0] = 2;
        }
        break;
    case 7:
    case 254:
        break;
    default:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

#define get_channel(result, channels, field, threshold) do { \
    fldFstonePathMotion *candidate; \
    if ((channels)->count > (threshold)) { \
        candidate = (channels)->field; \
        (result) = 0; \
        if (candidate != 0) (result) = candidate; \
    } else (result) = 0; \
} while (0)

#define build_vectors(work, motion, path, speed) do { \
    (motion)->pathMotion = (path); \
    (work)->pathSpeed = (speed); \
    if (0.0f > (speed)) (motion)->pathFrame = (f32)(path)->frameCount - 1.0f; \
    else (motion)->pathFrame = 0.0f; \
    collisionObjectSampleAnimationOffset(motion); \
} while (0)

#define transform_vectors(work, motion, path, speed, rotationMatrix, worldMatrix, lookAheadDelta, localOrigin) do { \
    (work)->pathDirection = pathDirection; \
    motionCalcPositionDelta(&(lookAheadDelta), path, 10.0f * (speed) + (motion)->pathFrame, (motion)->pathFrame); \
    njUnitMatrix(rotationMatrix); \
    njRotateXYZ(rotationMatrix, (work)->angles.x, (work)->angles.y, (work)->angles.z); \
    njCalcVector(rotationMatrix, &(lookAheadDelta), &(work)->pathDirectionVector); \
    (localOrigin) = fldFstoneZeroVectorData.vector; \
    njUnitMatrix(worldMatrix); \
    njTranslate(worldMatrix, (work)->position.x, (work)->position.y, (work)->position.z); \
    njRotateXYZ(worldMatrix, (work)->angles.x, (work)->angles.y, (work)->angles.z); \
    njTranslate(worldMatrix, (work)->translationOffset.x, (work)->translationOffset.y, (work)->translationOffset.z); \
    njCalcPoint(worldMatrix, &(localOrigin), &(work)->pathWorldOrigin); \
} while (0)

/* NON_MATCHING: fldFstoneStartReturnMotion - Channel/result lifetimes, load scheduling and literal order differ after macro, temporary and declaration probes. */
void fldFstoneStartReturnMotion(fldFstoneWork *actorWork)
{
    f32 rotationMatrix[16], worldMatrix[16];
    fldFstoneVector lookAheadDelta, localOrigin;
    fldFstoneCollisionObject *motion = actorWork->collisionObject;
    fldFstoneParameters *parameters = actorWork->resource->parameters;
    fldFstoneWork *work = actorWork;
    fldFstonePathMotion *path;
    fldFstoneMotionTable *channels = work->resource->motions;
    f32 speed;
    s32 pathDirection = 1;
    get_channel(path, channels, returnPath, 3);
    if (path != 0) speed = 0.01f * (parameters->count > 12 ? parameters->returnPathSpeedPercent : 100);
    else {
        speed = 0.01f * (parameters->count > 12 ? parameters->returnPathSpeedPercent : -100);
        get_channel(path, channels, forwardPath, 2);
    }
    build_vectors(work, motion, path, speed);
    actorSetMotionByIndex(1, work, 0.01f * (parameters->count > 10 ? parameters->returnModelSpeedPercent : 0));
    transform_vectors(work, motion, path, speed, rotationMatrix, worldMatrix, lookAheadDelta, localOrigin);
}

/* NON_MATCHING: fldFstoneStartForwardMotion - Look-ahead floating registers differ after a bounded permuter run, its declaration-order fix and temporary probes. */
void fldFstoneStartForwardMotion(fldFstoneWork *actorWork)
{
    f32 rotationMatrix[16], worldMatrix[16];
    fldFstoneVector lookAheadDelta, localOrigin;
    fldFstoneWork *work = actorWork;
    fldFstonePathMotion *path;
    fldFstoneParameters *parameters = work->resource->parameters;
    fldFstoneCollisionObject *motion = actorWork->collisionObject;
    f32 speed = 0.01f * (parameters->count > 11 ? parameters->forwardPathSpeedPercent : 100);
    s32 pathDirection = 0;
    get_channel(path, work->resource->motions, forwardPath, 2);
    build_vectors(work, motion, path, speed);
    actorSetMotionByIndex(0, work, 0.01f * (parameters->count > 9 ? parameters->forwardModelSpeedPercent : 0));
    transform_vectors(work, motion, path, speed, rotationMatrix, worldMatrix, lookAheadDelta, localOrigin);
}

/* NON_MATCHING: fldFstoneProcessCommands - Command-state registers and case-result merging differ after signed-width and intermediate-result probes. */
s32 fldFstoneProcessCommands(fldFstoneWork *work)
{
    s8 pathDirection;
    s32 result = -1;
    s8 state;
    s32 requestedDirection;
    fldFstoneCommand *command = scptEventFindLowestOrderRecord(8, work->resource->objectId);
    if (command != 0) {
        if (command->work != 0) {
            if (command->work->directionRequest == 0) requestedDirection = work->pathDirection;
            else requestedDirection = command->work->directionRequest - 1;
            pathDirection = requestedDirection;
            command->work->status = 2;
        }
        switch (command->subtypeOrder >> 16) {
        case 0:
            state = 8;
            if (pathDirection == 0) state = 6;
            work->waitForPlayerCrossing = 0;
            work->cyclePaths = 1;
            if (state == 6) { work->unk1EF = 1; result = 5; }
            else { work->unk1EF = 0; result = 7; }
            break;
        case 1:
            state = 8;
            if (pathDirection == 0) state = 6;
            work->waitForPlayerCrossing = 1;
            work->cyclePaths = 1;
            if (state == 6) { work->unk1EF = 1; result = 5; }
            else { work->unk1EF = 0; result = 7; }
            work->waitForPlayerCrossing = 0;
            work->cyclePaths = 0;
            break;
        case 2:
            state = 8;
            if (pathDirection == 0) state = 6;
            work->waitForPlayerCrossing = 1;
            work->cyclePaths = 1;
            if (state == 6) { work->unk1EF = 1; result = 5; }
            else { work->unk1EF = 0; result = 7; }
            break;
        case 3:
            work->waitForPlayerCrossing = 0;
            work->cyclePaths = 0;
            if (pathDirection == 0) fldFstoneStartForwardMotion(work);
            else fldFstoneStartReturnMotion(work);
            work->pathDirection = pathDirection;
            result = 2;
            work->unk1EF = pathDirection;
            break;
        case 4: work->motionFlags |= 1; break;
        case 5: work->motionFlags &= ~1; break;
        }
    }
    return result;
}

/* NON_MATCHING: fldFstoneInitCollisionMotion - Initial zero-register reuse differs after a bounded permuter run and path-initialization probe; the word result retains the original signed-byte test. */
s32 fldFstoneInitCollisionMotion(fldFstoneWork *actorWork)
{
    fldFstoneResource *resource;
    fldFstoneCollisionObject *motion;
    s32 result = 1;
    fldFstoneWork *work = actorWork;
    fldFstonePathMotion *path;
    fldFstoneParameters *parameters;
    s32 state;
    resource = work->resource;
    if (resource == 0) return 1;
    motion = collisionFindObjectById(0xFFFF, (u16)resource->objectId);
    work->collisionObject = motion;
    work->cyclePaths = 0;
    work->waitForPlayerCrossing = 0;
    if (motion != 0) {
        motion->position = &work->position;
        motion->angles = &work->angles;
        path = 0;
        if (resource->motions->count > 2 && resource->motions->forwardPath != 0) path = resource->motions->forwardPath;
        if (path != 0) {
            motion->translationOffset = &work->translationOffset;
            motion->rotationOffset = &work->rotationOffset;
            work->attachmentMode = 1;
            work->pathDirection = 0;
            state = fldFstoneProcessCommands(work);
            if ((s8)state < 0) {
                if (lbl_8030A5D4[0] == 0) {
                    work->unk250 = 1.0f;
                    work->waitForPlayerCrossing = 0;
                    work->cyclePaths = 1;
                    work->unk1EF = 1;
                    result = 5;
                } else result = 2;
            } else result = state;
        }
        collisionObjectSaveTransform(motion);
    }
    parameters = resource->parameters;
    if (parameters->count > 0) {
        if (parameters->carrierObjectId >= 0) work->carrierCollisionObject = collisionFindObjectById(0xFFFF, (u16)parameters->carrierObjectId);
        else work->carrierCollisionObject = 0;
    }
    return result;
}

#define update_motion(work, motion) do { \
    (motion) = (work)->collisionObject; \
    if ((motion) != 0) { \
        collisionObjectCommitTransformChanges(motion); \
        if ((work)->carrierCollisionObject != 0) { \
            collisionObjectRemapPointFromSavedTransform(&(work)->position, &(work)->position, (work)->carrierCollisionObject); \
            if ((work)->position.x != (motion)->previousPosition.x || \
                (work)->position.y != (motion)->previousPosition.y || \
                (work)->position.z != (motion)->previousPosition.z) (motion)->transformFlags |= 1; \
        } \
    } \
} while (0)

#define draw_work(work, savedModelMotionSpeed) do { \
    if ((work)->model != 0 && fldEnvUpdateActorVisibility(work) != 0) { \
        (savedModelMotionSpeed) = (work)->modelMotionSpeed; \
        if ((work)->motionFlags & 1) (work)->modelMotionSpeed = 0.0f; \
        actorDrawMotion(work); \
        (work)->modelMotionSpeed = (savedModelMotionSpeed); \
    } \
} while (0)

#define advance_motion(work, motion, done) do { \
    f32 speed = (work)->pathSpeed; \
    (motion) = (work)->collisionObject; \
    (done) = 0; \
    (motion)->pathFrame += speed; \
    if (0.0f > speed) { \
        if (0.0f >= (motion)->pathFrame) { (motion)->pathFrame = 0.0f; (done) = 1; } \
    } else { \
        f32 maximum = (f32)(motion)->pathMotion->frameCount - 1.0f; \
        if (maximum <= (motion)->pathFrame) { (motion)->pathFrame = maximum; (done) = 1; } \
    } \
    collisionObjectSampleAnimationOffset(motion); \
} while (0)

/* NON_MATCHING: fstone - Motion/path scratch registers and literal mapping remain different after a bounded permuter run and word-result/declaration-lifetime probes. */
void fstone(UnkTask *task)
{
    fldFstoneVector delta;
    fldFstoneWork *work = task->unk24;
    fldFstoneCollisionObject *motion;
    fldFstoneWork *player;
    s32 state;
    s32 sortKeyOffset, done;
    f32 savedModelMotionSpeed;
    switch (task->unk19[0]) {
    case 0:
        fldActorLoadTextures(work);
        task->unk19[0] = fldFstoneInitCollisionMotion(work);
        sortKeyOffset = work->resource->parameters->count > 3 ? work->resource->parameters->sortKeyOffset : 0;
        if (sortKeyOffset > 0) task->unk20 = fldFstoneSortKeyConstants[0] + sortKeyOffset;
        break;
    case 1: {
        fldFstoneCollisionObject *firstMotion;
        update_motion(work, firstMotion);
        fldFstoneProcessCommands(work);
        draw_work(work, savedModelMotionSpeed);
        break;
    }
    case 2:
        update_motion(work, motion);
        state = fldFstoneProcessCommands(work);
        if ((s8)state > 0) task->unk19[0] = state;
        draw_work(work, savedModelMotionSpeed);
        break;
    case 3:
        update_motion(work, motion);
        state = fldFstoneProcessCommands(work);
        if ((s8)state > 0) task->unk19[0] = state;
        else {
            done = 0;
            if (lbl_80347450 != 0 && lbl_80347450->groundContact != 0 &&
                (u16)work->resource->objectId != lbl_80347450->groundContact->objectId) done = 1;
            if (done != 0) task->unk19[0] = 4;
        }
        draw_work(work, savedModelMotionSpeed);
        break;
    case 4:
        update_motion(work, motion);
        state = fldFstoneProcessCommands(work);
        if ((s8)state > 0) task->unk19[0] = state;
        else {
            player = lbl_80347450;
            if (player == 0) done = 0;
            else {
                done = 0;
                if (player->groundContact != 0 && (u16)work->resource->objectId == player->groundContact->objectId) {
                    f32 x = player->position.x;
                    f32 y = player->position.y;
                    f32 z = player->position.z;
                    delta.x = x - work->pathWorldOrigin.x;
                    delta.y = y - work->pathWorldOrigin.y;
                    delta.z = z - work->pathWorldOrigin.z;
                    if (0.0f < njInnerProduct(&delta, &work->pathDirectionVector)) done = 1;
                }
            }
            if (done != 0) {
                state = 8;
                if (work->pathDirection == 0) state = 6;
                task->unk19[0] = state;
            }
        }
        draw_work(work, savedModelMotionSpeed);
        break;
    case 5:
        update_motion(work, motion);
        fldFstoneProcessCommands(work);
        fldFstoneStartForwardMotion(work);
        draw_work(work, savedModelMotionSpeed);
        state = 6;
        if (work->waitForPlayerCrossing != 0) state = 3;
        task->unk19[0] = state;
        break;
    case 6:
        update_motion(work, motion);
        fldFstoneProcessCommands(work);
        if (!(work->motionFlags & 1)) {
            advance_motion(work, motion, done);
            if (done != 0) {
                state = 2;
                if (work->cyclePaths != 0) state = 7;
                task->unk19[0] = state;
            }
        }
        draw_work(work, savedModelMotionSpeed);
        break;
    case 7:
        update_motion(work, motion);
        fldFstoneProcessCommands(work);
        fldFstoneStartReturnMotion(work);
        draw_work(work, savedModelMotionSpeed);
        state = 8;
        if (work->waitForPlayerCrossing != 0) state = 3;
        task->unk19[0] = state;
        break;
    case 8:
        update_motion(work, motion);
        fldFstoneProcessCommands(work);
        if (!(work->motionFlags & 1)) {
            advance_motion(work, motion, done);
            if (done != 0) {
                state = 2;
                if (work->cyclePaths != 0) state = 5;
                task->unk19[0] = state;
            }
        }
        draw_work(work, savedModelMotionSpeed);
        break;
    case 254:
        break;
    default:
        fldActorReleaseTaskResources(task);
        break;
    }
}

BOOL fldShipCanOpenYButtonMenu(void) { return lbl_80310A1C.menuMode != 2; }

__declspec(section ".sdata2") const f32 fldFstoneSortKeyConstants[2] = {-10000.0f, 0.0f};

#pragma dont_inline reset
