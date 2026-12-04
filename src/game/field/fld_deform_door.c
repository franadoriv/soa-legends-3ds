#include "game/field/fld_deform_door.h"

extern s32 deformStepFrequencyTrack(fldDeformDoorWork *);
extern s32 deformStepAmplitudeTrack(fldDeformDoorWork *);
extern void deformActorCreateDefaultWave(fldDeformDoorWork *);
extern void fldActorLoadTextures(fldDeformDoorWork *);
/* [V] 800D5210 returns its dispatch result; 801006C0 forwards the work
 * argument and returns 800D2924's result. Older units declare these void. */
extern s32 fldDispatchParameterBlocks(UnkTask *, deformActorParameterHandler *, s32);
extern s32 scptTskConsumeActorTaskRequest(fldDeformDoorWork *);
extern s32 fldEnvUpdateActorVisibility(fldDeformDoorWork *);
extern s32 mapUpdateObjectVisibility(fldDeformDoorWork *);
extern fldDoorEventRecordView *scptEventFindFirstRecord(u32, s32);
extern void modelOffsetUv(void *, s32, s32, s32);
extern void GXInvalidateVtxCache(void);
extern void actorDrawStaticModel(fldDeformDoorWork *);
extern void fldActorReleaseTaskResources(UnkTask *);
extern void njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njUnitMatrix(void *);
extern void njRotateXYZ(void *, s32, s32, s32);
extern void njCalcPoint(void *, fldDeformDoorVector3 *, fldDeformDoorVector3 *);
extern void njPopMatrixEx(void);
extern void colliderUpdateWorldShapes(fldDoorColliderView *);
extern deformActorParameterHandler lbl_802E0DF0[];

