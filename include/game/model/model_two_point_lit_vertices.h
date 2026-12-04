#ifndef GAME_MODEL_MODEL_TWO_POINT_LIT_VERTICES_H
#define GAME_MODEL_MODEL_TWO_POINT_LIT_VERTICES_H

#include "game/model/model_effect_utils.h"

/* [V] The three words at 80316930 are stored by 8023109C and used by 80230FCC. */
typedef struct ModelLitVertexChunkState {
    u32 vertexCount;
    ModelLitVertex *sourceVertices, *transformedVertices;
} ModelLitVertexChunkState;

s32 modelTransformTwoPointLitVertexChunks(u32 *, ModelLitVertex *);

#endif
