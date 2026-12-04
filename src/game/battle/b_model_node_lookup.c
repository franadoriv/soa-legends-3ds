#include "game/battle/b_model_node_lookup.h"

/* UNIT_STATUS: Matching */

void bFindModelNodeByPreorderIndexRecursive(bModelTreeNode *node, u32 index, u16 *traversalIndex,
                bModelTreeNode **result)
{
    if ((u16)index == *traversalIndex) {
        if (*result == 0) {
            *result = node;
        }
    } else {
        (*traversalIndex)++;
        if (node->child != 0) {
            bFindModelNodeByPreorderIndexRecursive(node->child, index, traversalIndex, result);
        }
        if (node->sibling != 0) {
            bFindModelNodeByPreorderIndexRecursive(node->sibling, index, traversalIndex, result);
        }
    }
}
