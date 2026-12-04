#include "game/ship_battle/sb_presentation_events.h"
#include "game/memory.h"
#include "game/ship_battle/sb_trajectory.h"

typedef sbActorEventLayout Layout;
typedef sbWeaponLayoutState Counter;
typedef sbCameraTrigger Trigger;
typedef sbCameraEntry Entry;
typedef sbCameraBlendState Camera;
typedef sbShipActorControl Control;
typedef sbActorWeaponCommand Command;
typedef sbActorWeaponEvent Event;
typedef sbShipActorWork Work;

typedef struct sbLayoutActor {
    UnkTask *task;
    Work *work;
    u8 unk8[8];
    Layout *layout;
    u8 unk14[0x98];
    Work *unkAC;
} sbLayoutActor;

extern sbLayoutActor *lbl_80346FC8[2];
extern s32 lbl_803472BC, lbl_803472C0, lbl_803472B8, lbl_80346FC0;
extern sbSceneAimMask *lbl_80346FD0;
extern sbTrajectories *lbl_80346FD4;
extern sbCameraMotion *lbl_80346F98;
extern s16 *lbl_80346F9C, *lbl_80346FAC;
extern sbCameraGroupContext *lbl_80346FB0;
extern Entry *lbl_80346FB4;
extern sbCameraSample lbl_80306AC8;
extern const char lbl_802B3A78[], lbl_802B3A94[];
extern UnkTask *mldLookupTaskById(u32);
extern s32 sbGetShipModelKind(Work *), sbPrepareCachedStream(s32);
extern void sbStopCachedStream(void), sbStopBankSequence(void), sbLoadSequenceBank(s32, s32);
extern s32 sbFindHitPointFarthestFromHeading(s32, s32);
extern void sbClearHitPointTargets(void), sbSelectHitPoint(s32, s32);
/* [V] The entire callee only computes an address and stores r4 with stb;
 * the original caller passes its signed halfword without zero-extension. */
extern void sbSetTargetHitPoint(s32, s32);
extern void njTranslate(void *, f32, f32, f32);
extern void *memcpy(void *, const void *, u32), *memset(void *, s32, u32);

sbPresentationScratch *lbl_80346FA0;
Camera *sbCameraBlend;
sbCameraPhaseSelector *sbCameraSelector;

#pragma dont_inline on

