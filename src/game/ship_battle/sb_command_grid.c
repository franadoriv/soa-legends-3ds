#include "game/ship_battle/sb_command_grid.h"
#include "game/memory.h"

extern void *lbl_80346F04, *lbl_80346F08;
extern UnkTask *lbl_803475A8;
extern sbCommandGridPartyStateView lbl_8030B4D4;
extern s32 lbl_80347620;
extern sbCommandGridImageView *spriteImageArchiveGetImage(void *, s32);
extern void sbHudDrawCommandImage(sbCommandGridDrawParams *);

/* [V] The private eight-byte sbss object contains the task pointer and one
 * unused word. Keeping them together preserves the original symbol extent. */
sbCommandGridTask *sbCommandGridTaskStorage[2];
#define MENU (sbCommandGridTaskStorage[0])
#define W (MENU->work)
#define IMAGE(id) spriteImageArchiveGetImage(lbl_80346F04, (id))

void sbCommandGridSetPartyCount(s8 partyCount)
{
    W->partyCount = partyCount;
    if (partyCount == 3) {
        MENU->backgrounds[0] = spriteImageArchiveGetImage(lbl_80346F04, 0x52);
        MENU->backgrounds[1] = spriteImageArchiveGetImage(lbl_80346F04, 0x53);
    } else {
        MENU->backgrounds[0] = spriteImageArchiveGetImage(lbl_80346F08, 0x52);
        MENU->backgrounds[1] = spriteImageArchiveGetImage(lbl_80346F08, 0x53);
    }
}

void sbCommandGridSetSelectedRow(s8 selectedRow) { W->selectedRow = selectedRow; }

void sbCommandGridSetCharacters(const s8 *characters)
{
    W->characters[0] = characters[0];
    W->characters[1] = characters[1];
    W->characters[2] = characters[2];
    W->characters[3] = characters[3];
}

void sbCommandGridSetCursorRow(s8 row) { W->cursorRow = row; }
void sbCommandGridSetCursorHidden(s8 hidden) { W->hideCursor = hidden; }
void sbCommandGridSetCellHighlight(s8 column, s8 row, s8 highlight)
{
    W->highlights[column][row] = highlight;
}
void sbCommandGridSetBaseIcon(s8 column, s8 row, s8 icon)
{
    W->icons[column][row][0] = icon;
}
/* NON_MATCHING: sbCommandGridUpdateCell - pass 1: typed signed grid indices change register scheduling after two forms; both byte stores and their order are preserved. */
void sbCommandGridUpdateCell(const sbCommandGridCellUpdate *update)
{
    u8 column = update->column;
    u8 row = update->row;
    W->icons[(s8)column][(s8)row][update->layer] = update->icon;
    W->highlights[(s8)column][(s8)row] = update->highlight;
}
void sbCommandGridSetHidden(s8 hidden)
{
    if (MENU != 0) W->hidden = hidden;
}
void sbCommandGridRequestDestroy(void) { MENU->stateBytes[0] = 2; }
void sbCommandGridCreateTask(void)
{
    MENU = (sbCommandGridTask *)taskCreateAfterCurrent(lbl_803475A8, sbCommandGridTaskUpdate);
    MENU->work = fn_801E1C7C(0xB0);
    if (MENU != 0) W->hidden = 1;
}

void sbCommandGridTaskUpdate(UnkTask *task)
{
    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        MENU->backgrounds = fn_801E1C7C(8);
        MENU->backgrounds[0] = IMAGE(0x52);
        MENU->backgrounds[1] = IMAGE(0x53);
        sbCommandGridInit();
        task->unk19[0] = 1;
        break;
    case 1:
        if (W->hidden == 0) {
            sbCommandGridDrawBackground();
            sbCommandGridDrawIconsAndCursor();
            sbCommandGridDrawCharacters();
        }
        break;
    case 2:
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
}

