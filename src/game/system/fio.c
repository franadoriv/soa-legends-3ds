/* UNIT_STATUS: Matching */
#include "game/system/fio.h"
#include "game/memory.h"
#include "game/system/mem_string.h"

extern u32 strlen(const char *);
extern char *strcpy(char *, const char *);
extern char *strncpy(char *, const char *, u32);
extern char *strstr(const char *, const char *);

const char fioReadRequestAllocationError[] = "s_FioReadReq Error (memory allocate)";
const char fioLoadHandleAllocationError[] = "Fio Auto Error (memory allocate): %s";
const char fioInvalidLoadHandleError[] = "Invalid fpauto.";
const char fioSourceFileName[] = "fio.c";
const char fioBackslashSeparator[] = "\\";
const char fioRootDirectory[] = "/";
fioReadRequest *fioReadQueueHead;

/* [V] Keep the submission helper out of line in the queue pump. */
#pragma dont_inline on
s32 fioStepReadRequest(fioReadRequest *request)
{
    s32 done = 0;
    s32 status;
    register akFioFile *file;

    if (request->cancelled == 1) {
        request->state = 4;
    }
    if ((file = request->file) != 0) {
        file->unk88 = 5;
    }
    switch (request->state) {
    case 0:
        file->outputBufferSlot = &request->readBuffer;
        request->state = 2;
        break;
    case 2:
        status = akFioQueueAsyncRead(file);
        if (status == 3) {
            status = 1;
        } else if (status == 4) {
            status = 2;
        } else {
            status = 0;
        }
        if (status == 2) {
            request->readSizeOrSentinel = -1;
            request->state = 4;
        }
        break;
    case 4:
        done = 1;
        break;
    }
    if (done != 0) {
        return 2;
    }
    return 1;
}

#pragma dont_inline reset
s32 fioProcessReadQueue(void)
{
    fioReadRequest **selected;
    register fioReadRequest *entry;
    fioReadRequest **link;
    fioReadRequest *completedRequest;
    s32 status;
    fioLoadResult callbackResult;

    while ((entry = fioReadQueueHead) != 0) {
        selected = 0;
        if (entry != 0) {
            link = &entry->next;
            selected = &fioReadQueueHead;
            while ((entry = *link) != 0) {
                s32 selectedPriority = (*selected)->file != 0 ? (*selected)->file->unk88 : 1;
                s32 candidatePriority = entry->file != 0 ? entry->file->unk88 : 1;
                if (selectedPriority < candidatePriority) {
                    selected = link;
                }
                link = &entry->next;
            }
        }
        if ((*selected)->handle != 0 && (*selected)->file == 0 && (*selected)->readSizeOrSentinel != -1) {
            (*selected)->readBuffer = 0;
            (*selected)->file = akFioOpenAsync((*selected)->handle->pendingPath);
            /* [V] No failed-open check before these descriptor accesses. */
            (*selected)->file->unk8C = 1;
            (*selected)->file->unk88 = 1;
        }
        status = fioStepReadRequest(*selected);
        if (status == 1) {
            (*selected)->resultSize = (*selected)->readSizeOrSentinel = (*selected)->file->alignedOutputSize;
            (*selected)->resultData = (*selected)->handle->data = (*selected)->readBuffer;
            return 4;
        }
        if ((*selected)->file != 0) {
            (*selected)->file->unk88 = (*selected)->file->unk8C;
        }
        if ((*selected)->callback != 0 && (*selected)->cancelled == 0 && status != -1) {
            callbackResult.path = (*selected)->handle != 0 ? (*selected)->handle->pendingPath : 0;
            callbackResult.data = (*selected)->resultData;
            callbackResult.size = (*selected)->resultSize;
            (*selected)->callback((*selected)->callbackArgument, &callbackResult);
            (*selected)->handle->data = (*selected)->resultData = callbackResult.data;
            (*selected)->resultSize = callbackResult.size;
        }
        if ((*selected)->handle != 0) {
            (*selected)->handle->pendingPath = 0;
            if ((void *)(*selected)->file != (void *)(*selected)->handle && (*selected)->file != 0) {
                akFioClose((*selected)->file);
                (*selected)->file = 0;
            }
        }
        if ((*selected)->freeReadBuffer != 0) {
            memFreeStatic((*selected)->readBuffer);
        }
        completedRequest = *selected;
        memFreeStatic(completedRequest);
        /* [V] The original reads the link after the custom free call. */
        *selected = completedRequest->next;
    }
    return 3;
}

void *fioTakeLoadedData(fioLoadHandle *handle)
{
    void *result;

    if (handle->pendingPath != 0) {
        return 0;
    }
    result = handle->data;
    memFreeStatic(handle);
    return result;
}

void fioCloseFile(fioLoadHandle *handle)
{
    fioReadRequest *entry;

    if (handle == 0) {
        OSPanic(fioSourceFileName, 0x2C7, fioInvalidLoadHandleError);
    }
    if (fioReadQueueHead != 0) {
        if (fioReadQueueHead->handle == handle && fioReadQueueHead->file != 0) {
            akFioCancelAsyncRead(fioReadQueueHead->file);
        }
        entry = fioReadQueueHead;
        while (entry != 0) {
            if (entry->handle == handle) {
                entry->readSizeOrSentinel = -1;
                entry->cancelled = 1;
            }
            entry = entry->next;
        }
        /* [V] One pump call; another busy request can leave this record queued. */
        fioProcessReadQueue();
    }
    if (handle->data != 0) {
        memFree(handle->data);
        handle->data = 0;
    }
    memFreeStatic(handle);
}

BOOL fioIsLoadDone(fioLoadHandle *handle)
{
    return handle->pendingPath == 0;
}

