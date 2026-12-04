#ifndef GAME_SCRIPT_SCPTEVE_H
#define GAME_SCRIPT_SCPTEVE_H

#include "types.h"

/* [V] Widths, offsets and allocation sizes checked in 8020AAA8-80210338.
 * [I] These partial layouts are not recovered historical declarations. */
typedef union scptEventWord {
    u32 unsignedValue;
    s32 signedValue;
    f32 floatValue;
    void *pointerValue;
} scptEventWord;

typedef struct scptEventRecord {
    u32 active, continueScript;
    s32 requestAccepted;
    void *commandWork;
    s16 retryCount;
    u16 tag;
    u32 recordIndex, opcode;
    scptEventWord *cursor;
    u32 eventType, eventTargetId, eventOrder, eventPayloadWord;
    void *allocatedWork;
} scptEventRecord;

typedef struct scptEventWork {
    s32 status;
    u8 unk4[0x14];
    u16 objectId, otherObjectId;
    scptEventWord arguments[10];
} scptEventWork;

typedef struct scptMessageWork {
    u32 status, unk4;
    char *text;
} scptMessageWork;

typedef struct scptTitleListWork {
    f32 xOffset, alpha;
    u32 phase;
    scptMessageWork *message;
    s16 nextTitleIndex, priorityThreshold, rankTitleQueued, rankTitlePriority, displayedCount;
    u8 unk1A[2];
} scptTitleListWork;

typedef struct scptDiscoveryWork {
    f32 poseOperands[12];
    f32 xOffset, alpha;
    s16 actorDataCount, discoveryIndexSlot;
    u32 *actorData;
    u32 soundHandle;
} scptDiscoveryWork;

typedef struct scptPathWaypoint {
    u32 unk0;
    f32 positionY;
    u32 unk8[10];
} scptPathWaypoint;

#ifdef __MWERKS__
typedef char scptEventRecordSizeCheck[sizeof(scptEventRecord) == 0x34 ? 1 : -1];
typedef char scptEventWorkSizeCheck[sizeof(scptEventWork) == 0x44 ? 1 : -1];
typedef char scptTitleListWorkSizeCheck[sizeof(scptTitleListWork) == 0x1C ? 1 : -1];
typedef char scptMessageWorkSizeCheck[sizeof(scptMessageWork) == 0xC ? 1 : -1];
typedef char scptDiscoveryWorkSizeCheck[sizeof(scptDiscoveryWork) == 0x44 ? 1 : -1];
typedef char scptPathWaypointSizeCheck[sizeof(scptPathWaypoint) == 0x30 ? 1 : -1];
#endif

s32 scptCmdMessageWithTitleList(u16, scptEventRecord *);
s32 scptCmdDiscoveryCountMessage(u16, scptEventRecord *);
char *scptFormatProgressMessage(s32);
s32 scptCmdProgressMessage(u16, scptEventRecord *);
s32 scptCmdSetMinimapMarker(u16, scptEventRecord *);
s32 scptCmdMinimapSelect(u16, scptEventRecord *);
s32 scptCmdShipSetType(u16, scptEventRecord *);
s32 scptCmdCrewJoin(u16, scptEventRecord *);
s32 scptCmdSonarUiMode(u16, scptEventRecord *);
s32 scptCmdHideFlightHudExtra(u16, scptEventRecord *);
s32 scptCmdShowFlightHudExtra(u16, scptEventRecord *);
s32 scptCmdHideFlightHud(u16, scptEventRecord *);
s32 scptCmdShowFlightHud(u16, scptEventRecord *);
s32 scptCmdSequenceVolumeFade(u16, scptEventRecord *);
s32 scptCmdAwardItemOnce(u16, scptEventRecord *);
s32 scptCmdOpenTreasure(u16, scptEventRecord *);
s32 scptCmdGiveFixedItemOnce(u16, scptEventRecord *);
s32 scptCmdActorRestoreHome(u16, scptEventRecord *);
s32 scptCmdSetGroundObjectIds(u16, scptEventRecord *);
s32 scptCmdUkitome(u16, scptEventRecord *);
s32 scptCmdUkinoru(u16, scptEventRecord *);
s32 scptCmdUkisugu1(u16, scptEventRecord *);
s32 scptUkisuguR(u16, scptEventRecord *);
void scptDrawDiscoveryPanel(s32, f32, f32);
void scptStartActorParticleBurst(u32);
s32 scptGetHakken(u16, scptEventRecord *);
s32 scptGetHighestUnlockedProgressValue(void);
void scptDrawUnlockedTitleList(scptTitleListWork *);
void scptInitializeProgressVariables(void);
void scptPlaySequenceAndStoreHandle(s32, s32, s32, s32);
s32 scptRequestTaskOff(u32);
s32 scptRequestTaskOn(u32);
void scptSetCameraPose(f32 *, f32 *);
void scptCaptureCameraPose(void);
s32 scptStartActorDetach(u32, u32);
s32 scptStartActorAttach(u32, u32, u32, f32 *, f32 *);
s32 scptMoveAlongPath(u32, s32, const scptPathWaypoint *, ...);
s32 scptStartActorFadeOutOverride(u32, u32);
s32 scptStartActorRelease(u32);
s32 scptStartActorRotateTo(u32, f32 *, s32, s32, s32, s32);
s32 scptStartActorMotionBlend(u32, s32, s32, s32, s32, f32);
s32 scptStartActorDefaultMotion(u32, s32, s32, s32);
s32 scptStartActorMotion(u32, s32, s32, s32);
s32 scptStartActorSequenceCursor(u32, s32);
s32 scptStartActorEnter(u32);
s32 scptStartActorPartRotation(u32, s16, s16, s16, f64, f64, f64);
s32 scptStartMessage(const char *);

#endif
