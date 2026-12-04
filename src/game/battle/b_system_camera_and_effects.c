#include "game/battle/b_system_camera_and_effects.h"
#include "game/memory.h"

/* [V] Access widths and offsets follow the reference instructions. Unaccessed
 * bytes are deliberately left uninterpreted; these are partial engine types. */
#define B(p, n) (*(u8 *)((u8 *)(p) + (n)))
#define C(p, n) (*(s8 *)((u8 *)(p) + (n)))
#define H(p, n) (*(s16 *)((u8 *)(p) + (n)))
#define UH(p, n) (*(u16 *)((u8 *)(p) + (n)))
#define W(p, n) (*(u32 *)((u8 *)(p) + (n)))
#define F(p, n) (*(f32 *)((u8 *)(p) + (n)))
#define P(p, n) (*(void **)((u8 *)(p) + (n)))
#define T(p, n) (*(UnkTask **)((u8 *)(p) + (n)))
#define A(p, n) ((u8 *)(p) + (n))
#define STATE(t) ((t)->unk19[0])
#define WORK(t) ((t)->unk24)
#define ACTOR(t) P(WORK(t), 0x4C)

typedef struct { f32 x, y, z; } bEffectVector3;
typedef struct { s32 pitch, yaw, roll; } bEffectAngles;
typedef struct { u32 rawWords[0x17C / 4]; } bCameraWorkCopy;

/* [V] Leading private scalar pool, before the compiler-generated literals. */
const f32 bEffectShadowDepthBase[1] = {0.02f};
const f32 bEffectShadowDepthStep[1] = {0.01f};

extern u8 lbl_8030A10C[];
extern u8 lbl_80309EC8[];
extern UnkTask *lbl_80347394;
extern u32 lbl_803472F4;
extern UnkTask *bActorGetTargetTask(UnkTask *);
extern void bRetainMldFileId(s32);
extern s32 bFreeMldFileId(s32);
extern void bCameraResetActorFades(s32);
extern void bActorSetStatusPanelVisibility(s32, s32);
extern s32 rand(void);
extern void bCameraSetSlot(s32, void *);
extern void bCameraUnregisterSlot(s32, void *);
extern f32 vecDistance3D(const void *, const void *);
extern void calcPointAroundSegmentMidpoint(void *, const void *, const void *, f32, f32, f32);
extern f32 njSin(s32);
extern void vecAnglesFromPoints(void *, const void *, const void *);
extern void bCameraApplyActorProximityFade(s32, s32);
extern s32 bEffectCheckRestoreAbort(void *, u8 *);
extern f32 bCameraScoreActorSightlineClearance(const void *, s32, const void *, void *);
extern void bActorCollectIdsInForwardStrip(UnkTask *, s8 *, s32, s32);
extern void vecMidpoint(const void *, const void *, void *);
extern void vecCopy(const void *, void *);
extern UnkTask *bActorGetTaskByIdOrDefault(s32);
extern void bActorCalcPairLineEndpoints(u8, u8, void *, void *);
extern void bCameraGetStoredActorGroupFraming(void *, void *);
extern void bCameraGetActorGroupFraming(void *, void *);
extern void angleChooseRandomOrbitDegrees(void *);
extern void bCameraPlaceElevatedOrbit(void *, void *, void *, f32, f32);
extern void bCameraGetPosition(void *);
extern void bCameraGetTarget(void *);
extern void bCameraGetAngles(void *);
extern void bActorCalcRadialWorldPosition(void *, s32, f32, f32);
extern void bActorGetModelNodeWorldPosition(UnkTask *, void *);
extern void calcArcPointBetweenPoints(void *, const void *, const void *, f32, f32);
extern void bActorHideAllStatusPanels(void);
extern void fn_80291700(void *, void *, s32, f32);
extern void matrixBuildTranslateRotY(void *, void *, void *, void *);
extern void njInvertMatrix(void *);
extern void transformPointByMatrix(void *, void *, void *);
extern s32 bCommandHasMatchingEntry(void *, s32, s32, s32, s32, s32, u32);
extern s16 bActionGetActiveActorPair(s16 *, s16 *);
extern void vecBetweenPoints(const void *, const void *, void *);
extern void bCameraResetActorFadeById(s32, s32);
extern void bActorSetStatusPanelDisplayMode(u8, s32);
extern void vecAddAssign(const void *, void *);
extern void copyAngles(const void *, void *);
extern s32 bActorIsTaskRegistered(s32);
extern void bActorGetWorldPositionById(void *, u8);
extern f32 angleToDegrees(s32);
extern s32 vec3StepTowardTarget(void *, void *, void *);
extern void memAllocFilled(void *, u32, s32);
extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern s8 bActorCollectOpponentsInGridArea(UnkTask *, s16 *, s32, s32, s32, s32);
extern void bCommandDispatchActionRanges(UnkTask *, s16, s16, void *, void *);
extern void bActorApplyActionWithTemporaryKey(UnkTask *, s16, s16, s32);
extern void bActorFlushPendingActionCompletion(void *);
extern u8 lbl_80302B38[];
extern u8 padButtonRepeatStates[];
extern void bEffectCreatePlacementMatrix(s32, UnkTask *, s16, void *);
extern void bEffectFreePlacementMatrix(s32, UnkTask *, s16, void *);
extern s32 drawGetObjectFlags(void);
extern void drawSetObjectFlags(s32);
extern void drawQueueForceNearSortDepth(void);
extern void drawQueueClearSortOverride(void);
extern void drawStateInitDefault(void *);
extern void bEffectApplyDrawState(void *, f32, u32, void *);
extern s32 drawStatePush(void *);
extern void fn_80299040(void *);
extern void drawTransformedObjectFacing(void *, s32, void *, void *, s32, s32, f32);
extern void drawStatePop(s32);
extern s8 bActorModelFileNameToPartyIndex(void *);
extern s32 bActorPlayMotionByAction(UnkTask *, s16, s16);
extern void bStdDispatchCommandForAction(UnkTask *, s16, s16, s32, s32, void *);
extern s32 bActorTaskExists(s32);
extern s32 bIsPresentationWorkIdle(void);
extern void bActorRecordCompletedAction(void *);
extern void bActorGridRemoveId(u8);
extern s32 texEnsureScreenCapture(s32);
extern void taskLocalToWorldPoint(void *, void *, UnkTask *);

static inline void finish(UnkTask *task)
{
    task->unk18 |= 0x40;
    W(lbl_8030A10C, 0x1C4)--;
}

static inline f32 depth(u8 layerIndex)
{
    return bEffectShadowDepthStep[0] * (f32)(s32)layerIndex + bEffectShadowDepthBase[0];
}

static inline void curve(void *work, s32 eyeOffset)
{
    f32 pairDistance = vecDistance3D(A(work, 0x8C), A(work, 0x98));
    calcPointAroundSegmentMidpoint(A(work, eyeOffset), A(work, 0x8C), A(work, 0x98),
        0.0f, F(work, 0xD8), 0.5f * (F(work, 0x88) - pairDistance));
    F(work, 0xD8) += F(work, 0xDC);
    F(work, eyeOffset + 4) += F(work, 0x88) * njSin((s32)(182.04445f * F(work, 0xD4))) + 30.0f;
    if (F(work, eyeOffset + 4) < 3.75f) F(work, eyeOffset + 4) = 3.75f;
    vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, eyeOffset));
}

