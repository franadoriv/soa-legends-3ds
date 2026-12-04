#include "game/effect/eff_support.h"
#include "game/memory.h"

extern s32 mldGetPolygonChunkStride(s32);
extern void *vertexAdvanceByFormat(u32, void *);
extern void debugPrintf(const char *, ...);
extern effTaskView *taskCreateAfterParentWithWork(effTaskView *, effTaskCallback, u32);
/* [V] 80226AE8 preserves its task in R3; 801CABE4 forwards the destination
 * and memmove's pointer return through 802AC6EC. Both results are unused. */
extern effTaskView *taskInsertSortedByOrder(effTaskView *);
extern effDrawStateView *drawStateCopyCurrent(effDrawStateView *);
extern s32 drawStatePush(effDrawStateView *), drawStatePop(effDrawStateView *);
extern void matrixStackPop(effMatrixView *), matrixStackPush(effMatrixView *);
extern void njUnitMatrix(effMatrixView *);
extern void njTranslate(effMatrixView *, f32, f32, f32);
extern void njRotateXYZ(effMatrixView *, s32, s32, s32);
extern void njScale(effMatrixView *, f32, f32, f32);
extern void njCalcPoint(effMatrixView *, effVectorView *, effVectorView *);
extern f32 njScalor(effVectorView *);
extern s32 fn_80299040(effTextureListView *);
extern s32 njPushMatrixEx(void), njPopMatrixEx(void);
extern void fn_80286EE8(void), fn_8028B498(void);
extern void njTranslateEx(effVectorView *), njRotateEx(effAnglesView *, s32);
extern void modelDrawWithMotion(u32, void *, effMotionView *, effMotionView *, f32);
extern void modelDrawByMode(u32, void *);
extern const char lbl_802B0EE8[];
extern s32 lbl_80347530;

/* [V] mldGetPolygonChunkStride returns strides 3/6/5 for the selected opcodes and
 * 0x80000000/0x80000001 for immediate records. Counts are signed halfwords;
 * their absolute values must remain s32 so -32768 becomes 32768. */
/* NON_MATCHING: effCountUvSnapshotStorage - pass 1: structured command traversal and register allocation differ; signed counts and every recursive path reviewed. */
void effCountUvSnapshotStorage(effModelNodeView *node, u32 *recordCount, u32 *uvWordCount)
{
    effChunkMeshView *mesh;
    s16 *cursor, *stripVertices;
    s32 stride, skip, stripCount, vertexCount;
    u32 opcode, wordCount;

    mesh = node->mesh;
    if (mesh != 0 && !(node->flags & 8) && mesh->commands != 0) {
        cursor = mesh->commands;
        wordCount = 0;
        do {
            opcode = (u8)*cursor++;
            stride = mldGetPolygonChunkStride(opcode);
            if (stride >= 0) skip = *cursor++;
            else skip = (u16)stride;
            if (stride > 0) {
                switch (opcode) {
                case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                    stripCount = *cursor & ~0xC000;
                    stripVertices = cursor + 1;
                    wordCount++;
                    do {
                        vertexCount = *stripVertices;
                        if (vertexCount < 0) vertexCount = -vertexCount;
                        wordCount += vertexCount * 2;
                        stripVertices += stride * vertexCount + 1;
                    } while (--stripCount > 0);
                    break;
                }
            }
            cursor += skip;
        } while (opcode != 0xFF);
        if (wordCount != 0) {
            *uvWordCount = wordCount + *uvWordCount + 1;
            *recordCount += 1;
        }
    }
    if (node->child != 0 && !(node->flags & 0x10))
        effCountUvSnapshotStorage(node->child, recordCount, uvWordCount);
    if (node->sibling != 0)
        effCountUvSnapshotStorage(node->sibling, recordCount, uvWordCount);
}

