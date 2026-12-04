#include "game/battle/b_effect_scene_tasks.h"

/* [V] Access widths, state fallthrough and offsets follow the reference unit.
 * [I] These accessors describe partial layouts, not recovered engine types. */
#define B(p, n) (*(u8 *)((u8 *)(p) + (n)))
#define C(p, n) (*(s8 *)((u8 *)(p) + (n)))
#define H(p, n) (*(s16 *)((u8 *)(p) + (n)))
#define UH(p, n) (*(u16 *)((u8 *)(p) + (n)))
#define W(p, n) (*(u32 *)((u8 *)(p) + (n)))
#define F(p, n) (*(f32 *)((u8 *)(p) + (n)))
#define P(p, n) (*(void **)((u8 *)(p) + (n)))
#define A(p, n) ((u8 *)(p) + (n))
#define T(p, n) (*(UnkTask **)((u8 *)(p) + (n)))
#define STATE(t) ((t)->unk19[0])
#define WORK(t) ((t)->unk24)
#define ACTOR(t) P(WORK(t), 0x4C)

extern u8 lbl_8030A10C[0x1D0];
extern u8 lbl_80309E5C[0x30];
extern UnkTask *lbl_80309E24[14];
extern u8 lbl_80302B38[12];
extern UnkTask *lbl_80347394;
extern u32 lbl_803472F4;
extern s16 lbl_80347378;

extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern s32 rand(void);
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern void bEffectCreatePlacementMatrix(s32, UnkTask *, s16, void *);
extern void bEffectFreePlacementMatrix(s32, UnkTask *, s16, void *);
extern void vecCopy(const void *, void *);
extern f32 vecDistance3D(const void *, const void *);
extern void vecAnglesFromPoints(void *, const void *, const void *);
extern void vecSetPolarXZ(f32, void *, s32);
extern s32 mldGetRecordMotion(void *, void *, s32, s16);
extern void drawStateInitDefault(void *);
extern void bEffectApplyDrawState(void *, f32, u32, void *);
extern s32 drawStatePush(void *);
extern void fn_80299040(void *);
extern void drawTransformedObjectMotion(void *, s32, void *, void *, f32);
extern void drawStatePop(s32);
extern void bActorGetTargetWorldPosition(UnkTask *, void *);
extern void transformPointByMatrix(void *, void *, void *);
extern s8 bActorGridGetIdAtPosition(void *, s32);
extern void drawLineColored(void *, void *, void *, void *);
extern void bEffectSpawnMovingObjectCopy(UnkTask *);
extern void bActorGetOriginalActionKey(UnkTask *, void *, void *);
extern s32 bActorGridContainsPosition(void *);
extern s32 isOnOpposingSide(u8, UnkTask *);
extern void bActorApplyActionWithTemporaryKey(UnkTask *, s16, s16, s32);
extern void bActorFlushPendingActionCompletion(void *);
extern s32 bEffectCheckRestoreAbort(void *, u8 *);
extern void bRetainMldFileId(s32);
extern s32 bFreeMldFileId(s32);
extern UnkTask *bActorGetTargetTask(UnkTask *);
extern void bActorGetModelNodeWorldPosition(UnkTask *, void *);
extern void bCameraSetSlot(s32, void *);
extern u8 bTrackAdvanceVec3Pair(void *);
extern void taskLocalToWorldPoint(void *, void *, UnkTask *);
extern void bActorCalcSceneLineNodeOffsetPosition(void *, void *, UnkTask *);
extern void bCameraApplyActorProximityFade(s8, s32);
extern void bCameraResetActorFadeById(s16, s32);
extern void bActorClearBusyIfFeedbackIdle(s16);
extern void bCameraUnregisterSlot(s32, void *);
extern s32 bSceneControlGetPauseState(s16);
extern void *bSceneControlGetParams(s16);
extern s32 bSceneControlIsSlotFree(s16);
extern void bSceneControlSetPauseState(s16, s32);
extern void bSceneControlRegisterSlot(s16, void *, UnkTask *);
extern void bLightApplySceneControl(void *);
extern f32 njSin(s32);
extern void bSceneControlReleaseTaskSlot(UnkTask *);
extern s32 fn_800154BC(UnkTask *);
extern s32 bActorGridAreaOrSideContainsId(UnkTask *, s32, s32, s16, s16, s16);
extern void bCameraClearActorFadeOutsideList(void *);
extern void bActorClearFadeFlagByIdList(void *, s32, s8);
extern UnkTask *bActorGetTaskByIdOrDefault(u8);
extern void bCommandDispatchAllForAction(UnkTask *, s16, s16, void *);
extern void bCommandDispatchActionRanges(UnkTask *, s16, s16, void *, void *);
extern void bActorRecordTargetResult(void *, u8);
extern void bActorDispatchPendingActionFeedback(UnkTask *);

const f32 bEffectHitOrigin[4] = {0.0f, 0.0f, 0.0f, 0.0f};

static inline void finish(UnkTask *task)
{
    task->unk18 |= 0x40;
    W(lbl_8030A10C, 0x1C4)--;
}

static inline void wait_state(UnkTask *task, u8 value)
{
    s32 state;
    if (STATE(task) != 1) {
        W(lbl_8030A10C, 0x1CC) |= 0x10;
    }
    if ((W(lbl_8030A10C, 0x1CC) & 0x80) &&
        !(W(lbl_8030A10C, 0x1CC) & 0x20)) {
        state = STATE(task);
        switch (state) {
        case 1: STATE(task) = value; break;
        }
    }
}

