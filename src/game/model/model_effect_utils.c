#include "game/model/model_effect_utils.h"

typedef ModelChunkNode Node;
typedef ModelChunkInput Input;
typedef DampedOscillator Oscillator;
typedef ModelWaveDeformation Deformation;
typedef ModelVertexChunkView VertexView;
typedef ModelChunkVector Vec;
typedef ModelLitVertex Vertex;
typedef ModelRgbaColor Color;
typedef ModelMaterialChunk Material;

extern const char lbl_8034C750[], lbl_8034C760[];
extern const f32 lbl_8034C758, lbl_8034C75C, lbl_8034C770, lbl_8034C774;
extern const Color lbl_8034C768, lbl_8034C76C, lbl_8034D480;
extern const u8 lbl_802F9360[];
extern const f32 lbl_802F93C8[];
extern Vec lbl_802F93E8;
extern s32 lbl_80347880, lbl_80347884;
extern u32 lbl_80347EF0;
extern Vertex *lbl_80347EFC;
typedef struct VertexState { u32 count; Vertex *data, *transformed; } VertexState;
extern VertexState lbl_80316930;
typedef struct LightingState {
    u8 unknown0[0x54];
    s32 enabled;
    u8 unknown58[0x14];
    Vec scale;
} LightingState;
extern LightingState lbl_8030E830;
typedef struct LightObject { u32 opaque[16]; } LightObject;
extern LightObject lbl_803168B0[2];

extern s32 strncmp(const char *, const char *, u32);
extern f32 njSin(s32);
extern f32 fn_80291A5C(f32);
extern void *fn_801E1C7C(u32);
extern void DCStoreRange(void *, u32);
extern void GXInvalidateVtxCache(void);
extern void GXClearVtxDesc(void);
extern void GXSetVtxDesc(u32, u32);
extern void GXSetVtxAttrFmt(u32, u32, u32, u32, u8);
extern void GXSetCullMode(u32);
extern void GXSetArray(u32, const void *, u8);
extern void GXBegin(u8, u8, u16);
extern void GXSetNumChans(u8);
extern void GXSetChanCtrl(u32, u8, u32, u32, u32, u32, u32);
extern void GXSetChanMatColor(u32, Color *);
extern void GXSetChanAmbColor(u32, Color *);
extern void GXSetNumTexGens(u8);
extern void GXSetTexCoordGen2(u32, u32, u32, u32, u32, u32);
extern void GXSetNumTevStages(u8);
extern void GXSetTevOrder(u32, u32, u32, u32);
extern void GXSetTevKColorSel(u32, u32);
extern void GXSetTevColorIn(u32, u32, u32, u32, u32);
extern void GXSetTevColorOp(u32, u32, u32, u32, u32, u32);
extern void GXSetTevAlphaIn(u32, u32, u32, u32, u32);
extern void GXSetTevAlphaOp(u32, u32, u32, u32, u32, u32);
extern void GXSetZCompLoc(u32);
extern void GXSetAlphaCompare(u32, u8, u32, u32, u8);
extern void GXInitLightColor(LightObject *, Color *);
extern void GXInitLightPos(LightObject *, f32, f32, f32);
extern void GXInitLightSpot(LightObject *, f32, u32);
extern void GXInitLightDistAttn(LightObject *, f32, f32, u32);
extern void GXGetLightAttnK(LightObject *, f32 *, f32 *, f32 *);
extern void GXInitLightAttnK(LightObject *, f32, f32, f32);
extern void GXLoadLightObjImm(LightObject *, u32);
extern void spriteFreeCommandPool(void);
extern void partyInitNewGameState(void);
extern void spriteInitCommandPool(void);
extern void fn_80288DE4(Node *, s32 (*)(ModelChunkMesh *));
extern s32 fn_80288C68(ModelChunkMesh *);
extern void fn_80296F28(void);
extern void fn_8029CA58(void);
extern s32 fn_802A8ADC(void);
extern s32 njPushMatrixEx(void);
extern void fn_80286EE8(void);
extern void fn_8028B498(void);
extern s32 njInvertMatrix(void *);
extern void fn_802928F4(Vec *, Vec *);
extern s32 njPopMatrixEx(void);
extern void fn_8029D010(s32);
extern void fn_8029D0F4(s32, s16);
extern void fn_8029D698(s32, s16 *, Color *, Color *, Color *);
extern void fn_802A8F40(s32);

