#ifndef GAME_SCRIPT_SCPT_OVERLAY_EVENT_H
#define GAME_SCRIPT_SCPT_OVERLAY_EVENT_H

#include "types.h"

/* [V] Partial external-state layout from the five reference bodies; the
 * intervening bytes and original declarations remain unknown. */
typedef struct scptEventLabelEntry {
    u32 codeOffset;
    char labelName[16];
} scptEventLabelEntry;

typedef struct scptOverlayEventState {
    u8 *bytecode;
    u32 *cursor;
    u8 unk8[0x818];
    scptEventLabelEntry *labelTable;
    u32 labelCount;
    u8 unk828[0x434];
    s32 fadeEnabled;
    u32 fadeColor;
    f32 fadePriority;
    u8 unkC68[0xC0C];
    s32 executionActive;
} scptOverlayEventState;

typedef struct scptArgbColor {
    u8 alpha, red, green, blue;
} scptArgbColor;

typedef struct scptColorVertex {
    f32 x, y, z;
    scptArgbColor color;
} scptColorVertex;

extern scptOverlayEventState lbl_8030CEA0;

void scptDrawFadeOverlay(void);
void scptDrawBlendedColorRect(const scptArgbColor *, f32, f32, f32, f32, f32);
/* [V] The busy value 1 rejects selection; an unsuccessful lookup still sets
 * it to 1. Successful selection also replaces the script cursor at +4. */
u32 *scptStartEventByName(const char *);
u32 *scptStartActorEvent(s32);
/* [V] Evaluates the first operand after the matched record's first word.
 * Zero returns false; all other values, including NaN, return true. */
BOOL scptTestActorEventCondition(s32);

#endif
