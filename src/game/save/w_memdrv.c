#include "game/save/w_memdrv.h"
#include "game/memory.h"
#include "game/file.h"
#include "game/system/mem_string.h"
#include "game/system/game_state.h"

/* [V] Byte offsets below are the reference's actual load/store widths.
 * Detached save/game state remains owned by the existing assembly units. */
#define U32_AT(p, n) (*(u32 *)((u8 *)(p) + (n)))
#define S32_AT(p, n) (*(s32 *)((u8 *)(p) + (n)))
#define U16_AT(p, n) (*(u16 *)((u8 *)(p) + (n)))
#define S16_AT(p, n) (*(s16 *)((u8 *)(p) + (n)))
#define F32_AT(p, n) (*(f32 *)((u8 *)(p) + (n)))
#define PTR_AT(p, n) (*(u8 **)((u8 *)(p) + (n)))

extern u8 lbl_803080F8[], lbl_80308178[], lbl_80308198[], lbl_803081A4[];
extern u8 lbl_803081CC[], lbl_80311AC0[], lbl_8030A794[];
extern u8 lbl_8030A77C[], lbl_8030A764[], lbl_80310B3C[], lbl_80310A1C[];
extern u8 lbl_802C4860[], lbl_802D6740[], __TPLResCache[];
extern s32 lbl_803474B0[2], lbl_803475D0, lbl_803475D4;
extern s16 lbl_803474AC[2];
extern u8 __TPLUseResCache;
extern void *__OSCurrHeap;

typedef void (*memdrvCardCallback)(s32, s32);
extern s32 CARDMountAsync(s32, void *, memdrvCardCallback, memdrvCardCallback);
extern s32 CARDGetResultCode(s32);
extern s32 CARDCheckExAsync(s32, s32 *, memdrvCardCallback);
extern s32 CARDUnmount(s32);
extern s32 CARDFormatAsync(s32, memdrvCardCallback);
extern s32 CARDProbeEx(s32, s32 *, s32 *);
extern s32 CARDFreeBlocks(s32, s32 *, s32 *);
extern s32 CARDGetStatus(s32, s32, void *);
extern s32 CARDOpen(s32, const char *, void *);
extern s32 CARDRead(void *, void *, s32, s32);
extern s32 CARDClose(void *);
extern s32 CARDGetXferredBytes(s32);
extern s32 CARDSetStatus(s32, s32, void *);
extern s32 CARDDeleteAsync(s32, const char *, memdrvCardCallback);
extern s32 CARDCreateAsync(s32, const char *, u32, void *, memdrvCardCallback);
extern s32 CARDSetAttributes(s32, s32, s32);
extern s32 CARDWriteAsync(void *, void *, s32, s32, memdrvCardCallback);
extern s32 CARDReadAsync(void *, void *, s32, s32, memdrvCardCallback);
extern void resetButtonUpdate(void);
extern s32 memdrvCardResultToStatus(s32);
extern UnkTask *taskCreateAfterParent(UnkTask *, UnkTaskCallback);
extern void memdrvFormatSaveComment(s32, u16, char *, s32);
extern u8 **TPLGet(void *, s32);
extern void TPLReleasePalette(void **);
extern void *ResCacheGet(void *, const char *);
extern void ResCacheAdd(void *, const char *, void *, void (*)(void *));
extern void *OSAllocFromHeapClear(void *, u32);
extern void OSFreeToHeap(void *, void *);
extern void mainSetPlayTimeSeconds(u32);
extern void scptClearTransientVariables(void);
extern void partyRecalcDerivedStats(void);
extern void shipRecalcStats(void);
extern void scptSetSystemVar15(s32);
extern s32 sprintf(char *, const char *, ...);
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern char *strstr(const char *, const char *);
extern s32 strcmp(const char *, const char *);
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern BOOL fioChangeToRootDir(void);
extern akFioFile *fioOpen(const char *);
/* [V] This caller supplies size in r5; the fio wrapper ignores it. */
extern s32 akFioReadToBuffer(akFioFile *, void *, u32);
extern void fioClose(akFioFile *);
extern void OSPanic(const char *, s32, const char *, ...);

/* [V] Owned literals and zero padding checked in the reference's four data
 * sections. The conversion double and switch table are emitted by MWCC.
 * [I] The flag array includes the reference split's three padding bytes;
 * accesses to its first two bytes do not establish the historical extent. */
const char memdrvSaveFileBaseName[11] = "SA_LEGENDS";
const char memdrvSaveCommentTitle[25] = "Skies of Arcadia Legends";
const char memdrvBannerTplPath[18] = "/ea_mc_banner.tpl";
const char memdrvIconTplPath[16] = "/ea_mc_icon.tpl";
const char memdrvSourceFileName[11] = "w_memdrv.c";
const char memdrvTplVersionError[43] = "invalid version number for texture palette";
__declspec(section ".rodata") const u8 gap_04_802B49FB_rodata[4] = {0};
char memdrvSaveDataSignature[16] = "EA_LEGEND v1.01";

/* [V] MWCC emits tentative small-data definitions in reverse order. */
__declspec(section ".sdata") void *memdrvMountWorkAreas[3];
s32 memdrvCardMounted[2];
s32 memdrvFormatState;
u8 memdrvSavePresenceFlags[4];
s32 memdrvCachedStatusMask;
s32 memdrvCachedCardStatus[2];
void *memdrvBannerTpl;
void *memdrvIconTpl;

__declspec(section ".sdata2") extern const char memdrvSaveFileSuffixFormat[6];
__declspec(section ".sdata2") extern const char memdrvDefaultCompanionName[6];

/* [V] Unmount errors other than 0/-3 retain the allocation. Kept as a
 * source macro to reproduce the original repeated cleanup blocks. */
