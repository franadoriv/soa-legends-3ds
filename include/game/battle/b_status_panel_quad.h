#ifndef GAME_BATTLE_B_STATUS_PANEL_QUAD_H
#define GAME_BATTLE_B_STATUS_PANEL_QUAD_H

#include "types.h"

/* [V] Field widths and the 0x18 vertex stride checked in 8002B970-8002BA8C.
 * [I] Partial views and offset names are not historical declarations. */
typedef struct bStatusPanelQuadRect {
    f32 top, bottom, left, right;
} bStatusPanelQuadRect;
typedef struct bStatusPanelQuadUv {
    f32 u, v;
} bStatusPanelQuadUv;
typedef struct bStatusPanelQuadVertex {
    f32 x, y, z, u, v; u32 color;
} bStatusPanelQuadVertex;

void bStatusPanelDrawTexturedQuad(bStatusPanelQuadRect *, bStatusPanelQuadUv *, u32, f32);

#endif
