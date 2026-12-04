#include "game/battle/b_stage_scenery.h"
#include "game/memory.h"
#include "game/file.h"

#pragma dont_inline on
#pragma pool_data on

struct akFioFile { u8 unk0[0x54]; u32 sizeBytes; };
/* [V] This caller supplies a size in r5, although the callee ignores it. */
extern s32 akFioReadToBuffer(akFioFile *, void *, u32);
extern void fioClose(akFioFile *);
extern akFioFile *fioOpen(const char *);

extern bStageResourceRequests lbl_803098C8;
extern bStageSceneryState lbl_80309E5C;
extern bStageResourceEntry *lbl_803473A0;
extern UnkTask *lbl_803475A8;
extern s16 lbl_803097F0[];
extern s32 sprintf(char *, const char *, ...);
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern char *strcpy(char *, const char *);
extern s32 strcmp(const char *, const char *);
extern f64 floor(f64);
extern f32 fn_80291A5C(f32);
extern f32 njSin(s32);
extern void fn_8002F670(void);
extern void bCameraGetAngles(bStageVector3 *);
extern void bCameraGetTarget(bStageVector3 *);
extern void bCameraGetPosition(bStageVector3 *);
extern void vecCopy(void *, bStageVector3 *);
extern f32 vecDistance3D(bStageVector3 *, bStageVector3 *);
extern s32 nodeGetVertexChunkView(bStageModelNode *, void *);
extern s32 deformationIsPointInRegion(bStageWaveDeform *, u16, f32);
extern void njPushMatrixEx(void);
extern void njPopMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern void njTranslate(void *, f32, f32, f32);
extern void njRotateXYZ(void *, s32, s32, s32);
extern void njScale(void *, f32, f32, f32);
extern s32 mldGetRecordMotion(void *, void **, u32, s16);
extern void mldGetRecordFirstModelBlock(void *, void **, s16);
extern void drawStaticObject(bStageModelNode *, u8);
extern void drawObjectMotion(bStageModelNode *, void *, u8, f32);
extern void drawObjectMotionShape(bStageModelNode *, void *, void *, u8, f32);
extern s32 memAllocFilled(void *, u32, u8);
extern UnkTaskCallback bStageGetSceneryCallback(s16);
extern void *texLoadTexList(void **);
extern void modelSetTextureFilterBit(bStageModelNode *);
extern s32 bStageCanFadeVertexAlpha(bStageModelNode *);
extern void bSceneControlSpawnRequestTasks(void *);
extern bStageModelNode *bFindModelNodeByPreorderIndex(bStageModelNode *, u16);
extern void *mldLoadTexturesAndRelocate(void *);
extern void bResolveModelChunkRoots(bStageResourceEntry *);
extern void memSetAllocationCategory(s32, void *);
extern void bStatusPanelInitResources(void);
extern void bAcquireMldResourceWithData(const char *, const char *, bStageResourceEntry **, void *);

/* [V] Only file-format/path literals, not game text. Pool extents and padding
 * checked against the assigned .rodata. */
const bStageVector3 bStageZeroVector = {0.0f, 0.0f, 0.0f};
const char bStageSmlNameFormat[10] = "s%03d.sml";
const struct { char sstFormat[12], iconName[12]; } bStageSstAndIconNames = {
    "s%03d.sst", "stsicon.mld"
};
const struct { char shortNameFormat[16], longNameFormat[16], directory[16]; } bStageModelPaths = {
    "s%02d%02d.mld", "s%03d%02d.mld", "/battle/"
};

/* [V] Chunk-word strides, indexed by the signed chunk type minus 0x20. */
u8 bStageVertexChunkWordStrides[20] = {
    4, 8, 3, 4, 4, 4, 4, 4, 4, 6, 7, 7, 7, 7, 7, 7, 4, 5, 5, 0
};

/* [V] The other literals are emitted by their numeric C expressions, in first-use
 * order. This final two-word symbol includes the binary's trailing zero word. */
__declspec(section ".sdata2") extern const f32 bStageRotationFrameRate[2];

void bStagePrepareResourceRequests(s16 resourceId)
{
    const char *pool = (const char *)&bStageZeroVector;
    lbl_803098C8.fileCount = 3;
    sprintf(lbl_803098C8.smlName, pool + 0xC, resourceId);
    sprintf(lbl_803098C8.sstName, pool + 0x18, resourceId);
    sprintf(lbl_803098C8.iconNameStorage, pool + 0x24);
    fn_8002F670();
    {
        s32 fileIndex;
        for (fileIndex = 0; fileIndex < 32; fileIndex++) lbl_803098C8.loadedData[fileIndex] = 0;
    }
}

