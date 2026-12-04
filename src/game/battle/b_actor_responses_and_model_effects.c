#include "game/battle/b_actor_responses_and_model_effects.h"
#include "game/memory.h"

typedef bModelEffectVec3 Vec;
typedef bResponseActorStatsView bResponseStats;
typedef bResponseActionWorkView bResponseWork;
typedef bModelEffectActorRenderView bEffectActorRender;
typedef bModelEffectOwnerWorkView bEffectActorWork;
typedef bModelEffectObject bEffectObject;
typedef bModelEffectPartMotionParams bEffectMotionParams;
typedef bModelEffectShrinkFadeWork bShrinkEffectWork;
typedef bModelEffectPartBounceWork bBounceEffectWork;
typedef bModelEffectTargetFadeParams bTargetFadeRequest;
typedef bModelEffectTargetFadeWork bFadeEffectWork;

extern UnkTask *lbl_80309700[12];
extern bResponseStats *lbl_80309DE4[12];
extern s16 *lbl_80302D48[];
extern s32 lbl_80347344;
extern s16 lbl_80347374;

extern void bActorSelectAndApproachOpponent(UnkTask *), bActorWaitInSavedIdleState(UnkTask *), bActorStepAwayFromOpponents(UnkTask *);
extern void bActorEnterIdleWait(UnkTask *), bActorPrepareIdleResultWait(UnkTask *), bActorPrepareCurrentActionReaction(UnkTask *);
extern void bActorMoveToNextGridCorner(UnkTask *), bActorResumeNeutralIdle(UnkTask *), bActorSelectAdjacentInteractionTarget(UnkTask *);
extern s32 bClassifyActorCurrentActionReaction(s16);
extern void bEffectSetDetachedPartState(s8, s16, s32), bEffectRemoveDetachedPart(s8, s16);
extern s32 bEffectRegisterDetachedPart(s8, s16);
extern s32 bPollActorActionReady(s32, u32), battleIsSlotActive(s8), bRetainMldFileId(s32);
extern void bActorAcquireResumeTarget(UnkTask *);
extern UnkTask *bActorGetTaskByIdOrDefault(s8), *bActorGetTargetTask(UnkTask *);
extern void bActorGetModelNodeWorldPosition(UnkTask *, void *);
extern s32 bAddGetMotMat(void *, void *, s32, u8);
extern void bFreeMldFileId(s32), bDelGetMotMatByNodeIndex(void *, void *, s32);
extern void vecCopy(void *, void *), transformPointByMatrix(void *, void *, void *);
extern void renderApplyFog(void *), disableFog(void);
extern void drawStateInitDefault(void *), drawStatePop(void *);
extern s32 drawStatePush(void *);
extern void *bFindModelNodeByPreorderIndex(void *, u32);
extern void modelSetHierarchyVisible(void *, u8), texSetTextureListIfNotEmpty(void *), drawTransformedObjectDegrees(bEffectObject *);
extern void drawObjectMotion(void *, void *, u8, f32);
extern void njPushMatrixEx(void), fn_80286EE8(void), fn_8028B498(void), njPopMatrixEx(void);
extern void njTranslate(void *, f32, f32, f32), njScale(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32), njRotateY(void *, s32);
extern void njUnitMatrix(f32 *);
extern f32 njUnitVector(Vec *);
extern s32 rand(void);

