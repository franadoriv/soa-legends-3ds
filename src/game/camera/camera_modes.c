#include "game/camera/camera_modes.h"

/* No UNIT_STATUS: Matching marker: the unit is complete but partial.
 * [V] The numeric literals below generate the owned .sdata2 values in the original order, and the
 * zero-vector initializer in cameraUpdatePlayerBasisFollowMode generates the 12 used bytes of .rodata 802B13D0.
 * [V] The split's .sdata2 starts at 80349054 (4 mod 8), yet the original doubles at 80349070 and
 * 80349088 are 8-aligned in absolute terms. MWCC aligns them to 8 within the section, so the
 * compiled pool has a 4-byte hole at offset 0x1C and every later literal sits 4 bytes later than in
 * the original (objdiff .sdata2 96%). The preceding unsplit cameraUpdatePlayerOrbitMode (in the same update
 * table at 802E0004) uses lbl_80349050, so [I] the original TU probably starts at or before
 * 800C3648 with an 8-aligned pool at 80349050. Linking this object would move the pool. */

extern s32 lbl_8030EA10[3];

extern void vecAnglesFromPointDelta(vecAngles3 *, vec3f *, vec3f *);
extern f32 cameraDistanceBetweenPoints(vec3f *, vec3f *);
extern void cameraSmoothFollow(vec3f *, vec3f *);
extern s32 angleApproachEased(s32, s32, s32, s32);
extern s32 cameraTryLowerToClearFloor(vec3f *, s32);
extern void vecMoveTowardTarget(vec3f *, vec3f *, f32, f32);
extern void camGetGazeTargetPosition(vec3f *, cameraModeState *);
extern s32 cameraGetActorCollisionYaw(void);
extern void cameraGetPlayerBackwardUp(vec3f *, vec3f *);
extern void cameraGetPlayerPose(vec3f *, s32);
extern void cameraGetCurrentViewPose(vec3f *, vecAngles3 *);
extern void cameraStartTransition(cameraModeState *, s32, s32);
extern s32 angleDiffWrapped16(s32, s32);
extern cameraModeObjectView *mldFindEntryByIdCachedAlt(u16, s32);
extern f32 fldPlayerGetEyeHeight(void);
extern void motionSampleTranslationRotationAtFrame(cameraModeMotionView *, vec3f *, s32, f32);
extern void collisionCastSegment(vec3f *, vec3f *, vec3f *, void *);
extern void collisionContactInit(s32, s32, void *);
extern void cameraCalcLookAtAnglesAndRoll(vecAngles3 *, vec3f *, vec3f *, vec3f *);
extern void fn_80290668(vec3f *, vec3f *, vec3f *, vec3f *);
extern f32 fn_80291A5C(f32);
extern f32 njTan(s32);

/* [I] Result buffer filled by collisionContactInit and read by collisionCastSegment; only its stack extent is known. */
typedef struct cameraModeCollisionContact {
    u8 unk0[0x34];
} cameraModeCollisionContact;

void cameraInitPlayerOrbitMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    vec3f orbitCenter;
    vecAngles3 angles;

    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    camera->turnInput = 0;
    camera->flags &= ~0x20;
    orbitCenter.x = camera->targetPosition.x;
    orbitCenter.y = camera->targetPosition.y + camera->targetOffset.y;
    orbitCenter.z = camera->targetPosition.z;
    if (!(camera->flags & 4)) {
        if (!(parameters->fields & 4)) {
            camera->targetOffset.x = camera->targetOffset.z = 0.0f;
            camera->targetOffset.y = 14.0f;
        }
        camera->desiredAngles.z = 0;
        camera->distanceLimitOrSearchDepth = (parameters->fields & 0x800) ? parameters->distanceLimitOrSearchDepth : 50.0f;
        cameraGetCurrentViewPose(&camera->position, &camera->angles);
        orbitCenter.x = camera->targetPosition.x;
        orbitCenter.y = camera->targetPosition.y + camera->targetOffset.y;
        orbitCenter.z = camera->targetPosition.z;
        if (parameters->fields & 0x10) {
            camera->desiredPosition.x = camera->targetPosition.x + camera->displacement.x;
            camera->desiredPosition.y = camera->targetPosition.y + camera->displacement.y;
            camera->desiredPosition.z = camera->targetPosition.z + camera->displacement.z;
            parameters->fields &= ~0x10;
            parameters->fields |= 8;
        }
        if (parameters->fields & 8) {
            vecAnglesFromPointDelta(&angles, &orbitCenter, &camera->desiredPosition);
            if (!(parameters->fields & 0x800)) {
                camera->distanceLimitOrSearchDepth = cameraDistanceBetweenPoints(&orbitCenter, &camera->desiredPosition);
            }
        } else {
            vecAnglesFromPointDelta(&angles, &orbitCenter, &camera->position);
        }
        if (!(parameters->fields & 0x20)) {
            camera->desiredAngles.x = angles.x;
            camera->desiredAngles.y = angles.y;
        } else {
            camera->desiredAngles.y = angles.y;
        }
    }
    camera->orbitCenter.x = orbitCenter.x;
    camera->orbitCenter.y = orbitCenter.y;
    camera->orbitCenter.z = orbitCenter.z;
    camera->distanceOrFramingScale = camera->orbitDistance = camera->distanceLimitOrSearchDepth;
    camera->position.x = camera->desiredPosition.x;
    camera->position.y = camera->desiredPosition.y;
    camera->position.z = camera->desiredPosition.z;
    camera->angles.x = camera->desiredAngles.x;
    camera->angles.y = camera->desiredAngles.y;
    camera->angles.z = camera->desiredAngles.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

