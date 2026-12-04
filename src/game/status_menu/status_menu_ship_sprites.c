#include "game/status_menu/status_menu_ship_sprites.h"

/* [V] All functions and data match under objdiff. A C-link trial fails because
 * MWCC aligns the generated .data table to eight bytes, moving its assigned
 * start from 802EB124 to 802EB128. Keep the assembly fallback until the lead
 * resolves section emission or the inferred historical data boundary. */

extern void *lbl_803470E8;
extern void *lbl_803470F0;
extern void *lbl_803470F4;
extern void *spriteImageArchiveGetImage(void *, s32);
extern void initAllocSpriteGroupArrays(statusMenuShipPanelLayout *, s8, s8, s8);
extern void *spriteSetSlotInGroup(statusMenuShipPanelLayout *, s8, void *, s16, s16, s8);

void statusMenuInitShipDetailSprites(statusMenuShipPanelLayout *work, s32 panelKind)
{
    work->depth = -6190.0f;
    work->angle = 0.0f;
    work->unk10 = 1.0f;
    work->unk14 = 0.0f;
    work->alpha = 1.0f;
    work->alphaOffset = 0.0f;
    work->blendMode = 0;
    work->drawFlags = 0;
    initAllocSpriteGroupArrays(work, 1, 1, 1);
    switch (panelKind) {
    case 1:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x58), 6, 30, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 4);
        break;
    case 2:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 4);
        break;
    case 3:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x58), 6, 30, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 1);
        break;
    case 4:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 1);
        break;
    case 15:
    case 16:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 4), 8, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 4);
        break;
    case 5:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x3B), 6, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 4);
        break;
    case 6:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x3B), 6, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 1);
        break;
    case 7:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x3B), 18, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 1);
        break;
    case 8:
    case 13:
    case 14:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 4), 6, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 1);
        break;
    case 9:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x3B), 6, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 4);
        break;
    case 10:
        spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 0x3B), 6, 6, 2);
        work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 4);
        break;
    }
    work->group1Images[0] = spriteImageArchiveGetImage(lbl_803470E8, 2);
    work->group1Positions[0].x = 0.0f;
    work->group1Positions[0].y = 0.0f;
    work->group0Images[0] = spriteImageArchiveGetImage(lbl_803470F0, 10);
    work->group0Positions[0].x = 0.0f;
    work->group0Positions[0].y = 0.0f;
}

void statusMenuInitShipOverviewSprites(statusMenuShipPanelLayout *work)
{
    work->depth = -7390.0f;
    work->angle = 0.0f;
    work->unk10 = 1.0f;
    work->unk14 = 0.0f;
    work->alpha = 1.0f;
    work->alphaOffset = 0.0f;
    work->blendMode = 0;
    work->drawFlags = 0;
    initAllocSpriteGroupArrays(work, 2, 1, 1);
    spriteSetSlotInGroup(work, 0, spriteImageArchiveGetImage(lbl_803470F4, 2), 0x55, 30, 2);
    work->group1Images[0] = spriteImageArchiveGetImage(lbl_803470E8, 1);
    work->group1Positions[0].x = 0.0f;
    work->group1Positions[0].y = 0.0f;
    work->group0Images[0] = spriteImageArchiveGetImage(lbl_803470F0, 8);
    work->group0Positions[0].x = 0.0f;
    work->group0Positions[0].y = 0.0f;
    work->group0Images[1] = spriteImageArchiveGetImage(lbl_803470F0, 30);
    work->group0Positions[1].x = 24.0f;
    work->group0Positions[1].y = -2.0f;
    work->lowerEdgeImage = spriteImageArchiveGetImage(lbl_803470F0, 1);
}

void statusMenuWidgetParentTask(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
    case 1:
        break;
    case 0xFE:
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
}
