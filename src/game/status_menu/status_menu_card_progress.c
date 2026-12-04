#include "game/status_menu/status_menu_card_progress.h"

extern SpriteImageArchive *lbl_803470F0, *lbl_803470F4;
extern const statusMenuProgressGaugeLayout lbl_802EBC90[];
extern const s32 lbl_802EBB94[][2];
extern statusMenuCardProgressView lbl_803081CC[];
extern s32 lbl_80347120, lbl_8034757C;
extern s8 lbl_803467D8;
extern f32 lbl_80347158;
extern const f32 lbl_8034B538, lbl_8034B548, lbl_8034B54C;
extern const f64 lbl_8034B540;

/* ORIGINAL_BUG: statusMenuDrawCardProgressGauge - a zero bytesTotal outside mode 9 leaves fillRatio unassigned; selectors outside 0..1 leave sprites[2] and sprites[3] unwritten before use. */
/* NON_MATCHING: statusMenuDrawCardProgressGauge - two forms tried; conversion stack slots enlarge the frame and direction-update/draw-call scheduling and registers differ. */
void statusMenuDrawCardProgressGauge(StatusMenuWidget *widget)
{
    SpriteImage *sprites[4];
    f32 fillRatio;
    f32 fillWidth;
    f32 positionX, positionY;
    s32 rawX = (s32)widget->unk8.unk24;
    s32 rawY = (s32)widget->unk8.unk28;
    s16 x, y;
    statusMenuVmPanelConfig *gaugeConfig = widget->unkBC;
    statusMenuCardProgressView *cardProgress;
    s32 cardChannel;
    u32 color;
    s16 spriteIndex;

    sprites[0] = spriteImageArchiveGetImage(lbl_803470F4, 0x50);
    sprites[1] = spriteImageArchiveGetImage(lbl_803470F4, 0x51);
    switch (gaugeConfig->mode) {
    case 0:
        sprites[2] = spriteImageArchiveGetImage(lbl_803470F0, 0x69);
        sprites[3] = spriteImageArchiveGetImage(lbl_803470F4, 0x4F);
        break;
    case 1:
        sprites[2] = spriteImageArchiveGetImage(lbl_803470F4, 0x4F);
        sprites[3] = spriteImageArchiveGetImage(lbl_803470F0, 0x69);
        break;
    }
    x = rawX;
    y = rawY;
    positionX = (f32)(s16)(x + lbl_802EBC90[gaugeConfig->mode].points[0].x);
    positionY = (f32)(s16)(y + lbl_802EBC90[gaugeConfig->mode].points[0].y);
    sprites[0]->x = positionX;
    sprites[0]->y = positionY;
    positionX = (f32)(s16)(x + lbl_802EBC90[gaugeConfig->mode].points[1].x);
    positionY = (f32)(s16)(y + lbl_802EBC90[gaugeConfig->mode].points[1].y);
    sprites[1]->x = positionX;
    sprites[1]->y = positionY;
    if (lbl_80347120 == 0) cardChannel = lbl_802EBB94[lbl_8034757C][0];
    else cardChannel = lbl_802EBB94[lbl_8034757C][1];
    cardProgress = &lbl_803081CC[cardChannel];
    if (cardProgress->bytesTotal != 0) fillRatio = (f32)cardProgress->bytesTransferred / (f32)cardProgress->bytesTotal;
    switch (cardProgress->mode) {
    case 11:
        color = 0xFF0080FF;
        break;
    case 12:
    case 13:
        color = 0xFFFF8000;
        break;
    case 9:
        lbl_80347158 = lbl_8034B538 * (f32)lbl_803467D8 + lbl_80347158;
        if (lbl_80347158 < lbl_8034B53C || lbl_8034B540 < lbl_80347158) {
            lbl_803467D8 = -lbl_803467D8;
            lbl_80347158 = lbl_8034B538 * (f32)lbl_803467D8 + lbl_80347158;
        }
        fillRatio = lbl_80347158;
        color = 0xFFFF80FF;
        break;
    default:
        color = 0;
        break;
    }
    fillWidth = lbl_8034B548 * fillRatio + lbl_8034B53C;
    sprites[1]->quads[0].x1 = fillWidth;
    sprites[1]->quads[1].x1 = fillWidth;
    sprites[1]->quads[0].color = color;
    sprites[1]->quads[1].color = color;
    positionX = (f32)(s16)(x + lbl_802EBC90[gaugeConfig->mode].points[2].x);
    positionY = (f32)(s16)(y + lbl_802EBC90[gaugeConfig->mode].points[2].y);
    sprites[2]->x = positionX;
    sprites[2]->y = positionY;
    positionX = (f32)(s16)(x + lbl_802EBC90[gaugeConfig->mode].points[3].x);
    positionY = (f32)(s16)(y + lbl_802EBC90[gaugeConfig->mode].points[3].y);
    sprites[3]->x = positionX;
    sprites[3]->y = positionY;
    for (spriteIndex = 0; spriteIndex < 4; spriteIndex++) {
        if ((s32)((u32)gaugeConfig->mode + 2) == spriteIndex) {
            spriteDrawImageQuadsWithStateDefaultTexture(sprites[spriteIndex], widget->unk74.unkC, widget->unk74.unk8, 1,
                        lbl_8034B54C * (f32)(spriteIndex + 1) + widget->unk74.unk0,
                        widget->unk74.unk4, lbl_8034B550, widget->unk74.unk18 + widget->unk74.unk1C);
        } else {
            spriteDrawFieldImageTilesWithState(sprites[spriteIndex], widget->unk74.unkC, widget->unk74.unk8,
                        lbl_8034B54C * (f32)(spriteIndex + 1) + widget->unk74.unk0,
                        widget->unk74.unk4, lbl_8034B550, widget->unk74.unk18 + widget->unk74.unk1C);
        }
    }
}
