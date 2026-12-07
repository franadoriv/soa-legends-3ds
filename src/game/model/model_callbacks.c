#include "game/model/model_callbacks.h"

extern void debugPrintf(const char *, ...);
extern void fn_802938C0(modelObjectCallback);

/* How many entries hold a callback. Only modelRegisterNodeCallback sets one (a visitNode), so while it is 0 every
 * field is 0 and the runners have nothing to call: the motion walkers call modelRunNodeCallbacks for every node they
 * visit, and scanning the 16 empty fields cost about 100 instructions a node. */
static s32 modelCallbackCount;

/* [V] These are the two existing diagnostics, including the assigned leading
 * and trailing pool padding. No game text or additional strings are present. */
__declspec(section ".rodata") const u32 pad_04_802C3BE4_rodata[1] = {0};
const char modelCallbackDeleteFailedMessage[24] = "Call Back Delete Failed";
const char modelCallbackRegisterFailedMessage[28] = "Call Back Hooking Failed";

void modelRemoveNodeCallback(modelObjectCallback nodeCallback)
{
    /* Group the scan and clear indices to preserve register allocation. */
    struct {
        s32 scan;
        s32 clear;
    } index;
    modelObjectCallback callback;
    if (nodeCallback == 0) {
        debugPrintf(modelCallbackDeleteFailedMessage);
    }
    for (index.scan = 0; index.scan < 8; index.scan++) {
        callback = lbl_80308428[index.scan].visitNode;
        index.clear = index.scan;
        if (callback == nodeCallback) {
            if (nodeCallback != 0) modelCallbackCount--;
            lbl_80308428[index.clear].beforeDraw = 0;
            lbl_80308428[index.scan].visitNode = 0;
            lbl_80308428[index.scan].afterDraw = 0;
            return;
        }
    }
    debugPrintf(modelCallbackDeleteFailedMessage);
}

/* NON_MATCHING: modelRegisterNodeCallback - Grouped condition/index storage matches the instructions; strict diagnostic relocations differ because modelCallbackRegisterFailedMessage is declared as 28 bytes instead of the original 25. */
void modelRegisterNodeCallback(modelObjectCallback nodeCallback)
{
    /* Group the condition and scan index to preserve register allocation. */
    struct {
        s32 empty;
        s32 scan;
    } index;
    if (nodeCallback == 0) {
        debugPrintf(modelCallbackRegisterFailedMessage);
    }
    for (index.scan = 0; index.scan < 8; index.scan++) {
        index.empty = lbl_80308428[index.scan].visitNode == 0;
        if (index.empty != 0) {
            if (nodeCallback != 0) modelCallbackCount++;
            lbl_80308428[index.scan].beforeDraw = 0;
            lbl_80308428[index.scan].visitNode = nodeCallback;
            lbl_80308428[index.scan].afterDraw = 0;
            return;
        }
    }
    debugPrintf(modelCallbackRegisterFailedMessage);
}

/* NON_MATCHING: modelRunAfterDrawCallbacks - Indexed, shared-base and two-pointer traversals plus declaration/inline/scheduling probes retain different loop registers; both callback passes preserve their order. */
void modelRunAfterDrawCallbacks(void *rootObject)
{
    s32 callbackIndex;
    if (modelCallbackCount == 0) return;
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        if (lbl_80308428[callbackIndex].afterDraw != 0) {
            lbl_80308428[callbackIndex].afterDraw(rootObject);
        }
    }
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        if (lbl_80308428[callbackIndex].afterDrawSecondPass != 0) {
            lbl_80308428[callbackIndex].afterDrawSecondPass(rootObject);
        }
    }
}

/* NON_MATCHING: modelRunNodeCallbacks - Indexed, shared-base and two-pointer traversals plus declaration/inline/scheduling probes retain different loop registers; callbacks are reloaded at each visit. */
void modelRunNodeCallbacks(void *objectNode)
{
    s32 callbackIndex;
    if (modelCallbackCount == 0) return;
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        if (lbl_80308428[callbackIndex].visitNode != 0) {
            lbl_80308428[callbackIndex].visitNode(objectNode);
        }
    }
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        if (lbl_80308428[callbackIndex].visitNodeSecondPass != 0) {
            lbl_80308428[callbackIndex].visitNodeSecondPass(objectNode);
        }
    }
}

