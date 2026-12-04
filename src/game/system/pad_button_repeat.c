/* [V] All three functions match. Completion is withheld because MWCC emits
 * .bss with alignment 8; the assigned split requires alignment 4. A C link
 * moves padButtonRepeatStates from 0x8030A6D4 to 0x8030A6D8. */
#include "game/system/pad_button_repeat.h"
#include "game/controller.h"

extern void *memset(void *, int, u32);

padButtonRepeatState padButtonRepeatStates[4];

void fn_801C78B4(void)
{
}

void padResetButtonRepeat(void)
{
    s32 channel;

    memset(padButtonRepeatStates, 0, sizeof(padButtonRepeatStates));
    for (channel = 0; channel < 4; channel++) {
        padButtonRepeatStates[channel].repeatThreshold = 6;
    }
}

void padUpdateButtonRepeat(void)
{
    s8 channel;

    for (channel = 0; channel < 4; channel++) {
        UnkControllerState *state = lbl_80311A60[channel];
        padButtonRepeatState *snapshot = &padButtonRepeatStates[channel];

        snapshot->pressedButtons = state->unk8;
        snapshot->previousButtons = snapshot->heldButtons;
        snapshot->heldButtons = state->unk0;
        snapshot->stickX = state->unk14;
        snapshot->stickY = state->unk16;

        if (snapshot->previousButtons == snapshot->heldButtons && snapshot->heldButtons != 0) {
            snapshot->repeatTimer++;
        } else {
            snapshot->repeatTimer = 0;
            snapshot->repeatPulseCount = 0;
        }

        if (snapshot->repeatPulseCount >= snapshot->repeatThreshold) {
            snapshot->repeatTimer++;
            if (snapshot->repeatTimer > (snapshot->repeatThreshold >> 1)) {
                snapshot->repeatButtons = snapshot->heldButtons;
                snapshot->repeatTimer = 0;
                /* [V] The reference repeats this clear when repeatThreshold is nonzero. */
                if (snapshot->repeatThreshold != 0) {
                    snapshot->repeatTimer = 0;
                }
            } else {
                snapshot->repeatButtons = 0;
            }
        } else if (snapshot->repeatTimer >= snapshot->repeatThreshold) {
            snapshot->repeatButtons = snapshot->heldButtons;
            snapshot->repeatTimer = 0;
            snapshot->repeatPulseCount++;
        } else {
            snapshot->repeatButtons = snapshot->pressedButtons;
        }
    }
}