typedef char Node_size[sizeof(Node) == 0x34 ? 1 : -1];
typedef char Vertex_size[sizeof(Vertex) == 0x1C ? 1 : -1];
typedef char View_size[sizeof(VertexView) == 0xC ? 1 : -1];
typedef char Deformation_size[sizeof(Deformation) == 0x40 ? 1 : -1];

static inline u32 *materialWord(Material *chunk, u8 chunkType, u8 colorChannel)
{
    switch (colorChannel) {
    case 0:
        switch (chunkType) {
        case 0x11: case 0x13: case 0x15: case 0x17: return &chunk->words[0];
        }
        break;
    case 1:
        switch (chunkType) {
        case 0x12: case 0x16: return &chunk->words[0];
        case 0x13: case 0x17: return &chunk->words[1];
        }
        break;
    case 2:
        switch (chunkType) {
        case 0x14: return &chunk->words[0];
        case 0x15: case 0x16: return &chunk->words[1];
        case 0x17: return &chunk->words[2];
        }
        break;
    }
    return 0;
}

#pragma dont_inline on

/* NON_MATCHING: oscillatorCountSettleSteps - pass 1: typed oscillator and counter allocation differ; bounded termination and all output arguments reviewed. */
u32 oscillatorCountSettleSteps(Oscillator *oscillator)
{
    f32 result, acceleration, velocity, position;
    u32 stepCount = 0;
    while (oscillatorStep(oscillator, (u16)stepCount, &acceleration, &velocity,
                      &position, &result) != 0 || (u16)stepCount == 0) ++stepCount;
    return stepCount;
}

/* NON_MATCHING: oscillatorStep - pass 2: original literal symbols verified; 3926 permuter candidates and three manual probes leave initial half-step FPR allocation different. */
s32 oscillatorStep(Oscillator *oscillator, s32 stepIndex, f32 *acceleration, f32 *velocity,
                f32 *position, f32 *result)
{
    extern const f32 lbl_8034C738, lbl_8034C73C, lbl_8034C740;
    extern const f64 oscillatorSettleThreshold;
    f32 previousResult, displacementChange;
    s32 active = 1;
    if (stepIndex > 300) return 0;
    if (stepIndex == 0) {
        *position = oscillator->initialPosition;
        *velocity = oscillator->initialVelocity;
        *acceleration = (-oscillator->damping * *velocity) -
                        (*position * (oscillator->frequency * oscillator->frequency));
        *velocity += (*acceleration * oscillator->timeStep) * lbl_8034C738;
        *position += *velocity * oscillator->timeStep;
        *result = -*position;
        return 1;
    }
    previousResult = *result;
    *acceleration = (-oscillator->damping * *velocity) -
                    (*position * (oscillator->frequency * oscillator->frequency));
    *velocity += *acceleration * oscillator->timeStep;
    *position += *velocity * oscillator->timeStep;
    *result = -*position;
    displacementChange = previousResult - *result;
    if (displacementChange < lbl_8034C740) displacementChange *= lbl_8034C73C;
    if ((f64)displacementChange < oscillatorSettleThreshold) active = 0;
    return active;
}

/* NON_MATCHING: oscillatorSampleDampedDisplacement - pass 1: callers at 8005807C/8005C050 ignore r3; only the output is observable. Original convergence-only f7 live-in has no C argument. */
void oscillatorSampleDampedDisplacement(Oscillator *oscillator, s32 sampleStep, f32 *result)
{
    f32 frequencySquared, negativeDamping, velocity, position, timeStep;
    s32 stepIndex;
    if (sampleStep > 300) return;
    frequencySquared = oscillator->frequency * oscillator->frequency;
    position = oscillator->initialPosition;
    negativeDamping = -oscillator->damping;
    velocity = oscillator->initialVelocity;
    timeStep = oscillator->timeStep;
    velocity += (((negativeDamping * velocity) - (position * frequencySquared)) * timeStep) * 0.5f;
    position += velocity * timeStep;
    for (stepIndex = 0; stepIndex < sampleStep; ++stepIndex) {
        velocity += ((negativeDamping * velocity) - (position * frequencySquared)) * timeStep;
        position += velocity * timeStep;
    }
    *result = -position;
}