/* NON_MATCHING: sbUpdateActorLayout - pass 1: typed frame, command and counter loops change address scheduling and register allocation. */
void sbUpdateActorLayout(Layout *layout)
{
    Control *control = layout->control;
    u32 stateEffectId = 0, commandEffectId = 0, effectId = 0;
    s32 attackStarted = 0, i, eventChanged, cameraEventIndex;
    s32 streamIndex, sequenceIndex, unusedParameter;
    s16 previousState, previousCommand;
    Event *event, *previous;
    Command *command;
    Counter *weapon;
    for (i = 7; i >= 1; i--)
        memcpy(&layout->eventHistory[i], &layout->eventHistory[i - 1], 0xD0);
    previousState = layout->state;
    previousCommand = layout->command;
    layout->state = (s16)control->state;
    layout->command = (s16)control->command;
    if (layout->shotPending != 0 && layout->shotAnimationCooldown == 0) {
        layout->shotAnimationPending = 1;
        layout->shotAnimationCooldown = 12;
    }
    layout->shotPending = 0;
    layout->stateChanged = 0;
    layout->commandChanged = 0;
    if (layout->state != previousState) layout->stateChanged = 1;
    if (layout->command != previousCommand) layout->commandChanged = 1;
    if (layout->stateChanged != 0 &&
        (control->state == 4 || control->state == 5 || control->state == 6) &&
        control->command >= 7 && control->command <= 26) {
        layout->cameraTrigger.entries[0].present = 1;
        effectId = sbGetStateLoadableEffectId(control->command);
        if (effectId != 0) {
            layout->pendingEffectId = effectId;
            layout->effectLoadDelay = 1;
        }
        sbGetStateSoundSources(control->command, &streamIndex, &sequenceIndex, &unusedParameter);
        if (sequenceIndex >= 0) {
            layout->pendingBankId = (s32)((u32)sequenceIndex + 0x2DC6C0U);
            layout->bankLoadDelay = 9;
        }
        if (streamIndex >= 0) {
            layout->pendingStreamIndex = streamIndex;
            layout->streamPrepareDelay = 9;
        }
    }
    if ((layout->stateChanged != 0 || layout->commandChanged != 0) && control->state == 1 &&
        (control->command == 3 || control->command == 2))
        layout->cameraTrigger.entries[0].present = 1;
    if (layout->stateChanged != 0)
        stateEffectId = sbGetStatePresentationId(control->state, control->stateVariant);
    memset(&layout->eventHistory[0], 0, 0xD0);
    event = layout->eventHistory[0].weapons;
    previous = layout->eventHistory[1].weapons;
    command = control->weapons;
    weapon = layout->weapons;
    for (i = 0; i < 4; i++, event++, previous++, command++, weapon++) {
        eventChanged = 0;
        event->phase = (s16)command->phase;
        if (event->phase != previous->phase) eventChanged = 1;
        switch (event->phase) {
        case 1:
            event->aiming = 1;
            if (i == 0 || i == 1) {
                switch (weapon->aimCheckPhase) {
                case 1:
                    if (weapon->aimedGunCount == 0 && weapon->aimBlockMask == 0) {
                        if (i == 0) setFirstErrorMessage(lbl_802B3A78, layout->side);
                        if (i == 1) setFirstErrorMessage(lbl_802B3A94, layout->side);
                    }
                    weapon->aimCheckPhase = 2;
                    break;
                case 2:
                    weapon->aimCheckPhase = 0;
                    break;
                }
            }
            if (eventChanged != 0) {
                attackStarted = 1;
                event->attackStarted = 1;
                weapon->aimCheckPhase = 1;
                if (command->presentationIndex != -1) {
                    layout->pendingEffectId = sbGetCommandPresentationId(command->presentationIndex);
                    layout->effectLoadDelay = 1;
                    layout->pendingStreamIndex = sbGetCommandStreamIndex(command->presentationIndex);
                    layout->streamPrepareDelay = 9;
                    cameraEventIndex = 1;
                } else {
                    cameraEventIndex = i + 2;
                }
                layout->cameraTrigger.entries[cameraEventIndex].present = 1;
                layout->cameraTrigger.entries[cameraEventIndex].value = (s8)command->unk10;
            }
            break;
        case 2:
            if (previous->returning == 0) {
                event->firing = 1;
                if (eventChanged != 0) event->fireStarted = 1;
                if (weapon->eventDelay != 0) {
                    if (weapon->eventDelayRemaining != 0) {
                        weapon->eventDelayRemaining = (s16)(weapon->eventDelayRemaining - 1);
                        if (weapon->eventDelayRemaining == 0) {
                            event->returning = 1;
                            event->returnStarted = 1;
                        }
                    }
                    if (event->fireStarted != 0) weapon->eventDelayRemaining = weapon->eventDelay;
                }
            } else {
                event->returning = 1;
            }
            break;
        case 3:
            event->specialFiring = 1;
            if (eventChanged != 0) event->specialFireStarted = 1;
            break;
        case 4: case 5: case 6: case 7:
            event->variant = (s8)(event->phase - 3);
            if (event->specialFiring == 0) {
                event->aiming = 1;
                if (eventChanged != 0) {
                    event->attackStarted = 1;
                    attackStarted = 1;
                    weapon->aimCheckPhase = 1;
                }
            }
            break;
        case 8: case 9: case 10: case 11:
            event->variant = (s8)(event->phase - 7);
            event->firing = 1;
            if (eventChanged != 0) event->fireStarted = 1;
            break;
        }
    }
    if (layout->streamPrepareDelay != 0) {
        layout->streamPrepareDelay = (s32)((u32)layout->streamPrepareDelay - 1U);
        if (layout->streamPrepareDelay == 0) {
            sbPrepareCachedStream(layout->pendingStreamIndex);
            layout->pendingStreamIndex = -1;
        }
    }
    if (layout->bankLoadDelay != 0) {
        layout->bankLoadDelay = (s32)((u32)layout->bankLoadDelay - 1U);
        if (layout->bankLoadDelay == 0) {
            sbLoadSequenceBank(3, layout->pendingBankId);
            layout->pendingBankId = 0;
        }
    }
    if (layout->effectLoadDelay != 0) {
        layout->effectLoadDelay = (s32)((u32)layout->effectLoadDelay - 1U);
        if (layout->effectLoadDelay == 0) {
            sbRequestPresentationEffectGroup(layout->pendingEffectId);
            layout->pendingEffectId = 0;
        }
    }
    if (layout->commandSoundPending != 0 && layout->soundCommandIndex != -1) {
        commandEffectId = sbGetCommandPresentationId(layout->soundCommandIndex);
        sbPlayCommandSound(layout->soundCommandIndex, layout->task, layout->side);
    }
    if (layout->pendingSoundId != 0) sndPlayById(layout->pendingSoundId, layout->task, layout->side);
    effectId = 0;
    if (commandEffectId != 0) effectId = commandEffectId;
    if (stateEffectId != 0) effectId = stateEffectId;
    if (effectId != 0) sbStartAttachedEffect(&layout->attachedEffects[0], effectId);
    if (layout->stateChanged != 0) sbPlayStateSound(control->state, layout->task, layout->side);
    if (attackStarted != 0)
        sbGetRelativeShipYaw(layout->side, layout->side ^ 1,
                     &layout->cameraTrigger.sourceAttackYaw, &layout->cameraTrigger.targetAttackYaw, 68.0f);
    sbResolveCameraTrigger(&layout->cameraTrigger);
}