/* NON_MATCHING: effCollectUvSnapshotRecords - pass 1: structured nested command loops differ; mandatory first iterations and signed halfword copies preserved. */
void effCollectUvSnapshotRecords(effModelNodeView *node, effUvSnapshotRecord **records, s16 **savedUvOutput)
{
    effChunkMeshView *mesh;
    s16 *polygonChunks, *cursor, *command, *stripVertices, *uvWords;
    s32 stride, skip, stripCount, vertexCount;
    u32 opcode, wordCount;

    mesh = node->mesh;
    if (mesh != 0 && !(node->flags & 8) && mesh->commands != 0) {
        polygonChunks = mesh->commands;
        uvWords = *savedUvOutput;
        cursor = polygonChunks;
        wordCount = 0;
        do {
            command = cursor;
            opcode = (u8)*cursor++;
            stride = mldGetPolygonChunkStride(opcode);
            if (stride >= 0) skip = *cursor++;
            else skip = (u16)stride;
            if (stride > 0) {
                switch (opcode) {
                case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
                    *uvWords++ = (u16)(command - polygonChunks);
                    wordCount++;
                    stripVertices = cursor + 1;
                    stripCount = *cursor & ~0xC000;
                    do {
                        vertexCount = *stripVertices++;
                        if (vertexCount < 0) vertexCount = -vertexCount;
                        wordCount += vertexCount * 2;
                        do {
                            uvWords[0] = stripVertices[1];
                            uvWords[1] = stripVertices[2];
                            stripVertices += stride;
                            uvWords += 2;
                        } while (--vertexCount > 0);
                    } while (--stripCount > 0);
                    break;
                }
            }
            cursor += skip;
        } while (opcode != 0xFF);
        if (wordCount != 0) {
            *uvWords = -1;
            (*records)->wordCount = wordCount + 1;
            (*records)->polygonChunks = polygonChunks;
            (*records)->savedUvWords = *savedUvOutput;
            *savedUvOutput = uvWords + 1;
            *records += 1;
        }
    }
    if (node->child != 0 && !(node->flags & 0x10))
        effCollectUvSnapshotRecords(node->child, records, savedUvOutput);
    if (node->sibling != 0)
        effCollectUvSnapshotRecords(node->sibling, records, savedUvOutput);
}

/* NON_MATCHING: effCreateUvSnapshot - pass 1: typed allocation cursors change scheduling; zero totals and allocation failure reviewed. */
effUvSnapshot *effCreateUvSnapshot(effModelNodeView *node)
{
    u32 recordCount, uvWordCount;
    effUvSnapshotRecord *records;
    s16 *uvWords;
    effUvSnapshot *result;
    uvWordCount = 0;
    recordCount = 0;
    effCountUvSnapshotStorage(node, &recordCount, &uvWordCount);
    if ((s32)recordCount == 0 || (s32)uvWordCount == 0) return 0;
    result = fn_801E1C7C(recordCount * 12 + uvWordCount * 2 + 12);
    if (result != 0) {
        records = (effUvSnapshotRecord *)(result + 1);
        uvWords = (s16 *)(records + recordCount);
        result->recordCount = recordCount;
        result->records = records;
        result->rootNode = node;
        effCollectUvSnapshotRecords(node, &records, &uvWords);
    }
    return result;
}

effWorkView *motionSetSecondaryByIndex(effWorkView *work, s32 index)
{
    effMotionTableView *table = work->resource->motions;
    effMotionView *motion;
    if (table->count > index) motion = table->motions[index];
    else motion = 0;
    if (motion != 0) {
        work->secondaryMotion = motion;
        return work;
    }
    work->secondaryMotion = 0;
    return work;
}

/* NON_MATCHING: motionSetByIndex - pass 2: unsigned frame conversion emits a private 2^52 bias instead of external-pool symbol lbl_80348D78; all instructions and literal values reviewed. */
effWorkView *motionSetByIndex(effWorkView *work, s32 index, f32 speed)
{
    effMotionTableView *table = work->resource->motions;
    effMotionView *motion;
    if (table->count > index) motion = table->motions[index];
    else motion = 0;
    if (motion != 0) {
        work->ended = 0;
        work->speed = speed;
        work->motion = motion;
        if (lbl_80348D70 > speed) work->frame = (f32)work->motion->frameCount - lbl_80348D74;
        else work->frame = lbl_80348D70;
    } else {
        work->motion = 0;
        work->speed = lbl_80348D70;
    }
    return work;
}

effTaskView *effCreateParticleTask(effTaskView *parent, effTaskCallback callback, s16 id, effResourceView *resource)
{
    effTaskView *task = taskCreateAfterParentWithWork(parent, callback, 0x270);
    effTaskView *next;
    effWorkView *work;
    /* [V] The diagnostic at 801DBE1C returns. The reference then accesses
     * the failed task allocation; do not declare the diagnostic noreturn. */
    if (task == 0) debugPrintf(lbl_802B0EE8);
    task->flags |= 1;
    task->work = (effWorkView *)(task + 1);
    if (task != 0) {
        parent->next = task->next;
        task->next = parent->previous;
        parent->previous = task;
        task->previous = parent;
        next = task->next;
        if (next != 0) next->previous = task;
        work = task->work;
        work->resource = resource;
        if (resource->task == 0) resource->task = task;
        work->attachmentContext = 0;
        work->unknown268 = 0;
        work->childTaskPool = 0;
        work->unknown260 = 0;
        work->unknown25C = 0;
        work->mask = -1;
        work->flags = 0;
        work->blendSource = 8;
        work->blendDestination = 6;
        work->id = id;
        work->resourceId = resource->id;
        work->unknown1BC = 0;
        task->work->model = parent->work->model;
        task->work->mode = parent->work->mode;
    }
    return task;
}

