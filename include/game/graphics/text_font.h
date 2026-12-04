#ifndef GAME_GRAPHICS_TEXT_FONT_H
#define GAME_GRAPHICS_TEXT_FONT_H

#include "types.h"

/* [V] Offsets and extents checked against all 33 reference functions.
 * [I] Descriptive type and field names are inferred; unused fields remain unknown. */
typedef struct textLayoutState {
    f32 cursorX, cursorY, priority, spaceScale, lineScale, unk14, unk18, unk1C, unk20;
} textLayoutState;

typedef struct textDrawState {
    u32 colorArgb;
    textLayoutState layout;
} textDrawState;

typedef struct textEntry {
    textDrawState drawState;
    s32 continueCursor;
    struct textEntry *next;
    s16 codeCount;
    u16 codes[1];
} textEntry;

typedef struct fontGlyphVertex {
    f32 x, y, u, v;
} fontGlyphVertex;

typedef struct fontGlyphRecord {
    u16 compressed, byteLength;
    u8 *bitmap;
} fontGlyphRecord;

typedef struct fontGlyphGroup {
    fontGlyphRecord *glyphs;
    u32 glyphCount;
} fontGlyphGroup;

typedef struct fontAfntHeader {
    u8 magic[4];
    u32 unk4;
    fontGlyphGroup *groups;
    u32 groupCount;
} fontAfntHeader;

void textDrawQueuedEntries(void);
void fontDrawGlyph(u16, textLayoutState *, f32 *, f32 *);
void fontDrawTextEntry(textEntry *);
void fontBuildGlyphQuad(s32, u16, f32, f32, textLayoutState *, fontGlyphVertex *, f32 *, f32 *);
void fontRleDecodeGlyph(u8 *, const u8 *);
/* [V] The final input captures the reference's r5 live-in on a lookup miss.
 * Its sole caller leaves its layout pointer in r5 after fontBuildGlyphQuad. */
u8 *fontGetGlyphBitmap(u16, BOOL *, fontGlyphRecord *);
textEntry *textAllocEntryFromStringLimited(const u8 *, s16);
textEntry *textAllocEntryFromString(const u8 *);
textEntry *textQueueStringContinuationLimited(const u8 *, s16);
textEntry *textQueueDecimalNumber(s16, s16, u32, u16);
textEntry *textQueueStringLimited(s16, s16, const u8 *, s16);
textEntry *textQueueString(s16, s16, const u8 *);
textEntry *textPrintf(s16, s16, const char *, ...);
u8 *textCopySjisStringLimited(u8 *, const u8 *, s16);
u32 textGetStringByteLength(const char *);
u16 textReadSjisChar(const u8 **);
textDrawState *textCopyDrawState(textDrawState *);
void textSetSpacingScale(f32, f32);
void textSetPriority(f32);
f32 textGetPriority(void);
void textSetColor(u32);
void textPopColor(s32);
void textPushColor(void);
fontAfntHeader *fontRelocateAfnt(fontAfntHeader *);
BOOL fontIsAfntReady(void);
void textResetDrawStateAndQueue(void);
void fontFreeBuffers(void);
BOOL fontUpdateAfntLoad(void);
void fontFinishAfntLoad(void);
void fontWaitAfntRead(void);
void fontLoadUsFontDataAsync(void);
void fontAfntReadCallback(s32, void *);
void fontInitRomFont(void);

#endif