/* NON_MATCHING: sbCommandGridDrawCharacters - pass 2: depth calculation still differs in floating-point registers; split-depth trials match this function but alter another function's literal-pool score. */
void sbCommandGridDrawCharacters(void)
{
    sbCommandGridDrawParams draw;
    sbCommandGridImageView *image;
    f32 depth;
    f32 brightness;
    s32 y;
    s8 rowIndex;
    /* [V] add wraps as a word before signed-to-single conversion; fmadds
     * rounds the product plus -1.2 once, then fadds adds 0.0002. */
    depth = 0.0002f + (0.0001f * (f32)(s32)((u32)MENU->backgrounds[0]->quadCount +
              (u32)MENU->backgrounds[1]->quadCount) + -1.2f);
    for (rowIndex = 0, y = 0x6D; rowIndex < 4; y += 25, rowIndex++) {
        if (W->characters[rowIndex] == -1) continue;
        switch (W->characters[rowIndex]) {
        case 0: image = IMAGE(0x72); break;
        case 1: image = IMAGE(0x73); break;
        case 2: image = IMAGE(0x74); break;
        case 3: image = IMAGE(0x75); break;
        case 4: image = IMAGE(0x76); break;
        case 5: image = IMAGE(0x77); break;
        default: image = IMAGE(0x72); break;
        }
        image->x = 216.0f;
        image->y = (f32)y;
        brightness = rowIndex == W->selectedRow ? 1.0f : 0.5f;
        draw.image = image;
        draw.depth = depth;
        draw.angle = 1.0f;
        draw.drawFlags = 0;
        draw.blendMode = 0;
        draw.brightness = brightness;
        draw.alpha = 1.0f;
        sbHudDrawCommandImage(&draw);
    }
}

/* NON_MATCHING: sbCommandGridDrawIconsAndCursor - pass 1: typed grid and draw requests preserve all cases and NaN paths; loop/register layout and compiler switch/pool relocations differ. */
void sbCommandGridDrawIconsAndCursor(void)
{
    sbCommandGridDrawParams draw;
    sbCommandGridWork *work;
    sbCommandGridImageView *image;
    f32 depth, highlightDepth, alpha;
    s8 column, row, layer, highlight;
    s32 x = 250;
    s32 y;
    u32 color;

    work = W;
    work->pulseAlpha = work->pulseAlpha + (0.54f * (f32)work->pulseDirection) / 15.0f;
    depth = 0.0001f * (f32)(s32)((u32)MENU->backgrounds[0]->quadCount +
              (u32)MENU->backgrounds[1]->quadCount) + -1.2f;
    work = W;
    /* [V] blt then reversed-operand bare bge: unordered skips reversal. */
    if (work->pulseAlpha < 0.16f || work->pulseAlpha > 0.7f) {
        work->pulseDirection = (s8)-(u8)work->pulseDirection;
        work = W;
        work->pulseAlpha = work->pulseAlpha + (0.54f * (f32)work->pulseDirection) / 15.0f;
    }
    highlightDepth = 0.0004f + depth;
    for (column = 0; column < 8; column++, x += 25) {
        y = 109;
        for (row = 0; row < 4; row++, y += 25) {
            highlight = W->highlights[column][row];
            for (layer = 0; layer < 4; layer++) {
                if (W->icons[column][row][layer] == -1) continue;
                switch (W->icons[column][row][layer]) {
                case 0: image = IMAGE(0x54); break;
                case 1: image = IMAGE(0x55); break;
                case 2: image = IMAGE(0x56); break;
                case 3: image = IMAGE(0x57); break;
                case 4: image = IMAGE(0x58); break;
                case 5: image = IMAGE(0x59); break;
                case 6: image = IMAGE(0x5B); break;
                case 7: image = IMAGE(0x5A); break;
                case 8: image = IMAGE(0x5C); break;
                case 9: image = IMAGE(0x5D); break;
                case 10: image = IMAGE(0x5E); break;
                case 11: image = IMAGE(0x5F); break;
                case 12: image = IMAGE(0x60); break;
                case 13: image = IMAGE(0x61); break;
                case 14: image = IMAGE(0x62); break;
                case 15: image = IMAGE(0x71); break;
                case 16: image = IMAGE(0x63); break;
                case 17: image = IMAGE(0x78); break;
                case 18: image = IMAGE(0x79); break;
                case 19: image = IMAGE(0x7F); break;
                case 20: image = IMAGE(0x80); break;
                case 21: image = IMAGE(0x81); break;
                case 22: image = IMAGE(0x89); break;
                case 23: image = IMAGE(0x8A); break;
                case 24: image = IMAGE(0x8B); break;
                case 25: image = IMAGE(0x88); break;
                default: image = IMAGE(0x54); break;
                }
                image->x = (f32)x;
                image->y = (f32)y;
                draw.image = image;
                draw.depth = 0.0001f * (f32)layer + depth;
                draw.angle = 1.0f;
                draw.drawFlags = 0;
                draw.blendMode = 0;
                draw.brightness = 1.0f;
                draw.alpha = 1.0f;
                if (image == IMAGE(0x63)) lbl_80347620 = 1;
                sbHudDrawCommandImage(&draw);
                lbl_80347620 = 0;
            }
            if (highlight != -1) {
                image = IMAGE(0x6C);
                switch (highlight) {
                case 1: color = 0x28808040; alpha = 1.0f; break;
                case 2: color = 0xB4404080; alpha = 1.0f; break;
                case 0: color = 0xB4808040; alpha = W->pulseAlpha; break;
                default: color = 2; alpha = 1.0f; break;
                }
                image->x = (f32)x;
                image->y = (f32)y;
                image->quads->argb = color;
                draw.image = image;
                draw.depth = highlightDepth;
                draw.angle = 1.0f;
                draw.drawFlags = 0;
                draw.blendMode = 1;
                draw.brightness = 1.0f;
                draw.alpha = alpha;
                sbHudDrawCommandImage(&draw);
            }
        }
    }
    if (W->hideCursor == 0) {
        if (W->partyCount == 3) image = spriteImageArchiveGetImage(lbl_80346F04, 0x6F);
        else image = spriteImageArchiveGetImage(lbl_80346F08, 0x6F);
        image->x = 235.0f;
        image->y = (f32)(W->cursorRow * 25 + 114);
        draw.image = image;
        draw.depth = -1.1f;
        draw.angle = 1.0f;
        draw.drawFlags = 0;
        draw.blendMode = 0;
        draw.brightness = 1.0f;
        draw.alpha = 1.0f;
        sbHudDrawCommandImage(&draw);
        alpha = W->pulseAlpha;
        if (W->partyCount == 3) image = spriteImageArchiveGetImage(lbl_80346F04, 0x70);
        else image = spriteImageArchiveGetImage(lbl_80346F08, 0x70);
        image->x = 230.0f;
        image->y = (f32)(W->cursorRow * 25 + 109);
        draw.image = image;
        draw.depth = -1.0998f;
        draw.angle = 1.0f;
        draw.drawFlags = 0;
        draw.blendMode = 1;
        draw.brightness = 1.0f;
        draw.alpha = alpha;
        sbHudDrawCommandImage(&draw);
    }
}

