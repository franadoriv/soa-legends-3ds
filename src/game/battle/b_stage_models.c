#include "game/battle/b_stage_models.h"

extern bStageStateView lbl_80309E5C;
extern UnkTask *lbl_80309700[12];
extern UnkTask *lbl_803475A8;

extern UnkTaskCallback bGetActorTaskCallback(s16);
extern s32 memAllocFilled(void **, u32, u8);
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern void *bFindModelNodeByPreorderIndex(void *, u32);
extern s32 bSceneControlSpawnRequestTasks(void *);
extern s32 bActorIsTaskRegistered(s32);
extern s32 bCameraCalcBoundaryFade(bStageVector *, f32 *, u8);
extern s32 bActorPushRenderParameters(void *);
extern void bActorPopRenderParameters(void);
extern void drawTransformedObjectDegrees(void *);
extern void fn_80299040(void *);
extern s32 texLoadTexList(void *);
extern void modelSetTextureFilterBit(void *);
extern void modelSetMaterialColor(void *, s32, s32);
extern void deformApplySineWaveToVertices(void *, void *, f32);
extern void deformCaptureRestPositions(void *, void *);
extern void deformComputeVertexDistances(void *, void *);
extern void modelApplyStripUvScroll(void *, void *, s32);
extern void drawStateInitDefault(bModelDrawStateView *);
extern s32 bIsActorAdjacentToTarget(s32, s32);
extern f64 __fabs(f64);

typedef char Actor_size[sizeof(bStageModelView) == 0x4C ? 1 : -1];
typedef char Group_size[sizeof(bStageModelGroup) == 0x14 ? 1 : -1];
typedef char State_size[sizeof(bStageModelState) == 0x4C ? 1 : -1];

/* NON_MATCHING: bStageCreateNodeWaveTask - pass 1: actor-array load scheduling differs; full request copy and signed indices reviewed. */
void bStageCreateNodeWaveTask(bStageTaskView *task)
{
    bStageWaveRequest *request = task->request;
    UnkTask *created;
    bStageModelWork *work;
    bStageModelState *state;

    if (request->actor < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].count) {
        created = taskCreateAfterCurrent(lbl_803475A8, bGetActorTaskCallback(4));
        memAllocFilled(&created->unk24, 0x58, 0);
        work = created->unk24;
        work->actor.node = bFindModelNodeByPreorderIndex(
            lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors[request->actor].node,
            (u16)request->node);
        memAllocFilled((void **)&work->state, 0x4C, 0);
        state = work->state;
        state->parameters = request->parameters;
        work->state->condition = -1;
    }
}

void bStageSpawnRequestTasks(bStageTaskView *task)
{
    bSceneControlSpawnRequestTasks(task->request);
}

/* NON_MATCHING: bStageCreateGroupModels - pass 1: structured loop register allocation and prologue scheduling differ; count reload and record initialization reviewed. */
void bStageCreateGroupModels(bStageTaskView *task)
{
    s32 i;
    s32 index;
    bStageModelView *source;

    lbl_80309E5C.groups[lbl_80309E5C.groupIndex].count =
        lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource->model->recordCount;
    lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors = fn_801E1C7C(
        lbl_80309E5C.groups[lbl_80309E5C.groupIndex].count * 0x4C);
    source = task->request;
    for (i = 0, index = 0; i < lbl_80309E5C.groups[lbl_80309E5C.groupIndex].count; ++source, ++index, ++i) {
        lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors[index] = *source;
        lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors[index].resource =
            lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource;
        bStageCreateModelTask((u8)i);
    }
}

s32 getGroundHeight(f32 *value)
{
    *value = 0.0f;
    return 1;
}

s32 bStageStartCameraModelFadeIn(u16 frames)
{
    s32 flags;
    if (lbl_80309E5C.flags & 0x40000000) {
        return 1;
    }
    flags = (lbl_80309E5C.flags = lbl_80309E5C.flags & 0x7FFFFFFF);
    lbl_80309E5C.flags = flags | 0x40000000;
    lbl_80309E5C.cameraFadeStep = 1.0f / (f32)frames;
    return 0;
}

s32 bStageStartCameraModelFadeOut(u16 frames)
{
    if (lbl_80309E5C.flags & 0x80000000) {
        return 2;
    }
    if (lbl_80309E5C.flags & 0x40000000) {
        return 1;
    }
    lbl_80309E5C.flags |= 0x80000000;
    lbl_80309E5C.cameraFadeStep = -1.0f / (f32)frames;
    return 0;
}

