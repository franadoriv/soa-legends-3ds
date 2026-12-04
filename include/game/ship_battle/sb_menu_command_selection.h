#ifndef GAME_SHIP_BATTLE_SB_MENU_COMMAND_SELECTION_H
#define GAME_SHIP_BATTLE_SB_MENU_COMMAND_SELECTION_H

#include "game/ship_battle/sb_menu_gauge.h"

/* [V] 80141F5C reads +0xFC; 80142784-801427A4 update +0x84.
 * [I] Unnamed fields and the historical declaration remain unknown. */
typedef struct sbMenuGameFlagsView {
    u8 unknown0[0x84];
    u32 controlFlags;
    u8 unknown88[0x74];
    u32 flagsFC;
} sbMenuGameFlagsView;

void sbMenuUpdateCommandSelection(void);

#endif
