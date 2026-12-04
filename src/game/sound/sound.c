#include "game/sound/sound.h"
#include "game/system/mem_string.h"
#include "game/system/game_support.h"
#include "game/memory.h"

#pragma readonly_strings on
#pragma common off

/* [V] All assigned sections are represented below. The normal build retains
 * assembly because code and the BSS pooling order are not wholly matching.
 * The switch in sndBankSlotFromPath emits the owned 0xCC-byte .data table. */

typedef struct sndDspPairStorage {
    sndDspDescriptor descriptors[2][2];
    u8 headers[2][0xC0];
} sndDspPairStorage;

typedef struct sndStreamDriverState {
    sndStreamChannel channels[4];
    u32 nextChannelId;
    BOOL savedInterruptState;
    u32 lockDepth;
    u8 unk20C[0x28];
    u32 chorusWork[0x9C / 4];
    u32 reverbWork[0x1E0 / 4];
} sndStreamDriverState;

typedef struct sndSequenceDriverState {
    sndSequenceSlot slots[6];
    sndDvdFile samplesDvdFile;
    sndDvdFile infoDvdFile;
} sndSequenceDriverState;

typedef struct sndBankDriverState {
    sndBank banks[11];
    u32 aramAllocationLengths[0x20];
} sndBankDriverState;

/* [V] Only runtime path/extension strings present in the binary are defined here. */
const char sndToneBankPath[0xC] = "/sound/tone";
__declspec(section ".rodata") const u32 gap_04_802D673C_rodata = 0;
char sndStreamPairPaths[2][2][0x20];
sndDspPairStorage sndDspPairs;
sndStreamDriverState sndStreamState;
sndSequenceDriverState sndSequenceState;
sndBankDriverState sndBankState;
sndMusicQueue sndPausedMusicQueue;
sndMusicQueue sndPendingMusicQueue;
struct { sndMusicQueue queue; u32 unk28; } sndCurrentMusicQueue;
/* [V] Small tentative definitions are emitted in reverse declaration order. */
s32 sndLoadedGroupCount;
sndBank *sndLoadingBank;
s32 sndBankRemapMode;
u32 sndCurrentMusicSequence;
s32 sndCurrentMusicBank;
u32 sndPausedMusicSequence;
s32 sndPausedMusicBank;
s32 sndLastSequenceRequestKey;
u32 sndStreamPairHandles[2];
u32 sndNextStreamPairIndex;
s32 sndStreamFadeFrames;
s32 sndFadingStreamPairIndex;
u32 sndCurrentStreamHandle;
void *(*const sndAllocHook)(u32) = memAllocClearFromCurrentHeap;
void (*const sndFreeHook)(void *) = memFreeFromCurrentHeap;
const char sndDspLeftSuffix[8] = "_L.dsp";
const char sndDspRightSuffix[8] = "_R.dsp";
const char sndDirectoryPrefix[8] = "/sound/";
const char sndBankPathFormat[8] = "%s.%s";
const char sndBankInfoExtension[8] = "info";
const char sndBankSamplesExtension[8] = "samp";

extern s32 __OSCurrHeap;
extern s32 mainSoundGroupHeap;
extern BOOL lbl_803474E0;
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern BOOL OSDisableInterrupts(void);
extern BOOL OSRestoreInterrupts(BOOL);
extern BOOL DVDOpen(const char *, sndDvdFile *);
extern BOOL DVDClose(sndDvdFile *);
extern BOOL DVDCancel(sndDvdFile *);
extern s32 DVDGetCommandBlockStatus(sndDvdFile *);
extern s32 DVDGetDriveStatus(void);
extern BOOL DVDReadAsyncPrio(sndDvdFile *, void *, u32, u32,
                            void (*)(s32, sndDvdFile *), s32);
extern void mainPollResetRequest(s32);
extern s32 dvdGetDriveErrorIndex(void);
extern void sysRunErrorScreen(void);
extern void *OSAllocFromHeapClear(s32, u32);
extern void OSFreeToHeap(s32, void *);
extern s32 sndSeqGetValid(u32);
extern void sndSeqPause(u32);
extern void sndSeqStop(u32);
extern void sndSeqContinue(u32);
extern void sndSeqVolume(u8, u16, u32, u8);
extern void sndSilence(void);
extern void sndVolume(u8, u16, u8);
extern void sndSetAuxProcessingCallbacks(u32, void *, void *, u8, u32, void *, void *, u8, u32);
extern void sndStreamARAMUpdate(u32, u32, u32, u32, u32);
extern u32 sndStreamAllocEx(u32, void *, u32, u32, u32, u32, u32, u32,
                      u32, u32, u32, void *, void *, u32);
extern void sndStreamADPCMParameter(u32, void *);
extern void sndStreamMixParameterEx(u32, u8, u8, u32, u32, u32);
extern void sndStreamFrq(u32, u16);
extern void sndStreamFree(u32);
extern u32 sndStreamActivate(u32);
extern void sndStreamDeactivate(u32);
extern void sndPushGroup(void *, u16, void *, void *, void *);
extern void sndPopGroup(void);
extern u32 sndSeqPlayEx(u16, u16, void *, u32, u32);
extern void sndInit(u32, u32, u32, u32, u32, u32);
extern void sndQuit(void);
extern void sndSetHooks(void *);
extern void sndAuxCallbackReverbHI(void);
extern void sndAuxCallbackUpdateSettingsReverbHI(void *);
extern void sndAuxCallbackPrepareReverbHI(void *);
extern void sndAuxCallbackShutdownReverbHI(void *);
extern void sndAuxCallbackChorus(void);
extern void sndAuxCallbackPrepareChorus(void *);
extern void sndAuxCallbackShutdownChorus(void *);
extern u32 ARInit(u32 *, u32);
extern void ARQInit(void);
extern void AIInit(void *);

/* [V] These helpers expand repeated instruction sequences in the reference. */
static inline void sndLockStreams(void)
{
    if (sndStreamState.lockDepth++ == 0) {
        sndStreamState.savedInterruptState = OSDisableInterrupts();
    }
}

static inline void sndUnlockStreams(void)
{
    if (sndStreamState.lockDepth != 0 && --sndStreamState.lockDepth == 0) {
        OSRestoreInterrupts(sndStreamState.savedInterruptState);
    }
}

static inline u32 sndFindStreamChannel(u32 id)
{
    sndStreamChannel *channel = sndStreamState.channels;
    u32 i;
    for (i = 0; i < 4; i++, channel++) {
        if (channel->state != 0 && id == channel->id) {
            return i;
        }
    }
    return -1;
}

static inline void sndCloseStreamChannel(sndStreamChannel *channel)
{
    sndStreamDeactivate(channel->musyxHandle);
    if (channel->readPending == 0) {
        DVDClose(&channel->dvdFile);
        channel->state = 0;
    } else {
        channel->closePending = 1;
    }
}

static inline void sndStopStreamChannel(sndStreamChannel *channel)
{
    if (channel->state != 0 && channel->stopRequested == 0) {
        sndStreamMixParameterEx(channel->musyxHandle, 0, channel->pan, 0, 0, 0);
        channel->stopRequested = 1;
        sndCloseStreamChannel(channel);
    }
}

static inline void sndStopStreamPairId(u32 id)
{
    u32 i = sndFindStreamChannel(id);
    if (i != (u32)-1) {
        sndStreamChannel *channel = &sndStreamState.channels[i];
        sndStopStreamChannel(channel);
        if (channel->nextChannel != 0) {
            sndStopStreamChannel(channel->nextChannel);
        }
        if (channel->previousChannel != 0) {
            sndStopStreamChannel(channel->previousChannel);
        }
    }
}

static inline void sndWaitBankLoadInternal(void)
{
    while (sndPollBankLoad() != 0) {
        if (dvdGetDriveErrorIndex() != -1) {
            sysRunErrorScreen();
        }
    }
}