#pragma dont_inline reset

/* NON_MATCHING: nodeAccessMaterialColors - Material switch dispatch and transfer paths retain register and jump-table relocation differences. */
u32 nodeAccessMaterialColors(Node *node, u32 *values, u8 colorChannel, s8 writeColors)
{
    s16 *cursor = 0;
    u32 count = 0, occurrence;
    u16 chunkType;
    for (chunkType = 0x10; chunkType < 0x20; ++chunkType) {
        for (occurrence = 1; ; ++occurrence) {
            modelFindNthChunkByType((u8)chunkType, node, &cursor, (u16)occurrence);
            if (cursor == 0) break;
            switch (colorChannel) {
            case 0:
                switch (chunkType) {
                case 0x11: case 0x13: case 0x15: case 0x17:
                    cursor = (s16 *)&((Material *)cursor)->words[0];
                    ++count;
                    if (values != 0) {
                        if (writeColors != 0) *(u32 *)cursor = *values;
                        else *values = *(u32 *)cursor;
                        ++values;
                    }
                    break;
                }
                break;
            case 1:
                switch (chunkType) {
                case 0x13: case 0x17:
                    cursor = (s16 *)&((Material *)cursor)->words[1];
                    ++count;
                    if (values != 0) {
                        if (writeColors != 0) *(u32 *)cursor = *values;
                        else *values = *(u32 *)cursor;
                        ++values;
                    }
                    break;
                case 0x12: case 0x16:
                    cursor = (s16 *)&((Material *)cursor)->words[0];
                    ++count;
                    if (values != 0) {
                        if (writeColors != 0) *(u32 *)cursor = *values;
                        else *values = *(u32 *)cursor;
                        ++values;
                    }
                    break;
                }
                break;
            case 2:
                switch (chunkType) {
                case 0x17:
                    cursor = (s16 *)&((Material *)cursor)->words[2];
                    ++count;
                    if (values != 0) {
                        if (writeColors != 0) *(u32 *)cursor = *values;
                        else *values = *(u32 *)cursor;
                        ++values;
                    }
                    break;
                case 0x14:
                    cursor = (s16 *)&((Material *)cursor)->words[0];
                    ++count;
                    if (values != 0) {
                        if (writeColors != 0) *(u32 *)cursor = *values;
                        else *values = *(u32 *)cursor;
                        ++values;
                    }
                    break;
                case 0x15: case 0x16:
                    cursor = (s16 *)&((Material *)cursor)->words[1];
                    ++count;
                    if (values != 0) {
                        if (writeColors != 0) *(u32 *)cursor = *values;
                        else *values = *(u32 *)cursor;
                        ++values;
                    }
                    break;
                }
                break;
            }
        }
    }
    return count;
}

