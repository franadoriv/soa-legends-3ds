#include "game/effect/eff_screen_sprite_shield.h"

typedef struct effScreenTransition {
    s32 mode;
    BVertex *vertices;
    u16 gridDivisions, unknownA, unknownC, frames;
    u32 elapsedFrames;
    f32 scale, depth;
} effScreenTransition;
typedef struct effScreenWave {
    BVertex *vertices;
    s16 vertexCount, mode;
    f32 frequency, amplitude, phase, secondPhase, speed;
} effScreenWave;
typedef struct effScreenCapture {
    u32 flags;
    BDrawState draw;
    u32 error, unknown30;
    void *buffer;
    u32 textureId;
    BTextureDesc descriptor;
    BTextureList textures;
    u8 image[0x48];
} effScreenCapture;
typedef struct effScreenTaskWork { u32 unknown0; s32 mode; } effScreenTaskWork;

static effScreenTransition effScreenTransitionState;
static effScreenWave effScreenWaveState;
static effScreenCapture effScreenCaptureState;

typedef char effScreenTransitionSize[sizeof(effScreenTransition) == 0x1C ? 1 : -1];
typedef char effScreenWaveSize[sizeof(effScreenWave) == 0x1C ? 1 : -1];
typedef char effScreenCaptureSize[sizeof(effScreenCapture) == 0x98 ? 1 : -1];
typedef char BWorkSize[sizeof(BWork) == 0x270 ? 1 : -1];
typedef char effShieldEffectSize[sizeof(effShieldEffect) == 0x114 ? 1 : -1];
typedef char effShieldNodeSize[sizeof(effShieldNode) == 0x80 ? 1 : -1];
typedef char BVertexSize[sizeof(BVertex) == 0x18 ? 1 : -1];
typedef char BQuadSize[sizeof(BQuad) == 0x2C ? 1 : -1];

void gfxCaptureFrameToTexture(void);
void fn_80297DC8(u32);
void fn_80291064(BVertex *, s32, s32);
void fn_80298ED0(s32);
void GXDrawDone(void);
void GXSetTexCopySrc(u16, u16, u16, u16);
void GXSetTexCopyDst(u16, u16, u32, s32);
void GXCopyTex(void *, s32);
u32 texAllocTextureId(void);
void fn_80297DB4(void *, void *, u32, u32, u32);
void fn_80297DA4(void *, void *, u32, u32);
s32 njLoadTexture(void *);
typedef struct BTextureError { u32 unknown0[2]; u32 error; } BTextureError;
BTextureError *fn_80298E6C(void);
void fn_80297B5C(u32);
u32 __cvt_fp2unsigned(f64);
f64 __frsqrte(f64);
f64 __fnmsub(f64, f64, f64);
f32 __fmadds(f32, f32, f32);
f64 __fmadd(f64, f64, f64);
f32 __fnmsubs(f32, f32, f32);
void *memcpy(void *, const void *, u32);

#pragma dont_inline on

/* NON_MATCHING: effScreenDrawDepthGrid - pass 1: wrapped vertex indexing and FPR allocation differ; Unfused f32 squared distance, zero/NaN divisor branch, wrapped u16-square count, four-vertex draw and timer cleanup. */
void effScreenDrawDepthGrid(void)
{
    s32 i, count;
    BVertex *vertex;
    f32 x, y, xx, yy, distance;
    drawStatePush(&effScreenCaptureState.draw);
    if (effScreenTransitionState.elapsedFrames == 0) gfxCaptureFrameToTexture();
    count = (s32)((u32)effScreenTransitionState.gridDivisions * effScreenTransitionState.gridDivisions * 4U);
    for (i = 0; i < count; ++i) {
        vertex = &effScreenTransitionState.vertices[i];
        x = effScreenTransitionState.scale * (vertex->x - 320.0f);
        y = effScreenTransitionState.scale * (vertex->y - 240.0f);
        xx = x * x;
        yy = y * y;
        distance = xx + yy;
        vertex->z = distance != lbl_80348E88 ? effScreenTransitionState.depth / distance : effScreenTransitionState.depth;
        if (i % 4 == 3) {
            fn_80297DC8(0x1869E);
            fn_80291064(&effScreenTransitionState.vertices[i - 3], 4, 0);
        }
    }
    ++effScreenTransitionState.elapsedFrames;
    if (effScreenTransitionState.elapsedFrames >= effScreenTransitionState.frames) effScreenRelease();
    drawStatePop(0);
}

/* NON_MATCHING: effScreenDrawFeedback - Typed quad and capture branches change stack layout and instruction scheduling. */
void effScreenDrawFeedback(void)
{
    BVertex quad[4];
    BImage *image;
    f32 depth = effScreenTransitionState.depth;
    f32 scale, x, y;
    u32 color;
    quad[0].x = quad[1].x = lbl_80348E88;
    quad[2].x = quad[3].x = lbl_80348E8C;
    quad[0].y = quad[2].y = lbl_80348E88;
    quad[1].y = quad[3].y = lbl_80348E90;
    quad[0].z = quad[1].z = quad[2].z = quad[3].z = depth;
    quad[0].u = quad[1].u = lbl_80348E88;
    quad[2].u = quad[3].u = lbl_80348E94;
    quad[0].v = quad[2].v = lbl_80348E88;
    quad[1].v = quad[3].v = lbl_80348E98;
    drawStatePush(&effScreenCaptureState.draw);
    if (effScreenTransitionState.elapsedFrames != 0) {
        if (effScreenTransitionState.mode >= 4 && effScreenTransitionState.mode < 6) {
            scale = effScreenTransitionState.scale - lbl_80348E70;
            x = 320.0f * scale;
            y = 240.0f * scale;
            quad[0].x = quad[1].x = -x;
            quad[2].x = quad[3].x = lbl_80348E8C + x;
            quad[0].y = quad[2].y = -y;
            quad[1].y = quad[3].y = lbl_80348E90 + y;
        }
        color = ((u32)(s32)(lbl_80348E9C * fn_80291A5C(
                    (f32)((u32)effScreenTransitionState.frames - effScreenTransitionState.elapsedFrames) /
                    (lbl_80348E70 + (f32)effScreenTransitionState.frames))) << 24) | 0xFFFFFF;
        quad[0].color.word = quad[1].color.word = quad[2].color.word = quad[3].color.word = color;
        if (effScreenCaptureState.buffer != 0 && (effScreenCaptureState.flags & 0x10)) {
            fn_80297DC8(effScreenCaptureState.textureId);
            fn_80291064(quad, 4, 1);
            effScreenCaptureState.flags &= ~0x10U;
        } else {
            fn_80297DC8(0x1869E);
            fn_80291064(quad, 4, 1);
            if (effScreenCaptureState.buffer != 0) effScreenCaptureState.flags |= 0x10;
        }
    }
    if (effScreenCaptureState.flags & 0x10) {
        fn_80299040(&effScreenCaptureState.textures);
        fn_80298ED0(0);
        GXDrawDone();
        GXSetTexCopySrc(0, 0, 0x400, 0x200);
        image = effScreenCaptureState.textures.desc->imageRef->image;
        GXSetTexCopyDst((u16)image->width, (u16)image->height, image->format, 0);
        GXCopyTex(effScreenCaptureState.textures.desc->imageRef->image->pixels, 1);
    } else gfxCaptureFrameToTexture();
    quad[0].x = quad[1].x = lbl_80348E88;
    quad[2].x = quad[3].x = lbl_80348E8C;
    quad[0].y = quad[2].y = lbl_80348E88;
    quad[1].y = quad[3].y = lbl_80348E90;
    quad[0].z = quad[1].z = quad[2].z = quad[3].z = depth;
    quad[0].color.word = quad[1].color.word = quad[2].color.word = quad[3].color.word = 0xFFFFFFFF;
    fn_80297DC8(0x1869E);
    fn_80291064(quad, 4, 0);
    ++effScreenTransitionState.elapsedFrames;
    if (effScreenTransitionState.elapsedFrames >= effScreenTransitionState.frames) effScreenRelease();
    drawStatePop(0);
}

#pragma fp_contract off
/* NON_MATCHING: effScreenStartTransition - Typed grid indexing and vertex stores differ in register allocation and instruction scheduling. */
void effScreenStartTransition(s8 mode, u8 flag, f32 depth, f32 count, f32 scale, f32 frames, f32 divisions)
{
    s32 row, column, index;
    f32 dx, dy, y0, y1, v0, v1, x0, x1, u0, u1;
    BVertex *quad;
    UnkTask *task;
    effScreenTaskWork *work;
    if (effScreenWaveState.vertices != 0) { memFreeField(effScreenWaveState.vertices); effScreenWaveState.vertices = 0; }
    if (effScreenTransitionState.vertices != 0) { memFreeField(effScreenTransitionState.vertices); effScreenTransitionState.vertices = 0; }
    effScreenTransitionState.gridDivisions = (u16)(s32)(divisions);
    effScreenTransitionState.unknownA = 0;
    effScreenTransitionState.unknownC = (u16)(s32)(count);
    effScreenTransitionState.elapsedFrames = 0;
    effScreenTransitionState.scale = scale;
    effScreenTransitionState.depth = depth;
    effScreenTransitionState.mode = mode;
    switch (mode) {
    case 5: effScreenAllocateFeedbackTexture(); break;
    case 6:
        effScreenTransitionState.scale = scale == lbl_80348E88 ? lbl_80348EA8 : lbl_80348E70 / scale;
        effScreenTransitionState.vertices = memCallocField(1, __cvt_fp2unsigned(lbl_80348EAC * (lbl_80348EB0 * (divisions * divisions))));
        dx = lbl_80348E8C / divisions;
        dy = lbl_80348E90 / divisions;
        for (row = 0; (f32)row < divisions; row = (s32)((u32)row + 1)) {
            y0 = (f32)row * dy; v0 = lbl_80348EB4 * y0;
            y1 = (f32)(s32)((u32)row + 1) * dy; v1 = lbl_80348EB4 * y1;
            for (column = 0; (f32)column < divisions; column = (s32)((u32)column + 1)) {
                index = (s32)((lbl_80348EB0 * ((f32)row * divisions)) + (f32)(s32)((u32)column * 4U));
                quad = (BVertex *)((u8 *)effScreenTransitionState.vertices + (u32)index * sizeof(BVertex));
                x0 = (f32)column * dx; u0 = lbl_80348EB8 * x0;
                x1 = (f32)(s32)((u32)column + 1) * dx; u1 = lbl_80348EB8 * x1;
                quad[0].x = quad[1].x = x0; quad[2].x = quad[3].x = x1;
                quad[0].y = quad[2].y = y0; quad[1].y = quad[3].y = y1;
                quad[0].z = quad[1].z = quad[2].z = quad[3].z = depth;
                quad[0].u = quad[1].u = u0; quad[2].u = quad[3].u = u1;
                quad[0].v = quad[2].v = v0; quad[1].v = quad[3].v = v1;
                quad[0].color.word = quad[1].color.word = quad[2].color.word = quad[3].color.word = 0xFFFFFFFF;
            }
        }
        break;
    }
    if ((s8)flag) effScreenCaptureState.flags |= 8;
    effScreenTransitionState.frames = frames == lbl_80348E88 ? 30 : (u16)(s32)(frames);
    if (effScreenTransitionState.unknownC == 0) effScreenTransitionState.unknownC = 1;
    effScreenCaptureState.flags |= 1;
    if ((effScreenCaptureState.flags & 1) && !(effScreenCaptureState.flags & 4)) {
        task = taskCreateAfterParentWithWork(lbl_80347588, effScreenTaskUpdate, 0x28);
        if (task) {
            task->unk24 = task->unk28;
            work = task->unk24;
            work->unknown0 = 0; work->mode = 1;
            effScreenCaptureState.flags |= 4;
        }
    }
}

#pragma fp_contract on
void effScreenAllocateFeedbackTexture(void)
{
    effScreenCaptureState.buffer = memCallocField(1, 0x100000);
    if (effScreenCaptureState.buffer) {
        effScreenCaptureState.textureId = texAllocTextureId();
        fn_80297DB4(effScreenCaptureState.image, effScreenCaptureState.buffer, 6, 0x400, 0x200);
        fn_80297DA4(&effScreenCaptureState.descriptor, effScreenCaptureState.image, effScreenCaptureState.textureId, 0x08800000);
        effScreenCaptureState.textures.count = 1;
        effScreenCaptureState.textures.desc = &effScreenCaptureState.descriptor;
        if (njLoadTexture(&effScreenCaptureState.textures) < 0) {
            effScreenCaptureState.error = fn_80298E6C()->error;
            fn_80297B5C(effScreenCaptureState.textureId);
            if (effScreenCaptureState.buffer) { memFreeField(effScreenCaptureState.buffer); effScreenCaptureState.buffer = 0; }
        } else effScreenCaptureState.error = 0;
    }
}

