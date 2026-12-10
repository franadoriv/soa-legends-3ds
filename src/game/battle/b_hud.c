#include "game/battle/b_hud.h"
#include "game/memory.h"
#include "game/graphics/text_font.h"
#include "game/system/game_state.h"

extern BattleHudSpriteImage *spriteImageArchiveGetImage(void *, s32);
extern BattleHudSpriteImage *spriteImageClone(BattleHudSpriteImage *);
extern void spriteImageFree(BattleHudSpriteImage *);
extern void spriteDrawImageTilesWithResource3(BattleHudSpriteImage *, s32, s32, f32, f32, f32, f32);
extern void spriteDrawImageTilesWithResource0(BattleHudSpriteImage *, s32, s32, f32, f32, f32, f32);
extern void colorScaleBrightnessAlpha(u32, u8 *, f32, f32);
extern void njUnitMatrix(f32 *);
extern void njRotate(f32 *, const f32 *, s32);
extern void njCalcPoint(f32 *, const f32 *, f32 *);
extern void sndPlaySequence(s32, s32, s32);
extern u8 *battleUpdateActionBanner(void);
extern s32 battleGetSelectedActionKind(void);
extern UnkTask *lbl_803475A8;
extern void *lbl_80347628, *lbl_8034762C;
extern s32 lbl_8034731C, lbl_80347324, lbl_8034732C, lbl_8034733C;
extern u8 *lbl_80347390;
extern u8 lbl_802C7C34[], lbl_802C4BF0[];
extern u8 *lbl_80309DE4[];
extern f32 lbl_80302A00[7];

#ifdef PORT_GUEST
/* The port: a widget's draws anchored to an edge of a picture wider than the console's (port/host/gfx_fifo.c), -100
 * left to 100 right, 0 at the end. */
extern void port_hud_anchor(s32 percent);
#define HUD_ANCHOR(percent) port_hud_anchor(percent)
#else
#define HUD_ANCHOR(percent)
#endif

#define S8(p, o) (*(s8 *)((u8 *)(p) + (o)))
#define U8(p, o) (*(u8 *)((u8 *)(p) + (o)))
#define S16(p, o) (*(s16 *)((u8 *)(p) + (o)))
#define PTR(p, o) (*(void **)((u8 *)(p) + (o)))
#define TEXT(p, o) (*(const u8 **)((u8 *)(p) + (o)))
#define WORK(t) (*(u8 **)(t)->unk24)
#define SPRITES(t) (*(BattleHudSpriteImage ***)((u8 *)(t) + 0x28))
#define GET(i) spriteImageArchiveGetImage(lbl_80347628, (i))
#define GET2(i) spriteImageArchiveGetImage(lbl_8034762C, (i))
#define COPY(t, i, n) SPRITES(t)[i] = spriteImageClone(GET(n))
#define DRAW(p, z, r, a, b, c, d) spriteDrawImageTilesWithResource0((p), (r), (z), (a), (b), (c), (d))

/* [V] Owned .bss/.sbss extents were checked against the reference split.
 * Tentative definitions are reversed to follow MWCC emission order.
 * Numeric expressions, the seven explicit angle constants and the four short
 * text/format constants below generate the owned .sdata2 contribution.
 * All ten .data tables are generated from the switches in their consumers.
 * This partial unit retains the faithful assembly link. */
UnkTask * bHudCommandWheelTaskHandle;
UnkTask * bHudSelectionListTaskHandle;
UnkTask * bHudPartyStatusTaskHandle;
UnkTask * bHudElementSelectorTaskHandle;
s32 bHudAlternateCommandAnimationState;
s32 bHudAlternateCommandEnabled;
s32 bHudSpiritChangePending;
s32 bHudSpiritChangeDelayFrames;
s32 bHudSpiritAnimationActive;
f32 bHudSpiritAnimationDifference;
f32 bHudSpiritSettledValue;
f32 bHudSpiritAnimationStep;
f32 bHudDisplayedSpirit;
s32 bHudSpiritBannerFrames;
s32 bHudSpiritGaugePreviousMenuSuppressed;
s32 bHudSpiritGaugePreviousActionKind;
s32 bHudSpiritGaugeIconTurnDirection;
s32 bHudSpiritGaugePartyCount;
s32 bHudSpiritNumberPulseDirection;
s32 bHudSpiritGaugeVisible;
f32 bHudSpiritGaugeIconAngleDegrees;
f32 bHudSpiritNumberAlpha;
f32 lbl_80346B54;
s32 bHudAlternateCommandAnimationCycles;
s32 bHudWheelPreviousSelection;
UnkTask * bHudWheelLastTask;
f32 bHudWheelFrameRotation;
s32 bHudWheelTurnDirection;
s32 bHudWheelTurnFramesRemaining;
s32 bHudWheelTransitionFrame;
s32 bHudWheelArrowPulseDirection;
s32 bHudWheelHighlightFlashFrame;
f32 bHudWheelIconAngleDegrees;
f32 bHudWheelArrowAlpha;
f32 bHudWheelCurrentLabelAlpha;
f32 bHudWheelNextLabelAlpha;
f32 lbl_80346B1C;
f32 bHudWheelOutgoingHighlightAlpha;
f32 lbl_80346B14;
s8 bHudWheelPreviousPartySlot;
s16 bHudListCursorX;
s16 bHudListCursorY;
s16 bHudListLabelX;
s16 bHudListLabelY;
s16 bHudListQuantityX;
s16 bHudListQuantityY;
s16 bHudListCategoryArrowX;
s16 bHudListCategoryArrowY;
s16 bHudListCategoryPulseX;
s16 bHudListCategoryPulseY;
s16 bHudListDescriptionX;
s16 bHudListDescriptionY;
s8 bHudListMoveDirection;
s8 bHudListPulseDirection;
f32 bHudListPulseAlpha;
s32 bHudListDescriptionVisible;
s32 lbl_80346AEC;
const u8 * bHudListTextScratch;
s32 bHudListSpriteIndex;
s32 bHudListEntryCount;
s32 bHudListCategoryIndex;
s32 bHudListEnabledCategoryCount;
f32 bHudListRowBrightness;
s32 bHudStatusPartyCount;
s32 bHudStatusDisplayMode;
s8 bHudElementSelectorPulseDirection;
f32 bHudElementSelectorAlpha;
s8 bHudListSpriteCount;
BattleHudSpiritAnimation bHudSpiritAnimation;
f32 bHudAlternateCommandIconAngles[7];

__declspec(section ".sdata2") extern const u8 bHudListEnabledMarker[4];
__declspec(section ".sdata2") extern const char bHudListQuantityFormat[4];
__declspec(section ".sdata2") extern const u8 bHudListDisabledMarker[4];
__declspec(section ".sdata2") extern const u8 bHudSpiritMaximumSeparator[4];

#pragma dont_inline on


#define Z 0.0f
#define O 1.0f

void bHudCloseElementSelector(void)
{
    bHudElementSelectorTaskHandle->unk19[0] = 2;
}

void bHudCreateElementSelector(void *selectorWork)
{
    bHudElementSelectorTaskHandle = taskCreateAfterCurrent(lbl_803475A8, bHudElementSelectorTask);
    bHudElementSelectorTaskHandle->unk24 = fn_801E1C7C(4);
    *(void **)bHudElementSelectorTaskHandle->unk24 = selectorWork;
}

void bHudElementSelectorTask(UnkTask *task)
{
    s32 i;
    f32 z;
    HUD_ANCHOR(-100);
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        bHudElementSelectorPulseDirection = 1;
        bHudElementSelectorAlpha = Z;
        SPRITES(task) = fn_801E1C7C(0x38);
        COPY(task, 0, 0x5F);
        COPY(task, 1, 0x60);
        COPY(task, 3, 0x62);
        COPY(task, 4, 0x63);
        COPY(task, 2, 0x61);
        COPY(task, 5, 0x64);
        COPY(task, 6, 0x65);
        COPY(task, 7, 0x60);
        COPY(task, 9, 0x62);
        COPY(task, 10, 0x63);
        COPY(task, 8, 0x61);
        COPY(task, 11, 0x64);
        COPY(task, 12, 0x65);
        COPY(task, 13, 0x66);
        task->unk19[0] = 1;
        task->unk20 = -1.3f;
        break;
    case 1:
        if (bHudElementSelectorAlpha > 1.0 || 0.0 > bHudElementSelectorAlpha) {
            bHudElementSelectorPulseDirection *= -1;
        }
        bHudElementSelectorAlpha += (f32)bHudElementSelectorPulseDirection / 15.0f;
        z = -1.1003001f;
        DRAW(SPRITES(task)[0], 0, 0, z, Z, O, O);
        z += 0.0001f;
        for (i = 0; i < 6; ++i) {
            if (S8(WORK(task), 2) & (1 << i)) {
                DRAW(SPRITES(task)[i + 1], 0, 0, z, Z, O, O);
                DRAW(SPRITES(task)[i + 7], 0, 0, z, Z,
                    i == S8(WORK(task), 1) ? O : 0.5f, O);
            }
        }
        z += 0.0001f;
        SPRITES(task)[13]->x = GET(0x66)->x + (f32)(S8(WORK(task), 1) * 24);
        DRAW(SPRITES(task)[13], 1, 0, z, Z, O, bHudElementSelectorAlpha);
        break;
    case 2:
        for (i = 0; i < 14; ++i) {
            spriteImageFree(SPRITES(task)[i]);
            SPRITES(task)[i] = 0;
        }
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        task->unk18 |= 0x40;
        break;
    }
    HUD_ANCHOR(0);
}

void bHudClosePartyStatus(void)
{
    bHudPartyStatusTaskHandle->unk19[0] = 2;
}

void bHudCreatePartyStatus(void *statusWork)
{
    bHudPartyStatusTaskHandle = taskCreateAfterCurrent(lbl_803475A8, bHudPartyStatusTask);
    bHudPartyStatusTaskHandle->unk24 = fn_801E1C7C(4);
    *(void **)bHudPartyStatusTaskHandle->unk24 = statusWork;
}