/* NON_MATCHING: bCameraSystemTask - Nested state dispatch and register allocation differ after switch, inline and compiler probes. */
void bCameraSystemTask(UnkTask *task)
{
    void *work = WORK(task);
    void *actor = ACTOR(T(work, 0x74));
    if (W(actor, 0xEC) & 0x400000) STATE(task) = 250;
    else bActorGetTargetTask(T(work, 0x74));

    switch (STATE(task)) {
    case 0:
        if ((lbl_80347394 != 0 && (W(WORK(lbl_80347394), 0x3C) & 0x80)) ||
            (lbl_803472F4 & 0x40000000)) {
            STATE(task) = 3;
            return;
        }
        bCameraInitShotFraming(work);
        if ((W(P(work, 0x178), 0x10) & 0x80000000) && lbl_80347394 == 0) bRetainMldFileId(1);
        STATE(task) = 1;
    case 1:
        bCameraResetActorFades(0);
        if (H(P(work, 0x178), 0x22) == 16 && !(W(P(work, 0x178), 0x10) & 0x10000000)) {
            bActorSetStatusPanelVisibility(B(actor, 0), 0);
        }
        if (H(P(work, 0x178), 0x22) == 17) {
            STATE(task) = 2;
            H(work, 0x110) = H(P(work, 0x178), 0x22);
        } else {
            if (!(W(actor, 0xF0) & 0x10000000)) break;
            STATE(task) = 2;
            switch (H(P(work, 0x178), 0x22)) {
            case 0:
                if (rand() % 2 == 0 && lbl_80347394 == 0) H(P(work, 0x178), 0x22) = 14;
                H(work, 0x110) = 0;
                break;
            default:
                H(work, 0x110) = H(P(work, 0x178), 0x22);
                break;
            }
        }
        H(work, 0x112) = H(P(work, 0x178), 0x22);
    case 2:
        if ((H(P(work, 0x178), 0x18) < H(P(work, 0x178), 0x1C) && H(work, 0x70) >= H(P(work, 0x178), 0x1C)) ||
            (W(work, 0x68) & 0x20000000)) {
            STATE(task) = 250;
            return;
        }
        switch (H(P(work, 0x178), 0x22)) {
        case 7: case 8: case 9: case 18: bCameraUpdateOffsetActorShot(work); break;
        case 15: case 16: bCameraUpdateContinuousActorOrbitShot(work); break;
        case 2: bCameraUpdateTargetPanShot(work); break;
        case 1: bCameraUpdateClearPairArcShot(work); break;
        case 0: bCameraUpdatePairArcShot(work); break;
        case 14: bCameraUpdateElevatedPairShot(work); break;
        case 10: case 11: bCameraUpdateGroupOrbitShot(work); break;
        case 17: bCameraUpdateActorTransitionShot(work); break;
        default:
            actor = ACTOR(T(work, 0x74));
            bActorGetTargetTask(T(work, 0x74));
            switch (H(work, 0x10E)) {
            case 0:
                if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
                bCameraSetSlot(1, work);
                H(work, 0x10E) = 1;
            case 1:
                curve(work, 0x20);
                bCameraApplyActorProximityFade(B(actor, 0), -1);
                break;
            }
            break;
        }
        if (F(work, 0x24) < 1.0f) F(work, 0x24) = 1.0f;
        break;
    case 249: case 250:
        H(P(work, 0x178), 0x22) = H(work, 0x110);
        bCameraUnregisterSlot(1, work);
        if ((W(P(work, 0x178), 0x10) & 0x80000000) && lbl_80347394 == 0) bFreeMldFileId(1);
        if (H(P(work, 0x178), 0x22) == 17 && (W(actor, 0xF0) & 0x2000000)) W(actor, 0xF0) &= ~0x2000000;
        if (W(work, 0x6C) & 0x80000000) memFree(P(work, 0x178));
        finish(task);
        return;
    case 3:
        finish(task);
        return;
    }
    if ((H(P(work, 0x178), 0x18) < H(P(work, 0x178), 0x1C) && H(work, 0x70) >= H(P(work, 0x178), 0x1C)) ||
        (W(work, 0x68) & 0x20000000)) {
        STATE(task) = 250;
        return;
    }
    if (STATE(task) != 0 && STATE(task) != 1) H(work, 0x70)++;
    bEffectCheckRestoreAbort(P(work, 0x178), &STATE(task));
}

#pragma dont_inline on
/* NON_MATCHING: bCameraSelectClearPairArc - Arc expansion retains different floating registers and spills after loop and inline probes. */
void bCameraSelectClearPairArc(void *work)
{
    f32 bestClearance = 0.0f;
    f32 candidateYaw = F(work, 0xD8), selectedYaw = candidateYaw;
    UnkTask *actorTask = T(work, 0x74);
    UnkTask *targetTask = bActorGetTargetTask(actorTask);
    s32 actorId = C(ACTOR(actorTask), 0), targetId = C(ACTOR(targetTask), 0);
    s16 candidateIndex;
    u32 tallestActorScratch;
    f32 clearanceScore, pairDistance;
    for (candidateIndex = 0; candidateIndex < 12; candidateIndex++) {
        F(work, 0xD8) = candidateYaw;
        pairDistance = vecDistance3D(A(work, 0x8C), A(work, 0x98));
        calcPointAroundSegmentMidpoint(A(work, 0xF4), A(work, 0x8C), A(work, 0x98),
            0.0f, F(work, 0xD8), 0.5f * (F(work, 0x88) - pairDistance));
        F(work, 0xD8) += F(work, 0xDC);
        F(work, 0xF8) += F(work, 0x88) * njSin((s32)(182.04445f * F(work, 0xD4))) + 30.0f;
        if (F(work, 0xF8) < 3.75f) F(work, 0xF8) = 3.75f;
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0xF4));
        clearanceScore = bCameraScoreActorSightlineClearance(A(WORK(actorTask), 0x1C), actorId, A(work, 0xF4), &tallestActorScratch);
        clearanceScore += bCameraScoreActorSightlineClearance(A(WORK(targetTask), 0x1C), targetId, A(work, 0xF4), &tallestActorScratch);
        if (clearanceScore >= bestClearance) { selectedYaw = candidateYaw; bestClearance = clearanceScore; }
        candidateYaw += 10.0f;
    }
    F(work, 0xD8) = selectedYaw;
    pairDistance = vecDistance3D(A(work, 0x8C), A(work, 0x98));
    calcPointAroundSegmentMidpoint(A(work, 0xF4), A(work, 0x8C), A(work, 0x98),
        0.0f, F(work, 0xD8), 0.5f * (F(work, 0x88) - pairDistance));
    F(work, 0xD8) += F(work, 0xDC);
    F(work, 0xF8) += F(work, 0x88) * njSin((s32)(182.04445f * F(work, 0xD4))) + 30.0f;
    if (F(work, 0xF8) < 3.75f) F(work, 0xF8) = 3.75f;
    vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0xF4));
}
#pragma dont_inline reset

/* NON_MATCHING: bCameraInitShotFraming - Switch scheduling and temporary stack slots differ after case, declaration and compiler probes. */
void bCameraInitShotFraming(void *work)
{
    UnkTask *actorTask = T(work, 0x74);
    void *actor = ACTOR(actorTask);
    s16 angleChoice = 0;
    f32 targetHeight;
    bEffectVector3 actorPoint, targetPoint;
    bEffectAngles angles;
    f32 heightDifference, actorHeight, otherHeight;
    s32 targetIndex;

    switch (H(P(work, 0x178), 0x22)) {
    case 0: case 1:
        for (targetIndex = 0; targetIndex < 8; targetIndex++) C(work, 0x7C + targetIndex) = -1;
        B(work, 0x7C) = B(actor, 4);
        F(work, 0x88) = bCameraGetWidestActorPairEndpoints(T(work, 0x74), (s8 *)A(work, 0x7C), A(work, 0x8C), A(work, 0x98));
        break;
    case 4:
        bActorCollectIdsInForwardStrip(actorTask, (s8 *)A(work, 0x7C), 1, 0);
        F(work, 0x88) = bCameraGetWidestActorPairEndpoints(T(work, 0x74), (s8 *)A(work, 0x7C), A(work, 0x8C), A(work, 0x98));
        break;
    case 5:
        bActorCollectIdsInForwardStrip(actorTask, (s8 *)A(work, 0x7C), 3, 0);
        F(work, 0x88) = bCameraGetWidestActorPairEndpoints(T(work, 0x74), (s8 *)A(work, 0x7C), A(work, 0x8C), A(work, 0x98));
        break;
    }
    switch (H(P(work, 0x178), 0x22)) {
    case 0: case 1: case 4: case 5:
        F(work, 0x88) += 0.6f * F(work, 0x88) + 22.5f;
        bCameraGetHighestActorPoint(T(work, 0x74), (s8 *)A(work, 0x7C), A(work, 0xE8));
        break;
    }
    switch (H(P(work, 0x178), 0x22)) {
    case 1: case 4: case 5:
        vecMidpoint(A(work, 0x8C), A(work, 0x98), A(work, 0x38));
        vecCopy(A(work, 0x98), &actorPoint);
        actorPoint.y = F(work, 0xEC);
        vecAnglesFromPoints(&angles, A(work, 0x38), &actorPoint);
        F(work, 0xD4) = (f32)(360.0 * (angles.pitch & 0xFFFF) / 65536.0);
        F(work, 0xD4) *= 0.5f;
        F(work, 0xD8) = 45.0f * (rand() % 7) + 45.0f;
        break;
    case 0:
        targetHeight = F(ACTOR(bActorGetTaskByIdOrDefault(B(actor, 4))), 0x15C);
        actorHeight = F(actor, 0x15C);
        otherHeight = targetHeight;
        heightDifference = actorHeight - otherHeight;
        if (heightDifference < 0.0f) heightDifference *= -1.0f;
        if (heightDifference < 3.75f) {
            targetHeight *= 0.5f;
            angleChoice = rand() % 4 + 8;
        } else if (actorHeight > otherHeight) angleChoice = rand() % 2 + 4;
        else angleChoice = rand() % 2 + 2;
        switch (angleChoice) {
        case 0: case 4: case 8: F(work, 0xD8) = 200.0f; break;
        case 1: case 5: case 9: F(work, 0xD8) = 160.0f; break;
        case 2: case 6: case 10: F(work, 0xD8) = 20.0f; break;
        case 3: case 7: case 11: F(work, 0xD8) = 340.0f; break;
        }
        break;
    }
    switch (H(P(work, 0x178), 0x22)) {
    case 1: case 4: case 5:
        vecCopy(A(work, 0x8C), &actorPoint); actorPoint.y = F(actor, 0x15C);
        vecCopy(A(work, 0x98), &targetPoint); targetPoint.y = F(work, 0xEC);
        vecMidpoint(&actorPoint, &targetPoint, A(work, 0x38));
        F(work, 0x3C) *= 0.5f;
        break;
    case 0:
        vecCopy(A(work, 0x8C), &actorPoint); actorPoint.y = F(actor, 0x15C);
        vecCopy(A(work, 0x98), &targetPoint); targetPoint.y = targetHeight;
        vecMidpoint(&actorPoint, &targetPoint, A(work, 0x38));
        break;
    }
    if (H(P(work, 0x178), 0x22) == 0) {
        switch (angleChoice) {
        case 0: case 1: case 6: case 7: vecAnglesFromPoints(&angles, A(work, 0x38), A(work, 0xE8)); break;
        default: vecAnglesFromPoints(&angles, A(work, 0xE8), A(work, 0x38)); break;
        }
        F(work, 0xD4) = (f32)(360.0 * (angles.pitch & 0xFFFF) / 65536.0);
    }
}

