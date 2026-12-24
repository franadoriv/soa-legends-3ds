#include "game/graphics/text_font.h"

/* [V] Partial unit: all assigned data matches, but nine functions retain
 * instruction differences. The faithful build uses the assembly fallback.
 * A C-link probe failed the original DOL hash; see the job report. */

#pragma readonly_strings on
#pragma common off

/* [V] Heap APIs index a 0x0C-stride table with this integer handle. */
extern s32 mainGeneralHeap;
extern s32 mainFontAndTextureHeap;
extern s32 lbl_80347F0C, lbl_80347F10;
extern void *OSAllocFromHeapClear(s32, u32);
extern void OSFreeToHeap(s32, void *);
extern f32 priorityToDepth(f32);
extern void njColorBlendingMode(s32, s32);
extern void fn_8029CB74(void);
extern void fn_80296F28(void);
extern void *memset(void *, s32, u32);
extern void *memcpy(void *, const void *, u32);
extern u32 strlen(const char *);
extern void GXClearVtxDesc(void);
extern void GXSetVtxDesc(u32, u32);
extern void GXSetVtxAttrFmt(u32, u32, u32, u32, u8);
extern void GXInitTexObj(void *, void *, u16, u16, u32, u32, u32, u8);
extern void GXLoadTexObj(void *, u32);
extern void DCStoreRange(void *, u32);
extern void GXSetNumChans(u8);
extern void GXSetNumTexGens(u8);
extern void GXSetNumTevStages(u8);
extern void GXSetTevDirect(u32);
extern void GXSetTexCoordGen2(u32, u32, u32, u32, u32, u32);
extern void GXSetTevOrder(u32, u32, u32, u32);
extern void GXSetTevSwapMode(u32, u32, u32);
extern void GXSetTevColorIn(u32, u32, u32, u32, u32);
extern void GXSetTevColorOp(u32, u32, u32, u32, u32, u32);
extern void GXSetTevAlphaIn(u32, u32, u32, u32, u32);
extern void GXSetTevAlphaOp(u32, u32, u32, u32, u32, u32);
extern void GXSetChanCtrl(u32, u8, u32, u32, u32, u32, u32);
extern void GXSetTevColor(u32, const void *);
extern void GXBegin(u32, u32, u16);
extern char *OSGetFontTexel(char *, void *, s32, s32, s32 *);
extern u16 OSGetFontEncode(void);
extern BOOL OSLoadFont(void *, void *);
extern BOOL fioChangeToRootDir(void);
extern BOOL DVDOpen(const char *, void *);
extern BOOL DVDClose(void *);
extern BOOL DVDReadAsyncPrio(void *, void *, s32, s32, void (*)(s32, void *), s32);

#ifdef PORT_GUEST
/* The port's own letters (port/host/font_port.c, SOAL_FONT): ASCII from an atlas of 6x12-texel cells in the ring's
 * last textures, which the game's own letters then leave alone, sampled without filtering. */
extern u8 *port_font_atlas(u8 *ring);
extern s32 port_font_drawn(u32 code);
extern u32 port_font_ring(void);
extern void port_font_slot(u32 slot);
extern void port_font_reset(void);
extern void GXInitTexObjLOD(void *, u32, u32, f32, f32, f32, u8, u8, u32);

/* A coordinate on an even console pixel: a whole pixel of the 3DS's picture, which is half the console's. */
static f32 fontEvenPixel(f32 v)
{
    return 2.0f * (f32)(s32)(v * 0.5f + (v < 0.0f ? -0.5f : 0.5f));
}

/* The letter's quad on whole pixels, its coordinates the atlas's cell: 16 cells a row from code 0x20. */
static void fontAtlasQuad(u16 code, fontGlyphVertex *vertices)
{
    s32 index = code - 0x20;
    f32 left = (f32)(index % 16) / 16.0f, top = (f32)(index / 16) / 14.0f;
    f32 x = fontEvenPixel(vertices[0].x), y = fontEvenPixel(vertices[0].y);
    vertices[0].x = vertices[3].x = x;
    vertices[1].x = vertices[2].x = x + 12.0f;
    vertices[0].y = vertices[1].y = y;
    vertices[2].y = vertices[3].y = y + 24.0f;
    vertices[0].u = vertices[3].u = left;
    vertices[1].u = vertices[2].u = left + 1.0f / 16.0f;
    vertices[0].v = vertices[1].v = top;
    vertices[2].v = vertices[3].v = top + 1.0f / 14.0f;
}