#pragma dont_inline on
/* NON_MATCHING: effPushModelDrawState - pass 1: numeric pool and stack scheduling differ; all ten draw-state words and masks reviewed. */
void effPushModelDrawState(effWorkView *work)
{
    effDrawStateView state;
    u32 flags, mode;
    drawStateCopyCurrent(&state);
    if (lbl_80347530 == 1) state.flags &= ~0x100;
    state.flags &= ~0x204;
    state.flags = 0x820;
    if (work->alpha == 0.0f) state.mode &= ~0x800;
    else state.mode |= 0x800;
    flags = state.flags & ~0x400;
    state.flags = flags;
    mode = state.mode & ~0x6000;
    state.alpha = work->alpha;
    state.color[0] = work->color[0];
    state.color[1] = work->color[1];
    state.color[2] = work->color[2];
    state.mode = mode;
    state.mask &= work->mask;
    state.flags = flags & ~0x40;
    state.mode = mode | work->flags;
    state.blendSource = work->blendSource;
    state.blendDestination = work->blendDestination;
    state.drawMode = work->mode;
    drawStatePush(&state);
}
#pragma dont_inline reset

/* [V] Bare ble tests the greater bit being clear, including unordered.
 * The corresponding taken-body conditions below are ordered strict >.
 * The initial cror(eq,gt,eq) is ordered >=, so NaN alpha draws. */
#define D294_ADVANCE_FRAME(work) do { \
    (work)->frame = (work)->frame + (work)->speed; \
    if (0.0f > (work)->speed) { \
        if (0.0f > (work)->frame) { \
            (work)->ended = 1; \
            (work)->frame = (f32)(work)->motion->frameCount - 1.0f; \
        } \
    } else if ((work)->frame > (f32)(work)->motion->frameCount - 1.0f) { \
        (work)->ended = 1; \
        (work)->frame = 0.0f; \
    } \
} while (0)

/* NON_MATCHING: effDrawModelAndAdvanceMotion - Pass 2: frame-advance literal and unsigned-conversion pool relocations remain after the permuter-guided accessor fix. */
void effDrawModelAndAdvanceMotion(effWorkView *work, s32 textureIndex, u32 textureFlags)
{
    effTextureListView texture;
    effParametersView *parameters;
    s32 contextHidden;
    u32 flags;
    if (work->attachmentContext != 0) contextHidden = work->attachmentContext->hidden;
    else contextHidden = 1;
    if ((contextHidden != 0 && work->hidden != 0) || lbl_80348D80 >= work->alpha) {
        if (work->motion != 0) {
            D294_ADVANCE_FRAME(work);
        } else work->ended = 1;
    } else {
        if (work->texture != 0) {
            texture.flags = textureFlags;
            texture.entries = work->texture->entries + textureIndex;
            fn_80299040(&texture);
        }
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        effPushModelDrawState(work);
        njTranslateEx(&work->translation);
        njRotateEx(&work->rotation, 1);
        njScale(0, work->scale.x, work->scale.y, work->scale.z);
        parameters = D294ResourceParameters(work->resource);
        if (parameters->count > 5) flags = parameters->values[5];
        else flags = 0;
        if (!(flags & ~0xFF)) work->drawFlags |= 0x5000;
        else {
            if (parameters->count > 5) flags = parameters->values[5];
            else flags = 0;
            work->drawFlags = flags;
        }
        if (work->motion != 0) {
            modelDrawWithMotion(work->drawFlags, work->model, work->motion, work->secondaryMotion, work->frame);
            D294_ADVANCE_FRAME(work);
        } else {
            modelDrawByMode(work->drawFlags, work->model);
            work->ended = 1;
        }
        drawStatePop(0);
        njPopMatrixEx();
    }
}
#undef D294_ADVANCE_FRAME

effWorkView *effInitParameterFlags(effWorkView *work)
{
    effParametersView *parameters = work->resource->parameters;
    u32 *value;
    work->parameterFlags = 0;
    if (parameters->values[16] != 0) {
        value = &parameters->values[17];
        work->parameterFlags |= 1;
    } else value = &parameters->values[17];
    if (*value != 0) work->parameterFlags |= 4;
    return work;
}