void bEffectHandModelTask(UnkTask *task)
{
    bEffectHandModelTaskWork *work = task->unk24;
    bEffectHandModelState *state = work->state;
    void *actor = ACTOR(state->owner);
    bEffectControlVec3 modelWorldPosition, referencePosition;
    u8 drawState[0x24];
    u8 modelLineColor[4], originLineColor[4];
    s8 gridActorId;
    u8 savedDrawMode;
    f32 targetDistance;

    switch (STATE(task)) {
    case 0:
        STATE(task) = 1;
    case 1:
        bEffectCreatePlacementMatrix(2, state->owner, H(state->request, 0x16), &state->placementMatrix);
        STATE(task) = 2;
        break;
    case 2:
        if (state->frame < H(state->request, 0x14)) break;
        STATE(task) = 3;
        if (state->placementMatrix != 0) {
            state->originMatrix = fn_801E1C7C(0x40);
            if (state->originMatrix != 0) memcpy(state->originMatrix, state->placementMatrix, 0x40);
        }
        work->rotationX = (s32)(182.04445f * F(state->request, 0x28));
        work->rotationY = (s32)(182.04445f * F(state->request, 0x2C));
        work->rotationZ = (s32)(182.04445f * F(state->request, 0x30));
        work->scaleX = 1.0f; work->scaleY = 1.0f; work->scaleZ = 1.0f;
        vecCopy(A(state->request, 0x1C), &work->positionX);
        mldGetRecordMotion(P(work->resource, 8), &work->motion, 0, work->modelRecordIndex);
    case 3: case 4: case 5: case 6:
        if (state->frame == H(state->request, 0x50)) W(actor, 0xEC) |= 0x20000000;
        switch (H(state->request, 0x52)) {
        case 1: W(actor, 0x1EC) |= 0x80000000; break;
        case 2: W(actor, 0x1EC) |= 0x40000000; break;
        }
        if (work->motion != 0) {
            state->motionFrame += 1.0f;
            if (state->motionFrame >= (f32)W(work->motion, 4) - 1.0f) state->motionFrame = 0.0f;
        }
        switch (STATE(task)) {
        case 3:
            work->positionX += F(state->request, 0x34);
            work->positionY += F(state->request, 0x38);
            work->positionZ += F(state->request, 0x3C);
            break;
        case 4:
            work->positionX -= F(state->request, 0x34);
            work->positionY -= F(state->request, 0x38);
            work->positionZ -= F(state->request, 0x3C);
            state->outboundFrames--;
            if (state->outboundFrames <= 1) {
                W(actor, 0xEC) &= ~0x20000000;
                STATE(task) = 6;
            }
            break;
        case 5:
            if (H(state->request, 0x4C) == H(state->request, 0x4E) ||
                (H(state->request, 0x4E) > state->frame && H(state->request, 0x4C) <= state->frame)) {
                work->rotationX += (s32)(182.04445f * F(state->request, 0x40));
                work->rotationY += (s32)(182.04445f * F(state->request, 0x44));
                work->rotationZ += (s32)(182.04445f * F(state->request, 0x48));
            }
            state->holdFrames--;
            if (state->holdFrames <= 0) {
                if (state->frame >= H(state->request, 0x50)) STATE(task) = 4;
                else state->holdFrames = 0;
            }
            break;
        case 6:
            STATE(task) = 7;
            switch (H(state->request, 0x52)) {
            case 1: W(actor, 0x1EC) &= ~0x80000000; break;
            case 2: W(actor, 0x1EC) &= ~0x40000000; break;
            }
            break;
        }
        drawStateInitDefault(drawState);
        savedDrawMode = work->drawMode;
        bEffectApplyDrawState(drawState, 1.0f, W(state->request, 0x10), &work->drawMode);
        if (drawStatePush(drawState) != 0) {
            fn_80299040(work->textureList);
            drawTransformedObjectMotion(work, -1, state->originMatrix, work->motion, state->motionFrame);
            drawStatePop(0);
        }
        work->drawMode = savedDrawMode;
        if (STATE(task) == 3) {
            bActorGetTargetWorldPosition(state->owner, &referencePosition);
            transformPointByMatrix(&work->positionX, &modelWorldPosition, state->originMatrix);
            gridActorId = bActorGridGetIdAtPosition(&modelWorldPosition, 0);
            targetDistance = vecDistance3D(A(WORK(state->owner), 0x1C), &referencePosition);
            modelWorldPosition.y = 0.0f;
            if (targetDistance < vecDistance3D(A(WORK(state->owner), 0x1C), &modelWorldPosition) || gridActorId == C(actor, 4)) {
                state->holdFrames = 30;
                STATE(task) = 5;
            }
            state->outboundFrames++;
        }
        transformPointByMatrix(&work->positionX, &modelWorldPosition, state->originMatrix);
        transformPointByMatrix(A(state->request, 0x1C), &referencePosition, state->placementMatrix);
        modelLineColor[0] = 255; modelLineColor[1] = 0; modelLineColor[2] = 0; modelLineColor[3] = 0;
        originLineColor[0] = 0; originLineColor[1] = 0; originLineColor[2] = 0; originLineColor[3] = 0;
        drawLineColored(&modelWorldPosition, &referencePosition, modelLineColor, originLineColor);
        if (H(state->request, 0x54) != 0 && state->trailFrame % H(state->request, 0x54) == 0) bEffectSpawnMovingObjectCopy(task);
        state->trailFrame++;
        break;
    case 7:
        if (state->originMatrix != 0) memFree(state->originMatrix);
        bEffectFreePlacementMatrix(2, state->owner, H(state->request, 0x16), &state->placementMatrix);
        memFree(state);
        finish(task);
        return;
    }
    state->frame++;
}

void bEffectExpandingHitTask(UnkTask *task)
{
    bEffectExpandingHitTaskWork *work = task->unk24;
    void *actor = ACTOR(work->owner);
    s16 actorIndex, hitIndex;
    UnkTask *otherTask;
    void *otherActor;
    bEffectControlVec3 origin;
    f32 radiusStep;

    switch (STATE(task)) {
    case 0:
        W(actor, 0xEC) |= 0x80000;
        W(actor, 0xEC) |= 0x40000;
        bActorGetOriginalActionKey(work->owner, &work->actionKind, &work->actionSubtype);
        for (actorIndex = 0; actorIndex < 14; actorIndex++) work->hitActorIds[actorIndex] = -1;
        STATE(task) = 1;
    case 1:
        if (work->frame < H(work->request, 0x10)) break;
        radiusStep = F(work->request, 0x18);
        if (!radiusStep) work->radius = 202.5f;
        STATE(task) = 2;
    case 2:
        work->radius += F(work->request, 0x18);
        work->boundaryPositionX = work->radius;
        if (bActorGridContainsPosition(&work->boundaryPositionX) == 0) {
            work->radius *= 1.5f;
            STATE(task) = 250;
        }
        for (actorIndex = 0; actorIndex < 12; actorIndex++) {
            otherTask = lbl_80309E24[actorIndex];
            if (otherTask == 0) continue;
            origin = *(const bEffectControlVec3 *)bEffectHitOrigin;
            otherActor = ACTOR(otherTask);
            if (isOnOpposingSide(B(otherActor, 0), work->owner) == 0) continue;
            if (!(vecDistance3D(&origin, A(WORK(otherTask), 0x1C)) < work->radius)) continue;
            for (hitIndex = 0; hitIndex < 12; hitIndex++) {
                if (work->hitActorIds[hitIndex] < 0) {
                    work->hitActorIds[hitIndex] = B(otherActor, 0);
                    B(actor, 0x5A) = B(otherActor, 0);
                    W(actor, 0xEC) |= 0x80;
                    bActorApplyActionWithTemporaryKey(work->owner, work->actionKind, work->actionSubtype, (W(work->request, 0x14) >> 31) ^ 1);
                    W(actor, 0xEC) &= ~0x80;
                    break;
                }
                if (work->hitActorIds[hitIndex] == C(otherActor, 0)) break;
            }
        }
        break;
    case 3:
        if (W(lbl_8030A10C, 0x1CC) & 0x20) {
            STATE(task) = 1;
            work->frame = H(work->request, 0x10);
        }
        break;
    case 250:
        bActorFlushPendingActionCompletion(actor);
        finish(task);
        return;
    }
    work->frame++;
    if (H(work->request, 6) & 0x2000) {
        s32 state = STATE(task);
        if (state != 1) {
            W(lbl_8030A10C, 0x1CC) |= 0x10;
        }
        if ((W(lbl_8030A10C, 0x1CC) & 0x80) &&
            !(W(lbl_8030A10C, 0x1CC) & 0x20)) {
            state = STATE(task);
            switch (state) {
            case 1: STATE(task) = 3; break;
            }
        }
    }
}

