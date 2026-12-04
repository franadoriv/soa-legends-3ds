#include "game/ship_battle/sb_hit_point_selection.h"
#include "game/ship_battle/sb_points.h"
#include "game/memory.h"

extern sbHitPointSelectionState *lbl_80346FB8;
extern sbShipPointState *lbl_80346FC8[2];
extern s32 lbl_803472BC, lbl_803472C0, lbl_803472B8;
extern const char lbl_802B3BD8[];
extern void setFirstErrorMessage(const char *, u32);
extern void *memset(void *, s32, u32);

#pragma dont_inline on

/* [V] Both original bodies are exactly blr; callers ignore their returns. */
void fn_801539C8(void) {}
void fn_801539CC(void) {}

void sbFreeHitPointSelection(void)
{
    if (lbl_80346FB8 != 0) {
        memFree(lbl_80346FB8);
        lbl_80346FB8 = 0;
    }
}

void sbInitHitPointSelection(void)
{
    sbHitPointSelectionState *selectionState = fn_801E1C7C(0x406);
    memset(selectionState, 0, 0x406);
    lbl_80346FB8 = selectionState;
}

/* NON_MATCHING: scptCmdSbSetEnemyHitPointSelection - Word-wrapped selection addressing changes scheduling and registers. */
void scptCmdSbSetEnemyHitPointSelection(s32 argumentCount, f32 *arguments, void *hookTable)
{
    s32 pointIndex0 = (s32)arguments[3];
    s32 sceneIndex = (s32)arguments[0];
    s32 phaseIndex = (s32)arguments[1];
    s32 firstActingSide = (s32)arguments[2];
    s32 pointIndex1 = (s32)arguments[4];
    s32 pointIndex2 = (s32)arguments[5];
    s32 pointIndex3 = (s32)arguments[6];
    u32 offset = (u32)sceneIndex * sizeof(lbl_80346FB8->pointIndices[0]) +
                 (u32)phaseIndex * sizeof(lbl_80346FB8->pointIndices[0][0]) +
                 (u32)firstActingSide * sizeof(lbl_80346FB8->pointIndices[0][0][0]);
    if (pointIndex0 >= 32) setFirstErrorMessage(lbl_802B3BD8, pointIndex0);
    if (pointIndex1 >= 32) setFirstErrorMessage(lbl_802B3BD8, pointIndex1);
    if (pointIndex2 >= 32) setFirstErrorMessage(lbl_802B3BD8, pointIndex2);
    if (pointIndex3 >= 32) setFirstErrorMessage(lbl_802B3BD8, pointIndex3);
    lbl_80346FB8->enabled = 1;
    lbl_80346FB8->previousSceneIndex = -1;
    lbl_80346FB8->previousPhaseIndex = -1;
    lbl_80346FB8->previousFirstActingSide = -1;
    /* [V] Original slwi/add instructions wrap the byte offset as a word.
     * Reload the root before each byte store, including wrapped indices. */
    ((s8 *)((u32)&lbl_80346FB8->pointIndices + offset))[0] = (s8)pointIndex0;
    ((s8 *)((u32)&lbl_80346FB8->pointIndices + offset))[1] = (s8)pointIndex1;
    ((s8 *)((u32)&lbl_80346FB8->pointIndices + offset))[2] = (s8)pointIndex2;
    ((s8 *)((u32)&lbl_80346FB8->pointIndices + offset))[3] = (s8)pointIndex3;
}

/* NON_MATCHING: sbUpdateEnemyHitPointSelection - pass 1: typed slot copies were retained for signed-index and six-word-copy review; strict comparison now matches. */
s32 sbUpdateEnemyHitPointSelection(void)
{
    s8 enabled = lbl_80346FB8->enabled;
    s32 sceneIndex, phaseIndex, firstActingSide;
    if (enabled == 0) return 0;
    sceneIndex = lbl_803472BC;
    phaseIndex = lbl_803472C0;
    firstActingSide = lbl_803472B8;
    if (lbl_80346FB8->previousSceneIndex == sceneIndex &&
        lbl_80346FB8->previousPhaseIndex == phaseIndex &&
        lbl_80346FB8->previousFirstActingSide == firstActingSide) return 0;
    if (enabled != 0) {
        lbl_80346FC8[1]->hitPoints[0] = lbl_80346FC8[1]->hitPointPool[
            lbl_80346FB8->pointIndices[sceneIndex][phaseIndex][firstActingSide][0]];
        lbl_80346FC8[1]->hitPoints[1] = lbl_80346FC8[1]->hitPointPool[
            lbl_80346FB8->pointIndices[sceneIndex][phaseIndex][firstActingSide][1]];
        lbl_80346FC8[1]->hitPoints[2] = lbl_80346FC8[1]->hitPointPool[
            lbl_80346FB8->pointIndices[sceneIndex][phaseIndex][firstActingSide][2]];
        lbl_80346FC8[1]->hitPoints[3] = lbl_80346FC8[1]->hitPointPool[
            lbl_80346FB8->pointIndices[sceneIndex][phaseIndex][firstActingSide][3]];
    }
    lbl_80346FB8->previousSceneIndex = (s8)lbl_803472BC;
    lbl_80346FB8->previousPhaseIndex = (s8)lbl_803472C0;
    lbl_80346FB8->previousFirstActingSide = (s8)lbl_803472B8;
    return 1;
}
