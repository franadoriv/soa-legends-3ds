#include "game/model/animation_frames.h"
#include "game/memory.h"

extern void GXInvalidateVtxCache(void);
extern void modelApplyUvSnapshotOffset(void *, s32, s32);
extern void fn_80299040(texAnimTextureList *);
extern void modelDrawWithMotion(s32, void *, void *, s32, f32);
extern void modelDrawByMode(s32, void *);
extern void actorDrawStaticModel(animPathActorView *);
extern f32 fn_80291A5C(f32);

typedef struct animPathBezierInfo {
    s32 unk0;
    s32 *pointCount;
} animPathBezierInfo;

extern void fn_80291458(f32 *, animPathFrame *, animPathBezierInfo *, f32);

/* [V] The unit owns this 16-byte zero initializer in .rodata. The remaining
 * .sdata2 pool is emitted by the numeric expressions below. */
const animPathColor animPathZeroColor = {{0.0f, 0.0f, 0.0f, 0.0f}};

void texAnimDrawFrameWithMotion(s32 drawMode, texAnimBinding *binding, s16 textureFrame, void *motion, f32 motionFrame)
{
    texAnimTextureList textureList;
    void *model;
    s32 textureOffset;
    texAnimAtlasFrame *atlasFrame;
    texAnimTextureList *modelTextures = binding->modelTextures;
    texAnimTextureList *frameTextures = binding->frameTextures;

    textureList.count = modelTextures->count;
    if (textureFrame >= binding->frameCount) {
        textureFrame = 0;
    }
    if (binding->uvSnapshot != 0) {
        atlasFrame = (texAnimAtlasFrame *)binding->atlasFrames + textureFrame;
        model = binding->model;
        textureOffset = atlasFrame->textureIndex;
        if (textureFrame != binding->currentFrame) {
            binding->currentFrame = textureFrame;
            modelApplyUvSnapshotOffset(binding->uvSnapshot, atlasFrame->uOffset, atlasFrame->vOffset);
        }
    } else if (binding->unkC == 0) {
        model = binding->model;
        textureOffset = modelTextures->count * textureFrame;
    }
    /* [V] No assignments to model/textureOffset in the remaining branch. */
    GXInvalidateVtxCache();
    textureList.textures = frameTextures->textures + textureOffset;
    fn_80299040(&textureList);
    modelDrawWithMotion(drawMode, model, motion, 0, motionFrame);
}

/* NON_MATCHING: texAnimDrawFrame - Saved registers and prologue scheduling differ after declaration/scope and compiler/inline probes; negative-index and cache paths reviewed. */
void texAnimDrawFrame(s32 drawMode, texAnimBinding *binding, s16 textureFrame)
{
    texAnimTextureList textureList;
    texAnimTextureList *modelTextures;
    texAnimTextureList *frameTextures;
    void *model;
    s32 textureOffset;
    texAnimAtlasFrame *atlasFrame;

    if (textureFrame < 0) {
        return;
    }
    modelTextures = binding->modelTextures;
    frameTextures = binding->frameTextures;
    textureList.count = modelTextures->count;
    if (textureFrame >= binding->frameCount) {
        textureFrame = 0;
    }
    if (binding->uvSnapshot != 0) {
        atlasFrame = (texAnimAtlasFrame *)binding->atlasFrames + textureFrame;
        model = binding->model;
        textureOffset = atlasFrame->textureIndex;
        if (textureFrame != binding->currentFrame) {
            binding->currentFrame = textureFrame;
            modelApplyUvSnapshotOffset(binding->uvSnapshot, atlasFrame->uOffset, atlasFrame->vOffset);
        }
    } else if (binding->unkC == 0) {
        model = binding->model;
        textureOffset = modelTextures->count * textureFrame;
    }
    /* [V] No assignments to model/textureOffset in the remaining branch. */
    GXInvalidateVtxCache();
    textureList.textures = frameTextures->textures + textureOffset;
    fn_80299040(&textureList);
    modelDrawByMode(drawMode, model);
}