#define COPY_OFFSET(w, actor, v) do { \
    F(w, 0x7C) = (v).x - F(WORK(actor), 0x1C); \
    F(w, 0x80) = (v).y - F(WORK(actor), 0x20); \
    F(w, 0x84) = (v).z - F(WORK(actor), 0x24); \
} while (0)

/* NON_MATCHING: bEffectMotionCameraTask - Random-index shaping, zero caching and the defined variable-shift guard differ after typed-record and source-shape probes; both resource failures and all cleanup paths are preserved. */
void bEffectMotionCameraTask(UnkTask *task)
{
    bEffectMotionCameraTaskWork *work = task->unk24;
    bEffectMotionCameraState *state = work->state;
    bEffectControlVec3 referencePosition, targetNodePosition;
    s16 motionIndex;
    s16 trackStatus;

    switch (STATE(task)) {
    case 0:
        if ((lbl_80347394 != 0 && (W(WORK(lbl_80347394), 0x3C) & 0x80)) ||
            (lbl_803472F4 & 0x40000000)) {
            STATE(task) = 4;
            return;
        }
        bRetainMldFileId(W(state->request, 8));
        W(task->unk24, 0x50) = W(state->request, 8);
        W(task->unk24, 0x54) = -1;
        STATE(task) = 1;
        switch (W(state->request, 8)) {
        case 7700000: H(state->request, 6) |= 0x2000; break;
        }
    case 1:
        if (state->frame < H(state->request, 0x14)) break;
        if (H(state->request, 0x1A) != 0) motionIndex = (s16)(rand() % H(state->request, 0x1A));
        else motionIndex = 0;
        motionIndex *= 2;
        if (mldGetRecordMotion(P(work->resource, 8), &state->eyeTrack, motionIndex, 0) == 0) {
            STATE(task) = 250;
            return;
        }
        if (mldGetRecordMotion(P(work->resource, 8), &state->targetTrack, motionIndex + 1, 0) == 0) {
            STATE(task) = 250;
            return;
        }
        state->trackSpeed = 1.0f;
        switch (H(state->request, 0x18)) {
        case 1:
            bActorGetTargetWorldPosition(state->owner, &referencePosition);
            COPY_OFFSET(state, state->owner, referencePosition);
        case 0:
            state->relativeActor = state->owner;
            break;
        case 3:
            state->relativeActor = bActorGetTargetTask(state->owner);
            break;
        case 2: case 6:
            state->relativeActor = 0;
            break;
        case 4:
            state->relativeActor = state->owner;
            bActorGetModelNodeWorldPosition(state->owner, &referencePosition);
            COPY_OFFSET(state, state->owner, referencePosition);
            break;
        case 5:
            bActorGetTargetWorldPosition(state->owner, &referencePosition);
            COPY_OFFSET(state, state->owner, referencePosition);
            state->relativeActor = bActorGetTargetTask(state->owner);
            bActorGetModelNodeWorldPosition(state->relativeActor, &targetNodePosition);
            state->offsetY += targetNodePosition.y;
            state->relativeActor = state->owner;
            break;
        }
        switch (H(state->request, 0x18)) {
        case 1: case 3: case 5:
            state->focusActorId = C(ACTOR(bActorGetTargetTask(state->owner)), 0);
            break;
        case 0: case 4: case 6:
            state->focusActorId = C(ACTOR(state->owner), 0);
            break;
        case 2:
            state->focusActorId = -1;
            break;
        }
        STATE(task) = 3;
        bCameraSetSlot(1, state);
    case 3:
        trackStatus = bTrackAdvanceVec3Pair(&state->eyeTrack);
        if (trackStatus == 1) {
            if (!(W(state->request, 0x10) & 0x08000000)) {
                state->trackTime = 0.0f;
                state->eyeCursor = state->targetCursor = 0;
                trackStatus = bTrackAdvanceVec3Pair(&state->eyeTrack);
            } else if (H(state->request, 0x14) >= H(state->request, 0x16)) {
                STATE(task) = 250;
                return;
            }
        }
        if (H(state->request, 0x14) < H(state->request, 0x16) &&
            state->frame >= H(state->request, 0x16)) {
            STATE(task) = 250;
            return;
        }
        if (trackStatus != 1) {
            if (state->relativeActor != 0) {
                taskLocalToWorldPoint(&state->localEye, &state->eyeX, state->relativeActor);
                taskLocalToWorldPoint(&state->localTarget, &state->targetX, state->relativeActor);
                state->eyeX += state->offsetX; state->targetX += state->offsetX;
                state->eyeY += state->offsetY; state->targetY += state->offsetY;
                state->eyeZ += state->offsetZ; state->targetZ += state->offsetZ;
            } else {
                vecCopy(&state->localEye, &state->eyeX);
                vecCopy(&state->localTarget, &state->targetX);
                state->eyeY += F(WORK(state->owner), 0x20);
                state->targetY += F(WORK(state->owner), 0x20);
            }
            vecAnglesFromPoints(&state->angles, &state->targetX, &state->eyeX);
        }
        if (!(W(lbl_8030A10C, 0x6C) & 0x20000)) {
            bCameraApplyActorProximityFade((s8)state->focusActorId, -1);
            bCameraResetActorFadeById(state->focusActorId, 0);
            if (W(state->request, 0x10) & 0x20) {
                switch (H(state->request, 0x18)) {
                case 0: case 4: case 6:
                    F(ACTOR(state->owner), 0x164) = 0.0f;
                    break;
                case 1: case 3: case 5:
                    F(ACTOR(bActorGetTargetTask(state->owner)), 0x164) = 0.0f;
                    break;
                case 2: break;
                }
            }
        }
        break;
    case 249: case 250:
        STATE(task) = 5;
    case 5:
        if (lbl_80347394 == 0) bActorClearBusyIfFeedbackIdle(C(ACTOR(state->owner), 0));
        bFreeMldFileId(W(state->request, 8));
        bCameraUnregisterSlot(1, state);
        memFree(state);
        finish(task);
        return;
    case 4:
        memFree(state);
        finish(task);
        return;
    }
    state->frame++;
    if (state->frame < H(state->request, 0x16) && lbl_80347394 == 0) {
        /* [V] slw uses the low six shift bits; counts >=32 produce zero. */
        u32 shift = (u32)C(ACTOR(state->owner), 0) & 63;
        lbl_80347378 |= shift < 32 ? 1U << shift : 0;
    }
    bEffectCheckRestoreAbort(state->request, &STATE(task));
}