/* NON_MATCHING: sndPrepareDspStreamPair - Path-copy temporaries, stream-stop expansion and pooled BSS offsets differ after pointer/index, signed-byte and pooling probes. */
u32 sndPrepareDspStreamPair(u32 unused0, u32 unused1, u32 unused2, u32 unused3, u32 unused4, u32 unused5, u32 unused6,
                const char *path, u32 unused7)
{
    sndDvdFile dvd;
    u32 index = sndNextStreamPairIndex;
    sndDspDescriptor *descriptor;
    u8 *header;
    const char *src = path;
    char *left = sndStreamPairPaths[1][index];
    char *right = sndStreamPairPaths[0][index];
    s32 pathLength = 0;
    u32 id;
    sndNextStreamPairIndex = index ^ 1;
    id = sndStreamPairHandles[index];
    if (id != (u32)-1) {
        sndLockStreams();
        sndStopStreamPairId(id);
        sndUnlockStreams();
        sndStreamPairHandles[index] = -1;
    }
    while (*src != 0 && *src != '.') {
        left[pathLength] = *src;
        right[pathLength++] = *src++;
    }
    /* [V] The binary terminates at pathLength - 1, including when pathLength is zero. */
    left[pathLength - 1] = 0;
    right[pathLength - 1] = 0;
    strcat(left, sndDspLeftSuffix);
    strcat(right, sndDspRightSuffix);
    descriptor = sndDspPairs.descriptors[index];
    descriptor->path = 0;
    if (!DVDOpen(left, &dvd)) {
        return 0;
    }
    header = sndDspPairs.headers[index];
    DVDReadAsyncPrio(&dvd, header, 0x60, 0, 0, 2);
    while (DVDGetCommandBlockStatus(&dvd) != 0) {
        mainPollResetRequest(0);
        if (dvdGetDriveErrorIndex() != -1) {
            sysRunErrorScreen();
        }
    }
    DVDClose(&dvd);
    if (!DVDOpen(right, &dvd)) {
        return 0;
    }
    DVDReadAsyncPrio(&dvd, header + 0x60, 0x60, 0, 0, 2);
    while (DVDGetCommandBlockStatus(&dvd) != 0) {
        mainPollResetRequest(0);
        if (dvdGetDriveErrorIndex() != -1) {
            sysRunErrorScreen();
        }
    }
    DVDClose(&dvd);
    memcpy(descriptor[0].adpcmCoefficients, header + 0x1C, 0x20);
    descriptor[0].path = left;
    descriptor[0].sampleRate = *(u32 *)(header + 8);
    descriptor[0].dataBytes = (*(u32 *)(header + 4) >> 1) & ~0x1F;
    descriptor[0].dataOffset = 0x60;
    memcpy(descriptor[1].adpcmCoefficients, header + 0x7C, 0x20);
    descriptor[1].path = right;
    descriptor[1].sampleRate = *(u32 *)(header + 0x68);
    descriptor[1].dataBytes = (*(u32 *)(header + 0x64) >> 1) & ~0x1F;
    descriptor[1].dataOffset = 0x60;
    return index + 0x10;
}

u32 sndPrepareDspStreamPairEx(u32 legacyArg0, u32 legacyArg1, u32 legacyArg2, u32 legacyArg3, u32 legacyArg4, u32 legacyArg5, const char *path, u32 legacyArg6)
{
    return sndPrepareDspStreamPair(1, legacyArg0, legacyArg1, legacyArg2, legacyArg3, legacyArg4, legacyArg5, path, legacyArg6);
}

u32 sndPrepareDspStream(u32 legacyArg0, u32 legacyArg1, u32 legacyArg2, u32 legacyArg3, u32 legacyArg4, u32 legacyArg5, const char *path)
{
    return sndPrepareDspStreamPair(1, legacyArg0, legacyArg1, legacyArg2, legacyArg3, legacyArg4, legacyArg5, path, 0x8000);
}

s32 fn_80215F8C(void)
{
    return 1;
}

/* NON_MATCHING: sndStartPreparedStream - Playback descriptor and handle-table registers and the final store schedule differ after local-pointer and register probes. */
void sndStartPreparedStream(u32 id)
{
    if (id == 0x10 || id == 0x11) {
        u32 i = id - 0x10;
        if (sndStreamPairHandles[i] == (u32)-1) {
            sndDspDescriptor *streamDesc = sndDspPairs.descriptors[i];
            if (streamDesc->path != 0) {
                sndStreamPairHandles[i] = audioStreamStartStereoPair(streamDesc, streamDesc + 1, 0x78);
                sndStreamFadeFrames = 0;
                streamDesc->path = 0;
            }
        }
    }
}

static inline BOOL sndActivateStreamChannel(sndStreamChannel *channel)
{
    sndStreamMixParameterEx(channel->musyxHandle, channel->volume, channel->pan, 0, 0, 0);
    sndStreamFrq(channel->musyxHandle, channel->descriptor->sampleRate);
    sndStreamADPCMParameter(channel->musyxHandle, channel->descriptor->adpcmCoefficients);
    sndStreamARAMUpdate(channel->musyxHandle, 0, channel->bufferSamples >> 1, 0, 0);
    if (sndStreamActivate(channel->musyxHandle)) {
        channel->state = 4;
        sndStreamRefillHalfBuffer(channel);
        return 1;
    }
    channel->state = 0;
    DVDClose(&channel->dvdFile);
    return 0;
}

void sndStreamDvdReadCallback(s32 result, sndDvdFile *dvd)
{
    sndStreamChannel *channel = sndStreamState.channels;
    sndStreamChannel *linkedChannel;
    u32 i;
    for (i = 0; i < 4; i++, channel++) {
        if (&channel->dvdFile == dvd) {
            break;
        }
    }
    channel = &sndStreamState.channels[i];
    channel->readPending = 0;
    if (channel->closePending) {
        channel->closePending = 0;
        DVDClose(&channel->dvdFile);
        channel->state = 0;
        return;
    }
    if (DVDGetCommandBlockStatus(dvd) == 0) {
        switch (channel->state) {
        case 2:
            linkedChannel = channel->nextChannel;
            if (linkedChannel != 0) {
                if (linkedChannel->state != 3) {
                    channel->state = 3;
                    return;
                }
                if (!sndActivateStreamChannel(linkedChannel)) {
                    channel->nextChannel = 0;
                }
            }
            linkedChannel = channel->previousChannel;
            if (linkedChannel != 0) {
                if (linkedChannel->state != 3) {
                    channel->state = 3;
                    return;
                }
                if (!sndActivateStreamChannel(linkedChannel)) {
                    channel->previousChannel = 0;
                }
            }
            if (!sndActivateStreamChannel(channel)) {
                if (channel->nextChannel != 0) {
                    channel->nextChannel->previousChannel = 0;
                }
                if (channel->previousChannel != 0) {
                    channel->previousChannel->nextChannel = 0;
                }
            }
            break;
        case 4:
            sndStreamARAMUpdate(channel->musyxHandle, channel->refillHalf ? 0 : channel->bufferSamples >> 1,
                         channel->bufferSamples >> 1, 0, 0);
            break;
        }
    } else {
        if (channel->state == 4) {
            sndStreamDeactivate(channel->musyxHandle);
        }
        DVDClose(&channel->dvdFile);
        channel->state = 0;
        if (channel->nextChannel != 0) {
            channel->nextChannel->previousChannel = 0;
        }
        if (channel->previousChannel != 0) {
            channel->previousChannel->nextChannel = 0;
        }
    }
}

