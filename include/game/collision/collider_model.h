#ifndef GAME_COLLISION_COLLIDER_MODEL_H
#define GAME_COLLISION_COLLIDER_MODEL_H

#include "types.h"

typedef struct colliderModelVector3 {
    f32 x, y, z;
} colliderModelVector3;

typedef struct colliderChunkModelView {
    void *vertexChunks;
    void *polygonChunks;
} colliderChunkModelView;

/* [V] Accessed offsets in colliderBuildFromModelTree; the rest of the node is unknown. */
typedef struct colliderModelNodeView {
    u32 evalFlags;
    colliderChunkModelView *model;
    colliderModelVector3 position;
    s32 rotation[3];
    colliderModelVector3 scale;
    struct colliderModelNodeView *child;
    struct colliderModelNodeView *sibling;
} colliderModelNodeView;

typedef struct colliderHeaderView {
    u8 unk0[0xC];
    s16 shapeCount;
    u8 unkE[8];
    s16 allocationSize;
    u8 unk18[0x1C];
} colliderHeaderView;

void colliderOrderBoxCorners(colliderModelVector3 *);
colliderHeaderView *colliderBuildFromModelTree(colliderModelNodeView *);

#endif
