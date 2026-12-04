#ifndef GAME_BATTLE_B_CAPTURE_BLEND_H
#define GAME_BATTLE_B_CAPTURE_BLEND_H

#include "types.h"

/* [V] Word accesses and 8-byte pair stride checked in 8002F448-8002F598.
 * [I] Partial state/model views, not historical declarations. */
typedef struct bCaptureBlendFactors { u32 sourceBlend, destinationBlend; } bCaptureBlendFactors;
typedef struct bCaptureBlendState {
    s32 enabled, passCounter; s32 drawPassEnabled[2]; bCaptureBlendFactors captureBlend[2]; u32 modelSourceBlend, modelDestinationBlend;
} bCaptureBlendState;
typedef struct bCaptureBlendDrawStateView {
    u32 unk0; u8 unk4[0x18]; u32 sourceBlend, destinationBlend;
} bCaptureBlendDrawStateView;

void bAdvanceCaptureBlendPass(void);
s32 bApplyCaptureBlendPass(bCaptureBlendDrawStateView *, s32 *);
void bDrawCaptureBlendObjectMotion(bCaptureBlendDrawStateView *, void *, f64);
s32 bIsCaptureBlendEnabled(void);
void bEnableCaptureBlend(void);
void bResetCaptureBlend(void);

#endif
