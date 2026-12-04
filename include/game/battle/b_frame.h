#ifndef GAME_BATTLE_B_FRAME_H
#define GAME_BATTLE_B_FRAME_H

#include "game/battle/b_runtime.h"

/* [V] Word flags and callback-list head checked in 800309C0-80030AE8.
 * [I] Partial context view; the original declaration is unknown. */
typedef struct bFrameContextView {
    u8 unk0[0x6C]; u32 flags; u8 unk70[0x58];
    bCallbackNode *postTaskCallbacks;
} bFrameContextView;

void bInitSceneryAndLighting(void);
void bUpdateFrame(void);
void bInitSceneRendering(void);

#endif
