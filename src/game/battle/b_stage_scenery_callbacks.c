#include "game/battle/b_stage_scenery_callbacks.h"
#include "game/memory.h"

/* [V] Byte offsets preserve the different work overlays used by the callbacks. */
#define A(p, o) ((u8 *)(p) + (o))
#define P(p, o) (*(void **)A(p, o))
#define W(p, o) (*(u32 *)A(p, o))
#define H(p, o) (*(s16 *)A(p, o))
#define U(p, o) (*(u16 *)A(p, o))
#define F(p, o) (*(f32 *)A(p, o))
#define B(p, o) (*(u8 *)A(p, o))

extern bStageSceneryFadeStateView lbl_80309E5C;
extern u8 lbl_80309E88[];
extern void vecCopy(const void *, void *);
extern s16 bCountModelTextureChunks(void *);
extern f32 njUnitVector(f32 *);
extern void *bSceneControlGetParams(s32);
extern void *bSceneControlGetPauseState(s16);
extern void bCameraGetAngles(s32 *);
extern void DCStoreRange(void *, u32);
extern void GXInvalidateVtxCache(void);
extern f32 njSin(s32);
extern void modelApplyStripUvScroll(void *, void *, s32);
extern void deformComputeVertexDistances(void *, void *);
extern void deformCaptureRestPositions(void *, void *);
extern s32 bActorIsTaskRegistered(s16);
extern void applyVertexSineWaveDeform(void *, void *, f32);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void drawStatePop(void *);
extern void renderApplyFog(void *);
extern u32 drawGetObjectFlags(void);
extern void drawSetObjectFlags(u32);
extern void nodeFindLastModelNode(void *, void **);
extern s32 bStageGetCameraFade(f32 *, f32 *, u8);
extern void bStageScaleVertexAlpha(void *, void *, f32);
extern void fn_80299040(void *);
extern void bStageDrawStaticModel(void *);
extern void bStageDrawAnimatedModel(void *, f32);
extern void bActorPopRenderParameters(void);
extern void disableFog(void);

/* [V] Complete owned .data contribution, including its terminating null. */
UnkTaskCallback bStageSceneryCallbacks[14] = {
    bStageSceneryDrawTask, bStageSceneryCameraFadeDrawTask, bStageSceneryVertexFadeDrawTask, bStageSceneryCameraFadeStaticDrawTask,
    bStageSceneryWaveDeformTask, bStageSceneryUvScrollTask, bStageSceneryRotateTask, bStageSceneryHeightToZeroTask,
    bStageScenerySineHeightTask, bStageSceneryFlipbookTask, bStageSceneryYawBillboardTask, bStageSceneControlPathTask,
    bStageSceneryMoveTask, 0
};

s32 bStageStepSceneryFade(UnkTask *task, s16 cameraFade)
{
    void *fadeWork = P(task->unk24, 0x4C);
    s32 visible = 1;
    s32 fadeFlag = 0;
    u32 flags;
    s16 fadeMode = 0;
    f32 fadeStep;

    if (cameraFade == 0) {
        flags = lbl_80309E5C.flags;
        fadeStep = lbl_80309E5C.sceneryFadeStep;
        if (flags & 0x20000000) { fadeMode = 2; fadeFlag = 0x20000000; }
        else if (flags & 0x10000000) { fadeMode = 1; fadeFlag = 0x10000000; }
    } else {
        flags = lbl_80309E5C.flags;
        fadeStep = lbl_80309E5C.cameraFadeStep;
        if (flags & 0x80000000) { fadeMode = 2; fadeFlag = 0x80000000; }
        else if (flags & 0x40000000) { fadeMode = 1; fadeFlag = 0x40000000; }
    }
    if (fadeMode == 2) {
        if (!(lbl_80309E5C.flags & 0x01000000)) {
            F(fadeWork, 0x10) += fadeStep;
            if (F(fadeWork, 0x10) <= -1.0f) {
                F(fadeWork, 0x10) = -1.0f;
                visible = 0;
            }
        } else {
            W(fadeWork, 0x44) = 0xFF;
            F(fadeWork, 0x48) -= fadeStep;
            if (F(fadeWork, 0x48) >= 1.0f) {
                W(fadeWork, 0x40) = 0;
                F(fadeWork, 0x48) = 1.0f;
                visible = 0;
            } else W(fadeWork, 0x40) = 1;
        }
    } else if (fadeMode == 1) {
        if (!(lbl_80309E5C.flags & 0x01000000)) {
            F(fadeWork, 0x10) += fadeStep;
            if (F(fadeWork, 0x10) >= 0.0f) {
                F(fadeWork, 0x10) = 0.0f;
                flags = lbl_80309E5C.flags;
                lbl_80309E5C.flags = flags & ~fadeFlag;
            }
        } else {
            s32 fogEnabled = 1;
            W(fadeWork, 0x40) = fogEnabled;
            W(fadeWork, 0x44) = 0xFF;
            F(fadeWork, 0x48) -= fadeStep;
            if (F(fadeWork, 0x48) <= 0.0f) {
                fogEnabled = 0;
                W(fadeWork, 0x40) = fogEnabled;
                F(fadeWork, 0x48) = 0.0f;
                flags = lbl_80309E5C.flags;
                lbl_80309E5C.flags = flags & ~fadeFlag;
            } else W(fadeWork, 0x40) = fogEnabled;
        }
    } else {
        if (!(W(fadeWork, 0x50) & 0x80000000)) F(fadeWork, 0x10) = 0.0f;
        F(fadeWork, 0x14) = 0.0f;
        F(fadeWork, 0x18) = 0.0f;
        F(fadeWork, 0x1C) = 0.0f;
        if (lbl_80309E5C.flags & 0x01000000) {
            if (lbl_80309E5C.flags & 0x08000000) {
                W(fadeWork, 0x40) = 1;
                W(fadeWork, 0x44) = lbl_80309E5C.fogColor;
                F(fadeWork, 0x48) = lbl_80309E5C.fogDistanceScale;
            } else {
                W(fadeWork, 0x40) = 0;
                F(fadeWork, 0x48) = 0.0f;
            }
        }
    }
    return visible;
}

