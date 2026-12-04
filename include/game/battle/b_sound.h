#ifndef GAME_BATTLE_B_SOUND_H
#define GAME_BATTLE_B_SOUND_H

#include "game/battle/b_actor.h"

/* [V] Accessed fields and allocation extents checked in8003DEE0-80040044.
 * [I] Partial views; numeric mapping entries are code selectors, not assets. */
typedef struct bSoundStreamSlot {
    void *handle; s8 actorId, streamMode; s16 actionKind, actionSubtype; u8 unkA[6];
} bSoundStreamSlot;
typedef struct bSoundBattleContextView {
    u8 unk0[0x6C]; u32 battleFlags; s16 sequenceBankId; s8 pendingBankActorId; u8 unk73;
    u32 sampleBufferSizes[2]; void *sampleBuffers[2]; char samplePaths[2][32]; u8 unkC4[8];
    bSoundStreamSlot streamSlots[2];
} bSoundBattleContextView;
typedef struct bSoundSampleLoadWork {
    u32 flags; u8 unk4[4]; void *fileRequest; u8 unkC[0x20]; char path[0x40];
    char bankNames[2][16]; s16 bankIndex; u8 unk8E[0xE]; void *sampleBuffer; u8 unkA0[12];
} bSoundSampleLoadWork;
typedef struct bSoundActorSetupView { s16 actorKind, modelId; } bSoundActorSetupView;
typedef struct bSoundSpecialActionStreamMap { s16 streamIds[29]; } bSoundSpecialActionStreamMap;
typedef struct bSoundSequenceOverrides { u8 unk0[0x24]; s16 mode0SequenceIndex, mode4SequenceIndex, mode1SequenceIndex; } bSoundSequenceOverrides;
typedef struct bSoundSequenceOverrideEntry { u8 unk0[12]; bSoundSequenceOverrides *overrides; } bSoundSequenceOverrideEntry;

typedef char bSoundStreamSlotSizeCheck[sizeof(bSoundStreamSlot) == 16 ? 1 : -1];
typedef char bSoundBattleContextSizeCheck[sizeof(bSoundBattleContextView) == 0xEC ? 1 : -1];
typedef char bSoundSampleLoadSizeCheck[sizeof(bSoundSampleLoadWork) == 0xAC ? 1 : -1];

void bSoundQueueAlternatingStvBank(void);
void bSoundInstallPendingPrimaryBank(void);
void bSoundQueueDefaultBank(void);
void bSoundQueueCrewBanks(s8, s8);
void bSoundQueueCrewActionBanks(void);
void bSoundLoadSampleBanksTask(UnkTask *);
void soundBuildStvSampPath(char *);
s16 bSoundGetEventStvBankBase(void);
s16 bSoundGetActorStvBankBase(void);
s16 bSoundGetSpecialActionStreamId(s16);
void bSoundReleaseStoppedStreamTask(UnkTask *);
void bSoundStartActorSharedMotionStream(UnkTask *);
s32 bSoundBuildActorStreamName(char *, s16, s16, UnkTask *, s8);
s16 bSoundGetAction17StreamId(UnkTask *);
s16 bSoundGetAction16StreamId(UnkTask *);
s16 bSoundGetAction21StreamId(UnkTask *);
s16 bSoundGetAction20StreamId(UnkTask *);
s16 bSoundGetAction26To28StreamId(UnkTask *);
s32 bSoundPrepareActorActionAudio(UnkTask *, s16, s16, s16, s16);
s32 bSoundPrepareActorStream(s16, s16, s8, UnkTask *);
void bSoundPlayActorBank7Sequence(bActorState *);
s32 bSoundPollActorAudioReady(UnkTask *);
void bSoundPlayTargetedReactionSequence(UnkTask *, s8);
void bSoundPlayHitReactionSequence(UnkTask *);
s32 bSoundGetActorSequenceId(s32, s8);
s32 bSoundGetResourceSequenceId(UnkTask *, s8);
s16 bSoundGetSequenceId(s16);
void bSoundLoadRandomActorStvBank(void);
s32 bEffectGetSpriteDepthLayer(u32);

#endif
