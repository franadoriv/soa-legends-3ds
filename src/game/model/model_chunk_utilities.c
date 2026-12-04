#include "game/model/model_chunk_utilities.h"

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

/* [V] Masked-invalid fctiwz results (PowerPC Programming Environments,
 * Table 3-12): positive overflow -> INT_MAX; negative overflow/NaN -> INT_MIN.
 * Decode the f32 input so no out-of-range C conversion is evaluated. */
static s32 truncateWord(f32 value)
{
    union { f32 value; u32 bits; } input;
    u32 exponent, magnitude;
    input.value = value;
    exponent = (input.bits >> 23) & 255;
    if (exponent < 127) return 0;
    if (exponent >= 158) {
        if ((input.bits >> 31) != 0 ||
            (exponent == 255 && (input.bits & 0x7FFFFF) != 0))
            return (s32)0x80000000U;
        return 0x7FFFFFFF;
    }
    magnitude = (input.bits & 0x7FFFFF) | 0x800000;
    if (exponent < 150) magnitude >>= 150 - exponent;
    else magnitude <<= exponent - 150;
    if (input.bits >> 31) magnitude = 0U - magnitude;
    return (s32)magnitude;
}

/* [V] Startup fixes GQR2 to unscaled u8 (801DC65C-801DC688).
 * Gekko manual 2.3.4.3: truncate/saturate, either-sign NaN -> 255. */
static u8 quantizeByte(f32 value)
{
    union { f32 value; u32 bits; } input;
    u32 exponent;
    input.value = value;
    if ((input.bits & 0x7FFFFFFF) > 0x7F800000) return 255;
    if (input.bits >> 31) return 0;
    exponent = (input.bits >> 23) & 255;
    if (exponent < 127) return 0;
    if (exponent >= 135) return 255;
    return ((input.bits & 0x7FFFFF) | 0x800000) >> (150 - exponent);
}

static inline u32 *materialWord(Material *chunk, u8 type, u8 mode)
{
    switch (mode) {
    case 0:
        switch (type) {
        case 0x11: case 0x13: case 0x15: case 0x17: return &chunk->words[0];
        }
        break;
    case 1:
        switch (type) {
        case 0x12: case 0x16: return &chunk->words[0];
        case 0x13: case 0x17: return &chunk->words[1];
        }
        break;
    case 2:
        switch (type) {
        case 0x14: return &chunk->words[0];
        case 0x15: case 0x16: return &chunk->words[1];
        case 0x17: return &chunk->words[2];
        }
        break;
    }
    return 0;
}

#pragma dont_inline on







#pragma dont_inline reset





#pragma dont_inline on





#pragma dont_inline reset





#pragma dont_inline on






#pragma dont_inline reset





#pragma dont_inline on





#pragma dont_inline reset





#pragma dont_inline on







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
s32 deformComputeVertexDistances(Node *node, Deformation *deformation)
{
    s16 *vertexHeader;
    f32 *vertexValues;
    u16 chunkType, vertexIndex;
    s16 vertexType, vertexCount;
    f32 x, y, z, offsetX, offsetY, offsetZ, squaredDistance;

    if (node->model == 0) return 0;
    if (deformation->vertexDistances != 0) return 1;
    for (chunkType = 0x20; chunkType < 0x38; ++chunkType) {
        if (nodeFindModelChunk((u8)chunkType, node, &vertexHeader)) chunkType = 0x39;
    }
    if (chunkType == 0x38) return 0;
    ++vertexHeader;
    vertexType = *vertexHeader++;
    vertexCount = *vertexHeader++;
    vertexValues = (f32 *)(vertexHeader + 1);
    deformation->vertexDistances = fn_801E1C7C((u32)(s32)vertexCount * 4U);
    if (deformation->vertexDistances == 0) return 0;
    for (vertexIndex = 0; (s32)vertexIndex < vertexCount; ++vertexIndex) {
        x = vertexValues[0];
        y = vertexValues[1];
        z = vertexValues[2];
        vertexValues += lbl_802F9360[(u8)vertexType - 0x20];
        switch (deformation->distanceMode) {
        case 1:
            deformation->center.z = z;
            deformation->center.y = y;
            break;
        case 2:
            deformation->center.x = x;
            deformation->center.y = y;
            break;
        case 3:
            deformation->center.x = x;
            deformation->center.z = z;
            break;
        case 4:
            break;
        default:
            deformation->center.y = y;
            break;
        }
        offsetY = y - deformation->center.y;
        offsetX = x - deformation->center.x;
        offsetZ = z - deformation->center.z;
        squaredDistance = offsetY * offsetY;
        squaredDistance = offsetX * offsetX + squaredDistance;
        squaredDistance = offsetZ * offsetZ + squaredDistance;
        deformation->vertexDistances[vertexIndex] = fn_80291A5C(squaredDistance);
    }
    return 1;
}