void sbCommandGridDrawBackground(void)
{
    sbCommandGridDrawParams draw;
    s32 backgroundIndex;
    for (backgroundIndex = 0; backgroundIndex < 2; backgroundIndex++) {
        draw.image = MENU->backgrounds[backgroundIndex];
        draw.depth = sbCommandGridBaseDepth;
        draw.angle = 1.0f;
        draw.drawFlags = 0;
        draw.blendMode = 0;
        draw.brightness = 1.0f;
        draw.alpha = 1.0f;
        sbHudDrawCommandImage(&draw);
    }
}

/* NON_MATCHING: sbCommandGridInit - Signed-byte initialization loop unrolling and eliminated local label-array stores differ from the reference. */
void sbCommandGridInit(void)
{
    s8 column, row, layer;
    s8 characters[4];
    for (column = 0; column < 8; column++) {
        for (row = 0; row < 4; row++) {
            for (layer = 0; layer < 4; layer++) {
                W->icons[column][row][layer] = -1;
                W->highlights[column][row] = -1;
            }
        }
    }
    W->hideCursor = 0;
    W->cursorRow = 0;
    characters[0] = characters[1] = characters[2] = 0;
    characters[3] = -1;
    W->pulseAlpha = 0.7f;
    W->pulseDirection = -1;
    W->icons[2][0][0] = 0;
    W->highlights[2][0] = 0;
    W->icons[0][1][0] = 4;
    W->highlights[0][1] = 1;
    W->icons[1][2][0] = 10;
    W->highlights[1][2] = 2;
    sbCommandGridSetCharacters(characters);
    W->selectedRow = 0;
    sbCommandGridSetPartyCount(lbl_8030B4D4.partyCount);
}