#define CAMERA_STEPS(w, base, n, a, b, c, mode0, mode1, mode2) do { \
    bLightInitVectorRamp(base, (f32 *)&(w)->ambientRedStep, (f32 *)&(w)->ambientRed, a, n, mode0); \
    bLightInitVectorRamp(base, (f32 *)&(w)->diffuseRedStep, (f32 *)&(w)->diffuseRed, b, n, mode1); \
    bLightInitVectorRamp(base, (f32 *)&(w)->directionXStep, (f32 *)&(w)->directionX, c, n, mode2); \
} while (0)

#define CAMERA_ADD(w) do { \
    (w)->diffuseRed += (w)->diffuseRedStep; (w)->ambientRed += (w)->ambientRedStep; (w)->directionX += (w)->directionXStep; \
    (w)->diffuseGreen += (w)->diffuseGreenStep; (w)->ambientGreen += (w)->ambientGreenStep; (w)->directionY += (w)->directionYStep; \
    (w)->diffuseBlue += (w)->diffuseBlueStep; (w)->ambientBlue += (w)->ambientBlueStep; (w)->directionZ += (w)->directionZStep; \
} while (0)

#define CAMERA_SET(w) do { \
    (w)->diffuseRed = F((w)->request, 0x20); (w)->ambientRed = F((w)->request, 0x2C); (w)->directionX = (w)->defaultDirectionX; \
    (w)->diffuseGreen = F((w)->request, 0x24); (w)->ambientGreen = F((w)->request, 0x30); (w)->directionY = (w)->defaultDirectionY; \
    (w)->diffuseBlue = F((w)->request, 0x28); (w)->ambientBlue = F((w)->request, 0x34); (w)->directionZ = (w)->defaultDirectionZ; \
} while (0)

static inline void set_vector(bEffectControlVec3 *value)
{
    value->x = -1.16f;
    value->y = -0.23f;
    value->z = -0.71f;
}

void bEffectStageLightTask(UnkTask *task)
{
    bEffectStageLightTaskWork *work = task->unk24;
    s16 slotId = H(work->request, 0x1C);
    void *lightParams;
    f32 colorWave;
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(1);
        STATE(task) = 1;
    case 1:
        if (work->frame < H(work->request, 0x14)) break;
        if (slotId == 0) {
            work->savedPauseState = bSceneControlGetPauseState(slotId);
            switch (work->savedPauseState) { case 1: work->savedPauseState = 0; break; }
            lightParams = bSceneControlGetParams(slotId);
            vecCopy(A(lightParams, 0x3C), &work->savedAmbient);
            vecCopy(A(lightParams, 0x30), &work->savedDiffuse);
            vecCopy(A(lightParams, 0xC), &work->savedDirection);
            set_vector((bEffectControlVec3 *)&work->defaultDirectionX);
            W(lbl_80309E5C, 8) |= 0x02000000;
        }
        if (bSceneControlIsSlotFree(slotId) == 0) {
            if (slotId == 0) {
                work->restorePauseState = 1;
                bSceneControlSetPauseState(slotId, 1);
                lightParams = bSceneControlGetParams(slotId);
                if (H(work->request, 0x18) != 0) {
                    CAMERA_STEPS(work, lightParams, H(work->request, 0x18), (f32 *)A(work->request, 0x2C), (f32 *)A(work->request, 0x20), (f32 *)&work->defaultDirectionX, 0, 1, 2);
                } else { CAMERA_SET(work); }
            } else {
                STATE(task) = 250;
                return;
            }
        } else {
            work->restorePauseState = 0;
            bSceneControlRegisterSlot(slotId, &work->controlType, task);
            if (H(work->request, 0x18) != 0) {
                CAMERA_STEPS(work, 0, H(work->request, 0x18), (f32 *)A(work->request, 0x2C), (f32 *)A(work->request, 0x20), (f32 *)&work->defaultDirectionX, 0, 1, 2);
            } else { CAMERA_SET(work); }
        }
        STATE(task) = 3;
        break;
    case 3:
        if (work->frame < H(work->request, 0x14) + H(work->request, 0x18)) { CAMERA_ADD(work); }
        if (work->frame >= H(work->request, 0x16) + H(work->request, 0x1A)) STATE(task) = 250;
        else if (work->frame == H(work->request, 0x16)) {
            if (H(work->request, 0x1A) != 0) {
                lightParams = bSceneControlGetParams(slotId);
                if (bSceneControlIsSlotFree(slotId) == 0) {
                    CAMERA_STEPS(work, lightParams, H(work->request, 0x1A), (f32 *)&work->savedAmbient, (f32 *)&work->savedDiffuse, (f32 *)&work->savedDirection, 4, 4, 4);
                } else {
                    CAMERA_STEPS(work, 0, H(work->request, 0x1A), (f32 *)A(work->request, 0x2C), (f32 *)A(work->request, 0x20), (f32 *)&work->defaultDirectionX, 4, 4, 4);
                }
            } else STATE(task) = 250;
        } else if (work->frame > H(work->request, 0x16)) { CAMERA_ADD(work); }
        work->controlFlags = 0;
        work->controlType = 4;
        work->controlSlotId = H(work->request, 0x1C);
        vecCopy(&work->ambientRed, &work->controlAmbientRed);
        vecCopy(&work->diffuseRed, &work->controlDiffuseRed);
        vecCopy(&work->directionX, &work->controlDirection);
        if (H(work->request, 0x44) != 0) {
            if (work->activeFrame % H(work->request, 0x44) == 0) work->controlFlags |= 0x40000000;
        } else work->controlFlags |= 0x40000000;
        if (work->frame < H(work->request, 0x16) &&
            work->frame >= H(work->request, 0x38) && work->frame < H(work->request, 0x3A)) {
            colorWave = F(work->request, 0x3C) * njSin((s32)(182.04445f * (H(work->request, 0x42) + work->activeFrame * H(work->request, 0x40))));
            work->controlAmbientRed += colorWave; work->controlAmbientGreen += colorWave; work->controlAmbientBlue += colorWave;
            work->controlDiffuseRed += colorWave; work->controlDiffuseGreen += colorWave; work->controlDiffuseBlue += colorWave;
        }
        bLightApplySceneControl(&work->controlType);
        work->activeFrame++;
        break;
    case 4: case 249: case 250:
        bFreeMldFileId(1);
        if (slotId == 0) W(lbl_80309E5C, 8) &= ~0x02000000;
        if (work->restorePauseState != 0) bSceneControlSetPauseState(slotId, work->savedPauseState);
        finish(task);
        return;
    }
    bEffectCheckRestoreAbort(work->request, &STATE(task));
    work->frame++;
}