s32 bStageStartModelFadeIn(u16 frames)
{
    s32 flags;
    if (lbl_80309E5C.flags & 0x10000000) {
        return 1;
    }
    flags = (lbl_80309E5C.flags = lbl_80309E5C.flags & 0xDFFFFFFF);
    lbl_80309E5C.flags = flags | 0x10000000;
    lbl_80309E5C.modelFadeStep = 1.0f / (f32)frames;
    return 0;
}

s32 bStageStartModelFadeOut(u16 frames)
{
    if (lbl_80309E5C.flags & 0x20000000) {
        return 2;
    }
    if (lbl_80309E5C.flags & 0x10000000) {
        return 1;
    }
    lbl_80309E5C.flags |= 0x20000000;
    lbl_80309E5C.modelFadeStep = -1.0f / (f32)frames;
    return 0;
}

void bStageSetCameraFadeDisabled(s32 enabled)
{
    if (enabled != 0) {
        lbl_80309E5C.flags |= 0x04000000;
        return;
    }
    lbl_80309E5C.flags &= 0xFBFFFFFF;
}

void bStageScrollModelUvTask(bStageTaskView *task)
{
    u16 frame;
    u8 phase;
    bStageModelWork *work;
    bStageModelState *state;
    nodeObject *node;

    work = task->work;
    node = work->actor.node;
    state = work->state;
    if (node == 0) {
        task->state = 3;
    }
    phase = task->state;
    switch ((s32)phase) {
    case 0:
        frame = state->frame;
        if (frame >= state->delay) {
            task->state = 1;
            return;
        }
        state->frame = frame + 1;
        return;
    case 1:
        modelApplyStripUvScroll(node, &state->condition, 0);
        return;
    case 3:
        task->flags |= 0x40;
    case 2:
        return;
    }
}

/* NON_MATCHING: bStageDeformModelWaveTask - pass 1: floating registers in the frame increment differ; all switch, cleanup and signed-condition paths reviewed. */
void bStageDeformModelWaveTask(bStageTaskView *task)
{
    s16 condition;
    u16 frame;
    u8 phase;
    bStageModelState *state;
    nodeObject *node;
    bStageModelWork *work;

    work = task->work;
    node = work->actor.node;
    state = work->state;
    if (node == 0) {
        task->state = 3;
    }
    phase = task->state;
    switch ((s32)phase) {
    case 0:
        frame = state->frame;
        if (frame >= state->delay) {
            task->state = 1;
            state->savedModel = node->model;
            return;
        }
        state->frame = frame + 1;
        return;
    case 1:
        deformComputeVertexDistances(node, &state->parameters);
        deformCaptureRestPositions(node, &state->parameters);
        task->state = 2;
        return;
    case 2:
        condition = state->condition;
        /* [V] The callee sign-extends its low byte; the caller passes the
         * signed halfword unchanged (lha at 8007E5B0). */
        if (condition >= 0 && bActorIsTaskRegistered(condition) == 0) {
            task->state = 3;
        }
        deformApplySineWaveToVertices(node, &state->parameters, (f32)state->frame);
        state->frame = (s32)(1.0f + (f32)state->frame);
        return;
    case 3:
        if (state->parameters.vertexDistances != 0) {
            memFree(state->parameters.vertexDistances);
        }
        if (state->parameters.vertexPositions != 0) {
            memFree(state->parameters.vertexPositions);
        }
        task->flags |= 0x40;
        return;
    }
}

void bModelForceAlphaBlendDrawState(void *unused, bModelDrawStateView *state)
{
    state->flags |= 0x800;
    state->attributeOrMask = 0x800;
}