/* NON_MATCHING: sbClearActorLayoutFrameFlags - pass 1: direct and local-count forms retain extsh. in place of the original cmpwi. */
void sbClearActorLayoutFrameFlags(Layout *layout)
{
    s16 remaining;
    layout->unk20 = 0;
    layout->unk18 = 0;
    layout->pendingSoundId = 0;
    layout->commandSoundPending = 0;
    layout->shotAnimationPending = 0;
    remaining = layout->shotAnimationCooldown;
    if (remaining != 0) layout->shotAnimationCooldown = (s16)(remaining - 1);
}

/* NON_MATCHING: sbResolveCameraTrigger - pass 1: typed trigger entries change the unrolled presence-test register allocation. */
void sbResolveCameraTrigger(Trigger *trigger)
{
    s32 count = 0, first = -1, i;
    sbGetRelativeShipYaw(trigger->side, trigger->side ^ 1,
                 &trigger->sourceEarlyYaw, &trigger->targetEarlyYaw, 12.0f);
    if (trigger->requested != 0 && trigger->resolved == 0) {
        trigger->resolved = 1;
        for (i = 0; i < 7; i++) {
            if (trigger->entries[i].present != 0) {
                if (first < 0) first = i;
                count++;
            }
        }
        if (count == 0) {
            trigger->selectedEvent = 6;
            return;
        }
        if (trigger->sourceAttackYaw >= 0x1555) {
            if (trigger->sourceAttackYaw <= 0x6AAA) trigger->bearingSector = 0;
            else trigger->bearingSector = 3;
        } else if (trigger->sourceAttackYaw <= -0x1555) {
            if (trigger->sourceAttackYaw <= -0x6AAA) trigger->bearingSector = 3;
            else trigger->bearingSector = 1;
        } else {
            trigger->bearingSector = 2;
        }
        sbClearHitPointTargets();
        trigger->targetSlot = (s16)sbFindHitPointFarthestFromHeading(trigger->side ^ 1, trigger->targetAttackYaw);
        sbSelectHitPoint(trigger->side ^ 1, trigger->targetSlot);
        sbSetTargetHitPoint(trigger->side ^ 1, trigger->targetSlot);
        if (count == 1) {
            trigger->selectedEvent = first;
            return;
        }
        trigger->selectedEvent = 7;
    }
}

void sbRequestCameraTrigger(Trigger *trigger)
{
    if (trigger->resolved == 0) trigger->requested = 1;
}

void sbInitCameraTrigger(Trigger *trigger, s16 side)
{
    memset(trigger, 0, 0x30);
    trigger->side = side;
}

/* NON_MATCHING: sbFindGunAimSegments - pass 1: two typed scan forms retain different registers, an extra sign extension and a decrement branch instead of the original CTR loop. */
void sbFindGunAimSegments(Counter *weapon)
{
    s32 i = 0;
    s32 remaining = 129;
    s32 stage = 0;
    s8 previous = -1;
    u8 *sample = (u8 *)weapon->yawCoverage;
    weapon->yawSegmentCount = 0;
    weapon->firstYawStart = 0;
    weapon->firstYawEnd = 0;
    weapon->secondYawStart = 0;
    weapon->secondYawEnd = 0;
    do {
        u8 current = *sample;
        if (previous != (s8)current) {
            switch (stage) {
            case 0:
                if ((s8)current != 0) { weapon->firstYawStart = (s16)i; stage++; }
                break;
            case 1:
                weapon->firstYawEnd = (s16)i;
                stage++;
                weapon->yawSegmentCount = 1;
                break;
            case 2:
                weapon->secondYawStart = (s16)i;
                stage++;
                break;
            case 3:
                weapon->secondYawEnd = (s16)i;
                stage++;
                weapon->yawSegmentCount = 2;
                break;
            }
        }
        previous = (s8)current;
        sample++;
        i++;
    } while (--remaining != 0);
}

