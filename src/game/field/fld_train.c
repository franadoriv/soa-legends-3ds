/* UNIT_STATUS: Matching */
#include "game/field/fld_train.h"

typedef struct fldTrainSceneView { u32 previousSceneNumber; s32 sceneNumber; u8 sceneSuffix; } fldTrainSceneView;
typedef struct fldTrainAnimationFlagsView { u8 unk0[0xE8]; u32 animationFlags; } fldTrainAnimationFlagsView;
typedef struct fldTrainSavedState { f32 pathFrame; s32 waitFrames; f32 bobOffsetY; } fldTrainSavedState;

extern fldTrainWork *lbl_80347450;
extern UnkTask *lbl_8034749C;
extern fldTrainSceneView lbl_80311AC0;
extern fldTrainAnimationFlagsView lbl_80310B3C;
extern const f32 fldTrainBobConstants[2];
extern f32 fn_80291A5C(f32 value);
extern void njPushMatrixEx(void);
extern void njPopMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void motionSampleTranslationRotationAtFrame(fldTrainMotionView *motion, f32 frame, fldTrainVector *out, s32 mode);
extern void njUnitMatrix(void *matrix);
extern void njRotateY(void *matrix, s32 angle);
extern void njCalcPoint(void *matrix, fldTrainVector *source, fldTrainVector *out);
extern void vecAnglesFromDirection(fldTrainAngles *out, fldTrainVector *vector);
extern void fldActorLoadTextures(fldTrainWork *work);
extern void actorSetMotionByIndex(s32 mode, fldTrainWork *work, f32 frame);
extern fldTrainSavedState *mapFindOrAllocPersistentData(u16 id, u32 size);
extern s32 idmemWasNewAllocation(void);
extern s32 fldEnvUpdateActorVisibility(fldTrainWork *work);
extern fldTrainCollisionView *collisionFindObjectById(u16 slotId, u16 objectId);
extern void collisionObjectSaveTransform(fldTrainCollisionView *collision);
extern void collisionObjectCommitTransformChanges(fldTrainCollisionView *collision);
extern s32 memEqual(void *a, void *b, u32 size);
extern void actorDrawStaticModel(fldTrainWork *work);
extern void fldActorReleaseTaskResources(UnkTask *task);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);

#define selected_area(selected) do { \
    (selected) = 0; \
    if (lbl_80311AC0.sceneNumber == 0x6B) { \
        if ((s32)lbl_80311AC0.sceneSuffix == 0x64) (selected) = 1; \
    } else if (lbl_80311AC0.sceneNumber == 0xD1) { \
        if ((s32)lbl_80311AC0.sceneSuffix == 0x61) (selected) = 1; \
    } \
} while (0)

#define setup_collision(work) do { \
    fldTrainCollisionView *created; \
    if ((work)->record != 0) { \
        created = collisionFindObjectById(0xFFFF, (u16)(work)->record->objectId); \
        (work)->collisionObject = created; \
        if (created != 0) { \
            created->position = &(work)->position; \
            created->rotation = &(work)->rotation; \
            created->translationOffset = &(work)->translationOffset; \
            created->rotationOffset = &(work)->rotationOffset; \
            collisionObjectSaveTransform(created); \
        } \
    } \
} while (0)

#define compare_collision(collision) do { \
    if ((collision) != 0) { \
        if (memEqual((collision)->rotation, &(collision)->previousRotation, 12) == 0) (collision)->transformFlags |= 1; \
        if (memEqual((collision)->translationOffset, &(collision)->previousTranslationOffset, 12) == 0 || \
            memEqual((collision)->rotationOffset, &(collision)->previousRotationOffset, 12) == 0) (collision)->transformFlags |= 2; \
    } \
} while (0)

#define advance_frame(work) do { \
    if (lbl_80310B3C.animationFlags & 1) { \
        (work)->pathFrame += (work)->pathFrameStep; \
        if (0.0f <= (work)->pathFrameStep) { \
            if ((work)->pathFrame > (f32)(work)->pathCycleFrames) (work)->pathFrame -= (f32)(work)->pathCycleFrames; \
        } else if ((work)->pathFrame < 0.0f) (work)->pathFrame += (f32)(work)->pathCycleFrames; \
    } \
} while (0)

