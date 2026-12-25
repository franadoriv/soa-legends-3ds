#include "game/camera/camera_control.h"
#include "game/controller.h"
#ifdef PORT_GUEST
#include "port_first_person.h"
#endif

/* Pass 1: all 40 suffix bodies are preserved from the reviewed candidate.
 * Only the private load state is defined here; shared camera/math and
 * small state remain external. Compiler switches use normal C.
 * The faithful link retains the original assembly. */

void soundBuildStvSampPath(char *);
u8 mapGetBattleSoundSampleId(void);
f32 fldPlayerGetEyeHeight(void);
void debugPrintf(const char *format, ...);
s32 partyHpMeetsThresholds(void);
void sndStopHandle(u32);
s32 sndQueueMusicSequence(s32, s32, s32);
UnkTask * taskCreateAfterParent(UnkTask *, UnkTaskCallback);
extern s8 lbl_8030A5D4[];
extern s32 lbl_803472E8;
extern s32 lbl_8034757C;
extern UnkTask * lbl_80347588;
void *fn_801E1C7C(u32);
void memFree(void *);
s32 mapGetBattleEntryKind(void);                                  /* extern */
extern u32 lbl_80346C50;
extern s32 lbl_80346C54;
extern u32 lbl_80346C58;
extern u32 lbl_80346C5C;
extern void *lbl_80346C60;
extern void *lbl_80346C64;
extern s32 lbl_80346C68;
extern s32 lbl_803473DC;
extern s32 lbl_803473F4;
extern s32 lbl_803473F8;
extern s32 lbl_80347408;
extern s32 lbl_803474A8;


BattleSoundLoadState soundBattleEntryLoad;

/* NON_MATCHING: cameraInit - pass 1: bounded mode branches and render-structure copy change scheduling. */
void cameraInit(UnkTask *task, CameraState *camera) {
    CameraCollider *unusedCollider1;
    CameraCollider *unusedCollider2;
    CameraCollider *testCollider;
    s16 mode;
    CameraParameters *parameters;

    camera->testCollider = colliderCreateSphere(&lbl_802DFFD8.sphere);
    camera->testCollider->mask = 0x2800;
    testCollider = camera->testCollider;
    testCollider->kind = 2;
    camera->collider = colliderCreateCapsule(&lbl_802DFFD8.capsule);
    camera->collider->mask = 0x2800;
    camera->collider->kind = 2;
    camera->collider->position = &camera->desired;
    camera->collider->callback = cameraColliderAcceptKind1;
    colliderListInsert(camera->collider);
    colliderUpdateWorldShapes(camera->collider);
    camera->actorTask = 0;
    if ((s16) lbl_80346C3C == 1) {
#ifdef PORT_GUEST
        portFirstPersonCameraKept(camera);
#endif
        mode = camera->mode;
        if (mode == 7) {
            camera->targetMotion = 0;
            camera->positionMotion = 0;
            camera->transition = 0;
            if (camera->collider != 0)
                camera->collider->flags |= 0x8000;
        } else if (mode >= 0 && mode < 15 && mode != 1) {
            if (camera->collider != 0)
                camera->collider->flags |= 0x8000;
        }
        task->unk19[0] = 2;
    } else {
        camera->collider->flags = -0x8000;
        camera->render = lbl_8031191C;
        camera->render.mode = 3;
        camera->render.next = 2;
        camera->render.scale.z = 0.0f;
        camera->render.scale.x = 0.0f;
        camera->render.scale.y = 0.0f;
        camera->render.position.z = 0.0f;
        camera->render.angles.z = 0;
        camera->render.angles.y = 0;
        camera->render.angles.x = 0;
        camera->render.position.x = 0.0f;
        camera->render.position.y = 0.0f;
        camera->transition = 0;
        camera->nextTransition = 0;
        camera->speed = 0.5f;
        camera->angleStep = 0x100;
        camera->timer = 0x78;
        camera->flags = 0;
        camera->mode = 0;
        camera->unkA = 0;
        if ((s8) (u8) *lbl_8030A5D4 == 0) {
            parameters = &lbl_802E0084;
            lbl_802E0084.mode = 0xE;
            parameters->fields = 0;
            parameters->flags = 0;
        }
        task->unk19[0] = 1;
    }
    camera->saved.mode = 0;
    lbl_80346C3C = 2;
}

