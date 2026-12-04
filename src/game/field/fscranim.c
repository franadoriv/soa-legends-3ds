#include "game/field/fscranim.h"
#include "game/memory.h"

typedef struct fscranimDrawStateView { u8 unk0[0x1C]; s32 sourceBlend, destinationBlend, fogEnabled; u8 unk28[4]; } fscranimDrawStateView;
typedef struct fscranimColorVertex { f32 x, y, z; u32 color; } fscranimColorVertex;
typedef struct fscranimTexturedVertex { f32 x, y, z, u, v; u32 color; } fscranimTexturedVertex;
typedef s32 (*fscranimParameterCallback)(void *, fscranimWork *, void *, s16);
typedef struct fscranimParameterHandler { u32 kindAndWordCount; fscranimParameterCallback callback; } fscranimParameterHandler;

extern fscranimColorVertex lbl_80308DF0[4];
extern fscranimTexturedVertex lbl_80308E30[4];
extern void fn_80297DC8(s32 texture);
extern f32 priorityToDepth(f32 value);
extern void drawStateCopyCurrent(fscranimDrawStateView *state);
extern s32 drawStatePush(fscranimDrawStateView *state);
extern void drawStatePop(s32 state);
extern void fn_80296ED4(s32 value);
extern void fn_80291064(fscranimTexturedVertex *vertices, s32 count, s32 visible);
extern void fn_80290ED4(fscranimColorVertex *vertices, s32 count, s32 visible);
extern void *memAllocField(u32 size);
extern s32 fldActorLoadTextures(fscranimWork *work);
extern s32 scptTskConsumeActorTaskRequest(fscranimWork *work);
extern void fldDispatchParameterBlocks(UnkTask *task, fscranimParameterHandler *commands, s32 count);
extern void fldActorReleaseTaskResources(UnkTask *task);

typedef struct fscranimQuadOrder { s32 indices[4]; } fscranimQuadOrder;
const fscranimQuadOrder fscranimQuadStripOrder = {{0, 3, 1, 2}};
fscranimParameterHandler fscranimParameterHandlers[3] = {
    {0x0002FFFF, (fscranimParameterCallback)fscranimSetTextureTrack},
    {0x0003FFFF, (fscranimParameterCallback)fscranimSetAlphaTrack},
    {0x0004FFFF, (fscranimParameterCallback)fscranimSetColorTrack},
};

#pragma dont_inline on

/* NON_MATCHING: fscranimDrawScreenQuad - ARGB conversion scheduling differs after load, signedness and temporary probes. */
void fscranimDrawScreenQuad(fscranimWork *sourceWork)
{
    fscranimDrawStateView state;
    fscranimQuadOrder order = fscranimQuadStripOrder;
    fscranimArgbColor color;
    fscranimQuadBuffer *buffer;
    s32 visible;
    fscranimWork *work = sourceWork;
    fscranimTextureKey *key;
    fscranimTexturedVertex *vertex;
    u32 *colors;
    s32 alphaByte, redByte, greenByte, blueByte;
    f32 alpha, red, green, blue;
    s32 useTexture, vertexIndex, sourceIndex;
    f32 depth;
    if (0.0f >= work->alpha) return;
    buffer = work->quad;
    if (work->trackFlags & 1) {
        if (work->textureId == -1) return;
        key = work->textureTrack->keys;
        key += work->textureKeyIndex;
        fn_80297DC8(work->textureId);
        depth = priorityToDepth(key->priority);
        useTexture = 1;
        visible = ((work->textureTrack->flags >> 14) & 1) ^ 1;
    } else {
        depth = priorityToDepth(-1.0f);
        visible = 1;
        useTexture = 0;
    }
    colors = buffer->colors;
    alpha = work->alpha;
    red = work->red;
    green = work->green;
    blue = work->blue;
    alphaByte = (s32)alpha;
    redByte = (s32)red;
    greenByte = (s32)green;
    blueByte = (s32)blue;
    color.fields.a = alphaByte;
    color.fields.r = redByte;
    color.fields.g = greenByte;
    color.fields.b = blueByte;
    colors[0] = color.word;
    colors[1] = color.word;
    colors[2] = color.word;
    colors[3] = color.word;
    drawStateCopyCurrent(&state);
    state.sourceBlend = work->sourceBlend;
    state.destinationBlend = work->destinationBlend;
    state.fogEnabled = work->fogEnabled;
    drawStatePush(&state);
    if (useTexture != 0) fn_80296ED4(0x2000);
    if (useTexture != 0) {
        vertex = lbl_80308E30;
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++, vertex++) {
            sourceIndex = order.indices[vertexIndex];
            vertex->x = buffer->positions[sourceIndex].x;
            vertex->y = buffer->positions[sourceIndex].y;
            vertex->z = depth;
            vertex->u = 0.003921569f * buffer->uvs[sourceIndex].x;
            vertex->v = 0.003921569f * buffer->uvs[sourceIndex].y;
            vertex->color = buffer->colors[sourceIndex];
        }
        fn_80291064(lbl_80308E30, 4, visible);
    } else {
        for (vertexIndex = 0; vertexIndex < 4; vertexIndex++) {
            sourceIndex = order.indices[vertexIndex];
            lbl_80308DF0[vertexIndex].x = buffer->positions[sourceIndex].x;
            lbl_80308DF0[vertexIndex].y = buffer->positions[sourceIndex].y;
            lbl_80308DF0[vertexIndex].z = depth;
            lbl_80308DF0[vertexIndex].color = buffer->colors[sourceIndex];
        }
        fn_80290ED4(lbl_80308DF0, 4, visible);
    }
    drawStatePop(0);
}