/* NON_MATCHING: bLightInitVectorRamp - Count-conversion hoisting and loop unswitching differ after pointer/index loops, explicit casts and integer/float divisor probes; 14336 original/compiled PPC interpreter cases agree, including zero counts and aliasing. */
void bLightInitVectorRamp(void *lightParams, f32 *step, f32 *current, const f32 *target, s16 frameCount, s8 mode)
{
    f32 *sourceVector;
    f32 *sourceComponent;
    s32 componentIndex;
    s32 divisor;
    if (lightParams != 0) {
        switch (mode) {
        case 0: default: sourceVector = (f32 *)A(lightParams, 0x3C); break;
        case 1: sourceVector = (f32 *)A(lightParams, 0x30); break;
        case 2: sourceVector = (f32 *)A(lightParams, 0xC); break;
        case 4: sourceVector = current; break;
        }
    }
    if (lightParams != 0) {
        divisor = frameCount;
        sourceComponent = sourceVector;
        for (componentIndex = 0; (s8)componentIndex < 3; componentIndex++) {
            if (mode < 3) {
                *step++ = (*target++ - *sourceComponent) / divisor;
                *current++ = *sourceComponent++;
            } else {
                *step = (*target++ - *sourceComponent++) / divisor;
                *current++ += *step++;
            }
        }
    } else {
        divisor = frameCount;
        for (componentIndex = 0; (s8)componentIndex < 3; componentIndex++) {
            if (mode < 3) {
                *step = *target++ / divisor;
                *current++ = *step++;
            } else {
                *step = *target++ / divisor;
                *current++ += *step++;
            }
        }
    }
}

void bLightSetDefaultDirection(bEffectControlVec3 *value)
{
    set_vector(value);
}

/* NON_MATCHING: bEffectPointLightTask - Eight initialization-loop rows still differ after a three-minute permuter search and three manual probes; declaration and increment order improve strict matching, with all timing, ramp, cancellation and cleanup paths preserved. */
void bEffectPointLightTask(UnkTask *task)
{
    bEffectPointLightTaskWork *work = task->unk24;
    s16 slotId = H(work->request, 0x2C);
    bEffectPointLightTaskWork *componentWork;
    s32 colorOffset;
    s32 componentOffset;
    s16 componentIndex;
    f32 lightWave;
    switch (STATE(task)) {
    case 0:
        if (work->frame < H(work->request, 0x14)) break;
        if (bSceneControlIsSlotFree(slotId) == 0) {
            STATE(task) = 3;
            break;
        }
        bSceneControlRegisterSlot(slotId, &work->controlType, task);
        bEffectCreatePlacementMatrix(W(work->request, 0x10), work->owner, H(work->request, 0x1C), &work->placementMatrix);
        componentWork = work;
        for (componentIndex = 0, colorOffset = 0; componentIndex < 3; colorOffset += 4, componentWork = (bEffectPointLightTaskWork *)A(componentWork, 4), componentIndex++) {
            if (H(work->request, 0x18) != 0) {
                componentOffset = 0x30 + colorOffset;
                componentWork->redStep = F(work->request, componentOffset) / H(work->request, 0x18);
                componentWork->red = componentWork->redStep;
            } else {
                componentOffset = 0x30 + colorOffset;
                componentWork->red = F(work->request, componentOffset);
            }
        }
        work->unk34 = F(work->request, 0x3C);
        work->unk38 = F(work->request, 0x40);
        STATE(task) = 2;
        break;
    case 2:
        if (work->frame < H(work->request, 0x14) + H(work->request, 0x18)) {
            work->red += work->redStep; work->green += work->greenStep; work->blue += work->blueStep;
        }
        if (work->frame >= H(work->request, 0x16) + H(work->request, 0x1A)) STATE(task) = 250;
        else if (work->frame == H(work->request, 0x16)) {
            if (H(work->request, 0x1A) != 0) {
                work->redStep = F(work->request, 0x30) / H(work->request, 0x1A);
                work->red -= work->redStep;
                work->greenStep = F(work->request, 0x34) / H(work->request, 0x1A);
                work->green -= work->greenStep;
                work->blueStep = F(work->request, 0x38) / H(work->request, 0x1A);
                work->blue -= work->blueStep;
            } else STATE(task) = 250;
        } else if (work->frame > H(work->request, 0x16)) {
            work->red -= work->redStep; work->green -= work->greenStep; work->blue -= work->blueStep;
        }
        if (work->placementMatrix == 0) {
            switch (W(work->request, 0x10) & 0xF) {
            case 3: bActorCalcSceneLineNodeOffsetPosition(A(work->request, 0x20), &work->position, work->owner); break;
            case 0: taskLocalToWorldPoint(A(work->request, 0x20), &work->position, work->owner); break;
            case 1: vecCopy(A(work->request, 0x20), &work->position); break;
            }
        } else transformPointByMatrix(A(work->request, 0x20), &work->position, work->placementMatrix);
        memset(&work->controlType, 0, 0x64);
        work->controlType = 4;
        work->controlSlotId = H(work->request, 0x2C);
        vecCopy(&work->position, &work->controlPosition);
        vecCopy(&work->red, &work->controlRed);
        work->unk84 = F(work->request, 0x3C);
        work->unk88 = F(work->request, 0x40);
        if (H(work->request, 0x5C) != 0) {
            if (work->activeFrame % H(work->request, 0x5C) == 0) work->controlFlags |= 0x40000000;
        } else work->controlFlags |= 0x40000000;
        if (work->frame >= H(work->request, 0x50) && work->frame < H(work->request, 0x52)) {
            lightWave = F(work->request, 0x54) * njSin((s32)(182.04445f * (H(work->request, 0x5A) + work->activeFrame * H(work->request, 0x58))));
            work->unk84 += lightWave; work->unk88 += lightWave;
        }
        if (work->frame >= H(work->request, 0x64) && work->frame < H(work->request, 0x66)) {
            work->unk84 += F(work->request, 0x60) * (work->frame - H(work->request, 0x64));
        } else if (work->frame >= H(work->request, 0x66)) {
            work->unk84 += F(work->request, 0x60) * (H(work->request, 0x66) - H(work->request, 0x64));
        }
        if (work->frame >= H(work->request, 0x6C) && work->frame < H(work->request, 0x6E)) {
            work->unk88 += F(work->request, 0x68) * (work->frame - H(work->request, 0x6C));
        } else if (work->frame >= H(work->request, 0x6E)) {
            work->unk88 += F(work->request, 0x68) * (H(work->request, 0x6E) - H(work->request, 0x6C));
        }
        if (work->frame >= H(work->request, 0x44) && work->frame < H(work->request, 0x46)) {
            lightWave = F(work->request, 0x48) * njSin((s32)(182.04445f * (H(work->request, 0x4E) + work->activeFrame * H(work->request, 0x4C))));
            work->controlRed += lightWave; work->controlGreen += lightWave; work->controlBlue += lightWave;
        }
        bLightApplySceneControl(&work->controlType);
        work->activeFrame++;
        break;
    case 249: case 250:
        memset(&work->controlType, 0, 0x64);
        work->controlSlotId = H(work->request, 0x2C);
        work->controlType = 4;
        bLightApplySceneControl(&work->controlType);
        bSceneControlReleaseTaskSlot(task);
        STATE(task) = 3;
        break;
    case 3: case 248:
        bEffectFreePlacementMatrix(W(work->request, 0x10), work->owner, H(work->request, 0x1C), &work->placementMatrix);
        finish(task);
        return;
    }
    work->frame++;
    switch (STATE(task)) {
    case 3: break;
    case 0:
        if (bEffectCheckRestoreAbort(work->request, &STATE(task)) != 0) STATE(task) = 248;
        break;
    default:
        bEffectCheckRestoreAbort(work->request, &STATE(task));
        break;
    }
}

