#ifndef GAME_BATTLE_B_SCRIPTED_INPUT_H
#define GAME_BATTLE_B_SCRIPTED_INPUT_H

#include "types.h"

/* [V] Access widths and strides checked in 8002F35C-8002F448.
 * [I] Partial views; sequence capacity and historical types remain unknown. */
typedef struct bScriptedInputPadView {
    u32 heldButtons; u8 unk4[4]; u32 pressedButtons, repeatButtons; u8 unk10[0x14];
} bScriptedInputPadView;
typedef struct bScriptedInputEntry { u16 buttons; s16 delayFrames; } bScriptedInputEntry;
typedef struct bScriptedInputSequence {
    s16 nextEntryIndex; u8 unk2[2]; bScriptedInputEntry *entries;
} bScriptedInputSequence;
typedef struct bScriptedInputState {
    u8 unk0[4]; s16 waitFrames; u8 unk6[6]; bScriptedInputSequence sequences[4];
    u8 unk2C[4];
} bScriptedInputState;

void bUpdateScriptedInput(void);

#endif
