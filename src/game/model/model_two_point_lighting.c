#include "game/model/model_two_point_lighting.h"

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
typedef struct modelLitVertexChunkView { u32 vertexCount; Vertex *sourceVertices, *transformedVertices; } modelLitVertexChunkView;
extern modelLitVertexChunkView lbl_80316930;
typedef struct modelAmbientLightingView {
    u8 unknown0[0x54];
    s32 ambientEnabled;
    u8 unknown58[0x14];
    Vec ambientColor;
} modelAmbientLightingView;
extern modelAmbientLightingView lbl_8030E830;
typedef struct modelGxLightObject { u32 opaque[16]; } modelGxLightObject;
extern modelGxLightObject lbl_803168B0[2];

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
extern void GXInitLightColor(modelGxLightObject *, Color *);
extern void GXInitLightPos(modelGxLightObject *, f32, f32, f32);
extern void GXInitLightSpot(modelGxLightObject *, f32, u32);
extern void GXInitLightDistAttn(modelGxLightObject *, f32, f32, u32);
extern void GXGetLightAttnK(modelGxLightObject *, f32 *, f32 *, f32 *);
extern void GXInitLightAttnK(modelGxLightObject *, f32, f32, f32);
extern void GXLoadLightObjImm(modelGxLightObject *, u32);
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














/* [V] The original body is exactly blr; this is its complete void behavior. */








/* 8023109C remains external: its first-record sentinel path returns incoming
 * r27, which its sole caller stores and later uses as a material selector. */

/* NON_MATCHING: modelDrawTwoPointLitPolygonChunks - pass 1: typed color/vector temporaries and structured dispatch change registers; complete GX/texture/material argument ABIs reviewed. */
void modelDrawTwoPointLitPolygonChunks(s16 *polygonChunks, u8 vertexChunkType, Vertex *vertices, s32 transparentPass)
{
    Color materialColor = lbl_8034C76C, ambientColor = lbl_8034D480;
    Vec fixedNormal;
    s16 chunkHeader, chunkType, textureIdAndFlags, materialLengthHalfwords, stripDescriptor;
    u16 stripLengthHalfwords;
    njPushMatrixEx();
    fn_80286EE8();
    fn_8028B498();
    njInvertMatrix(0);
    fn_802928F4(&lbl_802F93E8, &fixedNormal);
    njPopMatrixEx();
    while ((chunkHeader = *polygonChunks++) != 0xFF) {
        chunkType = (u8)chunkHeader;
        if (chunkType < 8) {
            switch (chunkType) {
            case 1:
                fn_8029D010(chunkHeader);
                break;
            case 4:
                goto commandEnd;
            }
        } else if (chunkType < 0x10) {
            textureIdAndFlags = *polygonChunks++;
            fn_8029D0F4(chunkHeader, textureIdAndFlags);
            if (*polygonChunks & 0x18) polygonChunks += 8;
        } else if (chunkType < 0x40) {
            materialLengthHalfwords = *polygonChunks++;
            fn_8029D698(chunkHeader, polygonChunks, &materialColor, &ambientColor, 0);
            polygonChunks += materialLengthHalfwords;
        } else {
            stripDescriptor = polygonChunks[1];
            stripLengthHalfwords = (u16)polygonChunks[0];
            polygonChunks += 2;
            if ((!(chunkHeader & 0x800) && transparentPass == 0) || ((chunkHeader & 0x800) && transparentPass == 1)) {
                fn_802A8F40(1);
                if (vertexChunkType == 0x2A && chunkType == 0x41) {
                    GXSetNumChans(2);
                    GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
                    GXSetChanCtrl(1, 1, 0, 0, 0xC0, 2, 2);
                    GXSetChanCtrl(3, 1, 0, 0, 0xC0, 2, 1);
                    gxSetChanMaterialAndScaledAmbient(&materialColor, &ambientColor);
                    modelSetupTwoPointLitTev(transparentPass);
                    drawTriStripsFixedNormal(polygonChunks, vertices, (u32)(s32)stripDescriptor, &fixedNormal);
                }
            }
            polygonChunks += (s32)stripLengthHalfwords - 1;
        }
    }
commandEnd:
    return;
}

