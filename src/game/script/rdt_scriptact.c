#include "game/script/rdt_scriptact.h"
#include "game/memory.h"
#include "game/system/fio.h"
#include "game/system/mem_string.h"

#ifdef PORT_GUEST
#include "port_naval.h"
extern s32 port_language(void);
#endif

/* [V] Private diagnostic pools, including their original null padding.
 * gScpt and the shared allocation multiplier at 8034A034 remain external. */
#pragma readonly_strings on
#pragma pool_data on
const char scptActionDiagnosticPool[0x80] =
    "                rdt_scriptact Ver 1.00 Build:Dec 19 2002 18:20:30\0\0\0"
    "Malloc Failed : %s : %d\0"
    "rdt_scriptact.c\0"
    "Timeout Error : %d\0\0";
const char scptNoFreeDeferredJobMessage[0x1D] = "scptWWW: No Empty LazyBuffer";
const char scptGosubStackOverflowMessage[0x17] = "GOSUB: Stack over flow";
const char scptStubCodeErrorMessage[0x16] = "scptSTUB: code error!";
const char scptExpressionStackOverflowMessage[0x1B] = "scptAnarize: StackOverFlow";
const char scptLoadZeroLengthMessage[0x16] = "scptLoad: Len is zero";
const char scptAllocationDiagnosticPool[0x94] =
    "scptLoad: gScpt.PtrTop == NULL\0\0"
    "scptArrayAlloc: initial two times\0\0\0"
    "scptArrayAlloc: malloc failed\0\0\0"
    "scptArrayAlloc(LazyJobList): malloc failed\0\0\0\0\0";

__declspec(section ".sdata2") const f32 scptDefaultOperandFloatPool[2] = {3.4028234663852886e38f, 0.0f};
__declspec(section ".sdata2") extern const f32 scptDegreesToAnglePool[2];

/* [V] MWCC emits these tentative definitions in reverse declaration order. */
s32 scptWaitElapsedFrames;
s32 scptWaitFrameCount;

/* [V] The sentinel consumes one word and bypasses the float-to-signed cast. */
#define SCPT_INT(value, ptr, limit) \
    if ((limit) == (ptr)->floatValue) { \
        (ptr)++; \
        (value) = 0x7FFFFFFF; \
    } else { \
        (value) = (s32)scptAnarize(&(ptr)); \
    }

#define SCPT_FREE(field) \
    if ((field) != 0) { \
        memFreeField(field); \
        (field) = 0; \
    }

s32 scptCmdActorParticleEffect(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor;
    scptActorParticleRequest *request = record->work;
    scptParticleEffect *effect;
    s32 actorIdOperand;
    u16 actorId;
    const char *diagnostics = scptActionDiagnosticPool;

    if (flags & 1) {
        cursor = record->cursor + 1;
        request = memCallocField(1, 0x44);
        if (request == 0) {
            debugPrintf(diagnostics + 0x44, diagnostics + 0x5C, 0x6D);
        }
        record->work = request;
        SCPT_INT(actorIdOperand, cursor, scptDefaultOperandFloatPool[0]);
        request->actorId = actorIdOperand;
        actorId = request->actorId;
        if (scptDefaultOperandFloatPool[0] == cursor->floatValue) {
            cursor++;
        } else {
            scptAnarize(&cursor);
        }
        record->cursor = cursor;
        effect = memCallocField(1, 0x88);
        if (effect == 0) {
            debugPrintf(diagnostics + 0x44, diagnostics + 0x5C, 0x7C);
        }
        if ((effect->particles = memCallocField(1, effBurstParticleCount * 0x58)) == 0) {
            debugPrintf(diagnostics + 0x44, diagnostics + 0x5C, 0x7F);
        }
        if ((effect->quads = memCallocField(1, effBurstParticleCount * 0x40)) == 0) {
            debugPrintf(diagnostics + 0x44, diagnostics + 0x5C, 0x82);
        }
        request->effect = effect;
        scptRegisterCommandWorkEvent(record, 6, actorId, 0x28, lbl_8030CEA0.requestSerial, request);
    }
    if (flags & 2) {
        if (record->requestAccepted == 0) {
            record->requestAccepted = scptEventTryAddRecord(record->eventType, record->actorId, record->eventOrder, record->eventPayload);
            if (record->retryCount++ >= 5) {
                debugPrintf(diagnostics + 0x6C, diagnostics + 0x5C, 0x98);
            }
        } else if (request->status == 2) {
            effect = request->effect;
            SCPT_FREE(effect->quads);
            SCPT_FREE(effect->particles);
            if (effect != 0) {
                memFreeField(effect);
            }
            return 0;
        }
    }
    if (flags & 8) {
        effect = request->effect;
        SCPT_FREE(effect->quads);
        SCPT_FREE(effect->particles);
        if (effect != 0) {
            memFreeField(effect);
        }
        return 1;
    }
    return 1;
}

