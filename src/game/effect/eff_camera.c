#include "game/effect/eff_camera.h"

extern void cameraSetTargetMotion(u16 objectId, u16 motionIndex, f32 motionSpeed);
extern void cameraSetPositionMotion(u16 objectId, u16 motionIndex, f32 motionSpeed);
extern void cameraBeginModeRequest(s32 mode);
extern void cameraRequestSavedState(void);
extern void mapReleaseTaskRecordAndCollider(UnkTask *task);
extern s32 scptTskInit(UnkTask *task);
extern s32 scptTskUpdateActor(effCameraWork *work);
extern void scptTskReleaseActor(effCameraWork *work);
extern effCameraWork *scptTskGetControlledActor(effCameraWork *work);

void eff_camera(UnkTask *task) {
    f32 motionSpeed;
    s32 motionCount;
    s32 availableMotionCount;
    u32 positionFrameCount;
    u32 targetFrameCount;
    u32 restoreDelayFrames;
    effCameraWork *controlledActor;
    effCameraWork *work;
    /* Indexed pointer locals retain the reference register allocation. */
    effCameraMotionTable *motionTables[2];
    effCameraParameters *parameters;
    effCameraMotion *motion;

    work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        work->unk26C = 1;
        work->playbackState = 0;
        work->cycleComplete = 0;
        scptTskInit(task);
        if (work->resource->parameters->wordCount < 10U) {
            task->unk19[0] = 4;
            return;
        }
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        scptTskUpdateActor(work);
        if (work->cycleComplete != 0) {
            /* The original ble skips the reset for unordered values. */
            if (work->framesRemaining > 0.0f) {
                cameraRequestSavedState();
                work->playbackState = 0;
                work->framesRemaining = 0.0f;
            }
            work->cycleComplete = 0;
        }
        break;
    case 2:
        scptTskUpdateActor(work);
        motionTables[1] = work->resource->motions;
        availableMotionCount = motionTables[1]->count;
        if ((availableMotionCount > 0 ? motionTables[1]->positionMotion : 0) == 0 ||
            (availableMotionCount > 1 ? motionTables[1]->targetMotion : 0) == 0) {
            task->unk19[0] = 1;
            return;
        }
        switch (work->playbackState) {
        case 0:
            controlledActor = scptTskGetControlledActor(work);
            motionSpeed = controlledActor->resource->parameters->motionSpeed;
            cameraBeginModeRequest(7);
            cameraSetPositionMotion(work->objectId, 0, motionSpeed);
            cameraSetTargetMotion(work->objectId, 1, motionSpeed);
            motionTables[0] = work->resource->motions;
            motionCount = motionTables[0]->count;
            if (motionCount > 0) {
                motion = motionTables[0]->positionMotion;
            } else {
                motion = 0;
            }
            positionFrameCount = motion->frameCount;
            if (motionCount > 1) {
                motion = motionTables[0]->targetMotion;
            } else {
                motion = 0;
            }
            targetFrameCount = motion->frameCount;
            parameters = controlledActor->resource->parameters;
            if ((s32) parameters->wordCount > 9) {
                restoreDelayFrames = parameters->restoreDelayFrames;
            } else {
                restoreDelayFrames = 0;
            }
            work->framesRemaining = (f32) restoreDelayFrames;
            work->framesRemaining += positionFrameCount > targetFrameCount ? (f32) positionFrameCount * motionSpeed :
                                            (f32) targetFrameCount * motionSpeed;
            work->playbackState = 1;
            break;
        case 1:
            work->framesRemaining = work->framesRemaining - 1.0f;
            /* [V] cror(eq, lt, eq) excludes unordered comparisons. */
            if (work->framesRemaining <= 0.0f) {
                cameraRequestSavedState();
                work->playbackState = 0;
                task->unk19[0] = 1;
                work->cycleComplete = 0;
            }
            break;
        }
        break;
    case 3:
    case 0xFF:
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        break;
    case 4:
        if (work->resource->parameters->wordCount >= 10U) {
            task->unk19[0] = 1;
        }
        break;
    }
}