/* NON_MATCHING: effScreenRelease - pass 1: separate typed BSS bases change register reuse; Conditional frees in original order, repeated buffer test after release, error reset and two flag masks. */
void effScreenRelease(void)
{
    if (effScreenWaveState.vertices) { memFreeField(effScreenWaveState.vertices); effScreenWaveState.vertices = 0; }
    if (effScreenTransitionState.vertices) { memFreeField(effScreenTransitionState.vertices); effScreenTransitionState.vertices = 0; }
    if (effScreenCaptureState.buffer) {
        fn_80297B5C(effScreenCaptureState.textureId);
        if (effScreenCaptureState.buffer) { memFreeField(effScreenCaptureState.buffer); effScreenCaptureState.buffer = 0; }
    }
    effScreenCaptureState.error = 0;
    effScreenCaptureState.flags &= ~1U;
    effScreenCaptureState.flags &= ~4U;
}

/* NON_MATCHING: effScreenStartWave - Orientation switches are restored; vertex pair copies and BSS access still differ in instruction scheduling. */
void effScreenStartWave(s8 mode, s8 flag, f32 depth, f32 frequency, f32 amplitude, f32 period, f32 step)
{
    BVertex *vertices, *pairVertices;
    UnkTask *task;
    effScreenTaskWork *work;
    f32 count, distance, uv;
    s32 i, pair;
    if (effScreenWaveState.vertices) { memFreeField(effScreenWaveState.vertices); effScreenWaveState.vertices = 0; }
    if (effScreenTransitionState.vertices) { memFreeField(effScreenTransitionState.vertices); effScreenTransitionState.vertices = 0; }
    switch (mode) {
    case 0: case 2:
        count = lbl_80348EEC + lbl_80348EC0 / step;
        vertices = memCallocField(1, __cvt_fp2unsigned(lbl_80348EAC * count));
        effScreenWaveState.vertices = vertices;
        effScreenWaveState.vertexCount = (s16)(s32)(count);
        vertices[0].x = vertices[0].y = lbl_80348E88;
        vertices[0].z = depth;
        vertices[0].u = vertices[0].v = lbl_80348E88;
        vertices[0].color.word = mode >= 2 ? 0xFF7F7F7F : 0xFFFFFFFF;
        vertices[1].x = lbl_80348E88; vertices[1].y = lbl_80348E90;
        vertices[1].z = depth;
        vertices[1].u = lbl_80348E88; vertices[1].v = lbl_80348E98;
        vertices[1].color.word = mode >= 2 ? 0xFF7F7F7F : 0xFFFFFFFF;
        for (i = 2, pair = 1; i < effScreenWaveState.vertexCount; i += 2, ++pair) {
            pairVertices = vertices + i;
            distance = (f32)pair * step;
            pairVertices[0] = effScreenWaveState.vertices[0];
            uv = lbl_80348EB8 * distance;
            pairVertices[0].x += distance; pairVertices[0].u += uv;
            pairVertices[1] = effScreenWaveState.vertices[1];
            pairVertices[1].x += distance; pairVertices[1].u += uv;
        }
        break;
    case 1: case 3:
        count = lbl_80348EEC + lbl_80348ED0 / step;
        vertices = memCallocField(1, __cvt_fp2unsigned(lbl_80348EAC * count));
        effScreenWaveState.vertices = vertices;
        effScreenWaveState.vertexCount = (s16)(s32)(count);
        vertices[0].x = vertices[0].y = lbl_80348E88;
        vertices[0].z = depth;
        vertices[0].u = vertices[0].v = lbl_80348E88;
        vertices[0].color.word = mode >= 2 ? 0xFF7F7F7F : 0xFFFFFFFF;
        vertices[1].x = lbl_80348E8C; vertices[1].y = lbl_80348E88;
        vertices[1].z = depth;
        vertices[1].u = lbl_80348E94; vertices[1].v = lbl_80348E88;
        vertices[1].color.word = mode >= 2 ? 0xFF7F7F7F : 0xFFFFFFFF;
        for (i = 2, pair = 1; i < effScreenWaveState.vertexCount; i += 2, ++pair) {
            pairVertices = vertices + i;
            distance = (f32)pair * step;
            pairVertices[0] = effScreenWaveState.vertices[0];
            uv = lbl_80348EB4 * distance;
            pairVertices[0].y += distance; pairVertices[0].v += uv;
            pairVertices[1] = effScreenWaveState.vertices[1];
            pairVertices[1].y += distance; pairVertices[1].v += uv;
        }
        break;
    default:
        return;
    }
    effScreenWaveState.mode = mode;
    effScreenWaveState.frequency = frequency;
    effScreenWaveState.amplitude = amplitude;
    effScreenWaveState.phase = effScreenWaveState.secondPhase = lbl_80348E88;
    if (flag) effScreenCaptureState.flags |= 8;
    effScreenWaveState.speed = period == lbl_80348E88 ? lbl_80348EF0 : lbl_80348EE4 / period;
    effScreenCaptureState.flags |= 1;
    if ((effScreenCaptureState.flags & 1) && !(effScreenCaptureState.flags & 4)) {
        task = taskCreateAfterParentWithWork(lbl_80347588, effScreenTaskUpdate, 0x28);
        if (task) {
            task->unk24 = task->unk28;
            work = task->unk24;
            work->unknown0 = 0; work->mode = 0;
            effScreenCaptureState.flags |= 4;
        }
    }
}

void effScreenReleaseAndReset(void)
{
    effScreenRelease();
    memset(&effScreenTransitionState, 0, sizeof(effScreenTransitionState));
    memset(&effScreenWaveState, 0, sizeof(effScreenWaveState));
}

/* NON_MATCHING: effScreenInit - pass 1: separate typed BSS bases retain relocation differences; Two clears, redundant pointer/count clears, capture flags/error/buffer and draw-state initializer. */
void effScreenInit(void)
{
    memset(&effScreenTransitionState, 0, sizeof(effScreenTransitionState));
    memset(&effScreenWaveState, 0, sizeof(effScreenWaveState));
    effScreenWaveState.vertices = 0;
    effScreenTransitionState.vertices = 0;
    effScreenWaveState.vertexCount = 0;
    effScreenCaptureState.flags = 0;
    effScreenCaptureState.error = 0;
    effScreenCaptureState.buffer = 0;
    drawStateInitDefault(&effScreenCaptureState.draw);
}

/* NON_MATCHING: effScreenTaskUpdate - pass 1: structured callback dispatch changes branch selection; Task stop flag, FE/0 -> A fallthrough, both private-state modes, disabled/draw-state restore paths. */
void effScreenTaskUpdate(UnkTask *task)
{
    effScreenTaskWork *work;
    u8 flags = task->unk18;
    if (flags & 0x20) { task->unk18 = flags | 0x40; return; }
    switch (task->unk19[0]) {
    case 0: case 0xFE: task->unk19[0] = 10;
    case 10:
        work = task->unk24;
        switch (work->mode) {
        case 0:
            if (!(effScreenCaptureState.flags & 1)) { task->unk19[0] = 0xFF; return; }
            gfxCaptureFrameToTexture();
            if (!(effScreenCaptureState.flags & 8)) fn_80296ED4(0);
            effScreenDrawWave();
            fn_80296ED4(0x2000);
            return;
        case 1:
            if (!(effScreenCaptureState.flags & 1)) { task->unk19[0] = 0xFF; return; }
            if (!(effScreenCaptureState.flags & 8)) fn_80296ED4(0);
            if (effScreenTransitionState.mode == 6) effScreenDrawDepthGrid(); else effScreenDrawFeedback();
            fn_80296ED4(0x2000);
            return;
        }
        break;
    case 0xFF: task->unk18 = flags | 0x40; break;
    }
}
typedef struct effSpriteParameters {
    u32 unk0;
    u32 unk4;
    u32 unk8;
    u32 unkC;
    u32 unk10;
    u32 unk14;
    u32 unk18;
    u32 unk1C;
    u32 unk20;
    u32 unk24;
    u32 unk28;
    u32 unk2C;
    u32 unk30;
    u32 unk34;
    u32 unk38;
    u32 unk3C;
    u32 unk40;
    u32 transformUpdateMode;
    u32 startImmediately;
    u32 textured;
    u32 triangle;
    u32 loopTextureFrames;
    u32 useVertexRgb;
    u32 useVertexAlpha;
    u32 blendMode;
    u32 alphaPercent;
    u32 fadeInFrames;
    u32 lifetimeFrames;
    u32 fadeOutFrames;
    u32 interpolationDelay;
    u32 interpolationFrames;
    u32 startScrollU;
    u32 startScrollV;
    u32 endScrollU;
    u32 endScrollV;
    f32 startVertex0X;
    f32 startVertex0Y;
    f32 startVertex0Z;
    u32 startVertex0Alpha;
    u32 startVertex0Red;
    u32 startVertex0Green;
    u32 startVertex0Blue;
    f32 startVertex2X;
    f32 startVertex2Y;
    f32 startVertex2Z;
    u32 startVertex2Alpha;
    u32 startVertex2Red;
    u32 startVertex2Green;
    u32 startVertex2Blue;
    f32 startVertex3X;
    f32 startVertex3Y;
    f32 startVertex3Z;
    u32 startVertex3Alpha;
    u32 startVertex3Red;
    u32 startVertex3Green;
    u32 startVertex3Blue;
    f32 startVertex1X;
    f32 startVertex1Y;
    f32 startVertex1Z;
    u32 startVertex1Alpha;
    u32 startVertex1Red;
    u32 startVertex1Green;
    u32 startVertex1Blue;
    f32 endVertex0X;
    f32 endVertex0Y;
    f32 endVertex0Z;
    u32 endVertex0Alpha;
    u32 endVertex0Red;
    u32 endVertex0Green;
    u32 endVertex0Blue;
    f32 endVertex2X;
    f32 endVertex2Y;
    f32 endVertex2Z;
    u32 endVertex2Alpha;
    u32 endVertex2Red;
    u32 endVertex2Green;
    u32 endVertex2Blue;
    f32 endVertex3X;
    f32 endVertex3Y;
    f32 endVertex3Z;
    u32 endVertex3Alpha;
    u32 endVertex3Red;
    u32 endVertex3Green;
    u32 endVertex3Blue;
    f32 endVertex1X;
    f32 endVertex1Y;
    f32 endVertex1Z;
    u32 endVertex1Alpha;
    u32 endVertex1Red;
    u32 endVertex1Green;
    u32 endVertex1Blue;
    u32 unk16C;
    u32 unk170;
    u32 unk174;
    u32 unk178;
    u32 unk17C;
    u32 unk180;
    u32 unk184;
    u32 unk188;
    u32 textureFrameEntries;
    u32 unk190;
    u32 unk194;
    u32 unk198;
    u32 unk19C;
    u32 unk1A0;
    u32 unk1A4;
    u32 unk1A8;
    u32 unk1AC;
    u32 unk1B0;
    u32 unk1B4;
    u32 unk1B8;
    u32 unk1BC;
    u32 unk1C0;
    u32 unk1C4;
    u32 unk1C8;
    u32 unk1CC;
    u32 unk1D0;
    u32 unk1D4;
    u32 unk1D8;
    u32 unk1DC;
    u32 unk1E0;
    u32 unk1E4;
    u32 unk1E8;
    u32 unk1EC;
    u32 unk1F0;
    u32 unk1F4;
    u32 unk1F8;
    u32 unk1FC;
} effSpriteParameters;

typedef struct effShieldNodeCommand { s32 nodeNumber, frame; u32 blendPercent; s32 blendInFrames, fadeOutFrames; } effShieldNodeCommand;
typedef struct effShieldSpreadWork { UnkTask *targetTask; s32 startNodeIndex, remainingRings; s32 visitedNodes[37]; s32 visitedCount; u32 unkA4; s32 blendInFrames, fadeOutFrames; } effShieldSpreadWork;
void effShieldBlendSpreadTaskUpdate(UnkTask *);
extern struct { u8 unknown[0x13C]; u32 unk13C; } lbl_80310B3C;