/* The port: the European disc's text (SOAL_LANG, port/host/lang.c) is one byte a letter, Windows-1252, as the
 * European program reads it: every byte is a letter, and FontData.EU draws 0x20-0xFF from one group of cells of two
 * letters each, as FontData.US draws ASCII. */
extern s32 port_text_single_byte(void);
const char fontEuDataPath[12] = "FontData.EU";
#define TEXT_SINGLE_BYTE port_text_single_byte()
#define FONT_HALF_CELLS_END (port_text_single_byte() ? 0x100 : 0x80)
/* A string of the program too short for its translation is read from where the language put it. */
extern const void *port_text(const void *text);
#define TEXT_OF(src) ((src) = port_text(src))
#else
#define TEXT_OF(src) (src)
#define TEXT_SINGLE_BYTE 0
#define FONT_HALF_CELLS_END 0x80
#endif

typedef struct fontSjisGlyphRange {
    u16 firstCode, lastCode, groupIndex, firstGlyphIndex;
} fontSjisGlyphRange;
typedef struct fontSjisGlyphException {
    u16 code, glyphIndex;
} fontSjisGlyphException;

const char fontUsDataPath[12] = "FontData.US";
fontSjisGlyphRange fontSjisGlyphRanges[4] = {
    {0x8140, 0x81AB, 1, 0}, {0x824F, 0x82F1, 1, 0xCF},
    {0x8340, 0x83AA, 1, 0x180}, {0x8754, 0x875D, 1, 0x1E1}
};
fontSjisGlyphException fontSjisGlyphExceptions[15] = {
    {0x8443, 0x243}, {0x8444, 0x244}, {0x8447, 0x247},
    {0x8449, 0x249}, {0x8455, 0x255}, {0x8458, 0x258},
    {0x845A, 0x25A}, {0x845B, 0x25B}, {0x845C, 0x25C},
    {0x845E, 0x25E}, {0x845F, 0x25F}, {0x8460, 0x260},
    {0x8471, 0x271}, {0x8473, 0x273}, {0x8474, 0x274}
};
void (*fontAfntLoadSteps[3])(void) = {fontLoadUsFontDataAsync, fontWaitAfntRead, fontFinishAfntLoad};

/* [V] Defining these after the functions preserves the reference BSS order
 * without changing the compiler's inlining or literal-pool behavior. */
extern u32 fontGlyphTextureObject[9];
extern fontGlyphVertex fontGlyphVertices[4];
extern textDrawState textCurrentDrawState;
extern u32 textColorStack[8];
extern u32 fontDvdFileInfo[15];

#pragma explicit_zero_data on
u32 fontGlyphAddColor[2] = {0, 0};
#pragma explicit_zero_data off

/* [V] The final pointer's reference extent includes a trailing unused word. */
struct { fontAfntHeader *header; u32 unk4; } fontAfntData;
u8 *fontGlyphTextureBuffer;
u32 fontGlyphCacheIndex;
/* [V] The reference's byte-sized symbols are also accessed as aligned words;
 * the following three padding bytes belong to this unit in both cases. */
u8 textActiveColorRgba;
f32 textLineStartX, textCursorY, textCursorX;
u8 textActiveColorArgb;
textEntry *textQueueHead, *textQueueTail;
s32 textQueueCount, textColorStackDepth, fontAfntLoadStage;
u16 fontRomEncoding;
void *fontRomData;
const char fontAfntMagic[4] = {'A', 'F', 'N', 'T'};

/* [V] Invalid lead bytes return 0x8197 without advancing the input. */
#define DECODE(p, c) \
    { u32 lead = *(p); (c) = lead; \
    if (lead < 0x80 || TEXT_SINGLE_BYTE) { (p)++; } \
    else if (lead >= 0x81 && lead <= 0x98) { \
        (c) = (u16)(lead << 8) | (p)[1]; (p) += 2; \
    } else { (c) = 0x8197; } }

