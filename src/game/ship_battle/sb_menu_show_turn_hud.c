#include "game/ship_battle/sb_menu_show_turn_hud.h"
#include "game/ship_battle/sb_menu_turn_hud_cycle.h"
#include "game/ship_battle/sb_hud_panels.h"
#include "game/ship_battle/sb_hud_menu.h"
#include "game/system/task_scheduler.h"

extern MenuOption *lbl_803472CC;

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

/* ORIGINAL_BUG: sbMenuShowTurnHud - with fewer than four party members, sbMenuBuildTurnHudSlotArrays leaves the stack-array tails unwritten and sbHudMenuSetSlotIcons and sbHudMenuSetSlotColorTypes still copy all eight words. */
/* NON_MATCHING: sbMenuShowTurnHud - two source forms leave the party counts in swapped registers and one extra reload of the task pointer; all paths and eight-word copies were checked against the assembly. */
void sbMenuShowTurnHud(void)
{
    s32 slotColorTypes[8];
    u32 slotIcons[8];
    s32 partyMemberCount = partyCount();
    s32 hudSlotCount = partyCount() * 2;
    s32 hudIdle;
    MenuOption *primaryOptions, *secondaryOptions;
    MenuState *menuState;
    UnkTask *optionCycleTask;

    sbHudMenuSetPartyCount((s8)partyMemberCount);
    sbHudMenuSetHidden(0);
    sbHudMenuSetSelectedColumn(-1);
    hudIdle = 0;
    if (sbHudMenuIsAnimationActive() == 0 && sbHudMenuIsIconTransitionActive() == 0) hudIdle = 1;
    if (hudIdle != 0) {
        primaryOptions = 0;
        if (lbl_80346F68 >= 0) primaryOptions = &lbl_803472CC[lbl_80346F68];
        if (primaryOptions != 0) {
            sbMenuBuildTurnHudSlotArrays(primaryOptions, hudSlotCount, slotIcons, slotColorTypes);
            if (slotIcons != 0 && slotColorTypes != 0) {
                sbHudMenuSetSlotIcons(slotIcons);
                sbHudMenuSetSlotColorTypes(slotColorTypes);
            }
        }
        sbHudMenuCommitSlotIcons();
        sbHudMenuSetAnimationState(0);
    }
    if (&lbl_80306738 != 0) {
        primaryOptions = 0;
        if (lbl_80346F68 >= 0) primaryOptions = &lbl_803472CC[lbl_80346F68];
        secondaryOptions = 0;
        if (lbl_80346F64 >= 0) secondaryOptions = &lbl_803472CC[lbl_80346F64];
        menuState = &lbl_80306738;
        if (menuState != 0 && primaryOptions != 0 && secondaryOptions != 0) {
            if (menuState->task == 0) {
                optionCycleTask = taskCreateAfterCurrentWithWork(lbl_80347590, sbMenuCycleTurnHudOptionsTask, 8);
                menuState->task = (MenuOptionTask *)optionCycleTask;
                if (optionCycleTask != 0) optionCycleTask->unk19[0] = 0;
            }
            if (menuState->task != 0 && menuState->task != 0) {
                menuState->task->work = primaryOptions;
                menuState->task->images = secondaryOptions;
            }
        }
    }
}
