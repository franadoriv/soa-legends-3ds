#include "game/ship_battle/sb_hud_panels.h"
#include "game/ship_battle/sb_hud.h"
#include "game/graphics/text_font.h"
#include "game/memory.h"

typedef struct sbHudNumberParams {
    s16 x, y;
    s32 value;
    f32 depth, scale;
    u32 color;
} sbHudNumberParams;

extern UnkTask *lbl_803475A8;
extern void *lbl_80346EFC;
extern void *lbl_80346F04;
extern void *lbl_80346F08;
extern sbHudPanelTask *lbl_80346F40[2];
extern sbHudSpriteView *spriteImageArchiveGetImage(void *resource, s32 index);
extern void sbHudMenuUpdateNextSlotColors(void);
extern void sbHudMenuUpdateSlotColors(void);
extern void menuDrawNumber(sbHudNumberParams *number, s32 spacing);

#ifdef PORT_GUEST
/* The port: the rows with what each ship does go to the edges of the wider picture (port/host/gfx_fifo.c), as far from
 * them as the ships' panels, and a row's number, which the console draws over the end of its text, beside it: the
 * captain's to the right of the text, the rival's to its left. */
extern void port_hud_anchor(s32 percent);
extern s32 port_hud_shift(s32 percent);
enum { ROW_LEFT = -91, ROW_RIGHT = 100, NUMBER_LEFT = -12, NUMBER_RIGHT = -136, ROOM = 80 };
#define ROW_ANCHOR(row) ((row) < 4 ? ROW_LEFT : ROW_RIGHT)
#define NUMBER_BESIDE (port_hud_shift(100) >= ROOM)
#define NUMBER_MOVED(row) (NUMBER_BESIDE ? (row) < 4 ? NUMBER_LEFT : NUMBER_RIGHT : 0)
#else
#define NUMBER_MOVED(row) 0
#endif

sbHudPanelTask *sbHudMessageTasks[2];
sbHudPanelTask *sbHudResultsTasks[2];

#define SINGLE_TASK (sbHudMessageTasks[0])
#define SINGLE (SINGLE_TASK->work.message)
#define ROW_TASK (sbHudResultsTasks[0])
#define ROWS (ROW_TASK->work.results)
#define MENU_TASK (lbl_80346F40[0])
#define MENU (MENU_TASK->work.menuSlots)

void sbHudMessageSetPosition(s8 position) { SINGLE->position = position; }
void sbHudMessageSetText(const u8 *text) { SINGLE->text = text; }
void sbHudMessageSetHidden(s8 hidden) { if (SINGLE_TASK != 0) SINGLE->hidden = hidden; }
void sbHudMessageRequestDestroy(void) { SINGLE_TASK->state[0] = 2; }

/* NON_MATCHING: sbHudMessageCreateTask - pass 1: typed task allocation and helper inlining may alter scheduling; original allocation and null-check order retained. */
void sbHudMessageCreateTask(void)
{
    SINGLE_TASK = (sbHudPanelTask *)taskCreateAfterCurrent(lbl_803475A8, sbHudMessageTask);
    SINGLE_TASK->work.message = fn_801E1C7C(sizeof(sbHudMessageWork));
    sbHudMessageSetHidden(1);
}

#pragma dont_inline on