/* NON_MATCHING: bEffectActorFadeTask - Register allocation, switch destinations and floating zero caching differ after shared/per-case append and typed-layout probes; all fifteen filters and the command-duration mutation are preserved. */
void bEffectActorFadeTask(UnkTask *task)
{
    bEffectActorFadeTaskWork *work = task->unk24;
    void *actor = ACTOR(work->owner);
    void *otherActor;
    f32 fadeStep = 0.0f;
    s16 actorCount = 0;
    s16 actorIndex, selectedIndex;
    s8 skipFadeOut = 0;
    f32 *fadeOffset;
    u16 selectionType;

    if (W(actor, 0xEC) & 0x00400000) {
        if (STATE(task) == 0) bRetainMldFileId(1);
        STATE(task) = 250;
    }
    if (UH(work->request, 0x1E) & 0x8000) {
        if ((W(lbl_8030A10C, 0x6C) & 0x08000000) &&
            work->frame >= H(work->request, 0x10) + H(work->request, 0x12)) STATE(task) = 250;
        if (W(lbl_8030A10C, 0x6C) & 0x04000000) STATE(task) = 250;
        if (W(lbl_8030A10C, 0x6C) & 0x02000000) skipFadeOut = 1;
    }
    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(1);
        for (actorIndex = 0; actorIndex < 14; actorIndex++) work->actorIdsAndCount[actorIndex] = -1;
        for (actorIndex = 0; actorIndex < 14; actorIndex++) {
            if (lbl_80309E24[actorIndex] == 0 || fn_800154BC(lbl_80309E24[actorIndex]) != 0) continue;
            otherActor = ACTOR(lbl_80309E24[actorIndex]);
            switch (UH(work->request, 0x18)) {
            case 14:
                if (C(actor, 4) != C(actor, 0) && C(otherActor, 0) == C(actor, 4)) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            case 0: case 6:
                if (C(otherActor, 0) != C(actor, 0) && isOnOpposingSide(B(otherActor, 0), work->owner) == 0) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            case 1: case 7:
                if (isOnOpposingSide(B(otherActor, 0), work->owner) != 0) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            case 2: case 8: case 12:
                if (C(otherActor, 0) != C(actor, 0) && C(otherActor, 0) != C(actor, 4) &&
                    bActorGridAreaOrSideContainsId(work->owner, 1, 2, C(otherActor, 0), H(work->request, 0x1A), H(work->request, 0x1C)) == 0) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            case 3: case 9: case 13:
                if (C(otherActor, 0) != C(actor, 0) && C(otherActor, 0) != C(actor, 4) &&
                    bActorGridAreaOrSideContainsId(work->owner, 1, 1, C(otherActor, 0), H(work->request, 0x1A), H(work->request, 0x1C)) == 0) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            case 4: case 10:
                if (bActorGridAreaOrSideContainsId(work->owner, 0, 0, C(otherActor, 0), H(work->request, 0x1A), H(work->request, 0x1C)) != 0) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            case 5: case 11:
                if (C(otherActor, 0) == C(actor, 0)) { work->actorIdsAndCount[actorCount++] = B(otherActor, 0); }
                break;
            }
        }
        ((u8 *)work->actorIdsAndCount)[13] = actorCount;
        STATE(task) = 1;
    case 1:
        if ((UH(work->request, 0x1E) & 0x20) && H(work->request, 0x10) <= H(work->request, 0x14) &&
            H(work->request, 0x10) == work->frame) F(actor, 0x164) = 0.0f;
        if (work->frame >= H(work->request, 0x14) && H(work->request, 0x16) != 0) {
            /* [V] The original overwrites this command halfword with one. */
            H(work->request, 0x16) = 1;
            if (work->frame == H(work->request, 0x14)) work->fadeInStep = 1.0f / H(work->request, 0x16);
            if (work->frame < H(work->request, 0x14) + H(work->request, 0x16)) fadeStep = work->fadeInStep;
        } else if (work->frame >= H(work->request, 0x10) && H(work->request, 0x12) != 0 && skipFadeOut == 0) {
            if (work->frame == H(work->request, 0x10)) {
                work->fadeOutStep = -1.0f / H(work->request, 0x12);
                if (H(work->request, 6) & 0x4000) bCameraClearActorFadeOutsideList(work->actorIdsAndCount);
            }
            if (work->frame < H(work->request, 0x10) + H(work->request, 0x12)) fadeStep = work->fadeOutStep;
        }
        if (work->frame >= H(work->request, 0x10) + H(work->request, 0x12) &&
            work->frame >= H(work->request, 0x14) + H(work->request, 0x16)) {
            STATE(task) = 250;
            bActorClearFadeFlagByIdList(work->actorIdsAndCount, 1, work->actorIdsAndCount[13]);
        }
        switch (UH(work->request, 0x18)) {
        case 12: case 13:
            if (C(actor, 0) != C(actor, 4)) F(ACTOR(bActorGetTaskByIdOrDefault(B(actor, 4))), 0x164) = 0.0f;
            break;
        }
        if (fadeStep == 0.0f) break;
        for (actorIndex = 0; actorIndex < 14; actorIndex++) {
            if (lbl_80309E24[actorIndex] == 0 || fn_800154BC(lbl_80309E24[actorIndex]) != 0) continue;
            otherActor = ACTOR(lbl_80309E24[actorIndex]);
            selectionType = UH(work->request, 0x18);
            fadeOffset = (f32 *)A(otherActor, selectionType >= 6 && selectionType < 12 ? 0x208 : 0x164);
            if (*fadeOffset > 0.0f) *fadeOffset = 0.0f;
            for (selectedIndex = 0; selectedIndex < work->actorIdsAndCount[13]; selectedIndex++) {
                if (work->actorIdsAndCount[selectedIndex] == C(otherActor, 0)) {
                    *fadeOffset += fadeStep;
                    W(otherActor, 0xF0) |= 0x80000000;
                }
            }
            if (*fadeOffset <= -1.0f) *fadeOffset = -1.0f;
            else if (*fadeOffset > 0.0f) *fadeOffset = 0.0f;
        }
        break;
    case 249: case 250:
        bFreeMldFileId(1);
        finish(task);
        return;
    }
    work->frame++;
    bEffectCheckRestoreAbort(work->request, &STATE(task));
}

