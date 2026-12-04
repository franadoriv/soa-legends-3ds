#include "game/battle/b_std_entry_loader.h"
#include "game/system/akFIO.h"
#include "game/memory.h"

extern bStdPreloadContextView lbl_8030A10C;
extern s32 bStdAllocCategory5CommandPayload(bStdEntry *);
extern s32 memAllocFilled(void **, u32, u8);
extern s32 bParseResourceFileName(char *, s32 *);
extern bStdEntry *bFindPreloadedFileByName(char *);
extern akFioFile *fioOpen(const char *);
/* [V] Call sites supply r5; the full service does not consume that register. */
extern s32 akFioReadToBuffer(akFioFile *, void *, u32);
extern void fioClose(akFioFile *);
extern void *memcpy(void *, const void *, u32);

static inline s16 count_records(bStdEntry *entry)
{
    s32 entryCount = 0;
    for (;;) {
        if (entry->commandId < 0) return entryCount + 1;
        entry++;
        entryCount++;
    }
}

static inline void release_records(bStdEntry *entry)
{
    if (entry == 0) return;
    for (;;) {
        s16 commandId = entry->commandId;
        s16 category = entry->category;
        if (commandId < 0) break;
        if (category != 1) {
            memFree(entry->payload.pointer);
            entry->payload.pointer = 0;
        }
        entry++;
    }
}

/* NON_MATCHING: bStdReleaseEntryPayloads - Four new cursor, guard, return and loop forms retain rotated setup and unreachable-branch differences; the complete loop, free/clear order and call context agree. */
void bStdReleaseEntryPayloads(bStdEntry *entry)
{
    bStdEntry *cursor;
    if (entry != 0) {
        cursor = entry;
        for (;;) {
            s16 commandId = cursor->commandId;
            s16 category = cursor->category;
            if (commandId < 0) break;
            if (category != 1) {
                memFree(cursor->payload.pointer);
                cursor->payload.pointer = 0;
            }
            cursor++;
        }
    }
}

#pragma dont_inline on
/* NON_MATCHING: bStdAppendSerializedEntries - Indexed/cursor, explicit-scan and joined-result forms retain preserved-register allocation and copy-loop shape; complete count, retained payload ownership, append, fallback and fresh offset behavior agree. */
bStdEntry *bStdAppendSerializedEntries(bStdEntry *oldEntries, bStdEntry *serializedEntries)
{
    s16 serializedCount, oldCount;
    s32 entryCount = 0;
    bStdEntry *scanEntry = serializedEntries;
    bStdEntry *mergedEntries;
    s16 writeIndex, appendIndex;
    for (;;) {
        if (scanEntry->commandId < 0) { serializedCount = entryCount + 1; break; }
        scanEntry++;
        entryCount++;
    }
    entryCount = 0;
    scanEntry = oldEntries;
    for (;;) {
        if (scanEntry->commandId < 0) { oldCount = entryCount + 1; break; }
        scanEntry++;
        entryCount++;
    }
    mergedEntries = fn_801E1C7C((oldCount - 1 + serializedCount) * sizeof(*mergedEntries));
    for (writeIndex = 0; writeIndex < oldCount - 1; writeIndex++) mergedEntries[writeIndex] = oldEntries[writeIndex];
    memFree(oldEntries);
    {
        bStdEntry *entry = &mergedEntries[writeIndex];
        bStdEntry *serializedEntry = serializedEntries;
        for (appendIndex = 0; appendIndex < serializedCount; appendIndex++) {
            s32 payloadAllocated;
            *entry = *serializedEntry;
            payloadAllocated = bStdAllocEffectCommandPayload(entry);
            if (payloadAllocated == 0) payloadAllocated = bStdAllocCategory5CommandPayload(entry);
            if (payloadAllocated != 0)
                memcpy(entry->payload.pointer, (u8 *)serializedEntries + serializedEntry->payload.offset, entry->payloadSize);
            serializedEntry++;
            entry++;
        }
    }
    return mergedEntries;
}

#pragma dont_inline reset