void cameraStartTransition(CameraState *camera, s16 transition, s16 nextTransition) {
    camera->transition = transition;
    camera->nextTransition = nextTransition;
    camera->speed = lbl_80348BA4;
    camera->angleStep = 0x100;
    camera->timer = 0x78;
}

/* NON_MATCHING: cameraUpdateTransition - pass 1: explicit low-word products and wrapped angle steps change generated switch/local layout. */
void cameraUpdateTransition(CameraState *camera) {
    vecAngles3 lookAtAngles;
    f32 speed;
    f32 speed2;
    f32 speed3;
    f32 speed4;
    s16 transition;
    s16 timer;
    s16 timer2;
    s16 timer3;
    s16 timer4;
    s32 scaledPitchStep;
    s32 scaledYawStep;
    s32 scaledLookPitchStep;
    s32 scaledLookYawStep;
    s32 positionReached;
    s32 angleStep;
    s32 angleStep2;
    s32 angleStep3;
    s32 angleStep4;
    s32 currentPitch;
    s32 currentYaw;
    s32 currentLookPitch;
    s32 currentLookYaw;
    s32 deltaPitch;
    s32 deltaYaw;
    s32 deltaLookPitch;
    s32 deltaLookYaw;
    s32 stepPitch;
    s32 stepYaw;
    s32 stepLookPitch;
    s32 stepLookYaw;
    s32 resultPitch;
    s32 resultYaw;
    s32 resultLookPitch;
    s32 resultLookYaw;

    transition = camera->transition;
    if ((u32) transition <= 7U) {
        switch (transition) {
        case 1:
            camera->render.roll = cameraCalcRollFromAngles(&camera->angles, &camera->up);
            cameraSubmitRequest(&camera->position, &camera->angles, &camera->render);
            camera->moving.x = camera->position.x;
            camera->moving.y = camera->position.y;
            camera->moving.z = camera->position.z;
            return;
        case 2:
            currentPitch = camera->movingAngles.x;
            resultPitch = camera->angles.x;
            stepPitch = camera->angleStep;
            deltaPitch = (u16) ((u32) resultPitch + (0x8000 - (u16) currentPitch)) - 0x8000;
            if (deltaPitch == 0) {

            } else {
                if (deltaPitch < 0) {
                    deltaPitch = -deltaPitch;
                    stepPitch = (s32) (0U - (u32) stepPitch);
                }
                if (deltaPitch >= 0x1000) {
                    resultPitch = (s32) ((u32) currentPitch + (u32) stepPitch);
                } else {
                    scaledPitchStep = (s32) ((u32) stepPitch * (u32) deltaPitch) / 4096;
                    if (scaledPitchStep != 0) {
                        resultPitch = (s32) ((u32) currentPitch + (u32) scaledPitchStep);
                    }
                }
            }
            camera->movingAngles.x = resultPitch;
            currentYaw = camera->movingAngles.y;
            resultYaw = camera->angles.y;
            stepYaw = camera->angleStep;
            deltaYaw = (u16) ((u32) resultYaw + (0x8000 - (u16) currentYaw)) - 0x8000;
            if (deltaYaw == 0) {

            } else {
                if (deltaYaw < 0) {
                    deltaYaw = -deltaYaw;
                    stepYaw = (s32) (0U - (u32) stepYaw);
                }
                if (deltaYaw >= 0x1000) {
                    resultYaw = (s32) ((u32) currentYaw + (u32) stepYaw);
                } else {
                    scaledYawStep = (s32) ((u32) stepYaw * (u32) deltaYaw) / 4096;
                    if (scaledYawStep != 0) {
                        resultYaw = (s32) ((u32) currentYaw + (u32) scaledYawStep);
                    }
                }
            }
            camera->movingAngles.y = resultYaw;
            if ((vecMoveTowardTarget(&camera->moving, &camera->position, camera->speed, 8.0f) != 0) && ((s32) camera->movingAngles.x == (s32) camera->angles.x) && ((s32) camera->movingAngles.y == (s32) camera->angles.y)) {
                camera->transition = camera->nextTransition;
            }
            camera->render.roll = cameraCalcRollFromAngles(&camera->movingAngles, &camera->up);
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            speed = camera->speed;
            if (((speed < 4.0f) || ((s16) camera->timer == 0)) && (speed < 12.0f)) {
                camera->speed += 0.5f;
            }
            angleStep = camera->angleStep;
            if (angleStep < 0x600) {
                camera->angleStep = angleStep + 0x100;
            }
            timer = camera->timer;
            if (timer > 0) {
                camera->timer = timer - 1;
                return;
            }
            break;
        case 3:
            if (vecMoveTowardTarget(&camera->moving, &camera->position, camera->speed, 8.0f) != 0) {
                camera->transition = camera->nextTransition;
            }
            camera->render.roll = cameraCalcLookAtAnglesAndRoll(&camera->movingAngles, &camera->lookAt, &camera->moving, &camera->up);
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            speed2 = camera->speed;
            if (((speed2 < 4.0f) || ((s16) camera->timer == 0)) && (speed2 < 12.0f)) {
                camera->speed += 0.5f;
            }
            angleStep2 = camera->angleStep;
            if (angleStep2 < 0x600) {
                camera->angleStep = angleStep2 + 0x100;
            }
            timer2 = camera->timer;
            if (timer2 > 0) {
                camera->timer = timer2 - 1;
                return;
            }
            break;
        case 4:
            positionReached = vecMoveTowardTarget(&camera->moving, &camera->position, camera->speed, 8.0f);
            camera->render.roll = cameraCalcLookAtAnglesAndRoll(&lookAtAngles, &camera->lookAt, &camera->moving, &camera->up);
            currentLookPitch = camera->movingAngles.x;
            resultLookPitch = (s32) lookAtAngles.x;
            stepLookPitch = camera->angleStep;
            deltaLookPitch = (u16) ((u32) resultLookPitch + (0x8000 - (u16) currentLookPitch)) - 0x8000;
            if (deltaLookPitch == 0) {

            } else {
                if (deltaLookPitch < 0) {
                    deltaLookPitch = -deltaLookPitch;
                    stepLookPitch = (s32) (0U - (u32) stepLookPitch);
                }
                if (deltaLookPitch >= 0x1000) {
                    resultLookPitch = (s32) ((u32) currentLookPitch + (u32) stepLookPitch);
                } else {
                    scaledLookPitchStep = (s32) ((u32) stepLookPitch * (u32) deltaLookPitch) / 4096;
                    if (scaledLookPitchStep != 0) {
                        resultLookPitch = (s32) ((u32) currentLookPitch + (u32) scaledLookPitchStep);
                    }
                }
            }
            camera->movingAngles.x = resultLookPitch;
            currentLookYaw = camera->movingAngles.y;
            resultLookYaw = lookAtAngles.y;
            stepLookYaw = camera->angleStep;
            deltaLookYaw = (u16) ((u32) resultLookYaw + (0x8000 - (u16) currentLookYaw)) - 0x8000;
            if (deltaLookYaw == 0) {

            } else {
                if (deltaLookYaw < 0) {
                    deltaLookYaw = -deltaLookYaw;
                    stepLookYaw = (s32) (0U - (u32) stepLookYaw);
                }
                if (deltaLookYaw >= 0x1000) {
                    resultLookYaw = (s32) ((u32) currentLookYaw + (u32) stepLookYaw);
                } else {
                    scaledLookYawStep = (s32) ((u32) stepLookYaw * (u32) deltaLookYaw) / 4096;
                    if (scaledLookYawStep != 0) {
                        resultLookYaw = (s32) ((u32) currentLookYaw + (u32) scaledLookYawStep);
                    }
                }
            }
            camera->movingAngles.y = resultLookYaw;
            if ((positionReached != 0) && ((s32) lookAtAngles.x == (s32) camera->movingAngles.x) && (lookAtAngles.y == (s32) camera->movingAngles.y)) {
                camera->transition = camera->nextTransition;
            }
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            speed3 = camera->speed;
            if (((speed3 < 4.0f) || ((s16) camera->timer == 0)) && (speed3 < 12.0f)) {
                camera->speed += 0.5f;
            }
            angleStep3 = camera->angleStep;
            if (angleStep3 < 0x600) {
                camera->angleStep = angleStep3 + 0x100;
            }
            timer3 = camera->timer;
            if (timer3 > 0) {
                camera->timer = timer3 - 1;
                return;
            }
            break;
        case 5:
            camera->render.roll = cameraCalcRollFromAngles(&camera->movingAngles, &camera->up);
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            return;
        case 6:
            camera->moving.x = camera->position.x;
            camera->moving.y = camera->position.y;
            camera->moving.z = camera->position.z;
            camera->render.roll = cameraCalcLookAtAnglesAndRoll(&camera->movingAngles, &camera->lookAt, &camera->moving, &camera->up);
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            return;
        case 7:
            if (vecMoveTowardTarget(&camera->moving, &camera->position, camera->speed, 8.0f) != 0) {
                camera->transition = camera->nextTransition;
            }
            camera->render.roll = cameraCalcLookAtAnglesAndRoll(&camera->movingAngles, &camera->lookAt, &camera->moving, &camera->up);
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            speed4 = camera->speed;
            if (((speed4 < 4.0f) || ((s16) camera->timer == 0)) && (speed4 < 12.0f)) {
                camera->speed += 0.5f;
            }
            angleStep4 = camera->angleStep;
            if (angleStep4 < 0x600) {
                camera->angleStep = angleStep4 + 0x100;
            }
            timer4 = camera->timer;
            if (timer4 > 0) {
                camera->timer = timer4 - 1;
            }
            break;
        }
    }
}