s32 fn_8000ACE8(void) { return 1; }

f32 vec3Length(const bStageVector3 *vector)
{
    return fn_80291A5C(vector->z * vector->z +
                      (vector->x * vector->x + vector->y * vector->y));
}

s32 bStageIsCameraFacingAxis(u8 axisDirection)
{
    bStageVector3 cameraPosition, cameraTarget;
    bCameraGetPosition(&cameraPosition);
    bCameraGetTarget(&cameraTarget);
    switch (axisDirection) {
    case 0: if (cameraTarget.x >= cameraPosition.x) return 1; break;
    case 1: if (cameraTarget.x <= cameraPosition.x) return 1; break;
    case 2: if (cameraTarget.z >= cameraPosition.z) return 1; break;
    case 3: if (cameraTarget.z <= cameraPosition.z) return 1; break;
    }
    return 0;
}

#define B_STAGE_SCENERY_CASES \
    case 0x46: case 0x47: case 0x49: case 0x4B: \
    case 0x80: case 0x81: case 0x82: \
    case 0x92: case 0x93: case 0x94: case 0x95
#define B_STAGE_SCENERY_LIMIT \
    switch (lbl_80309E5C.resourceId) { \
    B_STAGE_SCENERY_CASES: *fadeOut = -0.9f; break; \
    default: *fadeOut = -1.0f; break; \
    } \
    return 1

s32 bStageGetCameraFade(void *position, f32 *fadeOut, u8 axisDirection)
{
    bStageVector3 cameraPosition, cameraTarget, probePosition, cameraAngles;
    f32 distance, fadeRange;
    bCameraGetPosition(&cameraPosition);
    bCameraGetAngles(&cameraAngles);
    bCameraGetTarget(&cameraTarget);
    vecCopy(position, &probePosition);
    switch (axisDirection) {
    case 0:
        probePosition.z = cameraPosition.z; probePosition.y = cameraPosition.y; probePosition.x += 2.5f;
        if (cameraPosition.x >= probePosition.x) { B_STAGE_SCENERY_LIMIT; }
        break;
    case 1:
        probePosition.z = cameraPosition.z; probePosition.y = cameraPosition.y; probePosition.x -= 2.5f;
        if (cameraPosition.x <= probePosition.x) { B_STAGE_SCENERY_LIMIT; }
        break;
    case 2:
        probePosition.x = cameraPosition.x; probePosition.y = cameraPosition.y; probePosition.z += 2.5f;
        if (cameraPosition.z >= probePosition.z) { B_STAGE_SCENERY_LIMIT; }
        break;
    case 3:
        probePosition.x = cameraPosition.x; probePosition.y = cameraPosition.y; probePosition.z -= 2.5f;
        if (cameraPosition.z <= probePosition.z) { B_STAGE_SCENERY_LIMIT; }
        break;
    case 4:
        probePosition.z = cameraPosition.z; probePosition.x = cameraPosition.x; probePosition.y += 2.5f;
        if (cameraPosition.y >= probePosition.y) { B_STAGE_SCENERY_LIMIT; }
        break;
    }
    if (lbl_80309E5C.resourceId != 0x3E && lbl_80309E5C.resourceId != 6 && bStageIsCameraFacingAxis(axisDirection) == 1) {
        return 0;
    }
    distance = vecDistance3D(&cameraPosition, &probePosition);
    switch (lbl_80309E5C.resourceId) {
    case 0x46: case 0x47: case 0x4B: case 0x81: fadeRange = 15.0f; break;
    default: fadeRange = 45.0f; break;
    }
    if (distance < 0.0f) distance = 0.0f;
    distance /= fadeRange;
    distance = -(1.0f - distance);
    if (distance < 0.0f) {
        if (distance <= -1.0) distance = -1.0f;
        switch (lbl_80309E5C.resourceId) {
        B_STAGE_SCENERY_CASES:
            if (distance <= -0.9f) distance = -0.9f;
            *fadeOut = distance;
            break;
        default: *fadeOut = distance; break;
        }
        return 1;
    }
    return 0;
}
#undef B_STAGE_SCENERY_LIMIT
#undef B_STAGE_SCENERY_CASES