s32 scptCmdWaitFrames(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor;
    s32 frameCount;

    if (flags & 1) {
        cursor = record->cursor;
        cursor++;
        SCPT_INT(frameCount, cursor, 3.4028234663852886e38f);
        scptWaitFrameCount = frameCount;
        record->continueScript = 0;
        record->cursor = cursor;
        if (scptWaitFrameCount <= 0) {
            return 0;
        }
        scptWaitElapsedFrames = 0;
    }
    if (flags & 2) {
        if (++scptWaitElapsedFrames >= scptWaitFrameCount) {
            return 0;
        }
    }
    if (flags & 8) {
        return 0;
    }
    return 1;
}

s32 scptCmdDefer(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor;
    scptWord *deferredCode;
    s32 delayFrames;
    u32 blockWords;

    if (flags & 1) {
        cursor = record->cursor + 1;
        SCPT_INT(delayFrames, cursor, 3.4028234663852886e38f);
        blockWords = cursor->word >> 2;
        deferredCode = cursor + 1;
        cursor += blockWords + 1;
        record->cursor = cursor;
        if (scptDeferCommand(delayFrames, deferredCode) == 0) {
            debugPrintf(scptNoFreeDeferredJobMessage);
        }
    }
    return 0;
}

s32 scptCmdHalt(u16 flags, scptCommandRecord *record)
{
    return 1;
}

s32 scptCmdInventoryRemoveItem(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s32 itemId;
    cursor++;
    SCPT_INT(itemId, cursor, 3.4028234663852886e38f);
    record->cursor = cursor;
    inventoryRemoveItem((s16)itemId);
    return 0;
}

s32 scptCmdInventoryAddItem(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s32 itemId;
    cursor++;
    SCPT_INT(itemId, cursor, 3.4028234663852886e38f);
    record->cursor = cursor;
    inventoryAddItem((s16)itemId);
    return 0;
}

s32 scptCmdToggleFlag(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s32 flagIndex;
    u32 mask;
    cursor++;
    SCPT_INT(flagIndex, cursor, 3.4028234663852886e38f);
    record->cursor = cursor;
    mask = 1U << (flagIndex & 31);
    if (lbl_80310B3C[(u32)flagIndex >> 5] & mask) {
        lbl_80310B3C[(u32)flagIndex >> 5] &= ~mask;
    } else {
        lbl_80310B3C[(u32)flagIndex >> 5] |= mask;
    }
    return 0;
}

s32 scptCmdClearFlag(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s32 flagIndex;
    cursor++;
    SCPT_INT(flagIndex, cursor, 3.4028234663852886e38f);
    record->cursor = cursor;
    lbl_80310B3C[(u32)flagIndex >> 5] &= ~(1U << (flagIndex & 31));
    return 0;
}

s32 scptCmdSetFlag(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s32 flagIndex;
    cursor++;
    SCPT_INT(flagIndex, cursor, 3.4028234663852886e38f);
    record->cursor = cursor;
    lbl_80310B3C[(u32)flagIndex >> 5] |= 1U << (flagIndex & 31);
    return 0;
}