/* NON_MATCHING: bHudPartyStatusTask - Actor/list cursor and indexed-loop probes retain register and switch scheduling differences; sentinel counts, modes and release bounds were reviewed. */
void bHudPartyStatusTask(UnkTask *task)
{
    u8 *work = WORK(task);
    s32 i, spriteBase, memberId;
    u8 *actor;
    BattleHudSpriteImage *primaryActorSprite, *secondaryActorSprite;
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        i = 0;
        memberId = 0;
        while (memberId != -1 && i < 4) {
            memberId = S8(((u8 *)&gameState), 0x328 + i);
            ++i;
        }
        bHudStatusPartyCount = memberId == -1 ? i - 1 : i;
        SPRITES(task) = fn_801E1C7C(bHudStatusPartyCount * 0x70);
        for (i = 0, spriteBase = 0, actor = ((u8 *)&gameState); i < bHudStatusPartyCount; ++i, spriteBase += 28, ++actor) {
            SPRITES(task)[spriteBase] = spriteImageClone(GET2(0));
            /* [V] The reference has no pointer assignment outside -1..6;
             * primaryActorSprite later invalid entry retains the previous pair. [I] The first
             * entry must be in that domain; its producer contract is open. */
            switch (S8(actor, 0x328)) {
            case 0: primaryActorSprite = GET2(0x22); secondaryActorSprite = GET2(1); break;
            case 1: primaryActorSprite = GET2(0x23); secondaryActorSprite = GET2(2); break;
            case 2: primaryActorSprite = GET2(0x24); secondaryActorSprite = GET2(3); break;
            case 3: primaryActorSprite = GET2(0x25); secondaryActorSprite = GET2(4); break;
            case 4: primaryActorSprite = GET2(0x26); secondaryActorSprite = GET2(5); break;
            case 5: primaryActorSprite = GET2(0x27); secondaryActorSprite = GET2(6); break;
            case -1: case 6: primaryActorSprite = GET2(0x22); secondaryActorSprite = GET2(1); break;
            }
            SPRITES(task)[spriteBase + 1] = spriteImageClone(primaryActorSprite);
            SPRITES(task)[spriteBase + 2] = spriteImageClone(secondaryActorSprite);
#define COPY2(i, id) SPRITES(task)[spriteBase + (i)] = spriteImageClone(GET2(id))
            COPY2(3, 0x14); COPY2(4, 0x12); COPY2(5, 0x13); COPY2(6, 0x1F);
            COPY2(7, 7); COPY2(8, 8); COPY2(9, 9); COPY2(10, 10);
            COPY2(11, 11); COPY2(12, 12); COPY2(13, 13); COPY2(14, 14);
            COPY2(15, 15); COPY2(16, 16); COPY2(17, 0x15); COPY2(18, 0x16);
            COPY2(19, 0x17); COPY2(20, 0x18); COPY2(21, 0x19); COPY2(22, 0x1A);
            COPY2(23, 0x1B); COPY2(24, 0x1C); COPY2(25, 0x1D); COPY2(26, 0x1E);
            COPY2(27, 0x20);
#undef COPY2
        }
        bHudStatusDisplayMode = 0;
        task->unk20 = -1.3f;
        task->unk19[0] = 1;
        break;
    case 1:
        if (lbl_80347324 == 0) {
            bHudStatusDisplayMode = S8(work, 0);
            if (bHudStatusDisplayMode == 0) {
                HUD_ANCHOR(-100);
                bHudDrawPartyStatusPanel(work, SPRITES(task), (s8)lbl_8034732C, 0);
            } else {
                for (i = 0; i < bHudStatusPartyCount; ++i) {
                    /* the port: the panels spread across the picture, the first at its left edge, the last at its right */
                    HUD_ANCHOR(bHudStatusPartyCount > 1 ? -100 + 200 * i / (bHudStatusPartyCount - 1) : -100);
                    bHudDrawPartyStatusPanel(work, SPRITES(task), (s8)i, (s8)i);
                }
            }
            HUD_ANCHOR(0);
        }
        break;
    case 2:
        for (i = 0; i < bHudStatusPartyCount * 28; ++i) {
            spriteImageFree(SPRITES(task)[i]);
            SPRITES(task)[i] = 0;
        }
        task->unk19[0] = 0xFF;
        break;
    case 0xFF: task->unk18 |= 0x40; break;
    }
}

/* [V] Both color branches retain byte truncation after fctiwz. */
#define COLOR(ratio, result) do { \
    u8 g, b; f32 f; \
    if ((ratio) > 0.5f) { \
        f = O - (ratio); \
        g = 32 + (s32)(376.0f * f); \
        b = 250 - (s32)(100.0f * f); \
    } else { \
        g = 220 + (s32)(30.0f * (O - 2.0f * (ratio))); \
        b = 200 - (s32)(168.0f * (O - 2.0f * (ratio))); \
    } \
    (result) = 0xFA000020 | ((u32)g << 16) | ((u32)b << 8); \
} while (0)

/* NON_MATCHING: bHudDrawPartyStatusPanel - Pointer/indexed loops, color expression and literal-pool probes retain floating-register and instruction-order differences; both color branches, digit sentinels and all status bits were reviewed. */
void bHudDrawPartyStatusPanel(void *statusWork, BattleHudSpriteImage **list, s8 partySlot, s8 panelIndex)
{
    s32 spriteBase = partySlot * 28;
    s32 panelOffsetX = panelIndex * 150;
    s32 i, count;
    u8 *statusRow = (u8 *)statusWork + partySlot * 14;
    BattleHudSpriteImage *sprite;
    f32 ratio, z;
    u8 color[4];
    u32 barColor;
    for (i = spriteBase; i < spriteBase + 7; ++i) {
        sprite = list[i];
        sprite->x += (f32)panelOffsetX;
        spriteDrawImageTilesWithResource3(sprite, 0, 0, 0.0001f * (f32)(i - spriteBase) + -1.3f, Z, O, O);
        sprite->x -= (f32)panelOffsetX;
    }
    bHudDrawNumber(S16(statusRow, 2), 56.0f + (f32)panelOffsetX, 153.0f);
    bHudDrawNumber(S16(statusRow, 6), 143.0f + (f32)panelOffsetX, 172.0f);
    bHudDrawNumber(-1, 96.0f + (f32)panelOffsetX, 172.0f);
    bHudDrawNumber(S16(statusRow, 4), 85.0f + (f32)panelOffsetX, 172.0f);
    bHudDrawNumber(S16(statusRow, 10), 143.0f + (f32)panelOffsetX, 153.0f);
    bHudDrawNumber(-1, 122.0f + (f32)panelOffsetX, 153.0f);
    bHudDrawNumber(S16(statusRow, 8), 111.0f + (f32)panelOffsetX, 153.0f);
    ratio = (f32)S16(statusRow, 4) / (f32)S16(statusRow, 6);
    sprite = GET2(0x21);
    sprite->quads->x1 = 80.0f * ratio + sprite->quads->x0;
    colorScaleBrightnessAlpha(sprite->quads->color, color, O, O);
    COLOR(ratio, barColor);
    sprite->quads->color = barColor;
    z = 0.01f * (f32)partySlot + -1.2f;
    sprite->x += (f32)panelOffsetX;
    spriteDrawImageTilesWithResource3(sprite, 0, 1, z, Z, O, O);
    sprite->x -= (f32)panelOffsetX;
    sprite = GET2(0x28);
    switch (S8(statusRow, 14)) {
    case 0: sprite->quads->color = 0xFF20FF0A; break;
    case 1: sprite->quads->color = 0xFFFF4020; break;
    case 2: sprite->quads->color = 0xFFC800FF; break;
    case 3: sprite->quads->color = 0xFF0096FF; break;
    case 4: sprite->quads->color = 0xFFFFC800; break;
    case 5: sprite->quads->color = 0xFFDCDCDC; break;
    default: sprite->quads->color = 0xFFDCDCDC; break;
    }
    sprite->x += (f32)panelOffsetX;
    spriteDrawImageTilesWithResource3(sprite, 0, 0, z, Z, O, O);
    sprite->x -= (f32)panelOffsetX;
    count = 0;
    for (i = 0; i < 11; ++i) {
        if (S16(statusRow, 12) & (1 << i)) {
            switch (i) {
            case 0: sprite = GET2(0x15); break;
            case 1: sprite = GET2(0x16); break;
            case 2: sprite = GET2(0x1A); break;
            case 3: sprite = GET2(0x18); break;
            case 4: sprite = GET2(0x19); break;
            case 5: sprite = GET2(0x1B); break;
            case 6: sprite = GET2(0x17); break;
            case 7: sprite = GET2(0x1C); break;
            case 8: sprite = GET2(0x20); break;
            case 9: sprite = GET2(0x1D); break;
            case 10: sprite = GET2(0x1E); break;
            }
            sprite->x += (f32)((count % 4) * 30 + panelOffsetX);
            sprite->y += (f32)((count / 4) * 26);
            spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.2998999f, Z, O, O);
            sprite->x -= (f32)((count % 4) * 30 + panelOffsetX);
            sprite->y -= (f32)((count / 4) * 26);
            ++count;
        }
    }
}

void bHudCloseSelectionList(void)
{
    bHudSelectionListTaskHandle->unk19[0] = 2;
}

void bHudCreateSelectionList(void *menuWork)
{
    bHudSelectionListTaskHandle = taskCreateAfterCurrent(lbl_803475A8, bHudSelectionListTask);
    bHudSelectionListTaskHandle->unk24 = fn_801E1C7C(4);
    *(void **)bHudSelectionListTaskHandle->unk24 = menuWork;
}

void bHudDrawNumber(s16 value, f32 x, f32 y)
{
    s16 thousands = value / 1000 % 10;
    s16 hundreds = value / 100 % 10;
    s16 tens = value / 10 % 10;
    s16 ones = value % 10;
    s32 suppressLeadingZeros = 1;
    BattleHudSpriteImage *sprite;
    if (thousands > 0) {
        suppressLeadingZeros = 0;
        sprite = bHudGetDigitSprite(thousands);
        sprite->x = -36.0f + x;
        sprite->y = y;
        spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.1999f, Z, O, O);
    }
    if (hundreds > 0) {
        suppressLeadingZeros = 0;
        sprite = bHudGetDigitSprite(hundreds);
        sprite->x = -24.0f + x;
        sprite->y = y;
        spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.1999f, Z, O, O);
    } else if (suppressLeadingZeros != 1) {
        sprite = bHudGetDigitSprite(hundreds);
        sprite->x = -24.0f + x;
        sprite->y = y;
        spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.1999f, Z, O, O);
    }
    if (tens > 0) {
        sprite = bHudGetDigitSprite(tens);
        sprite->x = -12.0f + x;
        sprite->y = y;
        spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.1999f, Z, O, O);
    } else if (suppressLeadingZeros != 1) {
        sprite = bHudGetDigitSprite(tens);
        sprite->x = -12.0f + x;
        sprite->y = y;
        spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.1999f, Z, O, O);
    }
    sprite = bHudGetDigitSprite(ones);
    sprite->x = x;
    sprite->y = y;
    spriteDrawImageTilesWithResource3(sprite, 0, 0, -1.1999f, Z, O, O);
}