/* NON_MATCHING: nodeReplaceMaterialColors - Material switch dispatch and exclusion paths retain register and jump-table relocation differences. */
void nodeReplaceMaterialColors(Node *node, u32 colorValue, u32 excludedColor, s8 forceWrite, u8 colorChannel, u8 chunkType)
{
    s16 *cursor = 0;
    u32 occurrence;
    u8 firstChunkType, endChunkType;
    u8 currentChunkType;
    if (colorChannel >= 3) endChunkType = chunkType + 1;
    else { chunkType = 0x10; endChunkType = 0x20; }
    firstChunkType = chunkType;
    for (currentChunkType = firstChunkType; currentChunkType < endChunkType; ++currentChunkType) {
        for (occurrence = 1; ; ++occurrence) {
            modelFindNthChunkByType(currentChunkType, node, &cursor, (u16)occurrence);
            if (cursor == 0) break;
            switch (colorChannel) {
            case 0: case 3:
                switch (currentChunkType) {
                case 0x11: case 0x13: case 0x15: case 0x17:
                    cursor = (s16 *)&((Material *)cursor)->words[0];
                    if (forceWrite == 0) {
                        if (*(u32 *)cursor != excludedColor) *(u32 *)cursor = colorValue;
                    } else *(u32 *)cursor = colorValue;
                    break;
                }
                break;
            case 1: case 4:
                switch (currentChunkType) {
                case 0x13: case 0x17:
                    cursor = (s16 *)&((Material *)cursor)->words[1];
                    if (forceWrite == 0) {
                        if (*(u32 *)cursor != excludedColor) *(u32 *)cursor = colorValue;
                    } else *(u32 *)cursor = colorValue;
                    break;
                case 0x12: case 0x16:
                    cursor = (s16 *)&((Material *)cursor)->words[0];
                    if (forceWrite == 0) {
                        if (*(u32 *)cursor != excludedColor) *(u32 *)cursor = colorValue;
                    } else *(u32 *)cursor = colorValue;
                    break;
                }
                break;
            case 2: case 5:
                switch (currentChunkType) {
                case 0x17:
                    cursor = (s16 *)&((Material *)cursor)->words[2];
                    if (forceWrite == 0) {
                        if (*(u32 *)cursor != excludedColor) *(u32 *)cursor = colorValue;
                    } else *(u32 *)cursor = colorValue;
                    break;
                case 0x14:
                    cursor = (s16 *)&((Material *)cursor)->words[0];
                    if (forceWrite == 0) {
                        if (*(u32 *)cursor != excludedColor) *(u32 *)cursor = colorValue;
                    } else *(u32 *)cursor = colorValue;
                    break;
                case 0x15: case 0x16:
                    cursor = (s16 *)&((Material *)cursor)->words[1];
                    if (forceWrite == 0) {
                        if (*(u32 *)cursor != excludedColor) *(u32 *)cursor = colorValue;
                    } else *(u32 *)cursor = colorValue;
                    break;
                }
                break;
            }
        }
    }
}

#pragma dont_inline on

/* NON_MATCHING: modelFindChunk - pass 1: structured packed-stream traversal changes registers; first/continuation layout, untouched outputs and range endpoints reviewed. */
s32 modelFindChunk(u8 wantedType, Node *node, s16 **found, s16 **next,
                s8 startAtBeginning, u8 minimumType, u8 maximumType)
{
    s16 *cursor;
    s16 type;
    u16 length, remaining;
    u8 halfwordStride = 1, chunkSelected = 0;
    s32 vertexStream = 0;
    if (node->model == 0) { *found = 0; return 0; }
    if (startAtBeginning != 0) {
        if (wantedType >= 0x20 && wantedType < 0x38) {
            cursor = node->model->vertices;
            vertexStream = 1;
        } else cursor = node->model->commands;
    } else cursor = *found;
    if (cursor == 0) return 0;
    if (wantedType >= 0x20 && wantedType < 0x38) halfwordStride = 2;
    type = vertexStream ? cursor[1] : cursor[0];
    while ((u8)type != 0xFF) {
        if (vertexStream) { length = cursor[0]; type = cursor[1]; }
        else { type = cursor[0]; length = cursor[1]; }
        cursor += 2;
        if (minimumType < maximumType) {
            if (minimumType <= (u8)type && maximumType >= (u8)type) chunkSelected = 1;
        } else if ((u8)type == wantedType) chunkSelected = 1;
        if (chunkSelected) *found = cursor - 2;
        if (halfwordStride > 1) return 0;
        if ((u8)type < 8) --cursor;
        else if ((u8)type >= 0x10) {
            remaining = length * halfwordStride;
            while (remaining != 0) { ++cursor; --remaining; }
        }
        if (chunkSelected) { *next = cursor; return 1; }
    }
    *found = 0;
    *next = 0;
    return 0;
}

