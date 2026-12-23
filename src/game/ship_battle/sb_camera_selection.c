#include "game/ship_battle/sb_camera_selection.h"
#include "game/memory.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

/* [V] The C contributes the assigned .rodata (0x78), .data (0x38) and
 * compiler-generated .sdata2 (0x40) bytes. Three code differences retain the
 * assembly fallback; matching the data alone does not permit promotion. */
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern s32 rand(void);
extern f64 __fmadd(f64, f64, f64);
/* [V] setFirstErrorMessage forwards exactly r3/r4 to sprintf, without a varargs save. */
extern void setFirstErrorMessage(const char *, s32);
extern void sbStopActorPresentation(void *);
extern void sbUnloadPresentationEffectGroup(void);
extern void sbRequestCameraTrigger(sbCameraTriggerView *);
extern f32 sbGetShipTrackHorizontalDistance(s32, s32, f32, f32);
extern void sbInitCameraMotion(sbCameraMotionView *);
extern void sbBindCameraMotionInputs(sbCameraMotionView *, void *, void *, void *, void *, void *);
extern void sbClampCameraMotionParameters(sbCameraMotionView *, s32);
extern void sbSaveCameraMotionParameters(sbCameraMotionView *);
extern UnkTask *mldLookupTaskById(s32);

typedef struct sbCameraTaskWorkView {
    u8 unk0[0x178];
    u16 unk178;
    u8 unk17A[0x4E];
    u8 *modelResource;
} sbCameraTaskWorkView;
typedef struct sbCameraShipView {
    u8 unk0[4];
    u8 *transformResource;
    u8 unk8[8];
    sbCameraTriggerView *actorLayout;
    u8 unk14[0x98];
    sbCameraTaskWorkView *auxiliaryWork;
} sbCameraShipView;

extern s32 lbl_803472BC, lbl_803472B8, lbl_80346FC0, lbl_80346FC4;
extern f32 lbl_803472E0;
extern s16 *lbl_80346F9C;
extern sbCameraShipView *lbl_80346FC8[2];
extern s16 sbShipSoundParameters[0x96];

/* [V] Required diagnostic literals retain their original byte encoding and
 * padding. No translated text or additional literals are introduced. */
__declspec(section ".rodata") const char sbCameraSelectionIndexErrorFormat[0x18] =
    "\x83\x4A\x83\x81\x83\x89\x8E\x77\x92\xE8\x83\x49\x81\x5B\x83\x6F\x81\x5B %d";
__declspec(section ".rodata") const char sbUndefinedCameraErrorFormat[0x18] =
    "\x8A\xEE\x96\x7B\x83\x4A\x83\x81\x83\x89\x96\xA2\x92\xE8\x8B\x60 %d ";
__declspec(section ".rodata") const char sbCameraGroupIndexErrorFormat[0x1C] =
    "\x8E\xA9\x93\xAE\x83\x4A\x83\x81\x83\x89\x82\x6D\x82\x6E\x82\xAA\x83\x49\x81\x5B\x83\x6F\x81\x5B %d";
__declspec(section ".rodata") const char sbCameraDefinitionIndexErrorFormat[0x1C] =
    "\x8A\xEE\x96\x7B\x83\x4A\x83\x81\x83\x89\x82\x6D\x82\x6E\x82\xAA\x83\x49\x81\x5B\x83\x6F\x81\x5B %d";
__declspec(section ".rodata") const char sbCameraTargetTaskErrorFormat[0x10] =
    "\x96\xA2\x8E\x67\x97\x70\x83\x5E\x83\x58\x83\x4E %d";

s16 sbCameraPhaseBoundaries[28] = {
    0, 11, 14, 41, 71, 101, 131, 161, 191, 221, 246, 251, 254,
    281, 311, 341, 371, 401, 431, 461, 496, 500, 0, 0, 0, 0, 0, 0
};

