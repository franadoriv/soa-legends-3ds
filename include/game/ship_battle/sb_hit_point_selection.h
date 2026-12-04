#ifndef GAME_SHIP_BATTLE_SB_HIT_POINT_SELECTION_H
#define GAME_SHIP_BATTLE_SB_HIT_POINT_SELECTION_H

#include "types.h"

/* [V] Six-byte header and 32/8/4-byte index strides, allocation 0x406,
 * checked in 801539C8-80153DA8. [I] Original field names are unknown. */
typedef struct sbHitPointSelectionState {
    s8 enabled, previousSceneIndex, previousPhaseIndex, previousFirstActingSide;
    u8 targetPointIndices[2];
    s8 pointIndices[32][4][2][4];
} sbHitPointSelectionState;

typedef struct sbEnemyHitPointSelectionArguments {
    f32 sceneIndex, phaseIndex, firstActingSide, pointIndex0, pointIndex1, pointIndex2, pointIndex3;
} sbEnemyHitPointSelectionArguments;

#ifdef __MWERKS__
typedef char sbHitPointSelectionStateSize[sizeof(sbHitPointSelectionState) == 0x406 ? 1 : -1];
#endif

void fn_801539C8(void), fn_801539CC(void), sbFreeHitPointSelection(void), sbInitHitPointSelection(void);
/* [V] Registry callbacks receive count/float-array/table in r3/r4/r5. */
void scptCmdSbSetEnemyHitPointSelection(s32 argumentCount, f32 *arguments, void *hookTable);
s32 sbUpdateEnemyHitPointSelection(void);

#endif
