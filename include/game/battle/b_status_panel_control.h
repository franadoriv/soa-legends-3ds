#ifndef GAME_BATTLE_B_STATUS_PANEL_CONTROL_H
#define GAME_BATTLE_B_STATUS_PANEL_CONTROL_H

#include "game/task.h"

/* [V] Root work flag at3C checked in 80032AF8-80032C68.
 * [I] Partial view of shared caller-owned state. */
typedef struct bStatusPanelGateWorkView { u8 unk0[0x3C]; u32 flags; } bStatusPanelGateWorkView;

void bActorAddStatusPanelIcons(s8, u32);
void bActorHideAllStatusPanels(void);
void bActorSetStatusPanelDisplayMode(s8, s16);
void bActorSetStatusPanelVisibility(s8, s32);
void fn_80032C68(void);

#endif