/* NON_MATCHING: cameraTaskUpdate - Startup branch folding and cleanup register allocation remain different after a bounded permuter run and source probes. */
void cameraTaskUpdate(UnkTask *task) {
    CameraCollider *collider;
    s16 mode;
    u8 taskPhase;
    CameraState *camera;
    CameraCollider *testCollider;

    camera = task->unk24;
    if (lbl_80346750) {
        task->unk19[0] = 0xFF;
        goto block_11;
    }
    taskPhase = task->unk19[0];
    if ((taskPhase == 0xFE) || (taskPhase == 0)) {
        if (((s8) (u8) lbl_802E0084.mode >= 0) || ((s16) lbl_80346C3C == 1)) {
            if ((CameraActor *) lbl_80347450 != 0) {
                cameraInit(task, (CameraState *) camera);
                camera->render.mode = 0;
                goto block_9;
            }
        }
    } else {
block_9:
        if ((s8) (u8) lbl_802E0084.mode >= 0) {
            cameraApplyParameters((CameraState *) camera, &lbl_802E0084);
            lbl_802E0084.mode = -1;
            lbl_802E0084.fields = 0;
            lbl_802E0084.flags = 0;
        }
block_11:
        taskPhase = task->unk19[0];
        switch ((s32) taskPhase) {
        case 1:
            if (camera->mode) {
                camera->movement = 0;
                task->unk19[0] = 2;
            } else {
                camera->moving.x = (f32) lbl_80311970.position.x;
                camera->moving.y = (f32) lbl_80311970.position.y;
                camera->moving.z = (f32) lbl_80311970.position.z;
                camera->movingAngles.x = (s32) (u16) lbl_80311970.angles.x;
                camera->movingAngles.y = (s32) (u16) lbl_80311970.angles.y;
                camera->movingAngles.z = (s32) (u16) lbl_80311970.angles.z;
                camera->render.mode = 7;
                cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
                return;
            }
        case 2:
            mode = camera->mode;
            if ((mode != 0) && (mode < 0xF)) {
                lbl_802E0004[mode]((CameraState *) camera);
                cameraUpdateTransition((CameraState *) camera);
                camera->render.mode = 3;
                return;
            }
            camera->moving.x = (f32) lbl_80311970.position.x;
            camera->moving.y = (f32) lbl_80311970.position.y;
            camera->moving.z = (f32) lbl_80311970.position.z;
            camera->movingAngles.x = (s32) (u16) lbl_80311970.angles.x;
            camera->movingAngles.y = (s32) (u16) lbl_80311970.angles.y;
            camera->movingAngles.z = (s32) (u16) lbl_80311970.angles.z;
            cameraSubmitRequest(&camera->moving, &camera->movingAngles, &camera->render);
            task->unk19[0] = 1;
            return;
        default:
            collider = camera->collider;
            if (collider != 0) {
                colliderDestroy(collider);
                camera->collider = 0;
            }
            testCollider = camera->testCollider;
            if (testCollider != 0) {
                memFree(testCollider);
                camera->testCollider = 0;
            }
            lbl_802E0084.mode = -1;
            lbl_80346C3C = 0;
            lbl_802E0084.fields = 0;
            lbl_802E0084.flags = 0;
            lbl_80346750 = 1;
            task->unk24 = 0;
            task->unk18 |= 0x40;
            return;
        }
    }
}