#define UNMOUNT(channel) \
    if (memdrvMountWorkAreas[channel] != 0) { \
        s32 unmountResult; \
        resetButtonUpdate(); \
        unmountResult = CARDUnmount(channel); \
        if (unmountResult == 0 || unmountResult == -3) { \
            memFree(memdrvMountWorkAreas[channel]); \
            memdrvMountWorkAreas[channel] = 0; \
        } \
    }

/* [V] The fixed-length callers contain the same inlined checksum loop. */
static inline u32 w_memdrv_checksum(const u32 *data, u32 length)
{
    u32 checksum, wordIndex;
    if (data == 0) return 0;
    length /= 4;
    checksum = 0;
    for (wordIndex = 0; wordIndex < length; wordIndex++) checksum ^= data[wordIndex];
    return checksum;
}

s32 cardMountAndCheck(s32 channel, s32 *result)
{
    s32 code, pollResult, checked, success;
    if (memdrvMountWorkAreas[channel] == 0) {
        memdrvMountWorkAreas[channel] = fn_801E1C7C(0xA000);
    }
    CARDMountAsync(channel, memdrvMountWorkAreas[channel], channel == 0 ? memdrvCardDetachCallbackCh0 : memdrvCardDetachCallbackCh1, 0);
    do {
        resetButtonUpdate();
        pollResult = CARDGetResultCode(channel);
    } while (pollResult == -1);
    code = pollResult;
    switch (code) {
    case 0:
    case -6:
        CARDCheckExAsync(channel, &checked, 0);
        do {
            resetButtonUpdate();
            pollResult = CARDGetResultCode(channel);
        } while (pollResult == -1);
        if ((code = pollResult) != 0) {
            UNMOUNT(channel);
            success = 0;
        } else {
            memdrvCardMounted[channel] = 1;
            success = 1;
        }
        break;
    default:
        UNMOUNT(channel);
        success = 0;
        break;
    }
    if (result != 0) *result = code;
    return success;
}

s32 memdrvFormatCard(s32 channel, s32 *result)
{
    s32 done = 0, code;
    switch (memdrvFormatState) {
    case 0:
        if (memdrvMountWorkAreas[channel] == 0) memdrvMountWorkAreas[channel] = fn_801E1C7C(0xA000);
        CARDMountAsync(channel, memdrvMountWorkAreas[channel], channel == 0 ? memdrvCardDetachCallbackCh0 : memdrvCardDetachCallbackCh1, 0);
        do {
            resetButtonUpdate();
            code = CARDGetResultCode(channel);
        } while (code == -1);
        switch (code) {
        case -13: case -6: case 0: memdrvFormatState = 1; break;
        default: *result = code; done = 1; break;
        }
        break;
    case 1:
        code = CARDFormatAsync(channel, memdrvFormatCompletionCallback);
        if (code == 0 || code == -1) memdrvFormatState = 2;
        else { UNMOUNT(channel); *result = code; done = 1; }
        break;
    case 2:
        code = CARDGetResultCode(channel);
        if (code != -1) {
            if (code == 0) { UNMOUNT(channel); *result = 0; done = 1; }
            else { UNMOUNT(channel); *result = code; done = 1; }
        }
        break;
    default: *result = -128; done = 1; break;
    }
    return done;
}

void memdrvResetFormatState(void) { memdrvFormatState = 0; }
void memdrvFormatCompletionCallback(s32 channel, s32 result) {}

s32 memdrvProbeCardSlot(s32 channel)
{
    s32 result;
    resetButtonUpdate();
    do { result = CARDProbeEx(channel, 0, 0); } while (result == -1);
    return memdrvCardResultToStatus(result);
}

/* NON_MATCHING: memdrvCheckCardStatus - Scan dispatch and stack layout differ after local-order, conditional, GC 1.3/2.7 and inline probes; cached/error paths reviewed. */
s32 memdrvCheckCardStatus(s32 *channel)
{
    s32 results[2], memSize, sectorSize, checked, files, bytes, code, slots;
    u32 mounted = 0;
    s32 channelIndex, result;
    u32 bit;
    for (channelIndex = 0; channelIndex < 2; channelIndex++) {
        results[channelIndex] = 0;
        bit = 1 << channelIndex;
        resetButtonUpdate();
        do { code = CARDProbeEx(channelIndex, &memSize, &sectorSize); } while (code == -1);
        switch (code) {
        case -3: results[channelIndex] = 1; memdrvCachedStatusMask &= ~bit; break;
        case -2: results[channelIndex] = 5; memdrvCachedStatusMask |= bit; break;
        case 0:
            if (memdrvCachedStatusMask & bit) { results[channelIndex] = memdrvCachedCardStatus[channelIndex]; break; }
            memdrvMountWorkAreas[channelIndex] = fn_801E1C7C(0xA000);
            CARDMountAsync(channelIndex, memdrvMountWorkAreas[channelIndex], channelIndex == 0 ? memdrvCardDetachCallbackCh0 : memdrvCardDetachCallbackCh1, 0);
            do { resetButtonUpdate(); code = CARDGetResultCode(channelIndex); } while (code == -1);
            if (code == 0) mounted |= bit;
            else if (code == -6 || code == -13) { results[channelIndex] = 2; mounted |= bit; }
            else results[channelIndex] = memdrvCardResultToStatus(code);
            if (code == 0 || code == -6) {
                CARDCheckExAsync(channelIndex, &checked, 0);
                do { resetButtonUpdate(); code = CARDGetResultCode(channelIndex); } while (code == -1);
                if (checked != 0 && code == 0) results[channelIndex] = 0;
                if (code != 0) results[channelIndex] = memdrvCardResultToStatus(code);
                else {
                    do { code = CARDFreeBlocks(channelIndex, &bytes, &files); } while (code == -1);
                    if (code == 0) {
                        if (files <= 0) slots = 0;
                        else { slots = bytes / 0x6000; if (slots > 7) slots = 7; }
                    } else slots = 0;
                    code = cardHasLegendsSaveFile(channelIndex);
                    if (slots == 0) { if (code != 0) results[channelIndex] = 7; else results[channelIndex] = 6; }
                }
            }
            if (mounted & bit) { resetButtonUpdate(); CARDUnmount(channelIndex); }
            memFree(memdrvMountWorkAreas[channelIndex]);
            memdrvMountWorkAreas[channelIndex] = 0;
            memdrvCachedCardStatus[channelIndex] = results[channelIndex];
            memdrvCachedStatusMask |= bit;
            break;
        default: results[channelIndex] = memdrvCachedCardStatus[channelIndex]; break;
        }
    }
    *channel = 0;
    result = results[0];
    if (result == 0 || results[1] == 0) result = 0;
    else if (result == 4) {
        if (results[1] != 1) { *channel = 1; result = results[1]; }
    } else if (results[1] == 4) {
        if (result == 1) { *channel = 1; result = results[1]; }
    } else if (result == 1 && results[1] != 1) { *channel = 1; result = results[1]; }
    memdrvCachedCardStatus[0] = results[0];
    memdrvCachedCardStatus[1] = results[1];
    return result;
}

