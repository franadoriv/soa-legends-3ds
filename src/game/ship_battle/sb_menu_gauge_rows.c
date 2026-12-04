#include "game/ship_battle/sb_menu_gauge_rows.h"
#include "game/system/main.h"
#include "game/effect/eff_screen_sprite_shield.h"
#include "game/ship_battle/sb_hud.h"
#include "game/collision/collision_and_sprites.h"

extern SpriteImageArchive *lbl_80346F00;
extern void fn_8028A56C(sbMenuGaugeVertex *, s32);
extern void fn_8028A6B8(void);
extern void fn_8028A6BC(s32);
extern void fn_80290ED4(mainScreenVertex *, s32, s32);

#define GAUGE (lbl_80346F50[0])

/* ORIGINAL_BUG: sbMenuDrawGaugeRows - the active-line triangle writes depth/color three times to vertex 0, leaving vertices 1 and 2 depth/color unwritten when fn_80290ED4 reads them; the gauge ratio also divides by an unchecked maximum. */
/* NON_MATCHING: sbMenuDrawGaugeRows - two source forms leave different stack/register allocation, folded zero UV conversions and floating-pool layout; all rendering paths were reviewed against the assembly. */
void sbMenuDrawGaugeRows(void)
{
    sbMenuGaugeVertex texturedQuad[4];
    mainScreenVertex connectorTriangle[3];
    MenuDraw drawParams;
    MenuGaugeWork *gaugeWork;
    MenuGaugeLine *gaugeRow;
    MenuImageColor *material;
    f32 pulseAlpha, top, bottom, left, right, rowY, brightness;
    f32 depth, fillRatio, barWidth, colorFactor;
    s16 u0, u1, v0, v1, v2, v3;
    s32 rowIndex, partIndex, rowOffsetY, barY, iconY, connectorTopY, connectorBottomY;
    s32 dimmedRows, dimmedRowBit, enabledRows, rowBit, textureIndex, rowState, currentValue;
    u32 pulseColor, quadColor;
    u8 red, green;
    s8 linkedRowIndex;

    gaugeWork = GAUGE->work;
    dimmedRows = gaugeWork->dimmedRowMask;
    pulseAlpha = gaugeWork->pulseAlpha + (lbl_8034A5C8 * (f32)gaugeWork->pulseDirection) / 30.0f;
    if (pulseAlpha < 0.04f || pulseAlpha > 0.4f) {
        gaugeWork->pulseDirection = (u8)gaugeWork->pulseDirection * -1;
        pulseAlpha += (lbl_8034A5C8 * (f32)GAUGE->work->pulseDirection) / 30.0f;
    }
    rowOffsetY = 0;
    enabledRows = gaugeWork->visibleRowMask;
    rowIndex = 0;
    GAUGE->work->pulseAlpha = pulseAlpha;
    barY = 98;
    iconY = 74;
    connectorTopY = 72;
    connectorBottomY = 90;
    pulseColor = ((u32)(255.0f * pulseAlpha) << 24) | 0x00FF9632;
    do {
        rowBit = 1 << rowIndex;
        if ((s32)((enabledRows & rowBit) != 0) == 1) {
            gaugeRow = &GAUGE->work->lines[rowIndex];
            textureIndex = gaugeRow->textureIndex;
            fn_80299040(gaugeRow->textureList);
            fn_80298FE4(textureIndex);
            dimmedRowBit = dimmedRows & rowBit;
            rowState = GAUGE->work->lines[rowIndex].highlightMode;
            rowY = 74.0f + (f32)rowOffsetY;
            partIndex = 0;
            do {
                switch (partIndex) {
                case 0:
                    u0 = 0;
                    u1 = 128;
                    v0 = 0;
                    v1 = 128;
                    v2 = 0;
                    v3 = 128;
                    left = 598.0f;
                    right = 630.0f;
                    top = rowY;
                    bottom = 32.0f + rowY;
                    break;
                case 1:
                    u0 = 0;
                    u1 = 256;
                    v0 = 128;
                    v1 = 192;
                    v2 = 128;
                    v3 = 192;
                    left = 502.0f;
                    top = 6.0f + rowY;
                    right = 566.0f;
                    bottom = 16.0f + top;
                    break;
                case 2:
                    u0 = 0;
                    u1 = 128;
                    v0 = 192;
                    v1 = 256;
                    v2 = 192;
                    v3 = 256;
                    top = 6.0f + rowY;
                    bottom = 16.0f + top;
                    left = 566.0f;
                    right = 598.0f;
                    break;
                default:
                    u0 = 0;
                    u1 = 128;
                    v0 = 0;
                    v1 = 128;
                    v2 = 0;
                    v3 = 128;
                    top = rowY;
                    bottom = 32.0f + rowY;
                    left = 598.0f;
                    right = 630.0f;
                    break;
                }
                texturedQuad[0].x = left;
                texturedQuad[0].y = top;
                texturedQuad[0].u = 0.003921569f * (f32)u0;
                texturedQuad[0].v = 0.003921569f * (f32)v0;
                texturedQuad[1].x = left;
                texturedQuad[1].y = bottom;
                texturedQuad[1].u = 0.003921569f * (f32)u0;
                texturedQuad[1].v = 0.003921569f * (f32)v1;
                texturedQuad[2].x = right;
                texturedQuad[2].y = top;
                texturedQuad[2].u = 0.003921569f * (f32)u1;
                texturedQuad[2].v = 0.003921569f * (f32)v2;
                texturedQuad[3].x = right;
                texturedQuad[3].y = bottom;
                texturedQuad[3].u = 0.003921569f * (f32)u1;
                texturedQuad[3].v = 0.003921569f * (f32)v3;
                depth = priorityToDepth(-1.1f);
                quadColor = 0xFFFFFFFF;
                if ((s32)(dimmedRowBit != 0) == 1) quadColor = 0xFF808080;
                texturedQuad[0].depth = depth;
                texturedQuad[0].color = quadColor;
                texturedQuad[1].depth = depth;
                texturedQuad[1].color = quadColor;
                texturedQuad[2].depth = depth;
                texturedQuad[2].color = quadColor;
                texturedQuad[3].depth = depth;
                texturedQuad[3].color = quadColor;
                fn_8028A6BC(1);
                fn_8028A56C(texturedQuad, 4);
                fn_8028A6B8();
                partIndex++;
            } while (partIndex < 3);
            if ((s32)(dimmedRowBit != 0) == 1) brightness = 0.5f;
            else brightness = 1.0f;
            partIndex = 0;
            do {
                switch (partIndex) {
                case 0:
                    drawParams.image = GAUGE->images[partIndex];
                    drawParams.image->x = 502.0f;
                    drawParams.image->y = (f32)barY;
                    drawParams.depth = 0.001f * (f32)partIndex + -1.1f;
                    drawParams.scale = 1.0f;
                    drawParams.mode = 0;
                    drawParams.tint = 0;
                    drawParams.brightness = brightness;
                    drawParams.alpha = 1.0f;
                    break;
                case 1:
                    gaugeRow = &GAUGE->work->lines[rowIndex];
                    currentValue = gaugeRow->currentValue;
                    fillRatio = (f32)currentValue / (f32)gaugeRow->maximumValue;
                    drawParams.image = GAUGE->images[partIndex];
                    drawParams.image->x = 518.0f;
                    barWidth = 80.0f * fillRatio;
                    drawParams.image->y = (f32)barY;
                    material = drawParams.image->material;
                    material->right = material->left + barWidth;
                    if (fillRatio > 0.5f) {
                        colorFactor = 1.0f - fillRatio;
                        red = (u32)(s32)(376.0f * colorFactor) + 32U;
                        green = 250U - (u32)(s32)(100.0f * colorFactor);
                    } else {
                        colorFactor = -(2.0f * fillRatio - 1.0f);
                        red = (u32)(s32)(30.0f * colorFactor) + 220U;
                        green = 200U - (u32)(s32)(168.0f * colorFactor);
                    }
                    drawParams.image->material->color = ((u32)red << 16) + ((u32)green << 8) + 0x20U + 0xFA000000U;
                    material = drawParams.image->material;
                    material->right = material->left + barWidth;
                    material = drawParams.image->material;
                    if (material->right == material->left && currentValue != 0) {
                        material->right = 1.0f + material->left;
                    }
                    drawParams.scale = 1.0f;
                    drawParams.mode = 0;
                    drawParams.tint = 1;
                    drawParams.depth = 0.01f * (f32)partIndex + -1.1f;
                    drawParams.brightness = brightness;
                    drawParams.alpha = 1.0f;
                    break;
                case 2:
                    drawParams.image = GAUGE->images[partIndex];
                    drawParams.image->x = 598.0f;
                    drawParams.image->y = (f32)iconY;
                    drawParams.depth = 0.001f * (f32)partIndex + -1.1f;
                    drawParams.scale = 1.0f;
                    drawParams.mode = 0;
                    drawParams.tint = 0;
                    drawParams.brightness = brightness;
                    drawParams.alpha = 1.0f;
                    break;
                }
                sbHudDrawGaugeImage((sbHudDrawParams *)&drawParams);
                partIndex++;
            } while (partIndex < 3);
            if ((s32)(dimmedRowBit != 0) == 1) {
                drawParams.image = (MenuImage *)spriteImageArchiveGetImage(lbl_80346F00, 3);
                drawParams.image->x = 598.0f;
                drawParams.image->y = (f32)iconY;
                drawParams.depth = -1.097f;
                drawParams.scale = 1.0f;
                drawParams.mode = 0;
                drawParams.tint = 0;
                drawParams.brightness = 1.0f;
                drawParams.alpha = 1.0f;
                sbHudDrawGaugeImage((sbHudDrawParams *)&drawParams);
            }
            if (rowState == 1) {
                drawParams.image = (MenuImage *)spriteImageArchiveGetImage(lbl_80346F00, 4);
                drawParams.image->material->color = pulseColor;
                drawParams.image->x = 500.0f;
                drawParams.image->y = (f32)connectorTopY;
                drawParams.depth = -1.0960001f;
                drawParams.scale = 1.0f;
                drawParams.mode = 0;
                drawParams.tint = 1;
                drawParams.brightness = 1.0f;
                drawParams.alpha = 1.0f;
                sbHudDrawGaugeImage((sbHudDrawParams *)&drawParams);
                linkedRowIndex = (s8)GAUGE->work->lines[rowIndex].linkedMenuRow;
                if (linkedRowIndex != -1) {
                    connectorTriangle[0].x = 344.0f;
                    connectorTriangle[0].y = 120.0f + (f32)(linkedRowIndex * 25);
                    connectorTriangle[1].x = 500.0f;
                    connectorTriangle[1].y = (f32)connectorTopY;
                    connectorTriangle[2].x = 500.0f;
                    connectorTriangle[2].y = (f32)connectorBottomY;
                    depth = priorityToDepth(-1.1f);
                    connectorTriangle[0].color = pulseColor;
                    connectorTriangle[0].z = depth;
                    connectorTriangle[0].color = pulseColor;
                    connectorTriangle[0].z = depth;
                    connectorTriangle[0].color = pulseColor;
                    connectorTriangle[0].z = depth;
                    fn_80290ED4(connectorTriangle, 3, 1);
                }
            }
        }
        rowIndex++;
        rowOffsetY += 48;
        barY += 48;
        iconY += 48;
        connectorTopY += 48;
        connectorBottomY += 48;
    } while (rowIndex < 4);
}
