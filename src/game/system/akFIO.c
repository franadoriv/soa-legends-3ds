/* UNIT_STATUS: Matching */
#include "game/system/akFIO.h"
#include "game/memory.h"

extern s32 DVDGetDriveStatus(void);
extern BOOL DVDChangeDir(const char *);
extern s32 DVDConvertPathToEntrynum(const char *);
extern BOOL DVDFastOpen(s32, void *);
extern BOOL DVDClose(void *);
extern BOOL DVDReadAsyncPrio(void *, void *, s32, s32, void *, s32);
extern s32 DVDGetCommandBlockStatus(void *);
extern BOOL DVDCancelAsync(void *, void *);
extern void OSPanic(const char *, s32, const char *, ...);
extern void mainPollResetRequest(s32);
extern s32 dvdGetDriveErrorIndex(void);
extern void sysRunErrorScreen(void);

/* [V] Owned diagnostic pools; MWCC supplies inter-string alignment padding.
 * The linked DOL also verifies the final .rodata padding byte. */
const char akFioAsyncOpenModeError[0x28] = "akFioReadASync() : Invalid FileOpenMode";
const char akFioAsyncBufferSlotError[0x25] = "akFioReadASync() : Invalid addrASync";
const char akFioReadOpenModeError[0x23] = "akFioRead() : Invalid FileOpenMode";
/* [V] MWCC emits these tentative definitions in reverse declaration order. */
u32 lbl_803471D0[2];
s32 akFioDvdStatus;
akFioFile *akFioPendingReadHead;
const char akFioRootDirectory[2] = "/";
const char akFioSourceFileName[8] = "akFIO.c";

/* [V] Header detection order: word +4, magic bytes, float +8. */
#define AKFIO_HEADER_TEST(p, result) \
    if (*(u32 *)((p) + 4) != 0x7E3F5164) { \
        (result) = 0; \
    } else if ((p)[0] != 'A' || (p)[1] != 'K' || \
               (p)[2] != 'L' || (p)[3] != 'Z') { \
        (result) = 0; \
    } else if (0.1f != *(f32 *)((p) + 8)) { \
        (result) = 0; \
    } else { \
        (result) = 1; \
    }

#define AKFIO_UNLINK(file) \
    if (akFioPendingReadHead != 0) { \
        akFioFile *entry = akFioPendingReadHead; \
        if (entry == (file)) { \
            akFioPendingReadHead = entry->nextPending; \
        } else { \
            do { \
                if (entry->nextPending == (file)) { \
                    entry->nextPending = (file)->nextPending; \
                    break; \
                } \
                entry = entry->nextPending; \
            } while (entry != 0); \
        } \
    }

s32 akFioGetDvdStatus(void)
{
    return akFioDvdStatus;
}

void fioUpdateDriveStatus(void)
{
    akFioDvdStatus = DVDGetDriveStatus();
}

void akFioUpdateAsyncReads(void)
{
    akFioFile *file = akFioPendingReadHead;
    while (file != 0) {
        akFioStepAsyncRead(file);
        if (file->status == 4) {
            AKFIO_UNLINK(file);
        }
        file = file->nextPending;
    }
}

void fn_801C62D8(void)
{
    lbl_803471D0[0] = 0;
}

void akFioChangeToRootDir(void)
{
    DVDChangeDir(akFioRootDirectory);
}

s32 akFioCancelAsyncRead(akFioFile *file)
{
    file->cancelRequested = 1;
    akFioStepAsyncRead(file);
    AKFIO_UNLINK(file);
    return 1;
}

void akFioClose(akFioFile *file)
{
    DVDClose(file->dvdFileInfoPrefix);
    if (file->inputBuffer != 0) {
        memFree(file->inputBuffer);
        file->inputBuffer = 0;
    }
    if (file->window != 0) {
        memFree(file->window);
        file->window = 0;
    }
    memFree(file);
}

akFioFile *akFioOpenAsync(const char *path)
{
    akFioFile *file;
    s32 entryNumber;
    file = fn_801E1C7C(0xA0);
    if (file == 0) {
        OSPanic(akFioSourceFileName, 0x425, 0);
    }
    entryNumber = DVDConvertPathToEntrynum(path);
    /* [V] Both open failures return without freeing the descriptor. */
    if (entryNumber == -1) {
        return 0;
    }
    if (DVDFastOpen(entryNumber, file->dvdFileInfoPrefix) != 1) {
        return 0;
    }
    file->inputSize = file->dvdFileSize;
    file->inputBuffer = 0;
    file->window = fn_801E1C7C(0x1000);
    if (file->window == 0) {
        OSPanic(akFioSourceFileName, 0x447, 0);
    }
    file->alignedOutputSize = 0;
    file->readState = 1;
    file->cancelRequested = 0;
    file->nextPending = 0;
    file->status = 2;
    file->outputBuffer = 0;
    file->outputBufferSlot = 0;
    file->allocatedOutputBuffer = 0;
    return file;
}

