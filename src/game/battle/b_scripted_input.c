/* UNIT_STATUS: Matching */
#include "game/battle/b_scripted_input.h"

extern bScriptedInputPadView padButtonRepeatStates[];
extern bScriptedInputState lbl_80302AE0;
extern s32 lbl_8034757C, lbl_8034737C, lbl_8034733C, lbl_80347330;

void bUpdateScriptedInput(void)
{
    s32 padChannel;
    bScriptedInputSequence *sequence;
    bScriptedInputEntry *entry;
    u16 buttons;
    s32 battlePhase;
    if (padButtonRepeatStates[lbl_8034757C].heldButtons & 0x1000) lbl_8034737C = 8;
    padChannel = lbl_8034757C;
    padButtonRepeatStates[padChannel].heldButtons = 0;
    padButtonRepeatStates[padChannel].pressedButtons = 0;
    battlePhase = lbl_8034733C;
    padButtonRepeatStates[padChannel].repeatButtons = 0;
    if (battlePhase != 1) return;
    if (lbl_80302AE0.waitFrames-- > 0) return;
    sequence = &lbl_80302AE0.sequences[lbl_80347330];
    entry = &sequence->entries[sequence->nextEntryIndex++];
    buttons = entry->buttons;
    if (buttons == 0xFFFF) {
        sequence->nextEntryIndex = 0;
        entry = &sequence->entries[sequence->nextEntryIndex++];
        buttons = entry->buttons;
    }
    padChannel = lbl_8034757C;
    lbl_80302AE0.waitFrames = entry->delayFrames;
    padButtonRepeatStates[padChannel].heldButtons = buttons;
    padButtonRepeatStates[padChannel].pressedButtons = buttons;
    padButtonRepeatStates[padChannel].repeatButtons = buttons;
}