#ifdef PORT_GUEST
/* The port: text queued while a widget is anchored to an edge of the picture (port/host/gfx_fifo.c port_hud_anchor) is
 * drawn anchored the same way: the anchor kept in continueCursor's bits 8-15, the continuation flag in its low byte. */
extern void port_hud_anchor(s32 percent);
extern s32 port_hud_current(void);
#define TEXT_ANCHOR ((s32)((u32)(u8)(s8)port_hud_current() << 8))
#define TEXT_CONTINUES(entry) (((entry)->continueCursor & 0xFF) != 0)
#define TEXT_ANCHOR_OF(entry) ((s32)(s8)((u32)(entry)->continueCursor >> 8))
#else
#define TEXT_ANCHOR 0
#define TEXT_CONTINUES(entry) ((entry)->continueCursor != 0)
#endif

#define ENQUEUE(p, x, y) \
    (p)->continueCursor = TEXT_ANCHOR; \
    (p)->drawState = textCurrentDrawState; \
    (p)->drawState.layout.cursorX = (x); \
    (p)->drawState.layout.cursorY = (y); \
    if (textQueueCount != 0) { \
        textQueueTail->next = (p); textQueueTail = (p); \
    } else { textQueueTail = (p); textQueueHead = (p); } \
    (p)->next = 0; textQueueCount++;

void textDrawQueuedEntries(void)
{
    s32 count;
    textEntry *drawnEntry, *entry;
    if (textQueueCount != 0) {
        count = textQueueCount;
        entry = textQueueHead;
        textCursorX = 0.0f;
        textCursorY = 0.0f;
        textLineStartX = 0.0f;
        njColorBlendingMode(0, 8);
        njColorBlendingMode(1, 6);
        fn_8029CB74();
        GXClearVtxDesc();
        GXSetVtxDesc(9, 1);
        GXSetVtxDesc(13, 1);
        GXSetVtxAttrFmt(7, 9, 1, 4, 0);
        GXSetVtxAttrFmt(7, 13, 1, 4, 0);
#ifdef PORT_GUEST
        {
            s32 anchor = 0;
            do {
                drawnEntry = entry;
                if (TEXT_ANCHOR_OF(entry) != anchor) port_hud_anchor(anchor = TEXT_ANCHOR_OF(entry));
                fontDrawTextEntry(entry);
                entry = entry->next;
                OSFreeToHeap(mainFontAndTextureHeap, drawnEntry);
            } while (--count > 0);
            if (anchor) port_hud_anchor(0);
        }
#else
        do {
            drawnEntry = entry;
            fontDrawTextEntry(entry);
            entry = entry->next;
            OSFreeToHeap(mainFontAndTextureHeap, drawnEntry);
        } while (--count > 0);
#endif
        fn_80296F28();
        textQueueCount = 0;
        textCurrentDrawState.layout.priority = -1.0699999f;
    }
}