/* NON_MATCHING: cameraSetGridView - pass 1: signed-byte extension uses different registers. */
void cameraSetGridView(s32 view) {
    lbl_802E0084.unk60 = (s8) view;
    lbl_802E0084.fields |= 0x1000;
}

void cameraSetFramingActor(s16 actorId, f32 framingScale, f32 minimumDistance) {
    f32 clampedScale;
    f32 clampedMinimumDistance;

    clampedScale = framingScale;
    clampedMinimumDistance = minimumDistance;
    lbl_802E0084.unk60 = actorId;
    lbl_802E0084.fields |= 0x1000;

    if (lbl_80348B58 >= clampedScale) {
        clampedScale = lbl_80348B80;
    }
    lbl_802E0084.unk54 = clampedScale;
    if (lbl_80348B80 > clampedMinimumDistance) {
        clampedMinimumDistance = lbl_80348B80;
    }
    lbl_802E0084.limit = clampedMinimumDistance;
}

void cameraSetTrackedActor(s16 actorId, f32 height) {
    lbl_802E0084.unk60 = actorId;
    lbl_802E0084.fields |= 0x1000;
    lbl_802E0084.unk64 = height;
}

void cameraSetTargetMotion(s16 objectId, s16 motionIndex, f32 speed) {
    lbl_802E0084.targetMotionObjectId = objectId;
    lbl_802E0084.fields |= 0x2000;
    lbl_802E0084.targetMotionIndex = motionIndex;
    lbl_802E0084.targetMotionSpeed = speed;
}

