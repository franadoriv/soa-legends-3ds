#ifndef GAME_SCRIPT_SCPT_COMMANDS_H
#define GAME_SCRIPT_SCPT_COMMANDS_H

#include "game/task.h"
#include "game/script/scpt_actor.h"
#include "game/system/character_record.h"
#include "game/system/game_state.h"

/* [V] Widths and offsets checked in the owned reference instructions.
 * [I] These partial views describe access patterns, not original names.
 * Pointers have the matching target's four-byte size. */
typedef union scptHandlerWord { u32 bits; s32 integer; f32 number; } scptHandlerWord;
typedef struct scptActorListTemplate { scptHandlerWord words[5]; } scptActorListTemplate;
typedef struct scptHandlerRecord {
    u32 active, continueScript;
    s32 requestAccepted;
    void *commandWork;
    s16 frameOrRetryCount;
    u16 tag;
    s32 recordIndex;
    u32 opcode;
    scptHandlerWord *cursor;
    u32 eventType, eventTargetId, eventOrder;
    void *eventPayload, *allocatedWork;
} scptHandlerRecord;
typedef struct scptActorRequestWork {
    u32 status;
    s32 recordIndex;
    s16 progress;
    u8 padA[2];
    u32 flags, reserved10;
    u8 reserved14[4];
    u16 id, secondary;
    scptHandlerWord args[10];
} scptActorRequestWork;
typedef struct scptHandleRequestWork {
    u32 status;
    u8 pad4[0x14];
    u32 id;
    scptHandlerWord args[10];
} scptHandleRequestWork;
typedef struct scptVibrationStepView { s8 strength, loopControl; u16 durationFrames; } scptVibrationStepView;
typedef union scptFadeColor {
    u32 word;
    struct { u8 alpha, red, green, blue; } channels;
} scptFadeColor;
typedef struct scptLightTrackKey {
    f32 position[3], color[3];
    u32 duration;
    f32 parameters[2];
} scptLightTrackKey;
typedef struct scptLightEntryView {
    u32 dirty, enabled;
    f32 position[3], parameters[2], color[3];
} scptLightEntryView;
typedef struct scptLightingStateView {
    scptLightEntryView initial;
    u8 pad28[0x10C];
    f32 ambient[3];
    scptLightEntryView lights[4];
} scptLightingStateView;
typedef struct scptCameraSpline {
    u32 count, index;
    s32 *duration;
    f32 **position, **positionTangent, **target, **targetTangent;
} scptCameraSpline;
typedef struct scptCameraSplineWithRoll { scptCameraSpline path; f32 *roll; } scptCameraSplineWithRoll;
typedef struct scptCameraSplineWithEasing { scptCameraSplineWithRoll path; u8 *easing; } scptCameraSplineWithEasing;
typedef struct scptCameraStateView {
    u8 pad0[8];
    f32 *position;
    u8 padC[4];
    f32 storedPosition[3];
    s32 angles[3];
    u8 pad28[0x28];
    f32 fieldOfView;
} scptCameraStateView;
typedef struct scptEnteredActorEntry { u32 present, actorId; } scptEnteredActorEntry;
typedef struct scptCameraRotationWork { s32 duration, step[3], end[3]; } scptCameraRotationWork;
typedef struct scptCameraDollyWork {
    u32 status;
    u8 pad4[0x14];
    u32 duration;
    f32 distance;
    u32 frame;
    f32 start[3];
    u8 pad30[0x14];
} scptCameraDollyWork;
typedef struct scptDeferredCameraWork { f32 values[8]; s32 mode; } scptDeferredCameraWork;

typedef struct scptChoiceRequestWork {
    u32 status;
    s32 secondary, value;
    const char *text;
} scptChoiceRequestWork;