s16 *modelApplyStripUvScroll(Input *modelInput, ModelUvDelta *uvDelta, s16 *stripChunk)
{
    return modelScrollStripUv(modelInput, uvDelta, stripChunk);
}

/* NON_MATCHING: modelScrollStripUv - pass 1: typed envelope and command pointers change locals; alternate-signature early return and all skipped primitive IDs reviewed. */
s16 *modelScrollStripUv(Input *modelInput, ModelUvDelta *uvDelta, s16 *stripChunk)
{
    Node *node = &modelInput->node;
    s16 *foundChunk;
    u16 chunkType;
    if (strncmp((const char *)modelInput, lbl_8034C750, 4) == 0) node = &modelInput->wrapped.node;
    else if (strncmp((const char *)modelInput, lbl_8034C760, 4) == 0) return stripChunk;
    foundChunk = stripChunk;
    if (stripChunk == 0) {
        for (chunkType = 0x40; chunkType < 0xFF; ++chunkType) {
            if (chunkType == 0x40 || chunkType == 0x43 || chunkType == 0x46) continue;
            if (nodeFindModelChunk((u8)chunkType, node, &foundChunk)) chunkType = 0x100;
        }
        if (chunkType == 0xFF) return 0;
    }
    uvScrollStripCommand(foundChunk, uvDelta);
    if (stripChunk == 0) return foundChunk;
    return stripChunk;
}

/* NON_MATCHING: uvScrollStripCommand - UV dispatch switches restored; register allocation, count negation and extra-stride extension differ. */
void uvScrollStripCommand(s16 *stripChunk, ModelUvDelta *uvDelta)
{
    s16 *stripData = stripChunk + 3, *vertexEntry = stripData;
    u8 chunkType = (u8)stripChunk[0];
    s16 stripDescriptor = stripChunk[2];
    s16 stripCount = stripDescriptor & 0x3FFF, stripsRemaining = stripCount;
    u8 userWordsPerTriangle = (u8)(stripDescriptor >> 14);
    s8 wrapDirectionU = 0, wrapDirectionV = 0;
    s16 stripVertexCount, vertexIndex, deltaComponent;
    switch (chunkType) {
    case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
        while (stripsRemaining != 0) {
            stripVertexCount = *vertexEntry++;
            if (stripVertexCount < 0) stripVertexCount = (s16)-stripVertexCount;
            for (vertexIndex = 0; vertexIndex < stripVertexCount; ++vertexIndex) {
                vertexEntry[1] = (s16)(vertexEntry[1] + uvDelta->u);
                deltaComponent = uvDelta->u;
                if (deltaComponent > 0 && vertexEntry[1] >= 0x200) wrapDirectionU = -1;
                else if (deltaComponent < 0 && vertexEntry[1] <= -0x200) wrapDirectionU = 1;
                vertexEntry[2] = (s16)(vertexEntry[2] + uvDelta->v);
                deltaComponent = uvDelta->v;
                if (deltaComponent > 0 && vertexEntry[2] >= 0x200) wrapDirectionV = -1;
                else if (deltaComponent < 0 && vertexEntry[2] <= -0x200) wrapDirectionV = 1;
                vertexEntry += 3;
                switch (chunkType) {
                case 0x44: case 0x45:
                    vertexEntry += 3;
                    break;
                case 0x47: case 0x48:
                    vertexEntry += 2;
                    break;
                }
                if (vertexIndex >= 2) vertexEntry += userWordsPerTriangle;
            }
            --stripsRemaining;
        }
    }
    if (wrapDirectionU != 0 || wrapDirectionV != 0) {
        vertexEntry = stripData;
        switch (chunkType) {
        case 0x41: case 0x42: case 0x44: case 0x45: case 0x47: case 0x48:
            while (stripCount != 0) {
                stripVertexCount = *vertexEntry++;
                if (stripVertexCount < 0) stripVertexCount = (s16)-stripVertexCount;
                for (vertexIndex = 0; vertexIndex < stripVertexCount; ++vertexIndex) {
                    vertexEntry[1] = (s16)(vertexEntry[1] + wrapDirectionU * 512);
                    vertexEntry[2] = (s16)(vertexEntry[2] + wrapDirectionV * 512);
                    vertexEntry += 3;
                    switch (chunkType) {
                    case 0x44: case 0x45:
                        vertexEntry += 3;
                        break;
                    case 0x47: case 0x48:
                        vertexEntry += 2;
                        break;
                    }
                    if (vertexIndex >= 2) vertexEntry += userWordsPerTriangle;
                }
                --stripCount;
            }
        }
    }
    DCStoreRange(stripData, (u32)vertexEntry - (u32)stripData);
    GXInvalidateVtxCache();
}