void cameraSetPositionMotion(s16 objectId, s16 motionIndex, f32 speed) {
    lbl_802E0084.unk60 = objectId;
    lbl_802E0084.fields |= 0x1000;
    lbl_802E0084.unk62 = motionIndex;
    lbl_802E0084.unk64 = speed;
}

void cameraSetOuterFollowRadius(f32 radius) {
    lbl_802E0084.outerFollowRadius = radius;
    lbl_802E0084.fields |= 0x80;
}

void cameraSetInnerFollowRadius(f32 radius) {
    lbl_802E0084.innerFollowRadius = radius;
    lbl_802E0084.fields |= 0x40;
}

void cameraSetPitch(s16 pitch) {
    lbl_802E0084.pitch = (u16) pitch;
    lbl_802E0084.fields |= 0x400;
}

void cameraSetYawOffset(s16 yawOffset) {
    lbl_802E0084.yawOffset = (u16) yawOffset;
    lbl_802E0084.fields |= 0x200;
}

void cameraSetCollisionSearchSteps(s16 steps) {
    lbl_802E0084.unk62 = steps;
    lbl_802E0084.fields |= 0x1000;
}

void cameraSetCollisionSearchDistances(f32 horizontalRange, f32 verticalRange) {
    lbl_802E0084.unk54 = horizontalRange;
    lbl_802E0084.fields |= 0x800;
    lbl_802E0084.limit = verticalRange;
}

void cameraSetDistanceLimit(f32 limit) {
    lbl_802E0084.limit = limit;
    lbl_802E0084.fields |= 0x800;
}

void cameraSetOrbitDistance(f32 distance) {
    lbl_802E0084.unk54 = distance;
    lbl_802E0084.fields |= 0x100;
}

void cameraSetAngles(s32 pitch, s32 yaw, s32 roll) {
    lbl_802E0084.angles.x = pitch;
    lbl_802E0084.fields |= 0x20;
    lbl_802E0084.angles.y = yaw;
    lbl_802E0084.angles.z = roll;
}