typedef struct scptTextRequestWork {
    u32 status;
    s32 secondary;
    const char *text;
} scptTextRequestWork;
typedef struct scptHandlerState {
    scptHandlerWord *bytecode, *cursor;
    s16 requestSerial, activeRecordCount;
    u32 reservedC;
    void *records, *deferredCommands;
    scptEnteredActorEntry actors[256];
    u32 reserved818[2];
    void *labels;
    u32 labelCount;
    s32 rumbleChannel, rumbleMode;
    f32 rumbleStrength;
    s32 rumbleFadeDivisor, rumbleRepeatLimit;
    u32 rumblePatternFrame;
    u16 rumblePatternCount, rumblePatternIndex;
    /* [V] The zero-count path reads/writes bytes of the word at +844. */
    scptVibrationStepView rumblePatternOverlay[257];
    u8 padC48[8];
    s32 fadeDuration, fadeFrame;
    f32 fadeValue;
    u32 fadeActive;
    scptFadeColor fadeColor;
    f32 fadeDepth;
    s32 lightTrackActive[7];
    u16 lightKeyCount[7];
    u8 padC92[2];
    u32 lightFrame[7], lightDuration[7];
    scptLightTrackKey lightKeys[7][8];
    s32 lightFlickerEnabled[7];
    u8 lightFlickerPercent[7];
    u8 pad14CF[0x99];
    s32 choiceResult;
    u8 pad156C[8];
    s32 selector;
    u8 pad1578[0xC];
    scptHandlerWord variables[8];
    f32 transform[9];
    s32 messageActive;
    s32 cameraActive;
    u32 reserved15D0;
    s32 itemCount;
    u8 pad15D8[0x324];
    f32 cameraPosition[3];
    s32 cameraAngles[3];
    scptCameraSplineWithRoll *cameraPath;
    u32 cameraFrame, cameraFlags;
} scptHandlerState;
typedef struct scptShipStatsView { u8 pad0[0x2DC]; u32 shipMaxHp; } scptShipStatsView;

#ifdef __MWERKS__
typedef char scptHandlerRecordSize[sizeof(scptHandlerRecord)==0x34?1:-1];
typedef char scptActorListTemplateSize[sizeof(scptActorListTemplate)==0x14?1:-1];
typedef char scptActorRequestWorkSize[sizeof(scptActorRequestWork)==0x44?1:-1];
typedef char scptHandlerStateSize[sizeof(scptHandlerState)==0x1920?1:-1];
#endif

extern scptHandlerState lbl_8030CEA0;
extern scptShipStatsView lbl_8030B4D4;
extern u32 lbl_80310B3C[];
/* [V] The reference .sdata2 word is the 0x7F7FFFFF script sentinel. */
extern const f32 scptHandlerDefaultOperand;
extern const f32 scptHandlerFloatOne, scptHandlerDefaultFadeFrames;

