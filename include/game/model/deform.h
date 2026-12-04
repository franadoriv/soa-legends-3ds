#ifndef GAME_MODEL_DEFORM_H
#define GAME_MODEL_DEFORM_H
#include "types.h"

/* [V] Offsets and 0x34/0x1C/0x0C/0x50 strides checked in the complete
 * GEAE8P reference instructions. [I] Original type/field names are unknown. */
typedef struct deformNode {
    u32 evalFlags;
    void **model;
    f32 position[3];
    s32 rotation[3];
    f32 scale[3];
    struct deformNode *child;
    struct deformNode *sibling;
} deformNode;

typedef struct deformVertex {
    f32 phaseDistance;
    f32 basePosition[3];
    f32 displacementVector[3];
} deformVertex;

typedef struct deformEntry {
    u16 *vertexChunks;
    deformVertex *vertices;
    s32 preparedVertexCount;
} deformEntry;

typedef struct deformReference {
    f32 origin[3];
    f32 directionOrNormal[3];
} deformReference;

typedef struct deformBounds {
    f32 min[3];
    f32 max[3];
    f32 falloffDistance;
} deformBounds;

typedef struct deformWork {
    s16 waveMode;
    s16 entryCount;
    deformReference reference;
    f32 phase;
    f32 phaseStep;
    f32 frequency;
    f32 amplitude;
    deformBounds bounds;
    deformNode *root;
    deformEntry *entries;
} deformWork;

extern deformReference deformBoundsFacePlanes[6];

deformVertex *deformCollectTreeVertices(deformNode *, deformEntry **, deformVertex *);
void deformCountTreeVerticesAndEntries(deformNode *, s32 *, s32 *);
void deformRelease(deformWork *);
deformWork *deformCreate(deformNode *);
s32 deformRestoreVertices(deformEntry *, s32);
s32 deformSaveVertices(deformEntry *, s32);
void deformApplySineWave(f32 *, deformEntry *, s32, f32);
void deformWaveUpdate(deformWork *);
f32 deformCalcBoundsFalloff(f32 *, deformBounds *);
void deformPreparePlaneVertex(deformVertex *, deformReference *, f32 *, deformBounds *);
deformEntry *deformPreparePlaneTree(deformReference *, deformNode *, deformEntry *, deformBounds *);
void deformPreparePlaneWave(deformWork *);
void deformPrepareLineVertex(deformVertex *, deformReference *, f32 *, deformBounds *);
deformEntry *deformPrepareLineTree(deformReference *, deformNode *, deformEntry *, deformBounds *);
void deformPrepareLineWave(deformWork *);

/* [V] Packed records contain two u16 header fields, then words. The low
 * opcode byte selects the stride; negative strides replace the word length
 * with their low halfword. Opcode 0xFF is processed before termination.
 * Positive strides execute the vertex do/while even for zero vertex counts.
 * Signed nonzero entry counts likewise execute at least one entry. No extra
 * null, malformed-record or bounds checks are present in the reference. */

#endif
