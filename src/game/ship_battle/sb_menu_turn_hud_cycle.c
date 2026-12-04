#include "game/ship_battle/sb_menu_turn_hud_cycle.h"
#include "game/ship_battle/sb_hud_panels.h"
#include "game/ship_battle/sb_hud_menu.h"

/* [V] Strict objdiff and ELF section headers: code and switch contents match,
 * but MWCC gives .data alignment 8
 * versus the reference's 4; promotion inserts four bytes before the table.
 * Retain the assembly fallback until that section boundary is resolved. */

static inline s32 partyCount(void)
{
    s32 count = 0;
    MenuSnapshot *snapshot = sbMenuGetSnapshot();
    if (snapshot != 0) {
        count = 0;
        if (snapshot->party[0] >= 0) {
            count = 1;
            if (snapshot->party[1] >= 0) {
                count = 2;
                if (snapshot->party[2] >= 0) {
                    count = 3;
                    if (snapshot->party[3] >= 0) count = 4;
                }
            }
        }
    }
    return count;
}

static inline BOOL ready(void)
{
    s32 result = 0;
    if (sbHudMenuIsAnimationActive() == 0 && sbHudMenuIsIconTransitionActive() == 0) result = 1;
    return result;
}

/* ORIGINAL_BUG: sbMenuCycleTurnHudOptionsTask - states 3 and 7 fill only twice the party prefix count; the remaining words of the eight-word stack arrays are unwritten when sbHudMenuSetSlotIcons and sbHudMenuSetSlotColorTypes copy all eight. */
void sbMenuCycleTurnHudOptionsTask(UnkTask *task)
{
    u32 combinedIcons[8];
    s32 combinedColorTypes[8];
    s32 primaryColorTypes[8];
    u32 primaryIcons[8];
    s32 optionCount;
    u32 delayFrames;
    MenuOptionTask *cycleTask = (MenuOptionTask *)task;

    if (cycleTask != 0) {
        switch (cycleTask->status) {
        case 0:
            cycleTask->status = 1;
            /* fallthrough */
        case 1:
            cycleTask->timer[0] = 30;
            cycleTask->status = 2;
            /* fallthrough */
        case 2:
            delayFrames = cycleTask->timer[0];
            if (delayFrames != 0) delayFrames--;
            cycleTask->timer[0] = delayFrames;
            if ((u8)delayFrames == 0) cycleTask->status = 3;
            break;
        case 3:
            if (ready()) {
                optionCount = partyCount();
                if (cycleTask->work != 0 && cycleTask->images != 0) {
                    sbMenuBuildTurnHudSlotArrays(cycleTask->work, optionCount, combinedIcons, combinedColorTypes);
                    sbMenuBuildTurnHudSlotArrays(cycleTask->images, optionCount, &combinedIcons[optionCount], &combinedColorTypes[optionCount]);
                    if (combinedIcons != 0 && combinedColorTypes != 0) {
                        sbHudMenuSetSlotIcons(combinedIcons);
                        sbHudMenuSetSlotColorTypes(combinedColorTypes);
                    }
                    sbHudMenuSetAnimationState(13);
                }
                cycleTask->status = 4;
            }
            break;
        case 4:
            if (ready()) cycleTask->status = 5;
            break;
        case 5:
            cycleTask->timer[0] = 30;
            cycleTask->status = 6;
            /* fallthrough */
        case 6:
            delayFrames = cycleTask->timer[0];
            if (delayFrames != 0) delayFrames--;
            cycleTask->timer[0] = delayFrames;
            if ((u8)delayFrames == 0) cycleTask->status = 7;
            break;
        case 7:
            if (ready()) {
                optionCount = partyCount() * 2;
                if (cycleTask->work != 0) {
                    if (cycleTask->work != 0) {
                        sbMenuBuildTurnHudSlotArrays(cycleTask->work, optionCount, primaryIcons, primaryColorTypes);
                        if (primaryIcons != 0 && primaryColorTypes != 0) {
                            sbHudMenuSetSlotIcons(primaryIcons);
                            sbHudMenuSetSlotColorTypes(primaryColorTypes);
                        }
                    }
                    sbHudMenuSetAnimationState(13);
                }
                cycleTask->status = 8;
            }
            break;
        case 8:
            if (ready()) cycleTask->status = 1;
            break;
        case 9:
            break;
        }
    }
}