/* NON_MATCHING: modelFindNthChunkByType - pass 1: structured packed-stream scan changes registers; unsigned occurrence wrap, short headers and untouched null-stream output reviewed. */
s32 modelFindNthChunkByType(u8 chunkType, Node *node, s16 **foundChunk, u16 occurrence)
{
    u16 *chunkCursor;
    u16 chunkHeader, payloadLength, halfwordsRemaining;
    u8 halfwordsPerUnit = 1;
    s32 isVertexChunk;
    if (node->model == 0) { *foundChunk = 0; return 0; }
    if (chunkType >= 0x20 && chunkType < 0x38) {
        chunkCursor = (u16 *)node->model->vertices;
        halfwordsPerUnit = 2;
        isVertexChunk = 1;
    } else { chunkCursor = (u16 *)node->model->commands; isVertexChunk = 0; }
    if (chunkCursor == 0) return 0;
    chunkHeader = isVertexChunk ? chunkCursor[1] : chunkCursor[0];
    while ((u8)chunkHeader != 0xFF) {
        if (isVertexChunk) { payloadLength = chunkCursor[0]; chunkHeader = chunkCursor[1]; }
        else { chunkHeader = chunkCursor[0]; payloadLength = chunkCursor[1]; }
        chunkCursor += 2;
        if ((u8)chunkHeader == chunkType && --occurrence == 0) {
            *foundChunk = (s16 *)(chunkCursor - 2);
            return 1;
        }
        if (halfwordsPerUnit > 1) return 0;
        if ((u8)chunkHeader < 8) --chunkCursor;
        else if ((u8)chunkHeader >= 0x10) {
            halfwordsRemaining = payloadLength * halfwordsPerUnit;
            while (halfwordsRemaining != 0) { ++chunkCursor; --halfwordsRemaining; }
        }
    }
    *foundChunk = 0;
    return 0;
}