/* NON_MATCHING: fontDrawGlyph - Argument-order probes matched the renderer; explicitly supplying the lookup's r5 live-in now adds argument setup so unsupported codes retain the reference descriptor behavior. */
void fontDrawGlyph(u16 code, textLayoutState *layout, f32 *nextX, f32 *nextY)
{
    f32 depth = priorityToDepth(layout->priority);
    u8 *dest;
    BOOL compressed;
    char text[3];
    s32 width;
    u32 color1, color2;
    fontGlyphVertex *vertex;
    f32 i;
#ifdef PORT_GUEST
    u8 *atlas = 0;
    if (fontGlyphCacheIndex >= port_font_ring()) fontGlyphCacheIndex = 0;
#endif
    dest = fontGlyphTextureBuffer + fontGlyphCacheIndex * 0x120;
    if (fontAfntLoadStage >= 3) {
        u8 *src;
        fontBuildGlyphQuad(0, code, 24.0f, 24.0f, layout, fontGlyphVertices, nextX, nextY);
#ifdef PORT_GUEST
        if (port_font_drawn(code)) atlas = port_font_atlas(fontGlyphTextureBuffer);
        if (atlas != 0) fontAtlasQuad(code, fontGlyphVertices);
        else {
        port_font_slot((u32)fontGlyphCacheIndex);
#endif
        src = fontGetGlyphBitmap(code, &compressed, (fontGlyphRecord *)layout);
        if (src == 0) return;
        if (compressed != 0) fontRleDecodeGlyph(dest, src);
        else memcpy(dest, src, 0x120);
#ifdef PORT_GUEST
        }
#endif
    } else {
        if (code < 0x80) { text[0] = code; text[1] = 0; }
        else *(u16 *)text = code;
        text[2] = 0;
        memset(dest, 0, 0x120);
        OSGetFontTexel(text, dest, 0, 6, &width);
        fontBuildGlyphQuad(1, code, width, 24.0f, layout, fontGlyphVertices, nextX, nextY);
    }
#ifdef PORT_GUEST
    if (atlas != 0) {
        GXInitTexObj(fontGlyphTextureObject, atlas, 96, 168, 0, 0, 0, 0);
        GXInitTexObjLOD(fontGlyphTextureObject, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0); /* GX_NEAR both ways */
        GXLoadTexObj(fontGlyphTextureObject, 7);
    } else {
#endif
    GXInitTexObj(fontGlyphTextureObject, dest, 24, 24, 0, 0, 0, 0);
    GXLoadTexObj(fontGlyphTextureObject, 7);
    DCStoreRange(dest, 0x120);
#ifdef PORT_GUEST
    }
#endif
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetNumTevStages(1);
    GXSetTevDirect(0);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetTevOrder(0, 0, 7, 0xFF);
    GXSetTevSwapMode(0, 0, 0);
    GXSetTevColorIn(0, 15, 2, 8, 4);
    GXSetTevColorOp(0, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(0, 7, 1, 4, 2);
    GXSetTevAlphaOp(0, 0, 0, 0, 1, 0);
    GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
    color1 = *(u32 *)&textActiveColorRgba;
    GXSetTevColor(1, &color1);
    color2 = fontGlyphAddColor[0];
    GXSetTevColor(2, &color2);
    vertex = fontGlyphVertices;
    GXBegin(0x80, 7, 4);
    for (i = 0.0f; i < 4.0f; i += 1.0f, vertex++) {
        f32 y = vertex->y;
        f32 x = vertex->x;
        *(volatile f32 *)0xCC008000 = x;
        *(volatile f32 *)0xCC008000 = y;
        *(volatile f32 *)0xCC008000 = depth;
        y = vertex->v;
        x = vertex->u;
        *(volatile f32 *)0xCC008000 = x;
        *(volatile f32 *)0xCC008000 = y;
    }
#ifdef PORT_GUEST
    if (atlas != 0) return; /* no texture of the ring used */
#endif
    fontGlyphCacheIndex++;
    fontGlyphCacheIndex &= 0x1FF;
}

void fontDrawTextEntry(textEntry *entry)
{
    textLayoutState state;
    f32 nextGlyphBottomY;
    u16 *text;
    s32 count;
    if (*(u32 *)&textActiveColorArgb != entry->drawState.colorArgb) {
        *(u32 *)&textActiveColorArgb = entry->drawState.colorArgb;
        ((volatile u8 *)&textActiveColorRgba)[0] = ((volatile u8 *)&textActiveColorArgb)[1];
        ((volatile u8 *)&textActiveColorRgba)[1] = ((volatile u8 *)&textActiveColorArgb)[2];
        ((volatile u8 *)&textActiveColorRgba)[2] = ((volatile u8 *)&textActiveColorArgb)[3];
        ((volatile u8 *)&textActiveColorRgba)[3] = ((volatile u8 *)&textActiveColorArgb)[0];
    }
    state = entry->drawState.layout;
    if (!TEXT_CONTINUES(entry)) {
        textLineStartX = state.cursorX;
        textCursorX = state.cursorX;
        textCursorY = state.cursorY;
    } else {
        state.cursorX = textCursorX;
        state.cursorY = textCursorY;
    }
    count = entry->codeCount;
    text = entry->codes;
    while (count > 0) {
        u16 code = *text;
        if (code == 10) {
            state.cursorY += 24.0f * state.lineScale;
            state.cursorX = textLineStartX;
        } else if (code == 32) {
            state.cursorX += 12.0f * state.spaceScale;
        } else if (code != 0xFFFF && code < 0x8890) {
            fontDrawGlyph(code, &state, &state.cursorX, &nextGlyphBottomY);
        }
        text++;
        count--;
    }
    textCursorX = state.cursorX;
    textCursorY = state.cursorY;
}

/* NON_MATCHING: fontBuildGlyphQuad - Array, separate-corner and walking-pointer probes leave different address reuse and floating register allocation; both geometry branches and aliased outputs were reviewed. */
void fontBuildGlyphQuad(s32 useRomFont, u16 code, f32 width, f32 height,
                  textLayoutState *state, fontGlyphVertex *vertices, f32 *nextX, f32 *nextY)
{
    if (useRomFont == 0 && code < FONT_HALF_CELLS_END) {
        vertices[0].x = state->cursorX;
        vertices[0].y = state->cursorY;
        vertices[0].u = (s32)code % 2 == 0 ? 0.0f : 0.5f;
        vertices[0].v = 0.0f;
        vertices[1].x = state->cursorX + 12.0f;
        vertices[1].y = state->cursorY;
        vertices[1].u = 0.5f + vertices[0].u;
        vertices[1].v = 0.0f;
        vertices[2].x = vertices[1].x;
        vertices[2].y = state->cursorY + 24.0f;
        vertices[2].u = vertices[1].u;
        vertices[2].v = 1.0f;
        vertices[3].x = state->cursorX;
        vertices[3].y = vertices[2].y;
        vertices[3].u = vertices[0].u;
        vertices[3].v = 1.0f;
    } else {
        f32 u;
        vertices[0].x = state->cursorX;
        u = width / 24.0f;
        vertices[0].y = state->cursorY;
        vertices[0].u = 0.0f;
        vertices[0].v = 0.0f;
        vertices[1].x = state->cursorX + width;
        vertices[1].y = state->cursorY;
        vertices[1].u = u;
        vertices[1].v = 0.0f;
        vertices[2].x = vertices[1].x;
        vertices[2].y = state->cursorY + height;
        vertices[2].u = u;
        vertices[2].v = 1.0f;
        vertices[3].x = state->cursorX;
        vertices[3].y = vertices[2].y;
        vertices[3].u = 0.0f;
        vertices[3].v = 1.0f;
    }
    *nextX = vertices[2].x;
    *nextY = vertices[2].y;
}

void fontRleDecodeGlyph(u8 *dest, const u8 *src)
{
    u32 total = 0;
    /* [V] Widening this loaded byte preserves the reference register allocation. */
    unsigned long long runValue;
    u32 i;
    u8 value;
    u32 count;
    while (total < 0x120) {
        count = src[1];
        runValue = src[0];
        i = 0;
        value = runValue;
        src += 2;
        for (; i < count; i++) { *dest++ = value; total++; }
    }
}

u8 *fontGetGlyphBitmap(u16 code, BOOL *compressed, fontGlyphRecord *entry)
{
    fontGlyphGroup *groups = fontAfntData.header->groups;
    if (code >= 0x20 && code < FONT_HALF_CELLS_END) {
        entry = groups[0].glyphs + ((s32)code - 0x20) / 2;
#ifdef PORT_GUEST
    } else if (TEXT_SINGLE_BYTE) {
        return 0; /* FontData.EU has no other group: no letter */
#endif
    } else {
        u32 i = 0;
        fontSjisGlyphRange *range = fontSjisGlyphRanges;
        BOOL found = 0;
        do {
            if (range->firstCode <= code && code <= range->lastCode) {
                entry = groups[range->groupIndex].glyphs + (range->firstGlyphIndex + (code - range->firstCode));
                found = 1;
            } else { i++; range++; }
        } while (i < 4 && !found);
        if (!found) {
            fontSjisGlyphException *item = fontSjisGlyphExceptions;
            i = 0;
            do {
                if (code == item->code) {
                    entry = groups[1].glyphs;
                    entry = entry + item->glyphIndex;
                    found = 1;
                } else { i++; item++; }
            } while (i < 15 && !found);
        }
    }
    /* [V] A miss leaves r5 unchanged. Read that incoming descriptor instead
     * of introducing an uninitialized C pointer or substituting a glyph. */
    *compressed = entry->compressed != 0;
    return entry->bitmap;
}

#pragma dont_inline on
/* NON_MATCHING: textAllocEntryFromStringLimited - Top-tested, rotated, inline-call and widened-decoder probes leave byte-decoder register differences; signed limit wrap, newline counting, zero count and allocation failure were reviewed. */
textEntry *textAllocEntryFromStringLimited(const u8 *src, s16 limit)
{
    s32 count = 0;
    const u8 *p = src;
    textEntry *entry;
    u32 code;
    u16 *out;
    TEXT_OF(src);
    p = src;
    goto next_code;
    while ((u16)code != 0) {
        if ((u16)code != 10 && --limit <= 0) break;
        count++;
next_code:
        DECODE(p, code);
    }
    if (count == 0) return 0;
    entry = OSAllocFromHeapClear(mainFontAndTextureHeap, ((count + 1) / 2) * 4 + 0x34);
    if (entry == 0) return 0;
    p = src;
    entry->codeCount = count;
    out = entry->codes;
    for (; count > 0; count--) {
        DECODE(p, code);
        *out++ = code;
    }
    return entry;
}

/* NON_MATCHING: textAllocEntryFromString - Decoder signedness, intermediate width and expression probes retain different register allocation and constant hoisting; byte counting and decoding intentionally have different invalid-lead behavior. */
textEntry *textAllocEntryFromString(const u8 *src)
{
    s32 count, size, i;
    const u8 *p;
    textEntry *entry;
    u32 code;
    u16 *out;
    if (src == 0) return 0;
    TEXT_OF(src);
    size = strlen((const char *)src);
    count = 0;
    p = src;
    for (i = 0; i < size; i++, p++) {
        if (*p >= 0x80 && !TEXT_SINGLE_BYTE) { i++; p++; }
        count++;
    }
    if (count == 0) return 0;
    entry = OSAllocFromHeapClear(mainFontAndTextureHeap, ((count + 1) / 2) * 4 + 0x34);
    if (entry == 0) return 0;
    p = src;
    entry->codeCount = count;
    out = entry->codes;
    for (; count > 0; count--) {
        DECODE(p, code);
        *out++ = code;
    }
    return entry;
}
#pragma dont_inline off

textEntry *textQueueStringContinuationLimited(const u8 *src, s16 limit)
{
    textEntry *entry;
    if (src == 0) entry = 0;
    else {
        entry = textAllocEntryFromStringLimited(src, limit);
        if (entry != 0) { ENQUEUE(entry, 0.0f, 0.0f); }
    }
    if (entry != 0) entry->continueCursor |= 1;
    return entry;
}

/* NON_MATCHING: textQueueDecimalNumber - Decimal remainder, indexed/pointer padding and temporary-order probes leave register and loop-layout differences; all width/padding flag combinations and zero formatting were reviewed. */
textEntry *textQueueDecimalNumber(s16 x, s16 y, u32 value, u16 flags)
{
    char text[12];
    u32 divisor = 1000000000;
    u32 width = flags & 0x3FFF;
    s32 first = -1, count = 0, start;
    char *p = text;
    textEntry *entry;
    while (divisor != 0) {
        *p = value / divisor + '0';
        if (*p != '0' && first < 0) first = count;
        value %= divisor;
        divisor /= 10;
        p++; count++;
    }
    if (first < 0) first = count - 1;
    text[count] = 0;
    if (flags & 0x8000) {
        if (flags & 0x4000) {
            start = count - width;
            if (start < 0) start = 0;
            for (p = text + start; p < text + first; p++) *p = ' ';
            if (first < start) start = first;
        } else start = first;
    } else {
        start = count - width;
        if (start < 0) start = 0;
        else if (first < start) start = first;
    }
    entry = textAllocEntryFromString((const u8 *)(text + start));
    if (entry != 0) { ENQUEUE(entry, x, y); }
    return entry;
}

textEntry *textQueueStringLimited(s16 x, s16 y, const u8 *src, s16 limit)
{
    textEntry *entry;
    if (src == 0) return 0;
    entry = textAllocEntryFromStringLimited(src, limit);
    if (entry != 0) { ENQUEUE(entry, x, y); }
    return entry;
}

textEntry *textQueueString(s16 x, s16 y, const u8 *src)
{
    textEntry *entry;
    if (src == 0) return 0;
    entry = textAllocEntryFromString(src);
    if (entry != 0) { ENQUEUE(entry, x, y); }
    return entry;
}

/* [V] Metrowerks EABI varargs record: three words, with GPR/FPR indices
 * in the first two bytes. __builtin_va_info emits the register-save setup. */
typedef struct textEabiVaList {
    u8 gprIndex, fprIndex, reserved[2];
    void *inputArgArea, *regSaveArea;
} textEabiVaList;
extern s32 vsprintf(char *, const char *, textEabiVaList *);

textEntry *textPrintf(s16 x, s16 y, const char *format, ...)
{
    textEabiVaList args;
    char text[256];
    __builtin_va_info(&args);
    vsprintf(text, format, &args);
    return textQueueString(x, y, (const u8 *)text);
}

/* NON_MATCHING: textCopySjisStringLimited - Pretested/do-loop and decoder-width/type probes leave allocation and halfword-truncation differences; nonpositive limits, terminator copying and invalid-lead non-advancement are preserved. */
u8 *textCopySjisStringLimited(u8 *dest, const u8 *src, s16 limit)
{
    s32 count = limit;
    if (count <= 0) return dest;
    TEXT_OF(src);
    do {
        u32 code;
        DECODE(src, code);
        if ((u16)code >= 0x100) { *dest++ = code >> 8; *dest++ = code; }
        else *dest++ = code;
        count--;
        if ((u16)code == 0) return dest;
    } while (count > 0);
    return dest;
}

u32 textGetStringByteLength(const char *src) { return strlen(src); }

/* NON_MATCHING: textReadSjisChar - Lead/result widths, signed-byte pointers, separate low-byte temporaries and combination-order probes leave register/scheduling differences; all lead-byte classes retain the reference pointer advancement. */
u16 textReadSjisChar(const u8 **src)
{
    u16 lead = **src;
    u16 code = lead;
    if (lead < 0x80 || TEXT_SINGLE_BYTE) (*src)++;
    else if (lead >= 0x81 && lead <= 0x98) {
        u8 low;
        (*src)++;
        low = *(*src)++;
        code = (u8)low;
        code |= (u16)(lead << 8);
    } else code = 0x8197;
    return code;
}

textDrawState *textCopyDrawState(textDrawState *dest)
{
    *dest = textCurrentDrawState;
    return dest;
}

void textSetSpacingScale(f32 spaceScale, f32 lineScale)
{
    textCurrentDrawState.layout.spaceScale = spaceScale;
    textCurrentDrawState.layout.lineScale = lineScale;
}
void textSetPriority(f32 priority) { textCurrentDrawState.layout.priority = priority; }
f32 textGetPriority(void) { return textCurrentDrawState.layout.priority; }
void textSetColor(u32 colorArgb) { textCurrentDrawState.colorArgb = colorArgb; }

void textPopColor(s32 count)
{
    if (count > 0 && textColorStackDepth - count >= 0) {
        textColorStackDepth -= count;
        textCurrentDrawState.colorArgb = textColorStack[textColorStackDepth];
    }
}
void textPushColor(void)
{
    if (textColorStackDepth < 8) {
        u32 colorArgb = textCurrentDrawState.colorArgb;
        textColorStack[textColorStackDepth] = colorArgb;
        textColorStackDepth++;
    }
}

#pragma dont_inline on
fontAfntHeader *fontRelocateAfnt(fontAfntHeader *font)
{
    u8 tag[4];
    BOOL valid;
    u32 i, j;
    fontGlyphGroup *group;
    *(u32 *)tag = *(const u32 *)fontAfntMagic;
    if (font->magic[0] != tag[0]) valid = 0;
    else if (font->magic[1] != tag[1]) valid = 0;
    else if (font->magic[2] != tag[2]) valid = 0;
    else if (font->magic[3] != tag[3]) valid = 0;
    else valid = 1;
    if (valid) {
        font->groups = (void *)((u32)font->groups + (u32)font);
        group = font->groups;
        for (i = 0; i < font->groupCount; group++, i++) {
            fontGlyphRecord *entry;
            group->glyphs = (void *)((u32)group->glyphs + (u32)font);
            entry = group->glyphs;
            for (j = 0; j < group->glyphCount; j++, entry++)
                entry->bitmap = (void *)((u32)entry->bitmap + (u32)font);
        }
    }
    return font;
}
#pragma dont_inline off

BOOL fontIsAfntReady(void) { return fontAfntLoadStage >= 3; }

void textResetDrawStateAndQueue(void)
{
    textCurrentDrawState.colorArgb = 0xFFC0C0C0;
    textCurrentDrawState.layout.lineScale = 1.0f;
    textCurrentDrawState.layout.spaceScale = 1.0f;
    textCurrentDrawState.layout.unk14 = 0.0f;
    textCurrentDrawState.layout.unk18 = lbl_80347F10;
    textCurrentDrawState.layout.unk1C = 0.0f;
    textCurrentDrawState.layout.unk20 = lbl_80347F0C;
    textCurrentDrawState.layout.priority = -1.0699999f;
    textQueueTail = 0;
    textQueueHead = 0;
    textQueueCount = 0;
    textColorStackDepth = 0;
    memset(textColorStack, 0, 0x20);
}

void fontFreeBuffers(void)
{
    if (fontAfntData.header != 0) {
        OSFreeToHeap(mainFontAndTextureHeap, fontAfntData.header);
        fontAfntData.header = 0;
    }
    if (fontGlyphTextureBuffer != 0) {
        OSFreeToHeap(mainFontAndTextureHeap, fontGlyphTextureBuffer);
        fontGlyphTextureBuffer = 0;
    }
    if (fontRomData != 0) {
        OSFreeToHeap(mainGeneralHeap, fontRomData);
        fontRomData = 0;
    }
    fontGlyphCacheIndex = 0;
    fontAfntLoadStage = 0;
#ifdef PORT_GUEST
    port_font_reset();
#endif
}

BOOL fontUpdateAfntLoad(void)
{
    if (fontAfntLoadStage < 3) { fontAfntLoadSteps[fontAfntLoadStage](); return 0; }
    return 1;
}

void fontFinishAfntLoad(void)
{
    DVDClose(fontDvdFileInfo);
    fontRelocateAfnt(fontAfntData.header);
    if (fontRomData != 0) {
        OSFreeToHeap(mainGeneralHeap, fontRomData);
        fontRomData = 0;
    }
    fontAfntLoadStage = 3;
}
void fontWaitAfntRead(void) {}

void fontLoadUsFontDataAsync(void)
{
    fioChangeToRootDir();
#ifdef PORT_GUEST
    if (DVDOpen(TEXT_SINGLE_BYTE ? fontEuDataPath : fontUsDataPath, fontDvdFileInfo)) {
#else
    if (DVDOpen(fontUsDataPath, fontDvdFileInfo)) {
#endif
        DVDReadAsyncPrio(fontDvdFileInfo, fontAfntData.header, 0x13020, 0, fontAfntReadCallback, 2);
        fontAfntLoadStage = 1;
    }
}
void fontAfntReadCallback(s32 result, void *file) { fontAfntLoadStage = 2; }

void fontInitRomFont(void)
{
    u32 size;
    void *temporary;
    fontGlyphCacheIndex = 0;
    fontAfntLoadStage = 0;
    fontAfntData.header = OSAllocFromHeapClear(mainFontAndTextureHeap, 0x13020);
    fontGlyphTextureBuffer = OSAllocFromHeapClear(mainFontAndTextureHeap, 0x24000);
#ifdef PORT_GUEST
    port_font_reset();
#endif
    fontRomEncoding = OSGetFontEncode();
    if (fontRomEncoding == 1) { size = 0x90EE4; temporary = (void *)0x4D000; }
    else { size = 0x10120; temporary = (void *)0x3000; }
    fontRomData = OSAllocFromHeapClear(mainGeneralHeap, size);
    temporary = OSAllocFromHeapClear(mainGeneralHeap, (u32)temporary);
    OSLoadFont(fontRomData, temporary);
    OSFreeToHeap(mainGeneralHeap, temporary);
    textResetDrawStateAndQueue();
}

/* [V] These uninitialized definitions emit in reverse declaration order. */
u32 fontGlyphTextureObject[9];
fontGlyphVertex fontGlyphVertices[4];
textDrawState textCurrentDrawState;
u32 textColorStack[8];
u32 fontDvdFileInfo[15];