/* NON_MATCHING: sndStreamBufferUpdateCallback - The expanded stop path keeps a record pointer instead of reloading the table base after calls; unsigned-index and inline probes retain the difference. */
u32 sndStreamBufferUpdateCallback(u32 firstBuffer, u32 firstLength, u32 secondBuffer, u32 secondLength, sndStreamChannel *channel)
{
    s32 status = DVDGetCommandBlockStatus(&channel->dvdFile);
    if (status != 0 && status != 1 && status != 2) {
        u32 id = channel->id;
        sndLockStreams();
        sndStopStreamPairId(id);
        sndUnlockStreams();
        return 0;
    }
    if (channel->stopRequested != 0) {
        sndCloseStreamChannel(channel);
        return 0;
    }
    if (firstLength + secondLength < (channel->bufferSamples >> 1)) {
        return 0;
    }
    sndStreamRefillHalfBuffer(channel);
    return channel->bufferSamples >> 1;
}

void sndStreamRefillHalfBuffer(sndStreamChannel *channel)
{
    u32 length = channel->bufferBytes >> 1;
    u8 *buffer = channel->refillHalf ? channel->buffer + (channel->bufferBytes >> 1) : channel->buffer;
    if (channel->readOffset + (u32)length > channel->dataBytes) {
        if (channel->dataBytes > channel->readOffset) {
            length = channel->dataBytes - channel->readOffset;
            memset(buffer + length, 0, (channel->bufferBytes >> 1) - length);
        } else {
            memset(buffer, 0, channel->bufferBytes >> 1);
            sndStreamARAMUpdate(channel->musyxHandle, channel->refillHalf ? channel->bufferSamples >> 1 : 0,
                         channel->bufferSamples >> 1, 0, 0);
            length = 0;
        }
    }
    if (length != 0) {
        if (DVDGetCommandBlockStatus(&channel->dvdFile) == 0) {
            DVDReadAsyncPrio(&channel->dvdFile, buffer, length,
                             channel->descriptor->dataOffset + channel->readOffset, sndStreamDvdReadCallback, 2);
            channel->readPending = 1;
            channel->readOffset += length;
        }
    } else if (channel->dataRemaining != 0) {
        channel->dataRemaining = 0;
    } else {
        sndCloseStreamChannel(channel);
    }
    channel->refillHalf ^= 1;
}

u32 audioStreamStartStereoPair(sndDspDescriptor *left, sndDspDescriptor *right, u8 volume)
{
    sndStreamChannel *rightChannel;
    sndStreamChannel *leftChannel;
    u32 id;
    sndDspDescriptor *rightDesc;
    u32 lengths[2];
    s32 status = DVDGetDriveStatus();
    rightDesc = right;
    if (status != 0 && status != 1) {
        return -1;
    }
    sndLockStreams();
    id = sndAllocStreamChannel(&leftChannel);
    if (id != (u32)-1) {
        if (sndAllocStreamChannel(&rightChannel) != (u32)-1) {
            leftChannel->nextChannel = rightChannel;
            rightChannel->previousChannel = leftChannel;
            lengths[1] = sndInitStreamChannel(leftChannel, left, volume, 0);
            lengths[0] = sndInitStreamChannel(rightChannel, rightDesc, volume, 0x7F);
            sndUnlockStreams();
            DVDOpen(leftChannel->descriptor->path, &leftChannel->dvdFile);
            DVDOpen(rightChannel->descriptor->path, &rightChannel->dvdFile);
            DVDReadAsyncPrio(&leftChannel->dvdFile, leftChannel->buffer, lengths[1], leftChannel->descriptor->dataOffset, sndStreamDvdReadCallback, 2);
            DVDReadAsyncPrio(&rightChannel->dvdFile, rightChannel->buffer, lengths[0], rightChannel->descriptor->dataOffset, sndStreamDvdReadCallback, 2);
            return id;
        }
        leftChannel->state = 0;
        id = -1;
    }
    sndUnlockStreams();
    return id;
}

u32 sndInitStreamChannel(sndStreamChannel *channel, sndDspDescriptor *desc, u8 volume, u8 pan)
{
    u32 length;
    u32 half;
    channel->descriptor = desc;
    channel->volume = volume;
    channel->pan = pan;
    channel->dataRemaining = 1;
    channel->stopRequested = 0;
    channel->closePending = 0;
    channel->readPending = 1;
    channel->refillHalf = 1;
    channel->bufferBytes = 0x6280;
    channel->bufferSamples = (channel->bufferBytes >> 3) * 14;
    if (channel->bufferBytes > 0x6280) {
        channel->bufferBytes = 0x6280;
    }
    channel->readOffset = half = channel->bufferBytes >> 1;
    channel->dataBytes = channel->descriptor->dataBytes;
    if (channel->dataBytes < half) {
        length = channel->dataBytes;
        memset(channel->buffer + channel->dataBytes, 0, half - channel->dataBytes);
    } else {
        length = half;
    }
    channel->state = 2;
    sndStreamMixParameterEx(channel->musyxHandle, channel->volume, channel->pan, 0, 0, 0);
    return length;
}

/* NON_MATCHING: sndAllocStreamChannel - Free-slot and duplicate-ID search registers differ after separate-search and nested break-loop probes. */
u32 sndAllocStreamChannel(sndStreamChannel **outChannel)
{
    sndStreamChannel *channel = sndStreamState.channels;
    u32 i, id;
    for (i = 0; i < 4; i++, channel++) {
        if (channel->state == 0) {
            do {
                id = sndStreamState.nextChannelId++;
                if (id == (u32)-1) {
                    id = sndStreamState.nextChannelId++;
                }
                {
                    u32 j;
                    sndStreamChannel *candidate = sndStreamState.channels;
                    for (j = 0; j < 4; j++, candidate++) {
                        if (candidate->state != 0 && id == candidate->id) {
                            break;
                        }
                    }
                    if (j == 4) {
                        break;
                    }
                }
            } while (1);
            channel = &sndStreamState.channels[i];
            channel->state = 1;
            channel->id = id;
            channel->nextChannel = 0;
            channel->previousChannel = 0;
            *outChannel = channel;
            return id;
        }
    }
    return -1;
}

BOOL sndIsBankLoaderIdle(void)
{
    return sndLoadingBank == 0;
}

void sndLoadBankAsync(const char *path)
{
    soundLoadBankAsync(path, 0);
}

void sndWaitForBankLoad(void)
{
    sndWaitBankLoadInternal();
}

void sndFadeOutCurrent(s16 time)
{
    u32 id = sndCurrentStreamHandle;
    if (id != 0) {
        if (id == 0x10 || id == 0x11) {
            sndStreamFadeFrames = 0x20;
            sndFadingStreamPairIndex = id - 0x10;
        } else {
            sndSetSeqVolumeFade(id, -127, time);
            if (id == 1) {
                sndCurrentMusicQueue.queue.count = 0;
            }
        }
    }
    sndCurrentStreamHandle = 0;
}

/* NON_MATCHING: sndStartCurrentPreparedStream - Playback descriptor and handle-table registers and the final store schedule differ after local-pointer and register probes. */
void sndStartCurrentPreparedStream(void)
{
    u32 id = sndCurrentStreamHandle;
    if (id == 0x10 || id == 0x11) {
        u32 i = id - 0x10;
        if (sndStreamPairHandles[i] == (u32)-1) {
            sndDspDescriptor *streamDesc = sndDspPairs.descriptors[i];
            if (streamDesc->path != 0) {
                sndStreamPairHandles[i] = audioStreamStartStereoPair(streamDesc, streamDesc + 1, 0x78);
                sndStreamFadeFrames = 0;
                streamDesc->path = 0;
            }
        }
    }
}