BattleHudSpriteImage *bHudGetDigitSprite(s16 value)
{
    BattleHudSpriteImage *sprite;
    switch (value) {
    case 0: sprite = GET2(7); break;
    case 1: sprite = GET2(8); break;
    case 2: sprite = GET2(9); break;
    case 3: sprite = GET2(10); break;
    case 4: sprite = GET2(11); break;
    case 5: sprite = GET2(12); break;
    case 6: sprite = GET2(13); break;
    case 7: sprite = GET2(14); break;
    case 8: sprite = GET2(15); break;
    case 9: sprite = GET2(16); break;
    case -1: sprite = GET2(17); break;
    default: sprite = GET2(7); break;
    }
    return sprite;
}

void bHudSelectionListTask(UnkTask *task)
{
    s32 type;
    HUD_ANCHOR(-100);
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        lbl_80346AEC = bHudListDescriptionVisible = 0;
        type = S8(WORK(task), 1);
        switch (type) {
        case 0:
            bHudListSpriteCount = 2;
            SPRITES(task) = fn_801E1C7C(8);
            COPY(task, 1, 0x2F);
            bHudListCursorX = 0x115;
            bHudListCursorY = 0x12A;
            bHudListLabelX = 0x144;
            bHudListLabelY = 0x12D;
            bHudListQuantityX = 0x21C;
            bHudListQuantityY = 0x12D;
            break;
        case 1:
            bHudListSpriteCount = 2;
            SPRITES(task) = fn_801E1C7C(8);
            COPY(task, 1, 0x2F);
            bHudListCursorX = 0x115;
            bHudListCursorY = 0x12A;
            bHudListLabelX = 0x144;
            bHudListLabelY = 0x12D;
            bHudListQuantityX = 0x21C;
            bHudListQuantityY = 0x12D;
            break;
        case 2:
            bHudListSpriteCount = 2;
            SPRITES(task) = fn_801E1C7C(8);
            COPY(task, 1, 0x2E);
            bHudListCursorX = 0x115;
            bHudListCursorY = 0x12A;
            bHudListLabelX = 0x144;
            bHudListLabelY = 0x12D;
            bHudListQuantityX = 0x21C;
            bHudListQuantityY = 0x12D;
            break;
        case 3: case 4: case 5: case 6: case 7: case 8:
            bHudListSpriteCount = 7;
            SPRITES(task) = fn_801E1C7C(0x1C);
            COPY(task, 1, 0x3E); COPY(task, 2, 0x3F); COPY(task, 3, 0x40);
            COPY(task, 4, 0x41); COPY(task, 5, 0x42); COPY(task, 6, 0x43);
            bHudListCursorX = 0x115;
            bHudListCursorY = 0x12A;
            bHudListLabelX = 0x144;
            bHudListLabelY = 0x12D;
            bHudListQuantityX = 0x21C;
            bHudListQuantityY = 0x12D;
            bHudListCategoryArrowX = 0x113;
            bHudListCategoryArrowY = 0x111;
            bHudListCategoryPulseX = 0x10E;
            bHudListCategoryPulseY = 0x10B;
            break;
        case 9: case 10: case 11: case 12: case 13: case 14:
            bHudListSpriteCount = 5;
            SPRITES(task) = fn_801E1C7C(0x14);
            COPY(task, 1, 0x44); COPY(task, 2, 0x45);
            COPY(task, 3, 0x4B); COPY(task, 4, 0x4C);
            bHudListCursorX = 0x115;
            bHudListCursorY = 0x12A;
            bHudListLabelX = 0x144;
            bHudListLabelY = 0x12D;
            bHudListQuantityX = 0x21C;
            bHudListQuantityY = 0x12D;
            bHudListCategoryArrowX = 0x113;
            bHudListCategoryArrowY = 0x111;
            bHudListCategoryPulseX = 0x10E;
            bHudListCategoryPulseY = 0x10B;
            break;
        }
        bHudListPulseDirection = 1;
        bHudListPulseAlpha = Z;
        COPY(task, 0, 0x3B);
        bHudListDescriptionX = 0x20;
        bHudListDescriptionY = 0x18D;
        bHudListMoveDirection = 0;
        task->unk19[0] = 1;
        task->unk20 = -1.3f;
        break;
    case 1:
        if (lbl_80347324 != 0) break;
        bHudListEnabledCategoryCount = 0;
        bHudListDescriptionVisible = (U8(WORK(task), 7) >> 1) & 1;
        if (bHudListPulseAlpha > 1.0 || 0.0 > bHudListPulseAlpha) {
            bHudListPulseDirection *= -1;
        }
        bHudListPulseAlpha += (f32)bHudListPulseDirection / 15.0f;
        if (!(U8(WORK(task), 7) & 1)) break;
        switch (S8(WORK(task), 6)) {
        case 0: bHudListMoveDirection = 0; break;
        case 1:
            bHudListMoveDirection = -1;
            --U8(WORK(task), 3);
            if (S8(WORK(task), 3) < 0) {
                U8(WORK(task), 3) = U8(WORK(task), 0) - 1;
            }
            break;
        case 2:
            bHudListMoveDirection = 1;
            ++U8(WORK(task), 3);
            if (S8(WORK(task), 3) >= S8(WORK(task), 0)) U8(WORK(task), 3) = 0;
            break;
        }
        bHudDrawSelectionList(task);
        break;
    case 2:
        bHudListSpriteIndex = 0;
        while (bHudListSpriteIndex < bHudListSpriteCount) {
            spriteImageFree(SPRITES(task)[bHudListSpriteIndex]);
            SPRITES(task)[bHudListSpriteIndex] = 0;
            ++bHudListSpriteIndex;
        }
        bHudListSpriteCount = 0;
        task->unk19[0] = 0xFF;
        break;
    case 0xFF: task->unk18 |= 0x40; break;
    }
    HUD_ANCHOR(0);
}

/* NON_MATCHING: bHudDrawSelectionList - Range-test/switch, literal-pool and scheduling probes retain register and branch-layout differences; all menu modes and selection sentinel paths were reviewed. */
void bHudDrawSelectionList(UnkTask *task)
{
    s32 type, index;
    BattleHudSpriteImage *sprite, *other;
    f32 saved;
    type = S8(WORK(task), 1);
    switch (type) {
    case 0: case 1: case 2: {
        bHudListEntryCount = S8(WORK(task), 0);
        if (bHudListEntryCount > 0) {
            spriteImageFree(SPRITES(task)[1]);
            SPRITES(task)[1] = 0;
            switch (bHudListEntryCount) {
            case 1: COPY(task, 1, 0x2D); break;
            case 2: COPY(task, 1, 0x2E); break;
            case 3: COPY(task, 1, 0x2F); break;
            case 4: COPY(task, 1, 0x30); break;
            case 5: COPY(task, 1, 0x31); break;
            default: COPY(task, 1, 0x31); break;
            }
            DRAW(SPRITES(task)[1], 0, 0,
                0.001f * (f32)bHudListSpriteIndex + -1.199f, Z, O, O);
        }
    } break;
    default: {
        other = GET(0x22);
        sprite = GET(0x21);
        switch (S8(WORK(task), 1)) {
        case 4: sprite->quads->color = 0xC8400000; break;
        case 6: sprite->quads->color = 0xC8000040; break;
        case 7: sprite->quads->color = 0xC82A2000; break;
        case 3: sprite->quads->color = 0xC8004000; break;
        case 5: sprite->quads->color = 0xC820002A; break;
        case 8: sprite->quads->color = 0xDC101820; break;
        case 9: case 10: case 11: case 12: case 13: case 14:
        default: sprite->quads->color = 0xC8101010; break;
        }
        DRAW(sprite, 0, 0, -1.191f, Z, O, O);
        DRAW(other, 0, 0, -1.191f, Z, O, O);
    }
    }
    saved = textGetPriority();
    textSetPriority(-1.0899f);
    bHudDrawSelectionListRows(task);
    textSetPriority(saved);
    type = S8(WORK(task), 1);
    if (type >= 3 && type < 15) {
        for (bHudListSpriteIndex = 0; bHudListSpriteIndex < bHudListSpriteCount; ++bHudListSpriteIndex) {
            type = S8(WORK(task), 1);
            index = bHudListSpriteIndex;
            if (type >= 3 && type < 9) {
                bHudListCategoryIndex = type - 3;
                if (index != 0 && (S8(WORK(task), 2) & (1 << (index - 1)))) {
                    ++bHudListEnabledCategoryCount;
                    if (index == S8(WORK(task), 1) - 2) {
                        DRAW(SPRITES(task)[index], 0, 0, -1.188f, Z, O, O);
                    } else {
                        DRAW(SPRITES(task)[index], 0, 0,
                            0.001f * (f32)index + -1.199f, Z, 0.5f, O);
                    }
                }
            } else if (type >= 9 && type < 15) {
                /* [V] No reference default assignment for an invalid actor
                 * selector; the -1..6 producer domain remains a precondition. */
                switch (S8(((u8 *)&gameState), 0x328 + lbl_8034732C)) {
                case 0: sprite = GET(0x45); break;
                case 1: sprite = GET(0x46); break;
                case 2: sprite = GET(0x47); break;
                case 3: sprite = GET(0x48); break;
                case 4: sprite = GET(0x49); break;
                case 5: sprite = GET(0x4A); break;
                case -1: case 6: sprite = GET(0x45); break;
                }
                spriteImageFree(SPRITES(task)[2]);
                SPRITES(task)[2] = spriteImageClone(sprite);
                index = bHudListSpriteIndex;
                bHudListCategoryIndex = S8(WORK(task), 1) - 9;
                if (index != 0 && (S8(WORK(task), 2) & (1 << (index - 1)))) {
                    if (index == S8(WORK(task), 1) - 8) {
                        DRAW(SPRITES(task)[index], 0, 0, -1.188f, Z, O, O);
                    } else {
                        DRAW(SPRITES(task)[index], 0, 0,
                            0.001f * (f32)index + -1.199f, Z, 0.5f, O);
                    }
                }
            }
        }
        type = S8(WORK(task), 1);
        if ((type >= 3 && type < 9 && bHudListEnabledCategoryCount > 1) ||
            (type >= 9 && type < 15 && S8(WORK(task), 3) == -1)) {
            sprite = GET(0x5C);
            sprite->x = (f32)(bHudListCategoryArrowX + bHudListCategoryIndex * 48);
            sprite->y = (f32)bHudListCategoryArrowY;
            DRAW(sprite, 0, 0, -1.09f, Z, O, O);
            sprite = GET(0x5D);
            sprite->x = (f32)(bHudListCategoryPulseX + bHudListCategoryIndex * 48);
            sprite->y = (f32)bHudListCategoryPulseY;
            DRAW(sprite, 1, 0, -1.07f, Z, O, bHudListPulseAlpha);
        }
    }
    if (S8(WORK(task), 3) != -1) {
        sprite = GET(0x5E);
        sprite->x = (f32)bHudListCursorX;
        sprite->y = (f32)(bHudListCursorY + S8(WORK(task), 3) * 24);
        DRAW(sprite, 1, 0, -1.09f, Z, O, O);
        if (S8(WORK(task), 5) > 1) {
            DRAW(GET(0x3A), 0, 0, -1.09f, Z, O, O);
            DRAW(GET(0x3C), 1, 0, -1.08f, Z, O, O);
            DRAW(GET(0x3D), 1, 0, -1.07f, Z, O, bHudListPulseAlpha);
        }
    }
    if (bHudListDescriptionVisible == 1) {
        sprite = SPRITES(task)[0];
        if (S8(WORK(task), 3) > 2) sprite->y = -108.0f + GET(0x3B)->y;
        else sprite->y = GET(0x3B)->y;
        DRAW(sprite, 0, 0, -1.0500001f, Z, O, O);
        saved = textGetPriority();
        textSetPriority(-1.0499f);
        bHudListTextScratch = TEXT(WORK(task), 0x14 + S8(WORK(task), 3) * 16);
        if (S8(WORK(task), 3) > 2) {
            textQueueString(bHudListDescriptionX, (s16)(s32)((f32)bHudListDescriptionY + -108.0f), bHudListTextScratch);
        } else {
            textQueueString(bHudListDescriptionX, bHudListDescriptionY, bHudListTextScratch);
        }
        textSetPriority(saved);
    }
}

