#ifndef GAME_MODEL_MODEL_NODE_UTILS_H
#define GAME_MODEL_MODEL_NODE_UTILS_H

#include "types.h"

typedef struct nodeChunkModelView {
    void *vertexChunks;
    void *polygonChunks;
} nodeChunkModelView;

typedef struct nodeObject nodeObject;

/* [V] The complete recursive copies use 0x34-byte nodes and links at 0x2C/30.
 * nodeSumPrecedingChildChainY reads the float at 0xC. [I] Other field types describe observed
 * layouts; historical names and complete pointed-to model types are unknown. */
struct nodeObject {
    u32 evalFlags;
    nodeChunkModelView *model;
    f32 positionX, positionY, positionZ;
    s32 rotationX, rotationY, rotationZ;
    f32 scaleX, scaleY, scaleZ;
    nodeObject *child;
    nodeObject *sibling;
};

void nodeHideInBothArrays(nodeObject *, nodeObject *, s16);
void nodeSwapOrRestoreChunkLists(nodeObject *, nodeObject *, s8, void ***);
void nodeSwapOrRestoreChunkListsRecursive(nodeObject *, nodeObject *, s8, void **, s16 *);
void nodeCopyFlagsByMask(nodeObject *, nodeObject *, s16, u32 *, s16);
void nodeCopyFlagsBySelection(nodeObject *, nodeObject *, s16, s16);
void nodeAccumulateTreeCount(nodeObject *, s16 *);
void nodeCountTree(nodeObject *, s16 *);
void nodeTreeCopyToArray(nodeObject *, nodeObject *, s16 *);
void nodeCloneTree(nodeObject *, nodeObject **);
void nodeSumPrecedingChildChainY(s16, nodeObject *, f32 *);
void nodeFindLastModelNodeRecursive(nodeObject *, nodeObject **);
s32 nodeFindLastModelNode(nodeObject *, nodeObject **);
void nodeApplyModelNameHideRule(s8 *, nodeObject *);

#endif