void sndPrepareCurrentStreamFile(u32 mode, const char *path)
{
    char buffer[0x40];
    strcpy(buffer, sndDirectoryPrefix);
    strcat(buffer, path);
    if (mode == 0) {
        sndCurrentStreamHandle = sndPrepareDspStreamPair(1, 2, 0x5622, 2, 0, 0, 0, buffer, 0x4000);
    } else if (mode == 1) {
        sndCurrentStreamHandle = sndPrepareDspStreamPair(1, 2, 0xAC44, 2, 0, 0, 0, buffer, 0x100000);
    }
}

void sndStopSound(u32 id)
{
    sndStopHandle(id);
}

u32 sndPlaySequenceDefaultPriority(s8 bank, s8 sequence)
{
    return sndPlaySequence(15, bank, sequence);
}

/* NON_MATCHING: sndIsHandleActive - Active-state temporaries, loop registers and branch merging differ after unsigned-index and pointer/register probes. */
BOOL sndIsHandleActive(u32 id)
{
    u32 i;
    if (id == 1) {
        return sndCurrentMusicSequence != (u32)-1;
    }
    if ((id & 0xFFFE) == 0x10) {
        u32 stream = sndStreamPairHandles[id - 0x10];
        BOOL active = stream != (u32)-1;
        if (active) {
            active = 0;
            sndLockStreams();
            i = sndFindStreamChannel(stream);
            if (i != (u32)-1) {
                sndStreamChannel *channel = &sndStreamState.channels[i];
                if (channel->state != 0 && channel->dataRemaining != 0) {
                    active = 1;
                }
            }
            sndUnlockStreams();
            return active != 0;
        }
        return active;
    }
    if (id >= 0x100) {
        sndSequenceSlot *sequenceSlot = sndSequenceState.slots;
        for (i = 0; i < 6; i++, sequenceSlot++) {
                if (id - 0x100 == sequenceSlot->handle) {
                return sndSeqGetValid(sequenceSlot->handle);
            }
        }
    }
    return 0;
}

/* NON_MATCHING: sndApplyStoredSeqVolumes - The sequence-table initialization retains an extra pointer move after register and array-versus-struct probes. */
void sndApplyStoredSeqVolumes(void)
{
    s32 i;
    register sndSequenceSlot *sequenceSlot;
    if (sndCurrentMusicSequence != (u32)-1) {
        sndSeqVolume((sndBankState.banks[sndCurrentMusicBank].volume * 127) / 128,
                     500, sndCurrentMusicSequence, 0);
    }
    sequenceSlot = sndSequenceState.slots;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (sequenceSlot->handle != (u32)-1) {
            sndSeqVolume((sequenceSlot->volume * 127) / 128, 500, sequenceSlot->handle, 0);
        }
    }
}

/* NON_MATCHING: sndScaleAllSequenceVolumes - Sequence-table pointer initialization and loop registers differ after register and array-versus-struct probes. */
void sndScaleAllSequenceVolumes(s8 volume)
{
    s32 scale = (volume + 128) / 2;
    s32 i;
    register sndSequenceSlot *sequenceSlot;
    if (sndCurrentMusicSequence != (u32)-1) {
        sndSeqVolume((scale * sndBankState.banks[sndCurrentMusicBank].volume) / 128,
                     500, sndCurrentMusicSequence, 0);
    }
    sequenceSlot = sndSequenceState.slots;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (sequenceSlot->handle != (u32)-1) {
            sndSeqVolume((scale * sequenceSlot->volume) / 128, 500, sequenceSlot->handle, 0);
        }
    }
}

void sndSetHandleVolume(u32 id, s8 volume)
{
    if (id != 0) {
        sndSetSeqVolumeFade(id, (s8)(volume > -127 ? (s32)volume : -126), 0);
    }
}

void sndFadeOutHandle(u32 id, s16 time)
{
    if (id != 0) {
        if (id == 0x10 || id == 0x11) {
            sndStreamFadeFrames = 0x20;
            sndFadingStreamPairIndex = id - 0x10;
        } else {
            sndSetSeqVolumeFade(id, -127, time);
            if (id == 1) {
                sndCurrentMusicQueue.queue.count = 0;
            }
        }
    }
}

void sndFadeOutHandleDefault(u32 id)
{
    if (id != 0) {
        if (id == 0x10 || id == 0x11) {
            sndStreamFadeFrames = 0x20;
            sndFadingStreamPairIndex = id - 0x10;
        } else {
            sndSetSeqVolumeFade(id, -127, 1000);
            if (id == 1) {
                sndCurrentMusicQueue.queue.count = 0;
            }
        }
    }
}

/* NON_MATCHING: sndSetSeqVolumeFade - Indexed sequence updates now have the reference flow but loop-pointer registers differ after pointer and indexed-loop probes. */
void sndSetSeqVolumeFade(u32 id, s8 volume, s16 time)
{
    s32 scale = (volume + 128) / 2;
    u8 stop = volume <= -127;
    s32 i;
    if (time > 500) {
        time = 500;
    }
    if (id == 1) {
        sndSeqVolume((scale * sndBankState.banks[sndCurrentMusicBank].volume) / 128,
                     (u16)time, sndCurrentMusicSequence, stop);
    } else if (id >= 0x100) {
        sndSequenceSlot *sequenceSlot = sndSequenceState.slots;
        for (i = 0; i < 6; i++, sequenceSlot++) {
            if (id - 0x100 == sequenceSlot->handle) {
                if (sndSequenceState.slots[i].handle != sndCurrentMusicSequence) {
                    sndSequenceState.slots[i].volume =
                        (scale * sndBankState.banks[sndSequenceState.slots[i].bankIndex].volume) / 128;
                    sndSeqVolume(sndSequenceState.slots[i].volume, (u16)time, id - 0x100, stop);
                }
                if (stop == 1) {
                    sndSequenceState.slots[i].evictionAge = 10000;
                }
                break;
            }
        }
    }
}

static inline void sndResumeMusicInternal(void)
{
    if (sndCurrentMusicSequence != (u32)-1) {
        if (sndPausedMusicSequence != (u32)-1) {
            sndSeqStop(sndPausedMusicSequence);
            sndPausedMusicSequence = -1;
        }
    } else if (sndPausedMusicSequence != (u32)-1) {
        sndSeqContinue(sndPausedMusicSequence);
        memCopy(&sndCurrentMusicQueue, &sndPausedMusicQueue, 0x28);
        sndCurrentMusicBank = sndPausedMusicBank;
        sndCurrentMusicSequence = sndPausedMusicSequence;
        sndSeqVolume(sndBankState.banks[sndCurrentMusicBank].volume, 500, sndCurrentMusicSequence, 0);
        sndPausedMusicSequence = -1;
    }
}

/* NON_MATCHING: sndResumePausedMusic - The pooled BSS member offsets differ; tentative, initialized-zero, explicit-section and pooling probes did not recover the reference order. */
void sndResumePausedMusic(void)
{
    sndResumeMusicInternal();
}

void sndPauseCurrentMusic(void)
{
    if (sndCurrentMusicSequence != (u32)-1) {
        sndSeqVolume(0, 500, sndCurrentMusicSequence, 2);
        sndSeqPause(sndCurrentMusicSequence);
        memCopy(&sndPausedMusicQueue, &sndCurrentMusicQueue, 0x28);
        sndPausedMusicSequence = sndCurrentMusicSequence;
        sndPausedMusicBank = sndCurrentMusicBank;
        sndCurrentMusicQueue.queue.count = 0;
        sndCurrentMusicSequence = -1;
    }
}

/* NON_MATCHING: sndResumePausedSequences - Sequence-loop registers agree after a permuter-guided declaration reorder; four pooled BSS offsets still differ. */
void sndResumePausedSequences(void)
{
    sndSequenceSlot *sequenceSlot;
    s32 i;
    sndResumeMusicInternal();
    sequenceSlot = sndSequenceState.slots;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (sequenceSlot->paused != 0 && sequenceSlot->handle != (u32)-1) {
            sndSeqContinue(sequenceSlot->handle);
            sequenceSlot->paused = 0;
        }
    }
}

