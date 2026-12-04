#ifndef GAME_MODEL_MODEL_EFFECT_UTILS_H
#define GAME_MODEL_MODEL_EFFECT_UTILS_H

#include "types.h"

/* [V] Layouts checked against loads/stores in 8022DFFC-802319E0.
 * [I] Field names describe their use, not recovered original identifiers. */
typedef struct ModelChunkVector { f32 x, y, z; } ModelChunkVector;
typedef struct DampedOscillator {
    f32 damping, frequency, initialPosition, initialVelocity, timeStep;
} DampedOscillator;
typedef struct ModelChunkStreams {
    s16 *vertices;
    s16 *commands;
} ModelChunkStreams;
typedef struct ModelChunkNode {
    u32 flags;
    ModelChunkStreams *model;
    ModelChunkVector position;
    s32 rotation[3];
    ModelChunkVector scale;
    struct ModelChunkNode *child, *sibling;
} ModelChunkNode;
typedef union ModelChunkInput {
    ModelChunkNode node;
    struct {
        u32 signature, size;
        ModelChunkNode node;
    } wrapped;
} ModelChunkInput;
typedef struct ModelVertexChunkView {
    s16 type, count, length;
    u16 reserved;
    f32 *values;
} ModelVertexChunkView;
typedef struct ModelWaveDeformation {
    ModelChunkVector center;
    f32 frequency, amplitude;
    f32 *vertexDistances;
    f32 minimumDistance, maximumDistance;
    ModelChunkVector *restPositions;
    s8 distanceMode, axis;
    u8 unknown26[6];
    f32 falloff, minimumY, maximumY, maximumX, maximumZ;
} ModelWaveDeformation;
typedef struct ModelUvDelta { s16 u, v; } ModelUvDelta;
typedef struct ModelLitVertex {
    ModelChunkVector position, normal;
    u32 color;
} ModelLitVertex;
typedef struct ModelChunkMesh {
    u32 *vertices;
    s16 *commands;
    ModelChunkVector center;
    f32 radius;
} ModelChunkMesh;
typedef struct ModelRgbaColor { u8 r, g, b, a; } ModelRgbaColor;
typedef struct ModelMaterialChunk {
    u16 type, length;
    u32 words[3];
} ModelMaterialChunk;

u32 oscillatorCountSettleSteps(DampedOscillator *);
s32 oscillatorStep(DampedOscillator *, s32, f32 *, f32 *, f32 *, f32 *);
void oscillatorSampleDampedDisplacement(DampedOscillator *, s32, f32 *);
u32 nodeAccessMaterialColors(ModelChunkNode *, u32 *, u8, s8);
void nodeReplaceMaterialColors(ModelChunkNode *, u32, u32, s8, u8, u8);
s32 modelFindChunk(u8, ModelChunkNode *, s16 **, s16 **, s8, u8, u8);
void modelSetTextureWrapFlags(ModelChunkInput *, u32);
void nodeTreeSetTextureWrapFlags(ModelChunkNode *, u32);
void nodeSetTextureWrapFlags(ModelChunkNode *, u32);
void modelSetTextureFilterBit(ModelChunkInput *);
void modelSetMaterialColor(ModelChunkInput *, u32, u8);
void modelApplyMaterialColor(ModelChunkInput *, u32, u8);
void nodeTreeSetMaterialColor(ModelChunkNode *, u32, u8);
void nodeSetMaterialColor(ModelChunkNode *, u32, u8);
void nodeModifyStripFlags(ModelChunkNode *, u32, u8);
void modelUpdateTextureWordBits(ModelChunkInput *, u32);
void nodeTreeUpdateTextureWordBits(ModelChunkNode *, u32);
void nodeUpdateTextureWordBits(ModelChunkNode *, u32);
s32 deformApplySineWaveToVertices(ModelChunkNode *, ModelWaveDeformation *, f32);
s32 nodeGetVertexPosition(ModelChunkVector *, ModelChunkNode *, s16);
s32 nodeGetVertexChunkView(ModelChunkNode *, ModelVertexChunkView *);
s32 deformCaptureRestPositions(ModelChunkNode *, ModelWaveDeformation *);
s32 deformComputeVertexDistances(ModelChunkNode *, ModelWaveDeformation *);
s16 *modelApplyStripUvScroll(ModelChunkInput *, ModelUvDelta *, s16 *);
s16 *modelScrollStripUv(ModelChunkInput *, ModelUvDelta *, s16 *);
void uvScrollStripCommand(s16 *, ModelUvDelta *);
s32 modelFindNthChunkByType(u8, ModelChunkNode *, s16 **, u16);
s32 nodeFindModelChunk(u8, ModelChunkNode *, s16 **);
s32 deformationIsPointInRegion(ModelWaveDeformation *, u16, f32);
void fn_80230F24(void);
void mainFreeSpriteCommands(void);
void mainInitPartyAndSprites(void);
void modelDrawTwoPointLitTree(ModelChunkNode *);
s32 modelDrawTwoPointLitCallback(ModelChunkMesh *);
s32 modelTransformTwoPointLitVertexChunks(u32 *, ModelLitVertex *);
void modelDrawTwoPointLitPolygonChunks(s16 *, u8, ModelLitVertex *, s32);
void drawTriStripsFixedNormal(s16 *, ModelLitVertex *, u32, ModelChunkVector *);
void gxSetChanMaterialAndScaledAmbient(ModelRgbaColor *, ModelRgbaColor *);
void modelSetupTwoPointLitTev(s32);
void lightSetupTwoPointLights(void);

#endif