s32 scptCmdYield(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    record->continueScript = 0;
    record->cursor = cursor + 1;
    return 0;
}

s32 scptCmdReturnOrEnd(u16 flags, scptCommandRecord *record)
{
    /* [V] The wide mask preserves the signed depth word and matches its register allocation. */
    s32 depth = lbl_8030CEA0.returnStackDepth & 0xFFFFFFFFFFFFFFFFULL;
    scptWord *cursor = record->cursor;

    if (depth <= 0) {
        if (lbl_8030CEA0.activeRecordCount <= 1) {
            lbl_8030CEA0.executionActive = 0;
            record->cursor = cursor;
            return 0;
        }
        return 1;
    }
    lbl_8030CEA0.returnStackDepth = depth - 1;
    /* [V] Indexing is one-based and slot 32 overlaps +18FC. */
    record->cursor = lbl_8030CEA0.returnStackCamera.returnAddresses[depth];
    return 0;
}

s32 scptCmdGosub(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    if (lbl_8030CEA0.returnStackDepth >= 32) {
        debugPrintf(scptGosubStackOverflowMessage);
    }
    lbl_8030CEA0.returnStackCamera.returnAddresses[++lbl_8030CEA0.returnStackDepth] = cursor + 2;
    {
        u32 offset = (++cursor)->word & ~3U;
        cursor += offset >> 2;
    }
#ifdef PORT_GUEST
    if (port_naval_scene()) cursor = navalCall(cursor); /* a match's great cannons have their own scripts */
#endif
    record->cursor = cursor;
    return 0;
}

s32 scptCmdGoto(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    u32 offsetWord = (++cursor)->word;
    if (offsetWord > 0x10000 && offsetWord < 0xFFFF0000) {
        /* [V] stwbrx normalizes this word in place before reading the offset. */
#ifdef __MWERKS__
        __stwbrx(offsetWord, cursor, 0);
#else
        cursor->word = (offsetWord >> 24) | ((offsetWord >> 8) & 0xFF00) |
                    ((offsetWord << 8) & 0xFF0000) | (offsetWord << 24);
#endif
    }
    cursor += cursor->word >> 2;
    record->cursor = cursor;
    return 0;
}

s32 scptCmdSetFloat(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s16 variableIndex;
    cursor++;
    variableIndex = cursor->word - 0x40000000;
    lbl_8030CEA0.floatVariables[variableIndex] = scptAnarize(&cursor);
    record->cursor = cursor;
    return 0;
}

s32 scptCmdSetSystemVar(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s16 variableIndex;
    s32 value;
    cursor++;
    variableIndex = cursor->word - 0x50000000;
    SCPT_INT(value, cursor, 3.4028234663852886e38f);
    lbl_8030CEA0.systemVariables[variableIndex] = value;
    switch (variableIndex) {
    case 1:
        if (lbl_8030CEA0.systemVariables[variableIndex] > 255) {
            lbl_8030CEA0.systemVariables[variableIndex] = 255;
        } else if (lbl_8030CEA0.systemVariables[variableIndex] < 0) {
            lbl_8030CEA0.systemVariables[variableIndex] = 0;
        }
        *(s16 *)(((u8 *)&gameState) + 0x348) = lbl_8030CEA0.systemVariables[variableIndex];
        playerCalcRank();
        break;
    case 0:
        if (lbl_8030CEA0.systemVariables[variableIndex] > (long)99999999) {
            lbl_8030CEA0.systemVariables[variableIndex] = 99999999;
        } else if (lbl_8030CEA0.systemVariables[variableIndex] < 0) {
            lbl_8030CEA0.systemVariables[variableIndex] = 0;
        }
        *(s32 *)(((u8 *)&gameState) + 0x34C) = lbl_8030CEA0.systemVariables[variableIndex];
        break;
    }
    record->cursor = cursor;
    return 0;
}