/* Owned entry points. */
s32 scptCmdPartySkillFlag(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetRumbleFadeDivisor(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetVibrationPattern(s32 flags, scptHandlerRecord *record);
s32 scptCmdDeleteTaskList(u16 flags, scptHandlerRecord *record);
s32 scptCmdExitFieldToTitle(s32 flags, scptHandlerRecord *record);
s32 scptParentOffD(s32 flags, scptHandlerRecord *record);
s32 scptParentOnD(s32 flags, scptHandlerRecord *record);
s32 scptCmdSkyMapConvert(u16 flags, scptHandlerRecord *record);
s16 scptCmdPartyRestoreMp(u16 flags, scptHandlerRecord *record);
s16 scptCmdPartyRestoreHp(u16 flags, scptHandlerRecord *record);
s32 scptCmdShipRestoreHp(u16 flags, scptHandlerRecord *record);
s32 scptKeyWait(u16 flags, scptHandlerRecord *record);
s32 scptSkipExpression(s32 flags, scptHandlerRecord *record);
s32 scptCmdOpenRankedShop(u16 flags, scptHandlerRecord *record);
s32 scptCmdShopOpen(u16 flags, scptHandlerRecord *record);
s32 scptCmdSetModelCaptureRegion(u16 flags, scptHandlerRecord *record);
s32 scptCmdDisableAutomaticBrightness(u16 flags, scptHandlerRecord *record);
s32 scptCmdItemCountGet(u16 flags, scptHandlerRecord *record);
s32 scptActorTransformGet(u16 flags, scptHandlerRecord *record);
s32 scptCmdRandomVariable(u16 flags, scptHandlerRecord *record);
s32 scptCmdFadeOutColor(u16 flags, scptHandlerRecord *record);
s32 scptCmdFadeInColor(u16 flags, scptHandlerRecord *record);
s32 scptCmdFadeOutGray(u16 flags, scptHandlerRecord *record);
s32 scptCmdFadeInGray(u16 flags, scptHandlerRecord *record);
s32 scptCmdPartyMergeBackup(s32 flags, scptHandlerRecord *record);
s32 scptCmdPartySwapBackup(s32 flags, scptHandlerRecord *record);
s32 scptCmdPartyRemoveMemberAndEquipment(s32 flags, scptHandlerRecord *record);
s32 scptCmdPartyOutMember(s32 flags, scptHandlerRecord *record);
s32 scptCmdPartyMemberAdd(s32 flags, scptHandlerRecord *record);
s32 scptCmdRestorePlayerPose(s32 flags, scptHandlerRecord *record);
s32 scptCmdNop(s32 flags, scptHandlerRecord *record);
s32 scptCmdSaveMenu(u16 flags, scptHandlerRecord *record);
s32 scptCmdHaltThread(void);
s32 scptCmdStartPreparedStream(s32 flags, scptHandlerRecord *record);
s32 scptCmdStreamPrepare(s32 flags, scptHandlerRecord *record);
s32 scptCmdDeleteBackgroundUnsupported(void);
s32 scptCmdInsertBackgroundUnsupported(void);
s32 scptCmdMapChangeFixed(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetCollisionObjectKey(s32 flags, scptHandlerRecord *record);
s32 scptCmdWaitModelFileLoaded(u16 flags, scptHandlerRecord *record);
s32 scptCmdModelUnload(s32 flags, scptHandlerRecord *record);
s32 scptCmdModelLoadWait(u16 flags, scptHandlerRecord *record);
s32 scptKill(void);
s32 scptCmdRequestBattle(s32 flags, scptHandlerRecord *record);
s32 fn_801FF380(s32 flags, scptHandlerRecord *record);
s32 scptCmdReleaseResourceActors(s32 flags, scptHandlerRecord *record);
s32 scptCmdEnterResourceActors(s32 flags, scptHandlerRecord *record);
s32 scptCmdTaskOffListContinue(u16 flags, scptHandlerRecord *record);
s32 scptCmdTaskOnListContinue(u16 flags, scptHandlerRecord *record);
s32 scptCmdTaskOff(u16 flags, scptHandlerRecord *record);
s32 scptCmdTaskOn(u16 flags, scptHandlerRecord *record);
s32 scptCmdSetEnvironmentSource(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetEnvironmentVisibility(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetEnvironmentPlayerSource(s32 flags, scptHandlerRecord *record);
s32 scptCmdPointLightFlicker(s32 flags, scptHandlerRecord *record);
s32 scptCmdAmbientLightFlicker(s32 flags, scptHandlerRecord *record);
s32 scptCmdDirectionalLightFlicker(s32 flags, scptHandlerRecord *record);
s16 scptCmdLightPointKeys(u16 flags, scptHandlerRecord *record);
s32 scptCmdLightDirectionalKeys(s32 flags, scptHandlerRecord *record);
s32 scptCmdLightAmbientKeys(s32 flags, scptHandlerRecord *record);
s32 scptCmdLightPrimaryKeys(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetPointLight(s32 flags, scptHandlerRecord *record);
s32 scptCmdSetDirectionalLight(s32 flags, scptHandlerRecord *record);
s32 scptLightAmbientSet(u16 flags, scptHandlerRecord *record);
s32 scptCmdSetPrimaryLight(s32 flags, scptHandlerRecord *record);
s32 scptCmdDisableFog(s32 flags, scptHandlerRecord *record);
s32 scptCmdFogSetLevels(s32 flags, scptHandlerRecord *record);
s32 scptCmdFogSet(s32 flags, scptHandlerRecord *record);
s32 scptCmdActorDepthTest(s32 flags, scptHandlerRecord *record);
s32 scptCmdScreenFadeOut(u16 flags, scptHandlerRecord *record);
s32 scptCmdScreenFadeIn(u16 flags, scptHandlerRecord *record);
s32 scptCmdHclr(u16 flags, scptHandlerRecord *record);
s32 scptHset(u16 flags, scptHandlerRecord *record);
s32 scptHSetTask(u16 flags, scptHandlerRecord *record);
s32 scptHread(u16 flags, scptHandlerRecord *record);
s32 scptHchange(u16 flags, scptHandlerRecord *record);
s32 scptHclose(u16 flags, scptHandlerRecord *record);
s32 scptHopen(u16 flags, scptHandlerRecord *record);
s32 scptMVCA3(u16 flags, scptHandlerRecord *record);
s32 scptMVCALP(s32 flags, scptHandlerRecord *record);
s32 scptMVCA(u16 flags, scptHandlerRecord *record);
s32 scptMVCB2(u16 flags, scptHandlerRecord *record);
s16 scptCmdCameraTrackActorFromPosition(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraSetLookAt(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraSetPose(u16 flags,scptHandlerRecord *record);
s16 scptCmdFovBlend(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraSetFov(u16 flags,scptHandlerRecord *record);
s32 scptCameraLookAtSmooth(u16 flags,scptHandlerRecord *record);
s32 scptCmdSetSelector(u16 flags,scptHandlerRecord *record);
s32 scptCmdTrackUp(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraRotateTo(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraRestoreSavedState(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraSetGridView(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraDisplacementResetPitch(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraMode11Displacement(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraFrameActor(u16 flags,scptHandlerRecord *record);
s32 fn_80205E48(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraOrbitAngles(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraPlayObjectMotions(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraChaseDisplacement(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraChasePosition(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraTargetOrbit(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraPositionTargetOffset(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraCollisionSearch(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraDeferredFollow(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraTrackActor(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraDisplacement(u16 flags,scptHandlerRecord *record);
s16 scptCmdCameraPosition(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraCaptureGamePose(u16 flags,scptHandlerRecord *record);
s32 scptCmdCameraCancelCommands(s32 flags,scptHandlerRecord *record);
s32 scptCmdCameraKeepState(s32 flags,scptHandlerRecord *record);
s32 scptCmdMapChange(u16 flags,scptHandlerRecord *record);
s32 scptCmdMapChangeReset(u16 flags,scptHandlerRecord *record);
s32 scptCmdSkyMapWarp(u16 flags,scptHandlerRecord *record);
s32 scptCmdCancelActorMoveCommands(s32 flags,scptHandlerRecord *record);
s32 scptCmdStopActorMotion(s32 flags,scptHandlerRecord *record);
void scptBroadcastCl(u32 opcode,s32 value);
s32 scptCl(s32 flags,scptHandlerRecord *record);
s32 scptRet(u16 flags,scptHandlerRecord *record);
s32 scptCmdPlayerModelSwap(u16 flags,scptHandlerRecord *record);
s32 scptCmdNecM(u16 flags,scptHandlerRecord *record);
s32 scptNecA(u16 flags,scptHandlerRecord *record);
s32 scptPutP(u16 flags,scptHandlerRecord *record);
s32 scptPutA(u16 flags,scptHandlerRecord *record);
s32 scptNormalFace(u16 flags,scptHandlerRecord *record);
s32 scptFace(u16 flags,scptHandlerRecord *record);
s32 scptLetsTalk(u16 flags,scptHandlerRecord *record);
s32 scptEnter(u16 flags,scptHandlerRecord *record);
s32 scptChangeParts(u16 flags,scptHandlerRecord *record);
s32 scptCmdTextChange(u16 flags,scptHandlerRecord *record);
s32 scptCmdCWait(u16 flags,scptHandlerRecord *record);
void scptBroadcastClF(s32 opcode,s32 value);
s32 scptClF(s32 flags,scptHandlerRecord *record);
void scptBroadcastFin(s32 opcode,s32 value);
s32 scptFin(s32 flags,scptHandlerRecord *record);
s32 scptCmdProll(u16 flags,scptHandlerRecord *record);
s32 scptMapDefMO(u16 flags,scptHandlerRecord *record);
s32 scptCmdPartsScale(u16 flags,scptHandlerRecord *record);
s32 scptCmdScale(u16 flags,scptHandlerRecord *record);
s32 scptCmdReSetShadow(u16 flags,scptHandlerRecord *record);
s32 scptCmdSetShadow(u16 flags,scptHandlerRecord *record);
s32 scptCmdPlayerPlace(u16 flags,scptHandlerRecord *record);
s32 scptCmdPlayerPlacePose(u16 flags,scptHandlerRecord *record);
s16 scptCmdSelectorFromPlayerState(u16 flags,scptHandlerRecord *record);
s32 scptCmdSelect(u16 flags,scptHandlerRecord *record);
s32 scptCmdSelect1(u16 flags,scptHandlerRecord *record);
s32 scptCmdStall(void);
s32 scptCmdPrintMessage(u16 flags,scptHandlerRecord *record);
s32 scptCmdPrint(u16 flags,scptHandlerRecord *record);

#endif