/* NON_MATCHING: effShieldBlendColor - Packed color temporaries differ in floating register allocation and stack slots. */
u32 effShieldBlendColor(effShieldEffect *effect, u32 input, s32 keepAlpha, f32 blend)
{
    BColor source, result;
    f32 inverse = lbl_80348E70 - blend;
    f32 a, r, g, b;
    source.word = input;
    if (effect->flags & 0x200) {
        a = (f32)effect->blendColor.channel.a * blend;
        r = (f32)effect->blendColor.channel.r * blend;
        g = (f32)effect->blendColor.channel.g * blend;
        b = (f32)effect->blendColor.channel.b * blend;
    } else a = r = g = b = lbl_80348E9C * blend;
    result.channel.b = (u8)(s32)(__fmadds((f32)source.channel.b, inverse, b));
    result.channel.g = (u8)(s32)(__fmadds((f32)source.channel.g, inverse, g));
    result.channel.r = (u8)(s32)(__fmadds((f32)source.channel.r, inverse, r));
    result.channel.a = keepAlpha ? source.channel.a : (u8)(s32)(__fmadds((f32)source.channel.a, inverse, a));
    return result.word;
}
/* NON_MATCHING: effScreenDrawWave - Typed vertex pairs and phase calculations differ in register allocation. */
void effScreenDrawWave(void) {
    /* [V] Cases 2/3 initialize the amplitude/frequency/end coordinate in
     * the first switch before the second switch consumes them. The draw
     * callees do not access this private wave state. No incoming FPR is used. */
    f32 secondOffsetV;
    f32 secondOffsetU;
    f32 zeroV;
    f32 zeroU;
    f32 secondZeroV;
    f32 secondAmplitudeU;
    f32 secondAmplitudeV;
    f32 secondZeroU;
    f32 halfV;
    f32 oneU;
    f32 waveOffsetV;
    f32 waveOffsetU;
    f32 oneV;
    f32 halfU;
    f32 nextPhase;
    f32 depthOffset;
    f32 uvEnd;
    f32 uvAmplitude;
    f32 phaseStep;
    f64 angleConversionV;
    f64 angleConversionU;
    f64 secondAngleConversionU;
    f64 secondAngleConversionV;
    s32 vertexIndexV;
    s32 vertexIndexU;
    s32 secondPassIndexV;
    s32 secondPassIndexU;
    BVertex * secondPassVertices;
    BVertex * secondPassVerticesU;
    BVertex * vertices;

    depthOffset = lbl_80348E88;
    vertices = effScreenWaveState.vertices;
    switch ((s16) effScreenWaveState.mode) {
    case 2:
        depthOffset = lbl_80348EBC;
        /* fallthrough */
    case 0:
        vertexIndexV = 0;
        uvEnd = lbl_80348E98;
        angleConversionV = lbl_80348EC8;
        zeroV = lbl_80348E88;
        uvAmplitude = lbl_80348EB4 * effScreenWaveState.amplitude;
        phaseStep = lbl_80348E74 * (lbl_80348EC4 * effScreenWaveState.frequency) * (lbl_80348EC0 / (f32) effScreenWaveState.vertexCount);
loop_13:
        if (vertexIndexV < (s16) effScreenWaveState.vertexCount) {
            waveOffsetV = uvAmplitude * njSin((s32)(angleConversionV * (f64) ((phaseStep * (f32) vertexIndexV) + effScreenWaveState.phase)));
            if (waveOffsetV > zeroV) {
                vertices->v = waveOffsetV;
                vertices->z = (f32) (vertices->z + depthOffset);
                vertices[1].v = (f32) lbl_80348E98;
                vertices[1].z = (f32) (vertices[1].z + depthOffset);
                vertices += 2;
            } else {
                vertices->v = zeroV;
                vertices->z = (f32) (vertices->z + depthOffset);
                vertices[1].v = (f32) (lbl_80348E98 + waveOffsetV);
                vertices[1].z = (f32) (vertices[1].z + depthOffset);
                vertices += 2;
            }
            vertexIndexV += 2;
            goto loop_13;
        }
        break;
    case 3:
        depthOffset = lbl_80348EBC;
        /* fallthrough */
    case 1:
        vertexIndexU = 0;
        uvEnd = lbl_80348E94;
        angleConversionU = lbl_80348EC8;
        zeroU = lbl_80348E88;
        uvAmplitude = lbl_80348EB8 * effScreenWaveState.amplitude;
        phaseStep = lbl_80348E74 * (lbl_80348ED4 * effScreenWaveState.frequency) * (lbl_80348ED0 / (f32) effScreenWaveState.vertexCount);
loop_21:
        if (vertexIndexU < (s16) effScreenWaveState.vertexCount) {
            waveOffsetU = uvAmplitude * njSin((s32)(angleConversionU * (f64) ((phaseStep * (f32) vertexIndexU) + effScreenWaveState.phase)));
            if (waveOffsetU > zeroU) {
                vertices->u = waveOffsetU;
                vertices->z = (f32) (vertices->z + depthOffset);
                vertices[1].u = (f32) lbl_80348E94;
                vertices[1].z = (f32) (vertices[1].z + depthOffset);
                vertices += 2;
            } else {
                vertices->u = zeroU;
                vertices->z = (f32) (vertices->z + depthOffset);
                vertices[1].u = (f32) (lbl_80348E94 + waveOffsetU);
                vertices[1].z = (f32) (vertices[1].z + depthOffset);
                vertices += 2;
            }
            vertexIndexU += 2;
            goto loop_21;
        }
        break;
    }
    drawStatePush(&effScreenCaptureState.draw);
    fn_80297DC8(0x1869EU);
    fn_80291064(effScreenWaveState.vertices, (s32) effScreenWaveState.vertexCount, 0);
    drawStatePop(0);
    switch ((s16) effScreenWaveState.mode) {
    case 2:
        oneV = lbl_80348E70;
        secondAngleConversionV = lbl_80348EC8;
        secondPassVertices = effScreenWaveState.vertices;
        secondPassIndexV = 0;
        halfV = lbl_80348ED8;
        secondZeroV = lbl_80348E88;
loop_31:
        if (secondPassIndexV < (s16) effScreenWaveState.vertexCount) {
            secondAmplitudeV = oneV + njCos((s32)(effScreenWaveState.secondPhase));
            secondOffsetV = -(halfV * (uvAmplitude * njCos((s32)(secondAngleConversionV * (f64) ((phaseStep * (f32) secondPassIndexV) + effScreenWaveState.secondPhase))) * secondAmplitudeV));
            if (secondOffsetV > secondZeroV) {
                secondPassVertices->v = secondOffsetV;
                secondPassVertices->z = (f32) (secondPassVertices->z - depthOffset);
                secondPassVertices[1].v = uvEnd;
                secondPassVertices[1].z = (f32) (secondPassVertices[1].z - depthOffset);
                secondPassVertices += 2;
            } else {
                secondPassVertices->v = secondZeroV;
                secondPassVertices->z = (f32) (secondPassVertices->z - depthOffset);
                secondPassVertices[1].v = (f32) (uvEnd + secondOffsetV);
                secondPassVertices[1].z = (f32) (secondPassVertices[1].z - depthOffset);
                secondPassVertices += 2;
            }
            secondPassIndexV += 2;
            goto loop_31;
        }
        effScreenCaptureState.draw.unk20 = 0xA;
        drawStatePush(&effScreenCaptureState.draw);
        fn_80297DC8(0x1869EU);
        fn_80291064(effScreenWaveState.vertices, (s32) effScreenWaveState.vertexCount, 1);
        effScreenCaptureState.draw.unk20 = 6;
        drawStatePop(0);
        break;
    case 3:
        oneU = lbl_80348E70;
        secondAngleConversionU = lbl_80348EC8;
        secondPassVerticesU = effScreenWaveState.vertices;
        secondPassIndexU = 0;
        halfU = lbl_80348ED8;
        secondZeroU = lbl_80348E88;
loop_38:
        if (secondPassIndexU < (s16) effScreenWaveState.vertexCount) {
            secondAmplitudeU = oneU + njCos((s32)(effScreenWaveState.secondPhase));
            secondOffsetU = -(halfU * (uvAmplitude * njCos((s32)(secondAngleConversionU * (f64) ((phaseStep * (f32) secondPassIndexU) + effScreenWaveState.secondPhase))) * secondAmplitudeU));
            if (secondOffsetU > secondZeroU) {
                secondPassVerticesU->u = secondOffsetU;
                secondPassVerticesU->z = (f32) (secondPassVerticesU->z - depthOffset);
                secondPassVerticesU[1].u = uvEnd;
                secondPassVerticesU[1].z = (f32) (secondPassVerticesU[1].z - depthOffset);
                secondPassVerticesU += 2;
            } else {
                secondPassVerticesU->u = secondZeroU;
                secondPassVerticesU->z = (f32) (secondPassVerticesU->z - depthOffset);
                secondPassVerticesU[1].u = (f32) (uvEnd + secondOffsetU);
                secondPassVerticesU[1].z = (f32) (secondPassVerticesU[1].z - depthOffset);
                secondPassVerticesU += 2;
            }
            secondPassIndexU += 2;
            goto loop_38;
        }
        effScreenCaptureState.draw.unk20 = 0xA;
        drawStatePush(&effScreenCaptureState.draw);
        fn_80297DC8(0x1869EU);
        fn_80291064(effScreenWaveState.vertices, (s32) effScreenWaveState.vertexCount, 1);
        effScreenCaptureState.draw.unk20 = 6;
        drawStatePop(0);
        break;
    }
    nextPhase = effScreenWaveState.phase + effScreenWaveState.speed;
    effScreenWaveState.phase = nextPhase;
    effScreenWaveState.secondPhase = (f32) ((lbl_80348EDC * effScreenWaveState.speed) + effScreenWaveState.secondPhase);
    if (nextPhase > lbl_80348EE0) {
        effScreenWaveState.phase = (f32) (nextPhase - lbl_80348EE4);
    } else if (nextPhase < lbl_80348EE8) {
        effScreenWaveState.phase = (f32) (nextPhase + lbl_80348EE4);
    }
    if (effScreenWaveState.secondPhase > lbl_80348EE0) {
        effScreenWaveState.secondPhase = (f32) (effScreenWaveState.secondPhase - lbl_80348EE4);
        return;
    }
    if (effScreenWaveState.secondPhase < lbl_80348EE8) {
        effScreenWaveState.secondPhase = (f32) (effScreenWaveState.secondPhase + lbl_80348EE4);
    }
}

