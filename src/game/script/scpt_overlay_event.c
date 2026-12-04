#include "game/script/scpt_overlay_event.h"
#include "game/system/main.h"

#pragma readonly_strings on

/* [V] These numeric literals and the six-byte format generate the private
 * .sdata2 payload; the linker supplies its final two zero padding bytes. */

extern s32 strlen(const char *);
extern s32 strcmp(const char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern f32 scptAnarize(u32 **);
extern void njColorBlendingMode(s32, s32);
extern void fn_8028A26C(s32);
extern void fn_8028A0F4(scptColorVertex *, s32);
extern void fn_8028A268(void);

void scptDrawFadeOverlay(void)
{
    if (lbl_8030CEA0.fadeEnabled != 0 && (lbl_8030CEA0.fadeColor & 0xFF000000) != 0) {
        scptDrawBlendedColorRect((scptArgbColor *)&lbl_8030CEA0.fadeColor, lbl_8030CEA0.fadePriority,
                    0.0f, 640.0f, 0.0f, 480.0f);
    }
}

/* NON_MATCHING: scptDrawBlendedColorRect - The shared color load is scheduled before the first three vertex stores after scalar and aggregate color probes; vertex values and drawing calls match the reference. */
void scptDrawBlendedColorRect(const scptArgbColor *color, f32 priority, f32 left, f32 right, f32 top, f32 bottom)
{
    scptColorVertex vertices[4];
    f32 depth = priorityToDepth(priority);
    vertices[0].x = left;
    vertices[0].y = top;
    vertices[0].z = depth;
    vertices[0].color = *color;
    vertices[1].x = right;
    vertices[1].y = top;
    vertices[1].z = depth;
    vertices[1].color = *color;
    vertices[2].x = left;
    vertices[2].y = bottom;
    vertices[2].z = depth;
    vertices[2].color = *color;
    vertices[3].x = right;
    vertices[3].y = bottom;
    vertices[3].z = depth;
    vertices[3].color = *color;
    njColorBlendingMode(0, 8);
    njColorBlendingMode(1, 6);
    fn_8028A26C(1);
    fn_8028A0F4(vertices, 4);
    fn_8028A268();
}

/* NON_MATCHING: scptStartEventByName - Index initialization and length-compare operand order differ after pointer/record loops, signedness and 24 loop-shape probes; busy, null, miss and cursor-update paths were reviewed. */
u32 *scptStartEventByName(const char *labelName)
{
    u32 *eventCode;
    if (lbl_8030CEA0.executionActive == 1) {
        return 0;
    }
    lbl_8030CEA0.executionActive = 1;
    if (labelName == 0) {
        eventCode = 0;
    } else {
        s32 nameLength = strlen(labelName);
        s32 labelIndex;
        u32 entryByteOffset;
        for (entryByteOffset = labelIndex = 0; labelIndex < lbl_8030CEA0.labelCount; entryByteOffset += 0x14, labelIndex++) {
            if (strcmp(labelName, ((scptEventLabelEntry *)((u8 *)lbl_8030CEA0.labelTable + entryByteOffset))->labelName) == 0 &&
                (s32)strlen(((scptEventLabelEntry *)((u8 *)lbl_8030CEA0.labelTable + entryByteOffset))->labelName) == nameLength) {
                eventCode = (u32 *)(lbl_8030CEA0.bytecode +
                    (lbl_8030CEA0.labelTable[labelIndex].codeOffset & ~3));
                goto found;
            }
        }
        eventCode = 0;
    }
found:
    if (eventCode == 0) {
        return 0;
    }
    lbl_8030CEA0.cursor = eventCode;
    return eventCode;
}

/* NON_MATCHING: scptStartActorEvent - Inlined lookup initialization and compare order differ after wrapper/expanded bodies and 24 loop-shape probes; formatting and sticky busy-state behavior are preserved. */
u32 *scptStartActorEvent(s32 actorId)
{
    char labelName[16];
    u32 *eventCode;
    if (lbl_8030CEA0.executionActive == 1) {
        return 0;
    }
    sprintf(labelName, "M%05d", actorId);
    lbl_8030CEA0.executionActive = 1;
    if (labelName == 0) {
        eventCode = 0;
    } else {
        s32 nameLength = strlen(labelName);
        s32 labelIndex;
        u32 entryByteOffset;
        for (entryByteOffset = labelIndex = 0; labelIndex < lbl_8030CEA0.labelCount; entryByteOffset += 0x14, labelIndex++) {
            if (strcmp(labelName, ((scptEventLabelEntry *)((u8 *)lbl_8030CEA0.labelTable + entryByteOffset))->labelName) == 0 &&
                (s32)strlen(((scptEventLabelEntry *)((u8 *)lbl_8030CEA0.labelTable + entryByteOffset))->labelName) == nameLength) {
                eventCode = (u32 *)(lbl_8030CEA0.bytecode +
                    (lbl_8030CEA0.labelTable[labelIndex].codeOffset & ~3));
                goto found;
            }
        }
        eventCode = 0;
    }
found:
    if (eventCode == 0) {
        return 0;
    }
    lbl_8030CEA0.cursor = eventCode;
    return eventCode;
}

/* NON_MATCHING: scptTestActorEventCondition - Lookup initialization and compare operand order differ after cursor-temporary, boolean and 24 loop-shape probes; missing-name, cursor advance and unordered nonzero evaluation are preserved. */
BOOL scptTestActorEventCondition(s32 actorId)
{
    char labelName[16];
    u32 *eventCode;
    u32 *conditionCursor;
    sprintf(labelName, "M%05d", actorId);
    if (labelName == 0) {
        eventCode = 0;
    } else {
        s32 nameLength = strlen(labelName);
        s32 labelIndex;
        u32 entryByteOffset;
        for (entryByteOffset = labelIndex = 0; labelIndex < lbl_8030CEA0.labelCount; entryByteOffset += 0x14, labelIndex++) {
            if (strcmp(labelName, ((scptEventLabelEntry *)((u8 *)lbl_8030CEA0.labelTable + entryByteOffset))->labelName) == 0 &&
                (s32)strlen(((scptEventLabelEntry *)((u8 *)lbl_8030CEA0.labelTable + entryByteOffset))->labelName) == nameLength) {
                eventCode = (u32 *)(lbl_8030CEA0.bytecode +
                    (lbl_8030CEA0.labelTable[labelIndex].codeOffset & ~3));
                goto found;
            }
        }
        eventCode = 0;
    }
found:
    conditionCursor = eventCode;
    if (eventCode == 0) {
        return 0;
    }
    conditionCursor++;
    {
        BOOL conditionTrue = 0;
        if ((f32)scptAnarize(&conditionCursor) != 0.0f) {
            conditionTrue = 1;
        }
        return conditionTrue;
    }
}