/* NON_MATCHING: drawTriStripsFixedNormal - pass 1: typed volatile FIFO writes change scheduling; exact f32/word/halfword widths and zero-count wrapping do-loops retained. */
void drawTriStripsFixedNormal(s16 *stripCommands, Vertex *vertices, u32 stripDescriptor, Vec *fixedNormal)
{
    u32 stripCount = stripDescriptor & 0x3FFF;
    u32 userHalfwordsPerVertex = (stripDescriptor >> 14) & 3;
    u32 submittedVertexCount = 0;
    s16 remainingVertices;
    u32 texCoordIndex;
    s32 cullFrontFaces;
    Vertex *vertex;
    f32 positionX, positionY, positionZ, normalX, normalY, normalZ;
    u32 vertexColor;
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(10, 1);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 3);
    GXSetVtxAttrFmt(7, 9, 1, 4, 0);
    GXSetVtxAttrFmt(7, 10, 0, 4, 0);
    GXSetVtxAttrFmt(7, 11, 1, 5, 0);
    GXSetVtxAttrFmt(7, 13, 1, 3, 8);
    do {
        remainingVertices = *stripCommands++;
        if (remainingVertices < 0) { cullFrontFaces = lbl_80347884; remainingVertices = (s16)-remainingVertices; }
        else cullFrontFaces = lbl_80347884 == 0;
        if (cullFrontFaces) GXSetCullMode(1);
        else GXSetCullMode(2);
        submittedVertexCount += (u32)(s32)remainingVertices;
        GXSetArray(13, stripCommands + 1, 6);
#ifdef PORT_GUEST
        {
            extern s16 *port_fixed_strip(s16 *, Vertex *, Vec *, u32, u32);
            s16 *next = port_fixed_strip(stripCommands, vertices, fixedNormal, (u16)remainingVertices,
                                         userHalfwordsPerVertex);
            if (next) {
                stripCommands = next;
                --stripCount;
                continue;
            }
        }
#endif
        GXBegin(0x98, 7, (u16)remainingVertices);
        texCoordIndex = 0;
        do {
            vertex = vertices + *stripCommands++;
            stripCommands += userHalfwordsPerVertex + 2;
            remainingVertices = (s16)(remainingVertices - 1);
            positionX = vertex->position.x; positionY = vertex->position.y; positionZ = vertex->position.z;
            vertexColor = vertex->color;
            *(volatile f32 *)0xCC008000 = positionX;
            *(volatile f32 *)0xCC008000 = positionY;
            *(volatile f32 *)0xCC008000 = positionZ;
            normalZ = fixedNormal->z; normalY = fixedNormal->y; normalX = fixedNormal->x;
            *(volatile f32 *)0xCC008000 = normalX;
            *(volatile f32 *)0xCC008000 = normalY;
            *(volatile f32 *)0xCC008000 = normalZ;
            *(volatile u32 *)0xCC008000 = vertexColor;
            *(volatile u16 *)0xCC008000 = (u16)texCoordIndex;
            ++texCoordIndex;
        } while (remainingVertices != 0);
        --stripCount;
    } while (stripCount != 0);
    lbl_80347EF0 += submittedVertexCount;
}

/* NON_MATCHING: gxSetChanMaterialAndScaledAmbient - Quantized byte conversion restored; color temporaries and register allocation still differ. */
void gxSetChanMaterialAndScaledAmbient(Color *materialColor, register Color *ambientColor)
{
    Color channel0Color, channel1Color, scaledAmbientColor;
    register f32 ambientRed, ambientGreen, ambientBlue;
    u8 quantizedR[4], quantizedG[4], quantizedB[4];
    register u8 *quantizedComponent;
    channel0Color = *materialColor;
    GXSetChanMatColor(4, &channel0Color);
    channel1Color = *materialColor;
    GXSetChanMatColor(5, &channel1Color);
    if (lbl_8030E830.ambientEnabled == 1) {
        asm { psq_l ambientRed, 0(ambientColor), 1, 2 }
        asm { psq_l ambientGreen, 1(ambientColor), 1, 2 }
        asm { psq_l ambientBlue, 2(ambientColor), 1, 2 }
        ambientRed *= lbl_8030E830.ambientColor.x;
        ambientGreen *= lbl_8030E830.ambientColor.y;
        ambientBlue *= lbl_8030E830.ambientColor.z;
        if (ambientRed > lbl_8034C774) ambientRed = lbl_8034C774;
        if (ambientGreen > lbl_8034C774) ambientGreen = lbl_8034C774;
        if (ambientBlue > lbl_8034C774) ambientBlue = lbl_8034C774;
        quantizedComponent = quantizedR;
        asm { psq_st ambientRed, 0(quantizedComponent), 1, 2 }
        scaledAmbientColor.r = quantizedR[0];
        quantizedComponent = quantizedG;
        asm { psq_st ambientGreen, 0(quantizedComponent), 1, 2 }
        scaledAmbientColor.g = quantizedG[0];
        quantizedComponent = quantizedB;
        asm { psq_st ambientBlue, 0(quantizedComponent), 1, 2 }
        scaledAmbientColor.b = quantizedB[0];
    } else scaledAmbientColor.r = scaledAmbientColor.g = scaledAmbientColor.b = 0;
    scaledAmbientColor.a = 0;
    channel0Color = scaledAmbientColor;
    GXSetChanAmbColor(4, &channel0Color);
    channel1Color = scaledAmbientColor;
    GXSetChanAmbColor(5, &channel1Color);
}