/* NON_MATCHING: effSpriteQuadUpdateDraw - Typed sprite packets differ in stack layout, color arithmetic scheduling and register allocation. */
void effSpriteQuadUpdateDraw(UnkTask *task, BWork *work) {
    /* [V] The blend counter is reset at 800B11CC and incremented only by
     * 800B2300-800B2314 while unsigned(counter) < parameters->unk78.
     * For a zero blend duration it stays zero, making every ratio consumer
     * dead. The task initializer enters through the reset path; the installed
     * draw/cleanup callbacks do not alter that counter or parameter table. */
    BVertex vertices[4];
    BPlainVertex plain[4];
    s32 conversionLow;
    s32 conversionHigh;
    u8 blendFlags;
    f32 opacity;
    f32 vEnd;
    f32 uEnd;
    f32 vStart;
    f32 interpolation;
    f32 alphaScale;
    f32 uStart;
    s16 nextScrollU;
    s16 nextScrollV;
    s16 delayFrame;
    s16 blendFrame;
    s16 scrollU;
    s16 scrollV;
    s16 elapsedFrames;
    s16 lifetimeFrame;
    s16 scrollStepV;
    s16 scrollStepU;
    s32 currentTextureFrame;
    s32 blue2;
    s32 red3;
    s32 green3;
    s32 blue3;
    s32 red0;
    s32 green0;
    s32 blue0;
    s32 red1;
    s32 green1;
    s32 blue1;
    s32 red2;
    s32 green2;
    s32 textureId;
    s32 textureFrameCount;
    s32 textureFrame;
    s32 nextTextureFrame;
    s32 frameEntryCount;
    s32 texturedHidden;
    s32 plainHidden;
    u32 *textureFrames;
    u32 lifetimeLimit;
    u32 alpha0;
    u32 alpha1;
    u32 alpha2;
    u32 alpha3;
    u32 blendMode;
    u32 interpolationFrames;
    u32 fadeInFrames;
    u32 lifetimeFrames;
    u32 fadeOutFrames;
    u32 clampedAlpha0;
    u32 clampedAlpha1;
    u32 clampedAlpha2;
    u32 clampedAlpha3;
    BDrawState * initialDraw;
    BDrawState * draw;
    effSpriteParameters * parameters;
    BParent * texturedParent;
    BParent * plainParent;

    draw = work->effectWork;
    parameters = (effSpriteParameters *)work->resource->parameters;
    textureFrames = &parameters->textureFrameEntries;
    frameEntryCount = effCountTextureFrameEntries(work, 0x62U);
    textureFrameCount = frameEntryCount;
    interpolationFrames = parameters->interpolationFrames;
    if (interpolationFrames != 0) {
        interpolation = (f32) work->unk202 / (f32) interpolationFrames;
    }
    effUpdateAttachmentFromParameters(work, work->parent);
    scptTskUpdateActor(work);
    if ((s8) work->needsReset != 0) {
        initialDraw = work->effectWork;
        work->unk1FC = 0;
        work->unk200 = 0;
        work->unk202 = 0;
        work->unk208 = 0;
        work->unk20A = 0;
        setBlendModeFactors(initialDraw, work->resource->parameters->unk60, &blendFlags);
        initialDraw->unk24 = (s32) work->unk2C;
        if ((s32) parameters->transformUpdateMode == 1) {
            updateWorkWorldTransform(work);
        }
        work->needsReset = 0U;
    }
    if ((s32) parameters->transformUpdateMode <= 0) {
        updateWorkWorldTransform(work);
    }
    elapsedFrames = work->unk1FC;
    fadeInFrames = parameters->fadeInFrames;
    if ((u32) elapsedFrames < fadeInFrames) {
        work->alphaOffset = (f32) (((lbl_80348E70 / (f32) fadeInFrames) * (f32) elapsedFrames) + lbl_80348EF4);
    } else if ((u32) elapsedFrames == fadeInFrames) {
        work->alphaOffset = (f32) lbl_80348E88;
    } else {
        fadeOutFrames = parameters->fadeOutFrames;
        lifetimeFrames = parameters->lifetimeFrames;
        if (((u32) elapsedFrames > (u32) (lifetimeFrames - fadeOutFrames)) && (lifetimeFrames != 0U)) {
            work->alphaOffset = (f32) (((lbl_80348E70 / (f32) fadeOutFrames) * (f32) (lifetimeFrames - elapsedFrames)) + lbl_80348EF4);
        } else if ((u32) elapsedFrames == lifetimeFrames) {
            work->alphaOffset = (f32) lbl_80348EF4;
        }
    }
    if ((void *) work->textures != 0) {
        if (((u16) work->unk234 == 0) && (textureFrame = work->unk218, ((textureFrame < textureFrameCount) != 0))) {
            work->unk218 = (s32) ((s32)((u32)textureFrame + 1));
            if (((s32) work->unk218 == textureFrameCount) && ((s32) parameters->loopTextureFrames == 1)) {
                work->unk218 = 0;
            }
            nextTextureFrame = work->unk218;
            if (nextTextureFrame < textureFrameCount) {
                work->unk234 = (u16) ((u32)effGetTextureFrameDuration(textureFrames, nextTextureFrame, textureFrameCount) - 1U);
            }
        } else if ((s32) work->unk218 != textureFrameCount) {
            work->unk234 = (u16) (work->unk234 - 1);
        }
        currentTextureFrame = work->unk218;
        if ((currentTextureFrame == textureFrameCount) && (currentTextureFrame > 0)) {
            work->unk218 = (s32) (textureFrameCount - 1);
        }
    }
    njMemCopy(&vertices[0].x, &parameters->startVertex0X, 3);
    njMemCopy(&vertices[1].x, &parameters->startVertex1X, 3);
    njMemCopy(&vertices[2].x, &parameters->startVertex2X, 3);
    njMemCopy(&vertices[3].x, &parameters->startVertex3X, 3);
    if ((s32) parameters->useVertexAlpha != 0) {
        alpha0 = parameters->startVertex0Alpha;
        clampedAlpha0 = 0xFF;
        if (alpha0 <= 0xFFU) {
            clampedAlpha0 = alpha0;
        }
        vertices[0].color.channel.a = (u8) clampedAlpha0;
        clampedAlpha1 = 0xFF;
        alpha1 = parameters->startVertex1Alpha;
        if (alpha1 <= 0xFFU) {
            clampedAlpha1 = alpha1;
        }
        vertices[1].color.channel.a = (u8) clampedAlpha1;
        clampedAlpha2 = 0xFF;
        alpha2 = parameters->startVertex2Alpha;
        if (alpha2 <= 0xFFU) {
            clampedAlpha2 = alpha2;
        }
        vertices[2].color.channel.a = (u8) clampedAlpha2;
        clampedAlpha3 = 0xFF;
        alpha3 = parameters->startVertex3Alpha;
        if (alpha3 <= 0xFFU) {
            clampedAlpha3 = alpha3;
        }
        vertices[3].color.channel.a = (u8) clampedAlpha3;
        if (((s16) work->unk200 >= (s16) parameters->interpolationDelay) && ((s16) work->unk202 != 0)) {
            vertices[0].color.channel.a = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex0Alpha - (u8) parameters->startVertex0Alpha)) + (f32) vertices[0].color.channel.a);
            vertices[1].color.channel.a = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex1Alpha - (u8) parameters->startVertex1Alpha)) + (f32) vertices[1].color.channel.a);
            vertices[2].color.channel.a = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex2Alpha - (u8) parameters->startVertex2Alpha)) + (f32) vertices[2].color.channel.a);
            vertices[3].color.channel.a = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex3Alpha - (u8) parameters->startVertex3Alpha)) + (f32) (u8) clampedAlpha3);
        }
    } else {
        vertices[3].color.channel.a = 0xFF;
        vertices[2].color.channel.a = 0xFF;
        vertices[1].color.channel.a = 0xFF;
        vertices[0].color.channel.a = 0xFF;
    }
    if (((s16) work->unk200 >= (s16) parameters->interpolationDelay) && ((s16) work->unk202 != 0)) {
        vertices[0].x += interpolation * (parameters->endVertex0X - parameters->startVertex0X);
        vertices[0].y += interpolation * (parameters->endVertex0Y - parameters->startVertex0Y);
        vertices[0].z += interpolation * (parameters->endVertex0Z - parameters->startVertex0Z);
        vertices[1].x += interpolation * (parameters->endVertex1X - parameters->startVertex1X);
        vertices[1].y += interpolation * (parameters->endVertex1Y - parameters->startVertex1Y);
        vertices[1].z += interpolation * (parameters->endVertex1Z - parameters->startVertex1Z);
        vertices[2].x += interpolation * (parameters->endVertex2X - parameters->startVertex2X);
        vertices[2].y += interpolation * (parameters->endVertex2Y - parameters->startVertex2Y);
        vertices[2].z += interpolation * (parameters->endVertex2Z - parameters->startVertex2Z);
        vertices[3].x += interpolation * (parameters->endVertex3X - parameters->startVertex3X);
        vertices[3].y += interpolation * (parameters->endVertex3Y - parameters->startVertex3Y);
        vertices[3].z += interpolation * (parameters->endVertex3Z - parameters->startVertex3Z);
    }
    if ((s32) parameters->useVertexRgb != 0) {
        red0 = parameters->startVertex0Red;
        vertices[0].color.channel.r = (s8) red0;
        green0 = parameters->startVertex0Green;
        vertices[0].color.channel.g = (s8) green0;
        blue0 = parameters->startVertex0Blue;
        vertices[0].color.channel.b = (s8) blue0;
        red1 = parameters->startVertex1Red;
        vertices[1].color.channel.r = (s8) red1;
        green1 = parameters->startVertex1Green;
        vertices[1].color.channel.g = (s8) green1;
        blue1 = parameters->startVertex1Blue;
        vertices[1].color.channel.b = (s8) blue1;
        red2 = parameters->startVertex2Red;
        vertices[2].color.channel.r = (s8) red2;
        green2 = parameters->startVertex2Green;
        vertices[2].color.channel.g = (s8) green2;
        blue2 = parameters->startVertex2Blue;
        vertices[2].color.channel.b = (s8) blue2;
        red3 = parameters->startVertex3Red;
        vertices[3].color.channel.r = (s8) red3;
        green3 = parameters->startVertex3Green;
        vertices[3].color.channel.g = (s8) green3;
        blue3 = parameters->startVertex3Blue;
        vertices[3].color.channel.b = (s8) blue3;
        if (((s16) work->unk200 >= (s16) parameters->interpolationDelay) && ((s16) work->unk202 != 0)) {
            vertices[0].color.channel.r = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex0Red - (u8) red0)) + (f32) (u8) red0);
            vertices[0].color.channel.g = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex0Green - (u8) green0)) + (f32) (u8) green0);
            vertices[0].color.channel.b = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex0Blue - (u8) blue0)) + (f32) (u8) blue0);
            vertices[1].color.channel.r = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex1Red - (u8) red1)) + (f32) (u8) red1);
            vertices[1].color.channel.g = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex1Green - (u8) green1)) + (f32) (u8) green1);
            vertices[1].color.channel.b = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex1Blue - (u8) blue1)) + (f32) (u8) blue1);
            vertices[2].color.channel.r = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex2Red - (u8) red2)) + (f32) (u8) red2);
            vertices[2].color.channel.g = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex2Green - (u8) green2)) + (f32) (u8) green2);
            vertices[2].color.channel.b = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex2Blue - (u8) blue2)) + (f32) (u8) blue2);
            vertices[3].color.channel.r = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex3Red - (u8) red3)) + (f32) (u8) red3);
            vertices[3].color.channel.g = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex3Green - (u8) green3)) + (f32) (u8) green3);
            vertices[3].color.channel.b = (u8)(s32)((interpolation * (f32) ((u8) parameters->endVertex3Blue - (u8) blue3)) + (f32) (u8) blue3);
        }
    } else {
        vertices[0].color.word |= 0xFFFFFF;
        vertices[1].color.word |= 0xFFFFFF;
        vertices[2].color.word |= 0xFFFFFF;
        vertices[3].color.word |= 0xFFFFFF;
    }
    opacity = lbl_80348E70 + work->alphaOffset;
    vertices[0].color.channel.a = (u8)(s32)((f32) (u8) vertices[0].color.channel.a * opacity);
    vertices[1].color.channel.a = (u8)(s32)((f32) (u8) vertices[1].color.channel.a * opacity);
    vertices[2].color.channel.a = (u8)(s32)((f32) (u8) vertices[2].color.channel.a * opacity);
    vertices[3].color.channel.a = (u8)(s32)((f32) (u8) vertices[3].color.channel.a * opacity);
    blendMode = parameters->blendMode;
    if (blendMode == 3U) {
        vertices[0].color.channel.r = (u8)(s32)((f32) (u8) vertices[0].color.channel.r * opacity);
        vertices[0].color.channel.g = (u8)(s32)((f32) (u8) vertices[0].color.channel.g * opacity);
        vertices[0].color.channel.b = (u8)(s32)((f32) (u8) vertices[0].color.channel.b * opacity);
        vertices[1].color.channel.r = (u8)(s32)((f32) (u8) vertices[1].color.channel.r * opacity);
        vertices[1].color.channel.g = (u8)(s32)((f32) (u8) vertices[1].color.channel.g * opacity);
        vertices[1].color.channel.b = (u8)(s32)((f32) (u8) vertices[1].color.channel.b * opacity);
        vertices[2].color.channel.r = (u8)(s32)((f32) (u8) vertices[2].color.channel.r * opacity);
        conversionLow = (s32) (u8) vertices[3].color.channel.b;
        conversionHigh = 0x43300000;
        vertices[2].color.channel.g = (u8)(s32)((f32) (u8) vertices[2].color.channel.g * opacity);
        vertices[2].color.channel.b = (u8)(s32)((f32) (u8) vertices[2].color.channel.b * opacity);
        vertices[3].color.channel.r = (u8)(s32)((f32) (u8) vertices[3].color.channel.r * opacity);
        vertices[3].color.channel.g = (u8)(s32)((f32) (u8) vertices[3].color.channel.g * opacity);
        vertices[3].color.channel.b = (u8)(s32)((f32) (u8) vertices[3].color.channel.b * opacity);
    } else if (blendMode == 1U) {
        alphaScale = lbl_80348EF8 * (f32) parameters->alphaPercent;
        if (alphaScale > lbl_80348E70) {
            alphaScale = lbl_80348E70;
        } else if (alphaScale == lbl_80348E88) {
            alphaScale = lbl_80348ED8;
        }
        vertices[0].color.channel.a = (u8)(s32)((f32) (u8) vertices[0].color.channel.a * alphaScale);
        vertices[1].color.channel.a = (u8)(s32)((f32) (u8) vertices[1].color.channel.a * alphaScale);
        vertices[2].color.channel.a = (u8)(s32)((f32) (u8) vertices[2].color.channel.a * alphaScale);
        vertices[3].color.channel.a = (u8)(s32)((f32) (u8) vertices[3].color.channel.a * alphaScale);
    }
    if (((s32) parameters->textured != 0) && ((void *) work->textures != 0)) {
        textureId = effGetTextureFrameId(textureFrames, work->unk218, textureFrameCount);
        fn_80299040(work->textures);
        fn_80298FE4(textureId);
        scrollU = work->unk208;
        if (scrollU < 0) {
            uStart = (f32) scrollU * lbl_80348EFC;
        } else {
            uStart = (f32) scrollU / lbl_80348E9C;
        }
        scrollV = work->unk20A;
        uEnd = lbl_80348E70 + uStart;
        if (scrollV < 0) {
            vStart = (f32) -scrollV * lbl_80348EFC;
        } else {
            vStart = (f32) -scrollV / lbl_80348E9C;
        }
        vertices[1].u = uStart;
        vEnd = lbl_80348E70 + vStart;
        vertices[0].u = uStart;
        vertices[3].u = uEnd;
        vertices[2].u = uEnd;
        vertices[2].v = vStart;
        vertices[0].v = vStart;
        vertices[3].v = vEnd;
        vertices[1].v = vEnd;
        texturedParent = work->parent;
        if (texturedParent != 0) {
            texturedHidden = texturedParent->hidden;
        } else {
            texturedHidden = 1;
        }
        if (texturedHidden == 0) {
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            njTranslateEx(&work->positionX);
            njRotateEx(&work->rotationX, 0);
            drawStatePush(draw);
            fn_80296E4C(0U);
            if ((s32) parameters->triangle != 0) {
                fn_8028A8C0(&vertices[0].x, 3, 1);
            } else {
                fn_8028A8C0(&vertices[0].x, 4, 1);
            }
            drawStatePop(0);
            njPopMatrixEx();
        }
    } else {
        njMemCopy(&plain[0].x, &vertices[0].x, 3);
        njMemCopy(&plain[1].x, &vertices[1].x, 3);
        njMemCopy(&plain[2].x, &vertices[2].x, 3);
        njMemCopy(&plain[3].x, &vertices[3].x, 3);
        plain[0].color.word = vertices[0].color.word;
        plain[1].color.word = vertices[1].color.word;
        plain[2].color.word = vertices[2].color.word;
        plain[3].color.word = vertices[3].color.word;
        plainParent = work->parent;
        if (plainParent != 0) {
            plainHidden = plainParent->hidden;
        } else {
            plainHidden = 1;
        }
        if (plainHidden == 0) {
            njPushMatrixEx();
            fn_80286EE8();
            fn_8028B498();
            njTranslateEx(&work->positionX);
            njRotateEx(&work->rotationX, 0);
            drawStatePush(draw);
            fn_80296E4C(0U);
            if ((s32) parameters->triangle != 0) {
                fn_8028A418(&plain[0].x, 3, 1);
            } else {
                fn_8028A418(&plain[0].x, 4, 1);
            }
            drawStatePop(0);
            njPopMatrixEx();
        }
    }
    scrollStepU = (s16) parameters->startScrollU;
    scrollStepV = (s16) parameters->startScrollV;
    if (((s16) work->unk200 >= (s16) parameters->interpolationDelay) && ((s16) work->unk202 != 0)) {
        scrollStepU = (s16)((u32)(s32)scrollStepU + (u32)(s32)(interpolation * (f32) ((s16) parameters->endScrollU - scrollStepU)));
        scrollStepV = (s16)((u32)(s32)scrollStepV + (u32)(s32)(interpolation * (f32) ((s16) parameters->endScrollV - scrollStepV)));
    }
    work->unk208 = (s16) (work->unk208 + scrollStepU);
    work->unk20A = (s16) (work->unk20A + scrollStepV);
    nextScrollU = work->unk208;
    if (nextScrollU < -0x100) {
        work->unk208 = 0xFF;
    } else if (nextScrollU > 0xFF) {
        work->unk208 = -0x100;
    }
    nextScrollV = work->unk20A;
    if (nextScrollV < -0x100) {
        work->unk20A = 0xFF;
    } else if (nextScrollV > 0xFF) {
        work->unk20A = -0x100;
    }
    lifetimeFrame = work->unk1FC;
    lifetimeLimit = parameters->lifetimeFrames;
    if (((u32) lifetimeFrame >= lifetimeLimit) && (lifetimeLimit != 0U)) {
        work->unk1FC = 0;
        ((BWork *)task->unk24)->completed = 1;
        task->unk19[0] = 1;
        return;
    }
    if ((((u32) lifetimeFrame < (u32) parameters->fadeInFrames) && (lifetimeLimit == 0U)) || (lifetimeLimit != 0U)) {
        work->unk1FC = (s16) (work->unk1FC + 1);
    }
    delayFrame = work->unk200;
    if ((u32) delayFrame < (u32) parameters->interpolationDelay) {
        work->unk200 = (s16) (delayFrame + 1);
        return;
    }
    blendFrame = work->unk202;
    if ((u32) blendFrame < (u32) parameters->interpolationFrames) {
        work->unk202 = (s16) (blendFrame + 1);
    }
}

