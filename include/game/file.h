#ifndef GAME_FILE_H
#define GAME_FILE_H

#include "types.h"

/* [I] Opaque types until the descriptor/request layouts are reconstructed.
 * [V] Distinct allocations: akFIO DVD descriptor versus fio path holder and
 * internal 0x34-byte queue record (fioRequestLoad). See docs/engine.md. */
typedef struct akFioFile akFioFile;
typedef struct fioLoadHandle fioLoadHandle;

/* [V] Argument/result registers checked in the loader and request functions.
 * [I] Signedness, pointer constness and unused void return declarations. */
akFioFile *akFioOpenAsync(const char *unk0);
void akFioClose(akFioFile *unk0);
void akFioCancelAsyncRead(akFioFile *unk0);
s32 akFioQueueAsyncRead(akFioFile *unk0);
s32 akFioRead(akFioFile *unk0);
void akFioUpdateAsyncReads(void);
fioLoadHandle *fioRequestLoad(const char *unk0);
void fioCloseFile(fioLoadHandle *unk0);
BOOL fioIsLoadDone(fioLoadHandle *unk0);
void fioUpdate(void);

#endif