void cameraUpdateFrameTwoTargets(cameraModeState *camera)
{
    vec3f playerPositionOrOffset;
    vec3f framedActorPosition;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 targetSeparation;
    f32 cameraDistance;

    camGetGazeTargetPosition(&framedActorPosition, camera);
    cameraGetPlayerPose(&playerPositionOrOffset, 0);
    dx = playerPositionOrOffset.x - framedActorPosition.x;
    dy = playerPositionOrOffset.y - framedActorPosition.y;
    dz = playerPositionOrOffset.z - framedActorPosition.z;
    camera->lookAt.x = camera->targetOffset.x + framedActorPosition.x + 0.5f * dx;
    camera->lookAt.y = camera->targetOffset.y + framedActorPosition.y + 0.5f * dy;
    camera->lookAt.z = camera->targetOffset.z + framedActorPosition.z + 0.5f * dz;
    targetSeparation = fn_80291A5C(dx * dx + dy * dy + dz * dz);
    cameraDistance = targetSeparation * camera->distanceOrFramingScale;
    if (camera->distanceLimitOrSearchDepth > cameraDistance) {
        cameraDistance = camera->distanceLimitOrSearchDepth;
    }
    calcForwardOffsetFromAngles(&playerPositionOrOffset, &camera->desiredAngles, -cameraDistance);
    camera->position.x = camera->lookAt.x + playerPositionOrOffset.x;
    camera->position.y = camera->lookAt.y + playerPositionOrOffset.y;
    camera->position.z = camera->lookAt.z + playerPositionOrOffset.z;
}

void cameraInitTwoTargetFramingMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    if (!(camera->flags & 4)) {
        if (!(parameters->fields & 0x20)) {
            camera->desiredAngles.x = camera->desiredAngles.y = camera->desiredAngles.z = 0;
        }
        if (!(parameters->fields & 4)) {
            camera->targetOffset.x = camera->targetOffset.y = camera->targetOffset.z = 0.0f;
        }
        if (parameters->fields & 0x1000) {
            camera->cachedActorTask = 0;
            camera->trackedActorId = parameters->objectIdOrActorId;
            camera->distanceOrFramingScale = parameters->distanceOrFramingScale;
            camera->distanceLimitOrSearchDepth = parameters->distanceLimitOrSearchDepth;
        }
        camera->distanceOrFramingScale = 0.5f / njTan((s32)(182.04445f * (camera->fieldOfViewDegrees / 2.0f))) / camera->distanceOrFramingScale;
    }
    camera->angles.x = camera->desiredAngles.x;
    camera->angles.y = camera->desiredAngles.y;
    camera->angles.z = camera->desiredAngles.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

