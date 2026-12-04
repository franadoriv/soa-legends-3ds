/* UNIT_STATUS: Matching */
#include "game/battle/b_model_material_color.h"

extern void nodeReplaceMaterialColors(bStageModelNode *, u32, u32, s32, s32, s32);

void bModelReplaceDiffuseOnlyMaterialColorsRecursive(bStageModelNode *node, u32 colorValue, u32 excludedColor, s32 forceWrite)
{
    if (node != 0) nodeReplaceMaterialColors(node, colorValue, excludedColor, forceWrite, 3, 17);
    /* [V] Only the service call is conditional on the root pointer. */
    if (node->child != 0) bModelReplaceDiffuseOnlyMaterialColorsRecursive(node->child, colorValue, excludedColor, forceWrite);
    if (node->sibling != 0) bModelReplaceDiffuseOnlyMaterialColorsRecursive(node->sibling, colorValue, excludedColor, forceWrite);
}

void bModelReplaceDiffuseOnlyMaterialColors(bStageModelNode *node, u32 colorValue, u32 excludedColor, s32 forceWrite)
{
    bModelReplaceDiffuseOnlyMaterialColorsRecursive(node, colorValue, excludedColor, forceWrite);
}