/* NON_MATCHING: sbAddGunAimCoverage - pass 1: defined wrapped sums and typed range fill change loop unrolling and registers. */
void sbAddGunAimCoverage(Counter *weapon, u16 value, s32 upper, s32 lower,
                 s32 minimum, s32 maximum, s32 upperOffset, s32 lowerOffset)
{
    s32 angle = value;
    s32 end, start, low, high, i;
    if (angle >= 32768) angle = -(65536 - angle);
    /* [V] Both original srawi/addze pairs divide a wrapped signed word by
     * 512 toward zero. This divisor is nonzero and cannot overflow. */
    end = (s32)((u32)angle + (u32)upper + (u32)upperOffset + 127U) / 512;
    start = (s32)((u32)angle + (u32)lower + (u32)lowerOffset - 127U) / 512;
    if (end > 63) end = 63;
    if (start < -63) start = -63;
    end += 64;
    start += 64;
    /* [V] A nonempty interval necessarily lies within samples 1..127. */
    for (i = start; i <= end; i++) weapon->yawCoverage[i] = 1;
    low = -0x3FFF;
    if (minimum > -0x3FFF) low = minimum;
    high = 0x3FFF;
    if (maximum < 0x3FFF) high = maximum;
    if (weapon->maxPitch > high) high = weapon->maxPitch;
    weapon->maxPitch = high;
    if (weapon->minPitch < low) low = weapon->minPitch;
    weapon->minPitch = low;
}

void sbStopActorPresentation(Layout *layout)
{
    sbStopAttachedEffect(&layout->attachedEffects[0]);
    sbStopCachedStream();
    sbStopBankSequence();
}

void sbUpdateActorEffectTransform(Layout *layout, sbActorMatrix *matrix)
{
    Work *work = lbl_80346FC8[layout->side]->unkAC;
    if (work != 0) {
        sbActorResource *resource = work->resource;
        njTranslate(matrix, resource->position.x, resource->position.y, resource->position.z);
    }
    sbUpdateAttachedEffect(&layout->attachedEffects[0], matrix);
}

/* NON_MATCHING: sbResetActorLayout - pass 1: typed counter resets and nested control pointers change register scheduling. */
void sbResetActorLayout(Layout *layout)
{
    s32 i;
    Counter *weapon = layout->weapons;
    layout->unk20 = 0;
    layout->unk18 = 0;
    layout->pendingSoundId = 0;
    layout->unk22 = 0;
    layout->weapons[0].fireCount = 0;
    layout->weapons[0].attackStartCount = 0;
    layout->weapons[0].aimedGunCount = 0;
    layout->weapons[0].alternationCounter = (s16)lbl_803472C0;
    layout->weapons[1].fireCount = 0;
    layout->weapons[1].attackStartCount = 0;
    layout->weapons[1].aimedGunCount = 0;
    layout->weapons[1].alternationCounter = (s16)lbl_803472C0;
    layout->weapons[2].fireCount = 0;
    layout->weapons[2].attackStartCount = 0;
    layout->weapons[2].aimedGunCount = 0;
    layout->weapons[2].alternationCounter = (s16)lbl_803472C0;
    layout->weapons[3].fireCount = 0;
    layout->weapons[3].attackStartCount = 0;
    layout->weapons[3].aimedGunCount = 0;
    layout->weapons[3].alternationCounter = (s16)lbl_803472C0;
    layout->weapons[2].aimBlockMask = 0;
    layout->weapons[3].aimBlockMask = 0;
    for (i = 0; i < 2; i++, weapon++) weapon->aimBlockMask = sbGetGunAimBlockMask(layout, i);
    memset(layout->eventHistory, 0, 0x680);
    layout->effectLoadDelay = 0;
    layout->pendingEffectId = 0;
    layout->streamPrepareDelay = 0;
    layout->pendingStreamIndex = -1;
    layout->bankLoadDelay = 0;
    layout->pendingBankId = 0;
    layout->commandEffectLatched = 0;
    layout->unk26 = 0;
    layout->soundCommandIndex = -1;
    if (layout != 0 && layout->control != 0 && layout->control->peerTask != 0) {
        Control *control = ((Work *)((UnkTask *)layout->control->peerTask)->unk24)->control;
        control->weapons[0].unk14 = 0;
        control->weapons[1].unk14 = 0;
        control->weapons[2].unk14 = 0;
        control->weapons[3].unk14 = 0;
    }
    layout->resetFrames = 1;
}