/* NON_MATCHING: modelSetTextureWrapFlags - pass 1: typed file-envelope selection changes branches; high-bit and four-byte signature paths reviewed. */
void modelSetTextureWrapFlags(Input *modelInput, u32 wrapFlags)
{
    Node *node = &modelInput->node;
    if (!(node->flags & 0x80000000)) {
        if (strncmp((const char *)modelInput, lbl_8034C750, 4) != 0) return;
        node = &modelInput->wrapped.node;
    }
    nodeTreeSetTextureWrapFlags(node, wrapFlags);
}

#pragma dont_inline reset

/* NON_MATCHING: nodeTreeSetTextureWrapFlags - pass 1: explicit recursive C replaces compiler-unrolled four-level traversal; node/child/sibling mutation order reviewed. */
void nodeTreeSetTextureWrapFlags(Node *node, u32 wrapFlags)
{
    nodeSetTextureWrapFlags(node, wrapFlags);
    if (node->child != 0) nodeTreeSetTextureWrapFlags(node->child, wrapFlags);
    if (node->sibling != 0) nodeTreeSetTextureWrapFlags(node->sibling, wrapFlags);
}

/* NON_MATCHING: nodeSetTextureWrapFlags - pass 1: typed halfword stream loop changes local allocation; both narrowing stores and continuation reviewed. */
void nodeSetTextureWrapFlags(Node *node, u32 wrapFlags)
{
    s16 *cursor = 0, *next;
    if (modelFindChunk(8, node, &cursor, &next, 1, 0, 0)) {
        do {
            *cursor = *cursor & 0xFFF;
            *cursor = *cursor | wrapFlags;
            cursor = next;
        } while (modelFindChunk(8, node, &cursor, &next, 0, 0, 0));
    }
}

#pragma dont_inline on

void modelSetTextureFilterBit(Input *modelInput) { modelUpdateTextureWordBits(modelInput, 0x4000); }
void modelSetMaterialColor(Input *modelInput, u32 colorValue, u8 colorChannel) { modelApplyMaterialColor(modelInput, colorValue, colorChannel); }

/* NON_MATCHING: modelApplyMaterialColor - pass 1: typed file-envelope selection changes branches; all three original arguments forwarded. */
void modelApplyMaterialColor(Input *modelInput, u32 colorValue, u8 colorChannel)
{
    Node *node = &modelInput->node;
    if (!(node->flags & 0x80000000)) {
        if (strncmp((const char *)modelInput, lbl_8034C750, 4) != 0) return;
        node = &modelInput->wrapped.node;
    }
    nodeTreeSetMaterialColor(node, colorValue, colorChannel);
}

#pragma dont_inline reset

/* NON_MATCHING: nodeTreeSetMaterialColor - pass 1: explicit recursive C replaces four-level inline expansion; rereads child/sibling after each mutation. */
void nodeTreeSetMaterialColor(Node *node, u32 colorValue, u8 colorChannel)
{
    nodeSetMaterialColor(node, colorValue, colorChannel);
    if (node->child != 0) nodeTreeSetMaterialColor(node->child, colorValue, colorChannel);
    if (node->sibling != 0) nodeTreeSetMaterialColor(node->sibling, colorValue, colorChannel);
}

/* NON_MATCHING: nodeSetMaterialColor - pass 1: native material switches merge repeated word stores; full type/mode matrix reviewed against external jump table. */
void nodeSetMaterialColor(Node *node, u32 colorValue, u8 colorChannel)
{
    s16 *cursor = 0;
    u32 occurrence;
    u16 chunkType;
    u32 *word;
    for (chunkType = 0x10; chunkType < 0x20; ++chunkType) {
        for (occurrence = 1; ; ++occurrence) {
            modelFindNthChunkByType((u8)chunkType, node, &cursor, (u16)occurrence);
            if (cursor == 0) break;
            word = materialWord((Material *)cursor, (u8)chunkType, colorChannel);
            if (word != 0) {
                cursor = (s16 *)word;
                *word = colorValue;
            }
        }
    }
}

#pragma dont_inline on

