#include "game/ship_battle/sb_command_list.h"
#include "game/ship_battle/sb_hud.h"
#include "game/graphics/text_font.h"
#include "game/memory.h"

extern void *lbl_80346F04;
extern UnkTask *lbl_803475A8;
extern sbCommandListImage *spriteImageArchiveGetImage(void *resource, s32 index);
extern const u8 sbCommandListSpecialValueText[4];
extern const char sbCommandListValueFormat[4];

sbCommandListTask *sbCommandListTaskSlots[2];

#define TASK (sbCommandListTaskSlots[0])
#define WORK (TASK->work)
#define MODELS (TASK->images->images)
#define GET(index) spriteImageArchiveGetImage(lbl_80346F04, (index))
#define SET(slot, index) (MODELS[(slot)] = GET(index))

void sbCommandListSetPageControlsVisible(u8 visible) { WORK->pageControlsVisible = visible; }
void sbCommandListSetCategoryCursorVisible(u8 visible) { WORK->categoryCursorVisible = visible; }
void sbCommandListSetEnabledRows(s8 enabledRows) { WORK->enabledRows = enabledRows; }

void sbCommandListSetRowIcons(s8 *icons)
{
    WORK->rowIcons[0] = icons[0];
    WORK->rowIcons[1] = icons[1];
    WORK->rowIcons[2] = icons[2];
    WORK->rowIcons[3] = icons[3];
    WORK->rowIcons[4] = icons[4];
    WORK->rowIcons[5] = icons[5];
}

void sbCommandListSetRowValues(s8 *rowValues)
{
    WORK->rowValues[0] = rowValues[0];
    WORK->rowValues[1] = rowValues[1];
    WORK->rowValues[2] = rowValues[2];
    WORK->rowValues[3] = rowValues[3];
    WORK->rowValues[4] = rowValues[4];
    WORK->rowValues[5] = rowValues[5];
}

void sbCommandListSetRowText(const u8 **rowText)
{
    WORK->rowText[0] = rowText[0];
    WORK->rowText[1] = rowText[1];
    WORK->rowText[2] = rowText[2];
    WORK->rowText[3] = rowText[3];
    WORK->rowText[4] = rowText[4];
    WORK->rowText[5] = rowText[5];
}

void sbCommandListSetSelectedRow(s8 row) { WORK->selectedRow = row; }
void sbCommandListSetPageIndex(s8 pageIndex) { WORK->pageIndex = pageIndex; }
void sbCommandListSetPageCount(u8 pageCount) { WORK->pageCount = pageCount; }
void sbCommandListSetSelectedCategory(s8 category) { WORK->selectedCategory = category; }
void sbCommandListSetCategoryMask(s16 mask) { WORK->categoryMask = mask; }
void sbCommandListSetMode(s8 mode) { WORK->mode = mode; }
void sbCommandListSetHidden(s8 hidden) { if (TASK != 0) WORK->hidden = hidden; }
void sbCommandListRequestDestroy(void) { TASK->stateBytes[0] = 2; }

void sbCommandListCreateTask(void)
{
    TASK = (sbCommandListTask *)taskCreateAfterCurrent(lbl_803475A8, sbCommandListTaskUpdate);
    WORK = fn_801E1C7C(0x38);
    sbCommandListSetHidden(1);
}

#pragma dont_inline on

void sbCommandListTaskUpdate(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
    case 254:
        sbCommandListInitImages();
        task->unk19[0] = 1;
        break;
    case 1:
        if (WORK->hidden == 0) {
            sbCommandListDrawPanel();
            sbCommandListDrawRows();
            sbCommandListDrawCategoryCursor();
        }
        break;
    case 2:
        task->unk19[0] = 255;
        break;
    case 255:
        task->unk18 |= 0x40;
        break;
    }
}

