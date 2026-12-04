#include "game/field/fld_hakken_texture.h"

void *memcpy(void *, const void *, u32);
void drawStateInitDefault(drawTextureRectState *);
s32 drawStatePush(drawTextureRectState *);
s32 drawStatePop(drawTextureRectState *);
void fn_80299040(fldDiscoveryTextureList *);
s32 fn_80298FE4(s32);
f32 priorityToDepth(f32);
void fn_80291064(drawTextureRectVertex *, s32, s32);
s32 scptTskInit(UnkTask *);
s32 scptTskConsumeActorTaskRequest(fldDiscoveryWork *);
s32 scptTskUpdateActor(fldDiscoveryWork *);
void scptTskReleaseActor(fldDiscoveryWork *);
s32 texListRelease(fldDiscoveryTextureList *, s32);
void mapReleaseTaskRecordAndCollider(UnkTask *);

#pragma dont_inline on

s32 fldRestoreDiscoveryBasePosition(UnkTask *task)
{
    fldDiscoveryWork *work = task->unk24;
    memcpy(&work->basePosition, &work->scriptContext->initialTargetPosition, 12);
    return 1;
}

/* NON_MATCHING: drawTextureRect - Quantized coordinate loads retain different register allocation and scheduling. */
void drawTextureRect(s32 x1, s32 y1, s32 x2, s32 y2, fldDiscoveryTextureList *textureList,
                s32 textureIndex, register f32 alpha, f32 priority)
{
    struct { s16 x1, y1, x2, y2; } bounds;
    drawTextureRectState state;
    drawTextureRectVertex vertices[4];
    u8 alphaByte;
    register u8 *quantizedAlpha = &alphaByte;
    register s16 *quantizedBounds = &bounds.x1;
    register f32 left, top, right, bottom;
    f32 vertexDepth;
    u32 color;
    bounds.x1 = (s16)x1; bounds.y1 = (s16)y1;
    bounds.x2 = (s16)x2; bounds.y2 = (s16)y2;
    if (textureList != 0) {
        drawStateInitDefault(&state);
        fn_80299040(textureList);
        if ((u32)(s16)textureIndex >= textureList->textureCount) textureIndex = (s16)(textureList->textureCount - 1U);
        fn_80298FE4((s16)textureIndex);
        vertexDepth = priorityToDepth(priority);
        alpha *= 255.0f;
        asm { psq_st alpha, 0(quantizedAlpha), 1, 2 }
        color = ((u32)alphaByte << 24) | 0xFFFFFF;
        asm { psq_l left, 0(quantizedBounds), 1, 5 }
        vertices[0].x = left;
        asm { psq_l top, 2(quantizedBounds), 1, 5 }
        vertices[0].y = top;
        vertices[0].u = 0.0f; vertices[0].v = 0.0f;
        vertices[1].x = left;
        asm { psq_l bottom, 6(quantizedBounds), 1, 5 }
        vertices[1].y = bottom;
        vertices[1].u = 0.0f; vertices[1].v = 1.0f;
        asm { psq_l right, 4(quantizedBounds), 1, 5 }
        vertices[2].x = right; vertices[2].y = top;
        vertices[2].u = 1.0f; vertices[2].v = 0.0f;
        vertices[3].x = right; vertices[3].y = bottom;
        vertices[3].u = 1.0f; vertices[3].v = 1.0f;
        vertices[0].z = vertexDepth; vertices[0].color = color;
        vertices[1].z = vertexDepth; vertices[1].color = color;
        vertices[2].z = vertexDepth; vertices[2].color = color;
        vertices[3].z = vertexDepth; vertices[3].color = color;
        if (drawStatePush(&state) != 0) {
            fn_80291064(vertices, 4, 1);
            drawStatePop(0);
        }
    }
}

/* NON_MATCHING: hakkenTexture - Coordinate conversion scheduling and switch branch layout differ. */
void hakkenTexture(UnkTask *task)
{
    fldDiscoveryWork *work = task->unk24;
    f32 x, y, slideStep;
    switch (task->unk19[0]) {
    case 0:
        work->position.x = 640.0f;
        work->position.y = 72.0f;
        work->position.z = -1.09f;
        work->textureList = work->resource->textureList;
        scptTskInit(task);
        task->unk19[0] = 3;
    case 3:
        if (scptTskConsumeActorTaskRequest(work) == 1) task->unk19[0] = 1;
        scptTskUpdateActor(work);
        break;
    case 1:
        scptTskUpdateActor(work);
        x = work->position.x; y = work->position.y;
        slideStep = 0.2f * (320.0f - x);
        drawTextureRect((s32)x, (s32)y, (s32)(256.0f + x),
                    (s32)(256.0f + y), work->textureList, 0, work->alpha, work->position.z);
        work->position.x += slideStep;
        if (scptTskConsumeActorTaskRequest(work) == 2) task->unk19[0] = 4;
        break;
    case 4:
        y = work->position.y; x = work->position.x;
        drawTextureRect((s32)x, (s32)y, (s32)(256.0f + x),
                    (s32)(256.0f + y), work->textureList, 0, work->alpha, work->position.z);
        work->alpha -= 0.06666667f;
        if (work->alpha < -1.0f) task->unk19[0] = 3;
        break;
    case 2:
    case 0xFF:
        scptTskReleaseActor(work);
        texListRelease(work->textureList, 0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