#define WRAP_ANGLE(out, value) do { \
    (out) = (value) & 0xFFFF; \
    if ((out) >= 0x8000) (out) = -(0x10000 - (out)); \
} while (0)
#define LERP_FLOAT(field) output->field = activeWeight * (activeSample->field - previousSample->field) + previousSample->field

/* NON_MATCHING: sbBlendCameraSamples - Batched angle differences, pointer/local ordering, split float expressions and an explicit fused-double operation improve the match; scratch allocation and a few loads remain different. Both angle groups, mixed precision and the original cross-field subtraction were reviewed. */
void sbBlendCameraSamples(sbCameraBlendView *blendState)
{
    sbCameraSampleView *output = &blendState->output;
    sbCameraSampleView *activeSample = blendState->samples[blendState->activeIndex];
    sbCameraSampleView *previousSample = blendState->samples[blendState->previousIndex];
    f32 progress, easedProgress, activeWeight;
    s32 baseZAngle, baseYAngle, baseXAngle, deltaXAngle, deltaYAngle, deltaZAngle;
    if (blendState->blendRemaining == 0) {
        memcpy(output, activeSample, 0x4C);
        return;
    }
    progress = (f32)blendState->blendRemaining / (f32)blendState->blendDuration;
    if (progress < 0.5) {
        easedProgress = 2.0f * progress;
        easedProgress *= easedProgress;
        easedProgress *= 0.5f;
    } else {
        easedProgress = 2.0 * (1.0 - progress);
        easedProgress = __fmadd(1.0 - easedProgress * easedProgress, 0.5, 0.5);
    }
    activeWeight = 1.0 - easedProgress;
    LERP_FLOAT(position[0]); LERP_FLOAT(position[1]); LERP_FLOAT(position[2]);
    LERP_FLOAT(previousPosition[0]); LERP_FLOAT(previousPosition[1]); LERP_FLOAT(previousPosition[2]);
    LERP_FLOAT(previousTarget[0]); LERP_FLOAT(previousTarget[1]); LERP_FLOAT(previousTarget[2]);
    LERP_FLOAT(fieldOfView);
    WRAP_ANGLE(baseXAngle, previousSample->angles[0]); WRAP_ANGLE(baseYAngle, previousSample->angles[1]); WRAP_ANGLE(baseZAngle, previousSample->angles[2]);
    deltaXAngle = (u32)activeSample->angles[0] - (u32)previousSample->angles[0];
    deltaYAngle = (u32)activeSample->angles[1] - (u32)previousSample->angles[1];
    deltaZAngle = (u32)activeSample->angles[2] - (u32)previousSample->angles[2];
    WRAP_ANGLE(deltaXAngle, deltaXAngle); WRAP_ANGLE(deltaYAngle, deltaYAngle); WRAP_ANGLE(deltaZAngle, deltaZAngle);
    output->angles[0] = baseXAngle + (s32)((f32)deltaXAngle * activeWeight);
    output->angles[1] = baseYAngle + (s32)((f32)deltaYAngle * activeWeight);
    output->angles[2] = baseZAngle + (s32)((f32)deltaZAngle * activeWeight);
    WRAP_ANGLE(baseXAngle, previousSample->previousAngles[0]); WRAP_ANGLE(baseYAngle, previousSample->previousAngles[1]); WRAP_ANGLE(baseZAngle, previousSample->previousAngles[2]);
    /* [V] These differences use previousSample +0xC, rather than previousSample +0x40. */
    deltaXAngle = (u32)activeSample->previousAngles[0] - (u32)previousSample->angles[0];
    deltaYAngle = (u32)activeSample->previousAngles[1] - (u32)previousSample->angles[1];
    deltaZAngle = (u32)activeSample->previousAngles[2] - (u32)previousSample->angles[2];
    WRAP_ANGLE(deltaXAngle, deltaXAngle); WRAP_ANGLE(deltaYAngle, deltaYAngle); WRAP_ANGLE(deltaZAngle, deltaZAngle);
    output->previousAngles[0] = baseXAngle + (s32)((f32)deltaXAngle * activeWeight);
    output->previousAngles[1] = baseYAngle + (s32)((f32)deltaYAngle * activeWeight);
    output->previousAngles[2] = baseZAngle + (s32)((f32)deltaZAngle * activeWeight);
}