/* NON_MATCHING: applyVertexSineWaveDeform - Member-address registers and load scheduling differ after split expressions, vector-copy, branch-shape and local-order probes; all filter, null and axis paths reviewed. */
s32 applyVertexSineWaveDeform(bStageModelNode *node, bStageWaveDeform *deformation, f32 phase)
{
    struct { s16 type, count, unk4, unk6; bStageVector3 *vertices; bStageModelNode *node; } vertexView;
    u16 vertexIndex;
    f32 distancePhase, factor, wave;
    if (nodeGetVertexChunkView(node, &vertexView) == 0) return 2;
    vertexView.node = node;
    for (vertexIndex = 0; vertexIndex < vertexView.count; vertexIndex++) {
        if (deformation->vertexDistances != 0) {
            distancePhase = deformation->vertexDistances[vertexIndex];
            if (deformationIsPointInRegion(deformation, vertexIndex, distancePhase) != 0) {
                if (deformation->falloff > 0.0f) {
                    factor = (deformation->maximumDistance - distancePhase) / (deformation->maximumDistance * deformation->falloff);
                    if (factor >= 1.0f) factor = 1.0f;
                } else if (deformation->falloff < 0.0f) {
                    factor = distancePhase / (deformation->maximumDistance * (f32)__fabs(deformation->falloff));
                    if (factor >= 1.0f) factor = 1.0f;
                } else {
                    factor = 1.0f;
                }
                distancePhase += phase;
                distancePhase *= deformation->frequency;
                wave = njSin((s32)(182.04445f * distancePhase));
                if (deformation->restPositions != 0) {
                    switch (deformation->axis) {
                    default:
                        ((bStageVector3 *)((f32 *)vertexView.vertices + bStageVertexChunkWordStrides[(u8)vertexView.type - 0x20] * vertexIndex))->y =
                            factor * (wave * deformation->amplitude) + deformation->restPositions[vertexIndex].y;
                        break;
                    case 1:
                        ((bStageVector3 *)((f32 *)vertexView.vertices + bStageVertexChunkWordStrides[(u8)vertexView.type - 0x20] * vertexIndex))->x =
                            factor * (wave * deformation->amplitude) + deformation->restPositions[vertexIndex].x;
                        break;
                    case 2:
                        ((bStageVector3 *)((f32 *)vertexView.vertices + bStageVertexChunkWordStrides[(u8)vertexView.type - 0x20] * vertexIndex))->z =
                            factor * (wave * deformation->amplitude) + deformation->restPositions[vertexIndex].z;
                        break;
                    }
                } else return 2;
            } else {
                if (deformation->restPositions != 0) {
                    bStageVector3 *vertex = (void *)((f32 *)vertexView.vertices + bStageVertexChunkWordStrides[(u8)vertexView.type - 0x20] * vertexIndex);
                    bStageVector3 *source = &deformation->restPositions[vertexIndex];
                    f32 x = source->x;
                    f32 y = source->y;
                    f32 z = source->z;
                    vertex->x = x;
                    vertex->y = y;
                    vertex->z = z;
                } else return 2;
            }
        }
    }
    return 0;
}

void bStageDrawAnimatedModel(bStageSceneryModel *model, f32 frame)
{
    void *shapeMotion = 0;
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
    njTranslate(0, model->position.x, model->position.y, model->position.z);
    njRotateXYZ(0, model->rotationX, model->rotationY, model->rotationZ);
    njScale(0, model->scale.x, model->scale.y, model->scale.z);
    mldGetRecordMotion(model->resource->modelData, &shapeMotion, 1, model->modelRecordIndex);
    if (model->node != 0) {
        if (model->motion != 0 && shapeMotion != 0) drawObjectMotionShape(model->node, model->motion, shapeMotion, model->drawMode, frame);
        else if (model->motion != 0) drawObjectMotion(model->node, model->motion, model->drawMode, frame);
        else drawStaticObject(model->node, model->drawMode);
    }
    njPopMatrixEx();
}

void bStageDrawStaticModel(bStageSceneryModel *model)
{
    if (model->node != 0) {
        njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
        njTranslate(0, model->position.x, model->position.y, model->position.z);
        njRotateXYZ(0, model->rotationX, model->rotationY, model->rotationZ);
        njScale(0, model->scale.x, model->scale.y, model->scale.z);
        drawStaticObject(model->node, model->drawMode);
        njPopMatrixEx();
    }
}