/* NON_MATCHING: effSetControllerTransform - pass 1: numeric pool differs; low-half old ID versus full new ID and state-three path reviewed. */
void effSetControllerTransform(effWorkView *work, effControllerTransform *transform)
{
    effActorContextView *context = work->attachmentContext;
    u16 oldId;
    u32 id;
    if (context != 0) {
        work->transformed = 1;
        oldId = context->targetId;
        context->targetId = transform->targetId + work->idOffset;
        context->node = transform->node;
        context->translation.x = transform->translation.x;
        context->translation.y = transform->translation.y;
        context->translation.z = transform->translation.z;
        context->rotation.x = transform->rotation.x;
        context->rotation.y = transform->rotation.y;
        context->rotation.z = transform->rotation.z;
        if (context->translation.x == 0.0f && context->translation.y == 0.0f &&
            context->translation.z == 0.0f && context->rotation.x == 0 &&
            context->rotation.y == 0 && context->rotation.z == 0)
            work->transformed = 0;
        else work->transformed = 1;
        id = context->targetId;
        if (oldId != id) { context->attachmentState = 1; return; }
        if (context->attachmentState == 3) { context->targetId = id | 0xFFFF0000; return; }
        context->attachmentState = 1;
    }
}

#pragma dont_inline on
/* NON_MATCHING: meshCalcMaxVertexDistance - pass 1: numeric pool and loop register allocation differ; signed vertex bound, format stride and null-stream early return reviewed. */
f32 meshCalcMaxVertexDistance(u32 axes, effMatrixView *matrix, effChunkMeshView *mesh, effVectorView *scale)
{
    effVectorView point, transformed;
    effVertexStreamView *stream;
    effVertexView *vertex;
    u32 format;
    s16 count;
    s32 i;
    f32 maximum, length;
    njUnitMatrix(matrix);
    stream = mesh->vertices;
    maximum = 0.0f;
    if (stream == 0) return maximum;
    format = stream->format;
    vertex = stream->vertices;
    count = stream->counts >> 16;
    for (i = 0; i < count; i++) {
        point.x = axes & 1 ? vertex->position.x * scale->x : 0.0f;
        point.y = axes & 2 ? vertex->position.y * scale->y : 0.0f;
        point.z = axes & 4 ? vertex->position.z * scale->z : 0.0f;
        vertex = vertexAdvanceByFormat(format, vertex);
        njCalcPoint(matrix, &point, &transformed);
        length = njScalor(&transformed);
        if (length > maximum) maximum = length;
    }
    matrixStackPop(matrix);
    return maximum;
}
#pragma dont_inline reset

f32 effCalcNodeTreeMaxRadius(u32 axes, effMatrixView *matrix, effModelNodeView *node, effVectorView *scale, f32 maximum)
{
    f32 length;
    njUnitMatrix(matrix);
    njTranslate(matrix, node->translation.x, node->translation.y, node->translation.z);
    njRotateXYZ(matrix, node->rotation.x, node->rotation.y, node->rotation.z);
    njScale(matrix, node->scale.x, node->scale.y, node->scale.z);
    if (node->mesh != 0) {
        length = meshCalcMaxVertexDistance(axes, matrix, node->mesh, scale);
        if (length > maximum) maximum = length;
    }
    if (node->child != 0) maximum = effCalcNodeTreeMaxRadius(axes, matrix, node->child, scale, maximum);
    matrixStackPop(matrix);
    if (node->sibling != 0) maximum = effCalcNodeTreeMaxRadius(axes, matrix, node->sibling, scale, maximum);
    return maximum;
}

f32 effCalcScaledModelRadius(u32 axes, effModelNodeView *node, effVectorView *scale)
{
    /* [V] Both zero loads reference 80348D70 (DOL word 00000000). */
    extern const f32 lbl_80348D70;
    effMatrixView *matrix;
    f32 result;
    if (node == 0) return lbl_80348D70;
    matrix = memCallocField(1, 0x40);
    njUnitMatrix(matrix);
    matrixStackPush(matrix);
    njScale(matrix, scale->x, scale->y, scale->z);
    result = effCalcNodeTreeMaxRadius(axes, matrix, node, scale, lbl_80348D70);
    matrixStackPop(0);
    if (matrix != 0) memFreeField(matrix);
    return result;
}

