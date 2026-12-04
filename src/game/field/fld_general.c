#include "game/field/fld_general.h"

extern fldGeneralWork *lbl_80347450;
extern fldGeneralCameraView lbl_80311970;
extern s32 lbl_803473A8;
extern u32 lbl_80310B3C[];
extern f32 lbl_80346788, lbl_8034678C, lbl_80347560;
extern const char lbl_802B15E0[], lbl_802B1604[], lbl_802B1624[];
void gfxPushClipZ(void);
void gfxPopClipZ(void);
void njClipZ(f32, f32);
void debugPrintf(const char *, ...);
s32 texLoadTexList(void *);
s32 texListRelease(void *, s32);
s32 scptTskInit(UnkTask *);
s32 scptTskConsumeActorTaskRequest(fldGeneralWork *);
s32 scptTskUpdateActor(fldGeneralWork *);
void scptTskReleaseActor(fldGeneralWork *);
void actorDrawMotion(fldGeneralWork *);
void mapReleaseTaskRecordAndCollider(UnkTask *);
void colliderListRemove(void *);
void colliderListInsert(void *);
void mldScrollObjectUV(void *, s32, s32);
void fldGetWorldCellCenter(fldGeneralVector3 *, fldGeneralVector3 *);
void fldGridCellToWorldCenter(fldGeneralIntVector3 *, fldGeneralVector3 *);
s32 fldMakeCellRelativeAndClassify(fldGeneralVector3 *, fldGeneralIntVector3 *);
void njCalcPoint(void *, fldGeneralVector3 *, fldGeneralVector3 *);
void fldUpdatePriorityMinDistance(s32, f32);
s32 fldActorLoadTextures(fldGeneralWork *);
void fldActorReleaseTaskResources(UnkTask *);
fldGeneralCollisionObject *collisionFindObjectById(u16, u16);
void collisionObjectSaveTransform(fldGeneralCollisionObject *);
void collisionObjectCommitTransformChanges(fldGeneralCollisionObject *);
void collisionObjectRemapPointFromSavedTransform(fldGeneralVector3 *, fldGeneralVector3 *, fldGeneralCollisionObject *);
s32 fldEnvUpdateActorVisibility(fldGeneralWork *);

/* [V] fctiwz saturating/NaN results (PowerPC Programming Environments,
 * Table 3-12). Only the bounded path performs a C conversion. */
#pragma dont_inline on
static s32 truncateWord(f32 value)
{
    if (!(value >= -2147483648.0f)) return (s32)0x80000000;
    if (value >= 2147483648.0f) return 0x7FFFFFFF;
    return (s32)value;
}
#pragma dont_inline reset
static inline s32 flagEnabled(s32 flag)
{
    return flag == -1 || (lbl_80310B3C[(u32)flag >> 5] & (1U << ((u32)flag & 31))) != 0;
}
static inline f32 maximumDistance(fldGeneralVector3 *a, fldGeneralVector3 *b)
{
    f32 x = a->x - b->x, y, z, other, maximum;
    if (x < 0.0f) x = -x;
    z = a->z - b->z;
    if (z < 0.0f) z = -z;
    other = 16800.0f - x;
    if (!(x < other)) x = other;
    other = 14400.0f - z;
    if (!(z < other)) z = other;
    y = a->y - b->y;
    if (y < 0.0f) y = -y;
    maximum = y > z ? y : z;
    if (x > maximum) return x;
    return y > z ? y : z;
}
static inline void hideWork(UnkTask *task, fldGeneralWork *work)
{
    if (work->collider != 0) colliderListRemove(work->collider);
    work->hidden = 1;
    task->unk19[0] = 2;
}
static inline void showWork(UnkTask *task, fldGeneralWork *work)
{
    if (work->collider != 0) colliderListInsert(work->collider);
    work->hidden = 0;
    task->unk19[0] = 1;
}
static inline void releaseWork(UnkTask *task, fldGeneralWork *work, s32 conditional)
{
    if (work->hidden != 0 && work->collider != 0) colliderListInsert(work->collider);
    if (!conditional || work->resourcesInitialized != 0) {
        if (work->textureList != 0) texListRelease(work->textureList, 0);
        scptTskReleaseActor(work);
    }
    mapReleaseTaskRecordAndCollider(task);
}
static inline void initializeWork(UnkTask *task, fldGeneralWork *work,
                                  fldGeneralParameters *parameters, fldGeneralVector3 *offset)
{
    if (work->textureList != 0) texLoadTexList(work->textureList);
    work->order = -1100.0f;
    work->depth = -1200.0f;
    work->model = parameters->model;
    if (offset != 0) {
        work->position.x -= offset->x;
        work->position.z -= offset->z;
        work->cellLocalPosition.x = work->position.x;
        work->cellLocalPosition.y = work->position.y;
        work->cellLocalPosition.z = work->position.z;
    }
    scptTskInit(task);
    work->secondaryMotion = work->mapRecord->motionTable->count > 1 ? work->mapRecord->motionTable->motions[1] : 0;
}
static inline void updateModel(fldGeneralWork *work, fldGeneralParameters *parameters)
{
    mldScrollObjectUV(work->modelObject, truncateWord(parameters->uvScrollU), truncateWord(parameters->uvScrollV));
    work->rotation.x = (s32)((u32)work->rotation.x + parameters->rotationStepX);
    work->rotation.y = (s32)((u32)work->rotation.y + parameters->rotationStepY);
    work->rotation.z = (s32)((u32)work->rotation.z + parameters->rotationStepZ);
}
static inline void relocateWork(fldGeneralWork *work, fldGeneralIntVector3 *grid, fldGeneralVector3 *offset)
{
    fldGetWorldCellCenter(&lbl_80347450->position, offset);
    work->position.x = (work->cellLocalPosition.x + offset->x) - 2400.0f * (f32)grid->x;
    work->position.y = work->cellLocalPosition.y;
    work->position.z = (work->cellLocalPosition.z + offset->z) - 2400.0f * (f32)grid->z;
}

