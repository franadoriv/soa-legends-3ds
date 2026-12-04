/* UNIT_STATUS: Matching */
#include "game/battle/b_status_panel_control.h"
#include "game/battle/b_status_panel.h"

extern UnkTask *lbl_80347394;
extern s32 lbl_8034733C;

void bActorAddStatusPanelIcons(s8 actorId, u32 iconMask)
{
    UnkTask *gateTask = lbl_80347394;
    if ((gateTask != 0 && (((bStatusPanelGateWorkView *)gateTask->unk24)->flags & 0x10)) ||
        (gateTask == 0 && actorId >= 0)) bStatusPanelAddIcons(actorId, (u16)iconMask);
}

void bActorHideAllStatusPanels(void)
{
    bStatusPanelHideAll();
}

void bActorSetStatusPanelDisplayMode(s8 actorId, s16 displayMode)
{
    UnkTask *gateTask = lbl_80347394;
    if ((gateTask != 0 && (((bStatusPanelGateWorkView *)gateTask->unk24)->flags & 0x10)) ||
        (gateTask == 0 && actorId >= 0)) bStatusPanelSetDisplayMode(actorId, displayMode);
}

void bActorSetStatusPanelVisibility(s8 actorId, s32 show)
{
    UnkTask *gateTask = lbl_80347394;
    if ((gateTask != 0 && (((bStatusPanelGateWorkView *)gateTask->unk24)->flags & 0x10)) ||
        (gateTask == 0 && actorId >= 0)) {
        s16 animationState = bStatusPanelGetAnimationState(actorId);
        if (animationState >= 3 || animationState < 1) {
            if (show) {
                if (lbl_8034733C >= 10 || lbl_8034733C < 7) bStatusPanelShow(actorId);
            } else bStatusPanelHide(actorId);
        }
    }
}

/* [V] The complete four-byte reference body only returns. */
void fn_80032C68(void)
{
}