void sbHudMessageTask(UnkTask *task)
{
    sbHudMessageWork *messageWork;
    const u8 *text;
    switch (task->unk19[0]) {
    case 0:
    case 254:
        SINGLE_TASK->images = fn_801E1C7C(sizeof(sbHudSpriteView *));
        SINGLE_TASK->images[0] = spriteImageArchiveGetImage(lbl_80346F04, 0x35);
        SINGLE->text = 0;
        SINGLE->position = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        if (SINGLE->hidden == 0) {
            sbHudMessageDrawBackground();
            messageWork = SINGLE;
            text = messageWork->text;
            if (text != 0) {
                textQueueString(32, (s16)(-100 * (s8)(messageWork->position == 1) + 397), text);
            }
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

/* NON_MATCHING: sbHudMessageDrawBackground - pass 1: image-pointer reuse, boolean narrowing and multiply/subtract scheduling differ; bounded position expression and draw ABI reviewed. */
void sbHudMessageDrawBackground(void)
{
    sbHudDrawParams draw;
    sbHudSpriteView *image;
    image = SINGLE_TASK->images[0];
    draw.image = (s32)image;
    image->x = 16.0f;
    image->y = (f32)(386 - 100 * (SINGLE->position == 1));
    draw.depth = -1.1f;
    draw.angle = 1.0f;
    draw.drawFlags = 0;
    draw.blendMode = 0;
    draw.brightness = 1.0f;
    draw.alpha = 1.0f;
    sbHudDrawCommandImage(&draw);
}

/* [V] Callers in 8015983C-80159C34 pass rows 0..7 and ignore the
 * incidental r3 address left by these four setters. Values remain signed. */
void sbHudResultsSetRowValue(s8 row, s32 value) { ROWS->indicatorValues[row] = value; }
void sbHudResultsSetRowIndicatorMode(s8 row, s8 mode) { ROWS->indicatorModes[row] = mode; }
void sbHudResultsSetRowHidden(s8 row, s8 hidden) { ROWS->hiddenRows[row] = hidden; }
void sbHudResultsSetRowText(s8 row, const u8 *text) { ROWS->rowText[row] = text; }
void sbHudResultsSetHidden(s8 hidden) { if (ROW_TASK != 0) ROWS->hidden = hidden; }
void sbHudResultsRequestDestroy(void) { if (ROW_TASK != 0) ROW_TASK->state[0] = 2; }

/* NON_MATCHING: sbHudResultsCreateTask - pass 1: initialization loop replaces the compiler's unrolled stores; all eight row fields and original allocation order reviewed. */
void sbHudResultsCreateTask(void)
{
    s32 rowIndex;
    ROW_TASK = (sbHudPanelTask *)taskCreateAfterCurrent(lbl_803475A8, sbHudResultsTask);
    ROW_TASK->work.results = fn_801E1C7C(sizeof(sbHudResultsWork));
    if (ROW_TASK != 0) ROWS->hidden = 1;
    if (ROW_TASK != 0) ROWS->unk1 = 0;
    for (rowIndex = 0; rowIndex < 8; rowIndex++) {
        ROWS->rowText[rowIndex] = 0;
        ROWS->hiddenRows[rowIndex] = 1;
        ROWS->indicatorModes[rowIndex] = -1;
        ROWS->indicatorValues[rowIndex] = 0;
    }
}

/* NON_MATCHING: sbHudResultsTask - pass 1: loop-index/stride allocation and depth-literal relocation differ; state dispatch, signed row modes and depth save/restore reviewed. */
void sbHudResultsTask(UnkTask *task)
{
    s32 rowIndex;
    s16 x, y;
    f32 textDepth;
    switch (task->unk19[0]) {
    case 0:
    case 254:
        ROW_TASK->images = fn_801E1C7C(sizeof(sbHudSpriteView *));
        ROW_TASK->images[0] = spriteImageArchiveGetImage(lbl_80346EFC, 0x23);
        task->unk19[0] = 1;
        break;
    case 1:
        if (ROWS->hidden == 0) {
            for (rowIndex = 0; rowIndex < 8; rowIndex++) {
                if (ROWS->hiddenRows[rowIndex] == 0) {
#ifdef PORT_GUEST
                    port_hud_anchor(ROW_ANCHOR(rowIndex));
#endif
                    sbHudResultsDrawRowBackground((s8)rowIndex);
                    if (ROWS->rowText[rowIndex] != 0) {
                        if (rowIndex >= 0 && rowIndex < 4) {
                            x = 8;
                            y = 424 - rowIndex * 32;
                        } else {
                            x = 433;
                            y = 424 - (rowIndex - 4) * 32;
                        }
                        textDepth = textGetPriority();
                        textSetPriority(-1.2989999f);
                        textQueueString(x, y, ROWS->rowText[rowIndex]);
                        textSetPriority(textDepth);
                    }
#ifdef PORT_GUEST
                    if (NUMBER_BESIDE) port_hud_anchor(0);
#endif
                    if (ROWS->indicatorModes[rowIndex] != -1) {
                        sbHudResultsDrawRowIndicator((s8)rowIndex);
                    }
#ifdef PORT_GUEST
                    port_hud_anchor(0);
#endif
                }
            }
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

/* NON_MATCHING: sbHudResultsDrawRowIndicator - pass 1: image-pointer reload scheduling and merged literal relocations differ; mode producer, signed value thresholds and both draw ABIs reviewed. */
void sbHudResultsDrawRowIndicator(s8 row)
{
    sbHudDrawParams draw;
    sbHudNumberParams number;
    sbHudSpriteView *image;
    s16 x, y;
    s32 numberWidth;
    s32 value;

    if (row >= 0 && row < 4) {
        x = 144;
        y = 419 - row * 32;
    } else {
        x = 574;
        y = 419 - (row - 4) * 32;
    }
    image = spriteImageArchiveGetImage(lbl_80346EFC, 0x24);
    draw.image = (s32)image;
    image->x = (f32)(x + NUMBER_MOVED(row));
    image->y = (f32)y;
    draw.depth = -1.098f;
    draw.angle = 1.0f;
    draw.drawFlags = 0;
    draw.blendMode = 0;
    draw.brightness = 1.0f;
    draw.alpha = 1.0f;
    sbHudDrawStatusImage(&draw);
    draw.image = 0;
    switch (ROWS->indicatorModes[row]) {
    case 0:
        draw.image = (s32)spriteImageArchiveGetImage(lbl_80346EFC, 0x25);
        break;
    case 1:
        draw.image = (s32)spriteImageArchiveGetImage(lbl_80346EFC, 0x26);
        break;
    case 2:
        number.color = 0xFFE62020;
        break;
    case 3:
        number.color = 0xFF20FA20;
        break;
    }
    if (draw.image != 0) {
        if (row >= 0 && row < 4) {
            x = 161;
            y = 423 - row * 32;
        } else {
            x = 591;
            y = 423 - (row - 4) * 32;
        }
        image = (sbHudSpriteView *)draw.image;
        image->x = (f32)(x + NUMBER_MOVED(row));
        image->y = (f32)y;
        draw.depth = -1.097f;
        draw.angle = 1.0f;
        draw.drawFlags = 0;
        draw.blendMode = 0;
        draw.brightness = 1.0f;
        draw.alpha = 1.0f;
        sbHudDrawStatusImage(&draw);
    } else {
        /* [V] sbGetResultRowDisplayMode produces -1 or 0..3; the callback excludes -1.
         * The loaded resource has 39 models; indices 0x25/0x26 and their
         * position fields lie within its allocation (ignored resource proof).
         * Modes 0/1 take the image branch; only 2/3 consume number.color. */
        value = ROWS->indicatorValues[row];
        if (value < 10) numberWidth = 22;
        else if (value < 100) numberWidth = 28;
        else if (value < 1000) numberWidth = 33;
        else if (value < 10000) numberWidth = 38;
        else numberWidth = 44;
        if (row >= 0 && row < 4) {
            x = 150;
            y = 423 - row * 32;
        } else {
            x = 580;
            y = 423 - (row - 4) * 32;
        }
        number.x = x + numberWidth + NUMBER_MOVED(row);
        number.y = y;
        number.value = ROWS->indicatorValues[row];
        number.depth = -1.097f;
        number.scale = 1.0f;
        menuDrawNumber(&number, 11);
    }
}

/* NON_MATCHING: sbHudResultsDrawRowBackground - pass 1: integer-to-float scheduling, image-pointer reloads and merged literal relocations differ; signed byte positions convert exactly to binary32. */
void sbHudResultsDrawRowBackground(s8 row)
{
    sbHudDrawParams draw;
    sbHudSpriteView *image;
    s16 x, y;
    if (row >= 0 && row < 4) {
        x = 3;
        y = 421 - row * 32;
    } else {
        x = 428;
        y = 421 - (row - 4) * 32;
    }
    image = ROW_TASK->images[0];
    draw.image = (s32)image;
    image->x = (f32)x;
    image->y = (f32)y;
    draw.depth = -1.3f;
    draw.angle = 1.0f;
    draw.drawFlags = 0;
    draw.blendMode = 0;
    draw.brightness = 1.0f;
    draw.alpha = 1.0f;
    sbHudDrawStatusImage(&draw);
}

s32 sbHudMenuIsIconTransitionActive(void)
{
    s16 animationState = (u8)MENU->animationState;
    if ((s8)animationState == 13 || (u8)(animationState - 14) <= 1 || (s8)animationState == 16) return 1;
    return 0;
}

/* NON_MATCHING: sbHudMenuSetPartyCount - pass 1: typed resource assignment scheduling may differ; signed count test, both resources and four image slots reviewed. */
void sbHudMenuSetPartyCount(s8 partyCount)
{
    MENU->partyCount = partyCount;
    if (partyCount == 3) {
        MENU_TASK->images[0] = spriteImageArchiveGetImage(lbl_80346F04, 0x64);
        MENU_TASK->images[4] = spriteImageArchiveGetImage(lbl_80346F04, 0x68);
        MENU_TASK->images[6] = spriteImageArchiveGetImage(lbl_80346F04, 0x84);
        MENU_TASK->images[1] = spriteImageArchiveGetImage(lbl_80346F04, 0x83);
    } else {
        MENU_TASK->images[0] = spriteImageArchiveGetImage(lbl_80346F08, 0x64);
        MENU_TASK->images[4] = spriteImageArchiveGetImage(lbl_80346F08, 0x68);
        MENU_TASK->images[6] = spriteImageArchiveGetImage(lbl_80346F08, 0x84);
        MENU_TASK->images[1] = spriteImageArchiveGetImage(lbl_80346F08, 0x83);
    }
}

/* NON_MATCHING: sbHudMenuCommitSlotIcons - pass 1: typed array-copy scheduling may differ; color-update callee takes no arguments and all eight word copies retain order. */
void sbHudMenuCommitSlotIcons(void)
{
    sbHudMenuUpdateSlotColors();
    MENU->displayedIcons[0] = MENU->pendingIcons[0];
    MENU->displayedIcons[1] = MENU->pendingIcons[1];
    MENU->displayedIcons[2] = MENU->pendingIcons[2];
    MENU->displayedIcons[3] = MENU->pendingIcons[3];
    MENU->displayedIcons[4] = MENU->pendingIcons[4];
    MENU->displayedIcons[5] = MENU->pendingIcons[5];
    MENU->displayedIcons[6] = MENU->pendingIcons[6];
    MENU->displayedIcons[7] = MENU->pendingIcons[7];
}

/* NON_MATCHING: sbHudMenuSetSlotIcons - pass 1: scalar copy loop replaces four-way unrolling; caller prefix range 0..4, overlapping word-copy order and signed loop bound reviewed. */
void sbHudMenuSetSlotIcons(const u32 *icons)
{
    s32 partyCount, slotIndex;
    MENU->pendingIcons[0] = icons[0];
    MENU->pendingIcons[1] = icons[1];
    MENU->pendingIcons[2] = icons[2];
    MENU->pendingIcons[3] = icons[3];
    MENU->pendingIcons[4] = icons[4];
    MENU->pendingIcons[5] = icons[5];
    MENU->pendingIcons[6] = icons[6];
    MENU->pendingIcons[7] = icons[7];
    partyCount = MENU->partyCount;
    for (slotIndex = partyCount; slotIndex < 8; slotIndex++) {
        MENU->displayedIcons[slotIndex] = MENU->pendingIcons[slotIndex - partyCount];
    }
}

/* NON_MATCHING: sbHudMenuSetSlotColorTypes - pass 1: original forwards incidental work/task registers to a no-argument color helper; ordered word copies and actual callee ABI reviewed. */
void sbHudMenuSetSlotColorTypes(const s32 *colorTypes)
{
    MENU->slotColorTypes[0] = colorTypes[0];
    MENU->slotColorTypes[1] = colorTypes[1];
    MENU->slotColorTypes[2] = colorTypes[2];
    MENU->slotColorTypes[3] = colorTypes[3];
    MENU->slotColorTypes[4] = colorTypes[4];
    MENU->slotColorTypes[5] = colorTypes[5];
    MENU->slotColorTypes[6] = colorTypes[6];
    MENU->slotColorTypes[7] = colorTypes[7];
    sbHudMenuUpdateNextSlotColors();
}