void sbCommandListDrawCategoryCursor(void)
{
    sbHudDrawParams draw;
    s32 i, base, mode, layer;
    f32 opacity;
    sbCommandListImage *image;
    WORK->blinkAlpha += WORK->blinkDirection / 15.0f;
    if (WORK->blinkAlpha < 0.0f || 1.0f < WORK->blinkAlpha) {
        WORK->blinkDirection *= -1;
        WORK->blinkAlpha += WORK->blinkDirection / 15.0f;
    }
    if ((s32)WORK->categoryCursorVisible == 1) {
        /* [V] The reference leaves base unchanged for other mode values. */
        switch (WORK->mode) {
        case 0: base = 0; break;
        case 1: base = 6; break;
        }
        for (i = 0; i < 2; i++) {
            if (i == 0) {
                image = GET(0x6D);
                draw.image = (s32)image;
                image->x = (WORK->selectedCategory - base) * 48 + 275;
                mode = 0;
                opacity = 1.0f;
                layer = 0;
            } else {
                image = GET(0x6E);
                draw.image = (s32)image;
                opacity = WORK->blinkAlpha;
                image->x = (WORK->selectedCategory - base) * 48 + 270;
                mode = 1;
                layer = 2;
            }
            draw.depth = -1.2f + 0.001f * (layer + 2);
            draw.angle = 1.0f;
            draw.drawFlags = 0;
            draw.blendMode = mode;
            draw.brightness = 1.0f;
            draw.alpha = opacity;
            sbHudDrawCommandImage(&draw);
        }
    }
}

/* NON_MATCHING: sbCommandListDrawRows - Row-position rematerialization and loop-counter ordering differ after width, lifetime and loop-form probes. */
void sbCommandListDrawRows(void)
{
    sbHudDrawParams draw;
    s16 y;
    const u8 *text;
    s32 lineY;
    s8 value;
    s8 i;
    BOOL enabled;
    f32 depth = textGetPriority();
    textSetPriority(-1.199f);
    for (i = 0, y = 0; i < 6; i++, y += 24) {
        textPushColor();
        text = WORK->rowText[i];
        if (text != 0) {
            lineY = (s16)y;
            value = WORK->rowValues[i];
            switch (WORK->rowIcons[i]) {
            case 0: SET(11, 0x40); break;
            case 1: SET(11, 0x41); break;
            case 2: SET(11, 0x42); break;
            case 3: SET(11, 0x43); break;
            case 4: SET(11, 0x44); break;
            case 5: SET(11, 0x45); break;
            case 6: SET(11, 0x46); break;
            case 7: SET(11, 0x47); break;
            case 8: SET(11, 0x54); break;
            case 9: SET(11, 0x55); break;
            case 10: SET(11, 0x61); break;
            case 11: SET(11, 0x71); break;
            case 12: SET(11, 0x62); break;
            case 13: SET(11, 0x88); break;
            default: SET(11, 0x47); break;
            }
            lineY += 301;
            draw.image = (s32)MODELS[11];
            ((sbCommandListImage *)draw.image)->x = 284.0f;
            ((sbCommandListImage *)draw.image)->y = lineY;
            draw.depth = -1.199f;
            draw.angle = 1.0f;
            draw.drawFlags = 0;
            draw.blendMode = 0;
            enabled = (u8)((WORK->enabledRows & (1 << i)) != 0);
            if (enabled == 1) {
                draw.brightness = 1.0f;
                textSetColor(0xFFC8C8C8);
            } else {
                draw.brightness = 0.5f;
                textSetColor(0xFF606060);
            }
            draw.alpha = 1.0f;
            sbHudDrawCommandImage(&draw);
            textQueueString(324, lineY, text);
            if (value != -1) {
                if (value == -2) textQueueString(540, lineY, sbCommandListSpecialValueText);
                else textPrintf(540, lineY, sbCommandListValueFormat, value);
            }
        }
        textPopColor(1);
    }
    textSetPriority(depth);
}

__declspec(section ".sdata2") const u8 sbCommandListSpecialValueText[4] = {0x82, 0x64, 0, 0};
__declspec(section ".sdata2") const char sbCommandListValueFormat[4] = "%2d";

