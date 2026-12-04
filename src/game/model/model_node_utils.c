#include "game/model/model_node_utils.h"
#include "game/system/game_util.h"

typedef nodeObject Node;

extern void *fn_801E1A74(u32, u32);

void nodeHideInBothArrays(Node *firstNodes, Node *secondNodes, s16 nodeIndex)
{
    firstNodes[nodeIndex].evalFlags |= 8;
    secondNodes[nodeIndex].evalFlags |= 8;
}

void nodeSwapOrRestoreChunkLists(Node *source, Node *target, s8 mode, void ***savedChunkLists)
{
    s16 savedIndex = 0;
    s16 nodeCount;

    if (mode < 2) {
        nodeCountTree(source, &nodeCount);
        memAllocFilled((void **)savedChunkLists, nodeCount * 4, 0);
    }
    nodeSwapOrRestoreChunkListsRecursive(source, target, mode, *savedChunkLists, &savedIndex);
}

/* [V] The paired model-pointer worker retains its original out-of-line
 * recursion; the other recursive workers retain their normal auto expansion. */
#pragma dont_inline on
void nodeSwapOrRestoreChunkListsRecursive(Node *source, Node *target, s8 mode, void **savedChunkLists, s16 *savedIndex)
{
    if (target->model != 0 && source->model != 0) {
        switch (mode) {
        case 0:
            savedChunkLists[*savedIndex] = target->model->polygonChunks;
            target->model->polygonChunks = source->model->polygonChunks;
            break;
        case 1:
            savedChunkLists[*savedIndex] = target->model->vertexChunks;
            target->model->vertexChunks = source->model->vertexChunks;
            break;
        case 2:
            target->model->polygonChunks = savedChunkLists[*savedIndex];
            break;
        case 3:
            target->model->vertexChunks = savedChunkLists[*savedIndex];
            break;
        }
        (*savedIndex)++;
    }
    if (source->child != 0 && target->child != 0) {
        nodeSwapOrRestoreChunkListsRecursive(source->child, target->child, mode, savedChunkLists, savedIndex);
    }
    if (source->sibling != 0 && target->sibling != 0) {
        nodeSwapOrRestoreChunkListsRecursive(source->sibling, target->sibling, mode, savedChunkLists, savedIndex);
    }
}

#pragma dont_inline reset

/* NON_MATCHING: nodeCopyFlagsByMask - Limit selection uses an inverted exit and omits one unconditional branch after four control-flow/lifetime forms; all register contexts and bit-query/read/store/return paths agree. */
void nodeCopyFlagsByMask(Node *source, Node *target, s16 nodeCount, u32 *selectionMask, s16 maxNodes)
{
    s16 copyCount;
    Node *sourceNode;
    Node *targetNode;
    s16 nodeIndex;
    u32 *selectionBits;

    selectionBits = selectionMask;
    if (maxNodes > 0) {
        if (maxNodes < nodeCount) goto count_ready;
    }
    maxNodes = nodeCount;
count_ready:
    sourceNode = source;
    targetNode = target;
    copyCount = maxNodes;
    for (nodeIndex = 0; nodeIndex < copyCount; sourceNode++, targetNode++, nodeIndex++) {
        if (bitArrayOperate(nodeIndex, selectionBits, 2) != 0) {
            targetNode->evalFlags = sourceNode->evalFlags;
        } else {
            targetNode->evalFlags |= 8;
        }
    }
}

void nodeCopyFlagsBySelection(Node *source, Node *target, s16 nodeCount, s16 selectedIndex)
{
    s16 nodeIndex;

    if (selectedIndex < 0) {
        for (nodeIndex = 0; nodeIndex < nodeCount; nodeIndex++) {
            target[nodeIndex].evalFlags = source[nodeIndex].evalFlags;
        }
    } else {
        for (nodeIndex = 0; nodeIndex < nodeCount; source++, target++, nodeIndex++) {
            if (selectedIndex == nodeIndex) {
                target->evalFlags = source->evalFlags;
            } else {
                target->evalFlags |= 8;
            }
        }
    }
}

