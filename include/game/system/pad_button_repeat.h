#ifndef GAME_SYSTEM_PAD_BUTTON_REPEAT_H
#define GAME_SYSTEM_PAD_BUTTON_REPEAT_H

#include "types.h"

/* [V] Four 0x24-byte records, cleared by padResetButtonRepeat and updated by
 * padUpdateButtonRepeat. Field offsets and unsigned comparisons follow the reference. */
typedef struct padButtonRepeatState {
    u32 heldButtons;
    u32 previousButtons;
    u32 pressedButtons;
    u32 repeatButtons;
    u32 repeatTimer;
    u32 repeatThreshold;
    u32 repeatPulseCount;
    s16 stickX;
    s16 stickY;
    u8 unk20[4]; /* [V] Cleared on reset; not accessed by padUpdateButtonRepeat. */
} padButtonRepeatState;

extern padButtonRepeatState padButtonRepeatStates[4];

void fn_801C78B4(void);
void padResetButtonRepeat(void);
void padUpdateButtonRepeat(void);

#endif