void deformv(UnkTask *task) {
    s32 initialRequest;
    s32 updateRequest;
    s32 initialFlags;
    s32 updateFlags;
    u8 initialState;
    fldDeformDoorWork *work;
    deformWork *deformationToRelease;
    deformActorTrackPrefix *initialAmplitudeTrack;
    deformActorTrackPrefix *activeFrequencyTrack;
    deformActorTrackPrefix *activeAmplitudeTrack;
    deformActorTrackPrefix *resumedFrequencyTrack;
    deformActorTrackPrefix *resumedAmplitudeTrack;
    deformActorTrackPrefix *initialFrequencyTrack;

    initialState = task->unk19[0];
    work = task->unk24;
    switch ((s32) initialState) {                        /* irregular */
    case 0xFE:
    case 0x0:
        fldActorLoadTextures(work);
        if ((fldDispatchParameterBlocks(task, lbl_802E0DF0, 5) == 0) && (work->deformation == 0)) {
            deformActorCreateDefaultWave(work);
        }
        initialRequest = scptTskConsumeActorTaskRequest(work);
        initialFlags = work->flags;
        if (initialFlags & 0x10000) {
            if ((u32) initialRequest == 1U) {
                initialFrequencyTrack = work->frequencyTrack;
                if ((initialFrequencyTrack != 0) && ((void *) work->deformation != 0)) {
                    work->flags = (s32) (initialFlags | 8);
                    work->deformation->frequency = (f32) initialFrequencyTrack->initialValue;
                    work->frequencyTrack = initialFrequencyTrack;
                    work->frequencyKeyframeIndex = 0;
                    work->frequencyStepsRemaining = (s32) initialFrequencyTrack->firstDuration;
                    work->frequencyTarget = (f32) initialFrequencyTrack->firstTarget;
                }
                initialAmplitudeTrack = work->amplitudeTrack;
                if ((initialAmplitudeTrack != 0) && ((void *) work->deformation != 0)) {
                    work->flags = (s32) (work->flags | 4);
                    work->deformation->amplitude = (f32) initialAmplitudeTrack->initialValue;
                    work->amplitudeTrack = initialAmplitudeTrack;
                    work->amplitudeKeyframeIndex = 0;
                    work->amplitudeStepsRemaining = (s32) initialAmplitudeTrack->firstDuration;
                    work->amplitudeTarget = (f32) initialAmplitudeTrack->firstTarget;
                }
            }
            task->unk19[0] = 2;
            return;
        }
        if (((void *) work->frequencyTrack != 0) || ((void *) work->amplitudeTrack != 0)) {
            if ((u32) initialRequest == 1U) {
                task->unk19[0] = 1;
                return;
            }
            task->unk19[0] = 3;
            return;
        }
        if ((u32) initialRequest == 2U) {
            task->unk19[0] = 3;
            return;
        }
        task->unk19[0] = 2;
        return;
    case 0x1:
        activeFrequencyTrack = work->frequencyTrack;
        if ((activeFrequencyTrack != 0) && ((void *) work->deformation != 0)) {
            work->flags = (s32) (work->flags | 8);
            work->deformation->frequency = (f32) activeFrequencyTrack->initialValue;
            work->frequencyTrack = activeFrequencyTrack;
            work->frequencyKeyframeIndex = 0;
            work->frequencyStepsRemaining = (s32) activeFrequencyTrack->firstDuration;
            work->frequencyTarget = (f32) activeFrequencyTrack->firstTarget;
        }
        activeAmplitudeTrack = work->amplitudeTrack;
        if ((activeAmplitudeTrack != 0) && ((void *) work->deformation != 0)) {
            work->flags = (s32) (work->flags | 4);
            work->deformation->amplitude = (f32) activeAmplitudeTrack->initialValue;
            work->amplitudeTrack = activeAmplitudeTrack;
            work->amplitudeKeyframeIndex = 0;
            work->amplitudeStepsRemaining = (s32) activeAmplitudeTrack->firstDuration;
            work->amplitudeTarget = (f32) activeAmplitudeTrack->firstTarget;
        }
        task->unk19[0] = 2;
        /* fallthrough */
    case 0x2:
        updateRequest = scptTskConsumeActorTaskRequest(work);
        updateFlags = work->flags;
        if (updateFlags & 0x10000) {
            if ((u32) updateRequest == 1U) {
                activeFrequencyTrack = work->frequencyTrack;
                if ((activeFrequencyTrack != 0) && ((void *) work->deformation != 0)) {
                    work->flags = (s32) (updateFlags | 8);
                    work->deformation->frequency = (f32) activeFrequencyTrack->initialValue;
                    work->frequencyTrack = activeFrequencyTrack;
                    work->frequencyKeyframeIndex = 0;
                    work->frequencyStepsRemaining = (s32) activeFrequencyTrack->firstDuration;
                    work->frequencyTarget = (f32) activeFrequencyTrack->firstTarget;
                }
                activeAmplitudeTrack = work->amplitudeTrack;
                if ((activeAmplitudeTrack != 0) && ((void *) work->deformation != 0)) {
                    work->flags = (s32) (work->flags | 4);
                    work->deformation->amplitude = (f32) activeAmplitudeTrack->initialValue;
                    work->amplitudeTrack = activeAmplitudeTrack;
                    work->amplitudeKeyframeIndex = 0;
                    work->amplitudeStepsRemaining = (s32) activeAmplitudeTrack->firstDuration;
                    work->amplitudeTarget = (f32) activeAmplitudeTrack->firstTarget;
                }
            } else if ((u32) updateRequest == 2U) {
                if (updateFlags & 8) {
                    work->deformation->frequency = (f32) work->baseFrequency;
                }
                if (work->flags & 4) {
                    work->deformation->amplitude = (f32) work->baseAmplitude;
                }
                work->flags = (s32) (work->flags & 0xFFFFFFF3);
            }
        } else if ((u32) updateRequest == 2U) {
            task->unk19[0] = 3;
            return;
        }
        if (fldEnvUpdateActorVisibility(work) != 0) {
            if (work->flags & 2) {
                deformWaveUpdate(work->deformation);
                if (work->flags & 8) {
                    deformStepFrequencyTrack(work);
                }
                if (work->flags & 4) {
                    deformStepAmplitudeTrack(work);
                }
            }
            if (work->flags & 1) {
                modelOffsetUv(work->model, (s32) work->uStep, (s32) work->vStep, (s32) work->uvAxisMode);
            }
            GXInvalidateVtxCache();
            actorDrawStaticModel(work);
        }
        return;
    case 0x3:
        if (scptTskConsumeActorTaskRequest(work) == 1) {
            resumedFrequencyTrack = work->frequencyTrack;
            if ((resumedFrequencyTrack != 0) && ((void *) work->deformation != 0)) {
                work->flags = (s32) (work->flags | 8);
                work->deformation->frequency = (f32) resumedFrequencyTrack->initialValue;
                work->frequencyTrack = resumedFrequencyTrack;
                work->frequencyKeyframeIndex = 0;
                work->frequencyStepsRemaining = (s32) resumedFrequencyTrack->firstDuration;
                work->frequencyTarget = (f32) resumedFrequencyTrack->firstTarget;
            }
            resumedAmplitudeTrack = work->amplitudeTrack;
            if ((resumedAmplitudeTrack != 0) && ((void *) work->deformation != 0)) {
                work->flags = (s32) (work->flags | 4);
                work->deformation->amplitude = (f32) resumedAmplitudeTrack->initialValue;
                work->amplitudeTrack = resumedAmplitudeTrack;
                work->amplitudeKeyframeIndex = 0;
                work->amplitudeStepsRemaining = (s32) resumedAmplitudeTrack->firstDuration;
                work->amplitudeTarget = (f32) resumedAmplitudeTrack->firstTarget;
            }
            task->unk19[0] = 2;
            if (fldEnvUpdateActorVisibility(work) != 0) {
                if (work->flags & 2) {
                    deformWaveUpdate(work->deformation);
                    if (work->flags & 8) {
                        deformStepFrequencyTrack(work);
                    }
                    if (work->flags & 4) {
                        deformStepAmplitudeTrack(work);
                    }
                }
                if (work->flags & 1) {
                    modelOffsetUv(work->model, (s32) work->uStep, (s32) work->vStep, (s32) work->uvAxisMode);
                }
                GXInvalidateVtxCache();
                actorDrawStaticModel(work);
                return;
            }
        }
        break;
    default:
        deformationToRelease = work->deformation;
        if (deformationToRelease != 0) {
            deformRelease(deformationToRelease);
            work->deformation = 0;
        }
        fldActorReleaseTaskResources(task);
        break;
    }
}