/* NON_MATCHING: sndPauseAllActiveSeqs - Sequence pointer and loop counter registers differ after pointer declaration and register probes. */
void sndPauseAllActiveSeqs(void)
{
    s32 i;
    sndSequenceSlot *sequenceSlot = sndSequenceState.slots;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (sequenceSlot->handle != (u32)-1) {
            sndSeqPause(sequenceSlot->handle);
            sequenceSlot->paused = 1;
        }
    }
}

void sndStopMusicIfBank(s32 bank)
{
    if (bank == sndCurrentMusicBank) {
        sndStopHandle(1);
    }
}

/* NON_MATCHING: sndStopHandle - Expanded stream-stop pointer reuse and pooled BSS offsets differ after unsigned-index, saved-handle and inline probes. */
void sndStopHandle(u32 id)
{
    s32 i;
    if (id == 1) {
        if (sndCurrentMusicSequence != (u32)-1) {
            sndSeqVolume(0, 500, sndCurrentMusicSequence, 1);
            sndCurrentMusicSequence = -1;
        }
        sndCurrentMusicQueue.queue.count = 0;
        sndPendingMusicQueue.count = 0;
    } else if ((id & 0xFFFE) == 0x10) {
        u32 index = id - 0x10;
        u32 stream = sndStreamPairHandles[index];
        if (stream != (u32)-1) {
            sndLockStreams();
            sndStopStreamPairId(stream);
            sndUnlockStreams();
            sndStreamPairHandles[index] = -1;
            sndDspPairs.descriptors[index][0].path = 0;
        }
    } else if (id >= 0x100) {
        u32 seq = id - 0x100;
        sndSequenceSlot *sequenceSlot;
        if (seq != sndCurrentMusicSequence) {
            sndSeqVolume(0, 100, seq, 1);
        }
        sequenceSlot = sndSequenceState.slots;
        for (i = 0; i < 6; i++, sequenceSlot++) {
            if (sequenceSlot->handle == seq) {
                sequenceSlot->handle = -1;
                sequenceSlot->evictionAge = 10000;
                break;
            }
        }
    }
}

static inline void sndClearEffectSlots(void)
{
    s32 i;
    sndSequenceSlot *sequenceSlot = sndSequenceState.slots;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (sequenceSlot->handle != (u32)-1) {
            if (sequenceSlot->handle != sndCurrentMusicSequence) {
                sndSeqStop(sequenceSlot->handle);
            }
            sequenceSlot->handle = -1;
            sequenceSlot->evictionAge = 10000;
        }
    }
}

/* NON_MATCHING: sndStopEffectSequences - Sequence-table initialization omits the reference temporary move after pointer, array and inline probes. */
void sndStopEffectSequences(void)
{
    sndClearEffectSlots();
}

/* NON_MATCHING: sndStopEffectSequencesForTransition - Sequence-table initialization omits the reference temporary move after pointer, array and inline probes. */
void sndStopEffectSequencesForTransition(void)
{
    sndClearEffectSlots();
}

/* NON_MATCHING: sndStopAllSequencesAndStreams - Stream-stop registers and pooled BSS offsets differ after a timed permuter run and three local-variable probes. */
void sndStopAllSequencesAndStreams(void)
{
    sndStreamChannel *channel;
    s32 i;
    sndSequenceSlot *sequenceSlot;
    if (lbl_803474E0 != 0) {
        if (sndCurrentMusicSequence != (u32)-1) {
            sndSeqStop(sndCurrentMusicSequence);
            sndCurrentMusicSequence = -1;
        }
        sndCurrentMusicQueue.queue.count = 0;
        sndPendingMusicQueue.count = 0;
        sequenceSlot = sndSequenceState.slots;
        for (i = 0; i < 6; i++, sequenceSlot++) {
            if (sequenceSlot->handle != (u32)-1) {
                sndSeqStop(sequenceSlot->handle);
                sequenceSlot->handle = -1;
            }
            sequenceSlot->evictionAge = 10000;
        }
        for (i = 0; i < 2; i++) {
            s32 stream = sndStreamPairHandles[i];
            if (stream != (u32)-1) {
                sndLockStreams();
                {
                    u32 index = sndFindStreamChannel(stream);
                    if (index != (u32)-1) {
                        channel = &sndStreamState.channels[index];
                        sndStopStreamChannel(channel);
                        if (channel->nextChannel != 0) {
                            sndStopStreamChannel(channel->nextChannel);
                        }
                        if (channel->previousChannel != 0) {
                            sndStopStreamChannel(channel->previousChannel);
                        }
                    }
                }
                sndUnlockStreams();
                sndStreamPairHandles[i] = -1;
                sndDspPairs.descriptors[i][0].path = 0;
            }
        }
        sndSilence();
    }
}

u32 sndPlaySound(s32 priority, s8 bank, s8 sequence)
{
    return sndPlaySequence(priority, bank, sequence);
}

/* NON_MATCHING: sndPlaySequence - Pooled BSS offsets and effect-address calculation differ after a timed permuter run and explicit handle/address probes. */
u32 sndPlaySequence(s32 priority, s8 bank, s8 sequence)
{
    sndBank *bankRecord;
    sndSequenceSlot *sequenceSlot;
    sndSequenceSlot *selected;
    s32 offset;
    s32 i;
    s32 age;
    u32 handle;
    if (bank < 0 || sequence < 0) {
        return 0;
    }
    switch (sndBankRemapMode) {
    case 1:
        if (bank == 3) {
            bank = 9;
        }
        break;
    case 2:
        if (bank == 3) {
            bank = 9;
        } else if (bank == 7) {
            bank = 10;
        }
        break;
    }
    if (sndLastSequenceRequestKey == bank + (sequence << 4)) {
        return 0;
    }
    sndLastSequenceRequestKey = bank + (sequence << 4);
    bankRecord = &sndBankState.banks[bank];
    if (bankRecord->loadOrder < 0) {
        if (bankRecord->loadOrder < -5) {
            return 0;
        }
        soundLoadBankAsync(bankRecord->path, 0);
        sndWaitBankLoadInternal();
        if (bankRecord->loadOrder < 0) {
            return 0;
        }
    }
    if ((s32)bankRecord->loadFlags != 3) {
        sndWaitBankLoadInternal();
    }
    if (bankRecord->loadOrder < 0) {
        return 0;
    }
    sndAuxCallbackUpdateSettingsReverbHI(sndStreamState.reverbWork);
    offset = ((u16 *)bankRecord->infoData)[sequence + 3] * 4;
    if (offset < 0x100) {
        return 0;
    }
    sequenceSlot = sndSequenceState.slots;
    age = -10000;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (age < ++sequenceSlot->evictionAge) {
            age = sequenceSlot->evictionAge;
            selected = sequenceSlot;
        }
    }
    if (selected->handle != (u32)-1 && selected->handle != sndCurrentMusicSequence) {
        sndSeqStop(selected->handle);
    }
    selected->paused = 0;
    handle = sndSeqPlayEx(bankRecord->groupId, bankRecord->firstSongId + sequence, bankRecord->infoData + offset, 0, 0);
    selected->handle = handle;
    if (handle == (u32)-1) {
        return 0;
    }
    selected->volume = bankRecord->volume;
    sndSeqVolume(selected->volume, 0, selected->handle, 0);
    selected->bankIndex = bank;
    selected->evictionAge = priority <= 0 ? 0 : 5000 - priority * 100;
    return selected->handle + 0x100;
}

