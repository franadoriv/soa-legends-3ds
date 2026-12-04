#include "game/model/model_node_lookup.h"

/* UNIT_STATUS: Matching */

extern void bFindModelNodeByPreorderIndexRecursive(bModelTreeNode *, u32, u16 *, bModelTreeNode **);

bModelTreeNode *bFindModelNodeByPreorderIndex(bModelTreeNode *node, u32 index)
{
    bModelTreeNode *result;
    u16 traversalIndex;

    traversalIndex = 0;
    result = 0;
    bFindModelNodeByPreorderIndexRecursive(node, index, &traversalIndex, &result);
    return result;
}