/* NON_MATCHING: nodeModifyStripFlags - pass 1: typed packed-command loop changes allocation; OR/AND/XOR default and range 40-49 reviewed. */
void nodeModifyStripFlags(Node *node, u32 stripFlags, u8 operation)
{
    s16 *cursor = 0, *next;
    s8 first = 1;
    while (modelFindChunk(0x40, node, &cursor, &next, first, 0x40, 0x49)) {
        switch (operation) {
        case 2: *cursor = *cursor & stripFlags; break;
        case 3: *cursor = *cursor ^ stripFlags; break;
        default: *cursor = *cursor | stripFlags; break;
        }
        first = 0;
        cursor = next;
    }
}

/* NON_MATCHING: modelUpdateTextureWordBits - pass 1: typed envelope selection changes branches; high-bit/signature routes reviewed. */
void modelUpdateTextureWordBits(Input *modelInput, u32 textureBits)
{
    Node *node = &modelInput->node;
    if (!(node->flags & 0x80000000)) {
        if (strncmp((const char *)modelInput, lbl_8034C750, 4) != 0) return;
        node = &modelInput->wrapped.node;
    }
    nodeTreeUpdateTextureWordBits(node, textureBits);
}

#pragma dont_inline reset

/* NON_MATCHING: nodeTreeUpdateTextureWordBits - pass 1: explicit recursive C replaces four-level inline expansion; second command halfword and traversal order reviewed. */
void nodeTreeUpdateTextureWordBits(Node *node, u32 textureBits)
{
    nodeUpdateTextureWordBits(node, textureBits);
    if (node->child != 0) nodeTreeUpdateTextureWordBits(node->child, textureBits);
    if (node->sibling != 0) nodeTreeUpdateTextureWordBits(node->sibling, textureBits);
}

/* NON_MATCHING: nodeUpdateTextureWordBits - pass 1: typed halfword cursor changes local allocation; original increment before EFFF mask and both stores retained. */
void nodeUpdateTextureWordBits(Node *node, u32 textureBits)
{
    s16 *cursor = 0, *next;
    if (modelFindChunk(8, node, &cursor, &next, 1, 0, 0)) {
        do {
            ++cursor;
            *cursor = *cursor & 0xEFFF;
            *cursor = *cursor | textureBits;
            cursor = next;
        } while (modelFindChunk(8, node, &cursor, &next, 0, 0, 0));
    }
}

#pragma dont_inline on

