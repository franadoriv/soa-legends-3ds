#ifndef GAME_SYSTEM_AKFIO_H
#define GAME_SYSTEM_AKFIO_H

#include "types.h"

/* [V] Field offsets and 0xA0 allocation checked in the reference assembly.
 * [I] SDK record and trailing bytes remain opaque. */
typedef struct akFioFile akFioFile;
struct akFioFile {
    s32 status;
    u8 dvdFileInfoPrefix[0x34];
    s32 dvdFileSize;
    u32 dvdCallback;
    s32 isCompressed;
    s32 cancelRequested;
    u8 *outputBuffer;
    u8 **outputBufferSlot;
    s32 allocatedOutputBuffer;
    s32 alignedOutputSize;
    s32 nextReadOffset;
    u8 readState;
    u8 decodeState;
    u8 unk5E[2];
    s32 inputSize;
    s32 inputOffset;
    u32 outputOffset;
    u32 inputBufferOffset;
    u8 *inputBuffer;
    u32 windowWriteIndex;
    u8 *window;
    u8 referenceOffsetLow;
    u8 referenceLengthAndOffsetHigh;
    u8 unk7E[2];
    u32 tokenFlags;
    akFioFile *nextPending;
    u8 unk88[0x18];
};

s32 akFioGetDvdStatus(void);
void fioUpdateDriveStatus(void);
void akFioUpdateAsyncReads(void);
void fn_801C62D8(void);
void akFioChangeToRootDir(void);
/* [V] Returns 1 in r3. The lead-owned file.h currently declares void. */
s32 akFioCancelAsyncRead(akFioFile *);
void akFioClose(akFioFile *);
akFioFile *akFioOpenAsync(const char *);
akFioFile *akFioOpen(const char *);
s32 akFioStepAsyncRead(akFioFile *);
s32 akFioQueueAsyncRead(akFioFile *);
s32 akFioRead(akFioFile *);
BOOL akFioReadCompressedByte(akFioFile *, u8 *);
void akFioDecodeLzssAsync(akFioFile *);
void akFioDecompressLzss(akFioFile *);

#endif