s32 scptCmdSetByte(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    s16 variableIndex;
    s32 value;
    cursor++;
    variableIndex = cursor->word - 0x10000000;
    SCPT_INT(value, cursor, 3.4028234663852886e38f);
    lbl_80310A1C[variableIndex] = value;
    record->cursor = cursor;
    return 0;
}

s32 scptCmdSwitch(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    scptWord *defaultTarget = 0;
    u32 switchValue;
    u32 caseCount;
    u32 caseIndex;
    cursor++;
    switchValue = (u32)scptAnarize(&cursor);
    caseCount = (cursor++)->word;
    for (caseIndex = 0; caseIndex < caseCount; caseIndex++) {
        if (cursor->word == 0xFFFFFFFF) {
            cursor++;
            cursor = (scptWord *)((u8 *)cursor + (cursor->word & ~3U));
            defaultTarget = cursor;
        } else if (switchValue == cursor->word) {
            cursor++;
            cursor = (scptWord *)((u8 *)cursor + (cursor->word & ~3U));
            record->cursor = cursor;
            return 0;
        } else {
            cursor += 2;
        }
    }
    record->cursor = defaultTarget != 0 ? defaultTarget : cursor;
    return 0;
}

s32 scptCmdIf(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor;
    cursor++;
    if (scptAnarize(&cursor) == 0.0f) {
        cursor = (scptWord *)((u8 *)cursor + (cursor->word & ~3U));
        record->cursor = cursor;
        return 0;
    }
    cursor++;
    record->cursor = cursor;
    return 0;
}

s32 scptCmdSkipExpression(u16 flags, scptCommandRecord *record)
{
    scptWord *cursor = record->cursor + 1;
    while (cursor->word != 0x1D) {
        cursor++;
    }
    record->cursor = cursor + 1;
    return 0;
}

s32 scptSTUB(u16 flags, scptCommandRecord *record)
{
    debugPrintf(scptStubCodeErrorMessage);
    return 0;
}

#define SCPT_COMPARE(op) \
    { \
        f32 result; \
        if (tags[current - 2] == 1 || tags[current - 1] == 1) { \
            u32 left = (u16)(u32)values[current - 2]; \
            u32 right = (u16)(u32)values[current - 1]; \
            result = left op right; \
        } else { \
            result = values[current - 2] op values[current - 1]; \
        } \
        tags[current - 2] = 0; \
        values[current - 2] = result; \
        depth--; \
    }