fioLoadHandle *fioRequestLoad(const char *path)
{
    fioLoadHandle *handle;
    fioReadRequest *entry;
    fioReadRequest **link;

    handle = memAllocStatic(strlen(path) + 9);
    if (handle == 0) {
        debugPrintf(fioLoadHandleAllocationError, path);
    }
    /* [V] Both failed allocations call the reporting stub, then continue unchecked. */
    handle->pendingPath = (char *)(handle + 1);
    strcpy(handle->pendingPath, path);
    handle->data = 0;
    entry = memAllocStatic(0x34);
    if (entry == 0) {
        debugPrintf(fioReadRequestAllocationError);
    }
    entry->unk0 = 0;
    entry->file = 0;
    entry->readBuffer = 0;
    entry->resultData = 0;
    entry->freeReadBuffer = 0;
    entry->readSizeOrSentinel = 0;
    entry->resultSize = 0;
    entry->state = 0;
    entry->cancelled = 0;
    entry->handle = handle;
    entry->callback = 0;
    entry->callbackArgument = 0;
    entry->next = 0;
    link = &fioReadQueueHead;
    for (;;) {
        fioReadRequest *next = *link;
        if (next != 0) {
            link = &next->next;
        } else {
            break;
        }
    }
    *link = entry;
    return handle;
}

fioLoadHandle *fioRequestLoadWithCallback(const char *path, fioLoadCallback callback, void *callbackArgument)
{
    fioLoadHandle *handle;
    fioReadRequest *entry;
    fioReadRequest **link;

    handle = memAllocStatic(strlen(path) + 9);
    if (handle == 0) {
        debugPrintf(fioLoadHandleAllocationError, path);
    }
    handle->pendingPath = (char *)(handle + 1);
    strcpy(handle->pendingPath, path);
    handle->data = 0;
    entry = memAllocStatic(0x34);
    if (entry == 0) {
        debugPrintf(fioReadRequestAllocationError);
    }
    entry->unk0 = 0;
    entry->file = 0;
    entry->readBuffer = 0;
    entry->resultData = 0;
    entry->freeReadBuffer = 0;
    entry->readSizeOrSentinel = 0;
    entry->resultSize = 0;
    entry->state = 0;
    entry->cancelled = 0;
    entry->handle = handle;
    entry->callback = callback;
    entry->callbackArgument = callbackArgument;
    entry->next = 0;
    link = &fioReadQueueHead;
    for (;;) {
        fioReadRequest *next = *link;
        if (next != 0) {
            link = &next->next;
        } else {
            break;
        }
    }
    *link = entry;
    return handle;
}

void fioUpdate(void)
{
    fioProcessReadQueue();
}

void *akFioLoadFile(const char *path)
{
    akFioFile *file;
    void *buffer;

    file = akFioOpen(path);
    if (file == 0) {
        return 0;
    }
    buffer = fn_801E1C7C(file->alignedOutputSize);
    if (buffer == 0) {
        /* [V] The descriptor is not closed on allocation failure. */
        return 0;
    }
    file->outputBuffer = buffer;
    akFioRead(file);
    akFioClose(file);
    return buffer;
}

void fioSplitPath(char *path, char *directory, char *basename)
{
    s32 separatorIndex;
    s32 searchAgain = 1;
    char *backslash;
    register char *directoryEnd;
    s32 directoryLength;

    if (path == 0 || *path == 0) {
        return;
    }
    do {
        backslash = strstr(path, fioBackslashSeparator);
        if (backslash == 0) {
            searchAgain = 0;
        } else {
            *backslash = '/';
        }
    } while (searchAgain != 0);
    if (basename != 0) {
        for (separatorIndex = strlen(path) - 1; separatorIndex >= 0; separatorIndex--) {
            if (path[separatorIndex] == '/') {
                break;
            }
        }
        if (separatorIndex < 0) {
            strcpy(basename, path);
        } else {
            strcpy(basename, &path[separatorIndex + 1]);
            strToLowerInPlace((s8 *)basename);
        }
    }
    if (directory != 0) {
        /* [V] separatorIndex is indeterminate in the binary too if basename is null. */
        *directory = 0;
        if (separatorIndex >= 0) {
            strncpy(directory, path, separatorIndex + 1);
            directory[separatorIndex + 1] = 0;
        }
        strToLowerInPlace((s8 *)directory);
        directoryLength = strlen(directory);
        if (directoryLength > 1) {
            directoryEnd = (char *)((u32)directoryLength + (u32)directory);
            if (directoryEnd[-1] == '/') {
                directoryEnd[-1] = 0;
            }
        }
    }
}

BOOL fioChangeDir(const char *path)
{
    return DVDChangeDir(path);
}

BOOL fioChangeToRootDir(void)
{
    return DVDChangeDir(fioRootDirectory);
}

s32 fioPollAsyncRead(akFioFile *file)
{
    s32 status = akFioQueueAsyncRead(file);

    if (status == 3) {
        status = 1;
    } else if (status == 4) {
        status = 2;
    } else {
        status = 0;
    }
    return status;
}

void fioSetAsyncReadBufferSlot(akFioFile *file, void **bufferSlot)
{
    file->outputBufferSlot = bufferSlot;
}

s32 akFioReadToBuffer(akFioFile *file, void *buffer)
{
    file->outputBuffer = buffer;
    return akFioRead(file);
}

BOOL dvdFileExists(const char *path)
{
    return DVDConvertPathToEntrynum(path) != -1;
}

void fioClose(akFioFile *file)
{
    akFioClose(file);
}

akFioFile *fioOpenAsync(const char *path)
{
    return akFioOpenAsync(path);
}

akFioFile *fioOpen(const char *path)
{
    return akFioOpen(path);
}