/* [V] Integer-to-float casts emit the two private conversion doubles.
 * The countdown decrement wraps as a 32-bit word before the signed test.
 * Both divisions are floating point; a zero duration retains the reference's
 * IEEE infinity/NaN behavior rather than introducing integer division. */
void door2(UnkTask *task) {
    fldDeformDoorVector3 rotatedOffset;
    fldDeformDoorVector3 localOffset;
    f32 slideFraction;
    f32 returnFraction;
    f32 slideDuration;
    s32 slideFramesRemaining;
    s32 returnFramesRemaining;
    u8 visibilityState;
    u8 dispatchState;
    fldDeformDoorWork *work;
    fldDoorColliderView *slidingCollider;
    fldDoorColliderView *returningCollider;
    fldDoorSlideSettings *settings;
    fldDoorEventRecordView *eventRecord;

    visibilityState = task->unk19[0];
    work = task->unk24;
    if ((visibilityState == 0) || (visibilityState == 5) || (mapUpdateObjectVisibility(work) != 0)) {
        settings = work->placement->settings;
        if ((u32) settings->wordCount >= 0xDU) {
            eventRecord = scptEventFindFirstRecord(2, settings->eventId);
            if (eventRecord == 0) {
                eventRecord = scptEventFindFirstRecord(2, -1);
            }
        } else {
            eventRecord = 0;
            settings = 0;
        }
        dispatchState = task->unk19[0];
        switch ((s32) dispatchState) {                  /* irregular */
        case 0xFE:
        case 0x0:
            fldActorLoadTextures(work);
            task->unk19[0] = 1;
            return;
        case 0x1:
            if ((eventRecord != 0) && ((u32) eventRecord->packedOrder == 0U)) {
                task->unk19[0] = 3;
                work->countdown = (s32) settings->slideDuration;
            }
            actorDrawStaticModel(work);
            return;
        case 0x2:
            if ((eventRecord != 0) && ((u32) eventRecord->packedOrder == 1U)) {
                task->unk19[0] = 4;
                work->countdown = (s32) settings->slideDuration;
            }
            actorDrawStaticModel(work);
            return;
        case 0x3:
            work->countdown = (s32) ((u32) work->countdown - 1U);
            slideFramesRemaining = work->countdown;
            if (slideFramesRemaining > 0) {
                slideDuration = (f32) settings->slideDuration;
                slideFraction = (slideDuration - (f32) slideFramesRemaining) / slideDuration;
                localOffset.x = (f32) settings->slideOffset.x * slideFraction;
                localOffset.y = (f32) settings->slideOffset.y * slideFraction;
                localOffset.z = (f32) settings->slideOffset.z * slideFraction;
            } else {
                localOffset.x = (f32) settings->slideOffset.x;
                localOffset.y = (f32) settings->slideOffset.y;
                localOffset.z = (f32) settings->slideOffset.z;
                task->unk19[0] = 2;
            }
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            njUnitMatrix(0);
            njRotateXYZ(0, work->rotation.x, work->rotation.y, work->rotation.z);
            njCalcPoint(0, &localOffset, &rotatedOffset);
            njPopMatrixEx();
            work->position.x = (f32) (work->placement->basePosition.x + rotatedOffset.x);
            work->position.y = (f32) (work->placement->basePosition.y + rotatedOffset.y);
            work->position.z = (f32) (work->placement->basePosition.z + rotatedOffset.z);
            slidingCollider = work->collision;
            if (slidingCollider != 0) {
                slidingCollider->position->x = work->position.x;
                work->collision->position->y = (f32) work->position.y;
                work->collision->position->z = (f32) work->position.z;
                colliderUpdateWorldShapes(work->collision);
                work->collision->flags = 0;
            }
            actorDrawStaticModel(work);
            return;
        case 0x4:
            work->countdown = (s32) ((u32) work->countdown - 1U);
            returnFramesRemaining = work->countdown;
            if (returnFramesRemaining > 0) {
                returnFraction = (f32) settings->slideDuration;
                returnFraction = (f32) returnFramesRemaining / returnFraction;
                localOffset.x = (f32) settings->slideOffset.x * returnFraction;
                localOffset.y = (f32) settings->slideOffset.y * returnFraction;
                localOffset.z = (f32) settings->slideOffset.z * returnFraction;
                njPushMatrixEx();
                fn_80286EE8();
                fn_8028B498();
                njUnitMatrix(0);
                njRotateXYZ(0, work->rotation.x, work->rotation.y, work->rotation.z);
                njCalcPoint(0, &localOffset, &rotatedOffset);
                njPopMatrixEx();
                work->position.x = (f32) (work->placement->basePosition.x + rotatedOffset.x);
                work->position.y = (f32) (work->placement->basePosition.y + rotatedOffset.y);
                work->position.z = (f32) (work->placement->basePosition.z + rotatedOffset.z);
            } else {
                work->position.x = (f32) work->placement->basePosition.x;
                work->position.y = (f32) work->placement->basePosition.y;
                work->position.z = (f32) work->placement->basePosition.z;
                task->unk19[0] = 1;
            }
            returningCollider = work->collision;
            if (returningCollider != 0) {
                returningCollider->position->x = work->position.x;
                work->collision->position->y = (f32) work->position.y;
                work->collision->position->z = (f32) work->position.z;
                colliderUpdateWorldShapes(work->collision);
                work->collision->flags = 0;
            }
            actorDrawStaticModel(work);
            return;
        default:
            fldActorReleaseTaskResources(task);
            break;
        }
    }
}
