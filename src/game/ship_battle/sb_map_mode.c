#include "game/ship_battle/sb_map_mode.h"

typedef struct sbMapSceneView {
    u32 previousSceneNumber;
    s32 sceneNumber;
    u8 unk8[0xC];
} sbMapSceneView;

extern sbMapSceneView lbl_80311AC0;

/* [V] subfc sets carry for unsigned sceneNumber >= 500; adde adds that carry
 * to the sign word. Negative numbers therefore return zero, as do 0..499.
 * All signed numbers >= 500 (including >= 600) return exactly one. */
/* [V] symbols.txt gives the external state's full 0x14-byte extent. */
/* NON_MATCHING: sbIsShipBattleMap - pass 1: retained initial marker; the full external state extent corrects the first form's small-data address selection. */
s32 sbIsShipBattleMap(void)
{
    return lbl_80311AC0.sceneNumber >= 500;
}