#pragma dont_inline on
void bStageRestartSceneryMove(UnkTask *task)
{
    void *moveWork = P(task->unk24, 0x4C);
    void *model = P(moveWork, 0);
    void *fadeWork = P(moveWork, 4);
    H(moveWork, 0x4C)++;
    if (H(moveWork, 0xA) != -1 && H(moveWork, 0x4C) > H(moveWork, 0xA)) {
        task->unk19[0] = 3;
    } else {
        H(moveWork, 0x4E) = 0;
        if (0.0f != F(moveWork, 0x44)) {
            F(fadeWork, 0x10) = -1.0f;
            H(moveWork, 0x48) = 0;
        } else H(moveWork, 0x48) = 1;
        vecCopy(A(moveWork, 0x18), A(model, 0x1C));
        task->unk19[0] = 2;
    }
}

#pragma dont_inline reset
s32 bStageCanFadeVertexAlpha(void *node)
{
    if (P(node, 4) != 0 && bCountModelTextureChunks(node) != 0) {
        switch (H(P(P(node, 4), 0), 0) & 0xFF) {
        case 0x2A: return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: bStageSceneryMoveTask - Movement conversions, register allocation and comparison layout differ after inline-off, loop and eager-load probes; all five states and transition calls were reviewed. */
void bStageSceneryMoveTask(UnkTask *task)
{
    void *moveWork = P(task->unk24, 0x4C);
    void *fadeWork = P(moveWork, 4);
    void *parameters = A(moveWork, 8);
    void *model = P(moveWork, 0);
    W(fadeWork, 0x50) |= 0x80000000;
    switch (task->unk19[0]) {
    case 0: {
        f32 direction[3];
        if (H(parameters, 0x1C) == 0) task->unk19[0] = 3;
        direction[0] = F(parameters, 4) - F(parameters, 0x10);
        direction[1] = F(parameters, 8) - F(parameters, 0x14);
        direction[2] = F(parameters, 0xC) - F(parameters, 0x18);
        njUnitVector(direction);
        F(moveWork, 0x2C) = direction[0] * H(parameters, 0x1C);
        F(moveWork, 0x30) = direction[1] * H(parameters, 0x1C);
        F(moveWork, 0x34) = direction[2] * H(parameters, 0x1C);
        F(moveWork, 0x38) = F(parameters, 4) - F(moveWork, 0x2C) * H(parameters, 0x1E);
        if (F(parameters, 4) != F(parameters, 0x10)) H(moveWork, 0x4A) = 0;
        F(moveWork, 0x3C) = F(parameters, 8) - F(moveWork, 0x30) * H(parameters, 0x1E);
        if (F(parameters, 8) != F(parameters, 0x14)) H(moveWork, 0x4A) = 1;
        F(moveWork, 0x40) = F(parameters, 0xC) - F(moveWork, 0x34) * H(parameters, 0x1E);
        if (F(parameters, 0xC) != F(parameters, 0x18)) H(moveWork, 0x4A) = 2;
        if (H(parameters, 0) == 0 && H(parameters, 0x1E) != 0)
            F(moveWork, 0x44) = 1.0f / H(parameters, 0x1E);
        if (0.0f != F(moveWork, 0x44)) {
            F(fadeWork, 0x10) = -1.0f;
            H(moveWork, 0x48) = 0;
        } else H(moveWork, 0x48) = 1;
        task->unk19[0] = 2;
        break;
    }
    case 2:
        switch (H(moveWork, 0x48)) {
        case 0:
            F(fadeWork, 0x10) += F(moveWork, 0x44);
            if (F(fadeWork, 0x10) >= 0.0f) {
                F(fadeWork, 0x10) = 0.0f;
                H(moveWork, 0x48) = 1;
            }
            break;
        case 1: {
            s16 comparisonAxis;
            s32 endpointReached;
            W(fadeWork, 0x50) &= ~0x80000000;
            if (0.0f != F(moveWork, 0x44)) {
                comparisonAxis = H(moveWork, 0x4A);
                if (F(parameters, 4 + comparisonAxis * 4) > F(parameters, 0x10 + comparisonAxis * 4))
                    endpointReached = F(model, 0x1C + comparisonAxis * 4) >= F(parameters, 4 + comparisonAxis * 4) ? 1 : 0;
                else endpointReached = F(model, 0x1C + comparisonAxis * 4) <= F(parameters, 4 + comparisonAxis * 4) ? 1 : 0;
                if (endpointReached == 1) H(moveWork, 0x48) = 2;
            } else {
                comparisonAxis = H(moveWork, 0x4A);
                if (F(parameters, 4 + comparisonAxis * 4) > F(parameters, 0x10 + comparisonAxis * 4))
                    endpointReached = F(model, 0x1C + comparisonAxis * 4) >= F(parameters, 4 + comparisonAxis * 4) ? 1 : 0;
                else endpointReached = F(model, 0x1C + comparisonAxis * 4) <= F(parameters, 4 + comparisonAxis * 4) ? 1 : 0;
                if (endpointReached == 1) {
                    if (H(parameters, 0x20) != 0) {
                        H(moveWork, 0x4E) = 0;
                        task->unk19[0] = 1;
                    } else bStageRestartSceneryMove(task);
                }
            }
            break;
        }
        case 2:
            F(fadeWork, 0x10) -= F(moveWork, 0x44);
            if (F(fadeWork, 0x10) <= -1.0f) {
                F(fadeWork, 0x10) = -1.0f;
                if (H(parameters, 0x20) != 0) {
                    H(moveWork, 0x4E) = 0;
                    task->unk19[0] = 1;
                } else bStageRestartSceneryMove(task);
            }
            break;
        }
        F(model, 0x1C) += F(moveWork, 0x2C);
        F(model, 0x20) += F(moveWork, 0x30);
        F(model, 0x24) += F(moveWork, 0x34);
        break;
    case 1:
        H(moveWork, 0x4E)++;
        if (H(moveWork, 0x4E) >= H(parameters, 0x20)) bStageRestartSceneryMove(task);
        break;
    case 3: F(fadeWork, 0x10) = -1.0f; break;
    case 4: task->unk18 |= 0x40; break;
    }
}

void bStageStepSceneControlPath(bStageSceneControlPathWork *pathWork, f32 *value)
{
    s16 axis = 0;
    value[0] += pathWork->step[0];
    value[1] += pathWork->step[1];
    value[2] += pathWork->step[2];
    if (0.0f != pathWork->step[0]) axis = 0;
    else if (0.0f != pathWork->step[1]) axis = 1;
    else if (0.0f != pathWork->step[2]) axis = 2;
    switch (pathWork->pathMode) {
    case 0:
        if (pathWork->step[axis] >= 0.0f) {
            if (value[axis] >= pathWork->endValue[axis]) vecCopy(pathWork->startValue, value);
        } else if (value[axis] <= pathWork->endValue[axis]) vecCopy(pathWork->startValue, value);
        break;
    case 1:
        if (pathWork->step[axis] >= 0.0f) {
            if (value[axis] >= pathWork->startValue[axis]) vecCopy(pathWork->endValue, value);
        } else if (value[axis] <= pathWork->startValue[axis]) vecCopy(pathWork->endValue, value);
        break;
    case 2: {
        s32 endpointReached = 0;
        if (pathWork->returning == 0) {
            if (pathWork->step[axis] >= 0.0f) {
                if (value[axis] >= pathWork->endValue[axis]) {
                    vecCopy(pathWork->endValue, value); pathWork->returning = 1; endpointReached = 1;
                }
            } else if (value[axis] <= pathWork->endValue[axis]) {
                vecCopy(pathWork->endValue, value); pathWork->returning = 1; endpointReached = 1;
            }
        } else {
            if (pathWork->step[axis] >= 0.0f) {
                if (value[axis] >= pathWork->startValue[axis]) {
                    vecCopy(pathWork->startValue, value); pathWork->returning = 0; endpointReached = 1;
                }
            } else if (value[axis] <= pathWork->startValue[axis]) {
                vecCopy(pathWork->startValue, value); pathWork->returning = 0; endpointReached = 1;
            }
        }
        if (endpointReached == 1) {
            pathWork->step[0] = -1.0f * pathWork->step[0];
            pathWork->step[1] = -1.0f * pathWork->step[1];
            pathWork->step[2] = -1.0f * pathWork->step[2];
        }
        break;
    }
    }
}

/* NON_MATCHING: bStageSceneControlPathTask - Float allocation and conversion scheduling differ after preloaded deltas, multiplication-order and scheduling probes; initialization fallthrough and pause paths were reviewed. */
void bStageSceneControlPathTask(UnkTask *task)
{
    bStageSceneControlPathWork *pathWork;
    void *controlTaskWork;
    if (lbl_80309E5C.flags & 0x02000000) return;
    pathWork = P(task->unk24, 0x4C);
    controlTaskWork = ((UnkTask *)P(lbl_80309E88, 4))->unk24;
    switch (task->unk19[0]) {
    case 0:
        pathWork->sceneControl = bSceneControlGetParams(0);
        vecCopy(A(pathWork->sceneControl, 0x3C), pathWork->startValue);
        {
            f32 dx = pathWork->endValue[0] - F(pathWork->sceneControl, 0x3C);
            f32 dy = pathWork->endValue[1] - F(pathWork->sceneControl, 0x40);
            f32 dz = pathWork->endValue[2] - F(pathWork->sceneControl, 0x44);
            pathWork->step[0] = dx / pathWork->durationFrames;
            pathWork->step[1] = dy / pathWork->durationFrames;
            pathWork->step[2] = dz / pathWork->durationFrames;
        }
        if (pathWork->pathMode == 1) {
            vecCopy(pathWork->endValue, A(pathWork->sceneControl, 0x3C));
            pathWork->step[0] = -1.0f * pathWork->step[0];
            pathWork->step[1] = -1.0f * pathWork->step[1];
            pathWork->step[2] = -1.0f * pathWork->step[2];
            pathWork->returning = 1;
        } else pathWork->returning = 0;
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        if (bSceneControlGetPauseState(H(controlTaskWork, 0x30)) == 0) bStageStepSceneControlPath(pathWork, (f32 *)A(controlTaskWork, 0x64));
        break;
    case 3: task->unk18 |= 0x40; break;
    }
}

/* NON_MATCHING: bStageSceneryYawBillboardTask - Hierarchy traversal and loop scheduling differ after indexed and pointer-walk forms; all three axes, four vertices and rotation cases were reviewed. */
void bStageSceneryYawBillboardTask(UnkTask *task)
{
    void *billboardWork = P(task->unk24, 0x4C);
    void *model = P(billboardWork, 0);
    void *rootNode = P(model, 0);
    void *lastNode = P(P(rootNode, 0x2C), 0x2C);
    void *vertices = P(P(lastNode, 4), 0);
    if (rootNode == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0: {
        f32 bakedPosition[3];
        s32 axis;
        f32 *modelPosition = (f32 *)A(model, 0x1C);
        for (axis = 0; axis < 3; axis++) {
            bakedPosition[axis] = F(P(P(P(model, 0), 0x2C), 0x2C), 8 + axis * 4) +
                (F(P(P(model, 0), 0x2C), 8 + axis * 4) +
                (modelPosition[axis] + F(P(model, 0), 8 + axis * 4)));
            if (axis == 0) {
                F(vertices, 8) -= F(P(lastNode, 4), 8);
                F(vertices, 0x20) -= F(P(lastNode, 4), 8);
                F(vertices, 0x38) -= F(P(lastNode, 4), 8);
                F(vertices, 0x50) -= F(P(lastNode, 4), 8);
                bakedPosition[axis] += F(P(lastNode, 4), 8);
                F(P(lastNode, 4), 8) = 0.0f;
            } else if (axis == 2) {
                F(vertices, 0x10) -= F(P(lastNode, 4), 0x10);
                F(vertices, 0x28) -= F(P(lastNode, 4), 0x10);
                F(vertices, 0x40) -= F(P(lastNode, 4), 0x10);
                F(vertices, 0x58) -= F(P(lastNode, 4), 0x10);
                bakedPosition[axis] += F(P(lastNode, 4), 0x10);
                F(P(lastNode, 4), 0x10) = 0.0f;
            }
            F(P(model, 0), 8 + axis * 4) = 0.0f;
            F(P(P(model, 0), 0x2C), 8 + axis * 4) = 0.0f;
            F(P(P(P(model, 0), 0x2C), 0x2C), 8 + axis * 4) = 0.0f;
            modelPosition[axis] = bakedPosition[axis];
        }
        task->unk19[0] = 1;
        /* fall through */
    }
    case 1: {
        s32 cameraAngles[3];
        bCameraGetAngles(cameraAngles);
        switch (H(billboardWork, 4)) {
        case 0: W(model, 0x2C) = cameraAngles[1] + 0x8000; break;
        case 1: W(model, 0x2C) = cameraAngles[1] + 0x4000; break;
        case 2: W(model, 0x2C) = cameraAngles[1]; break;
        case 3: W(model, 0x2C) = cameraAngles[1] - 0x4000; break;
        }
        break;
    }
    case 3: task->unk18 |= 0x40; break;
    }
}

/* NON_MATCHING: bStageSceneryFlipbookTask - Signed UV arithmetic allocation differs after ternary, explicit-branch and scheduling probes; frame wrap, terminal delay and exact cache range were reviewed. */
void bStageSceneryFlipbookTask(UnkTask *task)
{
    void *flipbookWork = P(task->unk24, 0x4C);
    void *node = P(task->unk24, 0);
    if (node == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0: {
        s16 previousFrame;
        s32 columns, rows, uvScale;
        s16 cellUvWidth, cellUvHeight, cellU0, cellV0, cellU1, cellV1, previousMidU, previousMidV;
        void *polygonChunks;
        if (H(flipbookWork, 0xC) == H(flipbookWork, 6) - 1) {
            if (H(flipbookWork, 0xA) >= H(flipbookWork, 8)) H(flipbookWork, 0xA) = 0;
            else { H(flipbookWork, 0xA)++; break; }
        }
        previousFrame = H(flipbookWork, 0xC);
        H(flipbookWork, 0xA) = 0;
        H(flipbookWork, 0xC)++;
        if (H(flipbookWork, 0xC) >= H(flipbookWork, 6)) H(flipbookWork, 0xC) = 0;
        columns = H(flipbookWork, 4) / H(flipbookWork, 0);
        rows = H(flipbookWork, 4) / H(flipbookWork, 2);
        uvScale = 0x100 / H(flipbookWork, 4);
        polygonChunks = P(P(node, 4), 4);
        cellUvWidth = H(flipbookWork, 0) * uvScale;
        cellUvHeight = H(flipbookWork, 2) * uvScale;
        previousMidU = H(flipbookWork, 0) / 2 + cellUvWidth * (previousFrame % columns);
        previousMidV = H(flipbookWork, 2) / 2 + cellUvHeight * (previousFrame / rows);
        cellU0 = cellUvWidth * (H(flipbookWork, 0xC) % columns);
        cellV0 = cellUvHeight * (H(flipbookWork, 0xC) / rows);
        cellU1 = cellUvWidth + cellU0 - 1;
        cellV1 = cellUvHeight + cellV0 - 1;
        if (H(polygonChunks, 0x1A) <= previousMidU) H(polygonChunks, 0x1A) = cellU0;
        else H(polygonChunks, 0x1A) = cellU1;
        if (H(polygonChunks, 0x1C) <= previousMidV) H(polygonChunks, 0x1C) = cellV0;
        else H(polygonChunks, 0x1C) = cellV1;
        if (H(polygonChunks, 0x20) <= previousMidU) H(polygonChunks, 0x20) = cellU0;
        else H(polygonChunks, 0x20) = cellU1;
        if (H(polygonChunks, 0x22) <= previousMidV) H(polygonChunks, 0x22) = cellV0;
        else H(polygonChunks, 0x22) = cellV1;
        if (H(polygonChunks, 0x26) <= previousMidU) H(polygonChunks, 0x26) = cellU0;
        else H(polygonChunks, 0x26) = cellU1;
        if (H(polygonChunks, 0x28) <= previousMidV) H(polygonChunks, 0x28) = cellV0;
        else H(polygonChunks, 0x28) = cellV1;
        if (H(polygonChunks, 0x2C) <= previousMidU) H(polygonChunks, 0x2C) = cellU0;
        else H(polygonChunks, 0x2C) = cellU1;
        if (H(polygonChunks, 0x2E) <= previousMidV) H(polygonChunks, 0x2E) = cellV0;
        else H(polygonChunks, 0x2E) = cellV1;
        /* [V] The flushed range ends at the last written halfword. */
        DCStoreRange(P(P(node, 4), 4), (u32)A(polygonChunks, 0x2E) - (u32)P(P(node, 4), 4));
        GXInvalidateVtxCache();
        break;
    }
    case 3: task->unk18 |= 0x40; break;
    }
}

void bStageScenerySineHeightTask(UnkTask *task)
{
    void *heightWork = P(task->unk24, 0x4C);
    void *model = P(heightWork, 0xC);
    if (P(model, 0) == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0:
        F(heightWork, 8) += F(heightWork, 4);
        if (F(heightWork, 8) >= 360.0f) F(heightWork, 8) -= 360.0f;
        F(model, 0x20) = F(heightWork, 0) * njSin((s32)(182.04445f * F(heightWork, 8)));
        break;
    case 3: task->unk18 |= 0x40; break;
    }
}

void bStageSceneryHeightToZeroTask(UnkTask *task)
{
    void *heightWork = P(task->unk24, 0x4C);
    void *model = P(heightWork, 8);
    if (P(model, 0) == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0:
        if (H(heightWork, 4) == 1) {
            if (F(model, 0x20) <= 0.0f) F(model, 0x20) += F(heightWork, 0);
            else F(model, 0x20) -= F(heightWork, 0);
        }
        break;
    case 3: task->unk18 |= 0x40; break;
    }
}

void bStageSceneryRotateTask(UnkTask *task)
{
    void *model;
    void *rotationWork;
    rotationWork = P(task->unk24, 0x4C);
    model = P(rotationWork, 0x1C);
    if (P(model, 0) == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0:
        if (*(s32 *)A(rotationWork, 0xC) == 0) W(model, 0x28) += W(rotationWork, 0);
        else W(model, 0x28) -= W(rotationWork, 0);
        if (*(s32 *)A(rotationWork, 0xC) == 0) W(model, 0x2C) += W(rotationWork, 4);
        else W(model, 0x2C) -= W(rotationWork, 4);
        if (*(s32 *)A(rotationWork, 0xC) == 0) W(model, 0x30) += W(rotationWork, 8);
        else W(model, 0x30) -= W(rotationWork, 8);
        break;
    case 3: task->unk18 |= 0x40; break;
    }
}

void bStageSceneryUvScrollTask(UnkTask *task)
{
    void *model = task->unk24;
    void *scrollWork = P(model, 0x4C);
    if (P(model, 0) == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0:
        if (U(scrollWork, 0) >= U(scrollWork, 2)) task->unk19[0] = 1;
        else U(scrollWork, 0)++;
        break;
    case 1: modelApplyStripUvScroll(P(model, 0), A(scrollWork, 4), 0); break;
    case 3: task->unk18 |= 0x40; break;
    }
}

/* NON_MATCHING: bStageSceneryWaveDeformTask - Saved-register allocation, descriptor addressing and float increment scheduling differ after declaration-order and compound-assignment probes; delay, stop query and both frees were reviewed. */
void bStageSceneryWaveDeformTask(UnkTask *task)
{
    void *deformWork = P(task->unk24, 0x4C);
    void *node = P(task->unk24, 0);
    if (node == 0) task->unk19[0] = 3;
    switch (task->unk19[0]) {
    case 0:
        if (U(deformWork, 0) >= U(deformWork, 2)) {
            task->unk19[0] = 1;
            W(deformWork, 8) = W(node, 4);
        } else U(deformWork, 0)++;
        break;
    case 1:
        deformComputeVertexDistances(node, A(deformWork, 0xC));
        deformCaptureRestPositions(node, A(deformWork, 0xC));
        task->unk19[0] = 2;
        break;
    case 2:
        if (H(deformWork, 4) >= 0 && bActorIsTaskRegistered(H(deformWork, 4)) == 0) task->unk19[0] = 3;
        applyVertexSineWaveDeform(node, A(deformWork, 0xC), (f32)U(deformWork, 0));
        U(deformWork, 0) += 1.0f;
        break;
    case 3:
        if (P(deformWork, 0x20) != 0) memFree(P(deformWork, 0x20));
        if (P(deformWork, 0x2C) != 0) memFree(P(deformWork, 0x2C));
        task->unk18 |= 0x40;
        break;
    }
}

/* [V] The four drawing callbacks use the same 0x28-byte render-state record.
 * Macros retain their original call ordering and separate entry points. */
#define COPY_DRAW_VALUES(state, work) \
    F(state, 0xC) = F(work, 0x10); \
    F(state, 0x10) = F(work, 0x14); \
    F(state, 0x14) = F(work, 0x18); \
    F(state, 0x18) = F(work, 0x1C)
#define SET_DRAW_CONTROL(work) \
    if (!(lbl_80309E5C.flags & 0x01000000)) { \
        if (lbl_80309E5C.flags & 0x08000000) { \
            W(work, 0x40) = 1; \
            W(work, 0x44) = lbl_80309E5C.fogColor; \
            F(work, 0x48) = lbl_80309E5C.fogDistanceScale; \
        } else { W(work, 0x40) = 0; F(work, 0x48) = 0.0f; } \
    }
#define UPDATE_DRAW_CONTROL(work, object) \
    if (!(lbl_80309E5C.flags & 0x01000000) && (W(work, 0x50) & 0x40000000)) { \
        if (0.0f == F(work, 0x10)) { \
            if (W(work, 0x50) & 0x20000000) { \
                bStageScaleVertexAlpha(P(work, 0x4C), P(object, 0), F(work, 0x10)); \
                W(work, 0x50) &= ~0x20000000; \
            } \
        } else if (F(work, 0x10) < 0.0f && F(work, 0x10) > -1.0f) { \
            bStageScaleVertexAlpha(P(work, 0x4C), P(object, 0), F(work, 0x10)); \
            W(work, 0x50) |= 0x20000000; \
        } \
    }
#define DRAW_FLAGS_PLAIN() \
    if (lbl_80309E5C.resourceId == 0xF || lbl_80309E5C.resourceId == 0x10 || \
        lbl_80309E5C.resourceId == 0x1A || lbl_80309E5C.resourceId == 0x1F) drawSetObjectFlags(0x08004000); \
    else if (lbl_80309E5C.resourceId == 3) drawSetObjectFlags(0x08200000); \
    else if (lbl_80309E5C.resourceId == 0x1E) drawSetObjectFlags(0x10008000); \
    else drawSetObjectFlags(0x08000000)
#define ADVANCE_DRAW(work, object) \
    bStageDrawAnimatedModel(object, F(work, 0)); \
    F(work, 0) += 1.0f; \
    if (F(work, 0) >= (f32)W(P(object, 0xC), 4)) \
        F(work, 0) -= (f32)W(P(object, 0xC), 4)
#define ADVANCE_DRAW_ONCE(work, object) \
    bStageDrawAnimatedModel(object, F(work, 0)); \
    if (F(work, 0) < (f32)W(P(object, 0xC), 4) - 1.0f) F(work, 0) += 1.0f
#define PREPARE_DRAW_ONCE(state, object, work, restore) \
    drawStateInitDefault(state); \
    W(state, 0) |= 0x800; \
    if (B(object, 0x44) == 2) { \
        restore = 1; \
        W(state, 8) |= 0x200; \
        if (0.0f != F(work, 0x10)) W(state, 8) |= 0x800; \
        B(object, 0x44) = 0; \
    } else { \
        W(state, 4) &= ~0x700; \
        if (0.0f != F(work, 0x10)) W(state, 8) |= 0x800; \
    }

/* NON_MATCHING: bStageSceneryCameraFadeStaticDrawTask - Render-state allocation and instruction scheduling differ after declaration, inline and scheduling probes; early rejection, fade flags and draw cleanup were reviewed. */
void bStageSceneryCameraFadeStaticDrawTask(UnkTask *task)
{
    void *fadeWork = P(task->unk24, 0x4C);
    void *model = task->unk24;
    s32 cameraFadeActive = 0;
    s32 shouldDraw;
    u32 drawState[10];
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 1; F(fadeWork, 0xC) = 0.0f; break;
    case 1: task->unk19[0] = 2; break;
    default:
        drawStateInitDefault(drawState);
        B(model, 0x44) = 2;
        drawState[0] |= 0x800;
        drawState[2] |= 0x100;
        if (0.0f != F(fadeWork, 0x10)) drawState[2] |= 0x800;
        shouldDraw = bStageStepSceneryFade(task, 1);
        SET_DRAW_CONTROL(fadeWork);
        if (!(lbl_80309E5C.flags & 0x04000000)) {
            void *node;
            f32 parentPosition[3], worldPosition[3], cameraFade;
            u8 axisDirection = 4;
            nodeFindLastModelNode(P(model, 0), &node);
            parentPosition[0] = F(P(P(model, 0), 0x2C), 8) + (F(model, 0x1C) + F(P(model, 0), 8));
            parentPosition[1] = F(P(P(model, 0), 0x2C), 0xC) + (F(model, 0x20) + F(P(model, 0), 0xC));
            parentPosition[2] = F(P(P(model, 0), 0x2C), 0x10) + (F(model, 0x24) + F(P(model, 0), 0x10));
            worldPosition[0] = F(node, 8) + parentPosition[0];
            worldPosition[1] = F(node, 0xC) + parentPosition[1];
            worldPosition[2] = F(node, 0x10) + parentPosition[2];
            if (H(model, 0x18) != 0xE) axisDirection = H(model, 0x18) - 9;
            if (bStageGetCameraFade(worldPosition, &cameraFade, axisDirection) != 0) {
                if (lbl_80309E5C.resourceId == 0x20 || lbl_80309E5C.resourceId == 0x3F) return;
                cameraFadeActive = 1;
                if (!(lbl_80309E5C.flags & 0x01000000)) {
                    if (lbl_80309E5C.flags & 0x40000000) {
                        if (cameraFade < F(fadeWork, 0x10)) {
                            F(fadeWork, 0x10) = cameraFade;
                            lbl_80309E5C.flags &= ~0x40000000;
                        }
                    } else F(fadeWork, 0x10) = cameraFade;
                }
                F(fadeWork, 0x10) = cameraFade;
                if (F(fadeWork, 0x10) <= -1.0f) { F(fadeWork, 0x10) = -1.0f; shouldDraw = 0; }
            } else F(fadeWork, 0x10) = 0.0f;
        }
        UPDATE_DRAW_CONTROL(fadeWork, model);
        COPY_DRAW_VALUES(drawState, fadeWork);
        if (F(fadeWork, 0x10) <= -1.0f) shouldDraw = 0;
        if (W(fadeWork, 0x40) != 0 && shouldDraw == 1) renderApplyFog(A(fadeWork, 0x10));
        if (shouldDraw == 1 && drawStatePush(drawState) != 0) {
            u32 savedDrawFlags = drawGetObjectFlags();
            if (cameraFadeActive == 0) { DRAW_FLAGS_PLAIN(); }
            else if (lbl_80309E5C.resourceId == 0x35) drawSetObjectFlags(0x08000000);
            else if (lbl_80309E5C.resourceId == 0x89) drawSetObjectFlags(0x08000000);
            else drawSetObjectFlags(0x80004000);
            fn_80299040(P(model, 8));
            bStageDrawStaticModel(model);
            bActorPopRenderParameters();
            drawSetObjectFlags(savedDrawFlags);
        }
        break;
    }
    disableFog();
}

/* NON_MATCHING: bStageSceneryVertexFadeDrawTask - Render-state allocation and instruction scheduling differ after declaration, inline and scheduling probes; all draw kinds, animation limits and state restoration were reviewed. */
void bStageSceneryVertexFadeDrawTask(UnkTask *task)
{
    void *fadeWork = P(task->unk24, 0x4C);
    void *model = task->unk24;
    s32 shouldDraw;
    u32 drawState[10];
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 1; F(fadeWork, 0xC) = 0.0f; break;
    case 1: task->unk19[0] = 2; break;
    default:
        drawStateInitDefault(drawState);
        B(model, 0x44) = 2;
        drawState[0] |= 0x800;
        drawState[2] |= 0x300;
        if (0.0f != F(fadeWork, 0x10)) drawState[2] |= 0x800;
        shouldDraw = bStageStepSceneryFade(task, 0);
        COPY_DRAW_VALUES(drawState, fadeWork);
        SET_DRAW_CONTROL(fadeWork);
        UPDATE_DRAW_CONTROL(fadeWork, model);
        if (F(fadeWork, 0x10) <= -1.0f) shouldDraw = 0;
        if (W(fadeWork, 0x40) != 0 && shouldDraw == 1) renderApplyFog(A(fadeWork, 0x10));
        if (shouldDraw == 1 && drawStatePush(drawState) != 0) {
            u32 savedDrawFlags = drawGetObjectFlags();
            bStageSetSceneryDrawFlags();
            fn_80299040(P(model, 8));
            if (H(model, 0x18) == 6) bStageDrawStaticModel(model);
            else if (H(model, 0x18) == 8) {
                if (lbl_80309E5C.resourceId == 6) drawSetObjectFlags(0x5000);
                ADVANCE_DRAW(fadeWork, model);
            } else if (H(model, 0x18) == 0x10) { ADVANCE_DRAW_ONCE(fadeWork, model); }
            drawSetObjectFlags(savedDrawFlags);
            drawStatePop(drawState);
        }
        break;
    }
    disableFog();
}

/* NON_MATCHING: bStageSceneryCameraFadeDrawTask - Render-state allocation and branch layout differ after declaration, inline and scheduling probes; collision selection, animation exclusions and restoration were reviewed. */
void bStageSceneryCameraFadeDrawTask(UnkTask *task)
{
    void *model = task->unk24;
    void *fadeWork = P(model, 0x4C);
    u8 restoreDrawMode = 0;
    s32 cameraFadeActive = 0;
    s32 shouldDraw;
    u32 drawState[10];
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 1; F(fadeWork, 0xC) = 0.0f; return;
    case 1: task->unk19[0] = 2; return;
    }
    PREPARE_DRAW_ONCE(drawState, model, fadeWork, restoreDrawMode);
    shouldDraw = bStageStepSceneryFade(task, 1);
    SET_DRAW_CONTROL(fadeWork);
    if (!(lbl_80309E5C.flags & 0x04000000)) {
        void *node;
        f32 parentPosition[3], worldPosition[3], cameraFade;
        u8 axisDirection;
        nodeFindLastModelNode(P(model, 0), &node);
        parentPosition[0] = F(P(P(model, 0), 0x2C), 8) + (F(model, 0x1C) + F(P(model, 0), 8));
        parentPosition[1] = F(P(P(model, 0), 0x2C), 0xC) + (F(model, 0x20) + F(P(model, 0), 0xC));
        parentPosition[2] = F(P(P(model, 0), 0x2C), 0x10) + (F(model, 0x24) + F(P(model, 0), 0x10));
        worldPosition[0] = F(node, 8) + parentPosition[0];
        worldPosition[1] = F(node, 0xC) + parentPosition[1];
        worldPosition[2] = F(node, 0x10) + parentPosition[2];
        if (H(model, 0x18) == 0xD) axisDirection = 4;
        else if (H(model, 0x18) <= 5) axisDirection = H(model, 0x18) - 2;
        else axisDirection = H(model, 0x18) - 0x11;
        if (bStageGetCameraFade(worldPosition, &cameraFade, axisDirection) != 0) {
            cameraFadeActive = 1;
            if (!(lbl_80309E5C.flags & 0x01000000)) {
                if (lbl_80309E5C.flags & 0x40000000) {
                    if (cameraFade < F(fadeWork, 0x10)) {
                        F(fadeWork, 0x10) = cameraFade;
                        lbl_80309E5C.flags &= ~0x40000000;
                    }
                } else F(fadeWork, 0x10) = cameraFade;
            }
            F(fadeWork, 0x10) = cameraFade;
            if (F(fadeWork, 0x10) <= -1.0f) { F(fadeWork, 0x10) = -1.0f; shouldDraw = 0; }
        } else F(fadeWork, 0x10) = 0.0f;
    }
    COPY_DRAW_VALUES(drawState, fadeWork);
    if (F(fadeWork, 0x10) <= -1.0f) shouldDraw = 0;
    if (W(fadeWork, 0x40) != 0 && shouldDraw == 1) renderApplyFog(A(fadeWork, 0x10));
    if (shouldDraw == 1 && drawStatePush(drawState) != 0) {
        u32 savedDrawFlags;
        fn_80299040(P(model, 8));
        savedDrawFlags = drawGetObjectFlags();
        if (cameraFadeActive == 0) { DRAW_FLAGS_PLAIN(); }
        else drawSetObjectFlags(0x80004000);
        if (P(model, 0xC) == 0) bStageDrawStaticModel(model);
        else {
            u16 resourceId;
            drawSetObjectFlags(0x08000000);
            resourceId = lbl_80309E5C.resourceId;
            if (!((resourceId == 0x82 || resourceId == 0x80 || (u16)(resourceId - 0x92) <= 2 || resourceId == 0x49 || resourceId == 0x95) && cameraFadeActive != 0)) {
                ADVANCE_DRAW(fadeWork, model);
            }
        }
        drawSetObjectFlags(savedDrawFlags);
        drawStatePop(drawState);
    }
    disableFog();
    if (restoreDrawMode == 1) B(model, 0x44) = 2;
}

