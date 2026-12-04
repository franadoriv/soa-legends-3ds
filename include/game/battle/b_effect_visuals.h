#ifndef GAME_BATTLE_B_EFFECT_VISUALS_H
#define GAME_BATTLE_B_EFFECT_VISUALS_H

#include "game/task.h"

/* [V] Layouts checked against this unit's loads/stores and aggregate-copy extents.
 * [I] Offset names retain the unidentified source-level types. */
typedef struct bEffectVector3 { f32 x, y, z; } bEffectVector3;
typedef struct bEffectModelBase {
    void *model, *unk4, *textures, *motion, *resource;
    s16 nodeCount, motionIndex, unk18, unk1A;
    bEffectVector3 position;
    s32 rotationX, rotationY, rotationZ;
    bEffectVector3 scale;
    void *unk40;
    u8 drawFlags, unk45[3];
    void *unk48;
} bEffectModelBase;
typedef struct bEffectRequestHeader {
    s16 unk0, unk2;
    s32 unk4, fileId, unkC;
} bEffectRequestHeader;
typedef struct bEffectVisualCopyHeader {
    bEffectRequestHeader request;
    u32 flags;
} bEffectVisualCopyHeader;
typedef struct bEffectVisualCopyParameters {
    bEffectVisualCopyHeader header;
    bEffectVector3 offset;
    f32 alphaOffset;
    s16 textureFrame;
    u8 unk26[2];
    f32 motionFrame;
    s16 drawParameter;
    u8 unk2E[2];
} bEffectVisualCopyParameters;
typedef struct bEffectActorDrawStateCopy {
    f32 unk0, unk4, unk8, unkC;
    u8 unk10[8];
    u32 unk18, unk1C;
    u8 unk20[8];
    s32 unk28;
    u32 unk2C;
    s32 unk30;
    u32 unk34;
    f32 unk38;
} bEffectActorDrawStateCopy;
typedef struct bEffectColor { u8 a, r, g, b; } bEffectColor;
typedef struct bEffectQuadPacket {
    u32 unk0;
    bEffectVector3 positions[4];
    s16 textureIndex;
    u8 unk36[2];
    u32 unk38;
    bEffectColor colors[4];
    s16 uv[4][2];
    void *textures;
} bEffectQuadPacket;
typedef struct bEffectPolygon {
    bEffectVector3 *vertices;
    u32 *colors;
    s16 (*uv)[2];
    u32 vertexCount;
    s32 textureIndex;
    u32 unk14;
    bEffectVector3 position, velocity, rotation;
} bEffectPolygon;
typedef struct bEffectPolygonSet {
    u32 count;
    bEffectPolygon *polygons;
} bEffectPolygonSet;

void bEffectScrollingOverlayTask(UnkTask *);
u8 bParseResourceFileName(const void *, s32 *);
void taskDrawModelAtPosition(UnkTask *, void *, void *, const void *, const u8 *, const void *, s32, f32, f32, f32);
void bEffectDrawScaledQuad(void *, const void *, void *, const void *, const void *, f32);
void bEffectSetTextureWrapFlags(u32);
void bEffectSpawnPolygonFragment(UnkTask *, s16, s32, const void *);
void bEffectDrawWavyRibbon(void *);
void drawPolygonsWithAlpha(bEffectPolygonSet *, f32);
void bEffectScatterPolygonVelocities(bEffectPolygonSet *, const bEffectVector3 *, const void *, void *);
void polygonsFree(bEffectPolygonSet *);
s32 bCountModelTextureChunks(void *);
s16 bCollectModelNodePolygons(bEffectPolygonSet *, void *, u32 *);
void bCollectModelTreePolygons(bEffectPolygonSet *, void *, u32 *);
s32 polygonsBuildFromModel(bEffectPolygonSet *, void *, const void *, const void *, const void *, void *);
void modelCountTriangles(void *, u32 *);
s32 cnkStripChunkCountTriangles(const void *);
void bGetModelPolygonData(const void *, bEffectPolygon *, u32 *, s16, void *);
s32 modelGetVertexPosition(void *, bEffectVector3 *, s16);
void bEffectCreateModelShatter(void *, void *, s16, const void *, s16, s16, s32, const void *, f32, f32);
void matrixBuildTranslateRotY(void *, const bEffectVector3 *, const void *);
void bEffectSpawnAttachedModelCopy(UnkTask *);
void bEffectSpawnMovingObjectCopy(UnkTask *);
void bEffectSpawnAnimatedModelCopy(UnkTask *);
void bEffectWavyRibbonTask(UnkTask *);
void bEffectScreenOverlayTask(UnkTask *);
void bEffectActorModelCopyTask(UnkTask *);
void bEffectSceneFadeSequenceTask(UnkTask *);
void texAnimTaskUpdate(UnkTask *);
void bEffectOrbitingVisualTask(UnkTask *);
void bEffectActorAlphaTask(UnkTask *);
void bEffectLinkedVisualAlphaAndCopiesTask(UnkTask *);
void bEffectFadingVisualCopyTask(UnkTask *);
void bEffectSweptHitProbeTask(UnkTask *);
void bActorStartTargetHitReaction(void *);
void bEffectActorFlagWindowTask(UnkTask *);
void trailRibbonTaskUpdate(UnkTask *);
void bEffectModelShatterTask(UnkTask *);
void bEffectTexturedQuadTask(UnkTask *);
void bEffectActorColorEnvelopeTask(UnkTask *);
void bEffectOverrideActorTexturesTask(UnkTask *);
void bActorApplyActionToSide(s32, s32, UnkTask *, s8, s32);

#endif
