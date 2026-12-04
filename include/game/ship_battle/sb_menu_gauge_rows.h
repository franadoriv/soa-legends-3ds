#ifndef GAME_SHIP_BATTLE_SB_MENU_GAUGE_ROWS_H
#define GAME_SHIP_BATTLE_SB_MENU_GAUGE_ROWS_H

#include "game/ship_battle/sb_menu_gauge.h"

/* [V] fn_8028A56C reads 0x18-byte vertices: position, UV, color.
 * [I] Field names describe those accesses, not recovered declarations. */
typedef struct sbMenuGaugeVertex {
    f32 x, y, depth, u, v;
    u32 color;
} sbMenuGaugeVertex;

void sbMenuDrawGaugeRows(void);

#endif