void sbResolvePhaseCamera(sbCameraPhaseSelector *selector, s16 *phaseTable, sbCameraGroupContext *groups)
{
    sbCameraSideSelection *sideSelection = &selector->sideSelections[selector->side];
    s32 groupId = *(s16 *)((u8 *)phaseTable + lbl_803472BC * 0xC80 + lbl_80346FC0 * 0x320 +
                         lbl_803472B8 * 0x190 + sideSelection->event * 0x32 + selector->phase * 2);
    s32 cameraId;
    if (groupId == -1) groupId = selector->previousGroupId;
    sideSelection->groupId = groupId;
    selector->groupId = groupId;
    selector->previousGroupId = groupId;
    cameraId = sbSelectCameraFromGroup(groups, groupId, sideSelection->trigger);
    sideSelection->cameraId = cameraId;
    sideSelection->selectionMode = groups->selectionMode;
    sideSelection->choiceIndex = groups->choiceIndex;
    selector->cameraId = cameraId;
}

s32 sbUpdateCameraPhase(sbCameraPhaseSelector *selector)
{
    s32 changed = 0, phase;
    sbCameraTriggerView *eventTrigger, *overrideTrigger;
    s32 flaggedPhase, clearPhase;
    selector->previousTimelinePhase = selector->timelinePhase;
    selector->timelinePhase = lbl_80346F9C[((s32)lbl_803472E0 - lbl_80346FC4) * 3];
    phase = selector->timelinePhase;
    if (phase != selector->previousTimelinePhase && (phase == 10 || phase == 20)) {
        sbStopActorPresentation(lbl_80346FC8[0]->actorLayout);
        sbStopActorPresentation(lbl_80346FC8[1]->actorLayout);
        sbUnloadPresentationEffectGroup();
        selector->overridePhase = 0;
        selector->overrideEntry = 0;
        selector->heldPhase = 0;
    }
    if (phase == 0) selector->side = lbl_803472B8;
    if (phase == 11) selector->side = lbl_803472B8 ^ 1;
    if (selector->overrideEntry != 0) {
        if (selector->overrideDelay != 0) {
            selector->overrideDelay--;
            if (selector->overrideDelay == 0) { selector->overridePhase = selector->pendingOverridePhase; selector->overrideRemaining = 19; }
        }
        if (selector->overrideRemaining != 0) {
            selector->overrideRemaining--;
            if (selector->overrideRemaining == 0) { selector->overridePhase = 0; selector->overrideEntry = 0; }
        }
    }
    if (selector->overridePhase != 0) {
        phase = selector->overridePhase;
        selector->heldPhase = phase;
    } else if (selector->heldPhase != 0) {
        if (selector->previousTimelinePhase == selector->timelinePhase) phase = selector->heldPhase;
        else selector->heldPhase = 0;
    }
    if (selector->phase != phase) {
        eventTrigger = 0;
        overrideTrigger = 0;
        if (phase == 2) eventTrigger = selector->sideSelections[selector->side].trigger;
        if (phase == 12) eventTrigger = selector->sideSelections[selector->side].trigger;
        if (phase == 4) { overrideTrigger = selector->sideSelections[selector->side].trigger; flaggedPhase = 21; clearPhase = 22; }
        if (phase == 14) { overrideTrigger = selector->sideSelections[selector->side].trigger; flaggedPhase = 23; clearPhase = 24; }
        if (overrideTrigger != 0) sbScheduleCameraPhaseOverride(selector, selector->side, flaggedPhase, clearPhase);
        if (eventTrigger != 0) {
            if (eventTrigger->resolved == 0) {
                sbRequestCameraTrigger(eventTrigger);
                phase = selector->phase;
            } else {
                selector->sideSelections[selector->side].event = eventTrigger->selectedEvent;
            }
        }
        if (phase == 0) { selector->sideSelections[0].event = 6; selector->sideSelections[1].event = 6; }
        if (phase != selector->phase) { selector->phase = phase; changed = 1; }
    }
    return changed;
}

