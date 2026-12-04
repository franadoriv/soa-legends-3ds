#ifndef GAME_BATTLE_B_ACTION_TURN_PRIORITY_H
#define GAME_BATTLE_B_ACTION_TURN_PRIORITY_H

#include "game/battle/b_turn_queue.h"

/* [V] The shared readonly rows have stride0x30 and a byte at0x18.
 * [I] Padding represents fields not interpreted by this function. */
typedef struct bTurnPriorityAbilityView {
    u8 unk0[0x18];
    s8 effectMode;
    u8 unk19[0x17];
} bTurnPriorityAbilityView;

extern const bTurnPriorityAbilityView lbl_802C4BF0[62];

s32 bGetActionTurnPriorityClass(s32);

#endif