/* NON_MATCHING: sbGetGunAimBlockMask - pass 1: typed mask/trajectory indices change the address-generation registers. */
s32 sbGetGunAimBlockMask(Layout *layout, s32 index)
{
    s16 side = layout->side;
    s32 facing = lbl_803472B8;
    sbSceneAimFlags *mask = &lbl_80346FD0[lbl_803472BC].sideFlags[side][lbl_80346FC0];
    sbTrajectoryTrack *track = &lbl_80346FD4->sides[side].tracks[lbl_80346FC0];
    s32 result = 0;
    if (side != 0) facing ^= 1;
    if (facing == 0) {
        if (index == 0 && (mask->facing0 & 2)) result |= 1;
        if (index == 1 && (mask->facing0 & 1)) result |= 2;
    } else {
        if (index == 0 && (mask->facing1 & 2)) result |= 1;
        if (index == 1 && (mask->facing1 & 1)) result |= 2;
    }
    if (facing == 0) {
        if (index == 0 && track->aimBlocked199Limit0 != 0) result |= 1;
        if (index == 1 && track->aimBlocked199Limit1 != 0) result |= 2;
    } else {
        if (index == 0 && track->aimBlocked439Limit0 != 0) result |= 1;
        if (index == 1 && track->aimBlocked439Limit1 != 0) result |= 2;
    }
    return result;
}

s32 sbTryLatchCommandEffect(Layout *layout, Command *command)
{
    if (command->unkC == 6 && command->presentationIndex == -1 && layout->commandEffectLatched == 0) {
        layout->commandEffectLatched = 1;
        return 1;
    }
    return 0;
}

void sbSetWeaponEventDelay(Layout *layout, s32 index, s16 time)
{
    layout->weapons[index].eventDelay = time;
    layout->weapons[index].eventDelayRemaining = 0;
}

/* NON_MATCHING: sbInitActorLayout - pass 1: typed sound-context iteration changes address generation. */
void sbInitActorLayout(Layout *layout, u32 id, s16 side)
{
    UnkTask *task = mldLookupTaskById(id);
    Work *work = task->unk24;
    s32 i;
    sbAttachedEffect *effect;
    memset(layout, 0, 0xA00);
    layout->task = task;
    layout->work = work;
    layout->control = work->control;
    layout->modelKind = (s16)sbGetShipModelKind(work);
    layout->side = side;
    for (i = 0, effect = layout->attachedEffects; i < 2; i++, effect++) sbInitAttachedEffect(effect);
    layout->unk9A4 = 0;
}

void sbFreeCameraSystem(void)
{
    s16 *table;
    memFree(lbl_80346FA0);
    memFree(sbCameraBlend);
    memFree(sbCameraSelector);
    table = lbl_80346FAC;
    memFree(lbl_80346F9C);
    memFree(table);
    memFree(lbl_80346FB0);
    memFree(lbl_80346FB4);
}

/* NON_MATCHING: sbAllocateCameraSystem - pass 1: typed camera-output pointer loop has different unrolling and address temporaries. */
void sbAllocateCameraSystem(void)
{
    Entry *entries = fn_801E1C7C(0x10A00);
    sbCameraGroupContext *context;
    s16 *table;
    sbCameraPhaseSelector *selector;
    Camera *camera;
    sbPresentationScratch *scratch;
    s32 i;
    memset(entries, 0, 0x10A00);
    lbl_80346FB4 = entries;
    context = fn_801E1C7C(0x1A14);
    memset(context, 0, 0x1A14);
    context->cameraBank = (sbCameraDefinition *)entries;
    lbl_80346FB0 = context;
    table = fn_801E1C7C(0x19000);
    memset(table, 0, 0x19000);
    sbBuildCameraPhaseLookup();
    lbl_80346FAC = table;
    selector = fn_801E1C7C(0x6C);
    memset(selector, 0, 0x6C);
    sbCameraSelector = selector;
    entries = lbl_80346FB4;
    camera = fn_801E1C7C(0x260);
    memset(camera, 0, 0x260);
    camera->entries = entries;
    for (i = 1; i < 128; i++)
        camera->samples[i] = (sbCameraSample *)&entries[i].state.eyePosition;
    camera->samples[0] = &lbl_80306AC8;
    sbCameraBlend = camera;
    scratch = fn_801E1C7C(0x1616);
    memset(scratch, 0, 0x1616);
    lbl_80346FA0 = scratch;
}