akFioFile *akFioOpen(const char *path)
{
    u8 header[32] __attribute__((aligned(32)));
    akFioFile *file;
    s32 entryNumber;
    s32 valid;
    file = fn_801E1C7C(0xA0);
    if (file == 0) {
        OSPanic(akFioSourceFileName, 0x399, 0);
    }
    entryNumber = DVDConvertPathToEntrynum(path);
    /* [V] Both open failures return without freeing the descriptor. */
    if (entryNumber == -1) {
        return 0;
    }
    if (DVDFastOpen(entryNumber, file->dvdFileInfoPrefix) != 1) {
        return 0;
    }
    file->inputSize = file->dvdFileSize;
    DVDReadAsyncPrio(file->dvdFileInfoPrefix, header, 32, 0, 0, 2);
    while (DVDGetCommandBlockStatus(file->dvdFileInfoPrefix) != 0) {
        if (dvdGetDriveErrorIndex() != -1) {
            sysRunErrorScreen();
        }
        mainPollResetRequest(0);
    }
    AKFIO_HEADER_TEST(header, valid);
    file->isCompressed = valid;
    if (valid == 0) {
        file->alignedOutputSize = (file->dvdFileSize + 31) & ~31;
        file->readState = 3;
        file->nextReadOffset = 0;
        file->inputBuffer = 0;
        file->window = 0;
    } else {
        file->alignedOutputSize = (*(u32 *)(header + 12) + 31) & ~31;
        file->nextReadOffset = 16;
        file->readState = 5;
        if (file->inputSize < 0x20000) {
            file->inputBuffer = fn_801E1C7C(file->inputSize);
        } else {
            file->inputBuffer = fn_801E1C7C(0x20000);
        }
        if (file->inputBuffer == 0) {
            OSPanic(akFioSourceFileName, 0x3EE, 0);
        }
        file->window = fn_801E1C7C(0x1000);
        if (file->window == 0) {
            OSPanic(akFioSourceFileName, 0x3F9, 0);
        }
    }
    file->cancelRequested = 0;
    file->nextPending = 0;
    file->status = 1;
    file->allocatedOutputBuffer = 0;
    return file;
}

