#include "game/battle/b_mlk_loader.h"

extern const char lbl_802B069C[];
__declspec(section ".sdata2") extern const char lbl_803489E8[];
__declspec(section ".sdata2") extern const char lbl_803489F0[];

extern char *strcpy(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern u8 bParseResourceFileName(char *, s32 *);
extern s32 dvdFileExists(char *);
extern u32 aramFindCachedFileIndex(char *);
extern bMlkPackage *aramLoadEntry(s32);
extern void *fioRequestLoad(char *);
extern s32 fioIsLoadDone(void *);
extern bMlkPackage *fioTakeLoadedData(void *);
extern s32 bMlkHasUniqueResourceIds(bMlkPackage *);
extern s32 bLoadMlkTailBatch(bMlkPackage *, s16 *, s32, bMlkPackage **);
extern s32 bLoadMlkForwardBatch(bMlkPackage *, bMlkEntry **, s16 *, s16);
extern void bLoadMldEntryIfAbsent(bMlkEntry *, s8);
extern void *fn_801E150C(void *, u32);
extern void memFree(void *);

typedef char File_size[(sizeof(bResourceFileRequest) == 0x1C) ? 1 : -1];
typedef char Entry_size[(sizeof(bMlkEntry) == 0x10) ? 1 : -1];
typedef char Work_size[(sizeof(bMlkLoaderWork) == 0xAC) ? 1 : -1];

static inline void relocate_entry(bMlkEntry *entry,
                                  bMlkPackage *block)
{
    entry->data = (void *)((u32)entry->data + (u32)block);
}

static inline void process_entries(s16 count, void *entryTable, bMlkPackage *block)
{
    bMlkEntry *entries = entryTable;
    u32 entryByteOffset = (u32)(s16)(count - 1) * sizeof(*entries);
    s32 entryIndex = (s16)(count - 1);

    for (; (s16)entryIndex >= 0; entryIndex--, entryByteOffset -= sizeof(*entries)) {
        bMlkEntry *entry = &entries[entryByteOffset / sizeof(*entries)];
        relocate_entry(entry, block);
        bLoadMldEntryIfAbsent(entry, 0);
    }
    fn_801E150C(block, (u32)entries[0].data - (u32)block);
}

/* NON_MATCHING: bLoadQueuedMlkTask - Reverse byte traversal removes the redundant address mask; register copies still differ after a three-worker permuter run and three local-layout trials. */
void bLoadQueuedMlkTask(UnkTask *task)
{
    char path[0x40];
    char prefix[0x20];
    bMlkPackage *resizedPackage;
    s32 resourceId;
    bMlkLoaderWork *work = task->unk24;

    switch (task->unk19[0]) {
    case 0:
        if (lbl_8030A10C.loaderTask == 0) {
            lbl_8030A10C.loaderTask = task;
        }
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        if (work->requests[work->requestIndex].fileId > 0) {
            strcpy(work->fileName, work->requests[work->requestIndex].fileName);
            switch (bParseResourceFileName(work->fileName, &resourceId)) {
            default:
            case 0:
                sprintf(prefix, lbl_802B069C);
                break;
            case 1:
                switch (resourceId / 100000) {
                case 99:
                    sprintf(prefix, lbl_802B069C);
                    break;
                default:
                    sprintf(prefix, lbl_803489E8);
                    break;
                }
                break;
            case 2:
            case 3:
                sprintf(prefix, lbl_803489E8);
                break;
            }
            sprintf(path, lbl_803489F0, prefix, work->fileName);
            if (dvdFileExists(path) == 0) {
                work->requestIndex++;
                break;
            }
            if (work->requests[work->requestIndex].fileData == 0) {
                u32 aramIndex = aramFindCachedFileIndex(work->fileName);
                if (aramIndex != (u32)-1) {
                    work->requests[work->requestIndex].fileData = aramLoadEntry(aramIndex);
                }
                if (work->requests[work->requestIndex].fileData == 0) {
                    work->loadRequest = fioRequestLoad(path);
                }
            }
            work->requestIndex++;
            task->unk19[0] = 2;
        } else {
            task->unk19[0] = 5;
        }
        break;
    case 2:
        if ((work->loadRequest != 0 ? fioIsLoadDone(work->loadRequest) : 1) != 0) {
            if (work->requests[work->requestIndex - 1].fileData == 0) {
                work->requests[work->requestIndex - 1].fileData = fioTakeLoadedData(work->loadRequest);
            }
            if (bMlkHasUniqueResourceIds(work->requests[work->requestIndex - 1].fileData) != 0) {
                if (work->processAllEntries == 0) {
                    task->unk19[0] = 3;
                } else {
                    task->unk19[0] = 6;
                }
            } else {
                task->unk19[0] = 4;
            }
        }
        break;
    case 3:
        if (bLoadMlkTailBatch(work->requests[work->requestIndex - 1].fileData, &work->processedEntryCount, 10, &resizedPackage) == 0) {
            work->requests[work->requestIndex - 1].fileData = resizedPackage;
            memFree(work->requests[work->requestIndex - 1].fileData);
            work->processedEntryCount = 0;
            task->unk19[0] = 1;
        } else {
            work->requests[work->requestIndex - 1].fileData = resizedPackage;
        }
        break;
    case 4:
        if (bLoadMlkForwardBatch(work->requests[work->requestIndex - 1].fileData, &work->entryCursor, &work->processedEntryCount, 10) == 0) {
            memFree(work->requests[work->requestIndex - 1].fileData);
            work->processedEntryCount = 0;
            task->unk19[0] = 1;
        }
        break;
    case 6:
        {
            s32 entryIndex;
            u32 entryByteOffset;
            u32 entryTableAddress;
            bMlkPackage *block = work->requests[work->requestIndex - 1].fileData;

            entryTableAddress = (u32)block->entries;
            entryIndex = (s16)(block->entryCount - 1);
            entryByteOffset = (u32)entryIndex * sizeof(bMlkEntry);

            for (; (s16)entryIndex >= 0; entryByteOffset -= sizeof(bMlkEntry), entryIndex--) {
                bMlkEntry *entry = (bMlkEntry *)(entryTableAddress + entryByteOffset);
                entry->data = (void *)((u32)block + (u32)entry->data);
                bLoadMldEntryIfAbsent(entry, 0);
            }
            fn_801E150C(block, (u32)((bMlkEntry *)entryTableAddress)->data - (u32)block);
            memFree(work->requests[work->requestIndex - 1].fileData);
            work->processedEntryCount = 0;
            task->unk19[0] = 1;
        }
        break;
    case 5:
        work->requestIndex = 0;
        task->unk19[0] = 7;
        break;
    case 7:
        lbl_8030A10C.flags &= 0x7FFFFFFF;
        if (lbl_8030A10C.loaderTask == task) {
            lbl_8030A10C.loaderTask = 0;
        }
        task->unk18 |= 0x40;
        break;
    }
}

void bResetResourceRequests(void)
{
    lbl_80347398->fileId = -1;
}