void effSpriteInit(UnkTask *task, BWork *work) {
    void * textures;
    BDrawState * draw;
    BParent * parent;

    task->unk1B = 0xFA;
    work->unk26C = 1;
    scptTskInit(task);
    parent = work->parent;
    if (parent != 0) {
        parent->hidden = 0;
        parent->drawCallback = &effScriptDrawNoOp;
        parent->cleanupCallback = &effFinishEffectCycle;
    }
    work->textures = eff_getTexture(work);
    textures = work->textures;
    if (textures != 0) {
        texLoadTexList(textures);
    }
    effInitAttachmentFromParameters(work);
    draw = memCallocField(1, 0x28U);
    work->effectWork = draw;
    drawStateInitDefault(draw);
    work->flags = (s32) (work->flags | 0x1800);
    if ((u32) work->resource->parameters->unk48 != 0U) {
        ((BWork *)task->unk24)->needsReset = 1;
        task->unk19[0] = 2;
        return;
    }
    ((BWork *)task->unk24)->completed = 1;
    task->unk19[0] = 1;
}

/* NON_MATCHING: eff_Sprite3D - pass 1: typed task-state dispatch changes branches; 0 -> 1 -> 2 fallthrough, forced FF cleanup, nullable draw-state/texture and count gate. */
void eff_Sprite3D(UnkTask *task) {
    s32 drawMissing;
    u8 state;
    void * textures;
    BWork * work;
    BDrawState * draw;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    state = task->unk19[0];
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        effSpriteInit(task, work);
        /* fallthrough */
    case 0x1:
        if ((s8) work->completed != 0) {
            work->completed = 0U;
        }
        if ((scptTskUpdateActor(work) != 0) && (scptTskConsumeActorTaskRequest(work) == 1)) {
            ((BWork *)task->unk24)->needsReset = 1;
            task->unk19[0] = 2;
        case 0x2:
            effSpriteQuadUpdateDraw(task, work);
            return;
        }
        return;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        draw = work->effectWork;
        drawMissing = draw == 0;
        if ((drawMissing == 0) && (drawMissing == 0)) {
            memFreeField(draw);
            work->effectWork = 0;
        }
        textures = work->textures;
        if ((textures != 0) && (((BTextureList *)textures)->desc->imageRef != 0)) {
            texListRelease(textures, 0);
        }
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 0x33U) {
            task->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: eff_SS_Cntrl2 - pass 1: packed-color and typed spread-work accesses change registers; Scene gate, looked-up target task, four-byte ARGB word at +78, task+40 work with all 0xB0 fields, default AC=13 and cleanup. */
void eff_SS_Cntrl2(UnkTask *task) {
    BColor color;
    UnkTask *targetTask;
    UnkTask *spreadTask;
    s32 effectMissing;
    s32 startNodeIndex;
    s32 inBattleScene;
    BParams * parameters;
    u32 targetId;
    u8 state;
    BWork * work;
    BParent * parent;
    effShieldSpreadWork * spreadWork;
    effShieldEffect * effect;

    work = task->unk24;
    parameters = work->resource->parameters;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    state = task->unk19[0];
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        if ((u32) work->resource->parameters->unk0 < 8U) {
            task->unk19[0] = 4;
            return;
        }
        task->unk1B = 0xFA;
        work->unk26C = 1;
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, &effScriptDrawNoOp);
        scptTskSetActorCallback(work, 0xD, &effFinishEffectCycle);
        parent = work->parent;
        if (parent != 0) {
            parent->hidden = 0;
        }
        task->unk19[0] = 1;
    case 0x1:
        inBattleScene = 0;
        if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
            inBattleScene = 1;
        }
        if (((u32) (-inBattleScene | inBattleScene) >> 0x1FU) == 0) {
            scptTskUpdateActor(work);
            return;
        }
        return;
    case 0x2:
        scptTskUpdateActor(work);
        targetId = parameters->unk4;
        targetTask = mldFindTaskById(targetId);
        effect = taskGetWorkById((u16) targetId)->unk268;
        effectMissing = effect == 0;
        color.channel.a = 0xFF;
        startNodeIndex = parameters->unk8;
        color.channel.r = (s8) parameters->unkC;
        color.channel.g = (s8) parameters->unk10;
        color.channel.b = (s8) parameters->unk14;
        if (effectMissing == 0) {
            effect->blendColor.word = color.word;
            effect->flags = (s32) (effect->flags | 0x200);
        }
        spreadTask = taskCreateAfterParentWithWork(task, effShieldBlendSpreadTaskUpdate, 0xB0U);
        if (spreadTask != 0) {
            spreadTask->unk24 = (u8 *)spreadTask + 0x40;
            ((effShieldSpreadWork *)spreadTask->unk24)->targetTask = targetTask;
            ((effShieldSpreadWork *)spreadTask->unk24)->startNodeIndex = startNodeIndex;
            ((effShieldSpreadWork *)spreadTask->unk24)->remainingRings = 3;
            ((effShieldSpreadWork *)spreadTask->unk24)->blendInFrames = (s32) parameters->unk18;
            ((effShieldSpreadWork *)spreadTask->unk24)->fadeOutFrames = (s32) parameters->unk1C;
            spreadWork = spreadTask->unk24;
            if ((s32) spreadWork->fadeOutFrames == 0) {
                spreadWork->fadeOutFrames = 0xD;
            }
        }
        ((BWork *)task->unk24)->completed = 1;
        task->unk19[0] = 1;
        return;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 8U) {
            task->unk19[0] = 0;
        }
        break;
    }
}

/* NON_MATCHING: effShieldUpdateNodeCommands - pass 1: typed five-word command traversal changes address scheduling; Original +4 threshold increments with +20-byte command stride intentionally retained; 48 entries, ordered <= clamp and wrapped index minus one. */
void effShieldUpdateNodeCommands(UnkTask *task, BWork *work) {
    f32 percentScale;
    f32 zero;
    f32 blendStrength;
    s32 commandFrame;
    s32 nodeNumber;
    s32 blendInFrames;
    s32 fadeOutFrames;
    s32 commandIndex;
    u32 requiredWords;
    BParams * parameters;
    effShieldNodeCommand * command;

    requiredWords = 7U;
    parameters = work->resource->parameters;
    scptTskUpdateActor(work);
    if ((s8) work->needsReset != 0) {
        work->unk268 = (effShieldEffect *)taskGetWorkById((u16) parameters->unk4);
        work->unk22E = 0U;
        work->unk230 = (u16) parameters->unk8;
        work->needsReset = 0U;
    }
    if ((u16) work->unk22E >= (u16) work->unk230) {
        if ((u32) parameters->unkC != 0U) {
            work->unk22E = 0U;
        } else {
            task->unk19[0] = 1;
        }
    }
    commandIndex = 0;
    percentScale = lbl_80348EF8;
    zero = lbl_80348E88;
    command = (effShieldNodeCommand *)&work->resource->parameters->unk24;
loop_7:
    requiredWords += 4;
    if ((u32) work->resource->parameters->unk0 >= requiredWords) {
        nodeNumber = command->nodeNumber;
        commandFrame = command->frame;
        blendInFrames = command->blendInFrames;
        fadeOutFrames = command->fadeOutFrames;
        blendStrength = percentScale * (f32) command->blendPercent;
        ++command;
        if ((blendStrength <= zero) || (blendStrength > lbl_80348E70)) {
            blendStrength = lbl_80348E70;
        }
        if ((nodeNumber != 0) && (fadeOutFrames != 0) && (commandFrame == (s32) work->unk22E)) {
            if (blendInFrames != 0) {
                effShieldSetNodeBlend((BWork *)work->unk268, (s32)((u32)nodeNumber - 1), blendInFrames, fadeOutFrames, blendStrength);
            } else {
                effShieldSetNodeFade((BWork *)work->unk268, (s32)((u32)nodeNumber - 1), fadeOutFrames);
            }
        }
        commandIndex += 1;
        if (commandIndex < 0x30) {
            goto loop_7;
        }
    }
    work->unk22E = (u16) (work->unk22E + 1);
}

/* NON_MATCHING: eff_SS_Control - pass 1: typed task dispatch changes branch allocation; All states, scene gate and cleanup including count retry. */
void eff_SS_Control(UnkTask *task) {
    s32 inBattleScene;
    u8 state;
    BWork * work;
    BParent * parent;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    state = task->unk19[0];
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        if ((u32) work->resource->parameters->unk0 < 8U) {
            task->unk19[0] = 4;
            return;
        }
        task->unk1B = 0xFA;
        work->unk26C = 1;
        scptTskInit(task);
        scptTskSetActorCallback(work, 0, &effScriptDrawNoOp);
        scptTskSetActorCallback(work, 0xD, &effFinishEffectCycle);
        parent = work->parent;
        if (parent != 0) {
            parent->hidden = 0;
        }
        task->unk19[0] = 1;
    case 0x1:
        inBattleScene = 0;
        if (((s32) lbl_80311AC0.unk4 >= 0x1F4) && ((s32) lbl_80311AC0.unk4 < 0x258)) {
            inBattleScene = 1;
        }
        if (((u32) (-inBattleScene | inBattleScene) >> 0x1FU) == 0) {
            scptTskUpdateActor(work);
            return;
        }
        return;
    case 0x2:
        effShieldUpdateNodeCommands(task, work);
        return;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 8U) {
            task->unk19[0] = 0;
        }
        break;
    }
}