/* NON_MATCHING: sbUpdateCameraPose - pass 1: typed camera-entry pointers and explicit sample copies change registers and scheduling. */
void sbUpdateCameraPose(sbCameraPose *pose, f32 *fieldOfView, sbActorVector *target)
{
    Camera *camera;
    sbCameraMotion *state;
    f32 x, y, z;
    s32 pitch, yaw, roll;
    lbl_80306AC8.previousTarget[0] = lbl_80306AC8.target[0];
    lbl_80306AC8.previousTarget[1] = lbl_80306AC8.target[1];
    lbl_80306AC8.previousTarget[2] = lbl_80306AC8.target[2];
    x = lbl_80306AC8.position[0];
    y = lbl_80306AC8.position[1];
    z = lbl_80306AC8.position[2];
    pitch = lbl_80306AC8.angles[0];
    yaw = lbl_80306AC8.angles[1];
    roll = lbl_80306AC8.angles[2];
    lbl_80306AC8.target[0] = target->x;
    lbl_80306AC8.target[1] = target->y;
    lbl_80306AC8.target[2] = target->z;
    lbl_80306AC8.previousPosition[0] = x;
    lbl_80306AC8.previousPosition[1] = y;
    lbl_80306AC8.previousPosition[2] = z;
    lbl_80306AC8.position[0] = pose->position.x;
    lbl_80306AC8.position[1] = pose->position.y;
    lbl_80306AC8.position[2] = pose->position.z;
    lbl_80306AC8.previousAngles[0] = pitch;
    lbl_80306AC8.previousAngles[1] = yaw;
    lbl_80306AC8.previousAngles[2] = roll;
    lbl_80306AC8.angles[0] = pose->angles.components[0];
    lbl_80306AC8.angles[1] = pose->angles.components[1];
    lbl_80306AC8.angles[2] = pose->angles.components[2];
    lbl_80306AC8.fieldOfView = 60.0f;
    if (sbUpdateCameraPhase(sbCameraSelector) != 0) {
        sbResolvePhaseCamera(sbCameraSelector, lbl_80346FAC, lbl_80346FB0);
        camera = sbCameraBlend;
        camera->previousIndex = camera->activeIndex;
        camera->activeIndex = sbCameraSelector->cameraId;
        if (camera->previousIndex != camera->activeIndex) {
            if (camera->activeIndex != 0) {
                state = &camera->entries[camera->activeIndex].state;
                sbRestoreCameraMotionParameters(state);
                sbResetCameraMotionHistory(state);
            }
            camera->blendRemaining = 0;
            camera->blendDuration = 0;
        } else {
            camera->blendRemaining = 0;
            camera->blendDuration = 0;
            camera->previousIndex = 0;
        }
    }
    camera = sbCameraBlend;
    if (camera->blendRemaining != 0) camera->blendRemaining = (s32)((u32)camera->blendRemaining - 1U);
    if (camera->activeIndex != 0) sbUpdateCameraMotion(&camera->entries[camera->activeIndex].state, 1);
    if (camera->previousIndex != 0) sbUpdateCameraMotion(&camera->entries[camera->previousIndex].state, 1);
    lbl_80346F98 = &sbCameraBlend->entries[sbCameraBlend->activeIndex].state;
    sbBlendCameraSamples((sbCameraBlendView *)sbCameraBlend);
    pose->position.x = sbCameraBlend->output.position[0];
    pose->position.y = sbCameraBlend->output.position[1];
    pose->position.z = sbCameraBlend->output.position[2];
    pose->angles.components[0] = sbCameraBlend->output.angles[0];
    pose->angles.components[1] = sbCameraBlend->output.angles[1];
    pose->angles.components[2] = sbCameraBlend->output.angles[2];
    *fieldOfView = sbCameraBlend->output.fieldOfView;
}

void sbResetCameraScenePhase(void)
{
    memset(lbl_80346FA0, 0, 0x1616);
    sbInitCameraPhaseSelector(sbCameraSelector);
    sbInitCameraTrigger(&lbl_80346FC8[0]->layout->cameraTrigger, 0);
    sbInitCameraTrigger(&lbl_80346FC8[1]->layout->cameraTrigger, 1);
}