void nodeAccumulateTreeCount(Node *node, s16 *nodeCount)
{
    (*nodeCount)++;
    if (node->child != 0) {
        nodeAccumulateTreeCount(node->child, nodeCount);
    }
    if (node->sibling != 0) {
        nodeAccumulateTreeCount(node->sibling, nodeCount);
    }
}

void nodeCountTree(Node *node, s16 *nodeCount)
{
    *nodeCount = 0;
    nodeAccumulateTreeCount(node, nodeCount);
}

/* NON_MATCHING: nodeTreeCopyToArray - Six inlined count snapshots use different temporary registers after five copy/count forms; original pre-copy snapshot and all memory order retained, with full state rejoining at each first node-word load. */
void nodeTreeCopyToArray(Node *nodeArray, Node *sourceNode, s16 *nextIndex)
{
    Node *copiedNode;
    s32 copyIndex = *nextIndex;

    /* [V] Capture/increment locally before the copy; publish only afterward.
     * Reloading the pointed-to nextIndex after the copy changes overlapping cases. */
    copiedNode = &nodeArray[copyIndex++];
    *copiedNode = *sourceNode;
    *nextIndex = copyIndex;
    if (sourceNode->child != 0) {
        copiedNode->child = &nodeArray[*nextIndex];
        nodeTreeCopyToArray(nodeArray, sourceNode->child, nextIndex);
    }
    if (sourceNode->sibling != 0) {
        copiedNode->sibling = &nodeArray[*nextIndex];
        nodeTreeCopyToArray(nodeArray, sourceNode->sibling, nextIndex);
    }
}

void nodeCloneTree(Node *root, Node **outRoot)
{
    s16 copiedCount = 0;
    s16 nodeCount;

    nodeCountTree(root, &nodeCount);
    *outRoot = fn_801E1A74(nodeCount, 0x34);
    nodeTreeCopyToArray(*outRoot, root, &copiedCount);
    while (nodeCount != copiedCount) {
    }
}

/* NON_MATCHING: nodeSumPrecedingChildChainY - Cursor decrements are scheduled separately after while/for and pointer-type forms; complete state rejoins before each FADDS, with identical accesses, branch exits and returned registers. */
void nodeSumPrecedingChildChainY(s16 nodeIndex, Node *nodeArray, f32 *outY)
{
    Node *previousNode;
    Node *currentNode = &nodeArray[nodeIndex];
    Node *chainNode = currentNode;

    *outY = currentNode->positionY;
    for (; nodeIndex != 0; nodeIndex--, currentNode--) {
        previousNode = &nodeArray[nodeIndex - 1];
        if (previousNode->child != chainNode) {
            return;
        }
        *outY += previousNode->positionY;
        chainNode = currentNode - 1;
    }
}

void nodeFindLastModelNodeRecursive(Node *node, Node **outNode)
{
    if (node->model != 0) {
        *outNode = node;
        return;
    }
    if (node->child != 0) {
        nodeFindLastModelNodeRecursive(node->child, outNode);
    }
    if (node->sibling != 0) {
        nodeFindLastModelNodeRecursive(node->sibling, outNode);
    }
}

s32 nodeFindLastModelNode(Node *node, Node **outNode)
{
    nodeFindLastModelNodeRecursive(node, outNode);
    return 1;
}

void nodeApplyModelNameHideRule(s8 *modelName, Node *nodes)
{
    s32 hideSecondNode = 0;

    if ((modelName[0] == 'M' || modelName[0] == 'm') &&
        (modelName[1] == 'A' || modelName[1] == 'a')) {
        if (modelName[3] == '0') {
            hideSecondNode = 1;
        }
    } else if ((modelName[0] == 'C' || modelName[0] == 'c') &&
        (modelName[1] == 'R' || modelName[1] == 'r')) {
        hideSecondNode = 1;
    }
    if (hideSecondNode) {
        nodes[1].evalFlags |= 8;
    }
}
