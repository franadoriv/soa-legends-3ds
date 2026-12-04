#include "game/ship_battle/sb_menu_backdrop.h"
#include "game/memory.h"

extern UnkTask *lbl_803475A8;
extern void fadeQueueOverlay(f32, f32);

/* [V] Only the first word is accessed by this group; the assigned symbol is
 * eight bytes. The second word is preserved as zero-initialized storage. */
UnkTask *sbMenuBackdropTasks[2];

/* [V] The numeric expressions below emit the assigned .sdata2 pool. The
 * reference also has a 0x5C-byte .data jump table for sbMenuBackdropUpdate; the switch
 * below implements its cases, but MWCC currently lowers it to comparisons
 * and emits no table. This prevents promotion to a matching C link. */

#define WORK ((sbMenuBackdropWork *)sbMenuBackdropTasks[0]->unk24)

void sbMenuBackdropSetAnimationState(s8 animationState)
{
    if (sbMenuBackdropTasks[0] != 0) {
        WORK->animationState = animationState;
    }
}

void sbMenuBackdropRequestDestroy(void)
{
    sbMenuBackdropTasks[0]->unk19[0] = 2;
}

void sbMenuBackdropCreateTask(void)
{
    sbMenuBackdropTasks[0] = taskCreateAfterCurrent(lbl_803475A8, sbMenuBackdropTaskUpdate);
    sbMenuBackdropTasks[0]->unk24 = fn_801E1C7C(0xC);
    if (sbMenuBackdropTasks[0] != 0) {
        WORK->hidden = 1;
    }
    WORK->alpha = 0.0f;
}

void sbMenuBackdropTaskUpdate(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        task->unk19[0] = 1;
        break;
    case 1:
        if (sbMenuBackdropUpdate() == 0) {
            task->unk19[0] = 2;
        }
        break;
    case 2:
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: sbMenuBackdropUpdate - MWCC emits comparisons instead of the original 23-entry jump table; grouped/separate cases, goto, inline, optimization and compiler probes leave the dispatch different, while the case bodies match. */
s32 sbMenuBackdropUpdate(void)
{
    switch (WORK->animationState) {
    case 0:
        break;
    case 1:
        break;
    case 2:
        break;
    case 3:
        break;
    case 4:
        break;
    case 5:
        break;
    case 6:
        break;
    case 7:
        break;
    case 8:
        break;
    case 9:
        break;
    case 10:
        break;
    case 11:
        break;
    case 12:
        break;
    case 13:
        break;
    case 14:
        break;
    case 15:
        break;
    case 16:
        break;
    case 17:
        break;
    case 18:
        WORK->alpha = 0.0f;
        WORK->alphaDirection = 1;
        sbMenuBackdropSetAnimationState(20);
        if (sbMenuBackdropTasks[0] != 0) {
            WORK->hidden = 0;
        }
        break;
    case 19:
        WORK->alpha = 0.4f;
        sbMenuBackdropSetAnimationState(0);
        break;
    case 20:
        WORK->alpha += 0.04f * WORK->alphaDirection;
        switch (WORK->alphaDirection) {
        case 1:
            if (WORK->alpha >= 0.4f) {
                sbMenuBackdropSetAnimationState(19);
                WORK->alpha = 0.4f;
            }
            break;
        case -1:
            if (WORK->alpha <= 0.0f) {
                sbMenuBackdropSetAnimationState(21);
                WORK->alpha = 0.0f;
            }
            break;
        }
        break;
    case 21:
        WORK->alpha = 0.0f;
        sbMenuBackdropSetAnimationState(0);
        if (sbMenuBackdropTasks[0] != 0) {
            WORK->hidden = 1;
        }
        break;
    case 22:
        WORK->alpha = 0.4f;
        WORK->alphaDirection = -1;
        sbMenuBackdropSetAnimationState(20);
        break;
    }
    if (WORK->hidden == 0) {
        fadeQueueOverlay(WORK->alpha, -1.31f);
    }
    return 1;
}
