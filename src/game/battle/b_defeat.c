#include "game/battle/b_defeat.h"

/* UNIT_STATUS: Matching */

extern void sndFadeOutHandleDefault(u32);

/* [V] Complete signed-byte transition at8006F424-8006F4B0.
 * The fullword reset is0x0000FFFF, not a signed -1. */
void bBeginDefeatTransition(void)
{
    sndFadeOutHandleDefault(1);
    lbl_80347364 = 0xFFFF;
    lbl_8034737C = 6;
    switch (lbl_80347390->defeatOutcome) {
    case 2:
        lbl_8034736A = 3;
        break;
    case 1:
        lbl_8034736A = 1;
        lbl_8034737C = 9;
        lbl_80346A90 = 0;
        break;
    case 0:
    default:
        lbl_8034736A = 2;
        break;
    }
}