#define COPY3(dst, src) \
    (dst)[0] = (src)[0]; \
    (dst)[1] = (src)[1]; \
    (dst)[2] = (src)[2]
#define COPY4(dst, src) \
    COPY3(dst, src); \
    (dst)[3] = (src)[3]
#define LERP3(dst, a, b, t) \
    (dst)[0] = (t) * ((b)[0] - (a)[0]) + (a)[0]; \
    (dst)[1] = (t) * ((b)[1] - (a)[1]) + (a)[1]; \
    (dst)[2] = (t) * ((b)[2] - (a)[2]) + (a)[2]
#define LERP4(dst, a, b, t) \
    LERP3(dst, a, b, t); \
    (dst)[3] = (t) * ((b)[3] - (a)[3]) + (a)[3]

s32 animPathSampleFrameLerp(f32 *outPosition, f32 *outScale, f32 *outColor, animPathSequence *sequence, f32 frameTime)
{
    s32 lastFrame = sequence->frameCount - 1;
    animPathFrame *frame = sequence->frames;
    s32 frameIndex;
    f32 fraction;

    if ((f32)lastFrame >= frameTime) {
        frameIndex = (s32)frameTime;
        frame += frameIndex;
        fraction = frameTime - (f32)frameIndex;
        if (0.0f == fraction) {
            if (outPosition != 0) {
                COPY3(outPosition, frame->position);
            }
            if (outScale != 0) {
                COPY3(outScale, frame->scale);
            }
            if (outColor != 0) {
                COPY4(outColor, frame->color.values);
            }
        } else {
            if (outPosition != 0) {
                LERP3(outPosition, frame->position, frame[1].position, fraction);
            }
            if (outScale != 0) {
                LERP3(outScale, frame->scale, frame[1].scale, fraction);
            }
            if (outColor != 0) {
                LERP4(outColor, frame->color.values, frame[1].color.values, fraction);
            }
        }
        return 1;
    }
    return 0;
}

#define ADD3(dst, a, b) \
    (dst)[0] = (a)[0] + (b)[0]; \
    (dst)[1] = (a)[1] + (b)[1]; \
    (dst)[2] = (a)[2] + (b)[2]
#define ADD4(dst, a, b) \
    ADD3(dst, a, b); \
    (dst)[3] = (a)[3] + (b)[3]

void animPathDrawFrames(animPathActorView *actor, animPathSequence *sequence)
{
    animPathFrame *frame;
    long count = sequence->frameCount;
    frame = sequence->frames;
    if (count <= 0) {
        return;
    }
    do {
        ADD3(actor->pivot, frame->position, frame->positionOffset);
        ADD3(actor->scale, frame->scale, frame->scaleOffset);
        ADD4(actor->color, frame->color.values, frame->colorOffset.values);
        actorDrawStaticModel(actor);
        frame++;
    } while (--count > 0);
}

#define DELTA3(dst, a, b, t) \
    (dst)[0] = (t) * ((a)[0] - (b)[0]); \
    (dst)[1] = (t) * ((a)[1] - (b)[1]); \
    (dst)[2] = (t) * ((a)[2] - (b)[2])
#define DELTA4(dst, a, b, t) \
    DELTA3(dst, a, b, t); \
    (dst)[3] = (t) * ((a)[3] - (b)[3])
#define ZERO3(dst) (dst)[0] = (dst)[1] = (dst)[2] = 0.0f
#define ZERO4(dst) (dst)[0] = (dst)[1] = (dst)[2] = (dst)[3] = 0.0f

