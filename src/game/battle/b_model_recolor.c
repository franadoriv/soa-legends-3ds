/* UNIT_STATUS: Matching */
#include "game/battle/b_model_recolor.h"

extern s32 modelFindChunk(u8, bStageModelNode *, void **, void **,
                      s32, s32, s32);
extern void nodeReplaceMaterialColors(bStageModelNode *, s32, s32, s32, s32, s32);

void bModelRecolorNodesWithChunkRecursive(bStageModelNode *node, u8 requiredChunkType, s32 colorValue, s32 excludedColor, s32 forceWrite)
{
    void *matchingChunk = 0;
    void *nextChunk;

    if (modelFindChunk(requiredChunkType, node, &matchingChunk, &nextChunk, 1, 0, 0)) {
        nodeReplaceMaterialColors(node, colorValue, excludedColor, forceWrite, 0, 0);
        nodeReplaceMaterialColors(node, colorValue, excludedColor, forceWrite, 1, 0);
    }
    if (node->child != 0) {
        bModelRecolorNodesWithChunkRecursive(node->child, requiredChunkType, colorValue, excludedColor, forceWrite);
    }
    if (node->sibling != 0) {
        bModelRecolorNodesWithChunkRecursive(node->sibling, requiredChunkType, colorValue, excludedColor, forceWrite);
    }
}

void bModelRecolorNodesWithChunk(bStageModelNode *node, u8 requiredChunkType, s32 colorValue, s32 excludedColor, s32 forceWrite)
{
    bModelRecolorNodesWithChunkRecursive(node, requiredChunkType, colorValue, excludedColor, forceWrite);
}