void cameraSetDisplacement(f32 x, f32 y, f32 z) {
    lbl_802E0084.displacement.x = x;
    lbl_802E0084.fields |= 0x10;
    lbl_802E0084.displacement.y = y;
    lbl_802E0084.displacement.z = z;
}

void cameraSetPosition(f32 x, f32 y, f32 z) {
    lbl_802E0084.position.x = x;
    lbl_802E0084.fields |= 8;
    lbl_802E0084.position.y = y;
    lbl_802E0084.position.z = z;
}

void cameraSetTargetOffset(f32 x, f32 y, f32 z) {
    lbl_802E0084.offset.x = x;
    lbl_802E0084.fields |= 4;
    lbl_802E0084.offset.y = y;
    lbl_802E0084.offset.z = z;
}

void cameraSetTargetPosition(f32 x, f32 y, f32 z) {
    lbl_802E0084.target.x = x;
    lbl_802E0084.fields |= 2;
    lbl_802E0084.target.y = y;
    lbl_802E0084.target.z = z;
}

void cameraBeginModeRequest(s8 mode) {
    lbl_802E0084.mode = mode;
    lbl_802E0084.fields = 0;
    lbl_802E0084.flags = 0;
}

void cameraRequestSavedState(void) {
    lbl_802E0084.mode = 0xF;
    lbl_802E0084.fields = 0;
}

void cameraCancelModeRequest(void) {
    lbl_802E0084.mode = -1;
    lbl_802E0084.fields = 0;
    lbl_802E0084.flags = 0;
}

void cameraSetPitchAdjustmentDisabled(s8 disabled) {
    if (disabled == 0) {
        lbl_802E0084.flags |= 2;
        return;
    }
    lbl_802E0084.flags &= 0xFFFFFFFD;
}

void cameraSetInstantTransition(s8 instant) {
    if (instant != 0) {
        lbl_802E0084.flags |= 1;
        return;
    }
    lbl_802E0084.flags &= 0xFE;
}

void cameraSetFirstPersonAllowed(s32 allowed) {
    if (allowed == 0) {
        lbl_80302F18.flags |= 8;
        return;
    }
    lbl_80302F18.flags &= 0xFFFFFFF7;
}

void cameraRestoreSavedState(CameraState *camera) {
    s16 mode;
    u16 pitch;

    if ((s8) (u8) camera->saved.mode >= 0xF) {
        debugPrintf(lbl_802B0D8C);
    }
    camera->mode = (s16) (s8) (u8) camera->saved.mode;
    mode = camera->mode;
    if ((mode != 0) && (mode != 7)) {
        camera->flags = (s16) camera->saved.flags;
        camera->unkE6 = camera->saved.unk2;
        camera->target.x = camera->saved.target.x;
        camera->target.y = camera->saved.target.y;
        camera->target.z = camera->saved.target.z;
        camera->offset.x = camera->saved.offset.x;
        camera->offset.y = camera->saved.offset.y;
        camera->offset.z = camera->saved.offset.z;
        camera->yaw = camera->saved.yaw;
        camera->displacement.x = camera->saved.displacement.x;
        camera->displacement.y = camera->saved.displacement.y;
        camera->displacement.z = camera->saved.displacement.z;
        camera->desired.x = camera->saved.position.x;
        camera->desired.y = camera->saved.position.y;
        camera->desired.z = camera->saved.position.z;
        camera->desiredAngles.x = camera->saved.angles.x;
        camera->desiredAngles.y = camera->saved.angles.y;
        camera->desiredAngles.z = camera->saved.angles.z;
        anglesToForwardUpVectors(&camera->forward, &camera->up, &camera->saved.basis);
        camera->distance = camera->saved.distance;
        camera->yawOffset = (s32) camera->saved.yawOffset;
        pitch = camera->saved.pitch;
        camera->pitch = (s32) pitch;
        camera->adjustedPitch = (s32) pitch;
        camera->limit = camera->saved.limit;
    } else {
        camera->mode = 0;
    }
    camera->flags |= 4;
}