/* NON_MATCHING: GeneralAlpha - pass 1: typed maximum-distance/state helpers and safe fctiwz conversions change inlining/allocation; unordered fade comparisons reviewed. */
void GeneralAlpha(UnkTask *task)
{
    fldGeneralWork *work = task->unk24;
    fldGeneralParameters *parameters = work->mapRecord->parameters;
    f32 distance;
    if (lbl_80347450 != 0 && (task->unk19[0] == 0xFF || lbl_803473A8 != 0)) {
        gfxPushClipZ();
        lbl_80346788 = lbl_80347560; lbl_8034678C = -1200.0f;
        njClipZ(lbl_80347560, -1200.0f);
        switch (task->unk19[0]) {
        case 0:
            if (work->mapRecord->parameters->count != 17U) debugPrintf(lbl_802B15E0);
            initializeWork(task, work, parameters, 0);
            task->unk19[0] = 1;
            break;
        case 1:
            if (!flagEnabled(parameters->visibilityFlag)) { hideWork(task, work); break; }
            distance = maximumDistance(&lbl_80347450->position, &work->position);
            if (distance < parameters->nearDistance) break;
            if (distance > parameters->farDistance) work->alpha = 0.0f;
            else work->alpha = (distance - parameters->farDistance) /
                               (parameters->farDistance - parameters->nearDistance);
            scptTskConsumeActorTaskRequest(work);
            updateModel(work, parameters);
            if (scptTskUpdateActor(work) == 0) actorDrawMotion(work);
            break;
        case 2:
            if (flagEnabled(parameters->visibilityFlag)) showWork(task, work);
            break;
        case 0xFF:
            releaseWork(task, work, 0);
            break;
        }
        gfxPopClipZ();
    }
}