#ifdef __MWERKS__
typedef struct sndVaList {
    u8 gpr;
    u8 fpr;
    u8 reserved[2];
    void *input_arg_area;
    void *reg_save_area;
} sndVaList[1];
extern void *__va_arg(sndVaList, s32);
#define UNK_VA_START(ap, last) __builtin_va_info(&ap)
#define UNK_VA_ARG(ap) (*(s32 *)__va_arg(ap, 1))
#define UNK_VA_END(ap) ((void)0)
#else
#include <stdarg.h>
typedef va_list sndVaList;
#define UNK_VA_START(ap, last) va_start(ap, last)
#define UNK_VA_ARG(ap) va_arg(ap, s32)
#define UNK_VA_END(ap) va_end(ap)
#endif

static inline s32 sndSubmitMusicQueue(sndMusicQueue *queueRequest)
{
    if (queueRequest->count == sndCurrentMusicQueue.queue.count &&
        memEqual(queueRequest->bankSequencePairs, sndCurrentMusicQueue.queue.bankSequencePairs, queueRequest->count * 2)) {
        sndPendingMusicQueue.count = 0;
        return 1;
    }
    if (sndCurrentMusicSequence != (u32)-1) {
        if (queueRequest->count > 1) {
            sndSeqStop(sndCurrentMusicSequence);
            sndCurrentMusicSequence = -1;
        } else {
            sndSeqVolume(0, 500, sndCurrentMusicSequence, 1);
        }
        sndCurrentMusicQueue.queue.count = 0;
    }
    memCopy(&sndPendingMusicQueue, queueRequest, 0x28);
    return 1;
}

s32 sndQueueMusicSequences(s32 unused, s32 count, s32 bank, s32 sequence, ...)
{
    sndMusicQueue command2;
    sndMusicQueue command1;
    sndVaList args;
    s32 i;
    if (count == 1) {
        memset(&command1, 0, 0x28);
        command1.count = 1;
        command1.cursor = 0;
        command1.bankSequencePairs[0] = bank;
        command1.bankSequencePairs[1] = sequence;
        return sndSubmitMusicQueue(&command1);
    } else {
        memset(&command2, 0, 0x28);
        command2.count = count;
        command2.cursor = (u32)(s32)(s8)bank >> 31;
        command2.bankSequencePairs[0] = bank;
        command2.bankSequencePairs[1] = sequence;
        UNK_VA_START(args, sequence);
        for (i = 1; i < count; i++) {
            command2.bankSequencePairs[i * 2] = UNK_VA_ARG(args);
            command2.bankSequencePairs[i * 2 + 1] = UNK_VA_ARG(args);
        }
        UNK_VA_END(args);
        return sndSubmitMusicQueue(&command2);
    }
}

s32 sndQueueMusicSequence(s32 unused, s32 bank, s32 sequence)
{
    sndMusicQueue command;
    memset(&command, 0, 0x28);
    command.count = 1;
    command.cursor = 0;
    command.bankSequencePairs[0] = bank;
    command.bankSequencePairs[1] = sequence;
    return sndSubmitMusicQueue(&command);
}

/* NON_MATCHING: sndUpdate - Update-loop temporaries, expanded stream-stop reloads and pooled BSS addressing differ after unsigned-index, saved-handle and inline probes. */
void sndUpdate(void)
{
    sndMusicQueue *command = &sndCurrentMusicQueue.queue;
    sndBank *bankRecord;
    sndSequenceSlot *sequenceSlot;
    s32 sequence;
    s32 offset;
    s32 i;
    sndPollBankLoad();
    if (sndCurrentMusicSequence != (u32)-1 && !sndSeqGetValid(sndCurrentMusicSequence)) {
        sndSeqStop(sndCurrentMusicSequence);
        sndCurrentMusicSequence = -1;
    }
    if (sndCurrentMusicSequence == (u32)-1) {
        if (sndPendingMusicQueue.count > 0) {
            memCopy(command, &sndPendingMusicQueue, 0x28);
            sndPendingMusicQueue.count = 0;
        }
        if (command->count > 0 && command->cursor < command->count) {
            sndCurrentMusicBank = command->bankSequencePairs[command->cursor * 2];
            bankRecord = &sndBankState.banks[sndCurrentMusicBank];
            if (bankRecord->loadOrder < 0) {
                if (bankRecord->loadOrder < -5) {
                    command->count = 0;
                    return;
                }
                soundLoadBankAsync(bankRecord->path, 0);
                sndWaitBankLoadInternal();
                if (bankRecord->loadOrder < 0) {
                    return;
                }
            }
            if ((s32)bankRecord->loadFlags != 3) {
                sndWaitBankLoadInternal();
            }
            if (bankRecord->loadOrder < 0) {
                return;
            }
            sndAuxCallbackUpdateSettingsReverbHI(sndStreamState.reverbWork);
            sequence = command->bankSequencePairs[command->cursor * 2 + 1];
            offset = ((u16 *)bankRecord->infoData)[sequence + 3] * 4;
            if (offset < 0x100) {
                command->count = 0;
                return;
            }
            sndCurrentMusicSequence = sndSeqPlayEx(bankRecord->groupId, bankRecord->firstSongId + sequence, bankRecord->infoData + offset, 0, 0);
            if (sndCurrentMusicSequence != (u32)-1) {
                sndSeqVolume(bankRecord->volume, 0, sndCurrentMusicSequence, 0);
                if (++command->cursor >= command->count) {
                    command->cursor = command->count == 1 ? 0 : 1;
                }
            }
        }
    }
    sequenceSlot = sndSequenceState.slots;
    for (i = 0; i < 6; i++, sequenceSlot++) {
        if (sequenceSlot->paused == 0 && sequenceSlot->handle != (u32)-1 && !sndSeqGetValid(sequenceSlot->handle)) {
            if (sequenceSlot->handle != sndCurrentMusicSequence) {
                sndSeqStop(sequenceSlot->handle);
            }
            sequenceSlot->handle = -1;
            sequenceSlot->evictionAge = 10000;
        }
    }
    sndLastSequenceRequestKey = 0;
    if (sndStreamFadeFrames > 0) {
        u32 id;
        s32 index;
        s32 volume;
        sndStreamFadeFrames--;
        id = sndStreamPairHandles[sndFadingStreamPairIndex];
        if (id == (u32)-1) {
            return;
        }
        volume = (u8)((sndStreamFadeFrames * 120) / 32);
        sndLockStreams();
        index = sndFindStreamChannel(id);
        if (index != -1) {
            sndStreamChannel *stream = &sndStreamState.channels[index];
            sndStreamChannel *other;
            if (stream->state != 0 && stream->stopRequested == 0) {
                sndStreamMixParameterEx(stream->musyxHandle, volume, stream->pan, 0, 0, 0);
            }
            other = stream->nextChannel;
            if (other != 0 && other->state != 0 && other->stopRequested == 0) {
                sndStreamMixParameterEx(other->musyxHandle, volume, other->pan, 0, 0, 0);
            }
            other = stream->previousChannel;
            if (other != 0 && other->state != 0 && other->stopRequested == 0) {
                sndStreamMixParameterEx(other->musyxHandle, volume, other->pan, 0, 0, 0);
            }
        }
        sndUnlockStreams();
        if (sndStreamFadeFrames == 0) {
            s32 slot = sndFadingStreamPairIndex;
            id = sndStreamPairHandles[slot];
            sndLockStreams();
            sndStopStreamPairId(id);
            sndUnlockStreams();
            sndStreamPairHandles[slot] = -1;
            sndDspPairs.descriptors[slot][0].path = 0;
        }
    }
}

void fn_80218D80(void)
{
}

void sndLoadBankWithSamples(const char *path, void *data)
{
    soundLoadBankAsync(path, data);
    sndWaitBankLoadInternal();
}

u32 sndGetBank2MusicSequence(void)
{
    u32 id = -1;
    if (sndCurrentMusicBank == 2) {
        id = sndCurrentMusicSequence;
    }
    return id;
}