void sbInitCameraPhaseSelector(sbCameraPhaseSelector *selector)
{
    memset(selector, 0, 0x6C);
    selector->sideSelections[0].trigger = (sbCameraTriggerView *)((u8 *)lbl_80346FC8[0]->actorLayout + 0x9C0);
    selector->sideSelections[0].side = 0;
    selector->sideSelections[1].trigger = (sbCameraTriggerView *)((u8 *)lbl_80346FC8[1]->actorLayout + 0x9C0);
    selector->sideSelections[1].side = 1;
    selector->side = 0;
    selector->phase = -1;
    selector->sideSelections[0].event = 6; selector->sideSelections[0].groupId = 0; selector->sideSelections[0].cameraId = 0;
    selector->sideSelections[1].event = 6; selector->sideSelections[1].groupId = 0; selector->sideSelections[1].cameraId = 0;
    selector->previousTimelinePhase = -1; selector->heldPhase = 0; selector->timelinePhase = 0; selector->overridePhase = 0; selector->overrideEntry = 0;
}

#pragma dont_inline on
/* NON_MATCHING: sbScheduleCameraPhaseOverride - Case grouping/order, explicit flag pointers and record-index probes retain two different switch branches and byte addressing. The compiler output preserves the reference's incoming f31 divisor on unsupported modes. */
void sbScheduleCameraPhaseOverride(sbCameraPhaseSelector *selector, s32 side, s32 flaggedPhase, s32 clearPhase)
{
    sbCameraSideSelection *sideSelection;
    register f32 travelSpeed;
    f32 distance;
    selector->overrideDelay = 0;
    selector->overrideRemaining = 0;
    sideSelection = &selector->sideSelections[side];
    switch (sideSelection->event) {
    case 0: case 4: case 6: break;
    default:
        distance = sbGetShipTrackHorizontalDistance(0, 1, 0.0f, 10.0f);
        /* [V] The original and this GC/1.3.2 output divide by incoming f31 for
         * unsupported modes: neither initializes this register on that path.
         * Preserve that defect, rather than inventing a default travelSpeed.
         * [I] A native port must model this ABI state or establish valid modes. */
        switch (sideSelection->event) {
        case 1: case 2: case 3: case 7: travelSpeed = 10.0f; break;
        case 5: travelSpeed = 5.0f; break;
        }
        selector->overrideDelay = (s32)(((4.0f * distance) / travelSpeed) / 5.0f);
        selector->overrideDelay = selector->overrideDelay > 10 ? selector->overrideDelay : 10;
        selector->overrideDelay = selector->overrideDelay < 44 ? selector->overrideDelay : 44;
        if (sideSelection->event == 7) ((s8 *)sideSelection->trigger)[sideSelection->event * 2 + 1] = 1;
        if (((s8 *)sideSelection->trigger)[sideSelection->event * 2 + 1] != 0) selector->pendingOverridePhase = flaggedPhase;
        else selector->pendingOverridePhase = clearPhase;
        selector->overrideEntry = sideSelection;
        break;
    }
}
#pragma dont_inline off