/* NON_MATCHING: scptAnarize - Common comparison results, unsigned temporaries and explicit switch ranges reproduce the dispatch table; conversion order, stack registers and scheduling still differ after compiler/inline probes. All opcodes, operand classes, sentinels and unchecked stack paths were reviewed. */
f32 scptAnarize(scptWord **cursorRef)
{
    u8 tags[32];
    f32 values[32];
    s16 depth = 0;
    u32 word;
    s32 index;
    s32 current;

    if ((*cursorRef)->floatValue == 3.4028234663852886e38f || (*cursorRef)->floatValue == 1.1754943508222875e-38f) {
        f32 result = (*cursorRef)->floatValue;
        (*cursorRef)++;
        return result;
    }
    word = (*cursorRef)->word;
    if (word == 0x7FFFFFFF || word == 0x7FFFFFFE) {
        (*cursorRef)++;
        return 3.4028234663852886e38f;
    }
    memZeroFill(tags, 32);
    /* [V] Neither overflow nor underflow is repaired by the original.
     * Malformed expressions can access uninitialized/out-of-range stack slots. */
    while ((*cursorRef)->word != 0x1D) {
        current = depth;
        if ((u32)current >= 31) {
            debugPrintf(scptExpressionStackOverflowMessage);
        }
        word = (*cursorRef)->word;
        switch (word) {
        case 0: SCPT_COMPARE(<); break;
        case 1: SCPT_COMPARE(<=); break;
        case 2: SCPT_COMPARE(>); break;
        case 3: SCPT_COMPARE(>=); break;
        case 4: SCPT_COMPARE(==); break;
        case 5: SCPT_COMPARE(!=); break;
        case 6:
        case 16:
            values[depth - 2] = (u32)values[depth - 1] & (u32)values[depth - 2];
            tags[depth - 2] = 0;
            depth--;
            break;
        case 7:
        case 17:
            values[depth - 2] = (u32)values[depth - 1] | (u32)values[depth - 2];
            tags[depth - 2] = 0;
            depth--;
            break;
        case 8:
            values[depth - 2] = values[depth - 2] != 0.0f && values[depth - 1] != 0.0f;
            tags[depth - 2] = 0;
            depth--;
            break;
        case 9:
            values[depth - 2] = values[depth - 2] != 0.0f || values[depth - 1] != 0.0f;
            tags[depth - 2] = 0;
            depth--;
            break;
        case 10:
            values[depth - 2] = values[depth - 1];
            tags[depth - 2] = 0;
            break;
        case 11:
        case 18:
            values[depth - 2] *= values[depth - 1];
            tags[depth - 2] = 0;
            depth--;
            break;
        case 12:
        case 19:
            values[depth - 2] /= values[depth - 1];
            tags[depth - 2] = 0;
            depth--;
            break;
        case 13:
        case 20:
            values[depth - 2] = (u32)values[depth - 2] % (u32)values[depth - 1];
            tags[depth - 2] = 0;
            depth--;
            break;
        case 14:
        case 21:
            values[depth - 2] += values[depth - 1];
            tags[depth - 2] = 0;
            depth--;
            break;
        case 15:
        case 22:
            values[depth - 2] -= values[depth - 1];
            tags[depth - 2] = 0;
            depth--;
            break;
        default:
            if (word >= 0x50000000) {
                tags[depth] = 0;
                index = (*cursorRef)->word & 0xFFFFFF;
                switch (index) {
                case 0: values[depth++] = *(s32 *)(((u8 *)&gameState) + 0x34C); break;
                case 1: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0x348); break;
                case 2: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0x18); break;
                case 3: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0x74); break;
                case 4: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0xD0); break;
                case 5: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0x12C); break;
                case 6: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0x188); break;
                case 7: values[depth++] = *(s16 *)(((u8 *)&gameState) + 0x1E4); break;
                case 74: values[depth++] = *(s8 *)(((u8 *)&gameState) + 0xB); break;
                case 24: case 25: case 26: case 27: case 28:
                case 29: case 30: case 31: case 32:
                    values[depth++] = *(f32 *)((u8 *)&lbl_8030CEA0 + 0x1544 + index * 4);
                    break;
                case 15:
                    tags[depth] = 1;
                default:
                    values[depth++] = *(s32 *)((u8 *)&lbl_8030CEA0 + 0x1544 + index * 4);
                    break;
                }
            } else if (word >= 0x40000000) {
                tags[depth] = 0;
                values[depth++] = lbl_8030CEA0.floatVariables[(*cursorRef)->word & 0xFFFFFF];
            } else if (word >= 0x20000000) {
                tags[depth] = 0;
                word = (*cursorRef)->word;
                values[depth++] = (lbl_80310B3C[(word & 0xFFFFFF) >> 5] & (1U << (word & 31))) != 0;
            } else if (word >= 0x10000000) {
                tags[depth] = 0;
#ifdef PORT_GUEST
                /* The port: the European disc's scripts choose the language by byte variable 0x57, which the
                 * American scripts and the game's code never use (SOAL_LANG, port/host/lang.c). */
                if (((*cursorRef)->word & 0xFFFFFF) == 0x57 && port_language() >= 0) values[depth++] = port_language();
                else
#endif
                values[depth++] = lbl_80310A1C[(*cursorRef)->word & 0xFFFFFF];
            } else if (word >= 0x08000000) {
                tags[depth] = 0;
                values[depth++] = (s16)(word >> 8) + (f32)(word & 0xFF) / 255.0f;
            } else if (word >= 0x04000000) {
                (*cursorRef)++;
                tags[depth] = 0;
                values[depth++] = (*cursorRef)->floatValue;
            }
            break;
        }
        (*cursorRef)++;
    }
    if ((*cursorRef)->word == 0x1D) {
        (*cursorRef)++;
    }
    return values[0];
}

