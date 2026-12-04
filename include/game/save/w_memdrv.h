#ifndef GAME_SAVE_W_MEMDRV_H
#define GAME_SAVE_W_MEMDRV_H

#include "game/task.h"

/* [V] Access widths/offsets checked against w_memdrv.s, GEAE8P.
 * [I] Types describe accessed fields, not recovered historical declarations. */
typedef struct memdrvSaveScanWork {
    u32 unk0;
    s32 readBlockCount;
    s32 remainingFreeSlots;
    s32 existingOrCreatableSlotCount;
    s32 channel;
    u8 fileIndex;
    u8 fileLimit;
    u16 completedSteps;
    u16 totalSteps;
    u8 unk1A;
    u8 unk1B;
    u8 unk1C[8];
} memdrvSaveScanWork;

typedef struct memdrvTplDescriptor {
    u8 *imageHeader;
    u8 *paletteHeader;
} memdrvTplDescriptor;

typedef struct memdrvTplPalette {
    u32 version;
    u32 descriptorCount;
    memdrvTplDescriptor *descriptors;
} memdrvTplPalette;

typedef struct memdrvCardFileInfo {
    s32 channel;
    s32 fileNo;
    u8 unk8[0xC];
} memdrvCardFileInfo;

typedef struct memdrvTransferProgress {
    u8 unk0[0xC];
    u32 bytesTransferred;
    u32 bytesTotal;
    u8 unk14[0x3C];
} memdrvTransferProgress;

typedef struct memdrvSaveRequest {
    u8 *buffer;
    char fileName[0x10];
    s32 unk14;
    s32 channel;
    s32 unk1C;
    u16 unk20;
    u8 unk22[6];
} memdrvSaveRequest;

typedef struct memdrvTransferState {
    u8 cardStatus[0x6C];
    memdrvCardFileInfo fileInfo;
    char fileName[0x20];
    u8 unkA0[0xC];
    memdrvSaveRequest request;
    memdrvTransferProgress channelProgress[2];
} memdrvTransferState;

s32 cardMountAndCheck(s32, s32 *);
s32 memdrvFormatCard(s32, s32 *);
void memdrvResetFormatState(void);
void memdrvFormatCompletionCallback(s32, s32);
s32 memdrvProbeCardSlot(s32);
s32 memdrvCheckCardStatus(s32 *);
void memdrvInvalidateCardStatusCache(void);
void memdrvCardDetachCallbackCh1(s32, s32);
void memdrvCardDetachCallbackCh0(s32, s32);
void memdrvSetTaskProgress(UnkTask *, u32, u32);
void memdrvTaskScanSaveFiles(UnkTask *);
UnkTask *memdrvCreateSaveScanTask(UnkTask *);
s32 cardPollForSaveFile(void);
void memdrvUnmountBothCards(void);
void memdrvResetSavePresencePoll(void);
s32 cardHasLegendsSaveFile(s32);
s32 memdrvFindSaveFileContainingName(s32, const char *, s32 *);
void memdrvMakeSaveFileName(u16, char *);
s32 memdrvPollCardTransfer(s32, UnkTask *);
s32 memcardSaveGameUpdate(UnkTask *, s32 *);
void memdrvResetSaveWriteState(UnkTask *);
s32 memdrvStartLoadSaveFile(UnkTask *);
void memdrvFreeRequestBuffer(void **);
void *memdrvCreateSaveRequest(u8 *, s32, const char *);
void memdrvApplyLoadedSaveData(u8 *);
u8 *memdrvBuildSaveData(void);
u32 memdrvCalcXorChecksum(const u32 *, u32);
void memdrvClearChannelProgress(s32);
void memdrvReleaseResources(void);
void memDrvLoadBannerAndIconTpl(void);
void memdrvFreeCachedTpl(void *);
void tplBind(memdrvTplPalette *);

#endif
