#include "game/battle/b_light_defaults.h"

/* UNIT_STATUS: Matching */

__declspec(section ".sdata2") extern const f32 lbl_803489B8;
__declspec(section ".sdata2") extern const f32 lbl_803489BC;

extern void fn_802A75C8(f32, f32, f32);
extern void fn_802A75B0(f32, f32);
extern void fn_802A7598(f32, f32, f32);
extern void fn_802A210C(f32, f32, f32);
extern void fn_802A20F4(f32, f32);
extern void fn_802A20DC(f32, f32, f32);

void bLightInitRenderDefaults(void)
{
    fn_802A75C8(lbl_803489B8, lbl_803489B8, lbl_803489BC);
    fn_802A75B0(0.2f, 0.8f);
    fn_802A7598(lbl_803489BC, lbl_803489BC, lbl_803489BC);
    fn_802A210C(lbl_803489B8, lbl_803489B8, lbl_803489BC);
    fn_802A20F4(lbl_803489B8, lbl_803489B8);
    fn_802A20DC(lbl_803489B8, lbl_803489B8, lbl_803489B8);
}

/* [V] Each following reference body consists only of a return. */
void fn_8006B460(void)
{
}

void fn_8006B464(void)
{
}

void fn_8006B468(void)
{
}