void bEffectActorArrangementTask(UnkTask *task)
{
    void *work = task->unk24;
    void *actor;
    void *otherActor;
    s32 separationAngles[3];
    bEffectControlVec3 separationOffset;
    switch (STATE(task)) {
    case 0:
        if (UH(work, 0) < H(P(work, 0x2C), 0x10)) break;
        actor = ACTOR(T(work, 4));
        if ((F(P(work, 0x2C), 0x24) == 0.0f && F(P(work, 0x2C), 0x28) == 0.0f &&
             F(P(work, 0x2C), 0x2C) == 0.0f && F(P(work, 0x2C), 0x30) == 0.0f) || C(actor, 0) == C(actor, 4)) B(work, 0x30) = 1;
        if (H(P(work, 0x2C), 6) & 0x4000) B(work, 0x30) = 2;
        switch (C(work, 0x30)) {
        case 0: case 1:
            vecCopy(A(WORK(T(work, 4)), 0x1C), A(work, 0xC));
            vecCopy(A(P(work, 0x2C), 0x14), A(WORK(T(work, 4)), 0x1C));
            W(work, 0x24) = W(WORK(T(work, 4)), 0x2C);
            F(WORK(T(work, 4)), 0x20) = F(work, 0x10);
            W(WORK(T(work, 4)), 0x2C) = (s32)(182.04445f * F(P(work, 0x2C), 0x20));
            break;
        }
        switch (C(work, 0x30)) {
        case 0: case 2:
            T(work, 8) = bActorGetTargetTask(T(work, 4));
            otherActor = ACTOR(T(work, 8));
            vecCopy(A(WORK(T(work, 8)), 0x1C), A(work, 0x18));
            vecCopy(A(P(work, 0x2C), 0x24), A(WORK(T(work, 8)), 0x1C));
            W(work, 0x28) = W(WORK(T(work, 8)), 0x2C);
            F(WORK(T(work, 8)), 0x20) = F(work, 0x1C);
            W(WORK(T(work, 8)), 0x2C) = (s32)(182.04445f * F(P(work, 0x2C), 0x30));
            W(otherActor, 0xF0) |= 0x40000000;
            W(otherActor, 0xF0) |= 0x80;
            break;
        }
        switch (C(work, 0x30)) {
        case 0: case 1:
            actor = ACTOR(T(work, 4));
            W(actor, 0xF0) |= 0x40000000;
            W(actor, 0xF0) |= 0x80;
            break;
        }
        switch (B(work, 0x30)) {
        case 0:
            if (W(actor, 0xEC) & 0x200000) {
                vecAnglesFromPoints(separationAngles, A(WORK(T(work, 4)), 0x1C), A(WORK(T(work, 8)), 0x1C));
                vecSetPolarXZ(15.0f, &separationOffset, separationAngles[1]);
                F(WORK(T(work, 4)), 0x1C) += separationOffset.x;
                F(WORK(T(work, 4)), 0x24) += separationOffset.z;
            }
            otherActor = ACTOR(T(work, 8));
            W(otherActor, 0xF0) |= 0x40000000;
            W(otherActor, 0xF0) |= 0x80;
            if (W(otherActor, 0xEC) & 0x200000) {
                vecAnglesFromPoints(separationAngles, A(WORK(T(work, 8)), 0x1C), A(WORK(T(work, 4)), 0x1C));
                vecSetPolarXZ(15.0f, &separationOffset, separationAngles[1]);
                F(WORK(T(work, 8)), 0x1C) += separationOffset.x;
                F(WORK(T(work, 8)), 0x24) += separationOffset.z;
            }
            break;
        }
        STATE(task) = 1;
    case 1:
        if (UH(work, 0) != H(P(work, 0x2C), 0x12)) break;
        switch (C(work, 0x30)) {
        case 0: case 1:
            vecCopy(A(work, 0xC), A(WORK(T(work, 4)), 0x1C));
            W(WORK(T(work, 4)), 0x2C) = W(work, 0x24);
            actor = ACTOR(T(work, 4));
            W(actor, 0xF0) &= ~0x40000000;
            W(actor, 0xF0) &= ~0x80;
            break;
        }
        switch (C(work, 0x30)) {
        case 0: case 2:
            vecCopy(A(work, 0x18), A(WORK(T(work, 8)), 0x1C));
            W(WORK(T(work, 8)), 0x2C) = W(work, 0x28);
            otherActor = ACTOR(T(work, 8));
            W(otherActor, 0xF0) &= ~0x40000000;
            W(otherActor, 0xF0) &= ~0x80;
            break;
        }
        STATE(task) = 250;
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    UH(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x2C), &STATE(task));
}

