#ifndef GAME_SHIP_BATTLE_SB_RUMBLE_REQUESTS_H
#define GAME_SHIP_BATTLE_SB_RUMBLE_REQUESTS_H

#include "game/ship_battle/sb_presentation.h"
#include "game/ship_battle/sb_trajectory.h"
#include "game/ship_battle/sb_camera_selection.h"

/* [V] Widths, strides and extents checked in 80154B04-80156768 and
 * the allocator/callback paths. [I] Names describe observed layouts. */
typedef struct sbRumbleInputRow { s32 strength,unk4,durationFrames; } sbRumbleInputRow;
typedef struct sbRumblePeriodPair { u32 strengthFlipPeriod,motorUpdatePeriod; } sbRumblePeriodPair;
typedef union sbRumblePackedSegment {
    struct { s8 strength,unk1; u16 durationFrames; } fields;
    u32 word;
} sbRumblePackedSegment;
typedef union sbRumbleTimeline {
    struct {
        sbRumblePackedSegment segments[31];
        sbRumblePeriodPair periods[31];
    } data;
    /* [V] The compactor can read the word immediately after segment 30. */
    sbRumblePackedSegment words[93];
} sbRumbleTimeline;
typedef struct sbRumbleRequest { s32 active; s16 patternIndex,delayFrames; } sbRumbleRequest;
typedef struct sbRumbleState {
    s32 sequenceActive; s16 unk4,pendingMergeCount; u32 segmentFrame; u16 segmentIndex,segmentDurationFrames; u32 requestsQueuedThisFrame;
    sbRumbleTimeline timeline;
    sbRumbleRequest requests[10];
} sbRumbleState;
typedef struct sbRumbleMotorRequest {
    u8 unk0,modeFlags; s8 strength,unk3; u8 unk4,unk5[3];
} sbRumbleMotorRequest;
typedef struct sbRumbleSequenceWork {
    s32 channel; u32 segmentFrame; u16 segmentIndex,segmentCount; u32 repeatsCompleted,repeatLimit,strengthFlipPeriod,motorUpdatePeriod;
    sbRumbleMotorRequest motorRequest;
    sbRumbleTimeline timeline;
} sbRumbleSequenceWork;
typedef struct sbSceneRoute { s32 sceneIndexOrActive,shipZeroPathId,pathId,cameraRootId,shipOrCameraId; } sbSceneRoute;
typedef struct sbStreamCacheEntry { s32 streamId; u32 soundHandle; } sbStreamCacheEntry;
typedef struct sbSequenceBankState {
    s32 bankId,resourceId,loadPending; u32 soundHandle; char path[128];
} sbSequenceBankState;
typedef struct sbScenePlaybackActor {
    u32 unk0; sbActorWork *actorWork;
    void (*scenePhaseCallback)(sbActorWork *);
    s32 unkC; sbShipActorLayout *layout;
    sbActorMatrix *modelMatrix,*worldMatrix,previousModelMatrix,previousWorldMatrix;
    u8 unk9C[0x558]; sbVector unk5F4; u32 unk600;
    sbShipSoundState shipSound;
} sbScenePlaybackActor;
typedef struct sbScenePlaybackRecord {
    s32 unk0,frameCount,unk8; u8 unkC[0x28]; f32 side0Facing0,side0Facing1,side1Facing0,side1Facing1;
    u8 unk44[0x14];
} sbScenePlaybackRecord;
typedef struct sbScenePlaybackBank { s32 trackCount; u32 unk4; sbScenePlaybackRecord *records; } sbScenePlaybackBank;

#ifdef __MWERKS__
typedef char sbRumbleStateSizeCheck[sizeof(sbRumbleState)==0x1D8?1:-1];
typedef char sbRumbleSequenceWorkSizeCheck[sizeof(sbRumbleSequenceWork)==0x198?1:-1];
typedef char sbScenePlaybackActorSizeCheck[sizeof(sbScenePlaybackActor)==0x62C?1:-1];
typedef char sbScenePlaybackRecordSizeCheck[sizeof(sbScenePlaybackRecord)==0x58?1:-1];
#endif

void sbFreeRumbleState(void),sbInitRumbleState(void),sbUpdateRumbleRequests(void);
void sbQueueRumblePattern(s32,s32),sbPlayRumblePattern(s32);
void sbMergeRumbleSequence(sbRumbleInputRow *,sbRumblePeriodPair *);
void sbStartRumbleSequence(sbRumbleInputRow *,sbRumblePeriodPair *);
UnkTask *sbCreateRumbleSequenceTask(s32,sbRumbleInputRow *,sbRumblePeriodPair *);
void padRumbleSequenceTaskUpdate(UnkTask *),sbSyncRumbleSequenceWork(sbRumbleSequenceWork *);
void sbCopySceneRecordAndAimMasks(s32,s32),sbApplySceneRoute(s32),sbSetSceneRoute(sbSceneRoute *);
void sbFreeSceneRoutes(void),sbInitSceneRoutes(void),sbSetCameraPhaseTable(s32 *),sbSetCameraGroup(s32 *);
void sbDefineCamera(sbCameraDefinitionCommand *),scptExecShipBattleHook(u32 *),fn_80155A8C(void *);
void fn_80155A88(s32,f32 *,void *);
u32 sbStartCachedStream(s32);
s32 sbPrepareCachedStream(s32);
void sbStopCachedStream(void),fn_80155D28(void),sbInitStreamCache(void),sbStopBankSequence(void);
u32 sbPlayLoadedBankSequence(s32,s32);
void sbLoadSequenceBank(s32,s32),sbFreeSequenceBankState(void),sbInitSequenceBankState(void),sbStopSound(u32);
u32 sbPlaySoundSequence(s32,s32,s32);
void sbFreeScenePlayback(void),sbInitScenePlayback(void),sbUpdateScenePlayback(void),scptCmdSbSetShipSound(s32,f32 *,void *);
void sbResetShipLayoutEvents(void),sbApplyPendingShipPaths(void),fn_80156584(void),sbBeginScenePhase(void);
void sbSetShipMatrixPair(s32,sbActorMatrix *,sbActorMatrix *);

#endif