/* NON_MATCHING: deformApplySineWaveToVertices - Typed deform/vertex addressing and floating-point scheduling differ. */
s32 deformApplySineWaveToVertices(Node *node, Deformation *deformation, f32 frame)
{
    VertexView view;
    u16 vertexIndex;
    f32 distance, falloffFactor, phase, wave, x, y, z, axisDistance;
    Vec *source, *output;
    s32 insideRegion;
    if (!nodeGetVertexChunkView(node, &view)) return 2;
    for (vertexIndex = 0; (s32)vertexIndex < view.count; ++vertexIndex) {
        if (deformation->vertexDistances != 0) {
            distance = deformation->vertexDistances[vertexIndex];
            insideRegion = 1;
            if (distance < deformation->minimumDistance || distance > deformation->maximumDistance) insideRegion = 0;
            source = deformation->restPositions;
            if (source != 0) {
                if (deformation->minimumY != deformation->maximumY &&
                    (deformation->minimumY > source[vertexIndex].y || deformation->maximumY < source[vertexIndex].y)) insideRegion = 0;
                if (deformation->maximumX != deformation->maximumZ) {
                    axisDistance = deformation->center.x - source[vertexIndex].x;
                    if (axisDistance < 0.0f) axisDistance *= -1.0f;
                    if (axisDistance > deformation->maximumX) insideRegion = 0;
                    axisDistance = deformation->center.z - source[vertexIndex].z;
                    if (axisDistance < 0.0f) axisDistance *= -1.0f;
                    if (axisDistance > deformation->maximumZ) insideRegion = 0;
                }
            }
            if (insideRegion) {
                if (deformation->falloff > 0.0f) {
                    falloffFactor = (deformation->maximumDistance - distance) /
                             (deformation->maximumDistance * deformation->falloff);
                    if (falloffFactor >= lbl_8034C758) falloffFactor = lbl_8034C758;
                } else if (deformation->falloff < 0.0f) {
                    /* The negative branch makes -falloff the exact fabs result. */
                    falloffFactor = distance / (deformation->maximumDistance * -deformation->falloff);
                    if (falloffFactor >= lbl_8034C758) falloffFactor = lbl_8034C758;
                } else falloffFactor = lbl_8034C758;
                phase = (distance + frame) * deformation->frequency;
                phase = lbl_8034C75C * phase;
                wave = njSin((s32)phase);
                source = deformation->restPositions;
                if (source == 0) return 2;
                switch (deformation->axis) {
                default:
                    x = source[vertexIndex].x;
                    y = (falloffFactor * (wave * deformation->amplitude)) + source[vertexIndex].y;
                    z = source[vertexIndex].z;
                    break;
                case 1:
                    y = source[vertexIndex].y;
                    x = (falloffFactor * (wave * deformation->amplitude)) + source[vertexIndex].x;
                    z = source[vertexIndex].z;
                    break;
                case 2:
                    x = source[vertexIndex].x;
                    z = (falloffFactor * (wave * deformation->amplitude)) + source[vertexIndex].z;
                    y = source[vertexIndex].y;
                    break;
                }
                output = (Vec *)(view.values + lbl_802F9360[(u8)view.type - 0x20] * vertexIndex);
                output->x = x;
                output->y = y;
                output->z = z;
            } else {
                if (source == 0) return 2;
                x = source[vertexIndex].x;
                y = source[vertexIndex].y;
                z = source[vertexIndex].z;
                output = (Vec *)(view.values + lbl_802F9360[(u8)view.type - 0x20] * vertexIndex);
                output->x = x;
                output->y = y;
                output->z = z;
            }
        }
    }
    GXInvalidateVtxCache();
    return 0;
}

s32 nodeGetVertexPosition(Vec *output, Node *node, s16 index)
{
    VertexView view;
    f32 *values;
    Vec *source;
    if (!nodeGetVertexChunkView(node, &view)) return 0;
    if (view.count <= index) return 0;
    values = view.values;
    values += lbl_802F9360[(u8)view.type - 0x20] * index;
    source = (Vec *)values;
    output->x = source->x;
    output->y = source->y;
    output->z = source->z;
    return 1;
}

s32 nodeGetVertexChunkView(Node *node, VertexView *view)
{
    s16 *cursor;
    u16 type;
    if (node->model == 0) return 0;
    for (type = 0x20; type < 0x38; ++type) {
        if (nodeFindModelChunk((u8)type, node, &cursor)) type = 0x39;
    }
    if (type == 0x38) return 0;
    view->length = *cursor++;
    view->type = *cursor++;
    view->count = *cursor++;
    view->values = (f32 *)++cursor;
    return 1;
}

/* 80230280 remains a declaration: its existing-position path uses incoming
 * r19/r31 and an untouched stack pointer; the single semantic retry did not
 * establish a complete caller-domain interpretation. */

/* NON_MATCHING: deformComputeVertexDistances - pass 1: caller-proven existing-buffer no-op replaces the physical live-ins; typed header scan and scalar distance loop change allocation. */
/* [V] The only DOL calls are 8000E174 and 8007E594. Both have the allocated
 * task-state pointer in r31. On the existing-distance branch, 802307CC compares
 * unsigned counter zero with that full signed word, which is negative for the
 * arena-backed state. The loop never runs: incoming r28 and stack 8(r1) do not
 * affect any output. No implicit register argument is part of the C interface.
 * See ignored m2c/model_effect_utils/retry/proof.md for the caller/heap chain. */














/* [V] The original body is exactly blr; this is its complete void behavior. */








/* 8023109C remains external: its first-record sentinel path returns incoming
 * r27, which its sole caller stores and later uses as a material selector. */