/* NON_MATCHING: sndTrimSceneAudio - Eviction and expanded stream-stop register allocation and pooled BSS offsets differ after pointer/index and inline probes. */
void sndTrimSceneAudio(void)
{
    u32 id;
    if (sndCurrentMusicQueue.queue.count == 0 && sndCurrentMusicSequence != (u32)-1) {
        sndSeqStop(sndCurrentMusicSequence);
        sndCurrentMusicSequence = -1;
    }
    while (sndLoadedGroupCount > 3) {
        if (sndPopLastLoadedGroup(0) <= 0) {
            break;
        }
    }
    id = sndStreamPairHandles[0];
    sndLockStreams();
    sndStopStreamPairId(id);
    sndUnlockStreams();
    sndStreamPairHandles[0] = -1;
    sndDspPairs.descriptors[0][0].path = 0;
    id = sndStreamPairHandles[1];
    sndLockStreams();
    sndStopStreamPairId(id);
    sndUnlockStreams();
    sndStreamPairHandles[1] = -1;
    sndDspPairs.descriptors[1][0].path = 0;
}

void sndUnloadBankAndLaterGroups(s32 bank)
{
    if (sndBankState.banks[bank].loadOrder >= 0) {
        do {
        } while (sndPopLastLoadedGroup(1) != bank);
    }
}

void sndLoadBank(const char *path)
{
    soundLoadBankAsync(path, 0);
    sndWaitBankLoadInternal();
}

/* NON_MATCHING: soundLoadBankAsync - Filename-loop unrolling, ASCII-fold control flow and bank/DVD temporaries differ after byte-width, buffer-order and pointer probes. */
void soundLoadBankAsync(const char *path, void *samples)
{
    char name[0x40];
    char info[0x40];
    char sample[0x40];
    char *nameEnd = name;
    sndBank *bankRecord;
    sndDvdFile *dvd;
    void *buffer;
    s32 index;
    s32 i;
    u32 size;
    for (i = 0; i < 0x3F; i++) {
        s32 character = (u8)*path;
        if (character == '.' || (s8)character == 0) {
            break;
        }
        *nameEnd++ = character;
        path++;
    }
    *nameEnd = 0;
    index = sndBankSlotFromPath(name);
    if (index == 3 || (index == 7 && sndBankRemapMode == 2)) {
        sndBankRemapMode = 0;
    } else if (index == 9) {
        sndBankRemapMode = 1;
    } else if (index == 10) {
        sndBankRemapMode = 2;
    } else if (index == 11) {
        sndBankRemapMode = 2;
        index = 9;
    }
    sndWaitBankLoadInternal();
    if (sndCurrentMusicQueue.queue.count == 0 && sndCurrentMusicSequence != (u32)-1) {
        sndSeqStop(sndCurrentMusicSequence);
        sndCurrentMusicSequence = -1;
    }
    bankRecord = &sndBankState.banks[index];
    if (bankRecord->loadOrder >= 0) {
        const char *requestedName = name;
        const char *loadedName = bankRecord->path;
        s32 different = 0;
        while (*requestedName != 0) {
            s32 requestedCharacter = *requestedName;
            s32 loadedCharacter = *loadedName;
            if (loadedCharacter >= 'a' && loadedCharacter <= 'z') {
                loadedCharacter -= 0x20;
            }
            if (requestedCharacter >= 'a' && requestedCharacter <= 'z') {
                requestedCharacter -= 0x20;
            }
            if (requestedCharacter != loadedCharacter) {
                different = -1;
                break;
            }
            requestedName++;
            loadedName++;
        }
        if (different == 0) {
            if (samples != 0) {
                memFree(samples);
            }
            return;
        }
        do {
            sndPopLastLoadedGroup(1);
        } while (bankRecord->loadOrder >= 0);
    }
    sndLoadingBank = bankRecord;
    strcpy(bankRecord->path, name);
    bankRecord->loadFlags = samples != 0 ? 2 : 0;
    dvd = &sndSequenceState.infoDvdFile;
    buffer = 0;
    sprintf(info, sndBankPathFormat, name, sndBankInfoExtension);
    if (DVDOpen(info, dvd) && dvd->length != 0) {
        size = (dvd->length + 0x1F) & ~0x1F;
        buffer = OSAllocFromHeapClear(mainSoundGroupHeap, size);
        if (buffer != 0 && !DVDReadAsyncPrio(dvd, buffer, size, 0, sndBankInfoReadCallback, 2)) {
            /* [V] The failed submission clears the pointer without freeing it. */
            buffer = 0;
        }
    }
    bankRecord->infoData = buffer;
    if (samples != 0) {
        buffer = samples;
    } else {
        dvd = &sndSequenceState.samplesDvdFile;
        buffer = 0;
        sprintf(sample, sndBankPathFormat, name, sndBankSamplesExtension);
        if (DVDOpen(sample, dvd) && dvd->length != 0) {
            size = (dvd->length + 0x1F) & ~0x1F;
            buffer = fn_801E1C7C(size);
            if (buffer != 0 && !DVDReadAsyncPrio(dvd, buffer, size, 0, sndBankSamplesReadCallback, 2)) {
                buffer = 0;
            }
        }
    }
    bankRecord->sampleData = buffer;
    if (sndLoadingBank->loadOrder > -2) {
        sndLoadingBank->loadOrder = -2;
    } else {
        sndLoadingBank->loadOrder--;
    }
    if (bankRecord->infoData == 0 || bankRecord->sampleData == 0) {
        sndLoadingBank = 0;
        if (bankRecord->infoData != 0) {
            DVDCancel(&sndSequenceState.infoDvdFile);
            OSFreeToHeap(mainSoundGroupHeap, bankRecord->infoData);
        }
        if (bankRecord->sampleData != 0) {
            DVDCancel(&sndSequenceState.samplesDvdFile);
            memFree(bankRecord->sampleData);
        }
    }
}

/* NON_MATCHING: sndPopLastLoadedGroup - Bounded permuter and declaration-order probes match the registers; three pooled BSS offsets require global definition reordering outside this body's scope. */
s32 sndPopLastLoadedGroup(s32 force)
{
    sndBank *bankRecord = sndBankState.banks;
    s32 i;
    sndLoadedGroupCount--;
    for (i = 0; i < 11; i++, bankRecord++) {
        if (bankRecord->loadOrder == sndLoadedGroupCount) {
            if (sndCurrentMusicSequence != (u32)-1 && sndCurrentMusicBank == i) {
                if (force == 0) {
                    sndLoadedGroupCount++;
                    return -1;
                }
                sndSeqStop(sndCurrentMusicSequence);
                sndCurrentMusicSequence = -1;
                sndCurrentMusicQueue.queue.count = 0;
            }
            if (sndPausedMusicSequence != (u32)-1 && sndPausedMusicBank == i) {
                if (force == 0) {
                    sndLoadedGroupCount++;
                    return -1;
                }
                sndSeqStop(sndPausedMusicSequence);
                sndPausedMusicSequence = -1;
            }
            {
                sndSequenceSlot *sequenceSlot = sndSequenceState.slots;
                s32 j;
                for (j = 0; j < 6; j++, sequenceSlot++) {
                    if (sequenceSlot->bankIndex == i) {
                        if (sequenceSlot->handle != sndCurrentMusicSequence) {
                            sndSeqStop(sequenceSlot->handle);
                        }
                        sequenceSlot->handle = -1;
                        sequenceSlot->evictionAge = 10000;
                    }
                }
            }
            sndPopGroup();
            OSFreeToHeap(mainSoundGroupHeap, bankRecord->infoData);
            bankRecord->loadOrder = -1;
            return i;
        }
    }
    return -1;
}