void bActorSelectActionResponse(UnkTask *task) {
    s16 actorSlot;
    s32 statusFlags;
    s32 responseKind;
    s16 attributes;
    bResponseStats *actorStats;
    bResponseWork *actionWork;

    actionWork = task->unk24;
    actorStats = actionWork->actorStats;
    actorSlot = actionWork->actorSlot;
    switch (task->unk19[0]) {
    case 0:
        if (bPollActorActionReady(actorSlot, 0x16) == 0) {
            break;
        }
        responseKind = bClassifyActorCurrentActionReaction(actorSlot);
        if (responseKind != 0) {
            switch (responseKind) {
            case 1:
                lbl_80309700[actorSlot]->unk0 = bActorPrepareCurrentActionReaction;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            case 2:
                lbl_80309700[actorSlot]->unk0 = bActorPrepareIdleResultWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            case 3:
                lbl_80309700[actorSlot]->unk0 = bActorWaitInSavedIdleState;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            case 4:
                lbl_80309700[actorSlot]->unk0 = bActorMoveToNextGridCorner;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            case 5:
                lbl_80309700[actorSlot]->unk0 = bActorResumeNeutralIdle;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
        } else {
            statusFlags = actorStats->statusFlags;
            if (statusFlags & 0x800) {
                lbl_80309700[actorSlot]->unk0 = bActorSelectAdjacentInteractionTarget;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            if (statusFlags & 0x6500) {
                lbl_80309700[actorSlot]->unk0 = bActorResumeNeutralIdle;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            if (((s32) lbl_80347344 == 0) && (actorSlot < 4)) {
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            if (((s32) lbl_80347344 == 2) && (actorSlot >= 4)) {
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            attributes = lbl_80309DE4[actorSlot]->attributes;
            if (!(attributes & 1)) {
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            if ((statusFlags & 1) && (attributes & 2)) {
                if (actorSlot <= 3) {
                    lbl_80309700[actorSlot]->unk0 = bActorStepAwayFromOpponents;
                    lbl_80309700[actorSlot]->unk19[0] = 0;
                    return;
                }
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            if ((attributes & 0x10) && (attributes & 2)) {
                if (actorSlot <= 3) {
                    lbl_80309700[actorSlot]->unk0 = bActorStepAwayFromOpponents;
                    lbl_80309700[actorSlot]->unk19[0] = 0;
                    return;
                }
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            if (attributes & 0x20) {
                lbl_80309700[actorSlot]->unk0 = bActorEnterIdleWait;
                lbl_80309700[actorSlot]->unk19[0] = 0;
                return;
            }
            lbl_80309700[actorSlot]->unk0 = bActorSelectAndApproachOpponent;
            lbl_80309700[actorSlot]->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: bActorSetOtherResumeTargetCallbacks - pass 1: callback cursor initialization has an extra address copy. */
void bActorSetOtherResumeTargetCallbacks(s32 excludedActorSlot) {
    register UnkTask **actorTaskCursor;
    s32 actorSlot;

    actorTaskCursor = lbl_80309700;
    actorSlot = 0;
    do {
        if ((actorSlot != excludedActorSlot) && (battleIsSlotActive(actorSlot) != 0)) {
            ((bResponseWork *)(*actorTaskCursor)->unk24)->savedCallback = bActorAcquireResumeTarget;
        }
        actorSlot += 1;
        actorTaskCursor += 1;
    } while (actorSlot < 0xC);
}

/* NON_MATCHING: bActorQueueOtherActionResponses - pass 1: callback cursor initialization and scheduling differ. */
void bActorQueueOtherActionResponses(s32 excludedActorSlot) {
    register UnkTask **actorTaskCursor;
    s32 actorSlot;

    actorTaskCursor = lbl_80309700;
    actorSlot = 0;
    do {
        if ((actorSlot != excludedActorSlot) && (battleIsSlotActive(actorSlot) != 0)) {
            ((bResponseWork *)(*actorTaskCursor)->unk24)->savedCallback = bActorSelectActionResponse;
            lbl_80347374 |= 1 << actorSlot;
        }
        actorSlot += 1;
        actorTaskCursor += 1;
    } while (actorSlot < 0xC);
}

void effShrinkFadeTask(UnkTask *task) {
    s16 elapsedFrames;
    u8 taskState;
    bShrinkEffectWork *effect;
    bEffectActorRender *actorRender;
    bEffectActorWork *ownerWork;
    bEffectMotionParams *params;
    void *modelNode;

    effect = task->unk24;
    taskState = task->unk19[0];
    params = effect->params;
    ownerWork = effect->owner->unk24;
    actorRender = ownerWork->render;
    switch ((s32) taskState) {
    case 0:
        bRetainMldFileId(1);
        if (effect->params->delayFrames != 0) {
            task->unk19[0] = 1;
        } else {
            task->unk19[0] = 2;
            break;
        }
        effect->elapsedFrames = 0;
        /* fallthrough */
    case 1:
        elapsedFrames = effect->elapsedFrames;
        if (elapsedFrames >= params->delayFrames) {
            effect->elapsedFrames = 0;
            task->unk19[0] = 2;
            bAddGetMotMat(effect->nodeMatrix, actorRender->modelRoot, 0, 0);
        } else {
            effect->elapsedFrames = (s16)(elapsedFrames + 1);
        }
        break;
    case 2:
        if ((void *) effect->object.modelNode != 0) {
            vecCopy(&ownerWork->position, &effect->object.position);
            effect->object.rotation.x = (s32) ownerWork->rotation.x;
            effect->object.rotation.y = (s32) ownerWork->rotation.y;
            effect->object.rotation.z = (s32) ownerWork->rotation.z;
            effect->motion = (void *) actorRender->motion;
            effect->motionFrame = (s16) actorRender->motionFrame;
            drawStateInitDefault(&effect->drawState);
            task->unk19[0] = 3U;
        } else {
            task->unk19[0] = 4U;
        }
        /* fallthrough */
    case 3:
        effect->object.scale.x = (f32) (effect->object.scale.x - 0.1f);
        effect->object.scale.y = (f32) ((0.05f * (f32) effect->elapsedFrames) + effect->object.scale.y);
        effect->object.scale.z = (f32) (effect->object.scale.z - 0.1f);
        effect->drawState.alphaOffset = (f32) -(0.1f * (f32) effect->elapsedFrames);
        effect->drawState.flags = (s32) (effect->drawState.flags | 0x800);
        effect->drawState.attributeOrMask = (s32) (effect->drawState.attributeOrMask | 0x800);
        if (effect->drawState.alphaOffset <= -1.0f) {
            effect->drawState.alphaOffset = -1.0f;
            effect->elapsedFrames = 0;
            task->unk19[0] = 4U;
        }
        effect->fogEnabled = (s32) actorRender->fogEnabled;
        effect->fogColor = (s32) actorRender->fogColor;
        effect->fogDistanceScale = (f32) actorRender->fogDistanceScale;
        if ((s32) effect->fogEnabled == 1) {
            renderApplyFog(effect->renderParameters);
        }
        effect->elapsedFrames = (s16) (effect->elapsedFrames + 1);
        drawStatePush(&effect->drawState);
        modelNode = effect->object.modelNode;
        if (modelNode != 0) {
            modelSetHierarchyVisible(modelNode, 1U);
            texSetTextureListIfNotEmpty(effect->object.textureList);
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            njTranslate(0, effect->object.position.x, effect->object.position.y, effect->object.position.z);
            njRotateXYZ(0, effect->object.rotation.x, effect->object.rotation.y, effect->object.rotation.z);
            njScale(0, effect->object.scale.x, effect->object.scale.y, effect->object.scale.z);
            drawObjectMotion(effect->object.modelNode, effect->motion, effect->object.drawMode, (f32) effect->motionFrame);
            njPopMatrixEx();
            modelSetHierarchyVisible(effect->object.modelNode, 0U);
        }
        drawStatePop(&effect->drawState);
        if ((s32) effect->fogEnabled == 1) {
            disableFog();
        }
        return;
    case 4:
        bFreeMldFileId(1);
        bDelGetMotMatByNodeIndex(effect->nodeMatrix, actorRender->modelRoot, 0);
        task->unk19[0] = 5U;
        return;
    case 5:
        task->unk18 = (u8) (task->unk18 | 0x40);
        break;
    }
}

/* NON_MATCHING: bEffectDetachedPartBounceTask - pass 1: saved-register allocation and model-loop scheduling differ. */
void bEffectDetachedPartBounceTask(UnkTask *task) {
    Vec launchDirection;
    Vec origin;
    f32 ownerZ;
    f32 ownerY;
    f32 ownerX;
    s16 otherPartIndex;
    s16 partIndex;
    s16 elapsedFrames;
    s32 partSlot;
    u8 taskState;
    s8 actorSlot;
    bEffectActorWork *actorWork;
    bEffectActorWork *ownerWork;
    bEffectObject *object;
    bEffectActorRender *actorRender;
    bEffectMotionParams *params;
    bBounceEffectWork *effect;
    s32 drawPart;

    drawPart = 0;
    effect = task->unk24;
    taskState = task->unk19[0];
    object = &effect->object;
    params = effect->params;
    ownerWork = effect->owner->unk24;
    actorRender = ownerWork->render;
    switch (taskState) {
    case 0:
        bRetainMldFileId(1);
        /* [V] The result-dependent state store is overwritten by the delayFrames
         * branch on both paths, as in E764-E794. */
        if (bEffectRegisterDetachedPart((s8) actorRender->actorSlot, effect->params->partIndex) == 0) {
            task->unk19[0] = 5U;
        }
        if (params->delayFrames != 0) {
            task->unk19[0] = 1U;
        } else {
            task->unk19[0] = 2U;
        }
        effect->elapsedFrames = 0;
        break;
    case 1:
        elapsedFrames = effect->elapsedFrames;
        if (elapsedFrames >= (s16) params->delayFrames) {
            task->unk19[0] = 2U;
            effect->elapsedFrames = 0;
            bAddGetMotMat(effect->nodeMatrix, actorRender->modelRoot, (s32) (u16) params->partIndex, 0U);
        } else {
            effect->elapsedFrames = (s16) (elapsedFrames + 1);
        }
        break;
    case 2:
        if ((void *) object->modelNode != 0) {
            origin.x = 0.0f;
            origin.y = 0.0f;
            origin.z = 0.0f;
            transformPointByMatrix(&origin, &object->position, effect->nodeMatrix);
            ownerX = ownerWork->position.x;
            origin.x = ownerX;
            ownerY = ownerWork->position.y;
            origin.y = ownerY;
            ownerZ = ownerWork->position.z;
            origin.z = ownerZ;
            launchDirection.x = object->position.x - ownerX;
            launchDirection.y = object->position.y - ownerY;
            launchDirection.z = object->position.z - ownerZ;
            njUnitVector(&launchDirection);
            effect->velocity.x = (f32) (launchDirection.x * effect->params->launchVelocityScale.x);
            effect->velocity.y = (f32) (launchDirection.y * effect->params->launchVelocityScale.y);
            effect->velocity.z = (f32) (launchDirection.z * effect->params->launchVelocityScale.z);
            vecCopy(&effect->velocity, &effect->bounceVelocity);
            object->rotation.x = (s32) (182.04445f * (360.0f * (0.000030517578f * (f32) rand())));
            object->rotation.y = (s32) (182.04445f * (360.0f * (0.000030517578f * (f32) rand())));
            object->rotation.z = (s32) (182.04445f * (360.0f * (0.000030517578f * (f32) rand())));
            effect->bounceCount = 0;
            drawStateInitDefault(&effect->drawState);
            effect->drawState.flags = (s32) (effect->drawState.flags | 0x800);
            effect->drawState.attributeOrMask = (s32) (effect->drawState.attributeOrMask | 0x1800);
            bEffectSetDetachedPartState((s8) actorRender->actorSlot, effect->params->partIndex, 1);
            task->unk19[0] = 3U;
        } else {
            task->unk19[0] = 5U;
        }
        /* [V] Even a null model falls through into the motion update. */
        /* fallthrough */
    case 3:
        drawPart = 1;
        object->rotation.x = (s32) (object->rotation.x + 0x71C);
        object->rotation.y = (s32) (object->rotation.y + 0x71C);
        object->rotation.z = (s32) (object->rotation.z + 0x71C);
        object->position.x = (f32) (object->position.x + effect->velocity.x);
        object->position.y = (f32) (object->position.y + effect->velocity.y);
        object->position.z = (f32) (object->position.z + effect->velocity.z);
        effect->velocity.y = (f32) (effect->velocity.y - 0.5f);
        if (object->position.y <= 0.0f) {
            object->position.y = 0.0f;
            effect->bounceCount = (s16) (effect->bounceCount + 1);
            effect->velocity.x = (f32) (0.8f * effect->bounceVelocity.x);
            effect->velocity.y = (f32) (0.8f * effect->bounceVelocity.y);
            effect->velocity.z = (f32) (0.8f * effect->bounceVelocity.z);
            vecCopy(&effect->velocity, &effect->bounceVelocity);
        }
        if ((s16) effect->bounceCount >= 2) {
            effect->drawState.alphaOffset = (f32) -(0.1f * (f32) effect->elapsedFrames);
            if (effect->drawState.alphaOffset <= -1.0f) {
                effect->drawState.alphaOffset = -1.0f;
                effect->elapsedFrames = 0;
                task->unk19[0] = 5U;
            }
            effect->fogEnabled = 1;
            effect->fogColor = 0xFF0000FF;
            effect->fogDistanceScale = (f32) (0.1f * (f32) effect->elapsedFrames);
            renderApplyFog(effect->renderParameters);
            effect->elapsedFrames = (s16) (effect->elapsedFrames + 1);
        }
        break;
    case 5:
        bFreeMldFileId(1);
        bDelGetMotMatByNodeIndex(effect->nodeMatrix, actorRender->modelRoot, (s32) (u16) params->partIndex);
        bEffectRemoveDetachedPart((s8) actorRender->actorSlot, effect->params->partIndex);
        task->unk19[0] = 6U;
        break;
    case 6:
        task->unk18 = (u8) (task->unk18 | 0x40);
        break;
    }
    if (drawPart == 1) {
        drawStatePush(&effect->drawState);
        if ((void *) object->modelNode != 0) {
            actorSlot = actorRender->actorSlot;
            partIndex = effect->params->partIndex;
            actorWork = bActorGetTaskByIdOrDefault((s8) actorSlot)->unk24;
            modelSetHierarchyVisible(bFindModelNodeByPreorderIndex(actorWork->render->modelRoot, (u32) (u16) partIndex), 1U);
            for (partSlot = 0; partSlot < actorWork->modelNodeCount; partSlot++) {
                otherPartIndex = lbl_80302D48[actorSlot][partSlot];
                if (otherPartIndex == 0) {
                    break;
                }
                if (otherPartIndex > partIndex) {
                    modelSetHierarchyVisible(bFindModelNodeByPreorderIndex(((bEffectActorWork *)bActorGetTaskByIdOrDefault(actorSlot)->unk24)->render->modelRoot, (u16)otherPartIndex), 0);
                }
            }
            texSetTextureListIfNotEmpty(object->textureList);
            drawTransformedObjectDegrees(object);
            modelSetHierarchyVisible(object->modelNode, 0U);
        }
        drawStatePop(&effect->drawState);
        disableFog();
    }
}

void bEffectTargetFadeSequenceTask(UnkTask *task) {
    UnkTask *targetTask;
    UnkTask *ownerTask;
    f32 *targetMatrix;
    s16 elapsedFrames;
    u8 taskState;
    bEffectActorWork *ownerWork;
    bFadeEffectWork *effect;
    bTargetFadeRequest *params;
    bEffectActorRender *actorRender;

    effect = task->unk24;
    ownerTask = effect->owner;
    params = effect->params;
    ownerWork = ownerTask->unk24;
    actorRender = ownerWork->render;
    targetTask = bActorGetTargetTask(ownerTask);
    effect->elapsedFrames = (s16) (effect->elapsedFrames + 1);
    taskState = task->unk19[0];
    switch (taskState) {
    case 0:
        vecCopy(&ownerWork->position, &effect->originalPosition);
        bActorGetModelNodeWorldPosition(targetTask, &effect->targetPosition);
        effect->elapsedFrames = 0;
        actorRender->motionFlags = (s32) (actorRender->motionFlags | 0x80000000);
        actorRender->actionFlags = (s32) (actorRender->actionFlags | 0x200);
        if (params->fadeOutStartFrame == 0) {
            task->unk19[0] = 4U;
        } else {
            task->unk19[0] = 1U;
        }
        effect->targetMatrix = fn_801E1C7C(0x40U);
        /* fallthrough */
    case 1:
        if ((s16) effect->elapsedFrames >= (s16) params->fadeOutStartFrame) {
            task->unk19[0] = 2U;
            return;
        }
        break;
    /* [V] These are fdivs reciprocals even when the signed time difference
     * is zero or negative; retain the target floating-point behavior. */
    case 2:
        actorRender->alphaOffset = (f32) (actorRender->alphaOffset - (1.0f / (f32) (params->fadeOutEndFrame - params->fadeOutStartFrame)));
        if (actorRender->alphaOffset <= -1.0f) {
            actorRender->alphaOffset = -1.0f;
            njUnitMatrix(effect->targetMatrix);
            actorRender->motionFlags = (s32) (actorRender->motionFlags | 0x40000000);
            njTranslate(effect->targetMatrix, effect->targetPosition.x, effect->targetPosition.y, effect->targetPosition.z);
            njRotateY(effect->targetMatrix, ownerWork->rotation.y);
            actorRender->drawMatrix = (f32 *) effect->targetMatrix;
            if ((s16) effect->elapsedFrames < (s16) params->targetHoldEndFrame) {
                task->unk19[0] = 3U;
                return;
            }
            task->unk19[0] = 4U;
            return;
        }
        break;
    case 3:
        if ((s16) effect->elapsedFrames >= (s16) params->targetHoldEndFrame) {
            task->unk19[0] = 4U;
            return;
        }
        break;
    case 4:
        actorRender->alphaOffset = (f32) (actorRender->alphaOffset + (1.0f / (f32) (params->targetFadeInEndFrame - params->fadeOutEndFrame)));
        if (actorRender->alphaOffset >= 0.0f) {
            actorRender->alphaOffset = 0.0f;
            if ((s16) effect->elapsedFrames < (s16) params->targetPauseEndFrame) {
                task->unk19[0] = 5U;
                return;
            }
            task->unk19[0] = 7U;
            return;
        }
        break;
    case 5:
        elapsedFrames = effect->elapsedFrames;
        if (elapsedFrames >= (s16) params->targetPauseEndFrame) {
            if (elapsedFrames >= (s32) (params->returnFadeOutStartFrame - 1)) {
                task->unk19[0] = 7U;
                return;
            }
            task->unk19[0] = 6U;
            return;
        }
        break;
    case 6:
        if ((s16) effect->elapsedFrames >= (s32) (params->returnFadeOutStartFrame - 1)) {
            task->unk19[0] = 7U;
            return;
        }
        break;
    case 7:
        actorRender->alphaOffset = (f32) (actorRender->alphaOffset - (1.0f / (f32) (params->returnFadeOutEndFrame - params->returnFadeOutStartFrame)));
        if (actorRender->alphaOffset <= -1.0f) {
            actorRender->alphaOffset = -1.0f;
            actorRender->drawMatrix = 0;
            actorRender->motionFlags = (s32) (actorRender->motionFlags & 0xBFFFFFFF);
            if ((s16) effect->elapsedFrames >= (s32) (params->returnFadeInStartFrame - 1)) {
                task->unk19[0] = 9U;
                return;
            }
            task->unk19[0] = 8U;
            return;
        }
        break;
    case 8:
        if ((s16) effect->elapsedFrames >= (s32) (params->returnFadeInStartFrame - 1)) {
            task->unk19[0] = 9U;
            return;
        }
        break;
    case 9:
        actorRender->alphaOffset = (f32) (actorRender->alphaOffset + (1.0f / (f32) (params->returnFadeInEndFrame - params->returnFadeInStartFrame)));
        if (actorRender->alphaOffset >= 0.0f) {
            actorRender->alphaOffset = 0.0f;
            task->unk19[0] = 0xAU;
            return;
        }
        break;
    case 10:
        actorRender->alphaOffset = 0.0f;
        actorRender->motionFlags = (s32) (actorRender->motionFlags & 0x7FFFFFFF);
        actorRender->actionFlags = (s32) (actorRender->actionFlags & 0xFFFFFDFF);
        targetMatrix = effect->targetMatrix;
        if (targetMatrix != 0) {
            memFree(targetMatrix);
            effect->targetMatrix = 0;
        }
        task->unk19[0] = 0xBU;
        return;
    case 11:
        task->unk18 = (u8) (task->unk18 | 0x40);
        break;
    }
}

/* [V] The private pool ends with a zero word after the 1.0f literal. */
__declspec(section ".sdata2") const f32 bActorResponsesPoolTail = 0.0f;