s32 fscranimStepColorTrack(fscranimWork *work)
{
    fscranimColorTrack *track;
    s32 keyCount;
    fscranimColorKey *key;
    s32 endMode = 0;
    f32 divisor;
    if (work->colorTicksRemaining <= 1) {
        work->red = work->targetRed;
        work->green = work->targetGreen;
        work->blue = work->targetBlue;
        key = work->colorTrack->keys;
        work->colorKeyIndex++;
        track = work->colorTrack;
        keyCount = track->keyCount;
        if (keyCount <= work->colorKeyIndex) {
            endMode = track->flags & 255;
            switch (endMode) {
            case 1: work->colorKeyIndex = keyCount - 1; break;
            case 2: work->colorKeyIndex = 0; break;
            case 3: work->colorKeyIndex = keyCount - 1; break;
            }
        }
        key += work->colorKeyIndex;
        work->targetRed = (u32)key->r;
        work->targetGreen = (u32)key->g;
        work->targetBlue = (u32)key->b;
        work->colorTicksRemaining = key->duration;
    } else {
        divisor = work->colorTicksRemaining;
        work->red += (work->targetRed - work->red) / divisor;
        work->green += (work->targetGreen - work->green) / divisor;
        work->blue += (work->targetBlue - work->blue) / divisor;
        work->colorTicksRemaining--;
    }
    return endMode;
}

s32 fscranimStepAlphaTrack(fscranimWork *work)
{
    fscranimAlphaTrack *track;
    s32 keyCount;
    fscranimAlphaKey *key;
    s32 endMode = 0;
    if (work->alphaTicksRemaining <= 1) {
        work->alpha = work->targetAlpha;
        key = work->alphaTrack->keys;
        work->alphaKeyIndex++;
        track = work->alphaTrack;
        keyCount = track->keyCount;
        if (work->alphaKeyIndex >= keyCount) {
            endMode = track->flags & 255;
            switch (endMode) {
            case 1: work->alphaKeyIndex = keyCount - 1; break;
            case 2: work->alphaKeyIndex = 0; break;
            case 3: work->alphaKeyIndex = keyCount - 1; break;
            }
        }
        key += work->alphaKeyIndex;
        work->targetAlpha = (s32)(key->alpha & 255);
        work->alphaTicksRemaining = key->duration;
    } else {
        work->alpha += (work->targetAlpha - work->alpha) / work->alphaTicksRemaining;
        work->alphaTicksRemaining--;
    }
    return endMode;
}

/* NON_MATCHING: fscranimStepTextureTrack - Texture-key address formation and lookup load scheduling differ after typed-pointer and count probes. */
s32 fscranimStepTextureTrack(fscranimWork *work)
{
    fscranimTextureTrack *track;
    s32 keyCount;
    fscranimTextureKey *key;
    s32 endMode = 0;
    s16 textureIndex;
    fscranimTextureReferenceView **textureReference;
    if (work->textureTicksRemaining <= 1) {
        key = work->textureTrack->keys;
        work->textureKeyIndex++;
        track = work->textureTrack;
        keyCount = track->keyCount;
        if (keyCount <= work->textureKeyIndex) {
            endMode = track->flags & 255;
            switch (endMode) {
            case 1: work->textureKeyIndex = keyCount - 1; break;
            case 2: work->textureKeyIndex = 0; break;
            case 3: work->textureKeyIndex = keyCount - 1; break;
            }
        }
        work->textureTicksRemaining = key[work->textureKeyIndex].duration;
        key = work->textureTrack->keys;
        textureIndex = key[work->textureKeyIndex].textureIndex;
        if (textureIndex >= 0) {
            textureReference = &work->textures->entries[textureIndex].reference;
            work->textureId = *(*textureReference)->textureId;
        }
        else work->textureId = -1;
    } else work->textureTicksRemaining--;
    return endMode;
}

void fscranimAllocScreenQuad(fscranimWork *work)
{
    fscranimQuadBuffer *buffer = memAllocField(0x50);
    fscranimPoint2D *positions;
    u32 *colors;
    fscranimUv *uv;
    work->quad = buffer;
    if (buffer != 0) {
        positions = buffer->positionStorage;
        buffer->positions = positions;
        colors = (u32 *)(positions + 4);
        buffer->colors = colors;
        uv = (fscranimUv *)(colors + 4);
        buffer->uvs = uv;
        buffer->vertexCount = 4;
        positions[0].x = positions[0].y = 0.0f;
        uv[0].x = uv[0].y = 0;
        positions[1].x = 0.0f;
        positions[1].y = 480.0f;
        uv[1].x = 0;
        uv[1].y = 255;
        positions[2].x = 640.0f;
        positions[2].y = 480.0f;
        uv[2].x = uv[2].y = 255;
        positions[3].x = 640.0f;
        positions[3].y = 0.0f;
        uv[3].x = 255;
        uv[3].y = 0;
    }
}