#pragma fp_contract off
/* NON_MATCHING: bStageScaleVertexAlpha - Quantized-conversion temporaries, frame size and registers differ after separate-byte-buffer and counter-order probes; QR2 conversion and floor order are preserved. */
void bStageScaleVertexAlpha(bStageVertexAlphaTree *savedAlpha, bStageModelNode *node, f32 fade)
{
    s16 alphaIndex, vertexIndex, wordStride;
    s32 vertexCount;
    u32 *vertexWords;
    f32 factor;
    register f32 value;
    u8 alphaByte;
    register u8 *quantized = &alphaByte;
    if (node->model != 0 && savedAlpha->alpha != 0) {
        vertexWords = node->model->vertexChunks;
        wordStride = bStageVertexChunkWordStrides[(s16)(((s16 *)vertexWords)[0] - 0x20)];
        vertexCount = ((s16)(((s16 *)vertexWords)[1] - 1)) / wordStride;
        vertexWords += 2;
        factor = 1.0f - (-1.0f * fade);
        for (alphaIndex = 0, vertexIndex = 0; vertexIndex < vertexCount; vertexIndex++, alphaIndex++) {
            alphaByte = savedAlpha->alpha[alphaIndex];
            /* [V] GQR2 is initialized to unscaled unsigned-alphaByte conversion
             * in main. These are conversions, not an instruction-list body. */
            asm { psq_l value, 0(quantized), 1, 2 }
            value = (f32)floor(value * factor);
            asm { psq_st value, 0(quantized), 1, 2 }
            vertexWords[wordStride - 1] &= 0x00FFFFFF;
            vertexWords[wordStride - 1] |= (u32)alphaByte << 24;
            vertexWords += wordStride;
        }
    }
    if (node->child != 0) bStageScaleVertexAlpha(savedAlpha->child, node->child, fade);
    if (node->sibling != 0) bStageScaleVertexAlpha(savedAlpha->sibling, node->sibling, fade);
}
#pragma fp_contract on

/* NON_MATCHING: bStageCaptureVertexAlpha - Unrolled traversal register allocation differs after one/two-counter, loop-form and wordStride/vertexCount-width probes; allocation, signed loop bounds and recursion reviewed. */
void bStageCaptureVertexAlpha(bStageVertexAlphaTree *savedAlpha, bStageModelNode *node)
{
    s16 alphaIndex, vertexIndex; s32 vertexCount;
    s16 wordStride;
    u32 *vertexWords;
    if (node->model != 0) {
        vertexWords = node->model->vertexChunks;
        wordStride = bStageVertexChunkWordStrides[(s16)(((s16 *)vertexWords)[0] - 0x20)];
        vertexCount = ((s16 *)vertexWords)[1] / (s16)wordStride;
        vertexWords += 2;
        savedAlpha->alpha = fn_801E1C7C(vertexCount);
        for (alphaIndex = 0, vertexIndex = 0; vertexIndex < (s16)vertexCount; alphaIndex++, vertexIndex++) {
            savedAlpha->alpha[alphaIndex] = vertexWords[wordStride - 1] >> 24;
            vertexWords += (s16)wordStride;
        }
    }
    if (node->child != 0) {
        memAllocFilled(&savedAlpha->child, 0xC, 0);
        bStageCaptureVertexAlpha(savedAlpha->child, node->child);
    }
    if (node->sibling != 0) {
        memAllocFilled(&savedAlpha->sibling, 0xC, 0);
        bStageCaptureVertexAlpha(savedAlpha->sibling, node->sibling);
    }
}

void bStageCreateSceneryTask(u8 modelIndex)
{
    void **modelBlock;
    void *motion;
    UnkTask *task = 0;
    bStageSceneryTaskWork *work;
    s16 modelRecordIndex = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex].modelRecordIndex;
    s16 drawKind = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex].drawKind;
    mldGetRecordFirstModelBlock(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource->modelData, (void **)&modelBlock, modelRecordIndex);
    switch (drawKind) {
    case 7: case 8: case 15: case 16: case 17: case 18: case 19: case 20:
        mldGetRecordMotion(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource->modelData, &motion, 0, modelRecordIndex);
        break;
    }
    switch (drawKind) {
    case 1: case 7: case 15:
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(0)); break;
    case 2: case 3: case 4: case 5: case 13: case 17: case 18: case 19: case 20:
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(1)); break;
    case 6: case 8: case 16:
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(2)); break;
    case 9: case 10: case 11: case 12: case 14:
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(3)); break;
    }
    /* [V] The original does not check task or modelBlock on unsupported/failed setup. */
    memAllocFilled(&task->unk24, 0x58, 0);
    work = task->unk24;
    work->model = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex];
    work->model.textureList = modelBlock + 2;
    lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork[modelIndex] = work;
    if (*work->model.textureList != 0) work->model.textureLoadResult = texLoadTexList(work->model.textureList);
    else work->model.textureList = 0;
    work->model.node = modelBlock[0];
    switch (drawKind) {
    case 7: case 8: case 15: case 16: case 17: case 18: case 19: case 20:
        work->model.motion = motion;
        break;
    }
    lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex] = work->model;
    if (drawKind != 0xFF) {
        memAllocFilled(&work->callbackWork, 0x54, 0);
        lbl_80309E5C.groups[lbl_80309E5C.groupIndex].fadeWork = work->callbackWork;
        modelSetTextureFilterBit(work->model.node);
    }
    switch (drawKind) {
    case 6: case 8: case 9: case 10: case 11: case 12: case 14: case 16:
        if (bStageCanFadeVertexAlpha(work->model.node->child->child) == 1) {
            struct bStageAlphaFadeWorkView { u8 unk0[0x4C]; bStageVertexAlphaTree *vertexAlpha; } *alphaFadeWork = work->callbackWork;
            memAllocFilled(&alphaFadeWork->vertexAlpha, 0xC, 0);
            bStageCaptureVertexAlpha(alphaFadeWork->vertexAlpha, work->model.node);
            *(u32 *)((u8 *)work->callbackWork + 0x50) |= 0x40000000;
        }
        break;
    }
}

