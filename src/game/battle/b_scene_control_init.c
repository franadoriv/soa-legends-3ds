#include "game/battle/b_scene_control_init.h"

/* UNIT_STATUS: Matching */
#include "game/battle/b_light_scene_control_task.h"

extern void *memset(void *, s32, u32);
extern void fn_802872C4(s32);
extern void fn_80287274(s32, s32);
extern void fn_8028B870(s32);
extern void fn_8028B820(s32, s32);

void bSceneControlInit(void)
{
    memset(lbl_80309E88, 0, sizeof(lbl_80309E88));
    fn_802872C4(4);
    fn_80287274(0, 0);
    fn_8028B870(4);
    fn_8028B820(0, 0);
}
