#ifndef GAME_BATTLE_B_GET_MOT_MAT_H
#define GAME_BATTLE_B_GET_MOT_MAT_H

#include "types.h"

/* [V] Offsets and 0x10 allocation checked in bAddGetMotMat and list users.
 * [I] Pointer types describe observed use, not recovered declarations. */
typedef struct bGetMotMatEntry bGetMotMatEntry;
struct bGetMotMatEntry {
    bGetMotMatEntry *next;
    void *outputMatrix;
    void *modelNode;
    u8 captureMode;
    u8 unkD[3];
};

void bCaptureMotMatForNode(void *objectNode);
void bToggleGetMotMatCapture(void *outputMatrix);
void bDelGetMotMatByNodeIndex(void *outputMatrix, void *modelRoot, s32 nodeIndex);
void bDelGetMotMat(void *outputMatrix, void *modelNode);
s32 bAddGetMotMat(void *outputMatrix, void *modelRoot, s32 nodeIndex, u8 captureMode);
void bInitGetMotMat(void);

#endif