s32 akFioStepAsyncRead(akFioFile *file)
{
    s32 valid;
    s32 readLength;
    s32 historyIndex;
    if (file->status == 4 || file->status == 0) {
        return file->status;
    }
    if (file->status == 1) {
        file->status = 0;
        OSPanic(akFioSourceFileName, 0x2D0, akFioAsyncOpenModeError);
        return file->status;
    }
    if (file->outputBufferSlot == 0) {
        file->status = 0;
        OSPanic(akFioSourceFileName, 0x2D8, akFioAsyncBufferSlotError);
        return file->status;
    }
    if (file->cancelRequested == 1) {
        file->readState = 8;
        file->alignedOutputSize = -1;
    } else {
        file->status = 3;
    }
    switch (file->readState) {
    case 1:
        DVDReadAsyncPrio(file->dvdFileInfoPrefix, file->window, 32, 0, 0, 2);
        file->readState = 2;
        /* fall through */
    case 2:
        switch (akFioDvdStatus = DVDGetCommandBlockStatus(file->dvdFileInfoPrefix)) {
        case 0:
            valid = 1;
            break;
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        default:
            valid = 0;
            break;
        }
        if (valid != 1) {
            break;
        }
        AKFIO_HEADER_TEST(file->window, valid);
        file->isCompressed = valid;
        if (valid == 0) {
            file->alignedOutputSize = (file->dvdFileSize + 31) & ~31;
            file->readState = 3;
            file->nextReadOffset = 0;
            file->inputBuffer = 0;
            memFree(file->window);
            file->window = 0;
        } else {
            file->alignedOutputSize = (*(u32 *)(file->window + 12) + 31) & ~31;
            file->nextReadOffset = 16;
            file->readState = 5;
            if (file->inputSize < 0x20000) {
                file->inputBuffer = fn_801E1C7C(file->inputSize);
            } else {
                file->inputBuffer = fn_801E1C7C(0x20000);
            }
            if (file->inputBuffer == 0) {
                OSPanic(akFioSourceFileName, 0x31A, 0);
            }
        }
        if (*file->outputBufferSlot == 0) {
            file->outputBuffer = fn_801E1C7C(file->alignedOutputSize);
            file->allocatedOutputBuffer = 1;
        } else {
            file->outputBuffer = *file->outputBufferSlot;
            file->allocatedOutputBuffer = 0;
        }
        break;
    case 3:
        DVDReadAsyncPrio(file->dvdFileInfoPrefix, file->outputBuffer, file->alignedOutputSize, 0, 0, 2);
        file->readState = 4;
        /* fall through */
    case 4:
        switch (akFioDvdStatus = DVDGetCommandBlockStatus(file->dvdFileInfoPrefix)) {
        case 0:
            file->status = 4;
            file->readState = 0;
            break;
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        default:
            break;
        }
        break;
    case 5:
        /* [V] Clear only the first 0xFEE history bytes. */
        file->inputOffset = 16;
        file->inputBufferOffset = file->outputOffset = historyIndex = 0;
        file->windowWriteIndex = 0xFEE;
        for (; historyIndex < 0xFEE; historyIndex++) {
            file->window[historyIndex] = 0;
        }
        file->tokenFlags = 0;
        file->readState = 6;
        file->decodeState = 1;
        /* fall through */
    case 6:
        if (file->nextReadOffset >= file->inputSize) {
            file->readState = 0;
        } else {
            readLength = (file->nextReadOffset + 0x20000 < file->inputSize) ?
                0x20000 : file->inputSize - file->nextReadOffset;
            readLength = (readLength + 31) & ~31;
            DVDReadAsyncPrio(file->dvdFileInfoPrefix, file->inputBuffer, readLength, file->nextReadOffset, 0, 2);
            file->nextReadOffset += readLength;
            file->readState = 7;
        }
        /* fall through */
    case 7:
        switch (akFioDvdStatus = DVDGetCommandBlockStatus(file->dvdFileInfoPrefix)) {
        case 0:
            file->readState = 9;
            valid = 1;
            break;
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        default:
            valid = 0;
            break;
        }
        if (valid == 0) {
            break;
        }
        /* fall through */
    case 9:
        port_time_guest_push(PORT_TIME_DECODE); /* the port: its time in the console's status */
        akFioDecodeLzssAsync(file);
        port_time_guest_pop();
        break;
    case 8:
        DVDCancelAsync(file->dvdFileInfoPrefix, 0);
        file->status = 4;
        file->readState = 0;
        break;
    }
    if (file->status == 4) {
        *file->outputBufferSlot = file->outputBuffer;
    }
    return file->status;
}

s32 akFioQueueAsyncRead(akFioFile *file)
{
    akFioFile *entry;
    if (file->status == 4 || file->status == 0) {
        return file->status;
    }
    if (file->status == 1) {
        file->status = 0;
        OSPanic(akFioSourceFileName, 0x285, akFioAsyncOpenModeError);
    }
    if (file->status == 2) {
        file->status = 3;
        if ((entry = akFioPendingReadHead) == 0) {
            akFioPendingReadHead = file;
        } else {
            while (entry->nextPending != 0) {
                if (entry == file) {
                    goto end;
                }
                entry = entry->nextPending;
            }
            entry->nextPending = file;
        }
    }
end:
    return file->status;
}

s32 akFioRead(akFioFile *file)
{
    s32 historyIndex;
    if (file->status == 2) {
        file->status = 0;
        OSPanic(akFioSourceFileName, 0x1DB, akFioReadOpenModeError);
        return file->status;
    }
    if (file->isCompressed == 0) {
        DVDReadAsyncPrio(file->dvdFileInfoPrefix, file->outputBuffer, file->alignedOutputSize, 0, 0, 2);
        while (DVDGetCommandBlockStatus(file->dvdFileInfoPrefix) != 0) {
            mainPollResetRequest(0);
            if (dvdGetDriveErrorIndex() != -1) {
                sysRunErrorScreen();
            }
        }
        file->status = 4;
        return file->alignedOutputSize;
    }
    file->inputOffset = 16;
    file->inputBufferOffset = file->outputOffset = historyIndex = 0;
    file->windowWriteIndex = 0xFEE;
    for (; historyIndex < 0xFEE; historyIndex++) {
        file->window[historyIndex] = 0;
    }
    file->tokenFlags = 0;
    file->readState = 6;
    file->decodeState = 1;
    port_time_guest_push(PORT_TIME_DECODE); /* the port: its time in the console's status */
    akFioDecompressLzss(file);
    port_time_guest_pop();
    file->status = 4;
    return file->alignedOutputSize;
}