/* NON_MATCHING: fldGeneralAR - pass 1: typed grid/vector temporaries and native conversion helpers change scheduling; forced cleanup and signed initialized byte reviewed. */
void fldGeneralAR(UnkTask *task)
{
    fldGeneralVector3 offset;
    fldGeneralIntVector3 grid;
    fldGeneralWork *work = task->unk24;
    fldGeneralParameters *parameters = work->mapRecord->parameters;
    f32 distance;
    grid.x = work->cellX; grid.y = 0; grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &offset);
    if (lbl_80347450 == 0) return;
    fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    if (work->cellUnloadState->unloadRequested != 0) task->unk19[0] = 0xFF;
    else if (lbl_80347450 == 0 || (task->unk19[0] != 0xFF && lbl_803473A8 == 0)) return;
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560; lbl_8034678C = -2200.0f;
    njClipZ(lbl_80347560, -2200.0f);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        if (work->mapRecord->parameters->count != 17U) debugPrintf(lbl_802B1604);
        initializeWork(task, work, parameters, &offset);
        task->unk19[0] = 1;
        task->unk20 = -15000.0f;
        break;
    case 1:
        if (!flagEnabled(parameters->visibilityFlag)) { hideWork(task, work); break; }
        relocateWork(work, &grid, &offset);
        distance = maximumDistance(&lbl_80347450->position, &work->position);
        if (distance < parameters->nearDistance) work->alpha = 0.001f;
        else {
            if (distance > parameters->farDistance) break;
            work->alpha = (parameters->nearDistance - distance) /
                          (parameters->farDistance - parameters->nearDistance);
        }
        scptTskConsumeActorTaskRequest(work);
        updateModel(work, parameters);
        if (scptTskUpdateActor(work) == 0) actorDrawMotion(work);
        break;
    case 2:
        if (flagEnabled(parameters->visibilityFlag)) showWork(task, work);
        break;
    case 0xFF:
        releaseWork(task, work, 1);
        break;
    }
    gfxPopClipZ();
}

/* NON_MATCHING: fldGeneralAlpha - pass 1: typed grid/maximum helpers alter scheduling; update-before-distance order, NaN fade and depth FMA reviewed. */
void fldGeneralAlpha(UnkTask *task)
{
    fldGeneralVector3 offset, projected;
    fldGeneralIntVector3 grid;
    fldGeneralWork *work = task->unk24;
    fldGeneralParameters *parameters = work->mapRecord->parameters;
    f32 distance;
    grid.x = work->cellX; grid.y = 0; grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &offset);
    if (lbl_80347450 == 0) return;
    fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    if (work->cellUnloadState->unloadRequested != 0) task->unk19[0] = 0xFF;
    else if (lbl_80347450 == 0 || (task->unk19[0] != 0xFF && lbl_803473A8 == 0)) return;
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560; lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        if (work->mapRecord->parameters->count != 17U) debugPrintf(lbl_802B15E0);
        initializeWork(task, work, parameters, &offset);
        work->mapRecord->parameters->flags |= 1;
        task->unk20 = -1000.0f;
        task->unk19[0] = 1;
        break;
    case 1:
        if (!flagEnabled(parameters->visibilityFlag)) { hideWork(task, work); break; }
        relocateWork(work, &grid, &offset);
        scptTskConsumeActorTaskRequest(work);
        distance = maximumDistance(&lbl_80347450->position, &work->position);
        if (distance < parameters->nearDistance) break;
        if (distance > parameters->farDistance) work->alpha = 0.0f;
        else work->alpha = (distance - parameters->farDistance) /
                           (parameters->farDistance - parameters->nearDistance);
        updateModel(work, parameters);
        if (scptTskUpdateActor(work) == 0) actorDrawMotion(work);
        njCalcPoint(0, &work->position, &projected);
        task->unk20 = projected.z * 0.00390625f + -1000.0f;
        break;
    case 2:
        if (flagEnabled(parameters->visibilityFlag)) showWork(task, work);
        break;
    case 0xFF:
        releaseWork(task, work, 1);
        break;
    }
    gfxPopClipZ();
}