/* NON_MATCHING: bCameraGetHighestActorPoint - Four work-pointer register operands differ after scoped, direct-access and declaration-order probes. */
f32 bCameraGetHighestActorPoint(UnkTask *actorTask, s8 *targetIds, void *highestPoint)
{
    void *actorWork = WORK(actorTask);
    f32 candidateHeight;
    f32 highestHeight = F(P(actorWork, 0x4C), 0x15C);
    s16 targetIndex;
    vecCopy(A(actorWork, 0x1C), highestPoint);
    F(highestPoint, 4) = highestHeight;
    for (targetIndex = 0; targetIndex < 8; targetIndex++) {
        UnkTask *candidateTask;
        if (targetIds[targetIndex] < 0) break;
        candidateTask = bActorGetTaskByIdOrDefault((u8)targetIds[targetIndex]);
        if (candidateTask != 0) {
            void *candidateWork = WORK(candidateTask);
            void *candidateActor = P(candidateWork, 0x4C);
            candidateHeight = F(candidateActor, 0x15C);
            if (highestHeight < candidateHeight) {
                highestHeight = candidateHeight;
                vecCopy(A(candidateWork, 0x1C), highestPoint);
                F(highestPoint, 4) = candidateHeight;
            }
        }
    }
    return highestHeight;
}

f32 bCameraGetWidestActorPairEndpoints(UnkTask *actorTask, s8 *targetIds, void *actorEndpoint, void *targetEndpoint)
{
    s16 targetIndex;
    void *actor = ACTOR(actorTask);
    f32 widestDistance = 0.0f, pairDistance;
    bEffectVector3 candidateActorEndpoint, candidateTargetEndpoint;
    for (targetIndex = 0; targetIndex < 8; targetIndex++) {
        if (targetIds[targetIndex] < 0) break;
        bActorCalcPairLineEndpoints(B(actor, 0), (u8)targetIds[targetIndex], &candidateActorEndpoint, &candidateTargetEndpoint);
        pairDistance = vecDistance3D(&candidateActorEndpoint, &candidateTargetEndpoint);
        if (pairDistance > widestDistance) {
            widestDistance = pairDistance;
            vecCopy(&candidateActorEndpoint, actorEndpoint);
            vecCopy(&candidateTargetEndpoint, targetEndpoint);
        }
    }
    return widestDistance;
}

void bCameraUpdateGroupOrbitShot(void *work)
{
    bActorGetTargetTask(T(work, 0x74));
    switch (H(work, 0x10E)) {
    case 0: H(work, 0x10E) = 1;
    case 1:
        if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
        bCameraSetSlot(1, work);
        if (W(P(work, 0x178), 0x10) & 0x800) bCameraGetStoredActorGroupFraming(A(work, 0x38), A(work, 0x88));
        else bCameraGetActorGroupFraming(A(work, 0x38), A(work, 0x88));
        H(work, 0x10E) = 2;
        if (W(P(work, 0x178), 0x10) & 0x20000000) {
            if (W(P(work, 0x178), 0x10) & 0x4000000) angleChooseRandomOrbitDegrees(A(work, 0xD8));
            else F(work, 0xD8) = 0.0f;
        } else {
            if (W(P(work, 0x178), 0x10) & 0x4000000) angleChooseRandomOrbitDegrees(A(work, 0xD8));
            else F(work, 0xD8) = F(P(work, 0x178), 0x14);
        }
    case 2:
        bCameraPlaceElevatedOrbit(A(work, 0x20), A(work, 0x38), A(work, 0x2C), F(work, 0x88), F(work, 0xD8));
        if (W(P(work, 0x178), 0x10) & 0x20000000) F(work, 0xD8) += 1.0f;
        *(bCameraWorkCopy *)A(lbl_80309EC8, 0x88) = *(bCameraWorkCopy *)work;
        break;
    }
}

/* NON_MATCHING: bCameraUpdateActorTransitionShot - Address commoning and state layout differ after indexed and pointer-loop probes. */
void bCameraUpdateActorTransitionShot(void *work)
{
    UnkTask *actorTask = T(work, 0x74);
    void *actor = ACTOR(actorTask);
    s16 axis;
    void *componentCursor;
    f32 actorInverseMatrix[12];
    bEffectVector3 localEye;
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) >= H(P(work, 0x178), 0x18)) {
            bCameraSetSlot(1, work);
            bCameraGetPosition(A(work, 0x20)); bCameraGetTarget(A(work, 0x38)); bCameraGetAngles(A(work, 0x2C));
            vecCopy(A(work, 0x20), A(work, 0x8C));
            vecCopy(A(work, 0x20), A(work, 0x114));
            bActorCalcRadialWorldPosition(A(work, 0x98), C(ACTOR(actorTask), 0), 0.0f, 0.0f);
            bActorGetModelNodeWorldPosition(actorTask, A(work, 0x100));
            for (axis = 0, componentCursor = work; axis < 3; axis++, componentCursor = A(componentCursor, 4)) {
                if (F(componentCursor, 0x20) != F(componentCursor, 0x98) ||
                    F(componentCursor, 0x38) != F(componentCursor, 0x100)) break;
            }
            if (axis == 3) {
                F(work, 0xD8) = 0.0f; H(work, 0x10E) = 2; H(work, 0x10C) = 5;
            } else {
                H(work, 0x10E) = 1;
                vecCopy(A(work, 0x98), A(work, 0x138));
                calcArcPointBetweenPoints(A(work, 0x120), A(work, 0x8C), A(work, 0x98), 0.0f, 60.0f);
                calcArcPointBetweenPoints(A(work, 0x12C), A(work, 0x8C), A(work, 0x98), 0.0f, 120.0f);
                vecCopy(A(work, 0x38), A(work, 0x8C));
                vecCopy(A(work, 0x38), A(work, 0x144));
                vecCopy(A(work, 0x100), A(work, 0x168));
                calcArcPointBetweenPoints(A(work, 0x150), A(work, 0x8C), A(work, 0x100), 0.0f, 60.0f);
                calcArcPointBetweenPoints(A(work, 0x15C), A(work, 0x8C), A(work, 0x100), 0.0f, 120.0f);
                H(work, 0x10C) = 15; H(P(work, 0x178), 0x20) = 15;
            }
            if (!(W(P(work, 0x178), 0x10) & 0x10000000)) bActorHideAllStatusPanels();
            F(work, 0xD8) = 0.0f;
        }
        if (H(work, 0x10E) != 1) break;
    case 1:
        if (H(work, 0x10C) != 0) {
            fn_80291700(A(work, 0x144), A(work, 0x38), 0, F(work, 0xD8));
            fn_80291700(A(work, 0x114), A(work, 0x20), 0, F(work, 0xD8));
            F(work, 0xD8) += 0.06666667f;
            H(work, 0x10C)--;
        } else {
            matrixBuildTranslateRotY(actorInverseMatrix, A(WORK(actorTask), 0x1C), A(WORK(actorTask), 0x28), 0);
            njInvertMatrix(actorInverseMatrix);
            transformPointByMatrix(A(work, 0x20), &localEye, actorInverseMatrix);
            F(work, 0xDC) = localEye.x >= 0.0f ? -2.0f : 2.0f;
            vecCopy(A(work, 0x98), A(work, 0x20));
            vecCopy(A(work, 0x100), A(work, 0x38));
            F(work, 0xD8) = 0.0f;
            W(actor, 0xF0) &= ~0x2000000;
            H(work, 0x10E) = 3;
        }
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        bActorHideAllStatusPanels();
        break;
    case 2:
        bActorHideAllStatusPanels();
        if (H(work, 0x10C) != 0) {
            bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(actorTask), 0), F(work, 0xD8), 0.0f);
            bActorGetModelNodeWorldPosition(actorTask, A(work, 0x38));
            vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
            H(work, 0x10C)--;
            break;
        }
        W(actor, 0xF0) &= ~0x2000000;
        H(work, 0x10E) = 3;
    case 3:
        bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(actorTask), 0), F(work, 0xD8), 0.0f);
        bActorGetModelNodeWorldPosition(actorTask, A(work, 0x38));
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        break;
    }
    bCameraApplyActorProximityFade(B(actor, 0), -1);
}