#define update_bob(work) do { \
    if (!(lbl_80310B3C.animationFlags & 1)) (work)->translationOffset.y += (work)->bobOffsetY; \
    else { \
        if ((work)->waitFrames <= 0) { \
            if ((work)->bobPhase == 0) { \
                (work)->bobPhase++; \
                (work)->bobOffsetY = 0.25f; \
                (work)->waitFrames = 5; \
            } else { \
                (work)->bobPhase = 0; \
                (work)->bobOffsetY = 0.2f; \
                (work)->waitFrames = 30; \
            } \
        } else (work)->waitFrames--; \
        (work)->translationOffset.y += (work)->bobOffsetY; \
        { \
            register f32 minimum; \
            f32 value = (work)->bobOffsetY; \
            if (0.2f < value) (work)->bobOffsetY = -0.25f; \
            else { \
                minimum = fldTrainBobConstants[0]; \
                if (minimum > value) (work)->bobOffsetY = 0.0f; \
                else if (0.0f < value) (work)->bobOffsetY = minimum; \
                else if (0.0f > value) (work)->bobOffsetY = 0.0f; \
            } \
        } \
    } \
} while (0)

#define save_work(work, task) do { \
    fldTrainSavedState *saved = mapFindOrAllocPersistentData((u16)(work)->record->objectId, 12); \
    saved->pathFrame = (work)->pathFrame; \
    saved->waitFrames = (work)->waitFrames; \
    saved->bobOffsetY = (work)->bobOffsetY; \
    fldActorReleaseTaskResources(task); \
} while (0)

#pragma dont_inline on

s32 fldTrainUpdateDistanceFade(fldTrainWork *work)
{
    s32 hidden = work->hiddenBySight;
    f32 distanceX, distanceY, distanceZ, distanceSquared;
    if (hidden == 0 && lbl_80347450 != 0) {
        distanceX = work->translationOffset.x - lbl_80347450->position.x;
        distanceY = work->translationOffset.y - lbl_80347450->position.y;
        distanceZ = work->translationOffset.z - lbl_80347450->position.z;
        distanceSquared = distanceZ * distanceZ + (distanceX * distanceX + distanceY * distanceY);
        if (12250000.0f < distanceSquared) { work->fadeOffset = -1.0f; hidden = 1; }
        else if (9000000.0f >= distanceSquared) work->fadeOffset = 0.0f;
        else work->fadeOffset = -(fn_80291A5C(distanceSquared) - 3000.0f) / 500.0f;
    }
    return hidden;
}

void fldTrainUpdateStagePathPose(fldTrainWork *work)
{
    fldTrainVector pathSample, directionSample;
    s32 segmentIndex;
    f32 segmentFrames;
    f32 sampleFrame;
    fldTrainMotionView *motion;
    sampleFrame = work->pathFrame;
    segmentFrames = work->segmentFrames;
    motion = work->motion;
    segmentIndex = (s32)(sampleFrame / segmentFrames);
    if (segmentIndex != 0) sampleFrame -= segmentFrames * segmentIndex;
    work->motionFrame = sampleFrame;
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    motionSampleTranslationRotationAtFrame(work->motion, work->motionFrame, &pathSample, 0);
    njUnitMatrix(0);
    njRotateY(0, -(segmentIndex << 13));
    njCalcPoint(0, &pathSample, &work->translationOffset);
    sampleFrame = work->pathFrame + work->headingFrameOffset;
    if (0.0f > work->headingFrameOffset && 0.0f > sampleFrame) sampleFrame += work->pathCycleFrames;
    segmentFrames = work->segmentFrames;
    motion = work->motion;
    segmentIndex = (s32)(sampleFrame / segmentFrames);
    if (segmentIndex != 0) sampleFrame -= segmentFrames * segmentIndex;
    motionSampleTranslationRotationAtFrame(motion, sampleFrame, &pathSample, 0);
    njUnitMatrix(0);
    njRotateY(0, -(segmentIndex << 13));
    njCalcPoint(0, &pathSample, &directionSample);
    njPopMatrixEx();
    directionSample.x -= work->translationOffset.x;
    directionSample.y = 0.0f;
    directionSample.z -= work->translationOffset.z;
    vecAnglesFromDirection(&work->rotation, &directionSample);
    work->rotation.y = -work->rotation.y & 0xFFFF;
}