/* NON_MATCHING: cameraUpdatePlayerBasisFollowMode - Instructions match; only its .sdata2 literal relocations (the signed int-to-float double) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraUpdatePlayerBasisFollowMode(cameraModeState *camera)
{
    vec3f desiredOffset;
    vec3f currentOffset;
    vec3f rotationPlaneNormal;
    vecAngles3 rotationPlaneAngles;
    vec3f rotationOrigin = {0.0f, 0.0f, 0.0f};
    cameraModeCollisionContact contact;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 desiredDistance;
    f32 currentDistance;
    f32 angularGap;
    f32 remainingAngularGap;
    s32 desiredPlaneAngle;
    s32 currentPlaneAngle;

    cameraGetPlayerPose(&camera->targetPosition, 0);
    cameraGetPlayerBackwardUp(&camera->backward, &camera->up);
    cameraSmoothFollow(&camera->targetPosition, &camera->smoothedPosition);
    camera->lookAt.x = 14.0f * camera->up.x + camera->smoothedPosition.x;
    camera->lookAt.y = 14.0f * camera->up.y + camera->smoothedPosition.y;
    camera->lookAt.z = 14.0f * camera->up.z + camera->smoothedPosition.z;
    camera->desiredPosition.x = 20.0f * camera->up.x + camera->smoothedPosition.x - 40.0f * camera->backward.x;
    camera->desiredPosition.y = 20.0f * camera->up.y + camera->smoothedPosition.y - 40.0f * camera->backward.y;
    camera->desiredPosition.z = 20.0f * camera->up.z + camera->smoothedPosition.z - 40.0f * camera->backward.z;
    collisionContactInit(0xFFFF, 0xFFFF, &contact);
    collisionCastSegment(&camera->desiredPosition, &camera->lookAt, &camera->desiredPosition, &contact);
    desiredOffset.x = dx = camera->desiredPosition.x - camera->lookAt.x;
    desiredOffset.y = dy = camera->desiredPosition.y - camera->lookAt.y;
    desiredOffset.z = dz = camera->desiredPosition.z - camera->lookAt.z;
    desiredDistance = fn_80291A5C(dx * dx + dy * dy + dz * dz);
    currentOffset.x = dx = camera->position.x - camera->lookAt.x;
    currentOffset.y = dy = camera->position.y - camera->lookAt.y;
    currentOffset.z = dz = camera->position.z - camera->lookAt.z;
    currentDistance = fn_80291A5C(dx * dx + dy * dy + dz * dz);
    fn_80290668(&desiredOffset, &rotationOrigin, &currentOffset, &rotationPlaneNormal);
    vecAnglesFromDirection(&rotationPlaneAngles, &rotationPlaneNormal);
    desiredPlaneAngle = vecGetRollFromAngles(&desiredOffset, &rotationPlaneAngles);
    currentPlaneAngle = vecGetRollFromAngles(&currentOffset, &rotationPlaneAngles);
    if (desiredPlaneAngle != currentPlaneAngle) {
        angularGap = angleDiffWrapped16(desiredPlaneAngle, currentPlaneAngle);
        if (0.0f > angularGap) {
            angularGap = -angularGap;
        }
        currentPlaneAngle = angleApproachEased(desiredPlaneAngle, currentPlaneAngle, 0x400, 0x1000);
        remainingAngularGap = angleDiffWrapped16(desiredPlaneAngle, currentPlaneAngle);
        if (0.0f > remainingAngularGap) {
            remainingAngularGap = -remainingAngularGap;
        }
        desiredDistance = remainingAngularGap / angularGap * (currentDistance - desiredDistance) + desiredDistance;
    }
    vecRotatedUpOffset(&desiredOffset, &rotationPlaneAngles, currentPlaneAngle, desiredDistance);
    camera->position.x = camera->lookAt.x + desiredOffset.x;
    camera->position.y = camera->lookAt.y + desiredOffset.y;
    camera->position.z = camera->lookAt.z + desiredOffset.z;
}

/* NON_MATCHING: cameraInitPlayerBasisFollowMode - MWCC 1.3.2 turns the 6/7 mode select into a branchless neg/addi where the original branches (ternary, if, inverted, typed and variable forms tried); also its .sdata2 literal relocations (8.0 and 11.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraInitPlayerBasisFollowMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    camera->smoothedPosition.x = camera->targetPosition.x;
    camera->smoothedPosition.y = camera->targetPosition.y;
    camera->smoothedPosition.z = camera->targetPosition.z;
    if (!(camera->flags & 4)) {
        if (parameters->fields & 0x40) {
            camera->innerFollowRadius = parameters->innerFollowRadius;
        } else {
            camera->innerFollowRadius = 8.0f;
        }
        if (parameters->fields & 0x80) {
            camera->outerFollowRadius = parameters->outerFollowRadius;
        } else {
            camera->outerFollowRadius = 11.0f;
        }
    }
    cameraGetPlayerBackwardUp(&camera->backward, &camera->up);
    camera->lookAt.x = 14.0f * camera->up.x + camera->smoothedPosition.x;
    camera->lookAt.y = 14.0f * camera->up.y + camera->smoothedPosition.y;
    camera->lookAt.z = 14.0f * camera->up.z + camera->smoothedPosition.z;
    camera->desiredPosition.x = 20.0f * camera->up.x + camera->smoothedPosition.x - 40.0f * camera->backward.x;
    camera->desiredPosition.y = 20.0f * camera->up.y + camera->smoothedPosition.y - 40.0f * camera->backward.y;
    camera->desiredPosition.z = 20.0f * camera->up.z + camera->smoothedPosition.z - 40.0f * camera->backward.z;
    camera->position.x = camera->desiredPosition.x;
    camera->position.y = camera->desiredPosition.y;
    camera->position.z = camera->desiredPosition.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 7, 6);
}

void cameraUpdateCollisionYawFollowMode(cameraModeState *camera)
{
    s32 collisionYaw;

    cameraGetPlayerPose(&camera->targetPosition, 0);
    cameraSmoothFollow(&camera->targetPosition, &camera->smoothedPosition);
    camera->lookAt.x = camera->smoothedPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->smoothedPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->smoothedPosition.z + camera->targetOffset.z;
    collisionYaw = cameraGetActorCollisionYaw();
    if (collisionYaw >= 0) {
        camera->desiredAngles.y = collisionYaw + camera->yawOffset;
    }
    camera->angles.y = angleApproachEased(camera->desiredAngles.y, camera->angles.y, 0x80, 0x400);
    calcForwardOffsetFromAngles(&camera->position, &camera->angles, -camera->distanceOrFramingScale);
    camera->position.x += camera->lookAt.x;
    camera->position.y += camera->lookAt.y;
    camera->position.z += camera->lookAt.z;
}

/* NON_MATCHING: cameraInitCollisionYawFollowMode - Instructions match; only its .sdata2 literal relocations (8.0, 11.0 and 100.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraInitCollisionYawFollowMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    s32 collisionYaw;

    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    camera->smoothedPosition.x = camera->targetPosition.x;
    camera->smoothedPosition.y = camera->targetPosition.y;
    camera->smoothedPosition.z = camera->targetPosition.z;
    if (!(camera->flags & 4)) {
        if (parameters->fields & 0x40) {
            camera->innerFollowRadius = parameters->innerFollowRadius;
        } else {
            camera->innerFollowRadius = 8.0f;
        }
        if (parameters->fields & 0x80) {
            camera->outerFollowRadius = parameters->outerFollowRadius;
        } else {
            camera->outerFollowRadius = 11.0f;
        }
        if (!(parameters->fields & 4)) {
            camera->targetOffset.x = 0.0f;
            camera->targetOffset.y = 14.0f;
            camera->targetOffset.z = 0.0f;
        }
        if (parameters->fields & 0x20) {
            camera->yawOffset = camera->desiredAngles.y;
        } else {
            camera->yawOffset = camera->desiredAngles.x = camera->desiredAngles.z = 0;
        }
        if (parameters->fields & 0x100) {
            camera->distanceOrFramingScale = parameters->distanceOrFramingScale;
        } else {
            camera->distanceOrFramingScale = 100.0f;
        }
    }
    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    collisionYaw = cameraGetActorCollisionYaw();
    if (collisionYaw >= 0) {
        camera->desiredAngles.y = collisionYaw + camera->yawOffset;
    }
    camera->angles.x = camera->desiredAngles.x;
    camera->angles.y = camera->desiredAngles.y;
    camera->angles.z = camera->desiredAngles.z;
    calcForwardOffsetFromAngles(&camera->position, &camera->angles, -camera->distanceOrFramingScale);
    camera->position.x += camera->lookAt.x;
    camera->position.y += camera->lookAt.y;
    camera->position.z += camera->lookAt.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

/* NON_MATCHING: cameraUpdateObjectMotionMode - Instructions match; only its .sdata2 literal relocations (the unsigned int-to-float double) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraUpdateObjectMotionMode(cameraModeState *camera)
{
    vecAngles3 angles;
    vec3f offset;
    f32 lastFrame;

    if (camera->positionMotion != 0) {
        motionSampleTranslationRotationAtFrame(camera->positionMotion, &offset, 0, camera->positionMotionFrame);
        vecRotateY(&camera->displacement, &offset, camera->desiredAngles.y);
        if (camera->positionMotionSpeed == 0.0f) {
            camera->positionMotion = 0;
        } else {
            camera->positionMotionFrame += camera->positionMotionSpeed;
            lastFrame = camera->positionMotion->frameCount - 1;
            if (camera->positionMotionFrame > lastFrame) {
                camera->positionMotionFrame = lastFrame;
                camera->positionMotionSpeed = 0.0f;
            }
        }
    }
    camera->motionPosition.x = camera->desiredPosition.x + camera->displacement.x;
    camera->motionPosition.y = camera->desiredPosition.y + camera->displacement.y;
    camera->motionPosition.z = camera->desiredPosition.z + camera->displacement.z;
    if (camera->targetMotion != 0) {
        motionSampleTranslationRotationAtFrame(camera->targetMotion, &offset, 0, camera->targetMotionFrame);
        vecRotateY(&camera->targetOffset, &offset, camera->yawOffset);
        if (camera->targetMotionSpeed == 0.0f) {
            camera->targetMotion = 0;
        } else {
            camera->targetMotionFrame += camera->targetMotionSpeed;
            lastFrame = camera->targetMotion->frameCount - 1;
            if (camera->targetMotionFrame > lastFrame) {
                camera->targetMotionFrame = lastFrame;
                camera->targetMotionSpeed = 0.0f;
            }
        }
    }
    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    vecAnglesFromPointDelta(&angles, &camera->lookAt, &camera->motionPosition);
    if (lbl_8030EA10[0] == 0) {
        camera->motionPitch = angles.x;
    }
    if (lbl_8030EA10[1] == 0) {
        camera->motionYaw = angles.y;
    }
}

void cameraInitObjectMotionMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    cameraModeObjectView *motionObject;

    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    camera->targetOffset.x = camera->targetOffset.y = camera->targetOffset.z = 0.0f;
    camera->displacement.x = camera->displacement.y = camera->displacement.z = 0.0f;
    camera->positionMotion = camera->targetMotion = 0;
    camera->transition = 0;
    if (parameters->fields & 0x1000) {
        motionObject = mldFindEntryByIdCachedAlt(parameters->objectIdOrActorId, 0);
        if (motionObject != 0) {
            if (!(parameters->fields & 8)) {
                camera->desiredPosition.x = motionObject->position.x;
                camera->desiredPosition.y = motionObject->position.y;
                camera->desiredPosition.z = motionObject->position.z;
            }
            if (!(parameters->fields & 0x20)) {
                camera->desiredAngles.x = camera->desiredAngles.z = 0;
                camera->desiredAngles.y = (s32)(182.04445f * motionObject->yawDegrees);
            }
            camera->positionMotion = (motionObject->motionTable->count > parameters->motionIndexOrSearchSteps) ? motionObject->motionTable->motions[parameters->motionIndexOrSearchSteps] : 0;
            if (camera->positionMotion != 0) {
                camera->positionMotionFrame = 0.0f;
                camera->positionMotionSpeed = parameters->motionSpeedOrTargetHeight;
                camera->transition = 5;
            }
        }
    }
    if (parameters->fields & 0x2000) {
        motionObject = mldFindEntryByIdCachedAlt(parameters->targetMotionObjectId, 0);
        if (motionObject != 0) {
            if (!(parameters->fields & 2)) {
                camera->targetPosition.x = motionObject->position.x;
                camera->targetPosition.y = motionObject->position.y;
                camera->targetPosition.z = motionObject->position.z;
            }
            if (parameters->fields & 0x200) {
                camera->yawOffset = parameters->yawOffset;
            } else {
                camera->yawOffset = (s32)(182.04445f * motionObject->yawDegrees);
            }
            camera->targetMotion = (motionObject->motionTable->count > parameters->targetMotionIndex) ? motionObject->motionTable->motions[parameters->targetMotionIndex] : 0;
            if (camera->targetMotion != 0) {
                camera->targetMotionFrame = 0.0f;
                camera->targetMotionSpeed = parameters->targetMotionSpeed;
                camera->transition = 5;
            }
        }
    }
    camera->position.x = camera->desiredPosition.x;
    camera->position.y = camera->desiredPosition.y;
    camera->position.z = camera->desiredPosition.z;
    camera->angles.x = camera->desiredAngles.x;
    camera->angles.y = camera->desiredAngles.y;
    camera->angles.z = camera->desiredAngles.z;
}

void cameraUpdateFixedPivotOrbitMode(cameraModeState *camera)
{
    vec3f offset;
    vecAngles3 angles;

    cameraGetPlayerPose(&camera->targetPosition, 0);
    offset.x = camera->smoothedPosition.x;
    offset.y = camera->targetPosition.y;
    offset.z = camera->smoothedPosition.z;
    cameraSmoothFollow(&offset, &camera->smoothedPosition);
    vecAnglesFromPointDelta(&angles, &camera->smoothedPosition, &camera->targetPosition);
    camera->angles.y = angles.y + camera->yawOffset;
    angles.x = camera->desiredAngles.x;
    calcForwardOffsetFromAngles(&offset, &angles, -camera->distanceOrFramingScale);
    camera->lookAt.x = camera->smoothedPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->smoothedPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->smoothedPosition.z + camera->targetOffset.z;
    camera->position.x = camera->lookAt.x + offset.x;
    camera->position.y = camera->lookAt.y + offset.y;
    camera->position.z = camera->lookAt.z + offset.z;
    cameraCalcLookAtAnglesAndRoll(&camera->angles, &camera->lookAt, &camera->position, &camera->up);
}

/* NON_MATCHING: cameraInitFixedPivotOrbitMode - Instructions match; only its .sdata2 literal relocations (4.0 and 8.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraInitFixedPivotOrbitMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    vecAngles3 angles;
    vec3f offset;
    f32 dx;
    f32 dy;
    f32 dz;

    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    cameraGetPlayerPose(&offset, 0);
    camera->smoothedPosition.x = camera->targetPosition.x;
    camera->smoothedPosition.y = offset.y;
    camera->smoothedPosition.z = camera->targetPosition.z;
    if (!(camera->flags & 4)) {
        if (!(parameters->fields & 4)) {
            camera->targetOffset.y = 14.0f;
        }
        camera->innerFollowRadius = (parameters->fields & 0x40) ? parameters->innerFollowRadius : 4.0f;
        camera->outerFollowRadius = (parameters->fields & 0x80) ? parameters->outerFollowRadius : 8.0f;
        if (parameters->fields & 0x100) {
            camera->distanceOrFramingScale = parameters->distanceOrFramingScale;
        } else {
            dx = camera->targetPosition.x + camera->targetOffset.x - camera->desiredPosition.x;
            dy = camera->targetPosition.y + camera->targetOffset.y - camera->desiredPosition.y;
            dz = camera->targetPosition.z + camera->targetOffset.z - camera->desiredPosition.z;
            camera->distanceOrFramingScale = fn_80291A5C(dx * dx + dy * dy + dz * dz);
        }
        camera->orbitDistance = camera->distanceOrFramingScale;
        if (!(parameters->fields & 0x20)) {
            camera->desiredAngles.x = 0;
        }
        camera->yawOffset = (parameters->fields & 0x200) ? parameters->yawOffset : 0;
    }
    vecAnglesFromPointDelta(&angles, &camera->smoothedPosition, &offset);
    camera->desiredAngles.y = angles.y + camera->yawOffset;
    angles.x = camera->desiredAngles.x;
    calcForwardOffsetFromAngles(&offset, &angles, -camera->distanceOrFramingScale);
    camera->lookAt.x = camera->smoothedPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->smoothedPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->smoothedPosition.z + camera->targetOffset.z;
    camera->desiredPosition.x = camera->lookAt.x + offset.x;
    camera->desiredPosition.y = camera->lookAt.y + offset.y;
    camera->desiredPosition.z = camera->lookAt.z + offset.z;
    camera->position.x = camera->desiredPosition.x;
    camera->position.y = camera->desiredPosition.y;
    camera->position.z = camera->desiredPosition.z;
    camera->angles.x = camera->desiredAngles.x;
    camera->angles.y = camera->desiredAngles.y;
    camera->angles.z = camera->desiredAngles.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

void cameraUpdateFixedEyePlayerLookAtMode(cameraModeState *camera)
{
    cameraGetPlayerPose(&camera->targetPosition, 0);
    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    cameraCalcLookAtAnglesAndRoll(&camera->angles, &camera->lookAt, &camera->position, &camera->up);
}

void cameraInitFixedEyePlayerLookAtMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    if (!(camera->flags & 4) && !(parameters->fields & 4)) {
        camera->targetOffset.x = camera->targetOffset.z = 0.0f;
        camera->targetOffset.y = 14.0f;
    }
    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    camera->position.x = camera->desiredPosition.x;
    camera->position.y = camera->desiredPosition.y;
    camera->position.z = camera->desiredPosition.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

/* NON_MATCHING: cameraFindClearFollowPosition - Instructions match; only its .sdata2 literal relocations (5.0 and the signed int-to-float double) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraFindClearFollowPosition(vec3f *position, cameraModeState *camera)
{
    vec3f lateralStep;
    vecAngles3 angles;
    s32 stepIndex;

    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    camera->desiredPosition.x = camera->targetPosition.x + camera->displacement.x;
    camera->desiredPosition.y = camera->targetPosition.y + camera->displacement.y;
    camera->desiredPosition.z = camera->targetPosition.z + camera->displacement.z;
    if (cameraTryLowerToClearFloor(&camera->desiredPosition, camera->positionTestCollider) != 0) {
        position->x = camera->desiredPosition.x;
        position->y = camera->desiredPosition.y;
        position->z = camera->desiredPosition.z;
        return;
    }
    position->x = camera->desiredPosition.x - camera->up.x * camera->distanceLimitOrSearchDepth;
    position->y = camera->desiredPosition.y - camera->up.y * camera->distanceLimitOrSearchDepth;
    position->z = camera->desiredPosition.z - camera->up.z * camera->distanceLimitOrSearchDepth;
    if (cameraTryLowerToClearFloor(position, camera->positionTestCollider) != 0) {
        return;
    }
    angles.y = vecGetYawAngle(camera->displacement.x, camera->displacement.z);
    angles.y += 0x4000;
    angles.z = 0;
    angles.x = 0;
    calcForwardOffsetFromAngles(&lateralStep, &angles, camera->distanceOrFramingScale / 5.0f);
    stepIndex = 1;
    do {
        position->x = camera->desiredPosition.x + lateralStep.x * (f32)stepIndex;
        position->y = camera->desiredPosition.y + lateralStep.y * (f32)stepIndex;
        position->z = camera->desiredPosition.z + lateralStep.z * (f32)stepIndex;
        if (cameraTryLowerToClearFloor(position, camera->positionTestCollider) != 0) {
            break;
        }
        position->x = camera->desiredPosition.x - lateralStep.x * (f32)stepIndex;
        position->y = camera->desiredPosition.y - lateralStep.y * (f32)stepIndex;
        position->z = camera->desiredPosition.z - lateralStep.z * (f32)stepIndex;
        if (cameraTryLowerToClearFloor(position, camera->positionTestCollider) != 0) {
            break;
        }
        stepIndex++;
        if (camera->searchStepLimit < stepIndex) {
            break;
        }
    } while (1);
    if (stepIndex == camera->searchStepLimit + 1) {
        position->x = camera->desiredPosition.x + camera->up.x * camera->distanceLimitOrSearchDepth;
        position->y = camera->desiredPosition.y + camera->up.y * camera->distanceLimitOrSearchDepth;
        position->z = camera->desiredPosition.z + camera->up.z * camera->distanceLimitOrSearchDepth;
    }
}

/* NON_MATCHING: cameraUpdateCollisionSearchFollowMode - Instructions match; only its .sdata2 literal relocations (1.5 and 3.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraUpdateCollisionSearchFollowMode(cameraModeState *camera)
{
    vec3f clearPosition;
    vec3f currentOffset;
    vec3f desiredOffset;

    currentOffset.x = camera->position.x - camera->targetPosition.x;
    currentOffset.y = camera->position.y - camera->targetPosition.y;
    currentOffset.z = camera->position.z - camera->targetPosition.z;
    cameraGetPlayerPose(&camera->targetPosition, 0);
    cameraFindClearFollowPosition(&clearPosition, camera);
    desiredOffset.x = clearPosition.x - camera->targetPosition.x;
    desiredOffset.y = clearPosition.y - camera->targetPosition.y;
    desiredOffset.z = clearPosition.z - camera->targetPosition.z;
    vecMoveTowardTarget(&currentOffset, &desiredOffset, 1.5f, 3.0f);
    camera->position.x = camera->targetPosition.x + currentOffset.x;
    camera->position.y = camera->targetPosition.y + currentOffset.y;
    camera->position.z = camera->targetPosition.z + currentOffset.z;
    cameraCalcLookAtAnglesAndRoll(&camera->angles, &camera->lookAt, &camera->position, &camera->up);
}

/* NON_MATCHING: cameraInitCollisionSearchFollowMode - Instructions match; only its .sdata2 literal relocations (30.0 and 10.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraInitCollisionSearchFollowMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    vec3f clearPosition;

    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    if (!(camera->flags & 4)) {
        if (!(parameters->fields & 4)) {
            camera->targetOffset.y = 14.0f;
        }
        if (parameters->fields & 0x800) {
            camera->distanceOrFramingScale = parameters->distanceOrFramingScale;
            camera->distanceLimitOrSearchDepth = parameters->distanceLimitOrSearchDepth;
        } else {
            camera->distanceOrFramingScale = 30.0f;
            camera->distanceLimitOrSearchDepth = 10.0f;
        }
        if (!(parameters->fields & 0x1000)) {
            camera->searchStepLimit = 8;
        } else {
            camera->searchStepLimit = parameters->motionIndexOrSearchSteps;
        }
    }
    cameraFindClearFollowPosition(&clearPosition, camera);
    camera->position.x = clearPosition.x;
    camera->position.y = clearPosition.y;
    camera->position.z = clearPosition.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

void cameraUpdateOffsetFollowMode(cameraModeState *camera)
{
    cameraGetPlayerPose(&camera->targetPosition, 0);
    cameraSmoothFollow(&camera->targetPosition, &camera->smoothedPosition);
    camera->position.x = camera->smoothedPosition.x + camera->displacement.x;
    camera->position.y = camera->smoothedPosition.y + camera->displacement.y;
    camera->position.z = camera->smoothedPosition.z + camera->displacement.z;
    camera->lookAt.x = camera->smoothedPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->smoothedPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->smoothedPosition.z + camera->targetOffset.z;
    cameraCalcLookAtAnglesAndRoll(&camera->angles, &camera->lookAt, &camera->position, &camera->up);
}

/* NON_MATCHING: cameraInitOffsetFollowMode - Instructions match; only its .sdata2 literal relocations (8.0 and 11.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraInitOffsetFollowMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    if (!(camera->flags & 4)) {
        if (parameters->fields & 0x40) {
            camera->innerFollowRadius = parameters->innerFollowRadius;
        } else {
            camera->innerFollowRadius = 8.0f;
        }
        if (parameters->fields & 0x80) {
            camera->outerFollowRadius = parameters->outerFollowRadius;
        } else {
            camera->outerFollowRadius = 11.0f;
        }
        if (!(parameters->fields & 4)) {
            camera->targetOffset.x = 0.0f;
            camera->targetOffset.y = 14.0f;
            camera->targetOffset.z = 0.0f;
        }
    }
    camera->smoothedPosition.x = camera->targetPosition.x;
    camera->smoothedPosition.y = camera->targetPosition.y;
    camera->smoothedPosition.z = camera->targetPosition.z;
    camera->position.x = camera->targetPosition.x + camera->displacement.x;
    camera->position.y = camera->targetPosition.y + camera->displacement.y;
    camera->position.z = camera->targetPosition.z + camera->displacement.z;
    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}

/* NON_MATCHING: cameraUpdateTrackedActorLookAtMode - Instructions match; only its .sdata2 literal relocations (256.0 and 16.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraUpdateTrackedActorLookAtMode(cameraModeState *camera)
{
    f32 dx;
    f32 dy;
    f32 dz;
    f32 lengthSq;
    f32 length;
    f32 scale;

    camGetGazeTargetPosition(&camera->targetPosition, camera);
    camera->lookAt.x = camera->targetPosition.x + camera->targetOffset.x;
    camera->lookAt.y = camera->targetPosition.y + camera->targetOffset.y;
    camera->lookAt.z = camera->targetPosition.z + camera->targetOffset.z;
    dx = camera->desiredPosition.x - camera->lookAt.x;
    dy = camera->desiredPosition.y - camera->lookAt.y;
    dz = camera->desiredPosition.z - camera->lookAt.z;
    lengthSq = dx * dx + dy * dy + dz * dz;
    if (256.0f > lengthSq) {
        length = fn_80291A5C(lengthSq);
        scale = (16.0f - length) / length;
        camera->position.x = camera->desiredPosition.x + dx * scale;
        camera->position.y = camera->desiredPosition.y + dy * scale;
        camera->position.z = camera->desiredPosition.z + dz * scale;
    } else {
        camera->position.x = camera->desiredPosition.x;
        camera->position.y = camera->desiredPosition.y;
        camera->position.z = camera->desiredPosition.z;
    }
}

/* NON_MATCHING: cameraInitTrackedActorLookAtMode - Instructions match; only its .sdata2 literal relocations (2.0) differ, because the split pool starts at 80349054 (4 mod 8) while MWCC aligns the conversion doubles to 8 within the section, moving every literal from offset 0x1C by 4. */
void cameraInitTrackedActorLookAtMode(cameraModeState *camera, cameraModeSetupParameters *parameters)
{
    if (camera->collider != 0) {
        camera->collider->flags |= 0x8000;
    }
    if (!(camera->flags & 4)) {
        if (parameters->fields & 0x1000) {
            camera->cachedActorTask = 0;
            camera->trackedActorId = parameters->objectIdOrActorId;
            camera->targetOffset.x = camera->targetOffset.z = 0.0f;
            camera->targetOffset.y = parameters->motionSpeedOrTargetHeight;
        }
        if (!(parameters->fields & 0x10)) {
            camera->displacement.x = camera->displacement.z = 0.0f;
            camera->displacement.y = fldPlayerGetEyeHeight() - 2.0f;
        }
        if (!(parameters->fields & 8)) {
            cameraGetPlayerPose(&camera->desiredPosition, 0);
        }
    }
    camera->position.x = camera->desiredPosition.x += camera->displacement.x;
    camera->position.y = camera->desiredPosition.y += camera->displacement.y;
    camera->position.z = camera->desiredPosition.z += camera->displacement.z;
    cameraStartTransition(camera, (camera->flags & 1) ? 6 : 4, 6);
}