__declspec(section ".sdata2") const u8 bHudListEnabledMarker[4] = {'E', 0, 0, 0};

__declspec(section ".sdata2") const char bHudListQuantityFormat[4] = "%2d";

__declspec(section ".sdata2") const u8 bHudListDisabledMarker[4] = {0x82, 0x64, 0, 0};

/* NON_MATCHING: bHudDrawSelectionListRows - Derived/separate row induction and literal-pool probes retain register-allocation differences; disabled rows, both negative quantity sentinels and each icon case were reviewed. */
void bHudDrawSelectionListRows(UnkTask *task)
{
    s32 i, offset, row, y;
    BattleHudSpriteImage *sprite;
    for (i = 0; i < S8(WORK(task), 0); ++i) {
        offset = i * 16;
        row = i * 24;
        y = 0x12D + row;
        bHudListTextScratch = TEXT(WORK(task), offset + 0x10);
        switch (S8(WORK(task), offset + 8)) {
        case 1:
            textQueueString(bHudListLabelX, bHudListLabelY + row, bHudListTextScratch);
            if (S8(WORK(task), offset + 9) == -1) {
                textQueueString(bHudListQuantityX, bHudListQuantityY + row, bHudListEnabledMarker);
            } else if (S8(WORK(task), offset + 9) != -2) {
                textPrintf(bHudListQuantityX, bHudListQuantityY + row, bHudListQuantityFormat, S8(WORK(task), offset + 9));
            }
            bHudListRowBrightness = O;
            break;
        case 0:
            textPushColor();
            textSetColor(0xFF606060);
            textQueueString(bHudListLabelX, bHudListLabelY + row, bHudListTextScratch);
            if (S8(WORK(task), offset + 9) == -1) {
                textQueueString(bHudListQuantityX, bHudListQuantityY + row, bHudListDisabledMarker);
            } else if (S8(WORK(task), offset + 9) != -2) {
                textPrintf(bHudListQuantityX, bHudListQuantityY + row, bHudListQuantityFormat, S8(WORK(task), offset + 9));
            }
            textPopColor(1);
            bHudListRowBrightness = 0.5f;
            break;
        }
        switch (S8(WORK(task), 1)) {
        case 4: sprite = GET(0x4E); break;
        case 6: sprite = GET(0x50); break;
        case 7: sprite = GET(0x51); break;
        case 3: sprite = GET(0x4D); break;
        case 5: sprite = GET(0x4F); break;
        case 8: sprite = GET(0x52); break;
        case 0: case 10:
            /* [V] The reference leaves its icon pointer unchanged outside
             * -1..6, rather than selecting a fallback resource. */
            switch (S8(((u8 *)&gameState), 0x328 + lbl_8034732C)) {
            case 0: sprite = GET(0x53); break;
            case 1: sprite = GET(0x54); break;
            case 2: sprite = GET(0x55); break;
            case 3: sprite = GET(0x56); break;
            case 4: sprite = GET(0x57); break;
            case 5: sprite = GET(0x58); break;
            case -1: case 6: sprite = GET(0x53); break;
            }
            if (S16(WORK(task), offset + 12) == S16(lbl_80309DE4[lbl_8034732C], 0xB6) &&
                U8(WORK(task), 1) == 10) {
                bHudTintSpriteForWeaponElement(sprite);
            } else {
                sprite->quads->color = 0xFFFFFFFF;
            }
            break;
        case 11: sprite = GET(0x5A); break;
        case 12: sprite = GET(0x5B); break;
        case 9: sprite = GET(0x59); break;
        case 13: case 14:
        default: sprite = GET(0x59); break;
        }
        sprite->x = 284.0f;
        sprite->y = (f32)y;
        DRAW(sprite, 0, 0, -1.188f, Z, bHudListRowBrightness, O);
    }
}

void bHudTintSpriteForWeaponElement(BattleHudSpriteImage *sprite)
{
    u32 color;
    switch (S8(lbl_80309DE4[lbl_8034732C], 0x100)) {
    case 0: color = 0xFF20FF0A; break;
    case 1: color = 0xFFFF4020; break;
    case 2: color = 0xFFC800FF; break;
    case 3: color = 0xFF0096FF; break;
    case 4: color = 0xFFFFC800; break;
    case 5: color = 0xFFDCDCDC; break;
    default: color = 0xFFFFFFFF; break;
    }
    sprite->quads->color = color;
}

void bHudCloseCommandWheel(void)
{
    bHudCommandWheelTaskHandle->unk19[0] = 5;
}

void bHudCreateCommandWheel(void *wheelWork)
{
    bHudCommandWheelTaskHandle = taskCreateAfterCurrent(lbl_803475A8, bHudCommandWheelTask);
    bHudCommandWheelTaskHandle->unk24 = fn_801E1C7C(4);
    *(void **)bHudCommandWheelTaskHandle->unk24 = wheelWork;
}

/* [V] The matrix helpers use the same axis, pivot and operation order in each
 * wheel path. Keep intermediate single-precision additions/subtractions. */
#define ROTATE_SPRITE(sprite, cx, cy, angle) do { \
    f32 matrix[16], axis[3], point[3], result[3]; \
    axis[0] = Z; axis[1] = Z; axis[2] = O; \
    point[0] = ((sprite)->x + 19.0f) - (cx); \
    point[1] = ((sprite)->y + 19.0f) - (cy); \
    point[2] = Z; \
    njUnitMatrix(matrix); \
    njRotate(matrix, axis, (angle)); \
    njCalcPoint(matrix, point, result); \
    (sprite)->x = (cx) + (result[0] - 19.0f); \
    (sprite)->y = (cy) + (result[1] - 19.0f); \
} while (0)

#define ROTATE_SHARED(sprite, cx, cy, angle) do { \
    point[0] = ((sprite)->x + 19.0f) - (cx); \
    point[1] = ((sprite)->y + 19.0f) - (cy); \
    point[2] = Z; \
    njUnitMatrix(matrix); \
    njRotate(matrix, axis, (angle)); \
    njCalcPoint(matrix, point, result); \
    (sprite)->x = (cx) + (result[0] - 19.0f); \
    (sprite)->y = (cy) + (result[1] - 19.0f); \
} while (0)

#define DRAW_WHEEL(task, angles, rotation) do { \
    s32 k; \
    for (k = 0; k < 7; ++k) { \
        DRAW(SPRITES(task)[k], 0, 0, 0.001f * (f32)k + -1.2f, \
             (angles)[k], S8(PTR(WORK(task), 0), k) == 0 ? 0.5f : O, O); \
    } \
    DRAW(SPRITES(task)[20], 0, 0, -1.1880001f, Z, O, O); \
    DRAW(SPRITES(task)[21], 0, 0, -1.1880001f, Z, O, O); \
    DRAW(SPRITES(task)[19], 0, 0, 0.001f * (f32)k + -1.2f, (rotation), O, O); \
    DRAW(SPRITES(task)[18], 0, 0, 0.001f * (f32)(k + 1) + -1.2f, Z, O, O); \
    i = k; \
} while (0)