/* NON_MATCHING: bStdUnpackFileEntries - Indexed, cursor, explicit-entry and count forms retain loop/register layout; unused header copy, untouched destination header, sentinel copy, allocation and source-offset reloads agree. */
bStdEntry *bStdUnpackFileEntries(bStdEntry *fileEntries)
{
    bStdFileHeader header;
    bStdEntry *fileAllocation = fileEntries;
    bStdEntry *serializedEntries;
    bStdEntry *runtimeEntries;
    s16 entryCount, entryIndex;
    memcpy(&header, fileEntries, sizeof(header));
    fileEntries++;
    serializedEntries = fileEntries;
    entryCount = count_records(serializedEntries);
    runtimeEntries = fn_801E1C7C((entryCount + 1) * sizeof(*runtimeEntries));
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        s32 payloadAllocated;
        runtimeEntries[entryIndex + 1] = serializedEntries[entryIndex];
        payloadAllocated = bStdAllocEffectCommandPayload(&runtimeEntries[entryIndex + 1]);
        if (payloadAllocated == 0) payloadAllocated = bStdAllocCategory5CommandPayload(&runtimeEntries[entryIndex + 1]);
        if (payloadAllocated != 0)
            memcpy(runtimeEntries[entryIndex + 1].payload.pointer, (u8 *)fileEntries + serializedEntries[entryIndex].payload.offset, runtimeEntries[entryIndex + 1].payloadSize);
    }
    memFree(fileAllocation);
    return runtimeEntries;
}

/* NON_MATCHING: bStdLoadPreloadedEntries - Six guard/copy/count forms retain register and loop layout; complete cache/file routes and callees reviewed, with original 0x50 frame and unwritten classifier output at SP+8 preserved. */
void bStdLoadPreloadedEntries(char *path, bStdEntry **outEntries)
{
    bStdFileHeader header;
    /* [V] The classifier has a return path that leaves resourceId unwritten. */
    s32 resourceId;
    s16 cacheIndex;
    bStdEntry *oldEntries, *loadedFile, *fileAllocation, *serializedEntries, *runtimeEntries;
    s16 entryCount, entryIndex;
    bParseResourceFileName(path, &resourceId);
    for (cacheIndex = 0; cacheIndex < 12; cacheIndex++) {
        if (lbl_8030A10C.cachedResourceIds[cacheIndex] == resourceId) {
            oldEntries = *outEntries;
            runtimeEntries = lbl_8030A10C.cachedEntries[cacheIndex];
            *runtimeEntries = *oldEntries;
            release_records(oldEntries);
            memFree(oldEntries);
            *outEntries = runtimeEntries;
            return;
        }
    }
    oldEntries = *outEntries;
    if (lbl_8030A10C.pendingStdFile != 0) {
        loadedFile = lbl_8030A10C.pendingStdFile;
        lbl_8030A10C.pendingStdFile = 0;
    } else loadedFile = bFindPreloadedFileByName(path);
    fileAllocation = loadedFile;
    memcpy(&header, loadedFile, sizeof(header));
    serializedEntries = loadedFile + 1;
    entryCount = count_records(serializedEntries);
    runtimeEntries = fn_801E1C7C((entryCount + 1) * sizeof(*runtimeEntries));
    *runtimeEntries = *oldEntries;
    release_records(oldEntries);
    memFree(oldEntries);
    for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
        s32 payloadAllocated;
        runtimeEntries[entryIndex + 1] = serializedEntries[entryIndex];
        payloadAllocated = bStdAllocEffectCommandPayload(&runtimeEntries[entryIndex + 1]);
        if (payloadAllocated == 0) payloadAllocated = bStdAllocCategory5CommandPayload(&runtimeEntries[entryIndex + 1]);
        if (payloadAllocated != 0)
            memcpy(runtimeEntries[entryIndex + 1].payload.pointer, (u8 *)serializedEntries + serializedEntries[entryIndex].payload.offset, runtimeEntries[entryIndex + 1].payloadSize);
    }
    *outEntries = runtimeEntries;
    memFree(fileAllocation);
}

