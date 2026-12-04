#ifndef GAME_MODEL_MODEL_NODE_LOOKUP_H
#define GAME_MODEL_MODEL_NODE_LOOKUP_H

#include "types.h"

typedef struct bModelTreeNode bModelTreeNode;

bModelTreeNode *bFindModelNodeByPreorderIndex(bModelTreeNode *, u32);

#endif