u8 effColorFloatToByte(register f32 value)
{
    u8 result;
    register u8 *quantized = &result;
    value = lbl_80348D84 * value;
    asm { psq_st value, 0(quantized), 1, 2 }
    return result;
}

f32 effColorByteToFloat(u8 value)
{
    u8 byte = value;
    register u8 *quantized = &byte;
    register f32 result;
    asm { psq_l result, 0(quantized), 1, 2 }
    return result * lbl_80348D88;
}

u8 effSignedColorFloatToByte(f32 value)
{
    u8 result;
    register u8 *quantized = &result;
    register f32 scaled = lbl_80348D84 * (lbl_80348D74 + value);
    asm { psq_st scaled, 0(quantized), 1, 2 }
    return result;
}

/* NON_MATCHING: effColorByteToSignedFloat - Pass 2: compiler-generated signed-conversion bias relocation remains; explicit conversion trial rejected after strict comparison. */
f32 effColorByteToSignedFloat(u8 value)
{
    return lbl_80348D88 * (f32)(value - 255);
}

effTaskView *effFindReusableTask(effTaskPool *pool, s32 slotCount)
{
    effTaskView **entry;
    effTaskView *task;
    s32 i;
    if (pool == 0) return 0;
    entry = pool->tasks;
    for (i = 0; i < slotCount; i++, entry++) {
        task = *entry;
        if (task != 0 && task->state == 3) return task;
    }
    return 0;
}

/* NON_MATCHING: taskRunList - pass 1: numeric pool and list register allocation differ; unordered order calls callback, and post-callback links are reloaded. */
void taskRunList(effTaskView *task)
{
    effTaskView *previous;
    effTaskCallback callback;
    while (task != 0) {
        callback = task->callback;
        previous = task;
        if (callback != 0) {
            if (task->order < 0.0f) taskInsertSortedByOrder(task);
            else callback(task);
        }
        callback = previous->callback;
        task = task->next;
        if (callback == 0) {
            if (previous->previous->kind == 0xFB) previous->previous->next = task;
            else previous->previous->previous = task;
            if (task != 0) task->previous = previous->previous;
            memFree(previous);
        }
    }
}

/* [V] R3 survives the store, and all nine direct callers ignore the result. */
effTaskView *effClearTaskCallback(effTaskView *task)
{
    task->callback = 0;
    return task;
}

void taskPoolDestroyTasks(effTaskPool *pool, s32 slotCount)
{
    s32 i = 0;
    effTaskView **entry;
    effTaskView *task, *previous, *next;
    if (pool != 0) {
        entry = pool->tasks;
        for (; i < slotCount; entry++, i++) {
            task = *entry;
            if (task != 0) {
                task->state = 0xFF;
                task = *entry;
                task->callback(task);
                task = *entry;
                previous = task->previous;
                if (previous->kind == 0xFB) previous->next = task->next;
                else previous->previous = task->next;
                task = *entry;
                next = task->next;
                if (next != 0) next->previous = task->previous;
                memFree(*entry);
                *entry = 0;
            }
        }
        pool->count = 0;
    }
}

void effDestroyTaskPool(effTaskPool *pool, s32 slotCount)
{
    s32 i = 0;
    effTaskView **entry;
    effTaskView *task, *previous, *next;
    if (pool != 0) {
        entry = pool->tasks;
        for (; i < slotCount; entry++, i++) {
            task = *entry;
            if (task != 0) {
                task->state = 0xFF;
                task = *entry;
                task->callback(task);
                task = *entry;
                previous = task->previous;
                if (previous->kind == 0xFB) previous->next = task->next;
                else previous->previous = task->next;
                task = *entry;
                next = task->next;
                if (next != 0) next->previous = task->previous;
                memFree(*entry);
                *entry = 0;
            }
        }
        if (pool != 0) memFreeField(pool);
    }
}

effTaskPool *taskPoolReleaseSlot(effTaskPool *pool, s32 index)
{
    if (index >= 0 && pool != 0) {
        if (pool->tasks[index] != 0) {
            pool->tasks[index] = 0;
            pool->count -= 1;
        }
    }
    return pool;
}

s32 taskPoolInsertFirstFree(effTaskPool *pool, effTaskView *task, s32 slotCount)
{
    s32 i = 0, result = -1;
    effTaskView **entry;
    if (pool == 0) return -1;
    entry = pool->tasks;
    for (; i < slotCount; entry++, i++) {
        if (*entry == 0) {
            *entry = task;
            result = i;
            pool->count += 1;
            break;
        }
    }
    if (result == -1) task->state = 0xFF;
    return result;
}