/* NON_MATCHING: bStdLoadFileEntries - Six copy/count/inline forms retain register and loop layout; full file calls, replacement/append, frees and original 0x40 frame/header at SP+8 preserved. */
void bStdLoadFileEntries(char *path, bStdEntry **outEntries, u32 loadFlags)
{
    bStdFileHeader header;
    bStdEntry *oldEntries = *outEntries;
    akFioFile *file = fioOpen(path);
    bStdEntry *serializedEntries;
    akFioReadToBuffer(file, &header, sizeof(header));
    serializedEntries = fn_801E1C7C(header.bodyReadSize);
    akFioReadToBuffer(file, serializedEntries, header.bodyReadSize);
    fioClose(file);
    if (loadFlags & 1) {
        s16 entryCount = count_records(serializedEntries);
        bStdEntry *runtimeEntries = fn_801E1C7C((entryCount + 1) * sizeof(*runtimeEntries));
        s16 entryIndex;
        *runtimeEntries = *oldEntries;
        release_records(oldEntries);
        memFree(oldEntries);
        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            s32 payloadAllocated;
            runtimeEntries[entryIndex + 1] = serializedEntries[entryIndex];
            payloadAllocated = bStdAllocEffectCommandPayload(&runtimeEntries[entryIndex + 1]);
            if (payloadAllocated == 0) payloadAllocated = bStdAllocCategory5CommandPayload(&runtimeEntries[entryIndex + 1]);
            if (payloadAllocated != 0)
                memcpy(runtimeEntries[entryIndex + 1].payload.pointer, (u8 *)serializedEntries + serializedEntries[entryIndex].payload.offset, runtimeEntries[entryIndex + 1].payloadSize);
        }
        *outEntries = runtimeEntries;
    } else *outEntries = bStdAppendSerializedEntries(oldEntries, serializedEntries);
    memFree(serializedEntries);
}