void fldTrainUpdateRelativePathPose(fldTrainWork *work)
{
    fldTrainVector pathSample, directionSample;
    s32 segmentIndex;
    fldTrainWork *stageWork = lbl_8034749C->unk24;
    f32 segmentFrames;
    f32 sampleFrame;
    fldTrainMotionView *motion;
    sampleFrame = work->pathFrame;
    segmentFrames = work->segmentFrames;
    motion = work->motion;
    segmentIndex = (s32)(sampleFrame / segmentFrames);
    if (segmentIndex != 0) sampleFrame -= segmentFrames * segmentIndex;
    work->motionFrame = sampleFrame;
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    motionSampleTranslationRotationAtFrame(work->motion, work->motionFrame, &pathSample, 0);
    njUnitMatrix(0);
    njRotateY(0, -(segmentIndex << 13));
    njCalcPoint(0, &pathSample, &work->translationOffset);
    sampleFrame = work->pathFrame + work->headingFrameOffset;
    if (0.0f > work->headingFrameOffset && 0.0f > sampleFrame) sampleFrame += work->pathCycleFrames;
    segmentFrames = work->segmentFrames;
    motion = work->motion;
    segmentIndex = (s32)(sampleFrame / segmentFrames);
    if (segmentIndex != 0) sampleFrame -= segmentFrames * segmentIndex;
    motionSampleTranslationRotationAtFrame(motion, sampleFrame, &pathSample, 0);
    njUnitMatrix(0);
    njRotateY(0, -(segmentIndex << 13));
    njCalcPoint(0, &pathSample, &directionSample);
    njPopMatrixEx();
    directionSample.x -= work->translationOffset.x;
    directionSample.y -= work->translationOffset.y;
    directionSample.z -= work->translationOffset.z;
    vecAnglesFromDirection(&work->rotationOffset, &directionSample);
    work->rotation.y = stageWork->rotation.y;
    work->translationOffset.x -= stageWork->translationOffset.x;
    work->translationOffset.y -= stageWork->translationOffset.y;
    work->translationOffset.z -= stageWork->translationOffset.z;
}

void fldTrainInitPathState(fldTrainWork *work)
{
    fldTrainParameters *parameters;
    fldTrainSavedState *saved;
    s32 parameterValue, lastMotionFrame;
    f32 pathFrameStep;
    fldActorLoadTextures(work);
    work->translationOffset.x = work->translationOffset.y = work->translationOffset.z = 0.0f;
    work->bobOffsetY = 0.0f;
    work->useOffsetTransform = 1;
    parameters = work->record->parameters;
    parameterValue = parameters->count > 8 ? parameters->values[8] : 0;
    pathFrameStep = parameterValue / 100.0f;
    work->pathFrameStep = pathFrameStep;
    actorSetMotionByIndex(0, work, 0.0f);
    parameterValue = parameters->count > 9 ? parameters->values[9] : 0;
    if (0.0f > pathFrameStep) parameterValue = -parameterValue;
    work->headingFrameOffset = parameterValue / 100.0f;
    parameterValue = parameters->count > 10 ? parameters->values[10] : 0;
    work->pathFrame = parameterValue / 100.0f;
    parameterValue = parameters->count > 11 ? parameters->values[11] : 0;
    work->initialWaitFrames = parameterValue;
    work->waitFrames = parameterValue;
    if (work->motion != 0) {
        lastMotionFrame = work->motion->frameCount - 1;
        work->segmentFrames = lastMotionFrame;
        work->pathCycleFrames = lastMotionFrame << 3;
    }
    saved = mapFindOrAllocPersistentData((u16)work->record->objectId, 12);
    if (idmemWasNewAllocation() == 0) {
        work->pathFrame = saved->pathFrame;
        work->waitFrames = saved->waitFrames;
        work->bobOffsetY = saved->bobOffsetY;
    }
}

void trainPic(UnkTask *task)
{
    fldTrainWork *work = task->unk24;
    fldTrainCollisionView *collision;
    s32 hasTrainPath;
    fldEnvUpdateActorVisibility(work);
    switch (task->unk19[0]) {
    case 0: case 254:
        fldTrainInitPathState(work);
        if (work->motion != 0) {
            selected_area(hasTrainPath);
            if (hasTrainPath != 0) { task->unk19[0] = 1; break; }
        }
        task->unk19[0] = 3;
        break;
    case 1:
        if (lbl_8034749C->unk19[0] != 4) break;
        fldTrainUpdateRelativePathPose(work);
        setup_collision(work);
        task->unk19[0] = 2;
        break;
    case 2:
        if (work->collisionObject != 0) collisionObjectCommitTransformChanges(work->collisionObject);
        if (work->waitFrames <= 0) {
            fldTrainUpdateRelativePathPose(work);
            advance_frame(work);
            collision = work->collisionObject;
            compare_collision(collision);
        } else work->waitFrames--;
        fldTrainUpdateDistanceFade(work);
        actorDrawStaticModel(work);
        break;
    case 3:
        actorDrawStaticModel(work);
        break;
    default:
        save_work(work, task);
        break;
    }
}