/* NON_MATCHING: fldGeneral - pass 1: typed initialization and render tails change inlining/allocation; priority modes, special-ID ordered/unordered culls and cleanup reviewed. */
void fldGeneral(UnkTask *task)
{
    fldGeneralVector3 offset, projected;
    fldGeneralIntVector3 grid;
    fldGeneralWork *work = task->unk24;
    fldGeneralParameters *parameters = work->mapRecord->parameters;
    fldGeneralParameters *current;
    s32 priority;
    u32 flags, id;
    grid.x = work->cellX; grid.y = 0; grid.z = work->cellZ;
    fldGridCellToWorldCenter(&grid, &offset);
    if (lbl_80347450 == 0) return;
    fldMakeCellRelativeAndClassify(&lbl_80347450->position, &grid);
    if (work->cellUnloadState->unloadRequested != 0) task->unk19[0] = 0xFF;
    else if (lbl_80347450 == 0) return;
    gfxPushClipZ();
    lbl_80346788 = lbl_80347560; lbl_8034678C = -1200.0f;
    njClipZ(lbl_80347560, -1200.0f);
    switch (task->unk19[0]) {
    case 0:
        work->resourcesInitialized = 1;
        if (work->mapRecord->parameters->count < 15U) debugPrintf(lbl_802B1624);
        initializeWork(task, work, parameters, &offset);
        current = work->mapRecord->parameters;
        priority = (s32)current->count > 3 ? current->priority : 0;
        flags = (s32)current->count > 4 ? current->flags : 0;
        if (flags & 4) task->unk20 = lbl_80311970.positionY > 160.0f ? -250.0f : -260.0f;
        else if (priority > 0) task->unk20 = (f32)-priority;
        else if (priority == 0) task->unk20 = -1010.0f;
        work->flags |= 0x2000;
        current = work->mapRecord->parameters;
        flags = (s32)current->count > 4 ? current->flags : 0;
        work->visible = ((flags >> 5) & 1) ^ 1;
        task->unk19[0] = 1;
        break;
    case 1:
        if (!flagEnabled(parameters->visibilityFlag)) { hideWork(task, work); break; }
        relocateWork(work, &grid, &offset);
        scptTskConsumeActorTaskRequest(work);
        updateModel(work, parameters);
        priority = work->mapRecord->parameters->priority;
        if (priority > 2) fldUpdatePriorityMinDistance(priority, maximumDistance(&work->position, &lbl_80347450->position));
        if (scptTskUpdateActor(work) == 0) {
            id = work->id & 0xFFFE;
            if (id == 0x3A6) {
                if (lbl_80347450->position.x > -3400.0f) break;
                if (lbl_80347450->position.z < -2200.0f) break;
            } else if (id == 0x3A4) {
                if (lbl_80347450->position.x < -3580.0f) break;
                if (lbl_80347450->position.z < -3400.0f) break;
            }
            actorDrawMotion(work);
        }
        current = work->mapRecord->parameters;
        flags = (s32)current->count > 4 ? current->flags : 0;
        if (flags & 4) task->unk20 = lbl_80311970.positionY > 160.0f ? -250.0f : -260.0f;
        else if (((s32)current->count > 3 ? current->priority : 0) == 0) {
            njCalcPoint(0, &work->position, &projected);
            task->unk20 = projected.z * 0.00390625f + -1010.0f;
        }
        break;
    case 2:
        if (flagEnabled(parameters->visibilityFlag)) showWork(task, work);
        break;
    case 0xFF:
        releaseWork(task, work, 1);
        break;
    }
    gfxPopClipZ();
}

/* NON_MATCHING: ground - pass 1: typed attachment/vector fields and state temporaries change allocation; pointer restoration and NaN-sensitive component inequality reviewed. */
void ground(UnkTask *task)
{
    fldGeneralWork *work = task->unk24;
    fldGeneralMapRecord *resource;
    fldGeneralCollisionObject *attachment;
    s32 id;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        fldActorLoadTextures(work);
        resource = work->mapRecord;
        if (resource != 0) {
            attachment = collisionFindObjectById(0xFFFF, (u16)resource->id);
            work->groundObject = attachment;
            if (attachment != 0) {
                attachment->position = &work->position;
                attachment->rotation = &work->rotation;
                collisionObjectSaveTransform(attachment);
            }
            if ((s32)resource->parameters->count > 0) {
                id = resource->parameters->parentCollisionId;
                work->parentCollisionObject = id >= 0 ? collisionFindObjectById(0xFFFF, (u16)id) : 0;
            }
        }
        task->unk19[0] = 1;
        break;
    case 1:
        attachment = work->groundObject;
        if (attachment != 0) {
            collisionObjectCommitTransformChanges(attachment);
            if (work->parentCollisionObject != 0) {
                collisionObjectRemapPointFromSavedTransform(&work->position, &work->position, work->parentCollisionObject);
                if (work->position.x != attachment->ownPosition.x ||
                    work->position.y != attachment->ownPosition.y ||
                    work->position.z != attachment->ownPosition.z) attachment->flags |= 1;
            }
        }
        if (work->modelObject != 0 && fldEnvUpdateActorVisibility(work) != 0) actorDrawMotion(work);
        break;
    default:
        resource = work->mapRecord;
        if (resource != 0) {
            attachment = collisionFindObjectById(0xFFFF, (u16)resource->id);
            if (attachment != 0) {
                if (attachment->position == &work->position) attachment->position = &attachment->ownPosition;
                if (attachment->rotation == &work->rotation) attachment->rotation = &attachment->ownRotation;
            }
        }
        fldActorReleaseTaskResources(task);
        break;
    }
}