s32 bStdAllocEffectCommandPayload(bStdEntry *entry)
{
    u32 size;
    switch (((u32)entry->category << 16) | entry->commandId) {
    case 0x30000:
        size = 0x4C;
        break;
    case 0x30001:
        size = 0x44;
        break;
    case 0x30011:
        size = 0x58;
        break;
    case 0x30002:
    case 0x30046:
        size = 0x164;
        break;
    case 0x30003:
    case 0x30048:
        size = 0x194;
        break;
    case 0x30004:
        size = 0x1C;
        break;
    case 0x30005:
        size = 0x1A8;
        break;
    case 0x30006:
        size = 0x30;
        break;
    case 0x30007:
        size = 0x14;
        break;
    case 0x30008:
        size = 0x16C;
        break;
    case 0x30009:
        size = 0x50;
        break;
    case 0x3000A:
        size = 0x18;
        break;
    case 0x3000B:
        size = 0x38;
        break;
    case 0x3000C:
        size = 0x1A0;
        break;
    case 0x3000D:
        size = 0x174;
        break;
    case 0x3000E:
        size = 0x11C;
        break;
    case 0x3000F:
        size = 0x28;
        break;
    case 0x30010:
        size = 0x28;
        break;
    case 0x30012:
        size = 0x90;
        break;
    case 0x30013:
        size = 0x7C;
        break;
    case 0x30014:
        size = 0x14C;
        break;
    case 0x30015:
        size = 0x174;
        break;
    case 0x30016:
        size = 0x2C;
        break;
    case 0x30017:
        size = 0x84;
        break;
    case 0x30018:
        size = 0x2C;
        break;
    case 0x30019:
        size = 0x58;
        break;
    case 0x3001A:
        size = 0x15C;
        break;
    case 0x3001B:
        size = 0x128;
        break;
    case 0x3001C:
        size = 0x174;
        break;
    case 0x3001D:
        size = 0x70;
        break;
    case 0x3001E:
        size = 0x70;
        break;
    case 0x3001F:
        size = 0x1C;
        break;
    case 0x30020:
        size = 0x20;
        break;
    case 0x30021:
        size = 0x34;
        break;
    case 0x30022:
        size = 0x1C;
        break;
    case 0x30023:
        size = 0x1C;
        break;
    case 0x30024:
        size = 0x20;
        break;
    case 0x30025:
        size = 0x58;
        break;
    case 0x30026:
        size = 0x34;
        break;
    case 0x30027:
        size = 0x3C;
        break;
    case 0x30028:
        size = 0x54;
        break;
    case 0x30029:
        size = 0x28;
        break;
    case 0x3002A:
        size = 0x24;
        break;
    case 0x3002B:
        size = 0x2C;
        break;
    case 0x3002C:
        size = 0x44;
        break;
    case 0x3002D:
        size = 0x2C;
        break;
    case 0x3002E:
        size = 0x20;
        break;
    case 0x3002F:
        size = 0x178;
        break;
    case 0x30030:
        size = 0x30;
        break;
    case 0x30031:
        size = 0x34;
        break;
    case 0x30032:
        size = 0x14;
        break;
    case 0x30033:
        size = 0x15C;
        break;
    case 0x30034:
        size = 0x38;
        break;
    case 0x30035:
        size = 0x18;
        break;
    case 0x30036:
        size = 0x2C;
        break;
    case 0x30037:
        size = 0x28;
        break;
    case 0x30038:
        size = 0x30;
        break;
    case 0x30039:
        size = 0x12C;
        break;
    case 0x3003A:
    case 0x3004F:
        size = 0x28;
        break;
    case 0x3003B:
        size = 0x24;
        break;
    case 0x3003C:
        size = 0x54;
        break;
    case 0x3003D:
        size = 0x18;
        break;
    case 0x3003E:
        size = 0x30;
        break;
    case 0x3003F:
        size = 0x2C;
        break;
    case 0x30040:
        size = 0x18;
        break;
    case 0x30041:
        size = 0x18;
        break;
    case 0x30042:
        size = 0x3C;
        break;
    case 0x30043:
        size = 0x58;
        break;
    case 0x30044:
        size = 0x20;
        break;
    case 0x30045:
        size = 0x3C;
        break;
    case 0x30047:
        size = 0x20;
        break;
    case 0x30049:
        size = 0x1C;
        break;
    case 0x3004A:
        size = 0x188;
        break;
    case 0x3004B:
        size = 0x68;
        break;
    case 0x3004C:
        size = 0x1C;
        break;
    case 0x3004D:
        size = 0x38;
        break;
    case 0x3004E:
        size = 0x14;
        break;
    case 0x30050:
        size = 0x50;
        break;
    case 0x30051:
        size = 0x9C;
        break;
    case 0x30052:
        size = 0x1C;
        break;
    case 0x30053:
        size = 0x90;
        break;
    case 0x30054:
        size = 0xA8;
        break;
    case 0x30055:
        size = 0x3C;
        break;
    case 0x30056:
        size = 0x44;
        break;
    case 0x30057:
        size = 0x2C;
        break;
    case 0x30058:
        size = 0x7C;
        break;
    case 0x30059:
    case 0x3005A:
        size = 0x18;
        break;
    default:
        return 0;
    }
    memAllocFilled(&entry->payload.pointer, size, 0);
    entry->payloadSize = size;
    return 1;
}

s32 bStdAllocEntryPayload(bStdEntry *entry)
{
    s32 payloadAllocated = bStdAllocEffectCommandPayload(entry);
    if (payloadAllocated == 0) payloadAllocated = bStdAllocCategory5CommandPayload(entry);
    return payloadAllocated;
}

/* NON_MATCHING: bStdCountEntriesIncludingTerminator - Four return/break and loop forms retain one unreachable trailing return; full signed16 payloadAllocated, sentinel inclusion and sixteen-byte scan agree. */
s16 bStdCountEntriesIncludingTerminator(bStdEntry *entry)
{
    s32 entryCount = 0;
    for (;;) {
        if (entry->commandId < 0) return entryCount + 1;
        entry++;
        entryCount++;
    }
}

/* [V] The complete four-byte reference only returns. */
void fn_8003651C(void)
{
}