void animPathComputeFrameOffsets(animPathSequence *sequence, f32 frameOffset)
{
    s32 count = sequence->frameCount;
    animPathFrame *frame = sequence->frames;
    if (--count <= 0) {
        return;
    }
    if (0.0f <= frameOffset) {
        do {
            DELTA3(frame->positionOffset, frame[1].position, frame->position, frameOffset);
            DELTA3(frame->scaleOffset, frame[1].scale, frame->scale, frameOffset);
            DELTA4(frame->colorOffset.values, frame[1].color.values, frame->color.values, frameOffset);
            frame++;
        } while (--count > 0);
        ZERO3(frame->positionOffset);
        ZERO3(frame->scaleOffset);
        ZERO4(frame->colorOffset.values);
    } else {
        ZERO3(frame->positionOffset);
        ZERO3(frame->scaleOffset);
        ZERO4(frame->colorOffset.values);
        frameOffset = -frameOffset;
        do {
            DELTA3(frame[1].positionOffset, frame->position, frame[1].position, frameOffset);
            DELTA3(frame[1].scaleOffset, frame->scale, frame[1].scale, frameOffset);
            DELTA4(frame[1].colorOffset.values, frame->color.values, frame[1].color.values, frameOffset);
            frame++;
        } while (--count > 0);
    }
}

/* NON_MATCHING: animPathBakeScaleKeys - Tail-loop registers differ after a bounded permuter search and three manual attempts; key limits and zero/negative duration reviewed. */
void animPathBakeScaleKeys(animPathSequence *sequence, f32 *timeValueKeys, s32 remainingCount)
{
    f32 nextTime;
    f32 previousTime;
    f32 previousValue;
    f32 lastFrame;
    f32 duration;
    f32 valueStep;
    f32 frameOffset;
    s32 stopFrame;
    s32 frameIndex;
    animPathFrame *frame;

    if (remainingCount < 1 || sequence->frameCount < 3) {
        return;
    }
    previousValue = timeValueKeys[1];
    previousTime = 0.0f;
    lastFrame = (f32)sequence->frameCount - 1.0f;
    sequence->frames->scale[0] = sequence->frames->scale[1] = sequence->frames->scale[2] = previousValue;
    while (lastFrame >= (nextTime = timeValueKeys[0])) {
        frameIndex = (s32)previousTime;
        duration = nextTime - previousTime;
        frameOffset = 1.0f - (previousTime - (f32)frameIndex);
        stopFrame = (s32)nextTime;
        frameIndex++;
        frame = sequence->frames + frameIndex;
        valueStep = timeValueKeys[1] - previousValue;
        if (0.0f < duration) {
            valueStep /= duration;
        }
        while (stopFrame >= frameIndex++) {
            frame->scale[0] = frame->scale[1] = frame->scale[2] = valueStep * frameOffset + previousValue;
            frame++;
            frameOffset += 1.0f;
        }
        if (--remainingCount <= 0) {
            break;
        }
        previousTime = timeValueKeys[0];
        previousValue = timeValueKeys[1];
        timeValueKeys += 2;
    }
    frameIndex = (s32)timeValueKeys[0] + 1;
    frame = sequence->frames;
    previousValue = timeValueKeys[1];
    remainingCount = sequence->frameCount - frameIndex;
    frame += frameIndex;
    for (; remainingCount > 0; remainingCount--, frame++) {
        frame->scale[0] = frame->scale[1] = frame->scale[2] = previousValue;
    }
}