#define B_STAGE_SCENERY_AT(type, p, offset) (*(type *)((u8 *)(p) + (offset)))

void bStageCreateSceneryMoveTask(bStageSceneryCommand *command)
{
    bStageCommandPayload *parameters = command->payload;
    UnkTask *task;
    bStageSceneryTaskWork *work;
    void *movementWork;
    if (parameters->modelIndex < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount && parameters->moveSpeed != 0) {
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(12));
        memAllocFilled(&task->unk24, 0x58, 0);
        work = task->unk24;
        memAllocFilled(&work->callbackWork, 0x50, 0);
        movementWork = work->callbackWork;
        B_STAGE_SCENERY_AT(s16, movementWork, 0x26) = parameters->fadeFrames;
        B_STAGE_SCENERY_AT(s16, movementWork, 8) = B_STAGE_SCENERY_AT(s16, parameters, 4);
        B_STAGE_SCENERY_AT(s16, movementWork, 0x24) = parameters->moveSpeed;
        B_STAGE_SCENERY_AT(s16, movementWork, 0xA) = B_STAGE_SCENERY_AT(s16, parameters, 6);
        B_STAGE_SCENERY_AT(s16, movementWork, 0x28) = parameters->endpointDelay;
        B_STAGE_SCENERY_AT(f32, movementWork, 0xC) = parameters->vector.x;
        B_STAGE_SCENERY_AT(f32, movementWork, 0x10) = parameters->vector.y;
        B_STAGE_SCENERY_AT(f32, movementWork, 0x14) = parameters->vector.z;
        B_STAGE_SCENERY_AT(bStageSceneryTaskWork *, movementWork, 0) = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork[0];
        B_STAGE_SCENERY_AT(void *, movementWork, 4) = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].fadeWork;
    }
}

void bStageCreateActorMoveTask(bStageSceneryCommand *command)
{
    bStageCommandPayload *parameters = command->payload;
    UnkTask *task;
    bStageSceneryTaskWork *work;
    void *movementWork;
    if (parameters->modelIndex < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount && parameters->duration != 0) {
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(11));
        memAllocFilled(&task->unk24, 0x58, 0);
        work = task->unk24;
        memAllocFilled(&work->callbackWork, 0x38, 0);
        movementWork = work->callbackWork;
        B_STAGE_SCENERY_AT(f32, movementWork, 0xC) = parameters->vector.x;
        B_STAGE_SCENERY_AT(f32, movementWork, 0x10) = parameters->vector.y;
        B_STAGE_SCENERY_AT(f32, movementWork, 0x14) = parameters->vector.z;
        B_STAGE_SCENERY_AT(u32, movementWork, 8) = parameters->unk4;
        B_STAGE_SCENERY_AT(s16, movementWork, 0x18) = parameters->duration;
    }
}