/* NON_MATCHING: sndBankSlotFromPath - Bounded permuter and temporary-width probes leave an extra zero-extension in the C-name case; the temporary is always 10 or 11. */
s32 sndBankSlotFromPath(const char *path)
{
    s32 index = 0;
    const char *name = path;
    u8 volume = 127;
    while (*path != 0) {
        if (*path++ == '/') {
            name = path;
        }
    }
    switch (*name) {
    case 't':
        index = 0;
        break;
    case 'S':
    case 's':
        if (name[1] == '1') {
            index = 1;
            volume = 120;
        } else {
            index = 9;
        }
        break;
    case 'M':
    case 'm':
        if (name[1] == '5') {
            index = 5;
        } else if (name[2] >= '2' && name[2] <= '4') {
            index = name[2] - '0';
            volume = 100;
        }
        break;
    case 'E':
    case 'e':
        index = 6;
        break;
    case 'C':
    case 'c': {
        u16 value = 10 + (name[2] == '0');
        index = value;
        break;
    }
    case 'B':
    case 'b':
        index = 7;
        break;
    case 'F':
    case 'f':
        index = name[1] == '3' ? 3 : 7;
        break;
    case 'K':
    case 'k':
        if (name[1] == '8') {
            index = 8;
        }
        break;
    }
    sndBankState.banks[index].volume = volume;
    return index;
}

void sndBankSamplesReadCallback(s32 result, sndDvdFile *dvd)
{
    DVDClose(dvd);
    if (sndLoadingBank != 0) {
        sndLoadingBank->loadFlags |= result > 0 ? 2 : 0x12;
    }
}

void sndBankInfoReadCallback(s32 result, sndDvdFile *dvd)
{
    DVDClose(dvd);
    if (sndLoadingBank != 0) {
        sndLoadingBank->loadFlags |= result > 0 ? 1 : 0x11;
    }
}

#pragma dont_inline on
s32 sndPollBankLoad(void)
{
    u8 wordSize;
    sndBank *bankRecord = sndLoadingBank;
    u8 *info;
    u8 *projectData;
    u8 *pool;
    u8 *sampleDirectory;
    u32 offset;
    if (bankRecord == 0) {
        return 0;
    }
    if ((s32)(bankRecord->loadFlags & 3) != 3) {
        return 1;
    }
    wordSize = 4;
    if (bankRecord->loadFlags & 0x10) {
        /* [V] This error path uses the main audio heap, unlike normal bank free. */
        OSFreeToHeap(__OSCurrHeap, bankRecord->infoData);
        memFree(bankRecord->sampleData);
        sndLoadingBank = 0;
        return 0;
    }
    info = bankRecord->infoData;
    pool = info + ((u16 *)info)[0] * wordSize;
    projectData = info + ((u16 *)info)[1] * wordSize;
    sampleDirectory = info + ((u16 *)info)[2] * wordSize;
    bankRecord->groupId = (projectData[wordSize] << 8) + projectData[5];
    offset = *(u32 *)(projectData + 0x24);
    bankRecord->firstSongId = projectData[offset + 1] + (projectData[offset] << 8);
    sndPushGroup(projectData, bankRecord->groupId, bankRecord->sampleData, sampleDirectory, pool);
    memFree(bankRecord->sampleData);
    bankRecord->loadOrder = sndLoadedGroupCount++;
    sndLoadingBank = 0;
    return 0;
}
#pragma dont_inline reset

/* NON_MATCHING: audioShutdown - The compiler reloads effect/stream/bank bases instead of retaining the common BSS base; pointer and pooling probes did not match. */
void audioShutdown(void)
{
    s32 i;
    sndStreamChannel *channel;
    sndBank *bankRecord;
    if (lbl_803474E0 != 0) {
        sndAuxCallbackShutdownReverbHI(sndStreamState.reverbWork);
        sndAuxCallbackShutdownChorus(sndStreamState.chorusWork);
        sndSetAuxProcessingCallbacks(0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0);
        sndStopAllSequencesAndStreams();
        channel = sndStreamState.channels;
        for (i = 0; (u32)i < 4; i++, channel++) {
            sndStreamFree(channel->musyxHandle);
            OSFreeToHeap(__OSCurrHeap, channel->buffer);
        }
        bankRecord = sndBankState.banks;
        for (i = 0; i < 11; i++, bankRecord++) {
            if (bankRecord->loadOrder >= 0) {
                sndPopGroup();
                OSFreeToHeap(mainSoundGroupHeap, bankRecord->infoData);
            }
        }
        sndQuit();
        lbl_803474E0 = 0;
    }
}

/* NON_MATCHING: soundSystemInit - Effect-pointer temporaries, initialization-loop scheduling and pooled BSS offsets differ after explicit callback constants, no-inline and pooling probes. */
void soundSystemInit(void)
{
    struct {
        void *(*allocate)(u32);
        void (*free)(void *);
    } callbacks;
    u8 *reverbWork = (u8 *)sndStreamState.reverbWork;
    u32 *chorusWork = sndStreamState.chorusWork;
    sndStreamChannel *channel;
    s32 i;
    callbacks.allocate = sndAllocHook;
    callbacks.free = sndFreeHook;
    ARInit(sndBankState.aramAllocationLengths, 0x20);
    ARQInit();
    AIInit(0);
    sndSetHooks(&callbacks);
    sndInit(0x40, 0x3C, 4, 1, 0, 0x800000);
    reverbWork[0x1C4] = 0;
    *(f32 *)(reverbWork + 0x1D0) = 3.5f;
    *(f32 *)(reverbWork + 0x1D8) = 0.0f;
    *(f32 *)(reverbWork + 0x1D4) = 0.5f;
    *(f32 *)(reverbWork + 0x1C8) = 0.5f;
    *(f32 *)(reverbWork + 0x1DC) = 0.0f;
    *(f32 *)(reverbWork + 0x1CC) = 0.8f;
    sndAuxCallbackPrepareReverbHI(reverbWork);
    chorusWork[0x90 / 4] = 15;
    chorusWork[0x94 / 4] = 0;
    chorusWork[0x98 / 4] = 500;
    sndAuxCallbackPrepareChorus(chorusWork);
    sndSetAuxProcessingCallbacks(0, (void *)sndAuxCallbackReverbHI, reverbWork, 0xFF,
                0, (void *)sndAuxCallbackChorus, chorusWork, 0xFF, 0);
    sndVolume(127, 0, 0xFF);
    channel = sndStreamState.channels;
    for (i = 0; (u32)i < 4; i++, channel++) {
        channel->state = 0;
        channel->buffer = OSAllocFromHeapClear(__OSCurrHeap, 0x6280);
        channel->bufferBytes = 0x6280;
        channel->bufferSamples = 0xAC60;
        channel->musyxHandle = sndStreamAllocEx(0xFF, channel->buffer, channel->bufferSamples, 0xAC44, 0,
                               0x40, 0, 0, 0, 0, 0x30001,
                               (void *)sndStreamBufferUpdateCallback, channel, 0);
    }
    sndStreamPairHandles[0] = -1;
    sndStreamState.nextChannelId = 0;
    sndStreamState.lockDepth = 0;
    sndStreamPairHandles[1] = -1;
    for (i = 0; i < 11; i++) {
        sndBankState.banks[i].loadOrder = -6;
    }
    sndStreamFadeFrames = 0;
    sndNextStreamPairIndex = 0;
    sndLoadedGroupCount = 0;
    sndLoadingBank = 0;
    sndCurrentMusicSequence = -1;
    sndPausedMusicSequence = -1;
    sndCurrentMusicQueue.queue.count = 0;
    sndPendingMusicQueue.count = 0;
    for (i = 0; i < 6; i++) {
        sndSequenceState.slots[i].handle = -1;
        sndSequenceState.slots[i].evictionAge = 10000;
    }
    sndLastSequenceRequestKey = 0;
    lbl_803474E0 = 1;
    soundLoadBankAsync(sndToneBankPath, 0);
    sndWaitBankLoadInternal();
}