static inline void steps(void *work)
{
    if (H(P(work, 0x178), 0x20) != 0) {
        vecBetweenPoints(A(work, 0x20), A(work, 0xF4), A(work, 0xA4));
        F(work, 0xA4) /= (f32)H(P(work, 0x178), 0x20);
        F(work, 0xA8) /= (f32)H(P(work, 0x178), 0x20);
        F(work, 0xAC) /= (f32)H(P(work, 0x178), 0x20);
        vecBetweenPoints(A(work, 0x38), A(work, 0x100), A(work, 0xB0));
        F(work, 0xB0) /= (f32)H(P(work, 0x178), 0x20);
        F(work, 0xB4) /= (f32)H(P(work, 0x178), 0x20);
        F(work, 0xB8) /= (f32)H(P(work, 0x178), 0x20);
    } else {
        vecCopy(A(work, 0xF4), A(work, 0x20));
        vecCopy(A(work, 0x100), A(work, 0x38));
    }
}

static inline s32 special(void *actor)
{
    switch (H(actor, 6)) {
    case 4: case 5: case 9: case 10: return 1;
    default: return 0;
    }
}

/* NON_MATCHING: bCameraUpdateClearPairArcShot - Retained addresses enlarge the frame after out-of-line arc and structure-copy probes. */
void bCameraUpdateClearPairArcShot(void *work)
{
    UnkTask *actorTask = T(work, 0x74);
    void *actor = ACTOR(actorTask);
    s32 hasExplicitAttackCamera = 0;
    s16 primaryActorId, secondaryActorId;
    bCameraWorkCopy savedCamera;
    bActorGetTargetTask(actorTask);
    if (H(actor, 6) == 4 && bCommandHasMatchingEntry(P(P(WORK(actorTask), 0x10), 0x30), 4, 0, 42, 3, 2, W(actor, 0x298)) != 0) hasExplicitAttackCamera = 1;
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
        if (bActionGetActiveActorPair(&primaryActorId, &secondaryActorId) != 0 && hasExplicitAttackCamera == 0) {
            savedCamera = *(bCameraWorkCopy *)A(lbl_80309EC8, 0x88);
            bCameraSetSlot(1, work);
            *(bCameraWorkCopy *)A(lbl_80309EC8, 0x88) = savedCamera;
        } else bCameraSetSlot(1, work);
        bCameraSelectClearPairArc(work);
        vecCopy(A(work, 0x38), A(work, 0x100));
        actorTask = T(work, 0x74);
        bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(actorTask), 0), 0.0f, 0.0f);
        bActorGetModelNodeWorldPosition(actorTask, A(work, 0x38));
        steps(work);
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        H(work, 0x10C) = H(P(work, 0x178), 0x1E);
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        H(work, 0x10E) = 1;
    case 1:
        if (H(work, 0x10C) != 0) {
            H(work, 0x10C)--;
            bCameraApplyActorProximityFade(B(actor, 0), -1);
            bCameraResetActorFadeById(C(actor, 0), 0);
            bActorSetStatusPanelVisibility(B(actor, 0), 0);
        } else {
            H(work, 0x10C) = H(P(work, 0x178), 0x20);
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            bCameraResetActorFadeById(C(actor, 0), 0);
            bCameraResetActorFadeById(C(actor, 4), 0);
            H(work, 0x10E) = 2;
            if (special(actor)) bActorSetStatusPanelVisibility(B(actor, 0), 1);
            bActorSetStatusPanelDisplayMode(B(actor, 0), 1);
        }
        break;
    case 2:
        if (H(work, 0x10C) != 0) {
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            bCameraResetActorFadeById(C(actor, 0), 0);
            bCameraResetActorFadeById(C(actor, 4), 1);
            vecAddAssign(A(work, 0xA4), A(work, 0x20));
            vecAddAssign(A(work, 0xB0), A(work, 0x38));
            vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
            H(work, 0x10C)--;
        } else {
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            bCameraResetActorFadeById(C(actor, 0), 0);
            bCameraResetActorFadeById(C(actor, 4), 1);
            if (!(W(P(work, 0x178), 0x10) & 0x10000000) && special(actor)) bActorSetStatusPanelVisibility(B(actor, 4), 1);
        }
        break;
    }
    if (bActionGetActiveActorPair(&primaryActorId, &secondaryActorId) != 0 && hasExplicitAttackCamera == 0) {
        vecCopy(A(lbl_80309EC8, 0xA8), A(work, 0x20));
        vecCopy(A(lbl_80309EC8, 0xC0), A(work, 0x38));
        copyAngles(A(lbl_80309EC8, 0xB4), A(work, 0x2C));
    } else *(bCameraWorkCopy *)A(lbl_80309EC8, 0x88) = *(bCameraWorkCopy *)work;
}

/* NON_MATCHING: bCameraUpdateElevatedPairShot - Selected-ID temporaries and stack allocation differ after signed-byte and state-shape probes. */
void bCameraUpdateElevatedPairShot(void *work)
{
    UnkTask *actorTask = T(work, 0x74);
    void *actor = ACTOR(actorTask), *occludingActor;
    bEffectVector3 firstPoint, secondPoint, pairMidpoint, firstOccluderPosition, secondOccluderPosition;
    f32 pairDistance, firstOccluderHeight, secondOccluderHeight;
    s8 firstOccluderId, secondOccluderId;
    u8 sightlineActorId, partnerActorId;
    bActorGetTargetTask(actorTask);
    if (H(work, 0x10E) != 0 &&
        (bActorIsTaskRegistered(C(work, 0x174)) == 0 || bActorIsTaskRegistered(C(work, 0x175)) == 0)) H(work, 0x10E) = 3;
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) >= H(P(work, 0x178), 0x18)) {
            B(work, 0x174) = B(actor, 0); B(work, 0x175) = B(actor, 4);
            bCameraSetSlot(1, work);
            F(work, 0xD8) = 90.0f * (rand() % 4) + 45.0f;
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            if (!(W(P(work, 0x178), 0x10) & 0x10000000)) {
                bActorSetStatusPanelDisplayMode(B(work, 0x174), 1);
                bActorSetStatusPanelVisibility(B(work, 0x174), 1);
                bActorSetStatusPanelVisibility(B(work, 0x175), 1);
            }
            H(work, 0x10E) = 1;
        } else {
            bActorSetStatusPanelVisibility(B(work, 0x174), 0); bActorSetStatusPanelVisibility(B(work, 0x175), 0);
            break;
        }
    case 1: case 2:
        bActorGetWorldPositionById(&firstPoint, B(work, 0x174));
        bActorCalcPairLineEndpoints(B(work, 0x174), B(work, 0x175), &firstPoint, &secondPoint);
        pairDistance = vecDistance3D(&firstPoint, &secondPoint);
        calcPointAroundSegmentMidpoint(A(work, 0x20), &firstPoint, &secondPoint, 0.0f, F(work, 0xD8), 0.4f * pairDistance + 15.0f);
        if (H(work, 0x10E) == 1) {
            sightlineActorId = B(work, 0x174); partnerActorId = B(work, 0x175);
            bActorGetWorldPositionById(&firstOccluderPosition, sightlineActorId);
            bCameraScoreActorSightlineClearance(&firstOccluderPosition, (s8)sightlineActorId, A(work, 0x20), &firstOccluderId);
            if (firstOccluderId >= 0 && firstOccluderId != (s8)partnerActorId) {
                actorTask = bActorGetTaskByIdOrDefault((u8)firstOccluderId); occludingActor = ACTOR(actorTask);
                vecCopy(A(WORK(actorTask), 0x1C), &firstOccluderPosition);
                firstOccluderHeight = F(occludingActor, 0x15C); firstOccluderPosition.y = firstOccluderHeight;
            } else firstOccluderHeight = 0.0f;
            sightlineActorId = B(work, 0x175); partnerActorId = B(work, 0x174);
            bActorGetWorldPositionById(&secondOccluderPosition, sightlineActorId);
            bCameraScoreActorSightlineClearance(&secondOccluderPosition, (s8)sightlineActorId, A(work, 0x20), &secondOccluderId);
            if (secondOccluderId >= 0 && secondOccluderId != (s8)partnerActorId) {
                actorTask = bActorGetTaskByIdOrDefault((u8)secondOccluderId); occludingActor = ACTOR(actorTask);
                vecCopy(A(WORK(actorTask), 0x1C), &secondOccluderPosition);
                secondOccluderHeight = F(occludingActor, 0x15C); secondOccluderPosition.y = secondOccluderHeight;
            } else secondOccluderHeight = 0.0f;
            F(work, 0xE0) = firstOccluderHeight >= secondOccluderHeight ? firstOccluderHeight : secondOccluderHeight;
            H(work, 0x10E) = 2;
        }
        F(work, 0x24) += F(work, 0xE0);
        F(work, 0x24) += 15.0f * (pairDistance / 72.0f) + 7.5f;
        vecMidpoint(&firstPoint, &secondPoint, &pairMidpoint);
        bActorGetModelNodeWorldPosition(bActorGetTaskByIdOrDefault(B(work, 0x174)), &firstPoint);
        bActorGetModelNodeWorldPosition(bActorGetTaskByIdOrDefault(B(work, 0x175)), &secondPoint);
        vecMidpoint(&firstPoint, &secondPoint, A(work, 0x38));
        F(work, 0x38) = pairMidpoint.x; F(work, 0x40) = pairMidpoint.z;
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
    case 3:
        bCameraResetActorFades(0);
        bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
        break;
    }
}