/* NON_MATCHING: bStageCreateSceneryRotateTask - Constant hoisting and conversion spill slots differ after if/ternary, named/literal-constant and scalar-lifetime probes; zero and signed-index paths reviewed. */
void bStageCreateSceneryRotateTask(bStageSceneryCommand *command)
{
    bStageCommandPayload *parameters = command->payload;
    UnkTask *task;
    bStageSceneryTaskWork *work;
    void *rotationWork;
    if (parameters->modelIndex < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) {
        task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(6));
        memAllocFilled(&task->unk24, 0x58, 0);
        work = task->unk24;
        memAllocFilled(&work->callbackWork, 0x20, 0);
        rotationWork = work->callbackWork;
        B_STAGE_SCENERY_AT(u32, rotationWork, 0xC) = parameters->unk4;
        B_STAGE_SCENERY_AT(f32, rotationWork, 0x10) = parameters->vector.x;
        B_STAGE_SCENERY_AT(s32, rotationWork, 0) = 0.0f == parameters->vector.x ? 0 :
            (s32)(182.04445f * (360.0f / (bStageRotationFrameRate[0] * parameters->vector.x)));
        B_STAGE_SCENERY_AT(f32, rotationWork, 0x14) = parameters->vector.y;
        B_STAGE_SCENERY_AT(s32, rotationWork, 4) = 0.0f == parameters->vector.y ? 0 :
            (s32)(182.04445f * (360.0f / (bStageRotationFrameRate[0] * parameters->vector.y)));
        B_STAGE_SCENERY_AT(f32, rotationWork, 0x18) = parameters->vector.z;
        B_STAGE_SCENERY_AT(s32, rotationWork, 8) = 0.0f == parameters->vector.z ? 0 :
            (s32)(182.04445f * (360.0f / (bStageRotationFrameRate[0] * parameters->vector.z)));
        B_STAGE_SCENERY_AT(bStageSceneryTaskWork *, rotationWork, 0x1C) = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork[parameters->modelIndex];
    }
}

/* NON_MATCHING: bStageRunSceneryCommands - Case/loop register assignments differ after declaration-order and iterator-order probes; every command, terminator and unsupported-key path reviewed. */
void bStageRunSceneryCommands(bStageSceneryCommand *command)
{
    UnkTask *task;
    bStageCommandPayload *parameters;
    bStageSceneryTaskWork *work;
    bStageSceneryModel *records;
    s32 modelIndex;
    for (;;) {
        s16 commandId = command->commandId;
        s16 variant = command->variant;
        if (commandId < 0) break;
        switch (((u32)(s32)variant << 16) | (s32)commandId) {
        case 0:
            lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount = *(u32 *)lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource->modelData;
            lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models = fn_801E1C7C(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount * 0x50);
            lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork = (void *)
                (lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models + lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount);
            records = command->payload;
            for (modelIndex = 0; modelIndex < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount; records++, modelIndex++) {
                lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex] = *records;
                lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[modelIndex].resource = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource;
                bStageCreateSceneryTask((u8)modelIndex);
            }
            break;
        case 1: bSceneControlSpawnRequestTasks(command->payload); break;
        case 2:
            parameters = command->payload;
            if (parameters->modelIndex >= lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) break;
            task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(4));
            memAllocFilled(&task->unk24, 0x58, 0);
            work = task->unk24;
            work->model.node = bFindModelNodeByPreorderIndex(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[parameters->modelIndex].node, (u16)parameters->nodeIndex);
            memAllocFilled(&work->callbackWork, 0x4C, 0);
            /* [V] Eight two-word fields, payload +4 through +0x43. */
            {
                typedef struct { u32 unk0, unk4; } bStageCommandWordPair;
                bStageCommandWordPair *out = (void *)((u8 *)work->callbackWork + 0xC);
                bStageCommandWordPair *in = (void *)((u8 *)parameters + 4);
                out[0] = in[0]; out[1] = in[1]; out[2] = in[2]; out[3] = in[3];
                out[4] = in[4]; out[5] = in[5]; out[6] = in[6]; out[7] = in[7];
            }
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 4) = -1;
            break;
        case 3:
            parameters = command->payload;
            if (parameters->modelIndex >= lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) break;
            task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(5));
            memAllocFilled(&task->unk24, 0x58, 0);
            work = task->unk24;
            work->model.node = bFindModelNodeByPreorderIndex(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[parameters->modelIndex].node, (u16)parameters->nodeIndex);
            memAllocFilled(&work->callbackWork, 8, 0);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 4) = B_STAGE_SCENERY_AT(s16, parameters, 4);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 6) = B_STAGE_SCENERY_AT(s16, parameters, 6);
            break;
        case 4: bStageCreateSceneryRotateTask(command); break;
        case 6:
            parameters = command->payload;
            if (parameters->modelIndex >= lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) break;
            task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(7));
            memAllocFilled(&task->unk24, 0x58, 0);
            work = task->unk24;
            memAllocFilled(&work->callbackWork, 0xC, 0);
            B_STAGE_SCENERY_AT(f32, work->callbackWork, 0) = B_STAGE_SCENERY_AT(f32, parameters, 4);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 4) = B_STAGE_SCENERY_AT(s16, parameters, 8);
            B_STAGE_SCENERY_AT(bStageSceneryTaskWork *, work->callbackWork, 8) = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork[parameters->modelIndex];
            break;
        case 7:
            parameters = command->payload;
            if (parameters->modelIndex >= lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) break;
            task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(8));
            memAllocFilled(&task->unk24, 0x58, 0);
            work = task->unk24;
            memAllocFilled(&work->callbackWork, 0x10, 0);
            B_STAGE_SCENERY_AT(f32, work->callbackWork, 0) = B_STAGE_SCENERY_AT(f32, parameters, 4);
            B_STAGE_SCENERY_AT(f32, work->callbackWork, 4) = B_STAGE_SCENERY_AT(f32, parameters, 8);
            B_STAGE_SCENERY_AT(f32, work->callbackWork, 8) = 0.0f;
            B_STAGE_SCENERY_AT(bStageSceneryTaskWork *, work->callbackWork, 0xC) = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork[parameters->modelIndex];
            break;
        case 8:
            parameters = command->payload;
            if (parameters->modelIndex >= lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) break;
            task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(9));
            memAllocFilled(&task->unk24, 0x58, 0);
            work = task->unk24;
            work->model.node = bFindModelNodeByPreorderIndex(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].models[parameters->modelIndex].node, (u16)parameters->nodeIndex);
            memAllocFilled(&work->callbackWork, 0x10, 0);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 0) = B_STAGE_SCENERY_AT(s16, parameters, 4);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 2) = B_STAGE_SCENERY_AT(s16, parameters, 6);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 4) = B_STAGE_SCENERY_AT(s16, parameters, 8);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 6) = B_STAGE_SCENERY_AT(s16, parameters, 0xA);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 8) = B_STAGE_SCENERY_AT(s16, parameters, 0xC);
            break;
        case 9:
            parameters = command->payload;
            if (parameters->modelIndex >= lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelCount) break;
            task = taskCreateAfterCurrent(lbl_803475A8, bStageGetSceneryCallback(10));
            memAllocFilled(&task->unk24, 0x58, 0);
            work = task->unk24;
            memAllocFilled(&work->callbackWork, 8, 0);
            B_STAGE_SCENERY_AT(s16, work->callbackWork, 4) = B_STAGE_SCENERY_AT(s16, parameters, 8);
            B_STAGE_SCENERY_AT(bStageSceneryTaskWork *, work->callbackWork, 0) = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].modelWork[parameters->modelIndex];
            break;
        case 10: bStageCreateActorMoveTask(command); break;
        case 11: bStageCreateSceneryMoveTask(command); break;
        }
        command++;
    }
}