/* NON_MATCHING: nodeFindModelChunk - pass 1: typed packed-stream scan changes registers; signed loads, low-byte sentinel and vertex-only first-record behavior reviewed. */
s32 nodeFindModelChunk(u8 chunkType, Node *node, s16 **foundChunk)
{
    s16 *chunkCursor;
    s16 chunkHeader;
    u16 payloadLength, halfwordsRemaining;
    u8 halfwordsPerUnit = 1;
    s32 isVertexChunk;
    if (node->model == 0) { *foundChunk = 0; return 0; }
    if (chunkType >= 0x20 && chunkType < 0x38) {
        chunkCursor = node->model->vertices;
        halfwordsPerUnit = 2;
        isVertexChunk = 1;
    } else { chunkCursor = node->model->commands; isVertexChunk = 0; }
    if (chunkCursor == 0) return 0;
    chunkHeader = isVertexChunk ? chunkCursor[1] : chunkCursor[0];
    while ((u8)chunkHeader != 0xFF) {
        if (isVertexChunk) { payloadLength = chunkCursor[0]; chunkHeader = chunkCursor[1]; }
        else { chunkHeader = chunkCursor[0]; payloadLength = chunkCursor[1]; }
        chunkCursor += 2;
        if ((u8)chunkHeader == chunkType) { *foundChunk = chunkCursor - 2; return 1; }
        if (halfwordsPerUnit > 1) return 0;
        if ((u8)chunkHeader < 8) --chunkCursor;
        else if ((u8)chunkHeader >= 0x10) {
            halfwordsRemaining = payloadLength * halfwordsPerUnit;
            while (halfwordsRemaining != 0) { ++chunkCursor; --halfwordsRemaining; }
        }
    }
    *foundChunk = 0;
    return 0;
}

/* NON_MATCHING: deformationIsPointInRegion - pass 2: permuter and two source probes fixed allocation and multiply operands; two zero-literal pool relocations remain. Ordered tests preserve unordered-inclusive branch skips. */
s32 deformationIsPointInRegion(Deformation *deformation, u16 vertexIndex, f32 vertexDistance)
{
    f32 axisDistance;
    Vec *positions;
    s32 isInside = 1;
    if (vertexDistance < deformation->minimumDistance || vertexDistance > deformation->maximumDistance) isInside = 0;
    positions = deformation->restPositions;
    if (positions != 0) {
        if (deformation->minimumY != deformation->maximumY &&
            (deformation->minimumY > positions[vertexIndex].y || deformation->maximumY < positions[vertexIndex].y)) isInside = 0;
        if (deformation->maximumX != deformation->maximumZ) {
            axisDistance = deformation->center.x - positions[vertexIndex].x;
            if (axisDistance < 0.0f) axisDistance = lbl_8034C73C * axisDistance;
            if (axisDistance > deformation->maximumX) isInside = 0;
            axisDistance = deformation->center.z - positions[vertexIndex].z;
            if (axisDistance < 0.0f) axisDistance = lbl_8034C73C * axisDistance;
            if (axisDistance > deformation->maximumZ) isInside = 0;
        }
    }
    return isInside;
}

/* [V] The original body is exactly blr; this is its complete void behavior. */
void fn_80230F24(void) {}
void mainFreeSpriteCommands(void) { spriteFreeCommandPool(); }
void mainInitPartyAndSprites(void) { partyInitNewGameState(); spriteInitCommandPool(); }

void modelDrawTwoPointLitTree(Node *rootNode)
{
    lightSetupTwoPointLights();
    lbl_80347884 = 0;
    fn_80288DE4(rootNode, modelDrawTwoPointLitCallback);
    lbl_80347884 = 1;
    fn_80288DE4(rootNode, modelDrawTwoPointLitCallback);
    fn_80296F28();
}

/* NON_MATCHING: modelDrawTwoPointLitCallback - pass 1: typed callback descriptor changes allocation; cull input, material return consumer and mode-specific drawing reviewed. */
s32 modelDrawTwoPointLitCallback(ModelChunkMesh *model)
{
    s16 *polygonCommands;
    s32 drawMode;
    if (model->radius > lbl_8034C770 && fn_80288C68(model)) return -1;
    if (model->vertices != 0) lbl_80347880 = modelTransformTwoPointLitVertexChunks(model->vertices, lbl_80347EFC);
    polygonCommands = model->commands;
    if (polygonCommands != 0) {
        fn_8029CA58();
        drawMode = fn_802A8ADC();
        if (drawMode == 2) modelDrawTwoPointLitPolygonChunks(polygonCommands, (u8)lbl_80347880, lbl_80316930.data, 0);
        else if (drawMode >= 3 && drawMode < 5) modelDrawTwoPointLitPolygonChunks(polygonCommands, (u8)lbl_80347880, lbl_80316930.data, 1);
    }
    return 0;
}

/* 8023109C remains external: its first-record sentinel path returns incoming
 * r27, which its sole caller stores and later uses as a material selector. */










