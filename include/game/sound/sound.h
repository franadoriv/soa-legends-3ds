#ifndef GAME_SOUND_SOUND_H
#define GAME_SOUND_SOUND_H

#include "types.h"

/* [V] Access widths, offsets and strides checked against this unit's assembly.
 * [I] These are partial driver records, not recovered historical type names. */
typedef struct sndDvdFile {
    u8 unk0[0x34];
    u32 length;
    u32 unk38;
} sndDvdFile;

typedef struct sndDspDescriptor {
    char *path;
    u16 sampleRate;
    u16 unk6;
    u32 dataOffset;
    u32 dataBytes;
    u8 adpcmCoefficients[0x20];
} sndDspDescriptor;

typedef struct sndStreamChannel sndStreamChannel;
struct sndStreamChannel {
    u8 state;
    u8 unk1[3];
    u32 id;
    sndStreamChannel *nextChannel;
    sndStreamChannel *previousChannel;
    sndDspDescriptor *descriptor;
    u8 volume;
    u8 pan;
    u8 unk16[2];
    sndDvdFile dvdFile;
    u32 musyxHandle;
    u32 readOffset;
    u32 dataBytes;
    u8 *buffer;
    u32 bufferBytes;
    u32 bufferSamples;
    u8 refillHalf;
    u8 unk6D[3];
    s32 dataRemaining;
    s32 stopRequested;
    s32 readPending;
    s32 closePending;
};

typedef struct sndSequenceSlot {
    u32 handle;
    s32 bankIndex;
    s32 evictionAge;
    s32 paused;
    u8 volume;
    u8 unk11[3];
} sndSequenceSlot;

typedef struct sndBank {
    u8 *infoData;
    void *sampleData;
    u32 groupId;
    u32 firstSongId;
    s32 loadOrder;
    char path[0x20];
    u32 loadFlags;
    u8 volume;
    u8 unk39[3];
} sndBank;

typedef struct sndMusicQueue {
    s32 cursor;
    s32 count;
    s8 bankSequencePairs[0x20];
} sndMusicQueue;

u32 sndPrepareDspStreamPair(u32, u32, u32, u32, u32, u32, u32, const char *, u32);
u32 sndPrepareDspStreamPairEx(u32, u32, u32, u32, u32, u32, const char *, u32);
u32 sndPrepareDspStream(u32, u32, u32, u32, u32, u32, const char *);
s32 fn_80215F8C(void);
void sndStartPreparedStream(u32);
void sndStreamDvdReadCallback(s32, sndDvdFile *);
u32 sndStreamBufferUpdateCallback(u32, u32, u32, u32, sndStreamChannel *);
void sndStreamRefillHalfBuffer(sndStreamChannel *);
u32 audioStreamStartStereoPair(sndDspDescriptor *, sndDspDescriptor *, u8);
u32 sndInitStreamChannel(sndStreamChannel *, sndDspDescriptor *, u8, u8);
u32 sndAllocStreamChannel(sndStreamChannel **);
BOOL sndIsBankLoaderIdle(void);
void sndLoadBankAsync(const char *);
void sndWaitForBankLoad(void);
void sndFadeOutCurrent(s16);
void sndStartCurrentPreparedStream(void);
void sndPrepareCurrentStreamFile(u32, const char *);
void sndStopSound(u32);
u32 sndPlaySequenceDefaultPriority(s8, s8);
BOOL sndIsHandleActive(u32);
void sndApplyStoredSeqVolumes(void);
void sndScaleAllSequenceVolumes(s8);
void sndSetHandleVolume(u32, s8);
void sndFadeOutHandle(u32, s16);
void sndFadeOutHandleDefault(u32);
void sndSetSeqVolumeFade(u32, s8, s16);
void sndResumePausedMusic(void);
void sndPauseCurrentMusic(void);
void sndResumePausedSequences(void);
void sndPauseAllActiveSeqs(void);
void sndStopMusicIfBank(s32);
void sndStopHandle(u32);
void sndStopEffectSequences(void);
void sndStopEffectSequencesForTransition(void);
void sndStopAllSequencesAndStreams(void);
u32 sndPlaySound(s32, s8, s8);
u32 sndPlaySequence(s32, s8, s8);
s32 sndQueueMusicSequences(s32, s32, s32, s32, ...);
s32 sndQueueMusicSequence(s32, s32, s32);
void sndUpdate(void);
void fn_80218D80(void);
void sndLoadBankWithSamples(const char *, void *);
u32 sndGetBank2MusicSequence(void);
void sndTrimSceneAudio(void);
void sndUnloadBankAndLaterGroups(s32);
void sndLoadBank(const char *);
void soundLoadBankAsync(const char *, void *);
s32 sndPopLastLoadedGroup(s32);
s32 sndBankSlotFromPath(const char *);
void sndBankSamplesReadCallback(s32, sndDvdFile *);
void sndBankInfoReadCallback(s32, sndDvdFile *);
s32 sndPollBankLoad(void);
void audioShutdown(void);
void soundSystemInit(void);

#endif