/* NON_MATCHING: bStageLinkSceneryCommands - Payload cursor registers differ after byte/record cursor and initialization-order probes; all eleven payload sizes, unknown types and byte-counter wrap preserved. */
void bStageLinkSceneryCommands(s32 endMarker, void *data)
{
    u8 *payloadCursor = (u8 *)data + 4;
    u8 commandIndex = 0;
    bStageSceneryCommand *commands = (void *)payloadCursor;
    u32 commandCount = *(u32 *)data;
    payloadCursor += (commandCount + 1) * 0x10;
    for (commandIndex = 0; commandIndex < commandCount; commandIndex++) {
        commands[commandIndex].payload = payloadCursor;
        switch (commands[commandIndex].commandId) {
        case 0: payloadCursor += 0x4C; break;
        case 1: payloadCursor += 0xD0; break;
        case 2: payloadCursor += 0x44; break;
        case 3: payloadCursor += 8; break;
        case 4: payloadCursor += 0x18; break;
        case 6: payloadCursor += 0x10; break;
        case 7: payloadCursor += 0x14; break;
        case 8: payloadCursor += 0x14; break;
        case 9: payloadCursor += 0xC; break;
        case 10: payloadCursor += 0x18; break;
        case 11: payloadCursor += 0x18; break;
        }
    }
    if (endMarker == 1) lbl_80309E5C.commandEnd = payloadCursor;
    bStageRunSceneryCommands(commands);
}