/* NON_MATCHING: animPathBakeAlphaKeys - Tail-loop registers differ after a bounded permuter search and three manual attempts; signed limits, interpolation and tail writes reviewed. */
void animPathBakeAlphaKeys(animPathSequence *sequence, f32 *timeValueKeys, s32 remainingCount)
{
    f32 nextTime;
    f32 previousTime;
    f32 previousValue;
    f32 lastFrame;
    f32 duration;
    f32 valueStep;
    f32 frameOffset;
    s32 stopFrame;
    s32 frameIndex;
    animPathFrame *frame;

    if (remainingCount < 1 || sequence->frameCount < 3) {
        return;
    }
    previousTime = 0.0f;
    lastFrame = (f32)sequence->frameCount - 1.0f;
    previousValue = timeValueKeys[1];
    sequence->frames->color.values[0] = previousValue;
    while (lastFrame >= (nextTime = timeValueKeys[0])) {
        frameIndex = (s32)previousTime;
        duration = nextTime - previousTime;
        frameOffset = 1.0f - (previousTime - (f32)frameIndex);
        stopFrame = (s32)nextTime;
        frameIndex++;
        frame = sequence->frames + frameIndex;
        valueStep = timeValueKeys[1] - previousValue;
        if (0.0f < duration) {
            valueStep /= duration;
        }
        while (stopFrame >= frameIndex++) {
            frame->color.values[0] = valueStep * frameOffset + previousValue;
            frame++;
            frameOffset += 1.0f;
        }
        if (--remainingCount <= 0) {
            break;
        }
        previousTime = timeValueKeys[0];
        previousValue = timeValueKeys[1];
        timeValueKeys += 2;
    }
    frameIndex = (s32)timeValueKeys[0] + 1;
    frame = sequence->frames;
    previousValue = timeValueKeys[1];
    remainingCount = sequence->frameCount - frameIndex;
    frame += frameIndex;
    for (; remainingCount > 0; remainingCount--, frame++) {
        frame->color.values[0] = previousValue;
    }
}