/* NON_MATCHING: modelRunBeforeDrawCallbacks - Indexed, shared-base and two-pointer traversals plus declaration/inline/scheduling probes retain different loop registers; null callbacks and both passes agree. */
void modelRunBeforeDrawCallbacks(void *rootObject)
{
    s32 callbackIndex;
    if (modelCallbackCount == 0) return;
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        if (lbl_80308428[callbackIndex].beforeDraw != 0) {
            lbl_80308428[callbackIndex].beforeDraw(rootObject);
        }
    }
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        if (lbl_80308428[callbackIndex].beforeDrawSecondPass != 0) {
            lbl_80308428[callbackIndex].beforeDrawSecondPass(rootObject);
        }
    }
}

void modelInitDrawCallbacks(void)
{
    s32 callbackIndex;
    for (callbackIndex = 0; callbackIndex < 8; callbackIndex++) {
        lbl_80308428[callbackIndex].beforeDrawSecondPass = lbl_80308428[callbackIndex].beforeDraw = 0;
        lbl_80308428[callbackIndex].visitNodeSecondPass = lbl_80308428[callbackIndex].visitNode = 0;
        lbl_80308428[callbackIndex].afterDrawSecondPass = lbl_80308428[callbackIndex].afterDraw = 0;
    }
    modelCallbackCount = 0;
    fn_802938C0(modelRunNodeCallbacks);
}

void *vertexAdvanceByFormat(u32 chunkType, void *vertex)
{
    switch ((u8)chunkType) {
    case 0x29:
        return (u8 *)vertex + 0x18;
    case 0x22:
        return (u8 *)vertex + 0xC;
    case 0x23: case 0x24: case 0x25: case 0x26: case 0x27: case 0x28:
    case 0x30:
        return (u8 *)vertex + 0x10;
    case 0x2A: case 0x2B: case 0x2C: case 0x2D: case 0x2E: case 0x2F:
        return (u8 *)vertex + 0x1C;
    case 0x31: case 0x32:
        return (u8 *)vertex + 0x14;
    }
    /* [V] Unrecognized tags leave the complete incoming r3 unchanged. */
    return (void *)chunkType;
}

/* NON_MATCHING: mldRelocateChunkPointers - Base/previous-pointer and addition-order probes leave different registers after inline/scheduling probes; all four encoding classes, zero targets and cumulative deltas were reviewed. */
void mldRelocateChunkPointers(void *resourceChunk)
{
    u8 *previous = (u8 *)resourceChunk + 8;
    u8 *base = previous;
    u8 *header = previous + *(u32 *)((u8 *)resourceChunk + 4);
    u8 *cursor = header + 8;
    u8 *end = cursor + *(u32 *)(header + 4);
    while (end > cursor) {
        u32 code = *cursor;
        u32 delta;
        u32 *target;
        switch (code & 0xC0) {
        case 0:
            cursor++;
            continue;
        case 0x40:
            *cursor = 0;
            delta = (code & ~0xC0) << 2;
            cursor++;
            break;
        case 0x80:
            *cursor = 0;
            delta = (code & ~0xC0) << 8;
            delta += cursor[1];
            cursor[1] = 0;
            delta <<= 2;
            cursor += 2;
            break;
        case 0xC0:
            *cursor = 0;
            delta = (code & 0x3F) << 24;
            delta += (u32)cursor[1] << 16;
            cursor[1] = 0;
            delta += (u32)cursor[2] << 8;
            cursor[2] = 0;
            delta += cursor[3];
            cursor[3] = 0;
            delta <<= 2;
            cursor += 4;
            break;
        }
        target = (u32 *)(previous + delta);
        if (*target != 0) {
            *target = (u32)base + *target;
        }
        previous = (u8 *)target;
    }
}