void bStageRegisterSceneryModel(bStageArchiveEntry *archiveEntry)
{
    char name[0x28];
    bStageResourceEntry *next;
    bStageResourceEntry *entry;
    sprintf(name, bStageModelPaths.shortNameFormat, lbl_80309E5C.resourceId, (s16)archiveEntry->id);
    entry = lbl_803473A0;
    if (entry->modelData == 0) {
        void *data;
        data = fn_801E1C7C(archiveEntry->size);
        memcpy(data, archiveEntry->data, archiveEntry->size);
        entry->modelData = mldLoadTexturesAndRelocate(data);
        bResolveModelChunkRoots(entry);
        strcpy(entry->name, name);
        entry->unk4 = 0;
    } else {
        for (;;) {
            if (entry->modelData != 0 && strcmp(name, entry->name) == 0) break;
            if (entry->next != 0) {
                entry = entry->next;
            } else {
                void *data;
                entry->next = fn_801E1C7C(0x44);
                next = entry->next;
                memset(next, 0, 0x44);
                next->previous = entry;
                data = fn_801E1C7C(archiveEntry->size);
                memcpy(data, archiveEntry->data, archiveEntry->size);
                next->modelData = mldLoadTexturesAndRelocate(data);
                bResolveModelChunkRoots(next);
                strcpy(next->name, name);
                next->unk4 = 0;
                break;
            }
        }
    }
}

void bStageLoadSceneryArchives(void **smlDataOut, void **sstDataOut)
{
    char name[0x28];
    akFioFile *file;
    u32 size;
    if (lbl_803098C8.loadedData[0] == 0) {
        sprintf(name, bStageSmlNameFormat, lbl_80309E5C.resourceId);
        file = fioOpen(name);
        size = file->sizeBytes;
        *smlDataOut = fn_801E1C7C(size);
        akFioReadToBuffer(file, *smlDataOut, size);
        fioClose(file);
    } else {
        memSetAllocationCategory(0, lbl_803098C8.loadedData[0]);
        *smlDataOut = lbl_803098C8.loadedData[0];
        lbl_803098C8.loadedData[0] = 0;
    }
    if (lbl_803098C8.loadedData[1] == 0) {
        akFioFile *file;
        u32 size;
        sprintf(name, bStageSstAndIconNames.sstFormat, lbl_80309E5C.resourceId);
        file = fioOpen(name);
        size = file->sizeBytes;
        *sstDataOut = fn_801E1C7C(size);
        akFioReadToBuffer(file, *sstDataOut, size);
        fioClose(file);
    } else {
        memSetAllocationCategory(0, lbl_803098C8.loadedData[1]);
        *sstDataOut = lbl_803098C8.loadedData[1];
        lbl_803098C8.loadedData[1] = 0;
    }
}

/* NON_MATCHING: bStageLoadScenery - Saved-register allocation and loop addressing differ after pointer-cache and indexed/sequential traversal probes; both filename branches, relocation and final free reviewed. */
void bStageLoadScenery(void)
{
    struct bStageArchiveHeader {
        s16 unk0, unk2, entryCount, unk6;
        bStageArchiveEntry entries[1];
    } *smlArchive, *sstArchive;
    void *smlData, *sstData;
    bStageArchiveEntry *smlEntries, *sstEntries;
    char name[0x40];
    u8 groupIndex;
    bStatusPanelInitResources();
    lbl_80309E5C.resourceId = (u8)lbl_803097F0[2];
    bStageLoadSceneryArchives(&smlData, &sstData);
    smlArchive = smlData;
    sstArchive = sstData;
    smlEntries = smlArchive->entries;
    sstEntries = sstArchive->entries;
    lbl_80309E5C.groups = fn_801E1C7C(smlArchive->entryCount * 0x2C);
    for (groupIndex = 0; groupIndex < smlArchive->entryCount; groupIndex++) {
        lbl_80309E5C.groupIndex = groupIndex;
        smlEntries[groupIndex].data = (u8 *)smlEntries[groupIndex].data + (u32)smlArchive;
        bStageRegisterSceneryModel(&smlEntries[groupIndex]);
        if (lbl_80309E5C.resourceId < 100) {
            sprintf(name, (const char *)&bStageZeroVector + 0x30, lbl_80309E5C.resourceId, groupIndex);
        } else {
            sprintf(name, (const char *)&bStageZeroVector + 0x40, lbl_80309E5C.resourceId, groupIndex);
        }
        bAcquireMldResourceWithData((const char *)&bStageZeroVector + 0x50, name,
                   &lbl_80309E5C.groups[groupIndex].resource, smlEntries[groupIndex].data);
        sstEntries[groupIndex].data = (u8 *)sstEntries[groupIndex].data + (u32)sstArchive;
        bStageLinkSceneryCommands(groupIndex * 2 + 1, sstEntries[groupIndex].data);
    }
    memFree(smlData);
}

void bStageSetFogFadeEnabled(s32 enabled)
{
    if (enabled == 1) lbl_80309E5C.flags |= 0x01000000;
    else lbl_80309E5C.flags &= ~0x01000000;
}

#undef B_STAGE_SCENERY_AT

__declspec(section ".sdata2") const f32 bStageRotationFrameRate[2] = {30.0f, 0.0f};