/* NON_MATCHING: fscranimSetColorTrack - Mode and zero-index register allocation differs after size, return and declaration-order probes. */
s32 fscranimSetColorTrack(void *taskContext, fscranimWork *work, fscranimColorTrack *track, s16 payloadWords)
{
    s32 result = 0;
    s32 requiredWords = ((s32)sizeof(*track) + (track->keyCount - 1) * (s32)sizeof(track->keys[0])) / 4;
    if (requiredWords == payloadWords) {
        work->colorTrack = track;
        result = 6;
        work->colorKeyIndex = 0;
        if (track->flags & 0x8000) result = 10;
        work->destinationBlend = result;
        work->red = (u32)track->r;
        work->green = (u32)track->g;
        work->blue = (u32)track->b;
        work->targetRed = (u32)track->keys[0].r;
        work->targetGreen = (u32)track->keys[0].g;
        work->targetBlue = (u32)track->keys[0].b;
        work->colorTicksRemaining = track->keys[0].duration;
        work->trackFlags |= 4;
        result = 1;
    }
    return result;
}

s32 fscranimSetAlphaTrack(void *taskContext, fscranimWork *work, fscranimAlphaTrack *track, s16 payloadWords)
{
    s32 result = 0;
    s32 requiredWords = ((s32)sizeof(*track) + (track->keyCount - 1) * (s32)sizeof(track->keys[0])) / 4;
    if (requiredWords == payloadWords) {
        work->alphaTrack = track;
        work->alphaKeyIndex = 0;
        work->alpha = (u32)track->initialAlpha;
        work->targetAlpha = (s32)(track->keys[0].alpha & 255);
        work->alphaTicksRemaining = track->keys[0].duration;
        work->trackFlags |= 2;
        result = 1;
    }
    return result;
}

/* NON_MATCHING: fscranimSetTextureTrack - Texture-key address formation and lookup load scheduling differ after typed-pointer and size probes. */
s32 fscranimSetTextureTrack(void *taskContext, fscranimWork *work, fscranimTextureTrack *track, s16 payloadWords)
{
    s32 result = 0;
    s32 requiredWords = ((s32)sizeof(*track) + (track->keyCount - 1) * (s32)sizeof(track->keys[0])) / 4;
    s16 textureIndex;
    fscranimTextureKey *key;
    fscranimTextureReferenceView **textureReference;
    if (requiredWords == payloadWords) {
        work->textureTrack = track;
        result = 6;
        if (track->flags & 0x8000) result = 10;
        work->destinationBlend = result;
        work->textureKeyIndex = 0;
        work->textureTicksRemaining = track->keys[0].duration;
        key = work->textureTrack->keys;
        textureIndex = key[work->textureKeyIndex].textureIndex;
        if (textureIndex >= 0) {
            textureReference = &work->textures->entries[textureIndex].reference;
            work->textureId = *(*textureReference)->textureId;
        } else work->textureId = -1;
        work->trackFlags |= 1;
        result = 1;
    }
    return result;
}

void fscranim(UnkTask *task)
{
    s32 animationActive;
    fscranimWork *work = task->unk24;
    switch (task->unk19[0]) {
    case 0:
        work->textures = work->resource->textures;
        if (fldActorLoadTextures(work) == 0) work->textures = 0;
        work->alpha = work->red = work->green = work->blue = 255.0f;
        fscranimAllocScreenQuad(work);
        switch (scptTskConsumeActorTaskRequest(work)) {
        case 0: task->unk19[0] = 1; break;
        case 1: task->unk19[0] = 2; break;
        case 2: task->unk19[0] = 1; break;
        }
        task->unk20 = -1.0f;
        break;
    case 1:
        if (scptTskConsumeActorTaskRequest(work) == 1) task->unk19[0] = 2;
        break;
    case 2:
        fldDispatchParameterBlocks(task, fscranimParameterHandlers, 3);
        task->unk19[0] = 3;
        /* fall through */
    case 3:
        if (scptTskConsumeActorTaskRequest(work) != 2) {
            animationActive = 1;
            fscranimDrawScreenQuad(work);
            if ((work->trackFlags & 1) && fscranimStepTextureTrack(work) == 3) animationActive = 0;
            if ((work->trackFlags & 2) && fscranimStepAlphaTrack(work) == 3) animationActive = 0;
            if ((work->trackFlags & 4) && fscranimStepColorTrack(work) == 3) animationActive = 0;
            if (animationActive == 0) task->unk19[0] = 1;
        } else task->unk19[0] = 1;
        break;
    case 254:
        break;
    default:
        if (work->quad != 0) memFreeField(work->quad);
        fldActorReleaseTaskResources(task);
        break;
    }
}

#pragma dont_inline reset