void modelSetupTwoPointLitTev(s32 transparentPass)
{
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTevStages(2);
    GXSetTevOrder(0, 0, 0, 5);
    GXSetTevKColorSel(0, 0);
    GXSetTevColorIn(0, 15, 14, 8, 15);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 4, 5, 7);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetTevOrder(1, 255, 255, 4);
    GXSetTevColorIn(1, 15, 0, 10, 15);
    GXSetTevColorOp(1, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(1, 7, 0, 5, 7);
    GXSetTevAlphaOp(1, 0, 0, 0, 1, 0);
    if (transparentPass == 1) {
        GXSetZCompLoc(0);
        GXSetAlphaCompare(4, 0, 0, 7, 0);
        return;
    }
    GXSetZCompLoc(1);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
}

/* NON_MATCHING: lightSetupTwoPointLights - pass 1: typed light objects/color temporaries change allocation; all light arguments, attenuation divisions and IDs reviewed. */
void lightSetupTwoPointLights(void)
{
    Color firstLightColor = lbl_8034C768, secondLightColor = lbl_8034C768, lightColorCopy;
    f32 constantAttenuation, linearAttenuation, quadraticAttenuation;
    modelGxLightObject *secondLight;
    lightColorCopy = firstLightColor;
    GXInitLightColor(&lbl_803168B0[0], &lightColorCopy);
    GXInitLightPos(&lbl_803168B0[0], lbl_8034C770, lbl_8034C770, lbl_802F93C8[0]);
    GXInitLightSpot(&lbl_803168B0[0], lbl_8034C770, 0);
    GXInitLightDistAttn(&lbl_803168B0[0], lbl_802F93C8[1], lbl_802F93C8[2], 3);
    GXGetLightAttnK(&lbl_803168B0[0], &constantAttenuation, &linearAttenuation, &quadraticAttenuation);
    constantAttenuation /= lbl_802F93C8[3];
    linearAttenuation /= lbl_802F93C8[3];
    quadraticAttenuation /= lbl_802F93C8[3];
    GXInitLightAttnK(&lbl_803168B0[0], constantAttenuation, linearAttenuation, quadraticAttenuation);
    GXLoadLightObjImm(&lbl_803168B0[0], 0x80);
    secondLight = &lbl_803168B0[1];
    lightColorCopy = secondLightColor;
    GXInitLightColor(secondLight, &lightColorCopy);
    GXInitLightPos(secondLight, lbl_8034C770, lbl_8034C770, lbl_802F93C8[4]);
    GXInitLightSpot(secondLight, lbl_8034C770, 0);
    GXInitLightDistAttn(secondLight, lbl_802F93C8[5], lbl_802F93C8[6], 3);
    GXGetLightAttnK(secondLight, &constantAttenuation, &linearAttenuation, &quadraticAttenuation);
    constantAttenuation /= lbl_802F93C8[7];
    linearAttenuation /= lbl_802F93C8[7];
    quadraticAttenuation /= lbl_802F93C8[7];
    GXInitLightAttnK(secondLight, constantAttenuation, linearAttenuation, quadraticAttenuation);
    GXLoadLightObjImm(secondLight, 0x40);
}