/* NON_MATCHING: animPathBuildFrames - Register/stack allocation and scheduling differ after temporary/local-order, expression and compiler probes; both curve modes and failure/degenerate paths reviewed. */
s32 animPathBuildFrames(animPathSequence *sequence, animPathKeyList *pathKeys, s32 addControlPoints)
{
    s32 pointCount;
    animPathBezierInfo bezierInfo;
    animPathColor zeroColor = animPathZeroColor;
    animPathKey *lastKey;
    s32 remainingCount;
    s32 controlPointCount;
    f32 *controlPointBuffer;
    f32 *nextControlPoint;
    f32 *segmentLengths;
    animPathKey *key;
    animPathFrame *frame;
    f32 dx, dy, dz;
    f32 totalLength;
    f32 frameInterval;
    f32 curveTime;
    f32 accumulatedWeight;
    f32 segmentWeight;
    f32 scaleStep;
    f32 alphaStep;

    if (pathKeys->frameCount != sequence->frameCount || pathKeys->keyCount < 3 || sequence->frameCount < 3) {
        return 0;
    }
    remainingCount = pathKeys->keyCount;
    controlPointCount = remainingCount;
    if (addControlPoints) {
        controlPointCount += (remainingCount - 2) * 2;
    }
    pointCount = controlPointCount;
    controlPointBuffer = fn_801E1C7C(controlPointCount * 0xC + remainingCount * 4);
    if (controlPointBuffer == 0) {
        return 0;
    }
    nextControlPoint = controlPointBuffer + 3;
    segmentLengths = controlPointBuffer + pointCount * 3;
    COPY3(controlPointBuffer, pathKeys->keys[0].position);
    dx = pathKeys->keys[1].position[0] - pathKeys->keys[0].position[0];
    dy = pathKeys->keys[1].position[1] - pathKeys->keys[0].position[1];
    dz = pathKeys->keys[1].position[2] - pathKeys->keys[0].position[2];
    totalLength = *segmentLengths = fn_80291A5C(dz * dz + (dx * dx + dy * dy));
    key = pathKeys->keys + 1;
    remainingCount -= 2;
    segmentLengths++;
    if (addControlPoints) {
        do {
            nextControlPoint[0] = key->position[0] - 0.25f * dx;
            nextControlPoint[1] = key->position[1] - 0.25f * dy;
            nextControlPoint[2] = key->position[2] - 0.25f * dz;
            COPY3(nextControlPoint + 3, key->position);
            dx = key[1].position[0] - key->position[0];
            dy = key[1].position[1] - key->position[1];
            dz = key[1].position[2] - key->position[2];
            *segmentLengths = fn_80291A5C(dz * dz + (dx * dx + dy * dy));
            totalLength += *segmentLengths++;
            nextControlPoint[6] = key->position[0] + 0.25f * dx;
            nextControlPoint[7] = key->position[1] + 0.25f * dy;
            nextControlPoint[8] = key->position[2] + 0.25f * dz;
            key++;
            nextControlPoint += 9;
        } while (--remainingCount > 0);
    } else {
        do {
            COPY3(nextControlPoint, key->position);
            nextControlPoint += 3;
            dx = key[1].position[0] - key->position[0];
            dy = key[1].position[1] - key->position[1];
            dz = key[1].position[2] - key->position[2];
            *segmentLengths = fn_80291A5C(dz * dz + (dx * dx + dy * dy));
            totalLength += *segmentLengths++;
            key++;
        } while (--remainingCount > 0);
    }
    COPY3(nextControlPoint, key->position);
    frame = sequence->frames;
    COPY3(frame->position, pathKeys->keys[0].position);
    ZERO3(frame->scaleOffset);
    frame->color = zeroColor;
    frame->colorOffset = zeroColor;
    frame++;
    lastKey = pathKeys->keys + pathKeys->keyCount - 1;
    frameInterval = 1.0f / (sequence->frameCount - 1);
    curveTime = frameInterval;
    bezierInfo.pointCount = &pointCount;
    remainingCount = sequence->frameCount - 2;
    accumulatedWeight = 0.0f;
    do {
        fn_80291458(controlPointBuffer, frame, &bezierInfo, curveTime);
        ZERO3(frame->positionOffset);
        ZERO3(frame->scaleOffset);
        frame->color = zeroColor;
        frame->colorOffset = zeroColor;
        curveTime += frameInterval;
        frame++;
    } while (--remainingCount > 0);
    COPY3(frame->position, lastKey->position);
    ZERO3(frame->scaleOffset);
    frame->color = zeroColor;
    frame->colorOffset = zeroColor;
    segmentLengths = controlPointBuffer + pointCount * 3;
    pointCount = pathKeys->keyCount - 1;
    remainingCount = sequence->frameCount - 2;
    frame = sequence->frames;
    key = pathKeys->keys;
    frame->scale[0] = frame->scale[1] = frame->scale[2] = key->scale;
    frame->color.values[0] = key->alpha;
    curveTime = frameInterval;
    do {
        segmentWeight = *segmentLengths++ / totalLength;
        accumulatedWeight += segmentWeight;
        key++;
        if (curveTime <= accumulatedWeight) {
            segmentWeight /= frameInterval;
            scaleStep = (key->scale - frame->scale[0]) / segmentWeight;
            alphaStep = (key->alpha - frame->color.values[0]) / segmentWeight;
            do {
                frame[1].scale[0] = frame[1].scale[1] = frame[1].scale[2] = frame->scale[0] + scaleStep;
                frame[1].color.values[0] = frame->color.values[0] + alphaStep;
                curveTime += frameInterval;
                frame++;
                remainingCount--;
            } while (curveTime <= accumulatedWeight && remainingCount > 0);
        }
    } while (--pointCount > 0);
    frame[1].scale[0] = frame[1].scale[1] = frame[1].scale[2] = key->scale;
    frame[1].color.values[0] = key->alpha;
    memFree(controlPointBuffer);
    return 1;
}

animPathSequence *animPathCreateSequence(animPathKeyList *pathKeys, s32 addControlPoints)
{
    animPathSequence *sequence;
    s32 frameCount = pathKeys->frameCount;
    if (frameCount < 3 || pathKeys->keyCount < 3) {
        return 0;
    }
    sequence = fn_801E1C7C(frameCount * 0x50 + 8);
    if (sequence == 0) {
        return 0;
    }
    sequence->frames = (animPathFrame *)(sequence + 1);
    sequence->frameCount = frameCount;
    if (animPathBuildFrames(sequence, pathKeys, addControlPoints) == 0) {
        memFree(sequence);
        sequence = 0;
    }
    return sequence;
}