void sbWriteCameraPhaseTable(s16 *phaseTable, s32 *command)
{
    s16 *phaseGroups = (s16 *)((u8 *)phaseTable + command[0] * 0xC80 + command[1] * 0x320 +
                        command[2] * 0x190 + command[3] * 0x32);
    phaseGroups[0] = command[4]; phaseGroups[1] = command[5]; phaseGroups[2] = command[5];
    phaseGroups[3] = command[6]; phaseGroups[4] = command[7];
    phaseGroups[21] = command[8]; phaseGroups[22] = command[9];
    phaseGroups[5] = command[10]; phaseGroups[6] = command[11]; phaseGroups[7] = command[12];
    phaseGroups[8] = command[13]; phaseGroups[9] = command[14]; phaseGroups[10] = command[14];
    phaseGroups[11] = command[15]; phaseGroups[12] = command[15];
    phaseGroups[13] = command[16]; phaseGroups[14] = command[17];
    phaseGroups[23] = command[18]; phaseGroups[24] = command[19];
    phaseGroups[15] = command[20]; phaseGroups[16] = command[21]; phaseGroups[17] = command[22];
    phaseGroups[18] = command[23]; phaseGroups[19] = command[24]; phaseGroups[20] = command[24];
}

#define BOUNDARY(i) ((i) < 28 ? sbCameraPhaseBoundaries[(i)] : sbShipSoundParameters[(i) - 28])
/* NON_MATCHING: sbBuildCameraPhaseLookup - The direct pointer-loop probe is close but crosses the assigned array. Index and split-pointer probes explicitly read the neighboring symbol for the same 510 records, changing dispatch and unrolling. */
void sbBuildCameraPhaseLookup(void)
{
    s32 phase = 0, frame, boundaryIndex = 0;
    s32 phaseStart, phaseEnd;
    lbl_80346F9C = fn_801E1C7C(0xBF4);
    phaseStart = sbCameraPhaseBoundaries[0];
    phaseEnd = sbCameraPhaseBoundaries[1];
    /* [V] All 510 records are built. The final boundary reads cross into the
     * first word of external sbShipSoundParameters; use its symbol explicitly so C does
     * not index beyond the assigned 28-short table. Do not clamp at 500. */
    for (frame = 0; frame < 510; frame++) {
        if (frame >= phaseEnd) {
            phaseStart = BOUNDARY(boundaryIndex + 1);
            phaseEnd = BOUNDARY(boundaryIndex + 2);
            boundaryIndex++;
            phase++;
        }
        lbl_80346F9C[frame * 3 + 1] = (s16)frame - phaseStart;
        lbl_80346F9C[frame * 3 + 2] = (s16)phaseEnd - phaseStart;
        lbl_80346F9C[frame * 3] = phase;
    }
}

s32 sbSelectCameraFromGroup(sbCameraGroupContext *groups, s32 groupId, sbCameraTriggerView *trigger)
{
    sbCameraGroupDefinition *group;
    s32 choiceIndex = 0, adjacentEqualCount, previousCameraId, cameraId, candidateIndex, selectedCameraId;
    groups->selectionMode = 0;
    groups->choiceIndex = 0;
    if (groupId == 0) return 0;
    if (groupId >= 128) { setFirstErrorMessage(sbCameraSelectionIndexErrorFormat, groupId); return 0; }
    groups->requestedGroupId = groupId;
    group = &groups->groups[groupId];
    if (group->defined == 0) return 0;
    previousCameraId = group->cameraIds[0];
    switch (group->selectionMode) {
    case 1: choiceIndex = 0; break;
    case 2: choiceIndex = trigger->bearingSector; break;
    case 4: choiceIndex = trigger->targetSlot; break;
    case 3:
        adjacentEqualCount = 0;
        /* [V] Count adjacent equal pairs, including the first self-comparison;
         * this is not a count of nonzero entries or a uniqueness scan. */
        for (candidateIndex = 0; candidateIndex < 8; candidateIndex++) {
            cameraId = group->cameraIds[candidateIndex];
            if (previousCameraId == cameraId) adjacentEqualCount++;
            previousCameraId = cameraId;
        }
        if (adjacentEqualCount != 0) choiceIndex = (s32)((f32)adjacentEqualCount * (0.000030517578125f * (f32)rand()));
        else choiceIndex = 0;
        break;
    }
    selectedCameraId = group->cameraIds[choiceIndex];
    groups->selectionMode = group->selectionMode;
    groups->choiceIndex = choiceIndex;
    if (selectedCameraId != 0 && *(s32 *)((u8 *)groups->cameraBank + selectedCameraId * 0x214 + 0xC) == 0) {
        setFirstErrorMessage(sbUndefinedCameraErrorFormat, selectedCameraId);
        return 0;
    }
    groups->selectedCameraId = selectedCameraId;
    return selectedCameraId;
}