s16 scptFindEnteredActorSlot(s32 actorId)
{
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < 256; slotIndex++) {
        if (lbl_8030CEA0.enteredActors[slotIndex].actorId == actorId) {
            return slotIndex;
        }
    }
    return -1;
}

s16 scptReserveEnteredActorSlot(s32 actorId)
{
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < 256; slotIndex++) {
        if (lbl_8030CEA0.enteredActors[slotIndex].occupied != 0 && lbl_8030CEA0.enteredActors[slotIndex].actorId == actorId) {
            return -1;
        }
    }
    for (slotIndex = 0; slotIndex < 256; slotIndex++) {
        if (lbl_8030CEA0.enteredActors[slotIndex].occupied == 0) {
            lbl_8030CEA0.enteredActors[slotIndex].occupied = 1;
            lbl_8030CEA0.enteredActors[slotIndex].actorId = actorId;
            return slotIndex;
        }
    }
    return -1;
}

s32 scptLoad(const char *fileName)
{
    akFioFile *file;
    u8 *source;
    u8 *fileBuffer;
    u32 alignedLength;
    u32 directorySize;
    /* [V] The reference passes the unused padded length in r5. This local
     * declaration permits that ABI argument omitted by the shared prototype. */
    s32 akFioReadToBuffer();

    sndTrimSceneAudio();
    SCPT_FREE(lbl_8030CEA0.bytecode);
    file = fioOpen(fileName);
    if (file != 0) {
        alignedLength = file->alignedOutputSize;
        if (alignedLength == 0) {
            debugPrintf(scptLoadZeroLengthMessage);
        }
        alignedLength = (alignedLength + 31) & ~31U;
        source = memCallocField(1, alignedLength);
        fileBuffer = source;
#ifdef __MWERKS__
        akFioReadToBuffer(file, fileBuffer, alignedLength);
#else
        /* Other compilers keep the two-parameter prototype; the third argument is unused. */
        ((s32 (*)())akFioReadToBuffer)(file, fileBuffer, alignedLength);
#endif
        fioClose(file);
        lbl_8030CEA0.labelCount = *(u32 *)(source + 8);
        source += 12;
        if (lbl_8030CEA0.labelCount != 0) {
            lbl_8030CEA0.labelTable = memCallocField(1, lbl_8030CEA0.labelCount * 20);
            directorySize = lbl_8030CEA0.labelCount * 20;
            memcpy(lbl_8030CEA0.labelTable, source, directorySize);
            source += directorySize;
        } else {
            lbl_8030CEA0.labelTable = 0;
        }
        /* [V] Subtracts 8, although source advanced by 12; preserves the padded read. */
        alignedLength -= lbl_8030CEA0.labelCount * 20 + 8;
        lbl_8030CEA0.bytecode = memCallocField(1, ((alignedLength >> 2) + 1) * 4);
        if (lbl_8030CEA0.bytecode == 0) {
            debugPrintf(scptAllocationDiagnosticPool);
        }
        memcpy(lbl_8030CEA0.bytecode, source, alignedLength);
        lbl_8030CEA0.cursor = lbl_8030CEA0.bytecode;
        *(u32 *)((u8 *)lbl_8030CEA0.bytecode + (alignedLength & ~3U)) = 12;
        if (fileBuffer != 0) {
            memFreeField(fileBuffer);
        }
        return 1;
    }
    return 0;
}

