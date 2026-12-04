#ifndef GAME_STATUS_MENU_STATUS_MENU_CARD_PROGRESS_H
#define GAME_STATUS_MENU_STATUS_MENU_CARD_PROGRESS_H

#include "game/status_menu/status_menu_vm_and_field_effects.h"
#include "game/collision/collision_and_sprites.h"

/* [V] Eight signed coordinate halfwords form each 0x10-byte layout row. */
typedef struct statusMenuProgressGaugeLayout {
    statusMenuPanelOffset points[4];
} statusMenuProgressGaugeLayout;

/* [V] statusMenuDrawCardProgressGauge indexes this state at 0x50 stride and loads mode as a word. */
typedef struct statusMenuCardProgressView {
    u8 unk0[0xC];
    u32 bytesTransferred, bytesTotal;
    s32 mode;
    u8 unk18[0x38];
} statusMenuCardProgressView;

void statusMenuDrawCardProgressGauge(StatusMenuWidget *);

#endif