void sbRegisterCameraGroup(sbCameraGroupContext *groups, s32 *command)
{
    s32 groupId = command[0];
    sbCameraGroupDefinition *group;
    s32 candidateIndex;
    if (groupId >= 128) { setFirstErrorMessage(sbCameraGroupIndexErrorFormat, groupId); return; }
    if (groupId <= 0) return;
    group = &groups->groups[groupId];
    group->groupId = groupId;
    group->defined = 1;
    group->selectionMode = command[1];
    for (candidateIndex = 0; candidateIndex < 8; candidateIndex++) group->cameraIds[candidateIndex] = command[candidateIndex + 2];
    /* [V] Re-registering an existing group accumulates nonzeroRegistrationCount. */
    if (group->cameraIds[0] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[1] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[2] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[3] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[4] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[5] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[6] != 0) group->nonzeroRegistrationCount++;
    if (group->cameraIds[7] != 0) group->nonzeroRegistrationCount++;
}

void sbApplyCameraDefinition(sbCameraDefinition *cameraBank, sbCameraDefinitionCommand *command)
{
    s32 cameraId = command->cameraId;
    if (cameraId >= 128) setFirstErrorMessage(sbCameraDefinitionIndexErrorFormat, cameraId);
    else if (cameraId > 0) sbConfigureCameraDefinition(&cameraBank[cameraId], command);
}

void sbConfigureCameraDefinition(sbCameraDefinition *camera, sbCameraDefinitionCommand *command)
{
    sbCameraMotionView *motion = &camera->motion;
    u8 *sourceTransform, *opposingTransform, *sourceOffset;
    sbCameraShipView *sourceShip;
    UnkTask *targetTask;
    sbCameraTaskWorkView *targetWork;
    s32 parameterIndex, side;
    switch (command->operation) {
    case 0:
        sourceOffset = 0;
        memset(camera, 0, 0x214);
        sbInitCameraMotion(motion);
        camera->defined = 1;
        camera->cameraId = command->cameraId;
        camera->side = command->side;
        camera->targetTaskId = command->targetTaskId;
#ifdef PORT_GUEST
        if (port_naval_scene()) camera->targetTaskId = navalCameraTarget(command->targetTaskId); /* today's ships' */
#endif
        side = camera->side;
        sourceShip = lbl_80346FC8[side];
        if (sourceShip->auxiliaryWork != 0) sourceOffset = sourceShip->auxiliaryWork->modelResource + 0x44;
        sourceTransform = sourceShip->transformResource;
        opposingTransform = lbl_80346FC8[side ^ 1]->transformResource;
        targetTask = mldLookupTaskById(camera->targetTaskId);
        if (targetTask == 0) {
            /* [V] The original dereferences the null targetTask on this error path. */
            targetWork = targetTask->unk24;
            setFirstErrorMessage(sbCameraTargetTaskErrorFormat, targetWork->unk178);
        }
        targetWork = targetTask->unk24;
        sbBindCameraMotionInputs(motion, sourceTransform + 0x38, sourceTransform + 0x44, sourceOffset, targetWork->modelResource + 0x44, opposingTransform + 0x38);
        motion->mode = command->mode;
        for (parameterIndex = 0; parameterIndex < 12; parameterIndex++) motion->parameters[parameterIndex] = command->parameters[parameterIndex];
        break;
    case 1:
        for (parameterIndex = 0; parameterIndex < 12; parameterIndex++) motion->parameterDeltas[parameterIndex] = command->parameters[parameterIndex];
        break;
    }
    sbClampCameraMotionParameters(motion, 1);
    sbSaveCameraMotionParameters(motion);
}