/* NON_MATCHING: bEffectStageFogTask - Four initialization register differences remain after a three-minute permuter search and three manual probes; byte-pointer accesses improve the match, with rise, fall, zero-duration and termination paths preserved. */
void bEffectStageFogTask(UnkTask *task)
{
    s16 rampFrames;
    void *stageState;
    void *request;
    u8 *stageBytes;
    bEffectStageFogTaskWork *work = task->unk24;
    switch (STATE(task)) {
    case 0:
        if (work->frame < H(work->request, 0x10)) break;
        request = work->request;
        rampFrames = H(request, 0x12);
        stageState = lbl_80309E5C;
        work->fogScaleStep = (1.0f - F(request, 0x18)) / rampFrames;
        stageBytes = stageState;
        W(stageBytes, 0x18) = 255;
        W(stageBytes, 8) |= 0x08000000;
        F(stageBytes, 0x1C) = 0.0f;
        STATE(task) = 1;
    case 1:
        if (work->frame >= H(work->request, 0x10) && H(work->request, 0x12) != 0 &&
            work->frame < H(work->request, 0x10) + H(work->request, 0x12)) F(lbl_80309E5C, 0x1C) += work->fogScaleStep;
        if (work->frame >= H(work->request, 0x14) && H(work->request, 0x16) != 0) {
            if (work->frame == H(work->request, 0x14)) work->fogScaleStep = F(lbl_80309E5C, 0x1C) / H(work->request, 0x16);
            if (work->frame < H(work->request, 0x14) + H(work->request, 0x16)) F(lbl_80309E5C, 0x1C) -= work->fogScaleStep;
        }
        if (work->frame >= H(work->request, 0x10) + H(work->request, 0x12) &&
            work->frame >= H(work->request, 0x14) + H(work->request, 0x16)) STATE(task) = 250;
        break;
    case 249: case 250:
        F(lbl_80309E5C, 0x1C) = 0.0f;
        W(lbl_80309E5C, 8) &= ~0x08000000;
        finish(task);
        return;
    }
    work->frame++;
    bEffectCheckRestoreAbort(work->request, &STATE(task));
}

void bEffectDispatchTargetActionsTask(UnkTask *task)
{
    UnkTask *otherTask;
    void *work = task->unk24;
    s8 actorIndex;
    void *otherActor;
    void *actor = ACTOR(T(work, 4));
    s32 selected;

    switch (STATE(task)) {
    case 0:
        bRetainMldFileId(1);
        if (W(P(work, 8), 0x1C) & 0x1000) W(actor, 0xEC) |= 0x80000;
        STATE(task) = 1;
    case 1:
        if (H(work, 0) < H(P(work, 8), 0x10)) break;
        STATE(task) = 3;
    case 3: case 4:
        for (actorIndex = 0; actorIndex < 12; actorIndex++) {
            otherTask = lbl_80309E24[actorIndex];
            if (otherTask == 0) continue;
            otherActor = ACTOR(otherTask);
            selected = 0;
            switch (B(P(work, 8), 0x16)) {
            case 0: if (isOnOpposingSide(B(otherActor, 0), T(task->unk24, 4)) == 0) selected = 1; break;
            case 1: if (isOnOpposingSide(B(otherActor, 0), T(task->unk24, 4)) != 0) selected = 1; break;
            case 2: if (C(otherActor, 0) == C(actor, 0)) selected = 1; break;
            case 3: if (C(otherActor, 0) == C(actor, 4)) selected = 1; break;
            case 4:
                if (C(otherActor, 0) == B(P(work, 8), 0x17) && C(actor, 0) != B(P(work, 8), 0x17)) selected = 1;
                break;
            }
            if (selected == 0) continue;
            if (STATE(task) == 3 || STATE(task) == 5) {
                if (W(P(work, 8), 0x1C) & 0x20000000) {
                    bCommandDispatchAllForAction(otherTask, H(P(work, 8), 0x12), H(P(work, 8), 0x14) + 300, P(P(WORK(T(work, 4)), 0x10), 0x30));
                } else if (W(P(work, 8), 0x1C) & 0x8000) {
                    if (W(P(work, 8), 0x1C) & 0x10) bCommandDispatchActionRanges(otherTask, H(P(work, 8), 0x12), H(P(work, 8), 0x14) + 100, P(lbl_8030A10C, 0x10), P(lbl_8030A10C, 0x184));
                    else bCommandDispatchActionRanges(otherTask, H(P(work, 8), 0x12), H(P(work, 8), 0x14), P(lbl_8030A10C, 0x10), P(lbl_8030A10C, 0x184));
                } else bCommandDispatchActionRanges(otherTask, H(P(work, 8), 0x12), H(P(work, 8), 0x14), P(lbl_8030A10C, 0xC), P(lbl_8030A10C, 0x180));
            }
            if (W(P(work, 8), 0x1C) & 0x800) {
                if (B(P(work, 8), 0x18) != 0 && (STATE(task) == 3 || STATE(task) == 5)) STATE(task) = 5;
                else {
                    bActorRecordTargetResult(actor, B(otherActor, 0));
                    if (W(P(work, 8), 0x1C) & 0x100) bActorDispatchPendingActionFeedback(otherTask);
                }
            }
        }
        if (STATE(task) != 5) STATE(task) = 250;
        else H(work, 0) = 0;
        break;
    case 5:
        if (H(work, 0) >= B(P(work, 8), 0x18)) STATE(task) = 4;
        break;
    case 6:
        if (W(lbl_8030A10C, 0x1CC) & 0x20) {
            STATE(task) = 1;
            H(work, 0) = H(P(work, 8), 0x10);
        }
        break;
    case 249:
        bFreeMldFileId(1);
        finish(task);
        return;
    case 250:
        bFreeMldFileId(1);
        bActorFlushPendingActionCompletion(actor);
        finish(task);
        return;
    }
    H(work, 0)++;
    if (H(P(work, 8), 6) & 0x1000) bEffectCheckRestoreAbort(P(work, 8), &STATE(task));
    else if (H(P(work, 8), 6) & 0x2000) {
        switch (STATE(task)) {
        case 1: break;
        default: W(lbl_8030A10C, 0x1CC) |= 0x10; break;
        }
        if ((W(lbl_8030A10C, 0x1CC) & 0x80) &&
            !(W(lbl_8030A10C, 0x1CC) & 0x20)) {
            switch (STATE(task)) {
            case 1: STATE(task) = 6; break;
            }
        }
    }
}

/* NON_MATCHING: bEffectResetActorShadowCounts - The redundant entry guard differs after s8/s16/s32 counters, for/while and condition-cast probes; the C clears exactly the same twelve bytes. */
void bEffectResetActorShadowCounts(void)
{
    s32 actorIndex;
    for (actorIndex = 0; actorIndex < 12; actorIndex++) lbl_80302B38[actorIndex] = 0;
}
