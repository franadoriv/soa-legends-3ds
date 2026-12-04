#ifndef GAME_SHIP_BATTLE_SB_CAMERA_SELECTION_H
#define GAME_SHIP_BATTLE_SB_CAMERA_SELECTION_H

#include "game/task.h"

/* [V] Layouts describe this unit's accesses and the 0x4C/0x1C/0x34/0x214
 * strides. [I] Offset names and partial types are not original declarations. */
typedef struct sbCameraSampleView {
    f32 position[3];
    s32 angles[3];
    f32 fieldOfView;
    u8 targetBytes[0xC];
    f32 previousTarget[3], previousPosition[3];
    s32 previousAngles[3];
} sbCameraSampleView;
typedef struct sbCameraBlendView {
    s32 activeIndex, previousIndex, blendDuration, blendRemaining, entriesAddress;
    sbCameraSampleView *samples[128];
    sbCameraSampleView output;
} sbCameraBlendView;

typedef struct sbCameraTriggerView {
    u8 unk0[0x24];
    s16 bearingSector, targetSlot;
    s8 resolved, requested;
    u8 unk2A[2];
    s32 selectedEvent;
} sbCameraTriggerView;
typedef struct sbCameraSideSelection {
    s32 side, event, groupId, cameraId, selectionMode, choiceIndex;
    sbCameraTriggerView *trigger;
} sbCameraSideSelection;
typedef struct sbCameraPhaseSelector {
    s32 phase, previousTimelinePhase, heldPhase, timelinePhase, previousGroupId, groupId, cameraId, side;
    sbCameraSideSelection sideSelections[2];
    s32 overrideDelay, overrideRemaining, pendingOverridePhase, overridePhase;
    sbCameraSideSelection *overrideEntry;
} sbCameraPhaseSelector;

typedef struct sbCameraMotionView {
    s32 mode;
    u8 initialParametersBytes[0x30];
    f32 parameters[12], parameterDeltas[12];
    u8 unk94[0x160];
} sbCameraMotionView;
typedef struct sbCameraDefinition {
    s32 cameraId, side, targetTaskId, defined;
    u8 unk10[0x10];
    sbCameraMotionView motion;
} sbCameraDefinition;
typedef struct sbCameraDefinitionCommand {
    s32 cameraId, operation, side, targetTaskId, mode;
    f32 parameters[12];
} sbCameraDefinitionCommand;
typedef struct sbCameraGroupDefinition {
    s32 defined, groupId, nonzeroRegistrationCount, unkC, selectionMode;
    s32 cameraIds[8];
} sbCameraGroupDefinition;
typedef struct sbCameraGroupContext {
    sbCameraDefinition *cameraBank;
    sbCameraGroupDefinition groups[128];
    s32 requestedGroupId, selectionMode, choiceIndex, selectedCameraId;
} sbCameraGroupContext;

void sbBlendCameraSamples(sbCameraBlendView *);
void sbResolvePhaseCamera(sbCameraPhaseSelector *, s16 *, sbCameraGroupContext *);
s32 sbUpdateCameraPhase(sbCameraPhaseSelector *);
void sbInitCameraPhaseSelector(sbCameraPhaseSelector *);
/* [V] Modes outside 0-7 reach a division using the preserved incoming f31;
 * the matching target retains this original defect. Native handling is open. */
void sbScheduleCameraPhaseOverride(sbCameraPhaseSelector *, s32, s32, s32);
void sbWriteCameraPhaseTable(s16 *, s32 *);
/* [V] Initializes 510 records, including reads from external sbShipSoundParameters
 * after exhausting this unit's 28-short boundary table. */
void sbBuildCameraPhaseLookup(void);
s32 sbSelectCameraFromGroup(sbCameraGroupContext *, s32, sbCameraTriggerView *);
void sbRegisterCameraGroup(sbCameraGroupContext *, s32 *);
void sbApplyCameraDefinition(sbCameraDefinition *, sbCameraDefinitionCommand *);
void sbConfigureCameraDefinition(sbCameraDefinition *, sbCameraDefinitionCommand *);

#endif