/* NON_MATCHING: memdrvInvalidateCardStatusCache - r0/r3 allocation differs after void, return, global-read and assignment probes; both writes to the first slot are retained. */
void memdrvInvalidateCardStatusCache(void)
{
    memdrvCachedCardStatus[0] = 1;
    memdrvCachedStatusMask = 0;
    memdrvCachedCardStatus[0] = 1;
}

void memdrvCardDetachCallbackCh1(s32 channel, s32 result)
{
    UNMOUNT(1);
    memdrvCardMounted[1] = 0;
}

void memdrvCardDetachCallbackCh0(s32 channel, s32 result)
{
    UNMOUNT(0);
    memdrvCardMounted[0] = 0;
}

void memdrvSetTaskProgress(UnkTask *task, u32 current, u32 total)
{
    F32_AT(task->unk24, 0x1C) = (f32)current / (f32)total;
}

/* NON_MATCHING: memdrvTaskScanSaveFiles - State dispatch, byte addressing and registers differ after advance-label, checksum, local-order and inline probes; all states reviewed. */
void memdrvTaskScanSaveFiles(UnkTask *task)
{
    u8 *parentWork;
    UnkTask *parent;
    memdrvSaveScanWork *work = task->unk24;
    u32 resultOffset = 0x25C + work->channel * 4;
    s32 code, invalid, bytes, files, slots;
    u32 checksum;
    char suffix[8];
    u8 info[0x14];
    u8 *data;
    parent = task->unk8;
    parentWork = parent->unk24;
    if (task->unk19[0] > 0xFE && memdrvCardMounted[work->channel] == 0) {
        U32_AT(parentWork, resultOffset) = 1;
        task->unk19[0] = 4;
    }
    switch (task->unk19[0]) {
    case 0: case 0xFE:
        lbl_803475D0 = 1;
        ((memdrvSaveScanWork *)task->unk24)->fileIndex = 0;
        if (cardMountAndCheck(((memdrvSaveScanWork *)task->unk24)->channel, &code) == 0) {
            U32_AT(parentWork, resultOffset) = memdrvCardResultToStatus(code);
            ((memdrvSaveScanWork *)task->unk24)->remainingFreeSlots = 0;
            task->unk19[0] = 4;
            break;
        }
        ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount = 0;
        U32_AT(parent->unk24, 0x14) = 0;
        slots = ((memdrvSaveScanWork *)task->unk24)->channel;
        do { code = CARDFreeBlocks(slots, &bytes, &files); } while (code == -1);
        if (code == 0) {
            if (files <= 0) slots = 0;
            else { slots = bytes / 0x6000; if (slots > 7) slots = 7; }
        } else slots = 0;
        ((memdrvSaveScanWork *)task->unk24)->remainingFreeSlots = slots;
        U32_AT(parentWork, resultOffset) = 0;
        task->unk19[0] = 1;
        break;
    case 1:
        sprintf(suffix, memdrvSaveFileSuffixFormat, ((memdrvSaveScanWork *)task->unk24)->fileIndex);
        strcpy((char *)lbl_80308178, memdrvSaveFileBaseName);
        strcat((char *)lbl_80308178, suffix);
        code = memdrvFindSaveFileContainingName(((memdrvSaveScanWork *)task->unk24)->channel, (char *)lbl_80308178, &invalid);
        if (code == 0) {
            if (invalid != 0) {
                U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 2;
                ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount++;
            } else {
                ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount++;
                task->unk19[0] = 2;
                break;
            }
        } else if (code == -4) {
            if (((memdrvSaveScanWork *)task->unk24)->remainingFreeSlots > 0) {
                U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 0;
                ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount++;
                ((memdrvSaveScanWork *)task->unk24)->remainingFreeSlots--;
            } else U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 3;
        } else {
            U32_AT(parentWork, resultOffset) = memdrvCardResultToStatus(code);
            task->unk19[0] = 4;
            break;
        }
next_file:
        ((memdrvSaveScanWork *)task->unk24)->fileIndex++;
        ((memdrvSaveScanWork *)task->unk24)->completedSteps++;
        work = task->unk24;
        if (work->fileIndex >= work->fileLimit) {
            work->unk1A = 0;
            ((memdrvSaveScanWork *)task->unk24)->unk1B = 0;
            task->unk19[0] = 4;
        }
        break;
    case 2:
        ((memdrvSaveScanWork *)task->unk24)->readBlockCount = 3;
        U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 1;
        PTR_AT(task->unk28, 0) = fn_801E1C7C(0x6000);
        do { code = CARDOpen(((memdrvSaveScanWork *)task->unk24)->channel, (char *)lbl_80308178, info); } while (code == -1);
        if (code == 0) {
            do { code = CARDRead(info, PTR_AT(task->unk28, 0), ((memdrvSaveScanWork *)task->unk24)->readBlockCount << 13, 0); } while (code == -1);
            CARDClose(info);
        }
        if (code != 0) {
            ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount = 0;
            U32_AT(parent->unk24, 0x14) = 0;
            task->unk19[0] = 4;
            U32_AT(parentWork, resultOffset) = 1;
        } else task->unk19[0] = 3;
        break;
    case 3:
        data = PTR_AT(task->unk28, 0) + 0x1440;
        checksum = w_memdrv_checksum((u32 *)data, 0x31FC);
        if (U32_AT(data, 0x31FC) != checksum) {
            U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 2;
        } else if (strcmp((char *)data, memdrvSaveDataSignature) != 0) {
            U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 4;
        } else {
            U32_AT(parent->unk24, 0x20 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = 1;
            U16_AT(parent->unk24, 0x24 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = U16_AT(data, 0x31EA);
            U16_AT(parent->unk24, 0x26 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = U16_AT(data, 0x31E8);
            U32_AT(parent->unk24, 0x28 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = U32_AT(data, 0x31EC);
            S16_AT(parent->unk24, 0x2C + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C) = (s8)data[0x1B];
            ((u8 *)parent->unk24)[0x2E + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C] = data[0x338];
            ((u8 *)parent->unk24)[0x2F + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C] = data[0x339];
            ((u8 *)parent->unk24)[0x30 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C] = data[0x33A];
            ((u8 *)parent->unk24)[0x31 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C] = data[0x33B];
            memcpy((u8 *)parent->unk24 + 0x32 + ((memdrvSaveScanWork *)task->unk24)->fileIndex * 0x2C, data + 0x31F2, 8);
        }
        memFree(PTR_AT(task->unk28, 0));
        PTR_AT(task->unk28, 0) = 0;
        task->unk19[0] = 1;
        goto next_file;
    case 4:
        slots = ((memdrvSaveScanWork *)task->unk24)->channel;
        UNMOUNT(slots);
        U32_AT(parent->unk24, 0x14) = ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount;
        U32_AT(parent->unk24, 0x250) = 1;
        lbl_803475D0 = 0;
        /* [V] Intentional fallthrough into the task cleanup state. */
    case 0xFF:
        if (PTR_AT(task->unk28, 0) != 0) {
            memFree(PTR_AT(task->unk28, 0));
            PTR_AT(task->unk28, 0) = 0;
        }
        task->unk18 |= 0x40;
        return;
    }
    work = task->unk24;
    F32_AT(parent->unk24, 0x1C) = (f32)work->completedSteps / (f32)work->totalSteps;
}

UnkTask *memdrvCreateSaveScanTask(UnkTask *parent)
{
    UnkTask *task = taskCreateAfterParent(parent, memdrvTaskScanSaveFiles);
    task->unk24 = fn_801E1C7C(0x24);
    PTR_AT(task->unk28, 0) = 0;
    ((memdrvSaveScanWork *)task->unk24)->channel = ((u8 *)parent->unk24)[4];
    ((memdrvSaveScanWork *)task->unk24)->fileLimit = 7;
    U16_AT(parent->unk24, 0x12) = 7;
    ((memdrvSaveScanWork *)task->unk24)->existingOrCreatableSlotCount = 0;
    U32_AT(parent->unk24, 0x14) = 0;
    U32_AT(parent->unk24, 0x250) = 0;
    ((memdrvSaveScanWork *)task->unk24)->completedSteps = 0;
    if (((u8 *)parent->unk24)[1] == 0) ((memdrvSaveScanWork *)task->unk24)->totalSteps = ((memdrvSaveScanWork *)task->unk24)->fileLimit + 1;
    else ((memdrvSaveScanWork *)task->unk24)->totalSteps = ((memdrvSaveScanWork *)task->unk24)->fileLimit + 3;
    return task;
}

/* NON_MATCHING: cardPollForSaveFile - Callback temporary and flags-base setup differ after local-order and conditional probes; probe/error flag paths reviewed. */
s32 cardPollForSaveFile(void)
{
    u8 *flags = memdrvSavePresenceFlags;
    void **mount;
    u8 *base;
    s32 channel, found, keepGoing, result;
    memdrvCardCallback callback;
    keepGoing = 1;
    channel = 0;
    base = flags;
    found = 0;
    mount = memdrvMountWorkAreas;
    while (keepGoing != 0) {
        result = CARDProbeEx(channel, 0, 0);
        if (result == -1) *flags |= 0x20;
        else if (result == 0) {
            if (*flags & 1) {
                *flags &= ~0x20;
                if (*flags & 2) found = 1;
            } else if (*flags & 8) {
                if (cardHasLegendsSaveFile(channel) != 0) *flags |= 2;
                resetButtonUpdate();
                CARDUnmount(channel);
                if (*mount != 0) { memFree(*mount); *mount = 0; }
                *flags |= 1;
                *flags &= ~0x20;
            } else if (*flags & 4) {
                result = CARDGetResultCode(channel);
                if (result == 0) { *flags &= ~4; *flags |= 8; }
                else if (result != -1) { *flags |= 0x10; *flags |= 1; *flags &= ~0x20; }
            } else if ((*flags & 0x10) == 0) {
                callback = channel == 0 ? memdrvCardDetachCallbackCh0 : memdrvCardDetachCallbackCh1;
                if (*mount == 0) *mount = fn_801E1C7C(0xA000);
                CARDMountAsync(channel, *mount, callback, 0);
                *flags |= 0x24;
            }
        } else *flags = 0;
        if (channel == 0) {
            if (*flags & 0x20) {
                keepGoing = 0;
                if ((base[1] & 1) && (base[1] & 2)) found = 1;
            }
        } else keepGoing = 0;
        flags++;
        mount++;
        channel++;
    }
    return found;
}

void memdrvUnmountBothCards(void) { UNMOUNT(0); UNMOUNT(1); }
void memdrvResetSavePresencePoll(void) { memdrvSavePresenceFlags[1] = 0; memdrvSavePresenceFlags[0] = 0; }

s32 cardHasLegendsSaveFile(s32 channel)
{
    s32 saveIndex = 0, found = 0, done = 0, result;
    char suffix[8], name[32];
    while (saveIndex < 7 && done == 0) {
        sprintf(suffix, memdrvSaveFileSuffixFormat, (u16)saveIndex);
        strcpy(name, memdrvSaveFileBaseName);
        strcat(name, suffix);
        result = memdrvFindSaveFileContainingName(channel, name, 0);
        if (result == 0) { done = 1; found = 1; }
        else if (result != -4) done = 1;
        saveIndex++;
    }
    return found;
}

s32 memdrvFindSaveFileContainingName(s32 channel, const char *name, s32 *invalid)
{
    s32 directoryIndex = 0, result, keepGoing, code;
    keepGoing = 1;
    result = -4;
    for (; directoryIndex < 127 && keepGoing != 0; directoryIndex++) {
        do { resetButtonUpdate(); code = CARDGetStatus(channel, directoryIndex, lbl_803080F8); } while (code == -1);
        switch (code) {
        case -10: case -4: break;
        case 0:
            if (U32_AT(lbl_803080F8, 0x28) != 0x47454145) break;
            if (U16_AT(lbl_803080F8, 0x2C) != 0x3850) break;
            if (strstr((char *)lbl_803080F8, name) == 0) break;
            if (invalid != 0) {
                s32 bad = 0;
                if (U32_AT(lbl_803080F8, 0x30) == 0xFFFFFFFF || U32_AT(lbl_803080F8, 0x38) == 0xFFFFFFFF) bad = 1;
                *invalid = bad != 0;
            }
            result = 0; keepGoing = 0;
            break;
        default: result = code; keepGoing = 0; break;
        }
    }
    return result;
}

void memdrvMakeSaveFileName(u16 index, char *name)
{
    char suffix[8];
    sprintf(suffix, memdrvSaveFileSuffixFormat, index);
    strcpy(name, memdrvSaveFileBaseName);
    strcat(name, suffix);
}

/* NON_MATCHING: memdrvPollCardTransfer - State/status addressing differs after typed-layout, pointer-scope and inline probes; status, close and unmount paths reviewed. */
s32 memdrvPollCardTransfer(s32 channel, UnkTask *task)
{
    memdrvTransferState *state = (memdrvTransferState *)lbl_803080F8;
    s32 code;
    UnkTask *workTask = task;
    memdrvTransferProgress *progress = state->channelProgress;
    progress += channel;
    progress->bytesTotal = 0x6000;
    if (((u8 *)workTask->unk24)[1] == 0) progress->bytesTotal += 0x2000;
    progress->bytesTransferred = CARDGetXferredBytes(channel) - U32_AT(workTask->unk24, 0x264);
    code = CARDGetResultCode(channel);
    if (code == 0) {
        if (((u8 *)workTask->unk24)[1] == 0) {
            memdrvCardFileInfo *info = &state->fileInfo;
            do { code = CARDSetStatus(channel, info->fileNo, state); } while (code == -1);
        }
        CARDClose(&state->fileInfo);
        UNMOUNT(channel);
    }
    return code;
}

/* NON_MATCHING: memcardSaveGameUpdate - Write switch, inlined polling and jump-table offsets differ after layout, compiler and inline probes; error fallthroughs retained. */
s32 memcardSaveGameUpdate(UnkTask *task, s32 *result)
{
    u8 *state = lbl_803080F8;
    u8 *request = PTR_AT(task->unk24, 0x258);
    u8 *data = PTR_AT(request, 0);
    s32 channel = ((u8 *)task->unk24)[4];
    s32 done = 0, cleanup = 0;
    /* [V] Some states do not initialize the reference's output stack word. */
    s32 code;
    u8 **texture;
    u8 *progress;
    switch (U32_AT(task->unk24, 0x268)) {
    case 0:
        if (cardMountAndCheck(channel, &code) == 0) done = 1;
        else U32_AT(task->unk24, 0x268) = ((u8 *)task->unk24)[9] == 2 ? 1 : 3;
        break;
    case 1:
        code = CARDDeleteAsync(channel, (char *)request + 4, 0);
        if (code == 0 || code == -1) U32_AT(task->unk24, 0x268) = 2;
        else { done = 1; cleanup = 1; }
        break;
    case 2:
        code = CARDGetResultCode(channel);
        if (code == 0) U32_AT(task->unk24, 0x268) = 3;
        else if (code != -1) { done = 1; cleanup = 1; }
        break;
    case 3:
        code = CARDCreateAsync(channel, (char *)request + 4, 0x6000, state + 0x6C, 0);
        if (code == 0 || code == -1) U32_AT(task->unk24, 0x268) = 4;
        else { done = 1; cleanup = 1; }
        /* [V] The reference polls even if CARDCreateAsync failed. */
    case 4:
        code = CARDGetResultCode(channel);
        if (code == 0) U32_AT(task->unk24, 0x268) = 5;
        else if (code != -1) { done = 1; cleanup = 1; }
        break;
    case 5:
        {
            s32 fileNo = U32_AT(state, 0x70);
            do { resetButtonUpdate(); code = CARDGetStatus(channel, fileNo, state); } while (code == -1);
        }
        if (code != 0) { done = 1; cleanup = 1; }
        do { code = CARDSetAttributes(channel, U32_AT(state, 0x70), 4); } while (code == -1);
        if (code == 0) U32_AT(task->unk24, 0x268) = 6;
        else { done = 1; cleanup = 1; }
        break;
    case 6:
        strcpy((char *)data, memdrvSaveCommentTitle);
        memdrvFormatSaveComment(((u8 *)task->unk24)[7] + 1, U16_AT(data, 0x4628), (char *)data + 0x20, 0x20);
        if (memdrvBannerTpl != 0) {
            texture = TPLGet(memdrvBannerTpl, 0);
            memcpy(data + 0x40, PTR_AT(texture[0], 8), 0xC00);
            memcpy(data + 0xC40, PTR_AT(texture[1], 8), 0x200);
        }
        if (memdrvIconTpl != 0) {
            texture = TPLGet(memdrvIconTpl, 0);
            memcpy(data + 0xE40, PTR_AT(texture[0], 8), 0x400);
            memcpy(data + 0x1240, PTR_AT(texture[1], 8), 0x200);
            state[0x2E] = (state[0x2E] & ~3) | 1;
            U16_AT(state, 0x36) = (U16_AT(state, 0x36) & ~3) | 3;
            U32_AT(state, 0x38) = 0;
            U32_AT(state, 0x30) = 0x40;
            state[0x2E] &= ~4;
            U16_AT(state, 0x34) = (U16_AT(state, 0x34) & ~3) | 1;
            U16_AT(state, 0x36) &= ~0xC;
        }
        U32_AT(task->unk24, 0x268) = 7;
        break;
    case 7:
        U32_AT(task->unk24, 0x264) = CARDGetXferredBytes(channel);
        code = CARDWriteAsync(state + 0x6C, data, 0x6000, 0, 0);
        if (code != -1 && code != 0) { done = 1; cleanup = 1; }
        else U32_AT(task->unk24, 0x268) = 8;
        break;
    case 8:
        code = memdrvPollCardTransfer(channel, task);
        progress = state + 0xD4 + channel * 0x50;
        F32_AT(task->unk24, 0x1C) = (f32)U32_AT(progress, 0xC) / (f32)U32_AT(progress, 0x10);
        if (code == 0) { U32_AT(task->unk24, 0x268) = 9; done = 1; cleanup = 1; }
        else if (code != -1) { done = 1; cleanup = 1; }
        break;
    }
    if (cleanup != 0) { UNMOUNT(channel); }
    if (result != 0) *result = code;
    return done;
}

void memdrvResetSaveWriteState(UnkTask *task) { U32_AT(task->unk24, 0x268) = 0; }

/* NON_MATCHING: memdrvStartLoadSaveFile - Request setup uses direct field addressing after byte, struct and local-pointer probes; mount/open/read failures retained. */
s32 memdrvStartLoadSaveFile(UnkTask *task)
{
    s32 code;
    char suffix[8];
    memdrvTransferState *state = (memdrvTransferState *)lbl_803080F8;
    PTR_AT(task->unk24, 0x258) = 0;
    sprintf(suffix, memdrvSaveFileSuffixFormat, ((u8 *)task->unk24)[7]);
    strcpy(state->fileName, memdrvSaveFileBaseName);
    strcat(state->fileName, suffix);
    state->request.unk14 = 3;
    state->request.channel = ((u8 *)task->unk24)[4];
    strcpy(state->request.fileName, state->fileName);
    state->request.buffer = fn_801E1C7C(0x6000);
    PTR_AT(task->unk24, 0x258) = (u8 *)&state->request;
    if (cardMountAndCheck(((u8 *)task->unk24)[4], &code) == 0) return 0;
    do { code = CARDOpen(((u8 *)task->unk24)[4], state->fileName, &state->fileInfo); } while (code == -1);
    if (code != 0) return 0;
    U32_AT(task->unk24, 0x264) = CARDGetXferredBytes(((u8 *)task->unk24)[4]);
    code = CARDReadAsync(&state->fileInfo, state->request.buffer, 0x6000, 0, 0);
    if (code != -1 && code != 0) return 0;
    return 1;
}

void memdrvFreeRequestBuffer(void **request) { if (*request != 0) memFree(*request); }

void *memdrvCreateSaveRequest(u8 *data, s32 channel, const char *name)
{
    u8 *request = lbl_803081A4;
    u32 checksum;
    U16_AT(request, 0x20) = U16_AT(lbl_80308198, 0);
    request[0x22] = lbl_80308198[2];
    request[0x23] = lbl_80308198[3];
    request[0x24] = lbl_80308198[4];
    request[0x25] = lbl_80308198[5];
    request[0x26] = lbl_80308198[6];
    request[0x27] = lbl_80308198[7];
    strcpy((char *)request + 4, name);
    U32_AT(request, 0x18) = channel;
    U32_AT(request, 0x1C) = 0;
    memcpy(data + 0x31F2, lbl_80308198, 10);
    checksum = w_memdrv_checksum((u32 *)data, 0x31FC);
    U32_AT(data, 0x31FC) = checksum;
    U32_AT(request, 0x14) = 3;
    PTR_AT(request, 0) = fn_801E1C7C(0x6000);
    if (PTR_AT(request, 0) == 0) return 0;
    memset(PTR_AT(request, 0), 0, 0x6000);
    memcpy(PTR_AT(request, 0) + 0x1440, data, 0x3200);
    return request;
}

void memdrvApplyLoadedSaveData(u8 *data)
{
    u8 *namePointers[2];
    s32 partyIndex;
    mainSetPlayTimeSeconds(U32_AT(data, 0x31EC));
    memCopy(((u8 *)&gameState), data + 0x10, 0x16A0);
    U32_AT(lbl_80311AC0, 4) = U32_AT(data, 0x16B0);
    U32_AT(lbl_80311AC0, 0) = U32_AT(data, 0x16B0);
    lbl_80311AC0[8] = data[0x16B4];
    namePointers[0] = lbl_802C4860;
    namePointers[1] = ((u8 *)&gameState);
    for (partyIndex = 0; partyIndex < 6; partyIndex++, namePointers[0] += 0x98, namePointers[1] += 0x5C) {
        strcpy((char *)namePointers[1], (char *)namePointers[0]);
    }
    {
        s8 *state = (s8 *)((u8 *)&gameState);
        if (state[0x1568] >= 0) {
            strcpy((char *)state + 0x156A, (char *)lbl_802D6740 + state[0x1568] * 0x64);
        }
    }
    strcpy((char *)((u8 *)&gameState) + 0x331, memdrvDefaultCompanionName);
    F32_AT(lbl_8030A794, 0x38) = F32_AT(data, 0x16E8);
    F32_AT(lbl_8030A794, 0x3C) = F32_AT(data, 0x16EC);
    F32_AT(lbl_8030A794, 0x40) = F32_AT(data, 0x16F0);
    U32_AT(lbl_8030A794, 0x44) = U32_AT(data, 0x16F4);
    U32_AT(lbl_8030A794, 0x48) = U32_AT(data, 0x16F8);
    U32_AT(lbl_8030A794, 0x4C) = U32_AT(data, 0x16FC);
    F32_AT(lbl_8030A794, 0x54) = F32_AT(data, 0x1704);
    F32_AT(lbl_8030A794, 0x58) = F32_AT(data, 0x1708);
    F32_AT(lbl_8030A794, 0x5C) = F32_AT(data, 0x170C);
    U32_AT(lbl_8030A794, 0x60) = U32_AT(data, 0x1710);
    U32_AT(lbl_8030A794, 0x64) = U32_AT(data, 0x1714);
    U32_AT(lbl_8030A794, 0x68) = U32_AT(data, 0x1718);
    lbl_803474B0[0] = 1;
    F32_AT(lbl_8030A77C, 0) = F32_AT(data, 0x16E8);
    F32_AT(lbl_8030A77C, 4) = F32_AT(data, 0x16EC);
    F32_AT(lbl_8030A77C, 8) = F32_AT(data, 0x16F0);
    U32_AT(lbl_8030A764, 0) = U32_AT(data, 0x16F4);
    U32_AT(lbl_8030A764, 4) = U32_AT(data, 0x16F8);
    U32_AT(lbl_8030A764, 8) = U32_AT(data, 0x16FC);
    lbl_803474AC[0] = S16_AT(data, 0x1700);
    lbl_803474B0[1] = 1;
    /* [V] The reference reloads these six fields for the second record. */
    F32_AT(lbl_8030A77C, 0xC) = (*(volatile f32 *)(data + 0x1704));
    F32_AT(lbl_8030A77C, 0x10) = (*(volatile f32 *)(data + 0x1708));
    F32_AT(lbl_8030A77C, 0x14) = (*(volatile f32 *)(data + 0x170C));
    U32_AT(lbl_8030A764, 0xC) = (*(volatile u32 *)(data + 0x1710));
    U32_AT(lbl_8030A764, 0x10) = (*(volatile u32 *)(data + 0x1714));
    U32_AT(lbl_8030A764, 0x14) = (*(volatile u32 *)(data + 0x1718));
    lbl_803474AC[1] = S16_AT(data, 0x171C);
    memCopy(lbl_80310B3C, data + 0x2370, 0xD58);
    memCopy(lbl_80310A1C, data + 0x30C8, 0x120);
    scptClearTransientVariables(); partyRecalcDerivedStats(); shipRecalcStats();
    lbl_803475D4 = 1;
    scptSetSystemVar15(0x4E20);
}

u8 *memdrvBuildSaveData(void)
{
    u8 *data = fn_801E1A74(1, 0x3200);
    memCopy(data, memdrvSaveDataSignature, 0x10);
    S16_AT(data, 0x31EA) = (s8)lbl_80310A1C[0x32];
    memCopy(data + 0x10, ((u8 *)&gameState), 0x16A0);
    U32_AT(data, 0x16B0) = U32_AT(lbl_80311AC0, 4);
    data[0x16B4] = lbl_80311AC0[8];
    F32_AT(data, 0x16E8) = F32_AT(lbl_8030A794, 0x38);
    F32_AT(data, 0x16EC) = F32_AT(lbl_8030A794, 0x3C);
    F32_AT(data, 0x16F0) = F32_AT(lbl_8030A794, 0x40);
    U32_AT(data, 0x16F4) = U32_AT(lbl_8030A794, 0x44);
    U32_AT(data, 0x16F8) = U32_AT(lbl_8030A794, 0x48);
    U32_AT(data, 0x16FC) = U32_AT(lbl_8030A794, 0x4C);
    F32_AT(data, 0x1704) = F32_AT(lbl_8030A794, 0x54);
    F32_AT(data, 0x1708) = F32_AT(lbl_8030A794, 0x58);
    F32_AT(data, 0x170C) = F32_AT(lbl_8030A794, 0x5C);
    U32_AT(data, 0x1710) = U32_AT(lbl_8030A794, 0x60);
    U32_AT(data, 0x1714) = U32_AT(lbl_8030A794, 0x64);
    U32_AT(data, 0x1718) = U32_AT(lbl_8030A794, 0x68);
    memCopy(data + 0x2370, lbl_80310B3C, 0xD58);
    memCopy(data + 0x30C8, lbl_80310A1C, 0x120);
    return data;
}

u32 memdrvCalcXorChecksum(const u32 *data, u32 length)
{
    u32 checksum, wordIndex;
    if (data == 0) return 0;
    length /= 4;
    checksum = 0;
    for (wordIndex = 0; wordIndex < length; wordIndex++) checksum ^= *data++;
    return checksum;
}

void memdrvClearChannelProgress(s32 channel)
{
    u8 *progress = lbl_803081CC + channel * 0x50;
    U32_AT(progress, 0xC) = 0;
    U32_AT(progress, 0x10) = 0;
}

void memdrvReleaseResources(void)
{
    s32 channelIndex;
    for (channelIndex = 0; channelIndex < 2; channelIndex++) {
        if (memdrvMountWorkAreas[channelIndex] != 0) { memFree(memdrvMountWorkAreas[channelIndex]); memdrvMountWorkAreas[channelIndex] = 0; }
    }
    if (memdrvBannerTpl != 0) { TPLReleasePalette(&memdrvBannerTpl); memdrvBannerTpl = 0; }
    if (memdrvIconTpl != 0) { TPLReleasePalette(&memdrvIconTpl); memdrvIconTpl = 0; }
}

/* NON_MATCHING: memDrvLoadBannerAndIconTpl - Callback setup/register allocation differs after reset-loop, declaration-order and compiler probes; cache-hit/miss paths reviewed. */
void memDrvLoadBannerAndIconTpl(void)
{
    u32 size;
    akFioFile *file;
    void (*callback)(void *);
    memdrvMountWorkAreas[0] = 0;
    memdrvCardMounted[0] = 0;
    memdrvMountWorkAreas[1] = 0;
    memdrvCardMounted[1] = 0;
    callback = memdrvFreeCachedTpl;
    if (__TPLUseResCache != 0) memdrvBannerTpl = ResCacheGet(__TPLResCache, memdrvBannerTplPath);
    if (memdrvBannerTpl == 0) {
        fioChangeToRootDir();
        file = fioOpen(memdrvBannerTplPath);
        size = U32_AT(file, 0x54);
        memdrvBannerTpl = OSAllocFromHeapClear(__OSCurrHeap, (size + 31) & ~31);
        while (akFioReadToBuffer(file, memdrvBannerTpl, size) <= 0) {}
        fioClose(file);
        tplBind(memdrvBannerTpl);
        if (__TPLUseResCache != 0) {
            ResCacheAdd(__TPLResCache, memdrvBannerTplPath, memdrvBannerTpl, callback);
            ResCacheGet(__TPLResCache, memdrvBannerTplPath);
        }
    }
    callback = memdrvFreeCachedTpl;
    if (__TPLUseResCache != 0) memdrvIconTpl = ResCacheGet(__TPLResCache, memdrvIconTplPath);
    if (memdrvIconTpl == 0) {
        fioChangeToRootDir();
        file = fioOpen(memdrvIconTplPath);
        size = U32_AT(file, 0x54);
        memdrvIconTpl = OSAllocFromHeapClear(__OSCurrHeap, (size + 31) & ~31);
        while (akFioReadToBuffer(file, memdrvIconTpl, size) <= 0) {}
        fioClose(file);
        tplBind(memdrvIconTpl);
        if (__TPLUseResCache != 0) {
            ResCacheAdd(__TPLResCache, memdrvIconTplPath, memdrvIconTpl, callback);
            ResCacheGet(__TPLResCache, memdrvIconTplPath);
        }
    }
}

void memdrvFreeCachedTpl(void *data) { OSFreeToHeap(__OSCurrHeap, data); }

void tplBind(memdrvTplPalette *data)
{
    u16 descriptorIndex;
    if (data->version != 0x20AF30) OSPanic(memdrvSourceFileName, 0x161, memdrvTplVersionError);
    U32_AT(data, 8) += (u32)data;
    for (descriptorIndex = 0; descriptorIndex < data->descriptorCount; descriptorIndex++) {
        if (data->descriptors[descriptorIndex].imageHeader != 0) {
            data->descriptors[descriptorIndex].imageHeader = (u8 *)data + (u32)data->descriptors[descriptorIndex].imageHeader;
            if (data->descriptors[descriptorIndex].imageHeader[0x23] == 0) {
                PTR_AT(data->descriptors[descriptorIndex].imageHeader, 8) = (u8 *)data + (u32)PTR_AT(data->descriptors[descriptorIndex].imageHeader, 8);
                data->descriptors[descriptorIndex].imageHeader[0x23] = 1;
            }
        }
        if (data->descriptors[descriptorIndex].paletteHeader != 0) {
            data->descriptors[descriptorIndex].paletteHeader = (u8 *)data + (u32)data->descriptors[descriptorIndex].paletteHeader;
            if (data->descriptors[descriptorIndex].paletteHeader[2] == 0) {
                PTR_AT(data->descriptors[descriptorIndex].paletteHeader, 8) = (u8 *)data + (u32)PTR_AT(data->descriptors[descriptorIndex].paletteHeader, 8);
                data->descriptors[descriptorIndex].paletteHeader[2] = 1;
            }
        }
    }
}

__declspec(section ".sdata2") const char memdrvSaveFileSuffixFormat[6] = ".%03d";
__declspec(section ".sdata2") const char memdrvDefaultCompanionName[6] = "Cupil";
__declspec(section ".sdata2") const u16 gap_09_8034B6AE_sdata2 = 0;