/* NON_MATCHING: bHudCommandWheelTask - Shared/inner matrix scratch, live terminal indices and scalar/inline probes retain stack, register and scheduling differences; all states, transition exits, wraparound and fading paths were reviewed. */
void bHudCommandWheelTask(UnkTask *task)
{
    f32 matrix[16], axis[3], point[3], result[3];
    s32 i, direction, next;
    f32 angle, blend, shade;
    BattleHudSpriteImage *currentSprite, *nextLabel, *outgoingHighlight;
    HUD_ANCHOR(-100);
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        bHudWheelLastTask = task;
        SPRITES(task) = fn_801E1C7C(0x58);
        COPY(task, 0, 0xD); COPY(task, 1, 0xF); COPY(task, 2, 0x11);
        COPY(task, 3, 0xB); COPY(task, 4, 0xC); COPY(task, 5, 0xE); COPY(task, 6, 0x10);
        COPY(task, 7, 0x34); COPY(task, 8, 0x36); COPY(task, 9, 0x38);
        COPY(task, 10, 0x32); COPY(task, 11, 0x33); COPY(task, 12, 0x35); COPY(task, 13, 0x37);
        COPY(task, 14, 0x15); COPY(task, 17, 0x15); COPY(task, 15, 0x1F);
        COPY(task, 16, 0x20); COPY(task, 18, 0xA); COPY(task, 19, 9);
        COPY(task, 20, 0x1D); COPY(task, 21, 0x1E);
        bHudLayoutCommandWheel(SPRITES(task), S8(WORK(task), 4), lbl_80302A00);
        bHudWheelTurnDirection = 0;
        bHudWheelTurnFramesRemaining = 0;
        bHudWheelPreviousSelection = 0;
        bHudWheelPreviousPartySlot = S8(WORK(task), 8);
        bHudWheelArrowAlpha = Z;
        bHudWheelCurrentLabelAlpha = O;
        bHudWheelNextLabelAlpha = O;
        bHudWheelArrowPulseDirection = 1;
        bHudWheelOutgoingHighlightAlpha = O;
        lbl_80346B14 = O;
        bHudWheelIconAngleDegrees = Z;
        lbl_80346B1C = Z;
        bHudWheelTransitionFrame = 0;
        bHudWheelFrameRotation = Z;
        bHudWheelHighlightFlashFrame = 0;
        bHudAlternateCommandAnimationState = 0;
        bHudAlternateCommandEnabled = 0;
        task->unk20 = -1.3f;
        task->unk19[0] = 4;
        break;
    case 2:
        if (bHudAnimateAlternateCommand(task, &bHudAlternateCommandAnimationState) == 1) {
            U8(WORK(task), 5) = 3;
            task->unk19[0] = 4;
            bHudAlternateCommandEnabled = 1;
        }
        break;
    case 3:
        if (bHudWheelLastTask != task) bHudWheelLastTask = 0;
        ++bHudWheelTransitionFrame;
        bHudDrawCommandWheelTransition(SPRITES(task), S8(WORK(task), 4), bHudWheelTransitionFrame);
        bHudLayoutCommandWheel(SPRITES(task), S8(WORK(task), 4), lbl_80302A00);
        if (bHudWheelTransitionFrame == 2) {
            for (i = 0; i < 7; ++i) {
                spriteImageFree(SPRITES(task)[i]);
                SPRITES(task)[i] = 0;
            }
            COPY(task, 0, 0xD); COPY(task, 1, 0xF); COPY(task, 2, 0x11);
            COPY(task, 3, 0xB); COPY(task, 4, 0xC); COPY(task, 5, 0xE);
            if (bHudAlternateCommandEnabled == 1 && S8(WORK(task), 8) == 0) { COPY(task, 6, 0x12); }
            else { COPY(task, 6, 0x10); }
            bHudLayoutCommandWheel(SPRITES(task), S8(WORK(task), 4), lbl_80302A00);
            task->unk19[0] = 4;
        }
        break;
    case 4:
        if (lbl_80347324 == 0) {
            if (bHudAlternateCommandAnimationState == 0 && U8(PTR(WORK(task), 0), 6) == 2) {
                U8(WORK(task), 5) = 0xFF;
                task->unk19[0] = 2;
                U8(WORK(task), 6) = 0;
            }
            if (bHudWheelPreviousPartySlot != S8(WORK(task), 8)) {
                bHudWheelIconAngleDegrees = Z;
                lbl_80346B1C = Z;
                task->unk19[0] = 3;
                bHudWheelTransitionFrame = 0;
                if (bHudAlternateCommandEnabled == 1) {
                    if (S8(WORK(task), 8) != 0) {
                        spriteImageFree(SPRITES(task)[6]); COPY(task, 6, 0x10);
                        spriteImageFree(SPRITES(task)[13]); COPY(task, 13, 0x37);
                    } else {
                        spriteImageFree(SPRITES(task)[6]); COPY(task, 6, 0x12);
                        spriteImageFree(SPRITES(task)[13]); COPY(task, 13, 0x39);
                    }
                }
                bHudDrawCommandWheelTransition(SPRITES(task), S8(WORK(task), 4), bHudWheelTransitionFrame);
                bHudLayoutCommandWheel(SPRITES(task), S8(WORK(task), 4), lbl_80302A00);
                DRAW_WHEEL(task, lbl_80302A00, Z);
                bHudWheelPreviousPartySlot = S8(WORK(task), 8);
                break;
            }
            switch (S8(WORK(task), 6)) {
            case 1:
                bHudWheelTurnDirection = -1;
                bHudWheelTurnFramesRemaining = 3;
                bHudWheelPreviousSelection = S8(WORK(task), 5);
                break;
            case 2:
                bHudWheelTurnDirection = 1;
                bHudWheelTurnFramesRemaining = 3;
                bHudWheelPreviousSelection = S8(WORK(task), 5);
                break;
            }
            if (bHudWheelTurnDirection != 0) {
                --bHudWheelTurnFramesRemaining;
                axis[0] = Z; axis[1] = Z; axis[2] = O;
                for (i = 0; i < S8(WORK(task), 4); ++i) {
                    ROTATE_SHARED(SPRITES(task)[i], 102.0f, 381.0f,
                        -bHudWheelTurnDirection * -0x71C);
                }
                direction = bHudWheelTurnDirection;
                angle = 60.0f * (f32)direction + bHudWheelIconAngleDegrees;
                lbl_80302A00[0] = (f32)(s32)(182.04445f * (angle + -180.0f));
                lbl_80302A00[1] = (f32)(s32)(182.04445f * (angle + -360.0f));
                lbl_80302A00[2] = (f32)(s32)(182.04445f * (angle + -540.0f));
                lbl_80302A00[3] = (f32)(s32)(182.04445f * (angle + -720.0f));
                lbl_80302A00[4] = (f32)(s32)(182.04445f * (angle + -900.0f));
                lbl_80302A00[5] = (f32)(s32)(182.04445f * (angle + -1080.0f));
                lbl_80302A00[6] = (f32)(s32)(182.04445f * (angle + -1260.0f));
                bHudWheelIconAngleDegrees = angle;
                if (30.0f + angle <= 180.0f || Z <= angle - 30.0f) {
                    if ((s32)angle == 0) bHudWheelIconAngleDegrees = Z;
                    if ((s32)bHudWheelIconAngleDegrees == -121) bHudWheelIconAngleDegrees = 180.0f;
                }
                if (bHudWheelTurnFramesRemaining <= 0) {
                    U8(WORK(task), 5) = bHudWheelPreviousSelection + direction;
                    if (S8(WORK(task), 5) < 0) U8(WORK(task), 5) = 6;
                    if (S8(WORK(task), 5) >= 7) U8(WORK(task), 5) = 0;
                    bHudWheelTurnDirection = 0;
                } else U8(WORK(task), 5) = 0xFF;
                blend = (bHudWheelIconAngleDegrees / 6.0f) * 0.5f;
                lbl_80346B1C = blend;
                bHudWheelFrameRotation = (f32)(s32)(182.04445f * ((-15.0f * blend) / 15.0f));
            }
            currentSprite = nextLabel = outgoingHighlight = 0;
            bHudGetCommandWheelLabelSprites(task, &currentSprite, &nextLabel, &outgoingHighlight, bHudWheelTurnDirection);
            if ((u32)SPRITES(task)[14] > 0x8CFFFFFF) {
                SPRITES(task)[14] = 0;
                SPRITES(task)[14] = 0;
            }
            spriteImageFree(SPRITES(task)[14]);
            SPRITES(task)[14] = 0;
            if (currentSprite == 0) currentSprite = 0;
            SPRITES(task)[14] = spriteImageClone(currentSprite);
            if (bHudWheelTurnDirection != 0) {
                if (nextLabel == 0) nextLabel = 0;
                spriteImageFree(SPRITES(task)[17]);
                SPRITES(task)[17] = 0;
                SPRITES(task)[17] = spriteImageClone(nextLabel);
            }
            DRAW_WHEEL(task, lbl_80302A00, bHudWheelFrameRotation);
            if (S8(WORK(task), 5) != -1) {
                bHudWheelOutgoingHighlightAlpha = O;
                currentSprite = SPRITES(task)[S8(WORK(task), 5) + 7];
                if (S8(WORK(task), 7) != 0) {
                    currentSprite->quads->color = 0xFFC8C8C8;
                    DRAW(currentSprite, 0, 0, 0.001f * (f32)(i + 2) + -1.2f, Z, O, O);
                    bHudWheelHighlightFlashFrame = 0;
                } else {
                    if (bHudWheelHighlightFlashFrame >= 0 && bHudWheelHighlightFlashFrame < 3) {
                        u32 channel = (3 - bHudWheelHighlightFlashFrame) * 21 + 192;
                        currentSprite->quads->color = 0xFF0000C0 + ((channel & 255) << 16) + ((channel & 255) << 8);
                        DRAW(currentSprite, 0, 0, 0.001f * (f32)(i + 2) + -1.2f, Z, O, O);
                    } else {
                        currentSprite->quads->color = 0xFFC8C8C8;
                        DRAW(currentSprite, 0, 0, 0.001f * (f32)(i + 2) + -1.2f, Z, O, O);
                        bHudWheelHighlightFlashFrame = 4;
                    }
                    ++bHudWheelHighlightFlashFrame;
                }
            } else {
                bHudWheelOutgoingHighlightAlpha -= 0.33333334f;
                bHudWheelHighlightFlashFrame = 0;
                lbl_80346B14 = O - bHudWheelOutgoingHighlightAlpha;
                if (S8(WORK(task), 5) == -1) {
                    shade = S8(PTR(WORK(task), 0), bHudWheelPreviousSelection) == 0 ? 0.5f : O;
                } else {
                    bHudWheelOutgoingHighlightAlpha = O;
                    shade = 0.5f;
                }
                currentSprite = outgoingHighlight;
                currentSprite->quads->color = 0xFFC8C8C8;
                DRAW(currentSprite, 0, 0, 0.001f * (f32)(i + 2) + -1.2f, Z, shade, bHudWheelOutgoingHighlightAlpha);
            }
            if (S8(WORK(task), 5) == -1 || S8(PTR(WORK(task), 0), S8(WORK(task), 5)) == 0) {
                bHudWheelCurrentLabelAlpha -= 0.33333334f;
                bHudWheelNextLabelAlpha = O - bHudWheelCurrentLabelAlpha;
                if (S8(WORK(task), 5) == -1) {
                    shade = S8(PTR(WORK(task), 0), bHudWheelPreviousSelection) == 0 ? 0.5f : O;
                } else {
                    bHudWheelCurrentLabelAlpha = O;
                    shade = 0.5f;
                }
            } else {
                shade = O;
                bHudWheelCurrentLabelAlpha = O;
            }
            DRAW(SPRITES(task)[14], 0, 0, 0.001f * (f32)(i + 3) + -1.2f, Z, shade, bHudWheelCurrentLabelAlpha);
            if (bHudWheelTurnDirection != 0) {
                next = bHudWheelPreviousSelection + bHudWheelTurnDirection;
                if (next < 0) next += 7;
                else if (next > 6) next -= 7;
                DRAW(SPRITES(task)[17], 0, 0, 0.001f * (f32)(i + 4) + -1.2f, Z,
                    S8(PTR(WORK(task), 0), next) == 0 ? 0.5f : O, bHudWheelNextLabelAlpha);
            }
            if (U8(WORK(task), 9) == 1) {
                switch (bHudWheelTurnDirection) {
                case 0:
                    blend = bHudWheelArrowAlpha;
                    if (blend > 1.0 || 0.0 > blend) bHudWheelArrowPulseDirection *= -1;
                    DRAW(SPRITES(task)[15], 1, 0, -1.09f, Z, O, blend);
                    DRAW(SPRITES(task)[16], 1, 0, -1.09f, Z, O, bHudWheelArrowAlpha);
                    bHudWheelArrowAlpha += (f32)bHudWheelArrowPulseDirection / 15.0f;
                    break;
                case 1:
                    bHudWheelArrowPulseDirection = 1;
                    bHudWheelArrowAlpha = O;
                    DRAW(SPRITES(task)[16], 1, 0, -1.09f, Z, O, O);
                    bHudWheelArrowAlpha = Z;
                    break;
                case -1:
                    bHudWheelArrowPulseDirection = 1;
                    bHudWheelArrowAlpha = O;
                    DRAW(SPRITES(task)[15], 1, 0, -1.09f, Z, O, O);
                    bHudWheelArrowAlpha = Z;
                    break;
                }
            } else {
                bHudWheelArrowPulseDirection = -1;
                bHudWheelArrowAlpha = Z;
            }
            bHudWheelPreviousPartySlot = S8(WORK(task), 8);
        }
        if (lbl_8034733C == 4) {
            bHudAlternateCommandAnimationState = 0;
            bHudAlternateCommandEnabled = 0;
        }
        break;
    case 5:
        for (i = 0; i < 22; ++i) spriteImageFree(SPRITES(task)[i]);
        task->unk19[0] = 0xFF;
        break;
    case 0xFF: task->unk18 |= 0x40; break;
    }
    HUD_ANCHOR(0);
}