/* NON_MATCHING: bCameraUpdatePairArcShot - Inlined step setup retains different address registers after branch and member-address probes. */
void bCameraUpdatePairArcShot(void *work)
{
    UnkTask *task = T(work, 0x74);
    void *actor = ACTOR(task);
    bActorGetTargetTask(task);
    if (H(work, 0x10E) != 0 &&
        (bActorIsTaskRegistered(C(work, 0x174)) == 0 || bActorIsTaskRegistered(C(work, 0x175)) == 0)) H(work, 0x10E) = 3;
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
        B(work, 0x174) = B(actor, 0); B(work, 0x175) = B(actor, 4);
        bCameraSetSlot(1, work);
        curve(work, 0xF4);
        vecCopy(A(work, 0x38), A(work, 0x100));
        if (H(actor, 0x1C) == 6) {
            bCameraGetPosition(A(work, 0x20)); bCameraGetTarget(A(work, 0x38));
            steps(work);
            vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
            H(work, 0x10C) = H(P(work, 0x178), 0x1E);
        } else {
            task = T(work, 0x74);
            bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(task), 0), 0.0f, 0.0f);
            bActorGetModelNodeWorldPosition(task, A(work, 0x38));
            steps(work);
            vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
            H(work, 0x10C) = H(P(work, 0x178), 0x1E);
        }
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        H(work, 0x10E) = 1;
    case 1:
        if (H(work, 0x10C) != 0) {
            H(work, 0x10C)--;
            bCameraApplyActorProximityFade(B(actor, 0), -1);
            bCameraResetActorFadeById(C(actor, 0), 0);
            bActorSetStatusPanelVisibility(B(actor, 0), 0);
        } else {
            H(work, 0x10C) = H(P(work, 0x178), 0x20);
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            bCameraResetActorFadeById(C(actor, 0), 0);
            bCameraResetActorFadeById(C(actor, 4), 0);
            H(work, 0x10E) = 2;
            bActorSetStatusPanelVisibility(B(actor, 0), 1); bActorSetStatusPanelDisplayMode(B(actor, 0), 1);
        }
        break;
    case 2:
        if (H(work, 0x10C) != 0) {
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            vecAddAssign(A(work, 0xA4), A(work, 0x20));
            vecAddAssign(A(work, 0xB0), A(work, 0x38));
            vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
            H(work, 0x10C)--;
        } else {
            bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
            bActorSetStatusPanelVisibility(B(actor, 4), 1);
        }
    case 3:
        bCameraResetActorFadeById(C(actor, 0), 0); bCameraResetActorFadeById(C(actor, 4), 0);
        break;
    }
}

static inline void divide_target(void *work)
{
    F(work, 0xB0) /= (f32)H(P(work, 0x178), 0x20);
    F(work, 0xB4) /= (f32)H(P(work, 0x178), 0x20);
    F(work, 0xB8) /= (f32)H(P(work, 0x178), 0x20);
}

static inline void aim_actor(void *work, void *actor)
{
    bActorCalcRadialWorldPosition(A(work, 0x20), C(actor, 0), F(work, 0xD8), 0.0f);
    F(work, 0x24) += bCameraCalcHighActorVerticalOffset(work);
    vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
    bCameraApplyActorProximityFade(B(actor, 0), B(actor, 4));
    bCameraResetActorFadeById(C(actor, 0), 0); bCameraResetActorFadeById(C(actor, 4), 0);
}

/* NON_MATCHING: bCameraUpdateTargetPanShot - State-table destinations and address registers differ after switch and typed-address probes. */
void bCameraUpdateTargetPanShot(void *work)
{
    UnkTask *actorTask = T(work, 0x74), *targetTask;
    void *actor = ACTOR(actorTask);
    bEffectAngles angles;
    f32 viewYawDegrees;
    targetTask = bActorGetTargetTask(actorTask);
    if (actorTask == targetTask && H(work, 0x10E) == 0) {
        if (rand() % 2 != 0) H(work, 0x10E) = 10;
        else H(work, 0x10E) = 15;
    }
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
        bCameraSetSlot(1, work);
        vecCopy(A(WORK(actorTask), 0x1C), A(work, 0x38));
        bActorGetModelNodeWorldPosition(targetTask, A(work, 0x100));
        vecBetweenPoints(A(work, 0x38), A(work, 0x100), A(work, 0xB0));
        if (H(P(work, 0x178), 0x20) != 0) divide_target(work);
        vecAnglesFromPoints(&angles, A(work, 0x100), A(actor, 0x110));
        viewYawDegrees = angleToDegrees(angles.yaw) + 180.0f;
        F(work, 0xE4) = angleToDegrees(W(WORK(T(work, 0x74)), 0x2C));
        F(work, 0xD8) = viewYawDegrees - F(work, 0xE4);
        bActorCalcRadialWorldPosition(A(work, 0x20), C(actor, 0), F(work, 0xD8), 0.0f);
        F(work, 0x24) += bCameraCalcHighActorVerticalOffset(work);
        H(work, 0x10E) = 1;
        H(work, 0x10C) = H(P(work, 0x178), 0x1E);
    case 1:
        angleToDegrees(W(WORK(actorTask), 0x2C));
        if (H(work, 0x10C) != 0) {
            vecCopy(A(WORK(actorTask), 0x1C), A(work, 0x38));
            vecBetweenPoints(A(work, 0x38), A(work, 0x100), A(work, 0xB0));
            divide_target(work);
            H(work, 0x10C)--;
        } else if (vec3StepTowardTarget(A(work, 0x38), A(work, 0x100), A(work, 0xB0)) != 0) H(work, 0x10E) = 2;
        aim_actor(work, actor);
        break;
    case 15:
        bCameraSetSlot(1, work);
        F(work, 0x108) = F(work, 0x104) = F(work, 0x100) = 0.0f;
        H(work, 0x10E) = 2;
    case 2:
        angleToDegrees(W(WORK(actorTask), 0x2C));
        vecAnglesFromPoints(&angles, A(work, 0x100), A(WORK(T(work, 0x74)), 0x1C));
        viewYawDegrees = angleToDegrees(angles.yaw) + 180.0f;
        F(work, 0xE4) = angleToDegrees(W(WORK(T(work, 0x74)), 0x2C));
        F(work, 0xD8) = viewYawDegrees - F(work, 0xE4);
        aim_actor(work, actor);
        break;
    case 10:
        bCameraSetSlot(1, work);
        H(work, 0x10E) = 11;
    case 11:
        bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(actorTask), 0), 0.0f, 0.0f);
        bActorGetModelNodeWorldPosition(actorTask, A(work, 0x38));
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        break;
    }
}

static inline void target_height(void *work, UnkTask *task, void *actor, f32 orbitRadius)
{
    bActorCalcRadialWorldPosition(A(work, 0x20), C(actor, 0), F(work, 0xD8), orbitRadius);
    F(work, 0x24) += F(P(work, 0x178), 0x14);
    if (W(P(work, 0x178), 0x10) & 0x8000000) {
        F(work, 0x24) = F(P(work, 0x178), 0x14);
        vecCopy(A(WORK(T(work, 0x74)), 0x1C), A(work, 0x38));
        F(work, 0x3C) += F(P(work, 0x178), 0x14);
    } else bActorGetModelNodeWorldPosition(task, A(work, 0x38));
}

/* NON_MATCHING: bCameraUpdateOffsetActorShot - Angle-selector branches and address commoning differ after explicit-case and inline probes. */
void bCameraUpdateOffsetActorShot(void *work)
{
    UnkTask *actorTask;
    void *actor;
    f32 orbitRadius;
    switch (H(P(work, 0x178), 0x22)) {
    case 7: case 8:
        if (W(P(work, 0x178), 0x10) & 0x40000000) actorTask = T(work, 0x74);
        else actorTask = bActorGetTargetTask(T(work, 0x74));
        break;
    default:
        if (W(P(work, 0x178), 0x10) & 0x40000000) actorTask = bActorGetTargetTask(T(work, 0x74));
        else actorTask = T(work, 0x74);
        break;
    }
    actor = ACTOR(actorTask);
    switch (H(P(work, 0x178), 0x22)) {
    case 8: case 18: orbitRadius = 75.0f; break;
    default: orbitRadius = 45.0f; break;
    }
    orbitRadius *= 1.5f;
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
        bCameraSetSlot(1, work);
        F(work, 0xD8) = 0.0f;
        target_height(work, actorTask, actor, orbitRadius);
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        if (!(W(P(work, 0x178), 0x10) & 0x10000000)) bActorHideAllStatusPanels();
        H(work, 0x10E) = 1;
    case 1:
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        if (W(P(work, 0x178), 0x10) & 0x20000000) {
            target_height(work, actorTask, actor, orbitRadius);
            F(work, 0xD8) += 1.0f;
        }
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        if (!(W(P(work, 0x178), 0x10) & 0x10000000)) {
            if (!(W(work, 0x68) & 0x20000000)) bActorSetStatusPanelVisibility(B(actor, 0), 1);
            else bActorSetStatusPanelVisibility(B(actor, 0), 0);
        }
        break;
    }
    bCameraResetActorFadeById(C(actor, 0), 0);
}

