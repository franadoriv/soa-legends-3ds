#ifndef GAME_STATUS_MENU_STATUS_MENU_SHIP_SPRITES_H
#define GAME_STATUS_MENU_STATUS_MENU_SHIP_SPRITES_H

#include "game/task.h"

typedef struct statusMenuShipPanelPosition {
    f32 x;
    f32 y;
} statusMenuShipPanelPosition;

/* [V] Offsets checked in 80191A04/80191D78 and allocation helper 8019A15C.
 * [I] This partial layout describes accesses, not a recovered type name. */
typedef struct statusMenuShipPanelLayout {
    f32 depth;
    f32 angle;
    s32 blendMode;
    s32 drawFlags;
    f32 unk10;
    f32 unk14;
    f32 alpha;
    f32 alphaOffset;
    void **group0Images;
    statusMenuShipPanelPosition *group0Positions;
    u8 unk28[4];
    void **group1Images;
    statusMenuShipPanelPosition *group1Positions;
    u8 unk34[0x10];
    void *lowerEdgeImage;
} statusMenuShipPanelLayout;

void statusMenuInitShipDetailSprites(statusMenuShipPanelLayout *, s32);
void statusMenuInitShipOverviewSprites(statusMenuShipPanelLayout *);
void statusMenuWidgetParentTask(UnkTask *);

#endif