/* NON_MATCHING: scptUnload - Individual flag clears preserve all six intermediate stores; byte-loop, pointer and ordering probes still change registers and scheduling. Both reset modes and conditional frees were reviewed. */
s32 scptUnload(void)
{
    s32 byteIndex;
    effScreenReleaseAndReset();
    scptResetRumble();
    scptFreeCameraPath();
    lbl_8030CEA0.unk191C = 0;
    SCPT_FREE(lbl_8030CEA0.bytecode);
    SCPT_FREE(lbl_8030CEA0.labelTable);
    lbl_8030CEA0.labelCount = 0;
    lbl_8030CEA0.requestSerial = 0;
    lbl_8030CEA0.activeRecordCount = 0;
    SCPT_FREE(lbl_8030CEA0.records);
    lbl_8030CEA0.systemVariables[1] = *(s16 *)(((u8 *)&gameState) + 0x348);
    if (lbl_80347474 != 0) {
        lbl_8030CEA0.systemVariables[10] = 0xFFFF;
        lbl_8030CEA0.systemVariables[35] = 0xFFFE;
        lbl_8030CEA0.systemVariables[13] = 0;
        lbl_8030CEA0.systemVariables[12] = 0;
        lbl_8030CEA0.systemVariables[11] = 0;
        lbl_8030CEA0.systemVariables[9] = 0;
        lbl_8030CEA0.systemVariables[8] = 0;
        lbl_80310B3C[0xE8 / 4] = 0;
        lbl_80310B3C[0xEC / 4] = 0;
        lbl_80310B3C[0xF0 / 4] = 0;
        lbl_80310B3C[0xF4 / 4] = 0;
        lbl_80310B3C[0xF8 / 4] = 0;
        lbl_80310B3C[0xFC / 4] = 0;
        lbl_80310B3C[0x80 / 4] &= ~2U;
        lbl_80310B3C[0x84 / 4] &= ~0x80000000U;
        lbl_80310B3C[0x88 / 4] &= ~1U;
        lbl_80310B3C[0x88 / 4] &= ~2U;
        lbl_80310B3C[0x88 / 4] &= ~0x80000000U;
        lbl_80310B3C[0x88 / 4] &= ~4U;
        lbl_80310B3C[0x88 / 4] &= ~0x2000U;
        lbl_80310B3C[0x88 / 4] &= ~0x20000U;
        for (byteIndex = 0; byteIndex < 128; byteIndex++) {
            lbl_80310A1C[0x80 + byteIndex] = 0;
        }
    }
    return 1;
}

void scptFreeCameraPath(void)
{
    scptCameraPath *path = lbl_8030CEA0.cameraPath;
    u32 pointIndex;
    if (path != 0) {
        SCPT_FREE(path->positions[0]);
        SCPT_FREE(path->targets[0]);
        for (pointIndex = 0; pointIndex < path->pointCount - 1; pointIndex++) {
            SCPT_FREE(path->positions[pointIndex + 1]);
            SCPT_FREE(path->targets[pointIndex + 1]);
            SCPT_FREE(path->positionControls[pointIndex * 2]);
            SCPT_FREE(path->positionControls[pointIndex * 2 + 1]);
            SCPT_FREE(path->targetControls[pointIndex * 2]);
            SCPT_FREE(path->targetControls[pointIndex * 2 + 1]);
        }
        SCPT_FREE(path->rollDegrees);
        SCPT_FREE(path->positions);
        SCPT_FREE(path->targets);
        SCPT_FREE(path->positionControls);
        SCPT_FREE(path->targetControls);
        SCPT_FREE(path->segmentFrames);
        SCPT_FREE(lbl_8030CEA0.cameraPath);
        lbl_8030CEA0.systemVariables[34] = 0;
    }
}