void bStageDrawCameraFadedModelTask(bStageTaskView *task)
{
    bStageVector position;
    nodeObject *node;
    f32 limit;
    f32 x;
    f32 z;
    f32 absX;
    f64 absZ;
    u8 axis;
    bStageModelWork *work = task->work;
    bStageModelState *state = work->state;

    switch ((s32)task->state) {
    case 0:
        task->state = 1;
        state->parameters.phase = 0.0f;
        break;
    default:
        if (lbl_80309E5C.flags & 0x80000000) {
            state->parameters.delta += lbl_80309E5C.cameraFadeStep;
            if (state->parameters.delta <= -1.0f) {
                state->parameters.delta = -1.0f;
            }
        } else if (lbl_80309E5C.flags & 0x40000000) {
            state->parameters.delta += lbl_80309E5C.cameraFadeStep;
            if (state->parameters.delta >= 0.0f) {
                state->parameters.delta = 0.0001f;
                lbl_80309E5C.flags &= 0xBFFFFFFF;
            }
        } else {
            state->parameters.delta = 0.0001f;
        }
        if (lbl_80309E5C.flags & 0x08000000) {
            state->parameters.fogEnabled = 1;
            state->parameters.fogColor = lbl_80309E5C.fogColor;
            state->parameters.fogDistanceScale = lbl_80309E5C.fogDistanceScale;
        } else {
            state->parameters.fogEnabled = 0;
        }
        if (!(lbl_80309E5C.flags & 0x04000000)) {
            nodeFindLastModelNode(work->actor.node, &node);
            x = node->positionX;
            position.x = x;
            absX = (f32)__fabs(x);
            position.y = node->positionY;
            z = node->positionZ;
            absZ = __fabs(z);
            position.z = z;
            if (absX > (f32)absZ) {
                axis = 0;
            } else {
                axis = 1;
            }
            if (bCameraCalcBoundaryFade(&position, &limit, axis) != 0) {
                if (lbl_80309E5C.flags & 0x40000000) {
                    if (limit < state->parameters.delta) {
                        state->parameters.delta = limit;
                        lbl_80309E5C.flags &= 0xBFFFFFFF;
                    }
                } else {
                    state->parameters.delta = limit;
                }
            }
        }
        if (bActorPushRenderParameters(&state->parameters.delta) != 0) {
            fn_80299040(work->actor.textureList);
            if (state->parameters.delta > -1.0f) {
                drawTransformedObjectDegrees(work);
            }
            bActorPopRenderParameters();
        }
        return;
    }
}

void bStageDrawFadedModelTask(bStageTaskView *task)
{
    bModelDrawStateView draw;
    bStageModelWork *work = task->work;
    bStageModelState *state = work->state;

    switch ((s32)task->state) {
    case 0:
        task->state = 1;
        state->parameters.phase = 0.0f;
        break;
    default:
        drawStateInitDefault(&draw);
        if (lbl_80309E5C.flags & 0x20000000) {
            state->parameters.delta += lbl_80309E5C.modelFadeStep;
            if (state->parameters.delta <= -1.0f) {
                state->parameters.delta = -1.0f;
            }
        } else if (lbl_80309E5C.flags & 0x10000000) {
            state->parameters.delta += lbl_80309E5C.modelFadeStep;
            if (state->parameters.delta >= 0.0f) {
                state->parameters.delta = 0.0f;
                lbl_80309E5C.flags &= 0xEFFFFFFF;
            }
        } else {
            state->parameters.delta = 0.0f;
        }
        if (lbl_80309E5C.flags & 0x08000000) {
            state->parameters.fogEnabled = 1;
            state->parameters.fogColor = lbl_80309E5C.fogColor;
            state->parameters.fogDistanceScale = lbl_80309E5C.fogDistanceScale;
        } else {
            state->parameters.fogEnabled = 0;
        }
        if (bActorPushRenderParameters(&state->parameters.delta) != 0) {
            fn_80299040(work->actor.textureList);
            if (state->parameters.delta > -1.0f) {
                drawTransformedObjectDegrees(work);
            }
            bActorPopRenderParameters();
        }
        return;
    }
}

void bStageCreateModelTask(u8 actor)
{
    bStageModelRecordView *lookup;
    UnkTask *created;
    bStageModelWork *work;
    s16 callback;
    s32 index = actor;
    bStageModelView *source;

    source = &lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors[index];
    callback = source->taskCallbackIndex;
    mldGetRecordFirstModelBlock(lbl_80309E5C.groups[lbl_80309E5C.groupIndex].resource->model,
        (mldRecordModelBlock **)&lookup, source->modelRecordIndex);
    created = taskCreateAfterCurrent(lbl_803475A8, bGetActorTaskCallback(callback));
    memAllocFilled(&created->unk24, 0x58, 0);
    work = created->unk24;
    work->actor = lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors[index];
    work->actor.textureList = &lookup->textureList;
    if (work->actor.textureList->entries != 0) {
        work->actor.textureLoadResult = texLoadTexList(work->actor.textureList);
    } else {
        work->actor.textureList = 0;
    }
    work->actor.node = lookup->node;
    lbl_80309E5C.groups[lbl_80309E5C.groupIndex].actors[index] = work->actor;
    if (callback != 0xFF) {
        memAllocFilled((void **)&work->state, 0x54, 0);
        modelSetTextureFilterBit(work->actor.node);
        modelSetMaterialColor(work->actor.node, -1, 1);
    }
}

s32 bActorGetResult(s32 actor)
{
    UnkTask *task;
    s32 result = 0;

    task = lbl_80309700[actor];
    if (task != 0) {
        result = ((bStageModelWork *)task->unk24)->actor.result;
    }
    return result;
}

s32 bActorIsAdjacentToTarget(s32 actor, s32 target)
{
    return bIsActorAdjacentToTarget(actor, target);
}