void sbCommandListDrawPanel(void)
{
    sbHudDrawParams draw;
    s32 i;
    f32 opacity;
    s32 mode;
    for (i = 0; i < 16; i++) {
        if (i >= 0 && i < 9) {
        } else if (i >= 9 && i < 11) {
            draw.image = (s32)MODELS[i];
            if (i == 9) {
                if (WORK->mode == 2) continue;
                switch (WORK->selectedCategory) {
                case 0:
                    if (WORK->mode == 3) MODELS[i]->quads->color = 0xC8101010;
                    else MODELS[i]->quads->color = 0xC8004000;
                    break;
                case 1: MODELS[i]->quads->color = 0xC8400000; break;
                case 2: MODELS[i]->quads->color = 0xC820002A; break;
                case 3: MODELS[i]->quads->color = 0xC8000040; break;
                case 4: MODELS[i]->quads->color = 0xC82A2000; break;
                case 5: MODELS[i]->quads->color = 0xDC101820; break;
                case 6:
                case 7: ((sbCommandListImage *)draw.image)->quads->color = 0xC8101010; break;
                case 8:
                case 9:
                default: ((sbCommandListImage *)draw.image)->quads->color = 0xC8101010; break;
                }
                draw.depth = -1.3f + 0.001f * i;
                draw.angle = 1.0f;
                draw.drawFlags = 0;
                draw.blendMode = 0;
                draw.brightness = 1.0f;
                draw.alpha = 1.0f;
                sbHudDrawCommandImage(&draw);
            } else {
                switch ((u8)WORK->mode) {
                case 2: draw.image = (s32)GET(0x2B); break;
                default: draw.image = (s32)GET(0x20); break;
                }
                draw.depth = -1.3f + 0.001f * i;
                draw.angle = 1.0f;
                draw.drawFlags = 0;
                draw.blendMode = 0;
                draw.brightness = 1.0f;
                draw.alpha = 1.0f;
                sbHudDrawCommandImage(&draw);
            }
        } else if (i >= 11 && i < 12) {
        } else if (i >= 12 && i < 15) {
            if ((s32)WORK->pageControlsVisible != 1 || (s32)WORK->pageCount == 1) continue;
            draw.image = (s32)MODELS[i];
            draw.depth = -1.288f + 2.0f * (0.0001f * i);
            if (i != 14) { mode = 0; opacity = 1.0f; }
            else { mode = 1; opacity = WORK->blinkAlpha; }
            draw.angle = 1.0f;
            draw.drawFlags = 0;
            draw.blendMode = mode;
            draw.brightness = 1.0f;
            draw.alpha = opacity;
            sbHudDrawCommandImage(&draw);
        } else if (i >= 15) {
            if (WORK->selectedRow == -1) continue;
            draw.image = (s32)MODELS[i];
            MODELS[i]->y = WORK->selectedRow * 24 + 298;
            draw.depth = -1.1989f;
            draw.angle = 1.0f;
            draw.drawFlags = 0;
            draw.blendMode = 1;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
            sbHudDrawCommandImage(&draw);
        }
    }
    for (i = 0; i < 16; i++) {
        if (i >= 0 && i < 9 && (s32)(u8)((WORK->categoryMask & (1 << i)) != 0) == 1) {
            draw.image = (s32)MODELS[i];
            if (i == WORK->selectedCategory) draw.depth = -1.2f;
            else draw.depth = -1.3f;
            draw.angle = 1.0f;
            draw.drawFlags = 0;
            draw.blendMode = 0;
            draw.brightness = 1.0f;
            draw.alpha = 1.0f;
            sbHudDrawCommandImage(&draw);
        }
    }
}

void sbCommandListInitImages(void)
{
    TASK->images = fn_801E1C7C(0x40);
    SET(0, 0x38);
    SET(1, 0x39);
    SET(2, 0x3A);
    SET(3, 0x3B);
    SET(4, 0x3C);
    SET(5, 0x3D);
    SET(6, 0x3E);
    SET(7, 0x3F);
    SET(8, 0x20);
    SET(9, 0x1F);
    SET(10, 0x20);
    SET(11, 0x40);
    SET(12, 0x34);
    SET(13, 0x36);
    SET(14, 0x37);
    SET(15, 0x48);
    sbCommandListReset();
}

void sbCommandListReset(void)
{
    WORK->mode = 0;
    WORK->categoryMask = 0x3F;
    WORK->selectedCategory = 0;
    WORK->pageCount = 1;
    WORK->pageIndex = 0;
    WORK->selectedRow = 0;
    WORK->rowText[0] = 0; WORK->rowValues[0] = -1; WORK->rowIcons[0] = 7;
    WORK->rowText[1] = 0; WORK->rowValues[1] = -1; WORK->rowIcons[1] = 7;
    WORK->rowText[2] = 0; WORK->rowValues[2] = -1; WORK->rowIcons[2] = 7;
    WORK->rowText[3] = 0; WORK->rowValues[3] = -1; WORK->rowIcons[3] = 7;
    WORK->rowText[4] = 0; WORK->rowValues[4] = -1; WORK->rowIcons[4] = 7;
    WORK->rowText[5] = 0; WORK->rowValues[5] = -1; WORK->rowIcons[5] = 7;
    WORK->pageControlsVisible = 0;
    WORK->categoryCursorVisible = 0;
    WORK->blinkDirection = -1;
    WORK->blinkAlpha = 1.0f;
}

#pragma dont_inline reset