/* NON_MATCHING: bCameraUpdateContinuousActorOrbitShot - Prior-state selection and retained addresses differ after branch and compiler probes. */
void bCameraUpdateContinuousActorOrbitShot(void *work)
{
    UnkTask *actorTask;
    void *actor, *previousCamera;
    if (W(P(work, 0x178), 0x10) & 0x40000000) actorTask = bActorGetTargetTask(T(work, 0x74));
    else actorTask = T(work, 0x74);
    actor = ACTOR(actorTask);
    if ((W(P(work, 0x178), 0x10) & 0x1000000) && H(work, 0x10E) != 0 && (W(actor, 0x50) & 0x40000000)) W(work, 0x68) |= 0x20000000;
    switch (H(work, 0x10E)) {
    case 0:
        if (H(work, 0x70) < H(P(work, 0x178), 0x18)) break;
        previousCamera = 0;
        if (H(lbl_80309EC8, 0x19A) == H(work, 0x112)) {
            switch (H(work, 0x112)) {
            case 15: case 16:
                if (C(work, 0x174) == C(lbl_80309EC8, 0x1FC)) previousCamera = A(lbl_80309EC8, 0x88);
                break;
            }
        }
        if (previousCamera != 0) F(work, 0xD8) = F(previousCamera, 0xD8);
        else F(work, 0xD8) = 0.0f;
        bCameraSetSlot(1, work);
        B(work, 0x174) = B(actor, 0);
        bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(actorTask), 0), F(work, 0xD8), 0.0f);
        bActorGetModelNodeWorldPosition(actorTask, A(work, 0x38));
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        if (!(W(P(work, 0x178), 0x10) & 0x10000000)) bActorHideAllStatusPanels();
        H(work, 0x10E) = 1;
    case 1:
        bCameraApplyActorProximityFade(B(actor, 0), -1);
        if (W(P(work, 0x178), 0x10) & 0x20000000) {
            bActorCalcRadialWorldPosition(A(work, 0x20), C(ACTOR(actorTask), 0), F(work, 0xD8), 0.0f);
            bActorGetModelNodeWorldPosition(actorTask, A(work, 0x38));
            if (W(P(work, 0x178), 0x10) & 0x2000000) F(work, 0xD8) += F(P(work, 0x178), 0x14);
            else F(work, 0xD8) += 1.0f;
        }
        vecAnglesFromPoints(A(work, 0x2C), A(work, 0x38), A(work, 0x20));
        if (!(W(P(work, 0x178), 0x10) & 0x10000000)) {
            if (H(P(work, 0x178), 0x22) == 16) bActorSetStatusPanelVisibility(B(actor, 0), 0);
            else if (!(W(work, 0x68) & 0x20000000)) bActorSetStatusPanelVisibility(B(actor, 0), 1);
            else bActorSetStatusPanelVisibility(B(actor, 0), 0);
        }
        *(bCameraWorkCopy *)A(lbl_80309EC8, 0x88) = *(bCameraWorkCopy *)work;
        break;
    }
    if (H(work, 0x10E) != 0) bCameraResetActorFadeById(C(actor, 0), 0);
}

/* NON_MATCHING: bCameraStartActionShot - Spawn temporaries and work-pointer loads differ after signature and default-first switch probes. */
void bCameraStartActionShot(s32 actorId, s32 transitionToActor)
{
    s16 transitionFrames = 1, shotMode;
    UnkTask *actorTask = bActorGetTaskByIdOrDefault(actorId), *cameraTask;
    void *actor, *request;
    if (actorTask == 0) return;
    actor = ACTOR(actorTask);
    if (W(actor, 0xEC) & 0x100000) return;
    if ((s8)transitionToActor == 0) {
        switch (H(actor, 6)) {
        default:
            shotMode = 2;
            transitionFrames = (s16)(s32)(vecDistance3D(A(WORK(actorTask), 0x1C), A(actor, 0x110)) / F(actor, 0x12C));
            transitionFrames = transitionFrames - transitionFrames % 2;
            break;
        case 4: case 8: shotMode = 14; break;
        case 5: shotMode = 1; break;
        case 29: shotMode = 1; break;
        case 12: shotMode = 15; break;
        case 17: shotMode = 16; break;
        }
    } else {
        W(actor, 0xF0) |= 0x2000000;
        shotMode = 17;
        if (W(actor, 0xF0) & 4) shotMode = 17;
    }
    memAllocFilled(&request, 0x24, 0);
    H(request, 0x22) = shotMode;
    switch (shotMode) {
    case 6: H(request, 0x1E) = transitionFrames / 2; H(request, 0x20) = transitionFrames / 2; break;
    }
    cameraTask = bEffectCreateCountedTask(bCameraSystemTask);
    memAllocFilled(&cameraTask->unk24, 0x17C, 0);
    P(WORK(cameraTask), 0x178) = request;
    T(WORK(cameraTask), 0x74) = actorTask;
    W(WORK(cameraTask), 0x6C) |= 0x80000000;
}

f32 bCameraCalcHighActorVerticalOffset(void *work)
{
    void *pointActor;
    void *actor = ACTOR(T(work, 0x74));
    UnkTask *pointTask;
    bEffectAngles angles;
    bEffectVector3 actorPoint, targetPoint;
    f32 pitchSine, pointDistance;
    pointTask = bActorGetTaskByIdOrDefault(B(actor, 0)); pointActor = ACTOR(pointTask);
    vecCopy(A(WORK(pointTask), 0x1C), &actorPoint); actorPoint.y = F(pointActor, 0x15C);
    if (C(actor, 4) == C(actor, 0)) targetPoint.x = targetPoint.y = targetPoint.z = 0.0f;
    else {
        pointTask = bActorGetTaskByIdOrDefault(B(actor, 4)); pointActor = ACTOR(pointTask);
        vecCopy(A(WORK(pointTask), 0x1C), &targetPoint); targetPoint.y = F(pointActor, 0x15C);
    }
    if (actorPoint.y > targetPoint.y) {
        targetPoint.y = 0.0f;
        vecAnglesFromPoints(&angles, &targetPoint, &actorPoint);
        pointDistance = vecDistance3D(&actorPoint, &targetPoint);
        pitchSine = njSin(angles.pitch);
        return pitchSine * pointDistance;
    }
    return 0.0f;
}

/* NON_MATCHING: bEffectRangeHitTask - Loop address registers and branch scheduling differ after counter-width and state probes. */
void bEffectRangeHitTask(UnkTask *task)
{
    void *work = WORK(task), *actor = ACTOR(T(work, 0x18));
    s8 areaSelectionFlag = 0;
    s16 targetIndex;
    switch (STATE(task)) {
    case 0:
        W(actor, 0xEC) |= 0x80000;
        W(actor, 0xEC) |= 0x40000;
        B(work, 0x14) = B(actor, 4);
        if (W(P(work, 0x20), 0x10) & 0x4000) areaSelectionFlag = 1;
        C(work, 0x12) = bActorCollectOpponentsInGridArea(T(work, 0x18), (s16 *)A(work, 2),
            (s8)H(P(work, 0x20), 0x20), (s8)H(P(work, 0x20), 0x22), 0, areaSelectionFlag);
        STATE(task) = 2;
        break;
    case 2:
        if (H(P(work, 0x20), 0x14) < H(P(work, 0x20), 0x16)) {
            if (H(work, 0) < H(P(work, 0x20), 0x14)) break;
            bCommandDispatchActionRanges(bActorGetTaskByIdOrDefault(B(work, 0x14)), H(P(work, 0x20), 0x18), H(P(work, 0x20), 0x1A),
                P(lbl_8030A10C, 0xC), P(lbl_8030A10C, 0x180));
            STATE(task) = 3;
        } else STATE(task) = 3;
    case 3:
        if (H(work, 0) != H(P(work, 0x20), 0x16)) break;
        for (targetIndex = 0; targetIndex < C(work, 0x12); targetIndex++) {
            UnkTask *targetTask = bActorGetTaskByIdOrDefault((s8)H(work, 2 + targetIndex*2));
            if (!(W(P(work, 0x20), 0x10) & 0x8000)) {
                bCommandDispatchActionRanges(targetTask, H(P(work, 0x20), 0x18), (s16)(H(P(work, 0x20), 0x1A) + 100),
                    P(lbl_8030A10C, 0xC), P(lbl_8030A10C, 0x180));
            }
            B(actor, 0x5A) = H(work, 2 + targetIndex*2);
            W(actor, 0xEC) |= 0x80;
            bActorApplyActionWithTemporaryKey(T(work, 0x18), H(P(work, 0x20), 0x18), H(P(work, 0x20), 0x1A), 1);
            W(actor, 0xEC) &= ~0x80;
        }
        STATE(task) = 250;
        break;
    case 5:
        if (W(lbl_8030A10C, 0x1CC) & 0x20) {
            STATE(task) = 3;
            H(work, 0) = H(P(work, 0x20), 0x16);
        }
        break;
    case 250:
        bActorFlushPendingActionCompletion(actor);
        finish(task);
        return;
    }
    H(work, 0)++;
    if (H(P(work, 0x20), 6) & 0x2000) {
        if (STATE(task) != 2 && STATE(task) != 3) W(lbl_8030A10C, 0x1CC) |= 0x10;
        if ((W(lbl_8030A10C, 0x1CC) & 0x80) && !(W(lbl_8030A10C, 0x1CC) & 0x20)) {
            switch (STATE(task)) {
            case 2: case 3: STATE(task) = 5; break;
            }
        }
    }
}