/* [V] The blocking decoder calls this helper out of line at all three sites. */
#pragma dont_inline on
BOOL akFioReadCompressedByte(akFioFile *file, u8 *value)
{
    u32 readLength;
    if (file->inputOffset >= file->inputSize) {
        return 0;
    }
    file->inputBufferOffset &= 0x1FFFF;
    if (file->inputBufferOffset == 0) {
        readLength = (file->nextReadOffset + 0x20000 < file->inputSize) ?
            0x20000 : file->inputSize - file->nextReadOffset;
        readLength = (readLength + 31) & ~31;
        DVDReadAsyncPrio(file->dvdFileInfoPrefix, file->inputBuffer, readLength, file->nextReadOffset, 0, 2);
        while (DVDGetCommandBlockStatus(file->dvdFileInfoPrefix) != 0) {
            mainPollResetRequest(0);
            if (dvdGetDriveErrorIndex() != -1) {
                sysRunErrorScreen();
            }
        }
        file->nextReadOffset += readLength;
    }
    *value = file->inputBuffer[file->inputBufferOffset++];
    file->inputOffset++;
    return 1;
}

#pragma dont_inline reset

/* [V] The asynchronous fetch wraps without reading. Each caller preserves
 * its next decoder state before yielding at the buffer boundary. */
#define AKFIO_BYTE(file, value, ok) \
    if ((file)->inputOffset >= (file)->inputSize) { \
        (ok) = 0; \
    } else { \
        (file)->inputBufferOffset &= 0x1FFFF; \
        (value) = (file)->inputBuffer[(file)->inputBufferOffset++]; \
        (file)->inputOffset++; \
        (ok) = 1; \
    }

/* [V] Both decoders stop at input exhaustion, not at the header output size.
 * A final reference is copied in full, including overlap and ring wrap. */
void akFioDecodeLzssAsync(akFioFile *file)
{
    /* The port: the decoder's state in locals while it runs, stored back where it stops (each field was a load and a
     * store of the guest's memory, byte-swapped, for every byte). The same steps and stops as before. */
    u8 *output = file->outputBuffer;
    u8 *input = file->inputBuffer;
    u8 *window = file->window;
    s32 inputSize = file->inputSize;
    s32 inputOffset = file->inputOffset;
    u32 inputBufferOffset = file->inputBufferOffset;
    u32 outputOffset = file->outputOffset;
    u32 windowWriteIndex = file->windowWriteIndex;
    u32 tokenFlags = file->tokenFlags;
    u8 state = file->decodeState;
    u8 low = file->referenceOffsetLow;
    u8 high = file->referenceLengthAndOffsetHigh;
    u8 value;
    s32 copyIndex;
    s32 windowReadIndex;
    s32 copyLengthMinusOne;

/* AKFIO_BYTE on the locals: at the input's end, the file is done (status 4). */
#define AKFIO_LOCAL_BYTE(v)     if (inputOffset >= inputSize) {         goto exhausted;     }     inputBufferOffset &= 0x1FFFF;     (v) = input[inputBufferOffset++];     inputOffset++
    for (;;) {
        switch (state) {
        case 0:
            goto stop;
        case 1:
            if (((tokenFlags >>= 1) & 0x100) == 0) {
                AKFIO_LOCAL_BYTE(value);
                tokenFlags = value | 0xFF00;
                state = (tokenFlags & 1) ? 2 : 3;
                if (inputBufferOffset >= 0x20000) {
                    goto yield;
                }
            } else {
                state = (tokenFlags & 1) ? 2 : 3;
            }
            break;
        case 2:
            AKFIO_LOCAL_BYTE(value);
            output[outputOffset++] = value;
            window[windowWriteIndex++] = value;
            windowWriteIndex &= 0xFFF;
            state = 1;
            if (inputBufferOffset >= 0x20000) {
                goto yield;
            }
            break;
        case 3:
            AKFIO_LOCAL_BYTE(low);
            state = 4;
            if (inputBufferOffset >= 0x20000) {
                goto yield;
            }
            /* fall through */
        case 4:
            AKFIO_LOCAL_BYTE(high);
            windowReadIndex = low | ((high & 0xF0) << 4);
            copyLengthMinusOne = (high & 0xF) + 2;
            for (copyIndex = 0; copyIndex <= copyLengthMinusOne; copyIndex++) {
                value = window[(windowReadIndex + copyIndex) & 0xFFF];
                output[outputOffset++] = value;
                window[windowWriteIndex++] = value;
                windowWriteIndex &= 0xFFF;
            }
            state = 1;
            if (inputBufferOffset >= 0x20000) {
                goto yield;
            }
            break;
        }
    }
#undef AKFIO_LOCAL_BYTE
exhausted:
    file->status = 4;
    state = 0;
    goto stop;
yield:
    file->readState = 6;
stop:
    file->inputOffset = inputOffset;
    file->inputBufferOffset = inputBufferOffset;
    file->outputOffset = outputOffset;
    file->windowWriteIndex = windowWriteIndex;
    file->tokenFlags = tokenFlags;
    file->decodeState = state;
    file->referenceOffsetLow = low;
    file->referenceLengthAndOffsetHigh = high;
}