/* NON_MATCHING: scptUpdateLoopingCameraPath - A three-minute permuter run and three compiled refinements matched the float schedule; 20 call-setup register rows still differ. Null work, rollover, interpolation order and the unguarded duration divisor were reviewed. */
void scptUpdateLoopingCameraPath(void)
{
    scptCameraPath *path = lbl_8030CEA0.cameraPath;
    u32 segmentIndex;
    f32 fraction;
    f32 lookTarget[3];
    if (path != 0) {
        if (lbl_8030CEA0.cameraFrame == path->segmentFrames[path->segmentIndex]) {
            lbl_8030CEA0.cameraFrame = 0;
            path->segmentIndex++;
            if (path->segmentIndex >= path->pointCount - 2) {
                path->segmentIndex = 1;
            }
        }
        segmentIndex = path->segmentIndex;
        bezierEvalCubicVec3(path->positions[segmentIndex], path->positionControls[segmentIndex * 2], path->positionControls[segmentIndex * 2 + 1],
                     path->positions[segmentIndex + 1], lbl_8030CEA0.returnStackCamera.cameraOverlay.position,
                     (f32)lbl_8030CEA0.cameraFrame, (f32)path->segmentFrames[path->segmentIndex]);
        segmentIndex = path->segmentIndex;
        bezierEvalCubicVec3(path->targets[segmentIndex], path->targetControls[segmentIndex * 2], path->targetControls[segmentIndex * 2 + 1],
                     path->targets[segmentIndex + 1], lookTarget,
                     (f32)lbl_8030CEA0.cameraFrame, (f32)path->segmentFrames[path->segmentIndex]);
        vecCalcPitchYawBetweenPoints(lookTarget, lbl_8030CEA0.returnStackCamera.cameraOverlay.position, lbl_8030CEA0.cameraAngles);
        segmentIndex = path->segmentIndex;
        fraction = (f32)lbl_8030CEA0.cameraFrame / (f32)path->segmentFrames[segmentIndex];
        lbl_8030CEA0.cameraRoll = (s32)(scptDegreesToAnglePool[0] *
            (fraction * (path->rollDegrees[segmentIndex + 1] - path->rollDegrees[segmentIndex]) + path->rollDegrees[segmentIndex]));
        lbl_8030CEA0.cameraFrame++;
    }
}

s32 scptArrayAlloc(void)
{
    s32 actorSlotIndex;
    const char *diagnostics = scptNoFreeDeferredJobMessage;
    lbl_8030CEA0.endInstruction.word = 12;
    lbl_8030CEA0.bytecode = 0;
    lbl_8030CEA0.cursor = &lbl_8030CEA0.endInstruction;
    lbl_8030CEA0.executionActive = 0;
    lbl_8030CEA0.returnStackDepth = 0;
    lbl_8030CEA0.returnStackCapacity = 32;
    lbl_8030CEA0.cameraPath = 0;
    lbl_8030CEA0.activeRecordCount = 0;
    if (lbl_8030CEA0.records != 0) {
        debugPrintf(diagnostics + 0xA4);
    }
    lbl_8030CEA0.recordCapacity = 0x180;
    lbl_8030CEA0.records = memCallocField(1, 0x4E00);
    if (lbl_8030CEA0.records == 0) {
        debugPrintf(diagnostics + 0xC8);
    }
    lbl_8030CEA0.deferredJobs = memCallocField(1, 0xC00);
    if (lbl_8030CEA0.deferredJobs == 0) {
        debugPrintf(diagnostics + 0xE8);
    }
    memset(lbl_8030CEA0.records, 0, 0x4E00);
    memset(lbl_8030CEA0.deferredJobs, 0, 0xC00);
    for (actorSlotIndex = 0; actorSlotIndex < 256; actorSlotIndex++) {
        lbl_8030CEA0.enteredActors[actorSlotIndex].occupied = lbl_8030CEA0.enteredActors[actorSlotIndex].actorId = 0;
    }
    return 1;
}

void scptSetSystemVar15(s32 value)
{
    lbl_8030CEA0.systemVariables[15] = value;
}

__declspec(section ".sdata2") const f32 scptDegreesToAnglePool[2] = {182.04444885253906f, 0.0f};