void cameraSaveState(CameraState *camera) {
    s16 mode;

    mode = camera->mode;
    if (mode != 0) {
        camera->saved.mode = (s8) mode;
        camera->saved.flags = camera->flags & 0xA;
        camera->saved.unk2 = camera->unkE6;
        if ((s16) camera->mode == 6) {
            camera->saved.target.x = camera->smooth.position.x;
            camera->saved.target.y = camera->smooth.position.y;
            camera->saved.target.z = camera->smooth.position.z;
        } else {
            camera->saved.target.x = camera->target.x;
            camera->saved.target.y = camera->target.y;
            camera->saved.target.z = camera->target.z;
        }
        camera->saved.offset.x = camera->offset.x;
        camera->saved.offset.y = camera->offset.y;
        camera->saved.offset.z = camera->offset.z;
        camera->saved.yaw = camera->yaw;
        camera->saved.displacement.x = camera->displacement.x;
        camera->saved.displacement.y = camera->displacement.y;
        camera->saved.displacement.z = camera->displacement.z;
        camera->saved.position.x = camera->desired.x;
        camera->saved.position.y = camera->desired.y;
        camera->saved.position.z = camera->desired.z;
        camera->saved.angles.x = camera->desiredAngles.x;
        camera->saved.angles.y = camera->desiredAngles.y;
        camera->saved.angles.z = camera->desiredAngles.z;
        vecAnglesFromForwardUp(&camera->saved.basis, &camera->forward, &camera->up);
        camera->saved.distance = camera->distance;
        camera->saved.yawOffset = (u16) camera->yawOffset;
        camera->saved.pitch = (u16) camera->pitch;
        camera->saved.limit = camera->limit;
    } else {
        camera->saved.mode = 0;
    }
    camera->flags &= 0xFFFFFFFB;
}

s32 cameraColliderAcceptKind1(CameraCollider *cameraCollider, CameraCollider *otherCollider) {
    return otherCollider->kind == 1;
}

s32 angleDiffWrapped16(s32 targetAngle, s32 currentAngle) {
    return (u16) ((u32) targetAngle + (0x8000 - (u16) currentAngle)) - 0x8000;
}

s8 cameraGetActiveMode(void) {
    s16 mode;

    mode = -1;
    if ((s16) lbl_80346C3C == 2) {
        mode = lbl_80302F18.mode;
    }
    return (s8) mode;
}

void cameraRequestTaskStop(void) {
    lbl_80346750 = 1;
}

s32 cameraCreateTask(void) {
    UnkTask *task;
    s32 created;

    if (lbl_80346750 == 0) {
        return 0;
    }
    lbl_80346C40 = 0;
    created = 0;
    task = taskCreateAfterParent(lbl_80347588, cameraTaskUpdate);
    if (task != 0) {
        created = 1;
        task->unk24 = &lbl_80302F18;
        lbl_80302F18.collider = 0;
        lbl_80302F18.testCollider = 0;
        lbl_80346750 = 0;
    }
    return created;
}

void cameraPreserveStateOnInit(void) {
    lbl_80346C3C = 1;
}

/* NON_MATCHING: cameraResetTaskState - pass 1: register allocation or literal relocation differs in typed draft. */
void cameraResetTaskState(void) {
    lbl_802E0084.mode = -1;
    lbl_80346C3C = 0;
    lbl_80346750 = 1;
    lbl_802E0084.fields = 0;
    lbl_802E0084.flags = 0;
}