void effShieldInitMapTask(UnkTask *task, BWork *work) {
    BParent * parent;

    if ((u32) work->resource->parameters->unk0 < 0x33U) {
        task->unk19[0] = 4;
        return;
    }
    task->unk1B = 0xFA;
    work->unk26C = 1;
    scptTskInit(task);
    scptTskSetActorCallback(work, 0, &effScriptDrawNoOp);
    scptTskSetActorCallback(work, 0xD, &effFinishEffectCycle);
    parent = work->parent;
    if (parent != 0) {
        parent->hidden = 0;
    }
    work->unk268 = memCallocField(1, 0x114U);
    work->flags = (s32) (work->flags | 0x1800);
    work->depthFadeMode = 1;
    effShieldInitRingMesh(work, work->unk268);
    ((BWork *)task->unk24)->needsReset = 1;
    task->unk19[0] = 2;
}

/* NON_MATCHING: mapSilverShild - pass 1: typed task dispatch and list cleanup change registers; Inline lbl_80310B3C object at +13C, all states, list-next read before free, parent visibility and retry gate. */
void mapSilverShild(UnkTask *task) {
    s32 nodeMissing;
    u8 state;
    effShieldEffect * effect;
    BWork * work;
    effShieldNode * releasedNode;
    effShieldEffect * releasedEffect;
    BParent * parent;
    effShieldNode * node;

    work = task->unk24;
    if (task->unk18 & 0x20) {
        task->unk19[0] = 0xFF;
    }
    state = task->unk19[0];
    switch ((s32) state) {                        /* irregular */
    case 0x0:
        effShieldInitMapTask(task, work);
        task->unk20 = lbl_80348F00;
        /* fallthrough */
    case 0x1:
        scptTskUpdateActor(work);
        return;
    case 0x2:
        parent = work->parent;
        if (lbl_80310B3C.unk13C & 0x200) {
            parent->hidden = 1;
        } else {
            parent->hidden = 0;
        }
        effShieldUpdateActiveTask(task, work);
        return;
    case 0xFF:
    case 0x3:
        scptTskReleaseActor(work);
        effect = work->unk268;
        if (effect != 0) {
            node = effect->nodes;
            if (node == 0) {

            } else {
loop_25:
                if (node != 0) {
                    releasedNode = node;
                    nodeMissing = releasedNode == 0;
                    node = node->next;
                    if (nodeMissing == 0) {
                        memFreeField(releasedNode);
                    }
                    goto loop_25;
                }
                effect->outermostRing = 0;
                effect->nodes = 0;
            }
            releasedEffect = work->unk268;
            if (releasedEffect != 0) {
                memFreeField(releasedEffect);
                work->unk268 = 0;
            }
        }
        mapReleaseTaskRecordAndCollider(task);
        return;
    case 0x4:
        if ((u32) work->resource->parameters->unk0 >= 0x33U) {
            task->unk19[0] = 0;
        }
        return;
    }
}

void effShieldSetBlendColor(BWork *work, s32 color) {
    effShieldEffect * effect;

    effect = work->unk268;
    if (effect != 0) {
        effect->blendColor.word = (u32)color;
        effect->flags = (s32) (effect->flags | 0x200);
    }
}

/* NON_MATCHING: effShieldSetNodeBlend - pass 1: typed list traversal uses different registers; Complete BOOL 0/1 return contract, negative/zero index selects head, wrapped negation then halfword stores, ordered float clamp including NaNs. */
BOOL effShieldSetNodeBlend(BWork *work, s32 nodeIndex, s32 blendInFrames, s32 fadeOutFrames, f32 strength) {
    f32 currentBlend;
    s32 index;
    effShieldNode * node;

    index = 0;
    node = work->unk268->nodes;
    if (node == 0) {
        return 0;
    }
loop_4:
    if ((index < nodeIndex) && (node != 0)) {
        node = node->next;
        index += 1;
        goto loop_4;
    }
    if (node != 0) {
        if (blendInFrames != 0) {
            node->blendFramesOrAge = (s16)(0U - (u32)blendInFrames);
            node->pendingFadeFrames = (s16) fadeOutFrames;
            currentBlend = node->colorBlend;
            if (currentBlend > lbl_80348E88) {
                node->blendRange = (f32) (lbl_80348E70 - currentBlend);
                if (node->blendRange < lbl_80348F04) {
                    node->blendRange = (f32) lbl_80348F04;
                }
            } else {
                node->blendRange = (f32) lbl_80348E70;
                node->colorBlend = (f32) lbl_80348E88;
            }
        } else {
            node->blendFramesOrAge = (s16) fadeOutFrames;
            node->pendingFadeFrames = 0;
            node->colorBlend = (f32) lbl_80348E70;
            node->blendRange = (f32) lbl_80348E70;
        }
        node->blendStrength = strength;
        return 1;
    }
    return 0;
}

/* NON_MATCHING: effShieldSetNodeFade - pass 1: loop branches and repeated literal loads differ; BOOL 0/1 result, head/absent/negative index paths, halfword narrowing and both scalar stores. */
BOOL effShieldSetNodeFade(BWork *work, s32 nodeIndex, s16 fadeOutFrames) {
    s32 index;
    effShieldNode * node;

    index = 0;
    node = work->unk268->nodes;
    if (node == 0) {
        return 0;
    }
loop_4:
    if ((index < nodeIndex) && (node != 0)) {
        node = node->next;
        index += 1;
        goto loop_4;
    }
    if (node != 0) {
        node->blendFramesOrAge = fadeOutFrames;
        node->pendingFadeFrames = 0;
        node->colorBlend = (f32) lbl_80348E70;
        node->blendRange = (f32) lbl_80348E70;
        return 1;
    }
    return 0;
}