void bHudGetCommandWheelLabelSprites(UnkTask *task, BattleHudSpriteImage **currentLabel,
    BattleHudSpriteImage **nextLabel, BattleHudSpriteImage **outgoingHighlight, s32 direction)
{
    switch (S8(WORK(task), 5)) {
    case 3: *currentLabel = GET(0x15); return;
    case 4: *currentLabel = GET(0x16); return;
    case 0: *currentLabel = GET(0x17); return;
    case 1: *currentLabel = GET(0x19); return;
    case 6:
        if (bHudAlternateCommandEnabled == 1 && S8(WORK(task), 8) == 0) *currentLabel = GET(0x1C);
        else *currentLabel = GET(0x1A);
        return;
    case 5: *currentLabel = GET(0x18); return;
    case 2: *currentLabel = GET(0x1B); return;
    case -1: case 7: case 8: case 9: case 10: case 11: case 12:
    default:
        switch (bHudWheelPreviousSelection) {
        case 3:
            *currentLabel = GET(0x15); *outgoingHighlight = GET(0x32);
            if (direction == 1) *nextLabel = GET(0x16);
            else if (direction == -1) *nextLabel = GET(0x1B);
            break;
        case 4:
            *currentLabel = GET(0x16); *outgoingHighlight = GET(0x33);
            if (direction == 1) *nextLabel = GET(0x18);
            else if (direction == -1) *nextLabel = GET(0x15);
            break;
        case 0:
            *currentLabel = GET(0x17); *outgoingHighlight = GET(0x34);
            if (direction == 1) *nextLabel = GET(0x19);
            else if (direction == -1) {
                if (bHudAlternateCommandEnabled == 1 && S8(WORK(task), 8) == 0) *nextLabel = GET(0x1C);
                else *nextLabel = GET(0x1A);
            }
            break;
        case 1:
            *currentLabel = GET(0x19); *outgoingHighlight = GET(0x36);
            if (direction == 1) *nextLabel = GET(0x1B);
            else if (direction == -1) *nextLabel = GET(0x17);
            break;
        case 6:
            if (bHudAlternateCommandEnabled == 1 && S8(WORK(task), 8) == 0) *currentLabel = GET(0x1C);
            else *currentLabel = GET(0x1A);
            if (bHudAlternateCommandEnabled == 1 && S8(WORK(task), 8) == 0) *outgoingHighlight = GET(0x39);
            else *outgoingHighlight = GET(0x37);
            if (direction == 1) *nextLabel = GET(0x17);
            else if (direction == -1) *nextLabel = GET(0x18);
            break;
        case 5:
            *currentLabel = GET(0x18); *outgoingHighlight = GET(0x35);
            if (direction == 1) {
                if (bHudAlternateCommandEnabled == 1 && S8(WORK(task), 8) == 0) *nextLabel = GET(0x1A);
                else *nextLabel = GET(0x1C);
            } else if (direction == -1) *nextLabel = GET(0x16);
            break;
        case 2:
            *currentLabel = GET(0x1B); *outgoingHighlight = GET(0x38);
            if (direction == 1) *nextLabel = GET(0x15);
            else if (direction == -1) *nextLabel = GET(0x19);
            break;
        case 7: case 8: case 9: case 10: case 11: case 12:
        default:
            *currentLabel = GET(0x15); *outgoingHighlight = GET(0x32);
            if (direction == 1) *nextLabel = GET(0x19);
            else if (direction == -1) *nextLabel = GET(0x16);
            break;
        }
        break;
    }
}

/* NON_MATCHING: bHudAnimateAlternateCommand - Scoped/shared draw-loop induction and literal/inline/scheduling probes retain register allocation and branch differences; states 0-4, default completion and replacement order were reviewed. */
s32 bHudAnimateAlternateCommand(UnkTask *task, s32 *state)
{
    s32 done = 0;
    s32 i;
    switch (*state) {
    case 0:
        bHudAlternateCommandAnimationCycles = 0;
        for (i = 0; i < 7; ++i) spriteImageFree(SPRITES(task)[i]);
        COPY(task, 0, 0xD); COPY(task, 1, 0xF); COPY(task, 2, 0x11);
        COPY(task, 3, 0xB); COPY(task, 4, 0xC); COPY(task, 5, 0xE); COPY(task, 6, 0x10);
        lbl_80346B54 = Z;
        *state = 1;
        break;
    case 1:
        spriteImageFree(SPRITES(task)[6]); COPY(task, 6, 0x13);
        *state = 2;
        lbl_80346B54 += 0.1f;
        break;
    case 2:
        spriteImageFree(SPRITES(task)[6]); COPY(task, 6, 0x14);
        ++bHudAlternateCommandAnimationCycles;
        *state = bHudAlternateCommandAnimationCycles > 10 ? 4 : 3;
        lbl_80346B54 += 0.1f;
        break;
    case 3:
        spriteImageFree(SPRITES(task)[6]); COPY(task, 6, 8);
        SPRITES(task)[6]->x = GET(0x10)->x;
        SPRITES(task)[6]->y = GET(0x10)->y;
        *state = 1;
        lbl_80346B54 += 0.1f;
        break;
    case 4:
        sndPlaySequence(0, 7, 0x35);
        spriteImageFree(SPRITES(task)[6]); COPY(task, 6, 0x12);
        spriteImageFree(SPRITES(task)[13]); COPY(task, 13, 0x39);
        done = 1;
        lbl_80346B54 += 0.1f;
        break;
    default: done = 1; break;
    }
    bHudLayoutCommandWheel(SPRITES(task), S8(WORK(task), 4), bHudAlternateCommandIconAngles);
    DRAW_WHEEL(task, bHudAlternateCommandIconAngles, Z);
    return done;
}

void bHudDrawCommandWheelTransition(BattleHudSpriteImage **list, s32 count, s32 state)
{
    s32 i;
    f32 angles[7];
    switch (state) {
    case 0: break;
    case 3: break;
    case 1:
        for (i = 0; i < count; ++i) {
            spriteImageFree(list[i]);
            list[i] = 0;
            list[i] = spriteImageClone(GET(0x13));
        }
        bHudLayoutCommandWheel(list, count, angles);
        for (i = 0; i < 7; ++i) DRAW(list[i], 0, 0, 0.001f * (f32)i + -1.2f, Z, O, O);
        DRAW(list[20], 0, 0, -1.1880001f, Z, O, O);
        DRAW(list[21], 0, 0, -1.1880001f, Z, O, O);
        DRAW(list[19], 0, 0, 0.001f * (f32)i + -1.2f, Z, O, O);
        DRAW(list[18], 0, 0, 0.001f * (f32)(i + 1) + -1.2f, Z, O, O);
        break;
    case 2:
        for (i = 0; i < count; ++i) {
            spriteImageFree(list[i]);
            list[i] = 0;
            list[i] = spriteImageClone(GET(0x14));
        }
        bHudLayoutCommandWheel(list, count, angles);
        for (i = 0; i < 7; ++i) DRAW(list[i], 0, 0, 0.001f * (f32)i + -1.2f, Z, O, O);
        DRAW(list[20], 0, 0, -1.1880001f, Z, O, O);
        DRAW(list[21], 0, 0, -1.1880001f, Z, O, O);
        DRAW(list[19], 0, 0, 0.001f * (f32)i + -1.2f, Z, O, O);
        DRAW(list[18], 0, 0, 0.001f * (f32)(i + 1) + -1.2f, Z, O, O);
        break;
    }
}