void train(UnkTask *task)
{
    fldTrainWork *work = task->unk24;
    fldTrainCollisionView *collision;
    s32 hasTrainPath;
    fldEnvUpdateActorVisibility(work);
    switch (task->unk19[0]) {
    case 0: case 254:
        fldTrainInitPathState(work);
        if (work->motion != 0) {
            selected_area(hasTrainPath);
            if (hasTrainPath != 0) { task->unk19[0] = 1; break; }
        }
        task->unk19[0] = 3;
        break;
    case 1:
        if (lbl_8034749C->unk19[0] != 4) break;
        fldTrainUpdateRelativePathPose(work);
        setup_collision(work);
        task->unk19[0] = 2;
        break;
    case 2:
        if (work->collisionObject != 0) collisionObjectCommitTransformChanges(work->collisionObject);
        fldTrainUpdateRelativePathPose(work);
        advance_frame(work);
        update_bob(work);
        collision = work->collisionObject;
        compare_collision(collision);
        actorDrawStaticModel(work);
        break;
    case 3:
        actorDrawStaticModel(work);
        break;
    default:
        save_work(work, task);
        break;
    }
}

void Mtrain(UnkTask *task)
{
    fldTrainWork *work = task->unk24;
    fldTrainWork *stageWork;
    UnkTask *stageTask;
    fldTrainCollisionView *collision;
    s32 hasTrainPath;
    fldEnvUpdateActorVisibility(work);
    switch (task->unk19[0]) {
    case 0: case 254:
        fldTrainInitPathState(work);
        if (work->motion != 0) {
            selected_area(hasTrainPath);
            if (hasTrainPath != 0) {
                stageTask = lbl_8034749C;
                stageWork = stageTask->unk24;
                stageWork->record = work->record;
                stageWork->pathFrame = work->pathFrame;
                stageTask->unk19[0] = 3;
                task->unk19[0] = 1;
                break;
            }
        }
        task->unk19[0] = 3;
        break;
    case 1:
        if (lbl_8034749C->unk19[0] != 4) break;
        fldTrainUpdateRelativePathPose(work);
        setup_collision(work);
        task->unk19[0] = 2;
        break;
    case 2:
        if (work->collisionObject != 0) collisionObjectCommitTransformChanges(work->collisionObject);
        fldTrainUpdateRelativePathPose(work);
        advance_frame(work);
        update_bob(work);
        collision = work->collisionObject;
        compare_collision(collision);
        actorDrawStaticModel(work);
        break;
    case 3:
        actorDrawStaticModel(work);
        break;
    default:
        save_work(work, task);
        break;
    }
}

void fldTrainStageTask(UnkTask *task)
{
    fldTrainWork *work = task->unk24;
    fldTrainParameters *parameters;
    s32 hasTrainPath, parameterValue, lastMotionFrame;
    f32 pathFrameStep;
    switch (task->unk19[0]) {
    case 0: case 254:
        selected_area(hasTrainPath);
        if (hasTrainPath != 0) task->unk19[0] = 2;
        else task->unk19[0] = 1;
        break;
    case 1: case 2:
        break;
    case 3:
        if (lbl_80347450 == 0 || lbl_80347450->groundContact == 0) break;
        parameters = work->record->parameters;
        parameterValue = parameters->count > 8 ? parameters->values[8] : 0;
        pathFrameStep = parameterValue / 100.0f;
        work->pathFrameStep = pathFrameStep;
        actorSetMotionByIndex(0, work, 0.0f);
        parameterValue = parameters->count > 12 ? parameters->values[12] : 0;
        if (0.0f > pathFrameStep) parameterValue = -parameterValue;
        work->headingFrameOffset = parameterValue / 100.0f;
        if (work->motion != 0) {
            lastMotionFrame = work->motion->frameCount - 1;
            work->segmentFrames = lastMotionFrame;
            work->pathCycleFrames = lastMotionFrame << 3;
        }
        fldTrainUpdateStagePathPose(work);
        task->unk19[0] = 4;
        break;
    case 4:
        fldTrainUpdateStagePathPose(work);
        advance_frame(work);
        break;
    default:
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void stage0209(UnkTask *task) { fldTrainStageTask(task); }
void stage0107(UnkTask *task) { fldTrainStageTask(task); }

__declspec(section ".sdata2") const f32 fldTrainBobConstants[2] = {-0.2f, 0.0f};

#pragma dont_inline reset