#pragma fp_contract off
/* NON_MATCHING: effShieldUpdateAndDrawNodes - Six-vertex packet copies and mode branches differ in stack layout and instruction scheduling. */
void effShieldUpdateAndDrawNodes(BWork *work, effShieldEffect *effect) {
    /* [V] In mode 0, node flag 1 is created only when effect flag 0x10 is
     * set (800B3464-800B347C); 800B444C clears node flags on reset. The
     * builder derives flag 0x10 from its nonzero byte duration at 6A.
     * Mode 2 consumes its reciprocal only for byte mode 73 == 1 or 3,
     * exactly the condition that defines it. The saved incoming F30 is dead.
     * Saved alpha is defined and consumed under the same work mode == 1. */
    BPlainVertex vertices[6];
    BMatrix matrix;
    BVec screen;
    BVec scale;
    BAngles angles;
    BVec translation;
    BVec scaling;
    BVec offset;
    BVec gravity;
    f32 savedFinishBlendRoot;
    f32 finishBlendRoot;
    f32 assemblyColorBlend;
    f32 assemblyScale;
    f32 nodeScale;
    f32 commandColorBlend;
    f32 depth;
    f32 assemblyStrength;
    f32 commandStrength;
    f32 delayStrength;
    f32 assemblyRemaining;
    f32 inverseDepthFadeRange;
    f32 assembleScale;
    f32 disperseScale;
    f32 depthFadeStart;
    f32 finishBlendRemaining;
    f32 inactiveScale;
    f32 commandBlendRange;
    f32 worldLinearHeight;
    f32 localLinearHeight;
    f32 finishBlendFactor;
    f32 depthOpacity;
    f32 blendStep;
    f64 inverseSqrtEstimate;
    f64 inverseSqrtRefinement1;
    f64 inverseSqrtRefinement2;
    f64 sqrtRefinementConstant;
    s16 disperseAge;
    s32 nodeAlpha;
    s32 keepAlphaOnFinish;
    s32 keepAlphaOnAssembly;
    s32 keepAlphaOnCommand;
    s32 keepAlphaOnDispersal;
    s32 keepAlphaOnDelay;
    s32 worldMotionFrame;
    s32 localMotionFrame;
    s32 fadedAlpha;
    s32 effectFlags;
    s32 hidden;
    s32 drawEnabled;
    s32 useNodeAlpha;
    s32 savedAlpha;
    u32 restoredColor2;
    u32 nodeColor2;
    u32 disperseColor0;
    u32 disperseColor2;
    u32 delayColor0;
    u32 delayColor2;
    u32 depthColor2;
    u32 restoredColor0;
    u32 finishColor0;
    u32 finishColor2;
    u32 nodeColor0;
    u32 assemblyColor0;
    u32 assemblyColor2;
    u32 commandColor0;
    u32 commandColor2;
    u32 depthColor0;
    u8 disperseMode;
    u8 rotationMode;
    u8 activeDisperseMode;
    u8 delayedDisperseMode;
    u8 worldMotionState;
    u8 worldDisperseMode;
    u8 localMotionState;
    u8 localDisperseMode;
    u8 state;
    u8 worldAccelerationFrames;
    u8 localAccelerationFrames;
    BParent * parent;
    effShieldNode * node;

    parent = work->parent;
    useNodeAlpha = 1;
    state = effect->state;
    drawEnabled = 0;
    if (parent != 0) {
        hidden = parent->hidden;
    } else {
        hidden = 1;
    }
    if ((hidden == 0) && ((s32) work->drawSuppressed == 0)) {
        drawEnabled = 1;
    }
    if ((drawEnabled != 0) || ((s8) state != 1)) {
        node = effect->nodes;
        memcpy(vertices, effect->vertices, sizeof(vertices));
        inverseDepthFadeRange = lbl_80348E70 / (work->depthFadeEnd - work->depthFadeStart);
        switch ((s8) state) {
        case 1:
            break;
        case 0:
            effectFlags = effect->flags;
            if (effectFlags & 0x10) {
                blendStep = lbl_80348E70 / (f32) effect->assembleBlendFrames;
            }
            if ((effectFlags & 0x20) && ((s16) effect->nodeCount <= (s16) effect->processedNodeCount)) {
                keepAlphaOnFinish = effectFlags & 0x40;
                effect->frame = (s16) (effect->frame + 1);
                useNodeAlpha = 0;
                sqrtRefinementConstant = lbl_80348EA0;
                finishBlendRemaining = lbl_80348E70 - ((f32) (effect->frame - 1) / (f32) effect->assembleFinishFrames);
                if (finishBlendRemaining > lbl_80348E88) {
                    inverseSqrtEstimate = __frsqrte(finishBlendRemaining);
                    sqrtRefinementConstant = lbl_80348F10;
                    inverseSqrtRefinement1 = (lbl_80348F08 * inverseSqrtEstimate) * __fnmsub(finishBlendRemaining, inverseSqrtEstimate * inverseSqrtEstimate, sqrtRefinementConstant);
                    inverseSqrtRefinement2 = (lbl_80348F08 * inverseSqrtRefinement1) * __fnmsub(finishBlendRemaining, inverseSqrtRefinement1 * inverseSqrtRefinement1, sqrtRefinementConstant);
                    finishBlendRoot = (f32) ((f64) finishBlendRemaining * ((lbl_80348F08 * inverseSqrtRefinement2) * __fnmsub(finishBlendRemaining, inverseSqrtRefinement2 * inverseSqrtRefinement2, sqrtRefinementConstant)));
                    savedFinishBlendRoot = finishBlendRoot;
                    finishBlendFactor = finishBlendRoot;
                } else {
                    finishBlendFactor = finishBlendRemaining;
                }
                blendStep = finishBlendRemaining * finishBlendFactor;
                finishColor0 = effShieldBlendColor(effect, vertices[0].color.word, keepAlphaOnFinish, blendStep);
                vertices[4].color.word = finishColor0;
                vertices[1].color.word = finishColor0;
                vertices[0].color.word = finishColor0;
                finishColor2 = effShieldBlendColor(effect, vertices[2].color.word, keepAlphaOnFinish, blendStep);
                vertices[5].color.word = finishColor2;
                vertices[3].color.word = finishColor2;
                vertices[2].color.word = finishColor2;
            }
            break;
        case 2:
            disperseMode = effect->disperseMode;
            if (((s8) disperseMode == 1) || ((s8) disperseMode == 3)) {
                blendStep = lbl_80348E70 / (f32) effect->disperseDelayFrames;
            }
            break;
        }
        drawStatePush(&effect->draw);
        njPushMatrixEx();
        fn_80286EE8();
        fn_8028B498();
        njTranslateEx(&effect->positionX);
        njRotateEx(&effect->rotationX, 0);
        njScaleEx(&work->scale);
        fn_80291C44(&matrix);
        if (((s32) lbl_80311AC0.unk0 != 0x20C) && ((s32) lbl_80311AC0.unk0 != 0x203) && ((s32) lbl_80311AC0.unk0 != 0x1FA)) {
            fn_80296EEC(1, 3, 0);
        }
        inactiveScale = lbl_80348EF4;
loop_137:
        if (node != 0) {
loop_32:
            if (inactiveScale == node->scaleProgress) {
                node = node->next;
                if (node != 0) {
                    goto loop_32;
                }
            }
            if ((node != 0) && (((u32) node->outerRing != 0U) || ((void *) node->next != 0))) {
                if (useNodeAlpha != 0) {
                    nodeAlpha = (s32)(effect->alpha * node->scaleProgress);
                    nodeColor0 = (effect->vertices[0].color.word & ~0xFF000000) | ((u32)nodeAlpha << 0x18);
                    vertices[4].color.word = nodeColor0;
                    vertices[1].color.word = nodeColor0;
                    vertices[0].color.word = nodeColor0;
                    nodeColor2 = (((u32)nodeAlpha << 0x18) & ~0xFFFFFF) | (effect->vertices[2].color.word & 0xFFFFFF);
                    vertices[5].color.word = nodeColor2;
                    vertices[3].color.word = nodeColor2;
                    vertices[2].color.word = nodeColor2;
                }
                switch ((s8) state) {
                case 0:
                    if ((s16) effect->frame != 0) {
                        node->flags = (s32) (node->flags & 0xFFFFFFFE);
                        node->colorBlend = (f32) lbl_80348EF4;
                        node->scaleProgress = (f32) lbl_80348E70;
                    } else {
                        assembleScale = node->scaleProgress;
                        if (assembleScale < lbl_80348E70) {
                            node->scaleProgress = (f32) (assembleScale + effect->assembleScaleStep);
                            if (node->scaleProgress >= lbl_80348E70) {
                                node->scaleProgress = (f32) lbl_80348E70;
                                node->verticalSpeed = (f32) lbl_80348E88;
                                node->flags = (s32) (node->flags & 0xFFFFFFFD);
                                node->flags = (s32) (node->flags & 0xFFFFFFFB);
                                node->flags = (s32) (node->flags & 0xFFFFFFF7);
                                if (effect->flags & 0x10) {
                                    node->colorBlend = (f32) lbl_80348E70;
                                    node->flags = (s32) (node->flags | 1);
                                } else {
                                    effect->completedNodeCount = (s16) (effect->completedNodeCount + 1);
                                }
                                effect->processedNodeCount = (s16) (effect->processedNodeCount + 1);
                            }
                        } else if (node->flags & 1) {
                            assemblyColorBlend = node->colorBlend;
                            assemblyStrength = assemblyColorBlend * assemblyColorBlend;
                            keepAlphaOnAssembly = effect->flags & 0x40;
                            assemblyColor0 = effShieldBlendColor(effect, vertices[0].color.word, keepAlphaOnAssembly, assemblyStrength);
                            vertices[4].color.word = assemblyColor0;
                            vertices[1].color.word = assemblyColor0;
                            vertices[0].color.word = assemblyColor0;
                            assemblyColor2 = effShieldBlendColor(effect, vertices[2].color.word, keepAlphaOnAssembly, assemblyStrength);
                            vertices[5].color.word = assemblyColor2;
                            vertices[3].color.word = assemblyColor2;
                            vertices[2].color.word = assemblyColor2;
                            node->colorBlend = (f32) (node->colorBlend - blendStep);
                            if (node->colorBlend <= lbl_80348E88) {
                                effect->completedNodeCount = (s16) (effect->completedNodeCount + 1);
                                node->flags = (s32) (node->flags & 0xFFFFFFFE);
                                node->colorBlend = (f32) lbl_80348EF4;
                            }
                        }
                    }
                    break;
                case 1:
                    commandColorBlend = node->colorBlend;
                    if (commandColorBlend >= lbl_80348E88) {
                        keepAlphaOnCommand = effect->flags & 0x40;
                        commandStrength = node->blendStrength * (commandColorBlend * commandColorBlend);
                        commandBlendRange = node->blendRange;
                        blendStep = commandBlendRange / (f32) node->blendFramesOrAge;
                        commandColor0 = effShieldBlendColor(effect, vertices[0].color.word, keepAlphaOnCommand, commandStrength);
                        vertices[4].color.word = commandColor0;
                        vertices[1].color.word = commandColor0;
                        vertices[0].color.word = commandColor0;
                        commandColor2 = effShieldBlendColor(effect, vertices[2].color.word, keepAlphaOnCommand, commandStrength);
                        vertices[5].color.word = commandColor2;
                        vertices[3].color.word = commandColor2;
                        vertices[2].color.word = commandColor2;
                        node->colorBlend = (f32) (node->colorBlend - blendStep);
                        if ((s16) node->blendFramesOrAge < 0) {
                            if (node->colorBlend >= lbl_80348E70) {
                                node->colorBlend = (f32) lbl_80348E70;
                                node->blendRange = (f32) lbl_80348E70;
                                node->blendFramesOrAge = (s16) node->pendingFadeFrames;
                                node->pendingFadeFrames = 0;
                            }
                        } else {
                            if (node->colorBlend <= lbl_80348E88) {
                                node->colorBlend = (f32) lbl_80348EF4;
                                node->blendFramesOrAge = 0;
                            }
                        }
                    }
                    break;
                case 2:
                    if (node->flags & 0x10) {
                        disperseScale = node->scaleProgress;
                        if (lbl_80348EF4 != disperseScale) {
                            disperseAge = node->blendFramesOrAge;
                            if (disperseAge >= 0) {
                                node->scaleProgress = (f32) (disperseScale - effect->disperseScaleStep);
                                if (node->scaleProgress <= lbl_80348E88) {
                                    node->scaleProgress = (f32) lbl_80348EF4;
                                    effect->completedNodeCount = (s16) (effect->completedNodeCount + 1);
                                } else {
                                    activeDisperseMode = effect->disperseMode;
                                    if (((s8) activeDisperseMode == 1) || ((s8) activeDisperseMode == 3)) {
                                        keepAlphaOnDispersal = effect->flags & 0x40;
                                        disperseColor0 = effShieldBlendColor(effect, vertices[0].color.word, keepAlphaOnDispersal, lbl_80348E70);
                                        vertices[4].color.word = disperseColor0;
                                        vertices[1].color.word = disperseColor0;
                                        vertices[0].color.word = disperseColor0;
                                        disperseColor2 = effShieldBlendColor(effect, vertices[2].color.word, keepAlphaOnDispersal, lbl_80348E70);
                                        vertices[5].color.word = disperseColor2;
                                        vertices[3].color.word = disperseColor2;
                                        vertices[2].color.word = disperseColor2;
                                    }
                                }
                            } else {
                                delayedDisperseMode = effect->disperseMode;
                                if (((s8) delayedDisperseMode == 1) || ((s8) delayedDisperseMode == 3)) {
                                    keepAlphaOnDelay = effect->flags & 0x40;
                                    delayStrength = __fmadds(blendStep, (f32)disperseAge, lbl_80348E70);
                                    delayColor0 = effShieldBlendColor(effect, vertices[0].color.word, keepAlphaOnDelay, delayStrength);
                                    vertices[4].color.word = delayColor0;
                                    vertices[1].color.word = delayColor0;
                                    vertices[0].color.word = delayColor0;
                                    delayColor2 = effShieldBlendColor(effect, vertices[2].color.word, keepAlphaOnDelay, delayStrength);
                                    vertices[5].color.word = delayColor2;
                                    vertices[3].color.word = delayColor2;
                                    vertices[2].color.word = delayColor2;
                                }
                            }
                            node->blendFramesOrAge = (s16) (node->blendFramesOrAge + 1);
                        }
                    }
                    break;
                }
                njSetMatrix(0, &matrix);
                worldMotionState = effect->state;
                switch ((s8) worldMotionState) {
                case 1:
                    break;
                case 0:
                    if (((s32) effect->assembleRotationSpace == 1) && (node->flags & 4)) {
                        njRotateY(0, (s32)((f32) effect->assembleRotation * (lbl_80348E70 - node->scaleProgress)));
                    }
                    break;
                case 2:
                    if (node->flags & 0x10) {
                        worldMotionFrame = (s32)((u32)node->blendFramesOrAge + (u32)effect->disperseDelayFrames);
                        if (effect->flags & 0x80) {
                            gravity.z = lbl_80348E88;
                            gravity.x = lbl_80348E88;
                            worldLinearHeight = node->verticalSpeed * (f32) worldMotionFrame;
                            gravity.y = worldLinearHeight;
                            worldAccelerationFrames = effect->accelerationFrames;
                            if (worldMotionFrame < (s32) worldAccelerationFrames) {
                                gravity.y = (f32) __fmadd((f64)effect->verticalAcceleration, (lbl_80348F08 * (f64) worldMotionFrame * (f64) ((s32)((u32)worldMotionFrame + (u32)1))), (f64)worldLinearHeight);
                            } else {
                                gravity.y = (f32) __fmadd((f64)effect->verticalAcceleration, (lbl_80348F08 * (f64) worldAccelerationFrames * (f64) (worldAccelerationFrames + 1)), (f64)worldLinearHeight);
                            }
                            njTranslateEx(&gravity.x);
                        }
                        if ((effect->flags & 0x100) && ((worldDisperseMode = effect->disperseMode, (((s8) worldDisperseMode == 1) != 0)) || ((s8) worldDisperseMode == 2) || ((s8) worldDisperseMode == 3))) {
                            njRotateY(0, (s32)((u32)node->rotationSpeedY * (u32)worldMotionFrame));
                        }
                    }
                    break;
                }
                njMultiMatrix(0, &node->matrix);
                localMotionState = effect->state;
                switch ((s8) localMotionState) {
                case 1:
                    break;
                case 0:
                    assemblyRemaining = lbl_80348E70 - node->scaleProgress;
                    if (node->flags & 2) {
                        offset.z = lbl_80348E88;
                        offset.x = lbl_80348E88;
                        offset.y = node->verticalSpeed * assemblyRemaining;
                        njTranslateEx(&offset.x);
                    }
                    if (((s8) effect->assembleRotationSpace == 0) && (node->flags & 4)) {
                        njRotateY(0, (s32)((f32) effect->assembleRotation * assemblyRemaining));
                    }
                    if (node->flags & 8) {
                        assemblyScale = __fmadds(effect->assembleStartScale, assemblyRemaining, node->scaleProgress);
                        scaling.z = assemblyScale;
                        scaling.y = assemblyScale;
                        scaling.x = assemblyScale;
                        njScaleEx(&scaling.x);
                    }
                    break;
                case 2:
                    if (node->flags & 0x10) {
                        localMotionFrame = (s32)((u32)node->blendFramesOrAge + (u32)effect->disperseDelayFrames);
                        if ((effect->flags & 0x80) && ((localDisperseMode = effect->disperseMode, (((s8) localDisperseMode == 2) != 0)) || ((s8) localDisperseMode == 3))) {
                            translation.z = lbl_80348E88;
                            translation.x = lbl_80348E88;
                            localLinearHeight = node->verticalSpeed * (f32) localMotionFrame;
                            translation.y = localLinearHeight;
                            localAccelerationFrames = effect->accelerationFrames;
                            if (localMotionFrame < (s32) localAccelerationFrames) {
                                translation.y = (f32) __fmadd((f64)effect->verticalAcceleration, (lbl_80348F08 * (f64) localMotionFrame * (f64) ((s32)((u32)localMotionFrame + (u32)1))), (f64)localLinearHeight);
                            } else {
                                translation.y = (f32) __fmadd((f64)effect->verticalAcceleration, (lbl_80348F08 * (f64) localAccelerationFrames * (f64) (localAccelerationFrames + 1)), (f64)localLinearHeight);
                            }
                            njTranslateEx(&translation.x);
                        }
                        if ((s32) effect->disperseMode == 1) {
                            nodeScale = node->scaleProgress;
                            scale.z = nodeScale;
                            scale.y = nodeScale;
                            scale.x = nodeScale;
                            njScaleEx(&scale.x);
                        }
                        if (effect->flags & 0x100) {
                            angles.x = (s32)((u32)node->rotationSpeedX * (u32)localMotionFrame);
                            angles.z = (s32)((u32)node->rotationSpeedZ * (u32)localMotionFrame);
                            rotationMode = effect->disperseMode;
                            if (((s8) rotationMode == 1) || ((s8) rotationMode == 2) || ((s8) rotationMode == 3)) {
                                angles.y = 0;
                            } else {
                                angles.y = (s32)((u32)node->rotationSpeedY * (u32)localMotionFrame);
                            }
                            njRotateEx(&angles.x, 1);
                        }
                    }
                    break;
                }
                if ((s32) work->depthFadeMode == 1) {
                    njCalcPoint(0, &vertices[0].x, &screen.x);
                    depthFadeStart = work->depthFadeStart;
                    depth = lbl_80348F18 * screen.z;
                    if ((depth < depthFadeStart) && (depth > work->depthFadeEnd)) {
                        depthOpacity = __fnmsubs(inverseDepthFadeRange, depth - depthFadeStart, lbl_80348E70);
                    } else if (depth > depthFadeStart) {
                        depthOpacity = lbl_80348E70;
                    } else {
                        depthOpacity = lbl_80348E88;
                    }
                    savedAlpha = vertices[0].color.word & 0xFF000000;
                    fadedAlpha = (s32)((f32) (vertices[0].color.word >> 0x18U) * depthOpacity);
                    depthColor0 = (vertices[0].color.word & ~0xFF000000) | ((u32)fadedAlpha << 0x18);
                    depthColor2 = (((u32)fadedAlpha << 0x18) & ~0xFFFFFF) | (vertices[2].color.word & 0xFFFFFF);
                    vertices[4].color.word = depthColor0;
                    vertices[1].color.word = depthColor0;
                    vertices[0].color.word = depthColor0;
                    vertices[5].color.word = depthColor2;
                    vertices[3].color.word = depthColor2;
                    vertices[2].color.word = depthColor2;
                }
                if ((drawEnabled != 0) && (node->scaleProgress > lbl_80348E88)) {
                    fn_8028A3E0(1);
                    fn_8028A2A8(&vertices[0].x, 6);
                    fn_8028A2A4();
                }
                if ((s32) work->depthFadeMode == 1) {
                    restoredColor0 = (vertices[0].color.word & 0xFFFFFF) | savedAlpha;
                    restoredColor2 = (vertices[2].color.word & 0xFFFFFF) | savedAlpha;
                    vertices[4].color.word = restoredColor0;
                    vertices[1].color.word = restoredColor0;
                    vertices[0].color.word = restoredColor0;
                    vertices[5].color.word = restoredColor2;
                    vertices[3].color.word = restoredColor2;
                    vertices[2].color.word = restoredColor2;
                }
                node = node->next;
                goto loop_137;
            }
        }
        fn_80296EEC(1, 3, 1);
        njPopMatrixEx();
        drawStatePop(0);
    }
}