__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus180;
__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus360;
__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus540;
__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus720;
__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus900;
__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus1080;
__declspec(section ".sdata2") extern const f32 bHudWheelAngleMinus1260;
/* NON_MATCHING: bHudLayoutCommandWheel - Cached runtime casts, literal folding and shared/inner matrix scratch probes retain stack and register differences; initial placement, three rotations and every angle write were reviewed. */
void bHudLayoutCommandWheel(BattleHudSpriteImage **list, s32 count, f32 *angles)
{
    s32 i, j;
    s32 zeroAngle, angleMinus180, angleMinus360, angleMinus540, angleMinus720, angleMinus900, angleMinus1080, angleMinus1260;
    f32 matrix[16], axis[3], point[3], result[3];
    axis[0] = Z; axis[1] = Z; axis[2] = O;
    for (i = 0; i < count; ++i) {
        point[0] = 67.0f;
        point[1] = -46.0f;
        point[2] = Z;
        njUnitMatrix(matrix);
        njRotate(matrix, axis, (s32)(182.04445f * (-30.0f * (f32)i)));
        njCalcPoint(matrix, point, result);
        list[i]->x = (result[0] - point[0]) + GET(0xB)->x;
        list[i]->y = (result[1] - point[1]) + GET(0xB)->y;
    }
    zeroAngle = (s32)Z;
    angleMinus180 = (s32)bHudWheelAngleMinus180; angleMinus360 = (s32)bHudWheelAngleMinus360;
    angleMinus540 = (s32)bHudWheelAngleMinus540; angleMinus720 = (s32)bHudWheelAngleMinus720;
    angleMinus900 = (s32)bHudWheelAngleMinus900; angleMinus1080 = (s32)bHudWheelAngleMinus1080; angleMinus1260 = (s32)bHudWheelAngleMinus1260;
    angles[0] = (f32)zeroAngle;
    angles[1] = (f32)angleMinus180;
    angles[2] = (f32)angleMinus360;
    angles[3] = (f32)angleMinus540;
    angles[4] = (f32)angleMinus720;
    angles[5] = (f32)angleMinus900;
    angles[6] = (f32)angleMinus1080;
    for (j = 0; j < 3; ++j) {
        axis[0] = Z; axis[1] = Z; axis[2] = O;
        for (i = 0; i < count; ++i) {
            ROTATE_SHARED(list[i], 102.0f, 381.0f, 0x1555);
        }
        angles[0] = (f32)angleMinus180;
        angles[1] = (f32)angleMinus360;
        angles[2] = (f32)angleMinus540;
        angles[3] = (f32)angleMinus720;
        angles[4] = (f32)angleMinus900;
        angles[5] = (f32)angleMinus1080;
        angles[6] = (f32)angleMinus1260;
    }
}
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus180 = -32768.0f;
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus360 = -65536.0f;
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus540 = -98304.0f;
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus720 = -131072.0f;
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus900 = -163840.0f;
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus1080 = -196608.0f;
__declspec(section ".sdata2") const f32 bHudWheelAngleMinus1260 = -229376.0f;


/* NON_MATCHING: bHudSpiritGaugeTask - Shared/inner matrix scratch, scalar-pool and scheduling probes retain floating-register and branch-layout differences; visibility modes, signed deltas, pause transitions and the reference allocation/release discrepancy were reviewed. */
void bHudSpiritGaugeTask(UnkTask *task)
{
    s32 maximum = S16(lbl_80347390, 6);
    s32 target = S16(lbl_80347390, 10);
    s32 pause, choice, i, value, n, width, ones, tens;
    u32 color;
    f32 current, saved, angle, rotation, delta, remainder;
    BattleHudSpriteImage *sprite, *bar;
    u8 *entry;
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        /* [V] The binary requests 0x4C but writes 21 pointers (0x54 bytes).
         * Its shutdown loop releases only 19. Preserve both observed counts. */
        task->unk24 = fn_801E1C7C(0x4C);
#define GAUGE_COPY(i, id) ((BattleHudSpriteImage **)task->unk24)[i] = spriteImageClone(GET(id))
        GAUGE_COPY(0, 8); GAUGE_COPY(1, 0); GAUGE_COPY(2, 1); GAUGE_COPY(3, 2);
        GAUGE_COPY(4, 3); GAUGE_COPY(5, 5); GAUGE_COPY(6, 6); GAUGE_COPY(7, 7);
        GAUGE_COPY(8, 7); GAUGE_COPY(9, 8); GAUGE_COPY(10, 4);
        GAUGE_COPY(11, 0x23); GAUGE_COPY(12, 0x24); GAUGE_COPY(13, 0x25);
        GAUGE_COPY(14, 0x26); GAUGE_COPY(15, 0x27); GAUGE_COPY(16, 0x28);
        GAUGE_COPY(17, 0x29); GAUGE_COPY(18, 0x2A); GAUGE_COPY(19, 0x2B); GAUGE_COPY(20, 0x2C);
#undef GAUGE_COPY
        i = 0;
        value = 0;
        while (value != -1 && i < 4) {
            value = S8(((u8 *)&gameState), 0x328 + i);
            ++i;
        }
        bHudSpiritGaugePartyCount = value == -1 ? i - 1 : i;
        bHudSpiritNumberPulseDirection = -1;
        bHudSpiritGaugeVisible = 1;
        bHudSpiritAnimation.state = 0;
        bHudSpiritAnimation.maximumSpirit = (f32)S16(lbl_80347390, 6);
        bHudSpiritAnimation.currentSpirit = (f32)S16(lbl_80347390, 8);
        bHudSpiritAnimation.availableSpirit = (f32)S16(lbl_80347390, 10);
        task->unk20 = -1.3f;
        /* fall through */
    case 1:
        bHudSpiritNumberAlpha = O;
        bHudSpiritGaugeIconAngleDegrees = -121.4f;
        bHudSpiritGaugeIconTurnDirection = 0;
        ((BattleHudSpriteImage **)task->unk24)[0]->x = 84.0f;
        ((BattleHudSpriteImage **)task->unk24)[0]->y = 37.0f;
        bHudSpiritGaugePreviousActionKind = -1;
        bHudSpiritGaugePreviousMenuSuppressed = lbl_80347324;
        task->unk19[0] = 2;
        break;
    case 2:
        current = (f32)S16(lbl_80347390, 8);
        pause = lbl_80347324;
        switch (bHudUpdateSpiritGaugeDisplayMode()) {
        case 0:
            current = bHudUpdateSpiritAnimation(&bHudSpiritAnimation);
            bHudSpiritGaugeVisible = 1;
            break;
        case 1: bHudSpiritGaugeVisible = 0; break;
        case 2:
            current = bHudUpdateSpiritAnimation(&bHudSpiritAnimation);
            bHudSpiritGaugeVisible = 1;
            break;
        case 3:
            entry = battleUpdateActionBanner();
            saved = textGetPriority();
            textSetPriority(-1.199f);
            textQueueString(0xE0, 0x27, entry + 11);
            textSetPriority(saved);
            DRAW(GET(0x67), 0, 0, -1.2f, Z, O, O);
            bHudSpiritGaugeVisible = 0;
            break;
        case 4:
            current = bHudUpdateSpiritAnimation(&bHudSpiritAnimation);
            bHudSpiritGaugeVisible = 1;
            break;
        default: bHudSpiritGaugeVisible = 1; break;
        }
        choice = battleGetSelectedActionKind();
        if (bHudSpiritGaugePreviousActionKind != choice) {
            spriteImageFree(((BattleHudSpriteImage **)task->unk24)[9]);
            ((BattleHudSpriteImage **)task->unk24)[9] = 0;
#define REPLACE(id) ((BattleHudSpriteImage **)task->unk24)[9] = spriteImageClone(GET(id))
            switch (choice) {
            case 3: REPLACE(0xB); break;
            case 1: REPLACE(0xF); break;
            case 4: REPLACE(0xC); break;
            case 5: REPLACE(0xE); break;
            case 0: REPLACE(0xD); break;
            case 6:
                if (bHudAlternateCommandEnabled == 1 && lbl_8034732C == 0) { REPLACE(0x12); }
                else { REPLACE(0x10); }
                break;
            case 2: REPLACE(0x11); break;
            case 7: case 8: case 9: case 10: case 11: case 12:
            default: REPLACE(0xB); break;
            }
#undef REPLACE
        }
        bHudSpiritGaugePreviousActionKind = choice;
        if (bHudSpiritGaugePreviousMenuSuppressed != pause) {
            if (pause == 1) {
                bHudSpiritGaugeIconTurnDirection = -1;
                bHudSpiritGaugeIconAngleDegrees = -121.4f;
                ((BattleHudSpriteImage **)task->unk24)[0]->x = 84.0f;
                ((BattleHudSpriteImage **)task->unk24)[0]->y = 37.0f;
            } else bHudSpiritGaugeIconTurnDirection = 1;
        }
        sprite = ((BattleHudSpriteImage **)task->unk24)[0];
        ROTATE_SPRITE(sprite, 51.0f, 57.0f, bHudSpiritGaugeIconTurnDirection * -0xA4F);
        angle = -40.466667f * (f32)bHudSpiritGaugeIconTurnDirection + bHudSpiritGaugeIconAngleDegrees;
        rotation = (f32)(s32)(182.04445f * angle);
        bHudSpiritGaugeIconAngleDegrees = angle;
        if (-20.233334f + angle <= -121.4f || Z <= angle - -20.233334f) {
            bHudSpiritGaugeIconTurnDirection = 0;
            if ((s32)angle == 0) bHudSpiritGaugeIconAngleDegrees = Z;
            if ((s32)bHudSpiritGaugeIconAngleDegrees == -121) {
                bHudSpiritGaugePreviousActionKind = -1;
                bHudSpiritGaugeIconAngleDegrees = -121.4f;
            }
        }
        width = (s32)((500.0f * current) / (f32)maximum);
        ((BattleHudSpriteImage **)task->unk24)[4]->quads->x1 =
            ((BattleHudSpriteImage **)task->unk24)[4]->quads->x0 + (f32)width;
        ((BattleHudSpriteImage **)task->unk24)[9]->x = ((BattleHudSpriteImage **)task->unk24)[0]->x;
        ((BattleHudSpriteImage **)task->unk24)[9]->y = ((BattleHudSpriteImage **)task->unk24)[0]->y;
        bHudSpiritGaugePreviousMenuSuppressed = pause;
        if (bHudSpiritGaugeVisible == 1) {
            DRAW(((BattleHudSpriteImage **)task->unk24)[9], 0, 0, -1.199f, rotation, O, O);
            delta = 500.0f * (f32)(s32)((f32)target - current);
            remainder = 500.0f * (current - (f32)(s32)(current - (f32)target));
            for (i = 0; i < 10; ++i) {
                if (i == 9 || i == 0) continue;
                if (i == 4) {
                    if (bHudSpiritGaugePartyCount > lbl_8034732C) {
                        sprite = ((BattleHudSpriteImage **)task->unk24)[10];
                        bar = GET(3);
                        sprite->x = (f32)width + bar->x;
                        width = (s32)(delta / (f32)maximum);
                        sprite->quads->x1 = sprite->quads->x0 + (f32)width;
                        if (width < 0) {
                            sprite->quads->color = 0xB4FF6400;
                            if (bHudSpiritGaugeVisible == 1) DRAW(sprite, 1, 0, -1.189f, Z, O, O);
                            width = (s32)(remainder / (f32)maximum);
                            ((BattleHudSpriteImage **)task->unk24)[4]->quads->x1 =
                                ((BattleHudSpriteImage **)task->unk24)[4]->quads->x0 + (f32)width;
                        }
                    }
                    DRAW(((BattleHudSpriteImage **)task->unk24)[i], 1, 0,
                        0.001f * (f32)(i + 1) + -1.2f, Z, O, O);
                } else {
                    DRAW(((BattleHudSpriteImage **)task->unk24)[i], 0, 0,
                        0.001f * (f32)(i + 1) + -1.2f, Z, O, O);
                }
            }
        }
        if (bHudSpiritGaugePartyCount > lbl_8034732C && target != (s32)current) {
            tens = target / 10;
            ones = target % 10;
            if (bHudSpiritNumberAlpha > 1.0 || 0.0 > bHudSpiritNumberAlpha) bHudSpiritNumberPulseDirection *= -1;
            saved = (f32)target / (f32)maximum;
            COLOR(saved, color);
            bHudSpiritNumberAlpha += (f32)bHudSpiritNumberPulseDirection / 15.0f;
        } else {
            value = (s32)current;
            tens = value / 10;
            ones = value % 10;
            bHudSpiritNumberAlpha = O;
            bHudSpiritNumberPulseDirection = -1;
            saved = current / (f32)maximum;
            COLOR(saved, color);
        }
        if (tens != 0) {
            bar = GET(0x23);
            ((BattleHudSpriteImage **)task->unk24)[tens + 11]->x = bar->x;
            ((BattleHudSpriteImage **)task->unk24)[tens + 11]->quads->color = color;
            if (bHudSpiritGaugeVisible == 1) {
                DRAW(((BattleHudSpriteImage **)task->unk24)[tens + 11], 0, 0, -1.189f, Z, O, bHudSpiritNumberAlpha);
            }
        }
        bar = GET(0x23);
        ((BattleHudSpriteImage **)task->unk24)[ones + 11]->x = 16.0f + bar->x;
        ((BattleHudSpriteImage **)task->unk24)[ones + 11]->quads->color = color;
        if (bHudSpiritGaugeVisible == 1) {
            DRAW(((BattleHudSpriteImage **)task->unk24)[ones + 11], 0, 0, -1.189f, Z, O, bHudSpiritNumberAlpha);
            saved = textGetPriority();
            textSetPriority(-1.188f);
            textQueueString(0x45, 0x28, bHudSpiritMaximumSeparator);
            textQueueDecimalNumber(0x51, 0x28, maximum, 0xC002);
            textSetPriority(saved);
        }
        break;
    case 3:
        for (i = 0; i < 19; ++i) {
            spriteImageFree(((BattleHudSpriteImage **)task->unk24)[i]);
            ((BattleHudSpriteImage **)task->unk24)[i] = 0;
        }
        task->unk19[0] = 0xFF;
        /* fall through */
    case 0xFF:
        task->unk18 |= 0x40;
        lbl_8034731C = 0;
        break;
    }
}