/* NON_MATCHING: soundUpdateBattleEntryLoad - pass 1: typed switch and local layout differ; all dispatch cases reviewed. */
s32 soundUpdateBattleEntryLoad(void) {
    s32 done = 0;
    s32 hpThresholdState;
    u32 nextPhase;
    switch (lbl_80346C50) {
    case 0:
        soundStartBattleEntrySampleLoad();
        nextPhase = lbl_80346C50 + 1;
        lbl_80346C50 = nextPhase;
        if (nextPhase > 6) lbl_80346C50 = 6;
        break;
    case 1:
        if (DVDGetCommandBlockStatus(&soundBattleEntryLoad.battleFile) == 0) {
            DVDClose(&soundBattleEntryLoad.battleFile);
            sndLoadBankWithSamples(soundBattleEntryLoad.battlePath, lbl_80346C64, lbl_80346C5C);
            nextPhase = lbl_80346C50 + 1;
            lbl_80346C50 = nextPhase;
            if (nextPhase > 6) lbl_80346C50 = 6;
        }
        break;
    case 2:
        DVDOpen(soundBattleEntryLoad.stvPath, &soundBattleEntryLoad.stvFile);
        lbl_80346C58 = (soundBattleEntryLoad.stvFile.length + 31) & ~31;
        lbl_80346C60 = fn_801E1C7C(lbl_80346C58);
        DVDReadAsyncPrio(&soundBattleEntryLoad.stvFile, lbl_80346C60, lbl_80346C58, 0, 0, 2);
        nextPhase = lbl_80346C50 + 1;
        lbl_80346C50 = nextPhase;
        if (nextPhase > 6) lbl_80346C50 = 6;
        break;
    case 3:
        if (DVDGetCommandBlockStatus(&soundBattleEntryLoad.stvFile) == 0) {
            DVDClose(&soundBattleEntryLoad.stvFile);
            nextPhase = lbl_80346C50 + 1;
            lbl_80346C50 = nextPhase;
            if (nextPhase > 6) lbl_80346C50 = 6;
            sndLoadBankWithSamples(soundBattleEntryLoad.stvPath, lbl_80346C60, lbl_80346C58);
            lbl_803472E8 = 0;
            if (mapGetBattleEntryKind() == 2 && lbl_803474A8 == 1) {
                hpThresholdState = partyHpMeetsThresholds();
                if (lbl_80346C54 == 1) {
                    sndQueueMusicSequences(0, 9, 4, 12, 4, 0, 4, 1, 4, 2, 4, 3, 4, 4, 4, 5, 4, 6, 4, 7);
                    lbl_803472E8 = 1;
                } else if (hpThresholdState == 1) {
                    sndQueueMusicSequences(0, 5, 4, 9, 4, 0, 4, 1, 4, 2, 4, 3);
                } else if (hpThresholdState == 0) {
                    sndQueueMusicSequences(0, 3, 4, 8, 4, 4, 4, 5);
                }
            } else {
                sndStopHandle(1);
                sndQueueMusicSequence(0, 4, 0);
            }
        }
        break;
    case 4:
        nextPhase = lbl_80346C50 + 1;
        lbl_80346C50 = nextPhase;
        if (nextPhase > 6) lbl_80346C50 = 6;
        break;
    case 5:
        nextPhase = lbl_80346C50 + 1;
        lbl_80346C50 = nextPhase;
        if (nextPhase > 6) lbl_80346C50 = 6;
        break;
    case 6:
        done = 1;
        break;
    }
    return done;
}

/* NON_MATCHING: soundStartBattleEntrySampleLoad - pass 1: signed-byte result lifetime and typed loader/format addressing change registers; wrapped alignment and asynchronous read retained. */
void soundStartBattleEntrySampleLoad(void) {
    s8 sampleId;
    s8 mapSampleId;
    u32 alignedSize;
    void *sampleBuffer;

    mapSampleId = mapGetBattleSoundSampleId();
    sampleId = mapSampleId;
    lbl_80346C68 = (s32) sampleId;
    if (((u32) sampleId == 0x3CU) || ((u32) sampleId == 0x3EU)) {
        lbl_803474A8 = 1;
        if ((u32) sampleId == 0x3EU) {
            lbl_80346C54 = 1;
        } else {
            lbl_80346C54 = 0;
        }
    } else {
        lbl_803474A8 = 0;
    }
    sprintf(soundBattleEntryLoad.battlePath, lbl_802B0DB0, sampleId);
    DVDOpen(soundBattleEntryLoad.battlePath, &soundBattleEntryLoad.battleFile);
    soundBuildStvSampPath(soundBattleEntryLoad.stvPath);
    lbl_80346C60 = 0;
    alignedSize = (soundBattleEntryLoad.battleFile.length + 0x1F) & 0xFFFFFFE0;
    lbl_80346C64 = 0;
    lbl_80346C5C = alignedSize;
    sampleBuffer = fn_801E1C7C(alignedSize);
    lbl_80346C64 = sampleBuffer;
    DVDReadAsyncPrio(&soundBattleEntryLoad.battleFile, sampleBuffer, (s32) lbl_80346C5C, 0, 0, 2);
}

void battleResetEntryTransition(void) {
    lbl_803473F8 = 0;
    lbl_803473F4 = 0;
}