#pragma fp_contract on
/* NON_MATCHING: effShieldUpdateDispersal - Typed ring traversal and random selector calculations differ in register allocation. */
void effShieldUpdateDispersal(BWork *work, effShieldEffect *effect) {
    f32 randomFraction;
    f32 randomScale;
    s16 nodeCount;
    s16 ringIndex;
    s32 randomIndex;
    s32 remainingSteps;
    s32 activatedCount;
    u16 cooldown;
    effShieldNode * ring;
    effShieldNode * nextNode;
    effShieldNode * candidate;
    effShieldNode * selectedNode;

    nodeCount = effect->nodeCount;
    if (nodeCount <= (s16) effect->processedNodeCount) {
        if (nodeCount <= (s16) effect->completedNodeCount) {
            effect->state = 3;
        }
    } else {
        cooldown = work->unk230;
        if (cooldown != 0) {
            work->unk230 = (u16) (cooldown - 1);
            return;
        }
        work->unk230 = (u16) effect->disperseInterval;
        if ((u16) work->unk22E != 0) {
            activatedCount = 0;
            randomScale = lbl_80348F1C;
loop_24:
            if (activatedCount < (s16) effect->disperseNodesPerStep) {
                selectedNode = 0;
                if ((u16) work->unk22E != 0) {
loop_17:
                    if (selectedNode == 0) {
                        ring = effect->currentRing;
                        candidate = ring;
                        randomIndex = (s32)((f32) (work->unk1FC * 6) * (randomScale * (f32) rand()));
                        remainingSteps = randomIndex;
                        if (randomIndex != 0) {
loop_10:
                            nextNode = candidate->next;
                            if ((nextNode != 0) && ((u32) nextNode->outerRing == 0U)) {
                                candidate = nextNode;
                                remainingSteps -= 1;
                                if (remainingSteps != 0) {
                                    goto loop_10;
                                }
                            }
                        }
                        if (!(candidate->flags & 0x10) && ((s32) ring->ringSize != 0) && (lbl_80348E70 == candidate->scaleProgress)) {
                            selectedNode = candidate;
                            work->unk22E = (u16) (work->unk22E - 1);
                        }
                        goto loop_17;
                    }
                    selectedNode->flags = (s32) (selectedNode->flags | 0x10);
                    randomFraction = randomScale * (f32) rand();
                    selectedNode->rotationSpeedX = (s32)((f32) effect->rotationSpeedXRange * randomFraction);
                    selectedNode->rotationSpeedY = (s32)((f32) effect->rotationSpeedYRange * randomFraction);
                    selectedNode->rotationSpeedZ = (s32)((f32) effect->rotationSpeedZRange * randomFraction);
                    selectedNode->verticalSpeed = (f32) ((effect->verticalSpeedRange * randomFraction) + effect->verticalSpeedMin);
                    effect->processedNodeCount = (s16) (effect->processedNodeCount + 1);
                    selectedNode->blendFramesOrAge = (s16)(0U - (u32)effect->disperseDelayFrames);
                    if ((u16) work->unk22E == 0) {
                        ringIndex = work->unk1FC;
                        if (ringIndex < (s32) (effect->ringCount - 1)) {
                            work->unk1FC = (s16) (ringIndex + 1);
                            work->unk22E = (u16) (work->unk1FC * 6);
                            if ((u16) work->unk22E == 0) {
                                work->unk22E = 1U;
                            }
                            effect->currentRing = (void *) effect->currentRing->outerRing;
                        }
                    }
                    activatedCount += 1;
                    goto loop_24;
                }
            }
        }
    }
}

/* NON_MATCHING: effShieldUpdatePulse - Angle and amplitude calculations differ in floating register allocation. */
void effShieldUpdatePulse(BWork *work, effShieldEffect *effect) {
    s16 secondAlpha;
    s16 firstAlpha;
    s16 remainingHoldFrames;

    effect->frame = (s16) (effect->frame + 1);
    firstAlpha = work->unk200;
    secondAlpha = work->unk202;
    if ((s16) effect->frame >= (s32) (effect->pulseHalfPeriod * 2)) {
        effect->frame = 0;
    }
    effect->alpha = (f32) __fmadds(lbl_80348ED8, (f32)(firstAlpha + secondAlpha), (lbl_80348ED8 * (f32)(firstAlpha - secondAlpha)) * njCos((s32)(lbl_80348EC8 * (f64)(effect->pulseAngleStep * (f32)effect->frame))));
    if ((s16) effect->holdFrames != 0) {
        remainingHoldFrames = work->unk1FC;
        if (remainingHoldFrames == 0) {
            effect->frame = 0;
            work->unk230 = 0;
            effect->state = 2;
            effect->currentRing = effect->nodes;
            work->unk1FC = 0;
            work->unk22E = 1;
            return;
        }
        work->unk1FC = (s16) (remainingHoldFrames - 1);
    }
}

/* NON_MATCHING: effShieldUpdateAssembly - Typed reverse-ring traversal and selector calculations differ in register allocation. */
void effShieldUpdateAssembly(BWork *work, effShieldEffect *effect) {
    f32 randomScale;
    f32 inactiveScale;
    f32 zero;
    s16 ringIndex;
    s32 randomIndex;
    s32 remainingSteps;
    s32 activatedCount;
    u16 cooldown;
    effShieldNode * ring;
    effShieldNode * nextNode;
    effShieldNode * candidate;
    effShieldNode * selectedNode;

    if ((s16) effect->frame == 0) {
        cooldown = work->unk230;
        if (cooldown != 0) {
            work->unk230 = (u16) (cooldown - 1);
            return;
        }
        work->unk230 = (u16) effect->assembleInterval;
        goto block_4;
    }
block_4:
    if ((u16) work->unk22E != 0) {
        activatedCount = 0;
        randomScale = lbl_80348F1C;
        inactiveScale = lbl_80348EF4;
        zero = lbl_80348E88;
loop_27:
        if (activatedCount < (s16) effect->assembleNodesPerStep) {
            selectedNode = 0;
            if ((u16) work->unk22E != 0) {
loop_20:
                if (selectedNode == 0) {
                    ring = effect->currentRing;
                    candidate = ring;
                    randomIndex = (s32)((f32) (work->unk1FC * 6) * (randomScale * (f32) rand()));
                    remainingSteps = randomIndex;
                    if (randomIndex != 0) {
loop_9:
                        nextNode = candidate->next;
                        if ((nextNode != 0) && ((u32) nextNode->innerRing == 0U)) {
                            candidate = nextNode;
                            remainingSteps -= 1;
                            if (remainingSteps != 0) {
                                goto loop_9;
                            }
                        }
                    }
                    if ((inactiveScale == candidate->scaleProgress) && ((s32) ring->ringSize != 0)) {
                        selectedNode = candidate;
                        work->unk22E = (u16) (work->unk22E - 1);
                        if (effect->flags & 2) {
                            candidate->flags = (s32) (candidate->flags | 2);
                            candidate->verticalSpeed = (f32) (effect->assembleOffsetRange * (lbl_80348F1C * (f32) rand()));
                        }
                        if (effect->flags & 4) {
                            candidate->flags = (s32) (candidate->flags | 4);
                        }
                        if (effect->flags & 8) {
                            candidate->flags = (s32) (candidate->flags | 8);
                        }
                    }
                    goto loop_20;
                }
                selectedNode->scaleProgress = zero;
                if ((u16) work->unk22E == 0) {
                    ringIndex = work->unk1FC;
                    if (ringIndex != 0) {
                        work->unk1FC = (s16) (ringIndex - 1);
                        work->unk22E = (u16) (work->unk1FC * 6);
                        if ((u16) work->unk22E == 0) {
                            work->unk22E = 1U;
                        }
                        effect->currentRing = (void *) effect->currentRing->innerRing;
                    }
                }
                activatedCount += 1;
                goto loop_27;
            }
        }
    }
    if ((s16) effect->nodeCount <= (s16) effect->processedNodeCount) {
        if (effect->flags & 0x20) {
            if ((s16) effect->frame >= (s32) effect->assembleFinishFrames) {
                effect->frame = 0;
                effect->completedNodeCount = 0;
                effect->processedNodeCount = 0;
                effect->state = 1;
            }
        } else {
            effect->frame = 0;
            effect->completedNodeCount = 0;
            effect->processedNodeCount = 0;
            effect->state = 1;
        }
        work->unk1FC = (s16) effect->holdFrames;
    }
}

/* NON_MATCHING: effShieldResetNodes - Ring traversal and reset stores differ in branch layout and instruction scheduling. */
void effShieldResetNodes(BWork *work, effShieldEffect *effect) {
    s32 ringSize;
    effShieldNode * node;

    ringSize = 0;
    node = effect->nodes;
    if (effect->flags & 1) {
        effect->state = 0U;
    } else {
        effect->state = 1U;
    }
    if (((s32) work->depthFadeMode == 1) && (work->depthFadeStart == lbl_80348E88) && (work->depthFadeEnd == lbl_80348E88)) {
        work->depthFadeStart = (f32) lbl_80348F20;
        work->depthFadeEnd = (f32) lbl_80348F24;
    }
    work->unk1FC = (s16) (effect->ringCount - 1);
    work->unk22E = (s16) (work->unk1FC * 6);
    work->unk230 = 0;
loop_15:
    if (node != 0) {
        if ((void *) node->next != 0) {
            node->rotationSpeedZ = 0;
            node->rotationSpeedY = 0;
            node->rotationSpeedX = 0;
            node->unk64 = (f32) lbl_80348E88;
            node->verticalSpeed = (f32) lbl_80348E88;
            node->unk5C = (f32) lbl_80348E88;
            if ((u32) node->outerRing != 0U) {
                node->ringSize = ringSize;
                ringSize = (s32)((u32)ringSize + 6);
            }
            node->flags = 0;
            node->blendFramesOrAge = 0;
            node->colorBlend = (f32) lbl_80348EF4;
            node->blendStrength = (f32) lbl_80348E70;
            if ((s8) effect->state == 0) {
                node->scaleProgress = (f32) lbl_80348EF4;
            } else {
                node->scaleProgress = (f32) lbl_80348E70;
                work->unk1FC = (s16) effect->holdFrames;
            }
        }
        node = node->next;
        goto loop_15;
    }
    effect->nodes->ringSize = 1;
    effect->frame = 0;
    effect->completedNodeCount = 0;
    effect->processedNodeCount = 0;
    effect->currentRing = effect->outermostRing;
    effect->alpha = (f32)effect->vertices[0].color.channel.a;
    *(BVec *)&effect->positionX = *(BVec *)&work->positionX;
    effect->rotationX = (s32) work->rotationX;
    effect->rotationY = (s32) work->rotationY;
    effect->rotationZ = (s32) work->rotationZ;
}