__declspec(section ".sdata2") const u8 bHudSpiritMaximumSeparator[4] = {'/', 0, 0, 0};

/* NON_MATCHING: bHudUpdateSpiritGaugeDisplayMode - Range/switch and signed-byte comparison probes retain register and branch differences; targeted reference/C instruction checks cover timing boundaries, null records, table subtypes and default modes. */
s32 bHudUpdateSpiritGaugeDisplayMode(void)
{
    u8 *entry;
    s32 bannerFrame, itemSubtype;
    switch (lbl_8034733C) {
    case 1: return 0;
    case 4:
        entry = battleUpdateActionBanner();
        if (entry == 0) {
            bHudSpiritBannerFrames = 0;
            return 1;
        }
        bannerFrame = ++bHudSpiritBannerFrames;
        if ((s32)U8(entry, 10) == 1) {
            switch (S16(entry, 4)) {
            case 9:
                if (bannerFrame >= 0 && bannerFrame < 39) return 3;
                if (bannerFrame >= 39 && bannerFrame < 78) return 2;
                return 2;
            case 13:
                itemSubtype = S8(lbl_802C7C34, S16(entry, 6) * 0x24 + 0x12);
                switch (itemSubtype) {
                case 34: case 35:
                    if (bannerFrame >= 0 && bannerFrame < 39) return 3;
                    if (bannerFrame >= 39 && bannerFrame < 78) return 2;
                    return 2;
                default: break;
                }
                if (bHudSpiritBannerFrames >= 0 && bHudSpiritBannerFrames < 78) return 3;
                return 3;
            case 12:
                if (U8(lbl_802C4BF0, S16(entry, 6) * 0x30 + 0x15) == 0x29) {
                    if (bannerFrame >= 0 && bannerFrame < 39) return 3;
                    if (bannerFrame >= 39 && bannerFrame < 117) return 3;
                    return 2;
                }
                if (bannerFrame >= 0 && bannerFrame < 39) return 2;
                if (bannerFrame >= 39 && bannerFrame < 78) return 4;
                return 3;
            default:
                if (bHudSpiritBannerFrames >= 0 && bHudSpiritBannerFrames < 39) return 2;
                if (bHudSpiritBannerFrames >= 39 && bHudSpiritBannerFrames < 78) return 4;
                return 3;
            }
        }
        if (bannerFrame >= 0 && bannerFrame < 78) return 3;
        return 3;
    }
    return 1;
}

f32 bHudUpdateSpiritDisplay(void)
{
    return bHudUpdateSpiritAnimation(&bHudSpiritAnimation);
}

void bHudRequestSpiritDisplaySnap(void)
{
    if (bHudSpiritAnimation.state == 1) bHudSpiritAnimation.state = 2;
}

f32 bHudUpdateSpiritAnimation(BattleHudSpiritAnimation *animation)
{
    f32 currentSpirit;
    animation->maximumSpirit = (f32)S16(lbl_80347390, 6);
    animation->currentSpirit = (f32)S16(lbl_80347390, 8);
    animation->availableSpirit = (f32)S16(lbl_80347390, 10);
    switch (animation->state) {
    case 0:
        bHudSpiritAnimationActive = bHudSpiritChangeDelayFrames = bHudSpiritChangePending = 0;
        bHudDisplayedSpirit = animation->currentSpirit;
        bHudSpiritSettledValue = animation->currentSpirit;
        animation->state = 1;
        break;
    case 1:
        currentSpirit = animation->currentSpirit;
        if (animation->currentSpirit != (f32)(s32)bHudSpiritSettledValue) {
            bHudSpiritChangePending = 1;
            bHudSpiritAnimationDifference = bHudSpiritSettledValue - currentSpirit;
            bHudSpiritAnimationStep = bHudSpiritAnimationDifference / 39.0f;
        }
        if (bHudSpiritChangePending == 1) ++bHudSpiritChangeDelayFrames;
        if (bHudSpiritChangeDelayFrames > 1) bHudSpiritAnimationActive = 1;
        if (bHudSpiritAnimationActive == 1) {
            bHudDisplayedSpirit -= bHudSpiritAnimationStep;
            if (bHudSpiritAnimationStep > Z) {
                if (bHudDisplayedSpirit <= animation->currentSpirit) {
                    bHudSpiritAnimationStep = Z;
                    bHudSpiritSettledValue = animation->currentSpirit;
                    bHudDisplayedSpirit = animation->currentSpirit;
                    bHudSpiritAnimationActive = 0;
                    bHudSpiritChangeDelayFrames = 0;
                }
            } else {
                if (bHudDisplayedSpirit >= animation->currentSpirit) {
                    bHudSpiritAnimationStep = Z;
                    bHudSpiritSettledValue = animation->currentSpirit;
                    bHudDisplayedSpirit = animation->currentSpirit;
                    bHudSpiritAnimationActive = 0;
                    bHudSpiritChangeDelayFrames = 0;
                }
            }
        } else bHudSpiritChangePending = 0;
        break;
    case 2:
        bHudSpiritAnimationStep = Z;
        bHudSpiritSettledValue = animation->currentSpirit;
        bHudDisplayedSpirit = animation->currentSpirit;
        bHudSpiritAnimationActive = 0;
        bHudSpiritChangeDelayFrames = 0;
        animation->state = 1;
        break;
    }
    animation->displayedSpirit = bHudDisplayedSpirit;
    return bHudDisplayedSpirit;
}


