#ifndef GAME_CAMERA_CAMERA_REQUEST_H
#define GAME_CAMERA_CAMERA_REQUEST_H

#include "types.h"

/* [V] Layouts follow the loads/stores in 8022A7F4-8022DFFC and their callees.
 * [I] Field names describe those uses, rather than recovered source names. */
typedef struct cameraVec3 { f32 x, y, z; } cameraVec3;
typedef struct cameraAngles3 { s32 x, y, z; } cameraAngles3;
typedef struct cameraPose { cameraVec3 position; cameraAngles3 angles; } cameraPose;
typedef struct cameraMatrix34 { f32 m[3][4]; } cameraMatrix34;
typedef struct cameraRenderView {
    cameraVec3 position;
    cameraVec3 direction;
    s16 roll;
    s16 fov;
    s32 mode;
} cameraRenderView;
typedef struct cameraRequestParams {
    s16 priority;
    s16 mode;
    f32 positionStep;
    f32 angleStep;
    f32 distance;
    cameraAngles3 angles;
    cameraVec3 targetOffset;
    s32 roll;
    f32 fov;
    s32 unknown30;
    s32 unknown34;
    f32 unknown38;
    struct cameraRequestParams *transition;
} cameraRequestParams;
typedef struct cameraPendingRequest {
    s32 priority, mode;
    cameraVec3 *position;
    void *orientation;
    f32 blend;
} cameraPendingRequest;
typedef struct cameraActiveState {
    s32 mode, priority;
    cameraVec3 *target;
    cameraAngles3 *targetAngles;
    cameraPose pose;
    u8 reserved28[0xC];
    s32 roll;
    f32 blend;
    f32 verticalShake;
    s32 verticalPhase;
    f32 horizontalShake;
    s32 horizontalPhase;
    s32 zoomFrames;
    f32 zoomCurrent, zoomTarget;
} cameraActiveState;
typedef struct cameraSavedViewState {
    cameraRenderView camera;
    cameraVec3 acceptedPosition;
    cameraAngles3 angles;
    cameraVec3 position;
    cameraRequestParams params;
    cameraAngles3 fallbackAngles;
    cameraVec3 fallbackPosition;
} cameraSavedViewState;
typedef struct cardCheckDialogState {
    s32 state, pendingResult, result, cardStatus, slot, selection, active, fadeState;
} cardCheckDialogState;
typedef void (*cardCheckDialogCallback)(cardCheckDialogState *);
typedef struct aramCachedTransfer {
    s32 ready;
    u32 owner, type, priority;
    void *source;
    u32 destination, length;
    void (*callback)(u32);
} aramCachedTransfer;
typedef struct aramCacheMetadata { aramCachedTransfer entries[16]; u32 extra; } aramCacheMetadata;
typedef struct aramDmaRequestWords { u32 words[8]; } aramDmaRequestWords;

void aramRestoreCacheMetadata(void);
void aramSaveCacheMetadata(void);
s32 aramPreloadFilesStep(s32 *);
u32 aramFindCachedFileIndex(char *);
void *aramLoadEntry(s32);
s32 aramIsCachedFileReady(s32);
void aramTransferCompleteCallback(u32);
s32 cardCheckDialogUpdate(void);
void cardCheckDialogInit(void);
void cardCheckDialogFadeFinished(void);
void cardCheckDialogWaitFadeOut(cardCheckDialogState *);
void cardCheckDialogStartFadeOut(cardCheckDialogState *);
void cardCheckDialogWaitFadeIn(cardCheckDialogState *);
void cardCheckDialogStartFadeIn(cardCheckDialogState *);
void cardCheckDialogFadeIdle(void);
void cardCheckDialogFinish(cardCheckDialogState *);
void cardCheckDialogUpdateFormatFailure(cardCheckDialogState *);
void cardCheckDialogUpdateFormatSuccess(cardCheckDialogState *);
void cardCheckDialogUpdateFormatting(cardCheckDialogState *);
void cardCheckDialogUpdateFormatPrompt(cardCheckDialogState *);
void cardCheckDialogUpdateCardError(cardCheckDialogState *);
void cardUpdateInsufficientSpaceWarning(cardCheckDialogState *);
void cardCheckDialogCheckCards(cardCheckDialogState *);
void padStartRumblePulse(s32, s32);
void cameraApplyView(cameraRenderView *);
void cameraRestoreRenderCamera(void);
void cameraSaveRenderCamera(void);
s32 cameraCalcRollFromAngles(cameraAngles3 *, cameraVec3 *);
s32 cameraCalcRollFromDirection(cameraVec3 *, cameraVec3 *);
s32 cameraCalcLookAtAnglesAndRoll(cameraAngles3 *, cameraVec3 *, cameraVec3 *, cameraVec3 *);
void billboardRotateCameraXY(cameraMatrix34 *, s32, s32, s32);
void billboardRotateCameraRoll(cameraMatrix34 *, s32, s32, s32);
void billboardRotateCameraYaw(cameraMatrix34 *, s32, s32, s32);
void billboardRotateCameraPitch(cameraMatrix34 *, s32, s32, s32);
void billboardRotateZXY(cameraMatrix34 *, s32, s32, s32);
void screenSetupProjectionFov(void);
s32 vecAngleBetweenPointsXZ(cameraVec3 *, cameraVec3 *);
s32 vecAngleBetweenPointsYZ(cameraVec3 *, cameraVec3 *);
s32 cameraStepAnglesToward(cameraPose *, cameraPose *, cameraPose *, cameraRequestParams *);
s32 cameraStepPositionToward(cameraVec3 *, cameraVec3 *, cameraVec3 *, cameraRequestParams *);
void vecPushOutsideHorizontalRadius(cameraVec3 *, cameraVec3 *, f32);
/* [V] These three helpers consume the caller's existing out->angles before
 * replacing them; they initialize only out->position themselves. */
s32 cameraStepOrbitFromCurrentBearing(cameraPose *, cameraVec3 *, cameraAngles3 *, cameraRequestParams *);
s32 cameraStepOrbitFromTargetAngles(cameraPose *, cameraVec3 *, cameraAngles3 *, cameraRequestParams *);
s32 cameraFollowActorDisplacement(cameraPose *, cameraVec3 *, cameraAngles3 *, cameraRequestParams *);
void cameraApplyShakeOffset(cameraVec3 *, cameraActiveState *, cameraAngles3 *);
void cameraStartFovZoom(s32, f32);
s32 cameraUpdateFromMode(void);
void cameraApplyPendingRequest(void);
s32 cameraSubmitRequest(cameraVec3 *, void *, cameraRequestParams *);
void cameraRequestHoldCurrentPose(void);
void cameraInitDefaults(void);

#endif