void akFioDecompressLzss(akFioFile *file)
{
    /* The port: the decoder's state in locals, written back to the file's record once at the end (the console's code
     * read and wrote it there at every byte, through akFioReadCompressedByte): the same bytes out, the same state left,
     * the drive's reads made as akFioReadCompressedByte makes them. Loads decode whole files here, on the game's
     * thread: on the 3DS about 90 ms at each of the opening's loads before, 40 to 70 now (the status's "decode"). */
    u8 *output = file->outputBuffer;
    u8 *window = file->window;
    u8 *input = file->inputBuffer;
    s32 inputSize = file->inputSize;
    s32 inputOffset = file->inputOffset;
    u32 inputBufferOffset = file->inputBufferOffset;
    s32 nextReadOffset = file->nextReadOffset;
    u32 outputOffset = file->outputOffset;
    u32 windowWriteIndex = file->windowWriteIndex;
    u32 tokenFlags = file->tokenFlags;
    u8 value;
    u8 referenceOffsetLow;
    u8 referenceLengthAndOffsetHigh;
    s32 windowReadIndex;
    s32 copyIndex;
    s32 copyLengthMinusOne;

#define AKFIO_NEXT_BYTE(target)                                                                                           do {                                                                                                                      if (inputOffset >= inputSize) {                                                                                           goto done;                                                                                                        }                                                                                                                     inputBufferOffset &= 0x1FFFF;                                                                                         if (inputBufferOffset == 0) {                                                                                             u32 readLength = (nextReadOffset + 0x20000 < inputSize) ? 0x20000 : inputSize - nextReadOffset;                       readLength = (readLength + 31) & ~31;                                                                                 DVDReadAsyncPrio(file->dvdFileInfoPrefix, input, readLength, nextReadOffset, 0, 2);                                   while (DVDGetCommandBlockStatus(file->dvdFileInfoPrefix) != 0) {                                                          mainPollResetRequest(0);                                                                                              if (dvdGetDriveErrorIndex() != -1) {                                                                                      sysRunErrorScreen();                                                                                              }                                                                                                                 }                                                                                                                     nextReadOffset += readLength;                                                                                     }                                                                                                                     (target) = input[inputBufferOffset++];                                                                                inputOffset++;                                                                                                    } while (0)

    for (;;) {
        if (((tokenFlags >>= 1) & 0x100) == 0) {
            AKFIO_NEXT_BYTE(value);
            tokenFlags = value | 0xFF00;
        }
        if (tokenFlags & 1) {
            AKFIO_NEXT_BYTE(value);
            output[outputOffset++] = value;
            window[windowWriteIndex++] = value;
            windowWriteIndex &= 0xFFF;
        } else {
            AKFIO_NEXT_BYTE(referenceOffsetLow);
            AKFIO_NEXT_BYTE(referenceLengthAndOffsetHigh);
            windowReadIndex = referenceOffsetLow | ((referenceLengthAndOffsetHigh & 0xF0) << 4);
            copyLengthMinusOne = (referenceLengthAndOffsetHigh & 0xF) + 2;
            for (copyIndex = 0; copyIndex <= copyLengthMinusOne; copyIndex++) {
                value = window[(windowReadIndex + copyIndex) & 0xFFF];
                output[outputOffset++] = value;
                window[windowWriteIndex++] = value;
                windowWriteIndex &= 0xFFF;
            }
        }
    }
#undef AKFIO_NEXT_BYTE
done:
    file->inputOffset = inputOffset;
    file->inputBufferOffset = inputBufferOffset;
    file->nextReadOffset = nextReadOffset;
    file->outputOffset = outputOffset;
    file->windowWriteIndex = windowWriteIndex;
    file->tokenFlags = tokenFlags;
}