void bStageSceneryDrawTask(UnkTask *task)
{
    void *model = task->unk24;
    void *fadeWork = P(model, 0x4C);
    u8 restoreDrawMode = 0;
    s32 shouldDraw;
    u32 savedDrawFlags;
    u32 drawState[10];
    switch (task->unk19[0]) {
    case 0: task->unk19[0] = 1; F(fadeWork, 0xC) = 0.0f; return;
    case 1: task->unk19[0] = 2; return;
    }
    PREPARE_DRAW_ONCE(drawState, model, fadeWork, restoreDrawMode);
    shouldDraw = bStageStepSceneryFade(task, 0);
    SET_DRAW_CONTROL(fadeWork);
    COPY_DRAW_VALUES(drawState, fadeWork);
    if (F(fadeWork, 0x10) <= -1.0f) shouldDraw = 0;
    if (*(s32 *)A(fadeWork, 0x40) != 0 && shouldDraw == 1) renderApplyFog(A(fadeWork, 0x10U));
    savedDrawFlags = drawGetObjectFlags();
    bStageSetSceneryDrawFlags();
    if (shouldDraw == 1 && drawStatePush(drawState) != 0) {
        fn_80299040(P(model, 8));
        if (H(model, 0x18) == 1) bStageDrawStaticModel(model);
        else if (H(model, 0x18) == 7) { ADVANCE_DRAW(fadeWork, model); }
        else if (H(model, 0x18) == 0xF) { ADVANCE_DRAW_ONCE(fadeWork, model); }
        drawStatePop(drawState);
    }
    drawSetObjectFlags(savedDrawFlags);
    disableFog();
    if (restoreDrawMode == 1) B(model, 0x44) = 2;
}

UnkTaskCallback bStageGetSceneryCallback(s16 callbackIndex)
{
    return bStageSceneryCallbacks[callbackIndex];
}

void bStageSetSceneryDrawFlags(void)
{
    u16 resourceId = lbl_80309E5C.resourceId;
    if (resourceId == 0xF || resourceId == 0x10 || resourceId == 0x1F) drawSetObjectFlags(0x10004000);
    else if (resourceId == 0x6E || resourceId == 0x71 || resourceId == 0x74 || resourceId == 0x78 || resourceId == 0x80 || resourceId == 0x82)
        drawSetObjectFlags(0x10104000);
    else if (resourceId == 0x1E) drawSetObjectFlags(0x10008000);
    else drawSetObjectFlags(0x08000000);
}
