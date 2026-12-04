#ifndef GAME_BATTLE_B_MODEL_NODE_LOOKUP_H
#define GAME_BATTLE_B_MODEL_NODE_LOOKUP_H

#include "game/model/model_node_lookup.h"

struct bModelTreeNode {
    u8 unk0[0x2C];
    bModelTreeNode *child;
    bModelTreeNode *sibling;
};

void bFindModelNodeByPreorderIndexRecursive(bModelTreeNode *, u32, u16 *, bModelTreeNode **);

#endif
