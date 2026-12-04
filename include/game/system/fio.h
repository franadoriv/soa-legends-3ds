#ifndef GAME_SYSTEM_FIO_H
#define GAME_SYSTEM_FIO_H

#include "game/file.h"

/* [V] Only offsets used by fio are described here; the akFIO allocation is
 * 0xA0 bytes. Checked against the reference loads/stores, 2026-10-28. */
struct akFioFile {
    u8 unk0[0x48];
    void *outputBuffer;
    void **outputBufferSlot;
    u32 allocatedOutputBuffer;
    u32 alignedOutputSize;
    u8 unk58[0x30];
    s32 unk88;
    s32 unk8C;
};

struct fioLoadHandle {
    char *pendingPath;
    void *data;
};

typedef struct fioLoadResult {
    const char *path;
    void *data;
    u32 size;
} fioLoadResult;

typedef void (*fioLoadCallback)(void *, fioLoadResult *);

typedef struct fioReadRequest {
    u32 unk0;
    akFioFile *file;
    void *readBuffer;
    u32 freeReadBuffer;
    s32 readSizeOrSentinel;
    s32 state;
    void *resultData;
    u32 resultSize;
    s32 cancelled;
    fioLoadHandle *handle;
    fioLoadCallback callback;
    void *callbackArgument;
    struct fioReadRequest *next;
} fioReadRequest;

/* [V] Registers and accessed offsets checked in fio.s and akFIO.s.
 * [I] Callback return type, signedness and descriptive API meanings. */
akFioFile *akFioOpen(const char *path);
void *memAllocStatic(u32 size);
void debugPrintf(const char *format, ...);
void OSPanic(const char *sourceFile, s32 line, const char *format, ...);
BOOL DVDChangeDir(const char *path);
s32 DVDConvertPathToEntrynum(const char *path);

s32 fioStepReadRequest(fioReadRequest *request);
s32 fioProcessReadQueue(void);
void *fioTakeLoadedData(fioLoadHandle *handle);
fioLoadHandle *fioRequestLoadWithCallback(const char *path, fioLoadCallback callback, void *callbackArgument);
void *akFioLoadFile(const char *path);
/* [V] The reference initializes its split index only if basename is nonnull.
 * A directory output therefore requires a basename output as well. */
void fioSplitPath(char *path, char *directory, char *basename);
BOOL fioChangeDir(const char *path);
BOOL fioChangeToRootDir(void);
s32 fioPollAsyncRead(akFioFile *file);
void fioSetAsyncReadBufferSlot(akFioFile *file, void **bufferSlot);
s32 akFioReadToBuffer(akFioFile *file, void *buffer);
BOOL dvdFileExists(const char *path);
void fioClose(akFioFile *file);
akFioFile *fioOpenAsync(const char *path);
akFioFile *fioOpen(const char *path);

#endif