static inline void draw_effect(void *work, void *shadowState, f32 alphaOffset, void *matrix, void *drawState)
{
    u8 savedDrawMode;
    drawStateInitDefault(drawState);
    savedDrawMode = B(work, 0x44);
    bEffectApplyDrawState(drawState, alphaOffset, W(P(shadowState, 0x18), 0x10), A(work, 0x44));
    if (drawStatePush(drawState) != 0) {
        fn_80299040(P(work, 8));
        drawTransformedObjectFacing(work, 0, matrix, 0, 0, 0, 0.0f);
        drawStatePop(0);
    }
    B(work, 0x44) = savedDrawMode;
}

/* NON_MATCHING: bEffectActorShadowTask - Byte-to-float conversion and drawing temporaries differ after layout, inline and member-address probes. */
void bEffectActorShadowTask(UnkTask *task)
{
    void *work = WORK(task), *shadowState = P(work, 0x4C);
    void *actor = ACTOR(T(shadowState, 4)), *ownerWork;
    f32 alphaOffset;
    s16 anchorIndex;
    s32 savedObjectFlags;
    f32 shadowDepth;
    bEffectVector3 anchorPoints[3];
    u8 drawState[0x24];
    if ((W(actor, 0xEC) & 0x400000) && !(W(actor, 0x50) & 0x80000)) STATE(task) = 250;
    ownerWork = WORK(T(shadowState, 4));
    switch (STATE(task)) {
    case 0:
        STATE(task) = 1;
        B(shadowState, 0x14) = B(actor, 0);
    case 1:
        /* [V] main initializes GQR2 to unscaled unsigned-byte conversion;
         * the reference quantized load converts the old counter alphaOffset. */
        shadowDepth = depth(B(lbl_80302B38, B(shadowState, 0x14)));
        B(lbl_80302B38, B(shadowState, 0x14))++;
        F(P(shadowState, 0x18), 0x20) = shadowDepth;
        switch (H(P(shadowState, 0x18), 0x40)) {
        case 2:
            if (H(P(shadowState, 0x18), 0x14) != 0) {
                bEffectCreatePlacementMatrix(W(P(shadowState, 0x18), 0x10), T(shadowState, 4), H(P(shadowState, 0x18), 0x14), A(shadowState, 8));
                break;
            }
        case 0:
            P(shadowState, 8) = fn_801E1C7C(0x40);
            matrixBuildTranslateRotY(P(shadowState, 8), A(ownerWork, 0x1C), A(ownerWork, 0x28), 0);
            vecCopy(A(P(shadowState, 0x18), 0x1C), A(work, 0x1C));
            break;
        case 1:
            for (anchorIndex = 0; anchorIndex < 3; anchorIndex++) {
                if (H(P(shadowState, 0x18), 0x14 + anchorIndex*2) != 0) bEffectCreatePlacementMatrix(W(P(shadowState, 0x18), 0x10), T(shadowState, 4), H(P(shadowState, 0x18), 0x14 + anchorIndex*2), A(shadowState, 8 + anchorIndex*4));
            }
            break;
        }
        vecCopy(A(P(shadowState, 0x18), 0x48), A(work, 0x34));
        F(shadowState, 0) = F(P(shadowState, 0x18), 0x44);
        STATE(task) = 3;
        break;
    case 3: case 5:
        if (F(shadowState, 0) > F(actor, 0x164)) alphaOffset = F(actor, 0x164);
        else alphaOffset = F(shadowState, 0);
        if (F(actor, 0x208) < alphaOffset) alphaOffset = F(actor, 0x208);
        if (STATE(task) == 5 && alphaOffset <= -0.8f) { STATE(task) = 250; break; }
        if (alphaOffset <= -1.0f) break;
        savedObjectFlags = drawGetObjectFlags();
        drawSetObjectFlags(0x08004000);
        drawQueueForceNearSortDepth();
        switch (H(P(shadowState, 0x18), 0x40)) {
        case 0:
            vecCopy(A(P(shadowState, 0x18), 0x1C), A(work, 0x1C));
            vecCopy(A(P(shadowState, 0x18), 0x48), A(work, 0x34));
            if (P(shadowState, 8) != 0) matrixBuildTranslateRotY(P(shadowState, 8), A(ownerWork, 0x1C), A(ownerWork, 0x28), 0);
            draw_effect(work, shadowState, alphaOffset, P(shadowState, 8), drawState);
            break;
        case 1:
            for (anchorIndex = 0; anchorIndex < 3; anchorIndex++) {
                if (P(shadowState, 8 + anchorIndex*4) != 0) transformPointByMatrix(A(P(shadowState, 0x18), 0x1C + anchorIndex*12), &anchorPoints[anchorIndex], P(shadowState, 8 + anchorIndex*4));
                else vecCopy(A(P(shadowState, 0x18), 0x1C + anchorIndex*12), &anchorPoints[anchorIndex]);
                anchorPoints[anchorIndex].y = F(P(shadowState, 0x18), 0x20);
            }
            vecCopy(&anchorPoints[0], A(work, 0x1C));
            vecAnglesFromPoints(A(work, 0x28), &anchorPoints[1], &anchorPoints[0]);
            F(work, 0x3C) = F(P(shadowState, 0x18), 0x50) * vecDistance3D(&anchorPoints[0], &anchorPoints[1]) / 15.0f;
            F(work, 0x34) = F(P(shadowState, 0x18), 0x48);
            W(work, 0x28) = 0; W(work, 0x30) = 0;
            draw_effect(work, shadowState, alphaOffset, 0, drawState);
            break;
        case 2:
            if (P(shadowState, 8) != 0) transformPointByMatrix(A(P(shadowState, 0x18), 0x1C), &anchorPoints[0], P(shadowState, 8));
            else vecCopy(A(P(shadowState, 0x18), 0x1C), &anchorPoints[0]);
            anchorPoints[0].y = F(P(shadowState, 0x18), 0x20);
            vecCopy(&anchorPoints[0], A(work, 0x1C));
            vecCopy(A(ownerWork, 0x1C), &anchorPoints[1]);
            anchorPoints[1].y = anchorPoints[0].y;
            vecAnglesFromPoints(A(work, 0x28), &anchorPoints[1], &anchorPoints[0]);
            F(work, 0x3C) = F(P(shadowState, 0x18), 0x50) * vecDistance3D(&anchorPoints[0], &anchorPoints[1]) / 15.0f;
            F(work, 0x34) = F(P(shadowState, 0x18), 0x48);
            W(work, 0x28) = 0; W(work, 0x30) = 0;
            draw_effect(work, shadowState, alphaOffset, 0, drawState);
            break;
        }
        if (savedObjectFlags != -1) { drawSetObjectFlags(savedObjectFlags); drawQueueClearSortOverride(); }
        if (lbl_80347394 != 0 && (W(padButtonRepeatStates, 0x48) & 0x1000) && (W(padButtonRepeatStates, 0x48) & 0x20)) STATE(task) = 250;
        if ((W(actor, 0xEC) & 0x100) && bActorModelFileNameToPartyIndex(A(P(ownerWork, 0x10), 0xC)) < 0) STATE(task) = 5;
        break;
    case 250:
        switch (H(P(shadowState, 0x18), 0x40)) {
        case 2:
            if (P(shadowState, 8) != 0) bEffectFreePlacementMatrix(W(P(shadowState, 0x18), 0x10), T(shadowState, 4), H(P(shadowState, 0x18), 0x14), A(shadowState, 8));
            break;
        case 0:
            if (P(shadowState, 8) != 0) memFree(P(shadowState, 8));
            break;
        case 1:
            for (anchorIndex = 0; anchorIndex < 3; anchorIndex++) {
                if (P(shadowState, 8 + anchorIndex*4) != 0) bEffectFreePlacementMatrix(W(P(shadowState, 0x18), 0x10), T(shadowState, 4), H(P(shadowState, 0x18), 0x14 + anchorIndex*2), A(shadowState, 8 + anchorIndex*4));
            }
            break;
        }
        memFree(shadowState);
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: bEffectTimedTargetActionSubtypeTask - Table-loop address registers differ after counter-width, loop and compiler probes. */
void bEffectTimedTargetActionSubtypeTask(UnkTask *task)
{
    void *work = WORK(task), *targetActor;
    UnkTask *targetTask;
    s16 scheduleIndex, actionKind, actionSubtype;
    switch (STATE(task)) {
    case 0:
        for (scheduleIndex = 0; scheduleIndex < 10; scheduleIndex++) {
            if (H(P(work, 0x10), 0x3C + scheduleIndex*2) == 0) {
                if (scheduleIndex == 0) { STATE(task) = 250; return; }
                H(work, 2) = H(P(work, 0x10), 0x3A + scheduleIndex*2);
                break;
            }
        }
        T(work, 8) = bActorGetTargetTask(T(work, 4));
        P(work, 0xC) = ACTOR(T(work, 8));
        STATE(task) = 1;
    case 1:
        if (H(work, 0) > H(work, 2) || H(P(work, 0xC), 6) == 14) { STATE(task) = 250; break; }
        for (scheduleIndex = 0; scheduleIndex < 10; scheduleIndex++) {
            if (H(P(work, 0x10), 0x3C + scheduleIndex*2) != 0 && H(work, 0) == H(P(work, 0x10), 0x3C + scheduleIndex*2)) {
                W(P(work, 0xC), 0xEC) |= 1;
                if (bActorPlayMotionByAction(T(work, 8), H(P(work, 0x10), 0x14 + scheduleIndex*2), H(P(work, 0x10), 0x28 + scheduleIndex*2)) == 0) {
                    W(P(work, 0xC), 0xEC) &= ~1;
                } else {
                    targetTask = T(work, 8); targetActor = ACTOR(targetTask);
                    actionSubtype = H(P(work, 0x10), 0x28 + scheduleIndex*2); actionKind = H(P(work, 0x10), 0x14 + scheduleIndex*2);
                    W(targetActor, 0xF0) |= 8;
                    bStdDispatchCommandForAction(targetTask, actionKind, actionSubtype, 14, 3, P(P(WORK(targetTask), 0x10), 0x30));
                    if (!(W(targetActor, 0xF0) & 0x800)) {
                        if (actionKind == 14 && !(W(targetActor, 0xEC) & 0x100)) actionKind = 32;
                        bStdDispatchCommandForAction(targetTask, actionKind, actionSubtype, 54, 3, P(P(WORK(targetTask), 0x10), 0x30));
                    }
                }
            }
        }
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x10), &STATE(task));
}

/* NON_MATCHING: bEffectTimedTargetActionTask - Table-loop register allocation and scheduling differ after counter-width and terminal-entry probes. */
void bEffectTimedTargetActionTask(UnkTask *task)
{
    void *work = WORK(task), *targetActor;
    UnkTask *targetTask;
    s16 scheduleIndex, actionKind;
    switch (STATE(task)) {
    case 0:
        for (scheduleIndex = 0; scheduleIndex < 10; scheduleIndex++) {
            if (H(P(work, 0x10), 0x28 + scheduleIndex*2) == 0) {
                if (scheduleIndex == 0) { STATE(task) = 250; return; }
                H(work, 2) = H(P(work, 0x10), 0x26 + scheduleIndex*2);
                break;
            }
        }
        if (scheduleIndex == 10) H(work, 2) = H(P(work, 0x10), 0x26 + scheduleIndex*2);
        T(work, 8) = bActorGetTargetTask(T(work, 4));
        P(work, 0xC) = ACTOR(T(work, 8));
        STATE(task) = 1;
    case 1:
        if (H(work, 0) > H(work, 2) || H(P(work, 0xC), 6) == 14) { STATE(task) = 250; break; }
        for (scheduleIndex = 0; scheduleIndex < 10; scheduleIndex++) {
            if (H(P(work, 0x10), 0x28 + scheduleIndex*2) != 0 && H(work, 0) == H(P(work, 0x10), 0x28 + scheduleIndex*2)) {
                W(P(work, 0xC), 0xEC) |= 1;
                if (bActorPlayMotionByAction(T(work, 8), H(P(work, 0x10), 0x14 + scheduleIndex*2), -1) == 0) {
                    W(P(work, 0xC), 0xEC) &= ~1;
                } else {
                    targetTask = T(work, 8); targetActor = ACTOR(targetTask);
                    actionKind = H(P(work, 0x10), 0x14 + scheduleIndex*2);
                    W(targetActor, 0xF0) |= 8;
                    bStdDispatchCommandForAction(targetTask, actionKind, 0, 14, 3, P(P(WORK(targetTask), 0x10), 0x30));
                    if (!(W(targetActor, 0xF0) & 0x800)) {
                        if (actionKind == 14 && !(W(targetActor, 0xEC) & 0x100)) actionKind = 32;
                        bStdDispatchCommandForAction(targetTask, actionKind, 0, 54, 3, P(P(WORK(targetTask), 0x10), 0x30));
                    }
                }
            }
        }
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    H(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x10), &STATE(task));
}

void bEffectActorFadeOutTask(UnkTask *task)
{
    void *work = WORK(task), *fadeState = P(work, 0x4C), *actor;
    u8 actorId;
    switch (STATE(task)) {
    case 0:
        actor = ACTOR(T(fadeState, 4));
        W(actor, 0xEC) |= 0x40000;
        B(fadeState, 0x10) = B(actor, 0);
        STATE(task) = 1;
    case 1:
        if (bActorTaskExists((s8)(actorId = B(fadeState, 0x10))) == 0) { STATE(task) = 250; return; }
        actor = ACTOR(T(fadeState, 4));
        if (H(fadeState, 0) == H(P(fadeState, 0x14), 0x14)) {
            F(fadeState, 0xC) = -1.0f / (f32)(H(P(fadeState, 0x14), 0x16) - H(P(fadeState, 0x14), 0x14));
            W(actor, 0xEC) |= 0x20000000;
            W(actor, 0xF0) |= 0x80000000;
            W(actor, 0x50) |= 0x40000;
            STATE(task) = 3;
        } else { F(actor, 0x164) = 0.0f; break; }
    case 3:
        if (bActorTaskExists((s8)(actorId = B(fadeState, 0x10))) == 0) { STATE(task) = 250; return; }
        actor = ACTOR(T(fadeState, 4));
        if (H(fadeState, 0) >= H(P(fadeState, 0x14), 0x16)) {
            STATE(task) = 4;
            F(actor, 0x164) = -1.0f;
        } else {
            if (F(fadeState, 8) > -1.0f) F(fadeState, 8) += F(fadeState, 0xC);
            F(actor, 0x164) = F(fadeState, 8);
            break;
        }
    case 4:
        if (H(fadeState, 0) < H(P(fadeState, 0x14), 0x2A)) break;
        STATE(task) = 250;
    case 250:
        if (bActorTaskExists((s8)(actorId = B(fadeState, 0x10))) != 0) {
            actor = ACTOR(T(fadeState, 4));
            if (lbl_80347394 != 0) { F(actor, 0x164) = 0.0f; W(actor, 0xEC) &= ~0x20000000; }
            W(actor, 0xEC) &= ~0x40000;
            if (W(P(fadeState, 0x14), 0x10) & 0x40000000) {
                STATE(task) = 5;
                W(actor, 0xEC) |= 0x100;
                return;
            }
        }
        memFree(fadeState);
        finish(task);
        return;
    case 5:
        if (bIsPresentationWorkIdle() != 0) {
            actor = ACTOR(T(fadeState, 4));
            bActorRecordCompletedAction(actor);
            bActorGridRemoveId(B(actor, 0));
            W(actor, 0xEC) |= 0x400000;
            memFree(fadeState);
            finish(task);
        }
        return;
    }
    H(fadeState, 0)++;
}

void bCameraGetActorRadialView(void *eyePosition, void *targetPosition, UnkTask *task, f32 yawDegrees)
{
    bActorCalcRadialWorldPosition(eyePosition, C(ACTOR(task), 0), yawDegrees, 0.0f);
    bActorGetModelNodeWorldPosition(task, targetPosition);
}

BOOL bEffectEnsureScreenCapture(void)
{
    if (texEnsureScreenCapture(1) == 0) return texEnsureScreenCapture(1) != 0;
    return 1;
}

void bEffectTemporaryActorOffsetTask(UnkTask *task)
{
    void *work = WORK(task);
    bEffectVector3 offsetWorldPosition;
    switch (STATE(task)) {
    case 0:
        if (UH(work, 0) != H(P(work, 0x14), 0x14)) break;
        vecCopy(A(WORK(T(work, 4)), 0x1C), A(work, 8));
        taskLocalToWorldPoint(A(P(work, 0x14), 0x18), &offsetWorldPosition, T(work, 4));
        vecCopy(&offsetWorldPosition, A(WORK(T(work, 4)), 0x1C));
        W(ACTOR(T(work, 4)), 0xF0) |= 0x40000000;
        STATE(task) = 1;
    case 1:
        if (UH(work, 0) != H(P(work, 0x14), 0x16)) break;
        vecCopy(A(work, 8), A(WORK(T(work, 4)), 0x1C));
        W(ACTOR(T(work, 4)), 0xF0) &= ~0x40000000;
        STATE(task) = 250;
        break;
    case 249: case 250:
        finish(task);
        return;
    }
    UH(work, 0)++;
    bEffectCheckRestoreAbort(P(work, 0x14), &STATE(task));
}
