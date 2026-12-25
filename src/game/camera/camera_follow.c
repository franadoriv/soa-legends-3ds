#include "game/camera/camera_follow.h"
#include "game/controller.h"
#ifdef PORT_GUEST
#include "port_first_person.h"
#endif

/* Pass 1: all 40 prefix bodies are preserved from the reviewed candidate.
 * Shared camera/math state and original switch tables remain external.
 * Numeric literal and compiler switch layouts differ; assembly is linked. */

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


__declspec(section ".sdata") CameraVec cameraLookAngleDelta;

/* NON_MATCHING: cameraGetTurnInput - Literal relocations and inversion-conversion registers differ. */
#pragma dont_inline on
s32 cameraGetTurnInput(s32 applyInversion) {
    register CameraInput *input = (CameraInput *) lbl_80311A60[0];
    s32 result = 0;
    register f32 amount;
    if ((input->buttons & 0x40) && (input->buttons & 0x20)) {
        result = 0x10000;
        lbl_80346C40 = 1;
    }
    if (lbl_80346C40 != 0) {
        if (input->right == 0 && input->left == 0)
            lbl_80346C40 = 0;
    } else {
        amount = 0.0f;
        if (input->secondaryX != 0) {
            asm { psq_l amount, 0x18(input), 1, 5 }
            amount /= -44.0f;
        } else if (input->right != 0) {
            asm { psq_l amount, 0x12(input), 1, 3 }
            amount /= 150.0f;
        } else if (input->left != 0) {
            asm { psq_l amount, 0x10(input), 1, 3 }
            amount /= -150.0f;
        }
        if (amount != lbl_80348B58) {
            /* [V] The signed/unsigned halfword domains bound the scaled
             * value to magnitude < 381302; both integer casts are valid. */
            result = (s32) (512.0f * amount);
            if (applyInversion != 0 && (lbl_80310B3C.flags & 0x10000000))
                result = (s32) (-1.0f * (f32) result);
        }
    }
    return result;
}
#pragma dont_inline reset

void fn_80090EE8(s32 unused) {
    /* [V] The complete reference body is a single blr. */
}

/* NON_MATCHING: cameraDistanceSquaredToActorEye - pass 1: separate rounded products require volatile temporaries; stack layout and literal relocations differ. */
f32 cameraDistanceSquaredToActorEye(CameraActor *actor, f32 eyeHeight) {
    vec3f actorPosition;
    vecAngles3 actorAngles;
    vec3f backward;
    vec3f up;
    f32 deltaZ;
    f32 deltaY;
    f32 deltaX;
    volatile f32 squareX, squareY, squareZ;

    cameraGetActorPose(actor, &actorPosition, &actorAngles);
    vecBackwardUpFromAngles(&backward, &up, &actorAngles);
    deltaX = lbl_80311970.position.x - ((up.x * eyeHeight) + actorPosition.x);
    deltaY = lbl_80311970.position.y - ((up.y * eyeHeight) + actorPosition.y);
    backward.x = deltaX;
    deltaZ = lbl_80311970.position.z - ((up.z * eyeHeight) + actorPosition.z);
    backward.y = deltaY;
    backward.z = deltaZ;
    /* [V] 80090F60-80090F80 rounds three multiplies separately, then adds.
     * Volatile products prevent contraction into a different FMA result. */
    squareX = deltaX * deltaX;
    squareY = deltaY * deltaY;
    squareZ = deltaZ * deltaZ;
    return squareZ + (squareX + squareY);
}

void vecAnglesFromPointDelta(vecAngles3 *angles, vec3f *target, vec3f *origin) {
    vec3f delta;

    delta.x = target->x - origin->x;
    delta.y = target->y - origin->y;
    delta.z = target->z - origin->z;
    vecAnglesFromDirection(angles, &delta);
}

f32 cameraDistanceBetweenPoints(vec3f *first, vec3f *second) {
    f32 deltaZ;
    f32 deltaX;
    f32 deltaY;

    deltaY = first->y - second->y;
    deltaX = first->x;
    deltaX = deltaX - second->x;
    deltaZ = first->z - second->z;
    return fn_80291A5C((deltaZ * deltaZ) + ((deltaX * deltaX) + (deltaY * deltaY)));
}

/* NON_MATCHING: cameraSmoothFollow - pass 1: floating expression scheduling and typed local layout differ. */
void cameraSmoothFollow(vec3f *target, CameraSmooth *smooth) {
    f32 distanceSquared;
    f32 distance;
    f32 outsideDistance;
    f32 previousX;
    f32 previousY;
    f32 previousZ;
    f32 deltaZ;
    f32 deltaY;
    f32 deltaX;
    f32 oldX;
    f32 oldY;
    f32 oldZ;
    f32 outerRadius;
    f32 innerRadius;
    f32 outsideFraction;
    f32 radiusRange;
    f32 boundaryY;
    f32 boundaryX;
    f32 boundaryZ;
    f32 divisor;

    innerRadius = smooth->inner;
    outerRadius = smooth->outer;

    if (innerRadius <= 0.0f) {
        oldX = smooth->position.x;
        smooth->position.x = oldX + ((target->x - oldX) / 10.0f);
        oldY = smooth->position.y;
        smooth->position.y = oldY + ((target->y - oldY) / 10.0f);
        oldZ = smooth->position.z;
        smooth->position.z = oldZ + ((target->z - oldZ) / 10.0f);
    } else {
        deltaY = target->y - smooth->position.y;
        deltaX = target->x - smooth->position.x;
        deltaZ = target->z - smooth->position.z;
        distanceSquared = (deltaZ * deltaZ) + ((deltaX * deltaX) + (deltaY * deltaY));
        if ((innerRadius * innerRadius) < distanceSquared) {
            distance = fn_80291A5C(distanceSquared);
            if (distance > 0.001f) {
                outsideFraction = (distance - innerRadius) / distance;
                boundaryX = (deltaX * outsideFraction) + smooth->position.x;
                boundaryY = (deltaY * outsideFraction) + smooth->position.y;
                boundaryZ = (deltaZ * outsideFraction) + smooth->position.z;
            } else {
                boundaryX = target->x;
                boundaryY = target->y;
                boundaryZ = target->z;
            }
            radiusRange = outerRadius - innerRadius;
            outsideDistance = distance - innerRadius;
            if ((radiusRange < outsideDistance) || (((outsideDistance <= 0.001f) != 0))) {
                divisor = 1.0f;
            } else {
                divisor = radiusRange / outsideDistance;
            }
            previousX = smooth->position.x;
            smooth->position.x = previousX + ((boundaryX - previousX) / divisor);
            previousY = smooth->position.y;
            smooth->position.y = previousY + ((boundaryY - previousY) / divisor);
            previousZ = smooth->position.z;
            smooth->position.z = previousZ + ((boundaryZ - previousZ) / divisor);
        }
    }
    smooth->previous.x = target->x;
    smooth->previous.y = target->y;
    smooth->previous.z = target->z;
}

/* NON_MATCHING: angleEaseToward - Signed conversion literal relocation differs. */
s32 angleEaseToward(s32 target, s32 current, f32 divisor) {
    s32 delta;

    delta = (u16) ((u32) target + (0x8000 - (u16) current)) - 0x8000;
    if (delta == 0) {
        return target;
    }
    return (s32) ((u32) current + (u32) (s32) (fn_802918DC((f32) delta / divisor)));
}

s32 angleApproachEased(s32 target, s32 current, s32 maxStep, s32 easeThreshold) {
    s32 scaledStep;
    s32 deltaMagnitude;
    s32 signedStep;

    signedStep = maxStep;
    deltaMagnitude = (u16) ((u32) target + (0x8000 - (u16) current)) - 0x8000;
    if (deltaMagnitude != 0) {
        if (deltaMagnitude < 0) {
            deltaMagnitude = -deltaMagnitude;
            signedStep = (s32) (0U - (u32) signedStep);
        }
        if (easeThreshold <= deltaMagnitude) {
            return (s32) ((u32) current + (u32) signedStep);
        }
        /* [V] 800912D8 reaches divw only when divisor > abs(delta) > 0.
         * mullw keeps the low word even when the mathematical product overflows. */
        scaledStep = (s32) ((u32) signedStep * (u32) deltaMagnitude) / easeThreshold;
        if (scaledStep != 0) {
            return (s32) ((u32) current + (u32) scaledStep);
        }
                return target;
    }
    return target;
}

/* NON_MATCHING: cameraTryLowerToClearFloor - pass 1: structured loops and aggregate temporaries differ; full traversal reviewed. */
s32 cameraTryLowerToClearFloor(CameraVec *position, CameraCollider *collider) {
    CameraProbe probe;
    f32 x, z, floor = position->y;
    s32 remaining, angle;
    for (remaining = 2, angle = 0; remaining > 0; --remaining, angle += 0x4000) {
        x = 4.0f * njCos(angle);
        z = 4.0f * njSin(angle);
        probe.position.x = position->x + x;
        probe.position.y = position->y;
        probe.position.z = position->z + z;
        collisionProbeSurfaceHeights(0, &probe, 1);
        if (probe.valid == 0 || (probe.flags & 0x1800) == 0x1800)
            break;
        if ((probe.flags & 0x400) && floor > probe.height)
            floor = probe.height;
        probe.position.x = position->x - x;
        probe.position.z = position->z - z;
        collisionProbeSurfaceHeights(0, &probe, 1);
        if (probe.valid == 0 || (probe.flags & 0x1800) == 0x1800)
            break;
        if ((probe.flags & 0x400) && floor > probe.height)
            floor = probe.height;
    }
    if (remaining != 0)
        return 0;
    collider->position->x = position->x;
    collider->position->y = floor;
    collider->position->z = position->z;
    colliderUpdateWorldShapes(collider);
    if (colliderFindOverlapByMask(0x1800, collider) != 0)
        return 0;
    position->y = floor;
    return 1;
}

/* NON_MATCHING: vecMoveTowardTarget - pass 1: floating expression scheduling and typed local layout differ. */
s32 vecMoveTowardTarget(vec3f *position, vec3f *target, f32 speed, f32 slowdownDistance) {
    vec3f direction;
    f32 deltaZ;
    f32 distanceRatio;
    f32 deltaY;
    f32 clampX;
    f32 clampY;
    f32 clampZ;
    f32 deltaX;
    f32 targetX;
    f32 step;
    s32 reachedAxes;

    targetX = target->x;
    step = speed;
    deltaX = targetX - position->x;
    direction.x = deltaX;
    deltaY = target->y - position->y;
    direction.y = deltaY;
    deltaZ = target->z - position->z;
    direction.z = deltaZ;
    if ((deltaX != 0.0f) || (deltaY != 0.0f) || (deltaZ != 0.0f)) {
        distanceRatio = fn_80291A5C((direction.z * direction.z) + ((deltaX * deltaX) + (direction.y * direction.y))) / slowdownDistance;
        if (distanceRatio < 1.0f) {
            step *= distanceRatio;
            if (step < 0.2f) {
                step = 0.2f;
            }
        }
        njUnitVector(&direction);
        reachedAxes = 0;
        position->x += direction.x * step;
        clampX = target->x;

        if (((clampX - position->x) * direction.x) <= 0.0f) {
            position->x = clampX;
            reachedAxes = 1;
        }
        position->y += direction.y * step;
        clampY = target->y;

        if (((clampY - position->y) * direction.y) <= 0.0f) {
            position->y = clampY;
            reachedAxes += 1;
        }
        position->z += direction.z * step;
        clampZ = target->z;

        if (((clampZ - position->z) * direction.z) <= 0.0f) {
            position->z = clampZ;
            reachedAxes += 1;
        }
        return reachedAxes == 3;
    }
    position->x = targetX;
    position->y = target->y;
    position->z = target->z;
    return 1;
}

/* NON_MATCHING: cameraFindFloorBoundaryEdge - pass 2: floating temporary registers and multiply operand order differ after the timed permuter and three manual trials; original arithmetic and traversal reviewed. */
s32 cameraFindFloorBoundaryEdge(vec3f *crossing, CameraSegment *edge, CameraSample *samples) {
    CameraContact contact;
    vec3f probe;
    vec3f walkPoint;
    f32 temp_f0;
    f32 temp_f1;
    f32 horizontalLength;
    f32 startX;
    f32 startY;
    f32 startZ;
    f32 nextY;
    f32 temp_f2;
    f32 stepX;
    f32 stepY;
    f32 stepZ;
    s32 edgeIndex;
    s32 remainingSteps;
    s32 hasSurface;
    s32 hasNextSurface;

    remainingSteps = 6;
    temp_f0 = samples[1].position.z - samples->position.z;
    temp_f1 = samples[1].position.x - samples->position.x;
    temp_f2 = samples[1].position.y - samples->position.y;
    stepZ = temp_f0 / lbl_80348B8C;
    stepX = temp_f1 / lbl_80348B8C;
    stepY = temp_f2 / lbl_80348B8C;
    temp_f1 = stepZ * stepZ;
    temp_f1 = (stepX * stepX) + temp_f1;
    if (lbl_80348B80 < temp_f1) {
        horizontalLength = fn_80291A5C(temp_f1);
        stepX /= horizontalLength;
        stepY /= horizontalLength;
        stepZ /= horizontalLength;
    }
    contact.object = samples->object;
    contact.polygon = -1;
    contact.index = -1;
    contact.count = 1;
    startX = samples->position.x;
    probe.x = startX;
    walkPoint.x = startX;
    startY = samples->position.y;
    probe.y = startY;
    walkPoint.y = startY;
    startZ = samples->position.z;
    probe.z = startZ;
    walkPoint.z = startZ;
    probe.y += lbl_80348B80;
    hasSurface = collisionSnapPointToSurface(&probe, &contact);
    if ((hasSurface != 0) && ((s32) (contact.flags & 0x1800) == 0x1800)) {
        hasSurface = 0;
    }
    if (hasSurface != 0) {
        for (;;) {
            edgeIndex = collisionFindSegmentTriangleEdgeHitWithFallbackXZ(&walkPoint, &(samples + 1)->position, &samples->position, &contact);
            if (edgeIndex < 0) {
                temp_f2 = walkPoint.x + stepX;
                nextY = walkPoint.y + stepY;
                temp_f0 = walkPoint.z + stepZ;
                walkPoint.x = temp_f2;
                probe.x = temp_f2;
                walkPoint.y = nextY;
                probe.y = nextY;
                walkPoint.z = temp_f0;
                probe.z = temp_f0;
            } else {
                triangleGetEdgeVertices(edge, edgeIndex, &contact);
                probe.x = walkPoint.x + stepX;
                probe.y = walkPoint.y + stepY;
                probe.z = walkPoint.z + stepZ;
            }

            if (!(lbl_80348B58 <= ((stepX * (probe.x - samples[1].position.x)) + (stepZ * (probe.z - samples[1].position.z))))) {
                contact.object = samples->object;
                contact.polygon = -1;
                contact.index = -1;
                probe.y += lbl_80348B80;
                hasNextSurface = collisionSnapPointToSurface(&probe, &contact);
                if ((hasNextSurface != 0) && ((s32) (contact.flags & 0x1800) == 0x1800)) {
                    hasNextSurface = 0;
                }
                if (hasNextSurface != 0) {
                    remainingSteps -= 1;
                    if (remainingSteps > 0) {
                        continue;
                    }
                }
            }
            break;
        }
        if ((remainingSteps != 0) && (edgeIndex >= 0)) {
            crossing->x = walkPoint.x;
            crossing->y = walkPoint.y;
            crossing->z = walkPoint.z;
            return 1;
        }
        return 0;
    }
    return 0;
}

/* NON_MATCHING: cameraIntersectOffsetEdgePlane - pass 1: real origin/direction aggregates and separate rounded dot products change local layout. */
s32 cameraIntersectOffsetEdgePlane(vec3f *intersection, CameraSegment *edge, vec3f *edgeEnd, CameraSegment *segment) {
    CameraSegment plane;
    CameraSegment line;
    vec3f hit;
    f32 planeDeltaZ;
    f32 endZ;
    f32 endY;
    f32 endX;
    f32 planeDeltaX;
    f32 hitX;
    volatile f32 dotX, dotZ;
    s32 intersects;

    intersects = 0;
    if (edgeEnd != 0) {
        plane.end.y = 0.0f;
        plane.end.x = edge->start.x - edgeEnd->x;
        plane.end.z = edge->start.z - edgeEnd->z;
    } else {
        plane.end.y = 0.0f;
        plane.end.x = edge->start.x - edge->end.x;
        plane.end.z = edge->start.z - edge->end.z;
    }
    plane.start.x = edge->start.x;
    plane.start.y = edge->start.y;
    plane.start.z = edge->start.z;
    vecRotateY(&plane.end, &plane.end, 0x4000);
    planeDeltaX = segment->start.x - plane.start.x;
    hit.y = 0.0f;
    hit.x = planeDeltaX;
    planeDeltaZ = segment->start.z - plane.start.z;
    hit.z = planeDeltaZ;
    if (((planeDeltaX * plane.end.x) + (planeDeltaZ * plane.end.z)) < 0.0f) {
        plane.end.x = -plane.end.x;
        plane.end.z = -plane.end.z;
    }
    njUnitVector(&plane.end);
    plane.start.x = (4.0f * plane.end.x) + plane.start.x;
    plane.start.z += 4.0f * plane.end.z;
    endX = segment->end.x;
    line.end.x = segment->start.x - endX;
    endY = segment->end.y;
    line.end.y = segment->start.y - endY;
    endZ = segment->end.z;
    line.start.x = endX;
    line.start.y = endY;
    line.end.z = segment->start.z - endZ;
    line.start.z = endZ;
    if (fn_8028FD98(&line, &plane, &hit) == 0.0f) {
        hitX = hit.x;

        /* [V] 80091AF8-80091B00 uses two fmuls followed by fadds. */
        dotX = (segment->start.x - hitX) * (line.start.x - hitX);
        dotZ = (segment->start.z - hit.z) * (line.start.z - hit.z);
        if ((dotX + dotZ) <= 0.0f) {
            intersection->x = hitX;
            intersects = 1;
            intersection->y = hit.y;
            intersection->z = hit.z;
        }
    }
    return intersects;
}

/* NON_MATCHING: cameraSampleFloorFollowingRay - pass 1: structured loops and aggregate temporaries differ; full traversal reviewed. */
void cameraSampleFloorFollowingRay(s32 sampleCount, vec3f *cursor, vec3f *step, CameraSample *samples) {
    CameraSample *sample;
    f32 nextX;
    f32 predictedY;
    f32 nextZ;
    f32 ceilingHeight;
    f32 minHeight;
    f32 height;
    f32 stepNumber;
    s32 remaining;

    stepNumber = 1.0f;
    sample = samples;
    remaining = sampleCount;
    /* [V] 80091B98 is entered before the signed count test. */
    do {
        nextX = cursor->x + step->x;
        cursor->x = nextX;
        sample->position.x = nextX;
        predictedY = (step->y * stepNumber) + cursor->y;
        sample->position.y = predictedY;
        height = predictedY;
        nextZ = cursor->z + step->z;
        cursor->z = nextZ;
        sample->position.z = nextZ;
        collisionQueryFloorCeilingSamples(0U, sample, 1);
        if (cameraIsFloorSampleUsable(sample) != 0) {
            if (((s16) sample->floorValid != 0) && (sample->floorFlags & 0x400)) {
                height = sample->floor;
            } else {
                minHeight = 9.0f + sample->floor;
                if (height < minHeight) {
                    height = minHeight;
                    if (((s16) sample->ceilingValid != 0) && (sample->ceilingFlags & 0x400)) {
                        ceilingHeight = sample->ceiling;
                        if (minHeight > ceilingHeight) {
                            height = ceilingHeight;
                        }
                    }
                }
            }
            step->y = (height - cursor->y) / stepNumber;
        } else {
            sample->floorValid = 0;
        }
        stepNumber += 1.0f;
        remaining = (s32) ((u32) remaining - 1U);
        sample->position.y = height;
        sample += 1;
    } while (remaining > 0);
}

/* NON_MATCHING: cameraSolveOrbitDistance - pass 1: word wrap, typed collision results and edge aggregates change switch/local layout. */
f32 cameraSolveOrbitDistance(vecAngles3 *angles, s32 turn, vec3f *desired, CameraState *camera) {
    CameraSample boundarySamples[2];
    CameraSegment forwardEdge;
    CameraSegment sideEdgeA;
    CameraSegment sideEdgeB;
    CameraSegment testSegment;
    vec3f cursor;
    vec3f step;                            
    CameraSegment forwardCrossing;
    vec3f sideCrossingA;
    vec3f sideCrossingB;
    vec3f hitA;
    vec3f hitB;
    CameraCollider *testCollider;
    CameraCollider *probeCollider;
    CameraSample *sample;
    vec3f *probePosition;
    f32 temp_f0;
    f32 temp_f0_2;
    f32 temp_f0_3;
    f32 temp_f0_4;
    f32 temp_f0_5;
    f32 temp_f1_10;
    f32 temp_f1_11;
    f32 temp_f1_12;
    f32 temp_f1_13;
    f32 temp_f1_14;
    f32 temp_f1_15;
    f32 temp_f1_2;
    f32 temp_f1_3;
    f32 temp_f1_4;
    f32 temp_f1_5;
    f32 temp_f1_6;
    f32 temp_f1_7;
    f32 temp_f1_8;
    f32 temp_f1_9;
    f32 temp_f28;
    f32 temp_f2;
    f32 temp_f2_2;
    f32 temp_f2_3;
    f32 temp_f2_4;
    f32 temp_f2_5;
    f32 temp_f2_6;
    f32 horizontalDistanceSquared;
    f32 temp_f3;
    f32 temp_f3_10;
    f32 temp_f3_11;
    f32 temp_f3_12;
    f32 temp_f3_13;
    f32 temp_f3_2;
    f32 temp_f3_3;
    f32 temp_f3_4;
    f32 temp_f3_5;
    f32 temp_f3_6;
    f32 temp_f3_7;
    f32 temp_f3_8;
    f32 temp_f3_9;
    f32 temp_f4;
    f32 temp_f4_2;
    f32 temp_f4_3;
    f32 temp_f5;
    f32 temp_f5_2;
    f32 temp_f5_3;
    f32 var_f1;
    f32 var_f1_2;
    f32 distanceSquared;
    f32 heightDelta;
    f32 centerHeightDelta;
    f32 horizontalDistance;
    f32 horizontalLimit;
    f32 sampleDistance;
    f32 resolvedHeight;
    f64 temp_f1;
    s32 pitchDelta;
    s32 hitSideA;
    s32 hitCornerA;
    s32 currentPitch;
    s32 temp_r3;
    s32 temp_r3_2;
    s32 temp_r3_3;
    s32 temp_r3_5;
    s32 hitSideB;
    s32 hitCornerB;
    s32 adjustedPitch;
    s32 sampleCount;
    u32 temp_r0_2;
    u32 temp_r0_3;
    u32 overlapping;
    u32 boundaryMask;

    temp_f4 = desired->z - camera->center.z;
    temp_f3 = desired->x - camera->center.x;
    heightDelta = desired->y - camera->center.y;
    temp_f1 = fn_80291A5C((temp_f3 * temp_f3) + (temp_f4 * temp_f4));
    adjustedPitch = camera->adjustedPitch;
    currentPitch = (s32) (10430.381f * (f32) atan2(-heightDelta, temp_f1));
    pitchDelta = (u16) ((u32) adjustedPitch + (0x8000 - (u16) currentPitch)) - 0x8000;
    if (pitchDelta == 0) {

    } else {
        /* [V] Signed 16-bit delta / 5 then ceil-away-from-zero has
         * magnitude <= 6554, including the -32768 endpoint. */
        adjustedPitch = (s32) ((u32) currentPitch + (u32) (s32) fn_802918DC((f32) pitchDelta / 5.0f));
    }
    horizontalLimit = camera->limit * njCos(adjustedPitch);
    angles->y = (s32) ((u32) angles->y + (u32) turn);
    if (horizontalLimit > (f32) temp_f1) {
        temp_f28 = 2.0f + (f32) temp_f1;
        if (horizontalLimit > temp_f28) {
            horizontalLimit = temp_f28;
            heightDelta = -temp_f28 * njTan(adjustedPitch);
        }
        step.y = heightDelta;
        step.x = 0.0f;
        step.z = horizontalLimit;
        vecRotateY(&step, &step, angles->y);
        camera->samples[0].position.x = camera->center.x + step.x;
        camera->samples[0].position.y = camera->center.y + step.y;
        camera->samples[0].position.z = camera->center.z + step.z;
        camera->testCollider->position->x = camera->samples[0].position.x;
        camera->testCollider->position->y = camera->samples[0].position.y;
        camera->testCollider->position->z = camera->samples[0].position.z;
        collisionQueryFloorCeilingSamples(0U, camera->samples, 1);
        if ((cameraIsFloorSampleUsable(camera->samples) == 0) || (testCollider = camera->testCollider, colliderUpdateWorldShapes(testCollider), temp_r3 = colliderFindOverlapByMask(0x1800U, testCollider) != 0, ((((u32) (temp_r3 | -temp_r3) >> 0x1FU) == 0) == 0))) {
            horizontalLimit = (f32) temp_f1;
        }
    } else {
        heightDelta = -camera->limit * njSin(adjustedPitch);
    }
    sampleDistance = horizontalLimit / 6.0f;
    step.x = 0.0f;
    step.z = sampleDistance;
    step.y = heightDelta / 6.0f;
    vecRotateY(&step, &step, angles->y);
    cursor.x = camera->center.x;
    cursor.y = camera->center.y;
    cursor.z = camera->center.z;
    cameraSampleFloorFollowingRay(6, &cursor, &step, camera->samples);
    probeCollider = camera->testCollider;
    sample = camera->samples;
    sampleCount = 1;
    for (;;) {
    probeCollider->position->x = sample[1].position.x;
    probeCollider->position->y = sample[1].position.y;
    probeCollider->position->z = sample[1].position.z;
    colliderUpdateWorldShapes(probeCollider);
    temp_r3_2 = colliderFindOverlapByMask(0x1A00U, probeCollider) != 0;
    temp_r0_2 = (u32) (temp_r3_2 | -temp_r3_2) >> 0x1FU;
    if (((s16) sample[1].floorValid != 0) && ((s32) temp_r0_2 == 0)) {
        sampleCount += 1;
        sample += 1;
        if (sampleCount < 6) {
            continue;
        }
    }
        break;
    }
    probeCollider->position->x = sample->position.x;
    probeCollider->position->y = sample->position.y;
    probeCollider->position->z = sample->position.z;
    colliderUpdateWorldShapes(probeCollider);
    temp_r3_3 = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
    overlapping = (u32) (temp_r3_3 | -temp_r3_3) >> 0x1FU;
    horizontalDistance = sampleDistance * (f32) sampleCount;
    if (overlapping != 0) {
        if (((s16) sample->floorValid != 0) && ((s32) overlapping != 0)) {
            shapeComputeSeparation(&forwardCrossing.start, lbl_8030E7F0.unk10, lbl_8030E7F0.unk1C);
            probePosition = probeCollider->position;
            temp_f1_2 = (probePosition->z + forwardCrossing.start.z) - camera->center.z;
            temp_f2 = (probePosition->x + forwardCrossing.start.x) - camera->center.x;
            temp_f1_3 = (temp_f2 * temp_f2) + (temp_f1_2 * temp_f1_2);
            if (temp_f1_3 < (horizontalDistance * horizontalDistance)) {
                temp_f1_4 = fn_80291A5C(temp_f1_3);
                horizontalDistance = temp_f1_4;
                temp_f5 = temp_f1_4 / 6.0f;
                temp_f3_2 = (temp_f5 * step.x) / sampleDistance;
                step.x = temp_f3_2;
                step.y = (temp_f5 * step.y) / sampleDistance;
                step.z = (temp_f5 * step.z) / sampleDistance;
                sampleDistance = temp_f5;
                sample->position.x = (6.0f * temp_f3_2) + camera->center.x;
                sample->position.y = (6.0f * step.y) + camera->center.y;
                sample->position.z = (6.0f * step.z) + camera->center.z;
                collisionQueryFloorCeilingSamples(0U, sample, 1);
                sample->floorValid = cameraIsFloorSampleUsable(sample);
                overlapping = 0;
            }
        }
        if (((s32) overlapping != 0) && (sampleCount > 1)) {
            do {
            probeCollider->position->x = sample[-1].position.x;
            probeCollider->position->y = sample[-1].position.y;
            temp_f0 = sample[-1].position.z;
            sample -= 1;
            probeCollider->position->z = temp_f0;
            colliderUpdateWorldShapes(probeCollider);
            temp_r3_5 = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
            sampleCount -= 1;
            temp_r0_3 = (u32) (temp_r3_5 | -temp_r3_5) >> 0x1FU;
            } while (sampleCount > 1 && temp_r0_3 != 0);
            horizontalDistance = sampleDistance * (f32) sampleCount;
        }
    }
    temp_f2_2 = (6.0f * step.x) / sampleDistance;
    step.x = temp_f2_2;
    temp_f0_2 = (6.0f * step.z) / sampleDistance;
    step.y = (6.0f * step.y) / sampleDistance;
    step.z = temp_f0_2;
    sample[1].position.x = (f32) (sample->position.x + temp_f2_2);
    sample[1].position.y = (f32) (sample->position.y + step.y);
    sample[1].position.z = (f32) (sample->position.z + temp_f0_2);
    collisionQueryFloorCeilingSamples(0U, sample + 1, 1);
    if (cameraIsFloorSampleUsable(sample + 1) == 0) {
        sample[1].floorValid = 0;
    }
    vecRotateY(&step, &step, 0x4000);
    temp_f1_5 = step.x * 2.0f;
    temp_f0_3 = step.z * 2.0f;
    step.x = temp_f1_5;
    step.z = temp_f0_3;
    sample[2].position.x = (f32) (sample->position.x + temp_f1_5);
    sample[2].position.y = (f32) sample->position.y;
    sample[2].position.z = (f32) (sample->position.z + temp_f0_3);
    collisionQueryFloorCeilingSamples(0U, sample + 2, 1);
    if (cameraIsFloorSampleUsable(sample + 2) == 0) {
        sample[2].floorValid = 0;
    }
    sample[3].position.x = (f32) (sample->position.x - step.x);
    sample[3].position.y = (f32) sample->position.y;
    sample[3].position.z = (f32) (sample->position.z - step.z);
    collisionQueryFloorCeilingSamples(0U, sample + 3, 1);
    if (cameraIsFloorSampleUsable(sample + 3) == 0) {
        sample[3].floorValid = 0;
    }
    if ((s16) sample->floorValid != 0) {
        boundaryMask = 0;
        if (((s16) sample[1].floorValid == 0) && (cameraFindFloorBoundaryEdge(&forwardCrossing.start, &forwardEdge, sample) != 0)) {
            boundaryMask = 1;
        }
        boundarySamples[0] = *sample;
        if ((s16) sample[2].floorValid == 0) {
            boundarySamples[1].position.x = sample[2].position.x;
            boundarySamples[1].position.y = sample[2].position.y;
            boundarySamples[1].position.z = sample[2].position.z;
            if (cameraFindFloorBoundaryEdge(&sideCrossingA, &sideEdgeA, &boundarySamples[0]) != 0) {
                boundaryMask |= 2;
            }
        }
        if ((s16) sample[3].floorValid == 0) {
            boundarySamples[1].position.x = sample[3].position.x;
            boundarySamples[1].position.y = sample[3].position.y;
            boundarySamples[1].position.z = sample[3].position.z;
            if (cameraFindFloorBoundaryEdge(&sideCrossingB, &sideEdgeB, &boundarySamples[0]) != 0) {
                boundaryMask |= 4;
            }
        }
        testSegment.start.x = camera->center.x;
        testSegment.start.y = camera->center.y;
        testSegment.start.z = camera->center.z;
        testSegment.end.x = sample->position.x;
        resolvedHeight = sample->position.y;
        testSegment.end.y = resolvedHeight;
        testSegment.end.z = sample->position.z;
        switch (boundaryMask) {
        case 1:
            if (cameraIntersectOffsetEdgePlane(&hitA, &forwardEdge, 0, &testSegment) != 0) {
                temp_f3_3 = hitA.z - testSegment.start.z;
                resolvedHeight = hitA.y;
                temp_f1_6 = hitA.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_6 * temp_f1_6) + (temp_f3_3 * temp_f3_3));
            }
            break;
        case 2:
            if (cameraIntersectOffsetEdgePlane(&hitA, &sideEdgeA, 0, &testSegment) != 0) {
                temp_f3_4 = hitA.z - testSegment.start.z;
                resolvedHeight = hitA.y;
                temp_f1_7 = hitA.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_7 * temp_f1_7) + (temp_f3_4 * temp_f3_4));
            }
            break;
        case 3:
            if (cameraIntersectOffsetEdgePlane(&hitA, &forwardCrossing, &sideCrossingA, &testSegment) != 0) {
                temp_f3_5 = hitA.z - testSegment.start.z;
                resolvedHeight = hitA.y;
                temp_f1_8 = hitA.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_8 * temp_f1_8) + (temp_f3_5 * temp_f3_5));
            }
            break;
        case 4:
            if (cameraIntersectOffsetEdgePlane(&hitB, &sideEdgeB, 0, &testSegment) != 0) {
                temp_f3_6 = hitB.z - testSegment.start.z;
                resolvedHeight = hitB.y;
                temp_f1_9 = hitB.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_9 * temp_f1_9) + (temp_f3_6 * temp_f3_6));
            }
            break;
        case 5:
            if (cameraIntersectOffsetEdgePlane(&hitB, &forwardCrossing, &sideCrossingB, &testSegment) != 0) {
                temp_f3_7 = hitB.z - testSegment.start.z;
                resolvedHeight = hitB.y;
                temp_f1_10 = hitB.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_10 * temp_f1_10) + (temp_f3_7 * temp_f3_7));
            }
            break;
        case 6:
            hitSideA = cameraIntersectOffsetEdgePlane(&hitA, &sideEdgeA, 0, &testSegment);
            hitSideB = cameraIntersectOffsetEdgePlane(&hitB, &sideEdgeB, 0, &testSegment);
            if ((hitSideA != 0) && (hitSideB != 0)) {
                temp_f5_2 = hitA.z - testSegment.start.z;
                temp_f4_2 = hitB.z - testSegment.start.z;
                temp_f2_3 = testSegment.start.x;
                temp_f3_8 = hitA.x - temp_f2_3;
                temp_f2_4 = hitB.x - temp_f2_3;
                var_f1 = (temp_f3_8 * temp_f3_8) + (temp_f5_2 * temp_f5_2);
                temp_f0_4 = (temp_f2_4 * temp_f2_4) + (temp_f4_2 * temp_f4_2);
                if (var_f1 > temp_f0_4) {
                    var_f1 = temp_f0_4;
                    resolvedHeight = hitB.y;
                } else {
                    resolvedHeight = hitA.y;
                }
                horizontalDistance = fn_80291A5C(var_f1);
            } else if (hitSideA != 0) {
                temp_f3_9 = hitA.z - testSegment.start.z;
                resolvedHeight = hitA.y;
                temp_f1_11 = hitA.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_11 * temp_f1_11) + (temp_f3_9 * temp_f3_9));
            } else if (hitSideB != 0) {
                temp_f3_10 = hitB.z - testSegment.start.z;
                resolvedHeight = hitB.y;
                temp_f1_12 = hitB.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_12 * temp_f1_12) + (temp_f3_10 * temp_f3_10));
            }
            break;
        case 7:
            hitCornerA = cameraIntersectOffsetEdgePlane(&hitA, &forwardCrossing, &sideCrossingA, &testSegment);
            hitCornerB = cameraIntersectOffsetEdgePlane(&hitB, &forwardCrossing, &sideCrossingB, &testSegment);
            if ((hitCornerA != 0) && (hitCornerB != 0)) {
                temp_f5_3 = hitA.z - testSegment.start.z;
                temp_f4_3 = hitB.z - testSegment.start.z;
                temp_f2_5 = testSegment.start.x;
                temp_f3_11 = hitA.x - temp_f2_5;
                temp_f2_6 = hitB.x - temp_f2_5;
                var_f1_2 = (temp_f3_11 * temp_f3_11) + (temp_f5_3 * temp_f5_3);
                temp_f0_5 = (temp_f2_6 * temp_f2_6) + (temp_f4_3 * temp_f4_3);
                if (var_f1_2 > temp_f0_5) {
                    var_f1_2 = temp_f0_5;
                    resolvedHeight = hitB.y;
                } else {
                    resolvedHeight = hitA.y;
                }
                horizontalDistance = fn_80291A5C(var_f1_2);
            } else if (hitCornerA != 0) {
                temp_f3_12 = hitA.z - testSegment.start.z;
                resolvedHeight = hitA.y;
                temp_f1_13 = hitA.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_13 * temp_f1_13) + (temp_f3_12 * temp_f3_12));
            } else if (hitCornerB != 0) {
                temp_f3_13 = hitB.z - testSegment.start.z;
                resolvedHeight = hitB.y;
                temp_f1_14 = hitB.x - testSegment.start.x;
                horizontalDistance = fn_80291A5C((temp_f1_14 * temp_f1_14) + (temp_f3_13 * temp_f3_13));
            }
            break;
        }
        centerHeightDelta = camera->center.y - resolvedHeight;
    } else {
        centerHeightDelta = camera->center.y - sample->position.y;
    }
    horizontalDistanceSquared = horizontalDistance * horizontalDistance;
    distanceSquared = (centerHeightDelta * centerHeightDelta) + horizontalDistanceSquared;
    if (distanceSquared < 144.0f) {
        temp_f1_15 = 0.5f * fn_80291A5C(144.0f - horizontalDistanceSquared);
        if (temp_f1_15 > -centerHeightDelta) {
            centerHeightDelta = -temp_f1_15;
            distanceSquared = (temp_f1_15 * temp_f1_15) + horizontalDistanceSquared;
        }
    }
    angles->x = (s32) (10430.381f * (f32) atan2((f64) centerHeightDelta, (f64) horizontalDistance));
    return fn_80291A5C(distanceSquared);
}

/* NON_MATCHING: cameraSolveOrbitWithSideAvoidance - pass 1: word wrap, typed collision results and edge aggregates change switch/local layout. */
f32 cameraSolveOrbitWithSideAvoidance(vecAngles3 *angles, s32 turn, vec3f *desired, CameraState *camera) {
    CameraSample boundarySamples[2];
    CameraSegment forwardEdge;
    CameraSegment sideEdgeA;
    CameraSegment sideEdgeB;
    CameraSegment testSegment;                             
    vec3f cursor;
    vec3f step;                            
    CameraSegment forwardCrossing;
    vec3f sideCrossingA;
    vec3f sideCrossingB;
    vec3f hitA;
    vec3f hitB;
    CameraCollider *probeCollider;
    CameraSample *sample;
    vec3f *probePosition;
    f32 temp_f0;
    f32 temp_f0_2;
    f32 temp_f0_3;
    f32 temp_f0_4;
    f32 temp_f1_10;
    f32 temp_f1_11;
    f32 temp_f1_12;
    f32 temp_f1_2;
    f32 temp_f1_3;
    f32 temp_f1_4;
    f32 temp_f1_5;
    f32 temp_f1_6;
    f32 temp_f1_7;
    f32 temp_f1_8;
    f32 temp_f1_9;
    f32 heightDelta;
    f32 temp_f28_2;
    f32 temp_f2;
    f32 temp_f2_10;
    f32 temp_f2_2;
    f32 temp_f2_3;
    f32 temp_f2_4;
    f32 temp_f2_5;
    f32 temp_f2_6;
    f32 temp_f2_7;
    f32 temp_f2_8;
    f32 temp_f2_9;
    f32 horizontalDistanceSquared;
    f32 temp_f3;
    f32 temp_f3_10;
    f32 temp_f3_11;
    f32 temp_f3_12;
    f32 temp_f3_13;
    f32 temp_f3_14;
    f32 temp_f3_2;
    f32 temp_f3_3;
    f32 temp_f3_4;
    f32 temp_f3_5;
    f32 temp_f3_6;
    f32 temp_f3_7;
    f32 temp_f3_8;
    f32 temp_f3_9;
    f32 temp_f4;
    f32 temp_f4_2;
    f32 temp_f4_3;
    f32 temp_f4_4;
    f32 temp_f4_5;
    f32 temp_f4_6;
    f32 temp_f5;
    f32 temp_f5_2;
    f32 var_f1;
    f32 distanceSquared;
    f32 horizontalDistance;
    f32 verticalDistance;
    f32 centerHeightDelta;
    f32 sampleDistance;
    f32 resolvedHeight;
    f64 temp_f1;
    s16 temp_r4;
    s32 pitchDelta;
    s32 hitCornerA;
    s32 currentPitch;
    s32 temp_r3;
    s32 temp_r3_3;
    s32 temp_r3_4;
    s32 temp_r3_5;
    s32 hitCornerB;
    s32 adjustedPitch;
    s32 retreatSteps;
    u32 temp_r3_6;
    u32 overlapping;
    u32 boundaryMask;

    temp_f4 = desired->z - camera->center.z;
    temp_f3 = desired->x - camera->center.x;
    heightDelta = desired->y - camera->center.y;
    temp_f1 = fn_80291A5C((temp_f3 * temp_f3) + (temp_f4 * temp_f4));
    adjustedPitch = camera->adjustedPitch;
    currentPitch = (s32) (10430.381f * (f32) atan2(-heightDelta, temp_f1));
    pitchDelta = (u16) ((u32) adjustedPitch + (0x8000 - (u16) currentPitch)) - 0x8000;
    if (pitchDelta == 0) {

    } else {
        /* [V] Signed 16-bit delta / 5 then ceil-away-from-zero has
         * magnitude <= 6554, including the -32768 endpoint. */
        adjustedPitch = (s32) ((u32) currentPitch + (u32) (s32) fn_802918DC((f32) pitchDelta / 5.0f));
    }
    horizontalDistance = camera->limit * njCos(adjustedPitch);
    temp_f28_2 = 2.0f + (f32) temp_f1;
    if (horizontalDistance > temp_f28_2) {
        horizontalDistance = temp_f28_2;
        verticalDistance = -temp_f28_2 * njTan(adjustedPitch);
    } else {
        verticalDistance = -camera->limit * njSin(adjustedPitch);
    }
    sampleDistance = horizontalDistance / 6.0f;
    step.x = 0.0f;
    step.z = sampleDistance;
    step.y = verticalDistance / 6.0f;
    angles->y = (s32) ((u32) angles->y + (u32) turn);
    vecRotateY(&step, &step, angles->y);
    cursor.x = camera->center.x;
    cursor.y = camera->center.y;
    cursor.z = camera->center.z;
    cameraSampleFloorFollowingRay(6, &cursor, &step, camera->samples);
    probeCollider = camera->testCollider;
    sample = &camera->samples[5];
    probeCollider->position->x = camera->samples[5].position.x;
    probeCollider->position->y = camera->samples[5].position.y;
    probeCollider->position->z = camera->samples[5].position.z;
    colliderUpdateWorldShapes(probeCollider);
    temp_r3 = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
    temp_r4 = camera->samples[5].floorValid;
    overlapping = (u32) (temp_r3 | -temp_r3) >> 0x1FU;
    if ((temp_r4 == 0) || ((s32) overlapping != 0)) {
        if ((temp_r4 != 0) && ((s32) overlapping != 0)) {
            shapeComputeSeparation(&forwardCrossing.start, lbl_8030E7F0.unk10, lbl_8030E7F0.unk1C);
            probePosition = probeCollider->position;
            temp_f1_2 = (probePosition->z + forwardCrossing.start.z) - camera->center.z;
            temp_f2 = (probePosition->x + forwardCrossing.start.x) - camera->center.x;
            temp_f1_3 = (temp_f2 * temp_f2) + (temp_f1_2 * temp_f1_2);
            if (temp_f1_3 < (horizontalDistance * horizontalDistance)) {
                temp_f1_4 = fn_80291A5C(temp_f1_3);
                horizontalDistance = temp_f1_4;
                temp_f5 = temp_f1_4 / 6.0f;
                temp_f3_2 = (temp_f5 * step.x) / sampleDistance;
                step.x = temp_f3_2;
                step.y = (temp_f5 * step.y) / sampleDistance;
                step.z = (temp_f5 * step.z) / sampleDistance;
                sampleDistance = temp_f5;
                camera->samples[5].position.x = (6.0f * temp_f3_2) + camera->center.x;
                camera->samples[5].position.y = (6.0f * step.y) + camera->center.y;
                camera->samples[5].position.z = (6.0f * step.z) + camera->center.z;
                collisionQueryFloorCeilingSamples(0U, sample, 1);
                camera->samples[5].floorValid = cameraIsFloorSampleUsable(sample);
                probeCollider->position->x = camera->samples[5].position.x;
                probeCollider->position->y = camera->samples[5].position.y;
                probeCollider->position->z = camera->samples[5].position.z;
                colliderUpdateWorldShapes(probeCollider);
                temp_r3_3 = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
                overlapping = (u32) (temp_r3_3 | -temp_r3_3) >> 0x1FU;
            }
        } else if (horizontalDistance > (f32) temp_f1) {
            step.y /= sampleDistance;
            if (turn == 0) {
                camera->samples[5].position.x = desired->x;
                camera->samples[5].position.y = cursor.y + ((6.0f * step.y * (f32) temp_f1) / horizontalDistance);
                camera->samples[5].position.z = desired->z;
            } else {
                camera->samples[5].position.x = desired->x - camera->center.x;
                camera->samples[5].position.y = cursor.y + ((6.0f * step.y * (f32) temp_f1) / horizontalDistance);
                camera->samples[5].position.z = desired->z - camera->center.z;
                vecRotateY(&sample->position, &sample->position, (s32) (0U - (u32) turn));
                camera->samples[5].position.x += camera->center.x;
                camera->samples[5].position.z += camera->center.z;
            }
            collisionQueryFloorCeilingSamples(0U, sample, 1);
            if (cameraIsFloorSampleUsable(sample) == 0) {
                horizontalDistance = (f32) temp_f1;
                camera->samples[5].floorValid = 0;
                sampleDistance = (f32) temp_f1 / 6.0f;
            }
            probeCollider->position->x = camera->samples[5].position.x;
            probeCollider->position->y = camera->samples[5].position.y;
            probeCollider->position->z = camera->samples[5].position.z;
            colliderUpdateWorldShapes(probeCollider);
            temp_r3_4 = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
            overlapping = (u32) (temp_r3_4 | -temp_r3_4) >> 0x1FU;
        }
        if (((s16) camera->samples[5].floorValid == 0) || ((s32) overlapping != 0)) {
            retreatSteps = 5;
            do {
            probeCollider->position->x = sample[-1].position.x;
            probeCollider->position->y = sample[-1].position.y;
            temp_f0 = sample[-1].position.z;
            sample -= 1;
            probeCollider->position->z = temp_f0;
            colliderUpdateWorldShapes(probeCollider);
            temp_r3_5 = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
            retreatSteps -= 1;
            temp_r3_6 = (u32) (temp_r3_5 | -temp_r3_5) >> 0x1FU;
            } while (retreatSteps > 0 && (sample->floorValid == 0 || temp_r3_6 != 0));
            temp_f3_3 = sample->position.z - camera->center.z;
            temp_f1_5 = sample->position.x - camera->center.x;
            horizontalDistance = fn_80291A5C((temp_f1_5 * temp_f1_5) + (temp_f3_3 * temp_f3_3));
        }
    }
    temp_f2_2 = (6.0f * step.x) / sampleDistance;
    step.x = temp_f2_2;
    temp_f0_2 = (6.0f * step.z) / sampleDistance;
    step.y = (6.0f * step.y) / sampleDistance;
    step.z = temp_f0_2;
    sample[1].position.x = (f32) (sample->position.x + temp_f2_2);
    sample[1].position.y = (f32) (sample->position.y + step.y);
    sample[1].position.z = (f32) (sample->position.z + temp_f0_2);
    collisionQueryFloorCeilingSamples(0U, sample + 1, 1);
    if (cameraIsFloorSampleUsable(sample + 1) == 0) {
        sample[1].floorValid = 0;
    }
    vecRotateY(&step, &step, 0x4000);
    temp_f1_6 = step.x * 2.0f;
    temp_f0_3 = step.z * 2.0f;
    step.x = temp_f1_6;
    step.z = temp_f0_3;
    sample[2].position.x = (f32) (sample->position.x + temp_f1_6);
    sample[2].position.y = (f32) sample->position.y;
    sample[2].position.z = (f32) (sample->position.z + temp_f0_3);
    collisionQueryFloorCeilingSamples(0U, sample + 2, 1);
    if (cameraIsFloorSampleUsable(sample + 2) == 0) {
        sample[2].floorValid = 0;
    }
    sample[3].position.x = (f32) (sample->position.x - step.x);
    sample[3].position.y = (f32) sample->position.y;
    sample[3].position.z = (f32) (sample->position.z - step.z);
    collisionQueryFloorCeilingSamples(0U, sample + 3, 1);
    if (cameraIsFloorSampleUsable(sample + 3) == 0) {
        sample[3].floorValid = 0;
    }
    if ((s16) sample->floorValid != 0) {
        boundaryMask = 0;
        if (((s16) sample[1].floorValid == 0) && (cameraFindFloorBoundaryEdge(&forwardCrossing.start, &forwardEdge, sample) != 0)) {
            boundaryMask = 1;
        }
        boundarySamples[0] = *sample;
        if ((s16) sample[2].floorValid == 0) {
            boundarySamples[1].position.x = sample[2].position.x;
            boundarySamples[1].position.y = sample[2].position.y;
            boundarySamples[1].position.z = sample[2].position.z;
            if (cameraFindFloorBoundaryEdge(&sideCrossingA, &sideEdgeA, &boundarySamples[0]) != 0) {
                boundaryMask |= 2;
            }
        }
        if ((s16) sample[3].floorValid == 0) {
            boundarySamples[1].position.x = sample[3].position.x;
            boundarySamples[1].position.y = sample[3].position.y;
            boundarySamples[1].position.z = sample[3].position.z;
            if (cameraFindFloorBoundaryEdge(&sideCrossingB, &sideEdgeB, &boundarySamples[0]) != 0) {
                boundaryMask |= 4;
            }
        }
        resolvedHeight = sample->position.y;
        switch (boundaryMask) {
        case 1:
            testSegment.start.x = camera->center.x;
            testSegment.start.y = camera->center.y;
            testSegment.start.z = camera->center.z;
            testSegment.end.x = sample->position.x;
            testSegment.end.y = resolvedHeight;
            testSegment.end.z = sample->position.z;
            if (cameraIntersectOffsetEdgePlane(&hitA, &forwardEdge, 0, &testSegment) != 0) {
                temp_f3_4 = hitA.z - camera->center.z;
                resolvedHeight = hitA.y;
                temp_f1_7 = hitA.x - camera->center.x;
                horizontalDistance = fn_80291A5C((temp_f1_7 * temp_f1_7) + (temp_f3_4 * temp_f3_4));
            }
            break;
        case 2:
            testSegment.start.x = sample[3].position.x;
            testSegment.start.y = sample[3].position.y;
            testSegment.start.z = sample[3].position.z;
            testSegment.end.x = sample[2].position.x;
            testSegment.end.y = sample[2].position.y;
            testSegment.end.z = sample[2].position.z;
            if (cameraIntersectOffsetEdgePlane(&hitA, &sideEdgeA, 0, &testSegment) != 0) {
                temp_f4_2 = hitA.x;
                temp_f3_5 = sample->position.x - temp_f4_2;
                step.x = temp_f3_5;
                temp_f2_3 = sample->position.z - hitA.z;
                step.z = temp_f2_3;

                if ((((testSegment.start.x - temp_f4_2) * temp_f3_5) + ((testSegment.start.z - hitA.z) * temp_f2_3)) <= 0.0f) {
                    angles->y = vecGetYawAngle(camera->center.x - temp_f4_2, camera->center.z - hitA.z);
                }
            }
            break;
        case 3:
            testSegment.start.x = sample[3].position.x;
            testSegment.start.y = sample[3].position.y;
            testSegment.start.z = sample[3].position.z;
            testSegment.end.x = sample[2].position.x;
            testSegment.end.y = sample[2].position.y;
            testSegment.end.z = sample[2].position.z;
            if (cameraIntersectOffsetEdgePlane(&hitA, &forwardCrossing, &sideCrossingA, (CameraSegment *) &testSegment) != 0) {
                temp_f2_4 = testSegment.start.z - hitA.z;
                temp_f4_3 = hitA.x;
                temp_f3_6 = testSegment.start.x - temp_f4_3;
                step.z = temp_f2_4;
                step.x = temp_f3_6;

                if ((((sample->position.x - temp_f4_3) * temp_f3_6) + ((sample->position.z - hitA.z) * temp_f2_4)) <= 0.0f) {
                    angles->y = vecGetYawAngle(camera->center.x - temp_f4_3, camera->center.z - hitA.z);
                }
            }
            testSegment.start.x = camera->center.x;
            testSegment.start.y = camera->center.y;
            testSegment.start.z = camera->center.z;
            testSegment.end.x = sample->position.x;
            testSegment.end.y = sample->position.y;
            testSegment.end.z = sample->position.z;
            if (cameraIntersectOffsetEdgePlane(&hitA, &forwardEdge, 0, (CameraSegment *) &testSegment) != 0) {
                temp_f3_7 = hitA.z - camera->center.z;
                resolvedHeight = hitA.y;
                temp_f1_8 = hitA.x - camera->center.x;
                horizontalDistance = fn_80291A5C((temp_f1_8 * temp_f1_8) + (temp_f3_7 * temp_f3_7));
            }
            break;
        case 4:
            testSegment.start.x = sample[2].position.x;
            testSegment.start.y = sample[2].position.y;
            testSegment.start.z = sample[2].position.z;
            testSegment.end.x = sample[3].position.x;
            testSegment.end.y = sample[3].position.y;
            testSegment.end.z = sample[3].position.z;
            if (cameraIntersectOffsetEdgePlane(&hitB, &sideEdgeB, 0, (CameraSegment *) &testSegment) != 0) {
                temp_f4_4 = hitB.x;
                temp_f3_8 = sample->position.x - temp_f4_4;
                step.x = temp_f3_8;
                temp_f2_5 = sample->position.z - hitB.z;
                step.z = temp_f2_5;

                if ((((testSegment.start.x - temp_f4_4) * temp_f3_8) + ((testSegment.start.z - hitB.z) * temp_f2_5)) <= 0.0f) {
                    angles->y = vecGetYawAngle(camera->center.x - temp_f4_4, camera->center.z - hitB.z);
                }
            }
            break;
        case 5:
            testSegment.start.x = sample[2].position.x;
            testSegment.start.y = sample[2].position.y;
            testSegment.start.z = sample[2].position.z;
            testSegment.end.x = sample[3].position.x;
            testSegment.end.y = sample[3].position.y;
            testSegment.end.z = sample[3].position.z;
            if (cameraIntersectOffsetEdgePlane(&hitB, &forwardCrossing, &sideCrossingB, (CameraSegment *) &testSegment) != 0) {
                temp_f2_6 = testSegment.start.z - hitB.z;
                temp_f4_5 = hitB.x;
                temp_f3_9 = testSegment.start.x - temp_f4_5;
                step.z = temp_f2_6;
                step.x = temp_f3_9;

                if ((((sample->position.x - temp_f4_5) * temp_f3_9) + ((sample->position.z - hitB.z) * temp_f2_6)) <= 0.0f) {
                    angles->y = vecGetYawAngle(camera->center.x - temp_f4_5, camera->center.z - hitB.z);
                }
            }
            testSegment.start.x = camera->center.x;
            testSegment.start.y = camera->center.y;
            testSegment.start.z = camera->center.z;
            testSegment.end.x = sample->position.x;
            testSegment.end.y = sample->position.y;
            testSegment.end.z = sample->position.z;
            if (cameraIntersectOffsetEdgePlane(&hitA, &forwardEdge, 0, (CameraSegment *) &testSegment) != 0) {
                temp_f3_10 = hitA.z - camera->center.z;
                resolvedHeight = hitA.y;
                temp_f1_9 = hitA.x - camera->center.x;
                horizontalDistance = fn_80291A5C((temp_f1_9 * temp_f1_9) + (temp_f3_10 * temp_f3_10));
            }
            break;
        case 6:
            temp_f3_11 = (sideCrossingA.x + sideCrossingB.x) * 0.5f;
            temp_f2_7 = (sideCrossingA.z + sideCrossingB.z) * 0.5f;
            sideCrossingA.x = temp_f3_11;
            sideCrossingA.z = temp_f2_7;
            angles->y = vecGetYawAngle(camera->center.x - temp_f3_11, camera->center.z - temp_f2_7);
            resolvedHeight = sample->position.y;
            break;
        case 7:
            testSegment.start.x = camera->center.x;
            testSegment.start.y = camera->center.y;
            testSegment.start.z = camera->center.z;
            testSegment.end.x = sample->position.x;
            testSegment.end.y = resolvedHeight;
            testSegment.end.z = sample->position.z;
            hitCornerA = cameraIntersectOffsetEdgePlane(&hitA, &forwardCrossing, &sideCrossingA, (CameraSegment *) &testSegment);
            hitCornerB = cameraIntersectOffsetEdgePlane(&hitB, &forwardCrossing, &sideCrossingB, (CameraSegment *) &testSegment);
            if ((hitCornerA != 0) && (hitCornerB != 0)) {
                temp_f2_8 = camera->center.z;
                temp_f5_2 = hitA.z - temp_f2_8;
                temp_f4_6 = hitB.z - temp_f2_8;
                temp_f2_9 = camera->center.x;
                temp_f3_12 = hitA.x - temp_f2_9;
                temp_f2_10 = hitB.x - temp_f2_9;
                var_f1 = (temp_f3_12 * temp_f3_12) + (temp_f5_2 * temp_f5_2);
                temp_f0_4 = (temp_f2_10 * temp_f2_10) + (temp_f4_6 * temp_f4_6);
                if (var_f1 > temp_f0_4) {
                    var_f1 = temp_f0_4;
                    resolvedHeight = hitB.y;
                } else {
                    resolvedHeight = hitA.y;
                }
                horizontalDistance = fn_80291A5C(var_f1);
            } else if (hitCornerA != 0) {
                temp_f3_13 = hitA.z - camera->center.z;
                resolvedHeight = hitA.y;
                temp_f1_10 = hitA.x - camera->center.x;
                horizontalDistance = fn_80291A5C((temp_f1_10 * temp_f1_10) + (temp_f3_13 * temp_f3_13));
            } else if (hitCornerB != 0) {
                temp_f3_14 = hitB.z - camera->center.z;
                resolvedHeight = hitB.y;
                temp_f1_11 = hitB.x - camera->center.x;
                horizontalDistance = fn_80291A5C((temp_f1_11 * temp_f1_11) + (temp_f3_14 * temp_f3_14));
            }
            break;
        }
        centerHeightDelta = camera->center.y - resolvedHeight;
    } else {
        centerHeightDelta = camera->center.y - sample->position.y;
    }
    horizontalDistanceSquared = horizontalDistance * horizontalDistance;
    distanceSquared = (centerHeightDelta * centerHeightDelta) + horizontalDistanceSquared;
    if (distanceSquared < 144.0f) {
        temp_f1_12 = 0.5f * fn_80291A5C(144.0f - horizontalDistanceSquared);
        if (temp_f1_12 > -centerHeightDelta) {
            centerHeightDelta = -temp_f1_12;
            distanceSquared = (temp_f1_12 * temp_f1_12) + horizontalDistanceSquared;
        }
    }
    angles->x = (s32) (10430.381f * (f32) atan2((f64) centerHeightDelta, (f64) horizontalDistance));
    return fn_80291A5C(distanceSquared);
}

/* NON_MATCHING: cameraAdjustTurnForColliderSeparation - pass 1: typed collision-pointer Boolean normalization and wrapped angle temporaries change register lifetimes. */
s32 cameraAdjustTurnForColliderSeparation(s32 baseYaw, s32 turn, vec3f *desired, CameraState *camera) {
    vec3f forwardStep;                            
    vec3f sideOffset;
    vec3f separation;
    CameraCollider *probeCollider;
    CameraSample *sample;
    vec3f *positionA;
    vec3f *positionB;
    f32 toCenterAX;
    f32 toCenterBZ;
    f32 toCenterAZ;
    f32 toCenterBX;
    f32 probeZ;
    f32 probeY;
    f32 probeX;
    s32 overlapA;
    s32 correctionA;
    s32 overlapB;
    s32 correctionB;
    s32 magnitudeA;
    s32 magnitudeB;
    s32 maxCorrection;
    s32 correction;
    s32 remainingPairs;
    u32 yawA;
    u32 yawB;

    probeX = desired->x;
    forwardStep.x = probeX - camera->center.x;
    probeY = desired->y;
    forwardStep.y = probeY - camera->center.y;
    probeZ = desired->z;
    forwardStep.z = probeZ - camera->center.z;
    if (turn != 0) {
        vecRotateY(&forwardStep, &forwardStep, turn);
        probeX = forwardStep.x + camera->center.x;
        probeY = forwardStep.y + camera->center.y;
        probeZ = forwardStep.z + camera->center.z;
    }
    forwardStep.y = 0.0f;
    njUnitVector(&forwardStep);
    forwardStep.x = forwardStep.x * 4.0f;
    forwardStep.z *= 4.0f;
    vecRotateY(&sideOffset, &forwardStep, 0x4000);
    sample = camera->samples;
    remainingPairs = 2;
    maxCorrection = 0;
    correction = 0;
    forwardStep.x *= 2.0f;
    forwardStep.z *= 2.0f;
    probeCollider = camera->testCollider;
    probeCollider->position->y = probeY;
    do {
        sample->position.x = probeX + sideOffset.x;
        sample->position.z = probeZ + sideOffset.z;
        sample[1].position.x = (f32) (probeX - sideOffset.x);
        sample[1].position.z = (f32) (probeZ - sideOffset.z);
        probeCollider->position->x = sample->position.x;
        probeCollider->position->z = sample->position.z;
        colliderUpdateWorldShapes(probeCollider);
        overlapA = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
        if (((u32) (overlapA | -overlapA) >> 0x1FU) != 0) {
            positionA = probeCollider->position;
            toCenterAX = camera->center.x - positionA->x;
            toCenterAZ = camera->center.z - positionA->z;
            yawA = vecGetYawAngle(toCenterAX, toCenterAZ);
            shapeComputeSeparation(&separation, lbl_8030E7F0.unk10, lbl_8030E7F0.unk1C);
            correctionA = (u16) (vecGetYawAngle(toCenterAX - separation.x, toCenterAZ - separation.z) + (0x8000 - (u16) yawA)) - 0x8000;
            magnitudeA = correctionA;
            if (correctionA < 0) {
                magnitudeA = -correctionA;
            }
            if (maxCorrection < magnitudeA) {
                correction = correctionA;
                maxCorrection = magnitudeA;
            }
        }
        probeCollider->position->x = sample[1].position.x;
        probeCollider->position->z = sample[1].position.z;
        colliderUpdateWorldShapes(probeCollider);
        overlapB = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
        if (((u32) (overlapB | -overlapB) >> 0x1FU) != 0) {
            positionB = probeCollider->position;
            toCenterBX = camera->center.x - positionB->x;
            toCenterBZ = camera->center.z - positionB->z;
            yawB = vecGetYawAngle(toCenterBX, toCenterBZ);
            shapeComputeSeparation(&separation, lbl_8030E7F0.unk10, lbl_8030E7F0.unk1C);
            correctionB = (u16) (vecGetYawAngle(toCenterBX - separation.x, toCenterBZ - separation.z) + (0x8000 - (u16) yawB)) - 0x8000;
            magnitudeB = correctionB;
            if (correctionB < 0) {
                magnitudeB = -correctionB;
            }
            if (maxCorrection < magnitudeB) {
                correction = correctionB;
                maxCorrection = magnitudeB;
            }
        }
        remainingPairs -= 1;
        sample += 2;
        probeX += forwardStep.x;
        probeZ += forwardStep.z;
    } while (remainingPairs > 0);
    return (s32) ((u32) turn + (u32) correction);
}

/* NON_MATCHING: cameraAdjustTurnForFloorAndColliders - pass 1: merged duplicated traversal and real segment temporary change branch/local layout. */
s32 cameraAdjustTurnForFloorAndColliders(u16 baseYaw, s32 turn, vec3f *desired, CameraState *camera) {
    CameraSample boundarySamples[2];
    CameraSegment forwardEdge;
    CameraSegment sideEdge;
    CameraSegment testSegment;                             
    vec3f forwardStep;                            
    vec3f sideOffset;                            
    CameraSegment forwardCrossing;
    vec3f hit;
    CameraSample *sample;
    f32 temp_f1;
    f32 temp_f1_2;
    f32 centerZ;
    f32 pairCenterX;
    f32 temp_f29_3;
    f32 centerY;
    f32 pairCenterZ;
    f32 temp_f30_3;
    f32 centerX;
    f32 temp_f3;
    f32 temp_f3_2;
    f32 temp_f3_3;
    f32 temp_f5;
    f32 temp_f5_2;
    f32 temp_f6;
    f32 probeZ;
    f32 probeY;
    f32 probeX;
    s32 blockedSides;
    s32 var_r0_2;
    s32 sampleBit;
    s32 adjustedTurn;
    s32 blockedMask;
    s32 pairMask;
    s32 var_r30_3;
    s32 remainingPairs;
    s32 remainingChecks;
    s32 var_r31_3;

    centerX = camera->center.x;
    adjustedTurn = turn;
    centerY = camera->center.y;
    centerZ = camera->center.z;
    forwardStep.x = desired->x - centerX;
    forwardStep.y = desired->y - centerY;
    forwardStep.z = desired->z - centerZ;
    if (adjustedTurn != 0) {
        vecRotateY(&forwardStep, &forwardStep, adjustedTurn);
    }
    temp_f6 = forwardStep.x;
    sideOffset.x = temp_f6;
    sideOffset.y = 0.0f;
    sideOffset.z = forwardStep.z;
    forwardStep.x = temp_f6 * 0.25f;
    forwardStep.y *= 0.25f;
    forwardStep.z *= 0.25f;
    njUnitVector(&sideOffset);
    vecRotateY(&sideOffset, &sideOffset, 0x4000);
    sample = camera->samples;
    remainingPairs = 2;
    probeX = centerX + forwardStep.x;
    probeY = centerY + forwardStep.y;
    forwardStep.x *= 2.0f;
    blockedMask = 0;
    probeZ = centerZ + forwardStep.z;
    sideOffset.x = sideOffset.x * 8.0f;
    sampleBit = 0x10;
    sideOffset.z *= 8.0f;
    forwardStep.y *= 2.0f;
    forwardStep.z *= 2.0f;
    do {
        probeX += forwardStep.x;
        probeY += forwardStep.y;
        probeZ += forwardStep.z;
        sample->position.x = probeX + sideOffset.x;
        sample->position.y = probeY;
        sample->position.z = probeZ + sideOffset.z;
        sample[1].position.x = (f32) (probeX - sideOffset.x);
        sample[1].position.y = probeY;
        sample[1].position.z = (f32) (probeZ - sideOffset.z);
        collisionQueryFloorCeilingSamples(0U, sample, 2);
        if (cameraIsFloorSampleUsable(sample) == 0) {
            blockedMask |= sampleBit;
            sample->floorValid = 0;
        }
        if (cameraIsFloorSampleUsable(sample + 1) == 0) {
            sample[1].floorValid = 0;
            blockedMask |= sampleBit >> 1;
        }
        sampleBit = sampleBit >> 2;
        sample += 2;
        remainingPairs -= 1;
    } while (remainingPairs > 0);
    njUnitVector(&forwardStep);
    temp_f3 = forwardStep.x * 4.0f;
    forwardStep.x = temp_f3;
    forwardStep.y *= 4.0f;
    forwardStep.z *= 4.0f;
    sample->position.x = probeX + temp_f3;
    sample->position.y = probeY;
    sample->position.z = probeZ + forwardStep.z;
    collisionQueryFloorCeilingSamples(0U, sample, 1);
    if (cameraIsFloorSampleUsable(sample) == 0) {
        blockedMask |= sampleBit;
        sample->floorValid = 0;
        boundarySamples[0].position.x = desired->x;
        boundarySamples[0].position.y = desired->y;
        boundarySamples[0].position.z = desired->z;
        collisionQueryFloorCeilingSamples(0U, &boundarySamples[0], 1);
        if (cameraIsFloorSampleUsable(&boundarySamples[0]) == 0) {
            blockedMask ^= sampleBit;
            boundarySamples[0].floorValid = 0;
        } else {
            boundarySamples[1].position.x = sample->position.x;
            boundarySamples[1].position.y = sample->position.y;
            boundarySamples[1].position.z = sample->position.z;
            if (cameraFindFloorBoundaryEdge(&forwardCrossing.start, &forwardEdge, &boundarySamples[0]) == 0) {
                blockedMask ^= sampleBit;
            }
        }
    }
    pairMask = blockedMask >> 1;
    for (remainingChecks = 2; remainingChecks > 0; --remainingChecks, pairMask >>= 2) {
        sample -= 2;
        blockedSides = pairMask & 3;
        if (blockedSides == 1 || blockedSides == 2) {
            pairCenterX = sample->position.x - sideOffset.x;
            pairCenterZ = sample->position.z - sideOffset.z;
            if (blockedSides == 1) {
                boundarySamples[0] = sample[0];
                boundarySamples[1].position = sample[1].position;
            } else {
                boundarySamples[0] = sample[1];
                boundarySamples[1].position = sample[0].position;
            }
            if (cameraFindFloorBoundaryEdge(&hit, &sideEdge, boundarySamples) != 0) {
                testSegment.start = boundarySamples[0].position;
                testSegment.end = boundarySamples[1].position;
                if (cameraIntersectOffsetEdgePlane(&hit,
                        (blockedMask & 1) ? &forwardCrossing : &sideEdge,
                        (blockedMask & 1) ? &hit : 0, &testSegment) != 0) {
                    if (((pairCenterX - boundarySamples[0].position.x) * (hit.x - pairCenterX) +
                         (pairCenterZ - boundarySamples[0].position.z) * (hit.z - pairCenterZ)) <= 0.0f) {
                        adjustedTurn = (u16) (vecGetYawAngle(camera->center.x - hit.x,
                            camera->center.z - hit.z) + (0x8000 - baseYaw)) - 0x8000;
                        break;
                    }
                }
            }
        } else if (blockedMask & 1) {
            testSegment.start = camera->center;
            testSegment.end = *desired;
            if (cameraIntersectOffsetEdgePlane(&hit, &forwardEdge, 0, &testSegment) != 0) {
                testSegment.start = sample[0].position;
                testSegment.end = sample[1].position;
                if (cameraIntersectOffsetEdgePlane(&hit, &forwardEdge, 0, &testSegment) != 0) {
                    adjustedTurn = (u16) (vecGetYawAngle(camera->center.x - hit.x,
                        camera->center.z - hit.z) + (0x8000 - baseYaw)) - 0x8000;
                    break;
                }
            }
        }
    }
    return cameraAdjustTurnForColliderSeparation((s32) baseYaw, adjustedTurn, desired, camera);
}

/* NON_MATCHING: cameraAdjustTurnTowardClearSide - pass 1: structured loops and aggregate temporaries differ; full traversal reviewed. */
s32 cameraAdjustTurnTowardClearSide(u16 baseYaw, s32 turn, vec3f *desired, CameraState *camera) {
    vec3f forwardStep;                            
    vec3f sideOffset;                             
    CameraCollider *probeCollider;
    CameraSample *sample;
    CameraSample *checkedPair;
    f32 temp_f6;
    f32 toCenterX;
    f32 probeZ;
    f32 toCenterZ;
    f32 probeY;
    f32 probeX;
    s32 overlapA;
    s32 overlapB;
    s32 blockedSides;
    s32 adjustedTurn;
    s32 pairBit;
    s32 blockedMask;
    s32 remainingPairs;
    s32 remainingChecks;

    adjustedTurn = turn;
    forwardStep.x = desired->x - camera->center.x;
    forwardStep.y = desired->y - camera->center.y;
    forwardStep.z = desired->z - camera->center.z;
    if (adjustedTurn != 0) {
        vecRotateY(&forwardStep, &forwardStep, adjustedTurn);
    }
    temp_f6 = forwardStep.x;
    sideOffset.x = temp_f6;
    sideOffset.y = 0.0f;
    sideOffset.z = forwardStep.z;
    forwardStep.x = temp_f6 * 0.25f;
    forwardStep.y *= 0.25f;
    forwardStep.z *= 0.25f;
    njUnitVector(&sideOffset);
    vecRotateY(&sideOffset, &sideOffset, 0x4000);
    sample = camera->samples;
    remainingPairs = 2;
    blockedMask = 0;
    pairBit = 1;
    sideOffset.x = sideOffset.x * 4.0f;
    sideOffset.z *= 4.0f;
    probeX = camera->center.x + forwardStep.x;
    probeY = camera->center.y + forwardStep.y;
    probeCollider = camera->testCollider;
    probeZ = camera->center.z + forwardStep.z;
    do {
        probeX += forwardStep.x;
        probeY += forwardStep.y;
        probeZ += forwardStep.z;
        sample->position.x = probeX + sideOffset.x;
        sample->position.y = probeY;
        sample->position.z = probeZ + sideOffset.z;
        sample[1].position.x = (f32) (probeX - sideOffset.x);
        sample[1].position.y = probeY;
        sample[1].position.z = (f32) (probeZ - sideOffset.z);
        probeCollider->position->x = sample->position.x;
        probeCollider->position->y = sample->position.y;
        probeCollider->position->z = sample->position.z;
        colliderUpdateWorldShapes(probeCollider);
        overlapA = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
        if (((u32) (overlapA | -overlapA) >> 0x1FU) != 0) {
            blockedMask |= pairBit;
        }
        probeCollider->position->x = sample[1].position.x;
        probeCollider->position->z = sample[1].position.z;
        colliderUpdateWorldShapes(probeCollider);
        overlapB = colliderFindOverlapByMask(0x1800U, probeCollider) != 0;
        if (((u32) (overlapB | -overlapB) >> 0x1FU) != 0) {
            blockedMask |= pairBit * 2;
        }
        remainingPairs -= 1;
        pairBit *= 4;
        sample += 2;
    } while (remainingPairs > 0);
    checkedPair = camera->samples;
    for (remainingChecks = 2; remainingChecks > 0; --remainingChecks, checkedPair += 2, blockedMask >>= 2) {
        blockedSides = blockedMask & 3;
        if (blockedSides == 1 || blockedSides == 2) {
            if (blockedSides == 2) {
                toCenterX = camera->center.x - checkedPair[0].position.x;
                toCenterZ = camera->center.z - checkedPair[0].position.z;
            } else {
                toCenterX = camera->center.x - checkedPair[1].position.x;
                toCenterZ = camera->center.z - checkedPair[1].position.z;
            }
            adjustedTurn = (u16) (vecGetYawAngle(toCenterX, toCenterZ) + (0x8000 - baseYaw)) - 0x8000;
            break;
        }
    }
    return adjustedTurn;
}

/* NON_MATCHING: cameraAdjustTurnForFloorAndClearSide - pass 1: structured loops and aggregate temporaries differ; full traversal reviewed. */
s32 cameraAdjustTurnForFloorAndClearSide(u16 baseYaw, s32 turn, vec3f *desired, CameraState *camera) {
    CameraSample boundarySamples[2];
    CameraSegment edge;
    CameraSegment testSegment;
    vec3f forwardStep;                            
    vec3f sideOffset;                            
    vec3f hit;
    CameraSample *sample;
    CameraSample *checkedPair;
    f32 centerX;
    f32 centerZ;
    f32 centerY;
    f32 temp_f5;
    f32 temp_f6;
    f32 probeX;
    f32 pairCenterX;
    f32 probeZ;
    f32 pairCenterZ;
    f32 probeY;
    s32 blockedSides;
    s32 adjustedTurn;
    s32 blockedMask;
    s32 remainingPairs;
    s32 remainingChecks;
    s32 pairBit;

    centerX = camera->center.x;
    adjustedTurn = turn;
    centerY = camera->center.y;
    centerZ = camera->center.z;
    forwardStep.x = desired->x - centerX;
    forwardStep.y = desired->y - centerY;
    forwardStep.z = desired->z - centerZ;
    if (adjustedTurn != 0) {
        vecRotateY(&forwardStep, &forwardStep, adjustedTurn);
    }
    temp_f6 = forwardStep.x;
    sideOffset.x = temp_f6;
    sideOffset.y = 0.0f;
    sideOffset.z = forwardStep.z;
    forwardStep.x = temp_f6 * 0.25f;
    forwardStep.y *= 0.25f;
    forwardStep.z *= 0.25f;
    njUnitVector(&sideOffset);
    vecRotateY(&sideOffset, &sideOffset, 0x4000);
    sample = camera->samples;
    remainingPairs = 2;
    blockedMask = 0;
    probeX = centerX + forwardStep.x;
    probeY = centerY + forwardStep.y;
    sideOffset.x = sideOffset.x * 8.0f;
    probeZ = centerZ + forwardStep.z;
    pairBit = 1;
    sideOffset.z *= 8.0f;
    do {
        probeX += forwardStep.x;
        probeY += forwardStep.y;
        probeZ += forwardStep.z;
        sample->position.x = probeX + sideOffset.x;
        sample->position.y = probeY;
        sample->position.z = probeZ + sideOffset.z;
        sample[1].position.x = (f32) (probeX - sideOffset.x);
        sample[1].position.y = probeY;
        sample[1].position.z = (f32) (probeZ - sideOffset.z);
        collisionQueryFloorCeilingSamples(0U, sample, 2);
        if (cameraIsFloorSampleUsable(sample) == 0) {
            blockedMask |= pairBit;
            sample->floorValid = 0;
        }
        if (cameraIsFloorSampleUsable(sample + 1) == 0) {
            sample[1].floorValid = 0;
            blockedMask |= pairBit * 2;
        }
        remainingPairs -= 1;
        pairBit *= 4;
        sample += 2;
    } while (remainingPairs > 0);
    checkedPair = camera->samples;
    blockedSides = blockedMask & 3;
    remainingChecks = 2;
    pairCenterX = camera->center.x + forwardStep.x;
    pairCenterZ = camera->center.z + forwardStep.z;
    for (; remainingChecks > 0; --remainingChecks, checkedPair += 2, blockedMask >>= 2) {
        pairCenterX += forwardStep.x;
        pairCenterZ += forwardStep.z;
        blockedSides = blockedMask & 3;
        if (blockedSides == 1 || blockedSides == 2) {
            if (blockedSides == 1) {
                boundarySamples[0] = checkedPair[1];
                boundarySamples[1].position = checkedPair[0].position;
            } else {
                boundarySamples[0] = checkedPair[0];
                boundarySamples[1].position = checkedPair[1].position;
            }
            if (cameraFindFloorBoundaryEdge(&hit, &edge, boundarySamples) != 0) {
                testSegment.start = boundarySamples[0].position;
                testSegment.end = boundarySamples[1].position;
                if (cameraIntersectOffsetEdgePlane(&hit, &edge, 0, &testSegment) != 0 &&
                    ((pairCenterX - boundarySamples[0].position.x) * (hit.x - pairCenterX) +
                     (pairCenterZ - boundarySamples[0].position.z) * (hit.z - pairCenterZ)) <= 0.0f) {
                    adjustedTurn = (u16) (vecGetYawAngle(camera->center.x - hit.x,
                        camera->center.z - hit.z) + (0x8000 - baseYaw)) - 0x8000;
                    break;
                }
            }
        }
    }
    return cameraAdjustTurnTowardClearSide(baseYaw, adjustedTurn, desired, camera);
}

/* NON_MATCHING: cameraResolveStationaryOrbit - pass 1: typed manual-turn and angle-clamp temporaries change register/address scheduling. */
void cameraResolveStationaryOrbit(CameraState *camera) {
    vecAngles3 angles;
    vec3f toCenter;
    f32 resolvedDistance;
    s32 recenterDelta;
    s32 requestedTurn;
    s32 yawError;
    s32 turn;
    u16 resolvedYaw;

    toCenter.x = camera->center.x - camera->desired.x;
    toCenter.y = camera->center.y - camera->desired.y;
    toCenter.z = camera->center.z - camera->desired.z;
    vecAnglesFromDirection(&angles, &toCenter);
    turn = 0;
    if ((s32) camera->turn != 0) {
        yawError = (u16) ((u32) camera->desiredAngles.y + (0x8000 - vecGetYawAngle(camera->center.x - camera->position.x, camera->center.z - camera->position.z))) - 0x8000;
        if (yawError < 0) {
            yawError = -yawError;
        }
        if (yawError < 0x1000) {
            requestedTurn = camera->turn;
            if ((u32) (requestedTurn + 0xFFFF0000) == 0U) {
                recenterDelta = (u16) ((u32) camera->yaw + (0x8000 - (u16) angles.y)) - 0x8000;
                turn = recenterDelta;
                if (recenterDelta > 0x200) {
                    turn = 0x200;
                } else if (recenterDelta < -0x200) {
                    turn = -0x200;
                }
            } else {
                turn = requestedTurn;
            }
        } else {
            turn = 0;
        }
        camera->turn = 0;
    }
    if (turn == 0) {
        turn = cameraAdjustTurnForFloorAndClearSide((u16) angles.y, 0, &camera->desired, camera);
    }
    resolvedDistance = cameraSolveOrbitDistance(&angles, turn, &camera->desired, camera);
    if (turn == 0) {
        if (resolvedDistance < camera->distance) {
            camera->distance = resolvedDistance;
        }
    } else {
        camera->distance = resolvedDistance;
    }
    camera->desiredAngles.y = (s32) (u16) camera->desiredAngles.y;
    resolvedYaw = (u16) angles.y;
    angles.y = (s32) resolvedYaw;
    if ((s32) camera->desiredAngles.y != (s32) resolvedYaw) {
        camera->desiredAngles.x = (s32) angles.x;
        camera->desiredAngles.y = angles.y;
    }
}

/* NON_MATCHING: cameraResolveOrbitWithColliderTurn - pass 1: wrapped angle normalization and structured clamp temporaries change registers; both geometry helper calls are retained. */
#pragma dont_inline on
void cameraResolveOrbitWithColliderTurn(CameraState *camera) {
    vecAngles3 angles;
    vec3f toCenter;
    s32 recenterDelta;
    s32 requestedTurn;
    s32 yawError;
    s32 turn;

    toCenter.x = camera->center.x - camera->desired.x;
    toCenter.y = camera->center.y - camera->desired.y;
    toCenter.z = camera->center.z - camera->desired.z;
    vecAnglesFromDirection(&angles, &toCenter);
    turn = 0;
    if ((s32) camera->turn != 0) {
        yawError = (u16) ((u32) camera->desiredAngles.y + (0x8000 - vecGetYawAngle(camera->center.x - camera->position.x, camera->center.z - camera->position.z))) - 0x8000;
        if (yawError < 0) {
            yawError = -yawError;
        }
        if (yawError < 0x1000) {
            requestedTurn = camera->turn;
            if ((u32) (requestedTurn + 0xFFFF0000) == 0U) {
                recenterDelta = (u16) ((u32) camera->yaw + (0x8000 - (u16) angles.y)) - 0x8000;
                turn = recenterDelta;
                if (recenterDelta > 0x200) {
                    turn = 0x200;
                } else if (recenterDelta < -0x200) {
                    turn = -0x200;
                }
            } else {
                turn = requestedTurn;
            }
        } else {
            turn = 0;
        }
        camera->turn = 0;
    }
    camera->distance = cameraSolveOrbitWithSideAvoidance(&angles, cameraAdjustTurnForFloorAndColliders((u16) angles.y, turn, &camera->desired, camera), &camera->desired, camera);
    camera->desiredAngles.x = (s32) angles.x;
    camera->desiredAngles.y = angles.y;
}
#pragma dont_inline reset

#pragma dont_inline on
void cameraUpdateAdjustedPitch(CameraState *camera) {
    CameraProbe probe;                                
    f32 angle;

    if (!(camera->flags & 2)) {
        camera->adjustedPitch = camera->pitch;
        return;
    }
    probe.position.x = lbl_80348B58;
    probe.position.y = lbl_80348B58;
    probe.position.z = lbl_80348BB4;
    vecRotateY(&probe.position, &probe.position, camera->desiredAngles.y);
    probe.position.x = probe.position.x + camera->center.x;
    probe.position.y += camera->center.y;
    probe.position.z += camera->center.z;
    if ((collisionProbeSurfaceHeights(0U, &probe, 1) != 0) && (probe.valid != 0) && ((s32) (probe.flags & 0x1800) != 0x1800)) {
        angle = lbl_80348B94 * (f32) atan2((f64) (probe.height - camera->target.y), lbl_80348BB8);
        camera->adjustedPitch = (s32) ((u32) camera->pitch + (u32) ((s32) angle / 3));
    }
}
#pragma dont_inline reset

/* NON_MATCHING: cameraIsFloorSampleUsable - pass 1: typed sample flags and structured floor/ceiling checks change branch/load scheduling. */
s16 cameraIsFloorSampleUsable(CameraSample *sample) {
    f32 height;
    s16 floorValid;
    s16 usable;
    u16 floorFlags;

    floorValid = sample->floorValid;
    usable = 0;
    if ((floorValid != 0) && ((s16) sample->ceilingValid == 0)) {
        if ((s32) (sample->floorFlags & 0x1800) != 0x1800) {
            usable = 1;
        }
    } else if ((floorValid != 0) && ((s16) sample->ceilingValid != 0)) {
        floorFlags = sample->floorFlags;
        if (floorFlags & 0x400) {
            usable = 1;
        } else if ((s32) (floorFlags & 0x1800) != 0x1800) {
            height = sample->position.y;
            if ((sample->ceiling - height) > 5.0f) {
                usable = 1;
            } else if (sample->ceilingFlags & 0x400) {
                usable = 1;
            } else if ((height - sample->floor) > 5.0f) {
                usable = 1;
            }
        }
    }
    return usable;
}

/* NON_MATCHING: cameraResolveOrbitWithFloorTurn - pass 1: wrapped angle normalization and structured clamp temporaries change registers; the floor-probe helper path is retained. */
#pragma dont_inline on
void cameraResolveOrbitWithFloorTurn(CameraState *camera) {
    vecAngles3 angles;
    vec3f toCenter;
    s32 recenterDelta;
    s32 requestedTurn;
    s32 yawError;
    s32 turn;

    toCenter.x = camera->center.x - camera->desired.x;
    toCenter.y = camera->center.y - camera->desired.y;
    toCenter.z = camera->center.z - camera->desired.z;
    vecAnglesFromDirection(&angles, &toCenter);
    turn = 0;
    if ((s32) camera->turn != 0) {
        yawError = (u16) ((u32) camera->desiredAngles.y + (0x8000 - vecGetYawAngle(camera->center.x - camera->position.x, camera->center.z - camera->position.z))) - 0x8000;
        if (yawError < 0) {
            yawError = -yawError;
        }
        if (yawError < 0x1000) {
            requestedTurn = camera->turn;
            if ((u32) (requestedTurn + 0xFFFF0000) == 0U) {
                recenterDelta = (u16) ((u32) camera->yaw + (0x8000 - (u16) angles.y)) - 0x8000;
                turn = recenterDelta;
                if (recenterDelta > 0x200) {
                    turn = 0x200;
                } else if (recenterDelta < -0x200) {
                    turn = -0x200;
                }
            } else {
                turn = requestedTurn;
            }
        } else {
            turn = 0;
        }
        camera->turn = 0;
    }
    camera->distance = cameraSolveOrbitWithSideAvoidance(&angles, cameraAdjustTurnForFloorAndClearSide((u16) angles.y, turn, &camera->desired, camera), &camera->desired, camera);
    camera->desiredAngles.x = (s32) angles.x;
    camera->desiredAngles.y = angles.y;
}
#pragma dont_inline reset

/* NON_MATCHING: cameraUpdateMovingFollowCenter - Floating expression scheduling and local layout differ. */
#pragma dont_inline on
void cameraUpdateMovingFollowCenter(CameraState *camera) {
    vecAngles3 angles;
    vec3f toCenter;
    CameraCollider *collider;
    f32 deltaZ;
    f32 centerY;
    f32 deltaY;
    f32 centerX;
    f32 targetDistance;
    f32 deltaX;
    f32 centerZ;
    s32 yawError;

    deltaY = (camera->target.y + camera->offset.y) - camera->desired.y;
    deltaX = camera->target.x - camera->desired.x;
    deltaZ = camera->target.z - camera->desired.z;
    targetDistance = fn_80291A5C((deltaZ * deltaZ) + ((deltaX * deltaX) + (deltaY * deltaY)));
    cameraSmoothFollow(&camera->target, &camera->smooth);
    centerX = camera->smooth.position.x;
    centerZ = camera->smooth.position.z;
    centerY = camera->smooth.position.y + camera->offset.y;
    camera->center.x = centerX;
    camera->center.y = centerY;
    camera->center.z = centerZ;
    toCenter.x = centerX - camera->desired.x;
    toCenter.y = centerY - camera->desired.y;
    toCenter.z = centerZ - camera->desired.z;
    vecAnglesFromDirection(&angles, &toCenter);
    yawError = (u16) ((u32) camera->yaw + (0x8000 - (u16) angles.y)) - 0x8000;
    angles.x = yawError;
    if (yawError < 0) yawError = -yawError;
    if (camera->distance > targetDistance && yawError > 0x4000)
        cameraResolveOrbitWithColliderTurn(camera);
    else
        cameraResolveOrbitWithFloorTurn(camera);
    collider = camera->collider;
    collider->flags &= 0xFFFFBFFF;
}
#pragma dont_inline reset

/* NON_MATCHING: camGetGazeTargetPosition - pass 1: floating expression scheduling and typed local layout differ. */
void camGetGazeTargetPosition(vec3f *position, CameraState *camera) {
    matrix4f transform;
    vec3f localPoint;
    UnkTask *cachedTask;
    UnkTask *actorTask;
    u32 actorId;
    CameraActor *parentActor;
    CameraActorParent *parent;
    CameraActor *actor;

    localPoint.x = lbl_802B0D6C.x;
    localPoint.y = lbl_802B0D6C.y;
    localPoint.z = lbl_802B0D6C.z;
    cachedTask = camera->actorTask;
    if (cachedTask != 0) {
        if (cachedTask->unk18 & 0x40) {
            debugPrintf(lbl_802B0D78, camera->actorId);
            camera->actorTask = 0;
            return;
        }
        actorId = camera->actorId;
        if ((u16) ((CameraActor *) cachedTask->unk24)->id != actorId) {
            camera->actorTask = mldFindTaskById((s32) actorId);
        }
    } else {
        camera->actorTask = mldFindTaskById((s32) camera->actorId);
    }
    actorTask = camera->actorTask;
    if (actorTask != 0) {
        actor = actorTask->unk24;
        if (scptTskHasControlledActor((CameraActor *) actor) != 0) {
            parent = actor->parent;
            if (parent != 0) {
                parentActor = parent->actor;
                if (parentActor != 0) {
                    actor = parentActor;
                }
            }
        }
        if ((s16) actor->transformed != 0) {
            njUnitMatrix(&transform);
            njTranslate(&transform, actor->position.x, actor->position.y, actor->position.z);
            njRotateZXY(&transform, actor->angles.x, actor->angles.y, actor->angles.z);
            njTranslate(&transform, actor->offset.x, actor->offset.y, actor->offset.z);
            njRotateZXY(&transform, actor->offsetAngles.x, actor->offsetAngles.y, actor->offsetAngles.z);
            njCalcPoint(&transform, &localPoint, position);
            return;
        }
        position->x = actor->position.x;
        position->y = actor->position.y;
        position->z = actor->position.z;
    }
}

/* NON_MATCHING: cameraGetActorCollisionYaw - pass 1: typed optional orientation links and explicit word-wrapped sum allocate different registers. */
s32 cameraGetActorCollisionYaw(void) {
    CameraActorCollision *collision;
    CameraOrientation *orientation;
    vecAngles3 *secondAngles;
    vecAngles3 *firstAngles;
    s32 combinedYaw;
    s32 firstYaw;
    s32 yaw;

    yaw = -1;
    if ((CameraActor *) lbl_80347450 != 0) {
        collision = lbl_80347450->collision;
        if (collision != 0) {
            orientation = collisionFindObjectById(collision->group, collision->id);
            if (orientation != 0) {
                firstAngles = orientation->first;
                if (firstAngles != 0) {
                    firstYaw = firstAngles->y;
                } else {
                    firstYaw = 0;
                }
                secondAngles = orientation->second;
                combinedYaw = firstYaw;
                if (secondAngles != 0) {
                    combinedYaw = (s32) ((u32) firstYaw + (u32) secondAngles->y);
                }
                yaw = (u16) combinedYaw;
            }
        }
    }
    return (s32) yaw;
}

/* NON_MATCHING: cameraGetPlayerBackwardUp - pass 1: typed optional player/parent and basis-output paths change field/address scheduling. */
void cameraGetPlayerBackwardUp(vec3f *backward, vec3f *up) {
    CameraActor *parentActor;
    CameraActor *actor;
    CameraActorParent *parent;

    actor = lbl_80347450;
    if (actor != 0) {
        if (scptTskHasControlledActor(actor) != 0) {
            parent = actor->parent;
            if (parent != 0) {
                parentActor = parent->actor;
                if (parentActor != 0) {
                    actor = parentActor;
                }
            }
        }
        vecBackwardUpFromAngles(backward, up, &actor->angles);
    }
}

/* NON_MATCHING: cameraGetActorPose - pass 1: floating expression scheduling and typed local layout differ. */
#pragma dont_inline on
void cameraGetActorPose(CameraActor *sourceActor, vec3f *position, vecAngles3 *angles) {
    matrix4f transform;
    vec3f localPoint;
    CameraActor *parentActor;
    CameraActor *actor;
    CameraActorParent *parent;

    actor = sourceActor;
    localPoint.x = lbl_802B0D60.x;
    localPoint.y = lbl_802B0D60.y;
    localPoint.z = lbl_802B0D60.z;
    if (scptTskHasControlledActor(sourceActor) != 0) {
        parent = actor->parent;
        if (parent != 0) {
            parentActor = parent->actor;
            if (parentActor != 0) {
                actor = parentActor;
            }
        }
    }
    if (position != 0) {
        if ((s16) actor->transformed != 0) {
            njUnitMatrix(&transform);
            njTranslate(&transform, actor->position.x, actor->position.y, actor->position.z);
            njRotateZXY(&transform, actor->angles.x, actor->angles.y, actor->angles.z);
            njTranslate(&transform, actor->offset.x, actor->offset.y, actor->offset.z);
            njRotateZXY(&transform, actor->offsetAngles.x, actor->offsetAngles.y, actor->offsetAngles.z);
            njCalcPoint(&transform, &localPoint, position);
        } else {
            position->x = actor->position.x;
            position->y = actor->position.y;
            position->z = actor->position.z;
        }
    }
    if (angles != 0) {
        angles->x = actor->angles.x;
        angles->y = actor->angles.y;
        angles->z = actor->angles.z;
    }
}

#pragma dont_inline reset

void cameraGetPlayerPose(vec3f *position, vecAngles3 *angles) {
    if ((CameraActor *) lbl_80347450 != 0) {
        cameraGetActorPose(lbl_80347450, position, angles);
    }
}

void cameraGetCurrentViewPose(vec3f *position, vecAngles3 *angles) {
    position->x = lbl_80311970.position.x;
    position->y = lbl_80311970.position.y;
    position->z = lbl_80311970.position.z;
    angles->x = (s32) (u16) lbl_80311970.angles.x;
    angles->y = (s32) (u16) lbl_80311970.angles.y;
    angles->z = (s32) (u16) lbl_80311970.angles.z;
}

/* NON_MATCHING: cameraUpdateFirstPersonLook - Floating expression scheduling, fabs calls and literal relocations differ. */
void cameraUpdateFirstPersonLook(CameraState *camera) {
    matrix4f rotation;
    vec3f rightAxis;
    UnkControllerState *controller;
    f32 yawInput;
    f32 pitchInput;
    s32 signedPitch;

    if ((s32) lbl_80346C38 == -1) {
        camera->desiredAngles.x = (s32) ((f32) camera->desiredAngles.x + cameraLookAngleDelta.x);
        camera->desiredAngles.y = (s32) ((f32) camera->desiredAngles.y + cameraLookAngleDelta.y);
#ifdef PORT_GUEST
    } else if (portFirstPersonTurn(camera)) { /* the C stick's, the party walking */
#endif
    } else {
        controller = lbl_80311A60[lbl_8034757C];
        yawInput = 5.0f * (f32) controller->unk14 * 0.0078125f;
        pitchInput = 5.0f * (f32) controller->unk16 * 0.0078125f;
        if (lbl_80310B3C.options & 8) {
            pitchInput = -pitchInput;
        }

        if (((f32) fabs(yawInput) >= 0.001f) || ((((f32) fabs(pitchInput) >= 0.001f) != 0))) {
            camera->desiredAngles.x = (s32) (-((16384.0f * pitchInput * 0.0078125f) - (f32) camera->desiredAngles.x));
            camera->desiredAngles.y = (s32) (-((16384.0f * yawInput * 0.0078125f) - (f32) camera->desiredAngles.y));
            signedPitch = (u16) ((u32) camera->desiredAngles.x + 0x8000U) - 0x8000;
            if (signedPitch < -0x3000) {
                camera->desiredAngles.x = 0xD000;
            } else if (signedPitch > 0x3000) {
                camera->desiredAngles.x = 0x3000;
            }
        }
    }
    njOuterProduct(&camera->forward, &camera->up, &rightAxis);
    njUnitMatrix(&rotation);
    njRotate(&rotation, &camera->up, camera->desiredAngles.y);
    njRotate(&rotation, &rightAxis, camera->desiredAngles.x);
    njCalcVector(&rotation, &camera->forward, &rightAxis);
    vecAnglesFromDirection(&camera->angles, &rightAxis);
#ifdef PORT_GUEST
    portFirstPersonPlace(camera);
#endif
}

void cameraSetLookInputOverride(vec3f *angleDelta, s32 controlMode) {
    cameraLookAngleDelta.x = angleDelta->x;
    cameraLookAngleDelta.y = angleDelta->y;
    lbl_80346C38 = controlMode;
}

void cameraInitFirstPersonMode(CameraState *camera, CameraParameters *parameters) {
    CameraCollider *collider;
    s16 transition;

    collider = camera->collider;
    if (collider != 0) {
        collider->flags |= 0x8000;
    }
    if (!(parameters->fields & 4)) {
        camera->offset.x = lbl_80348B58;
        camera->offset.y = lbl_80348BC8;
        camera->offset.z = lbl_80348B84;
    }
    transition = 2;
    camera->lookAt.x = (camera->up.x * camera->offset.y) + camera->target.x;
    camera->lookAt.y = (camera->up.y * camera->offset.y) + camera->target.y;
    camera->lookAt.z = (camera->up.z * camera->offset.y) + camera->target.z;
    camera->position.x = (camera->forward.x * camera->offset.z) + camera->lookAt.x;
    camera->position.y = (camera->forward.y * camera->offset.z) + camera->lookAt.y;
    camera->position.z = (camera->forward.z * camera->offset.z) + camera->lookAt.z;
    camera->desiredAngles.z = 0;
    camera->desiredAngles.y = 0;
    camera->desiredAngles.x = 0;
    if (camera->flags & 1) {
        transition = 1;
    }
    camera->transition = transition;
    camera->nextTransition = 1;
    camera->speed = lbl_80348BA4;
    camera->angleStep = 0x100;
    camera->timer = 0x78;
}

/* NON_MATCHING: cameraTryExitFirstPerson - pass 1: two early guards and shared parameter-base materialization change branch/register scheduling; exact0/1 results retained. */
s32 cameraTryExitFirstPerson(void) {
    if (((s16) lbl_80346C3C == 2) && ((s16) lbl_80302F18.mode == 0xC)) {
        lbl_802E0084.mode = 0xF;
        lbl_802E0084.fields = 0;
        return 1;
    }
    return 0;
}

/* NON_MATCHING: cameraTryEnterFirstPerson - pass 1: locally proved non-null actor outputs replace a redundant guard; aggregate locals differ. */
s32 cameraTryEnterFirstPerson(void) {
    vec3f backward;
    vec3f up;
    vecAngles3 basisAngles;
    CameraActor *parentActor;
    CameraActor *actor;
    CameraActorParent *parent;
    f32 eyeHeight;
    s32 requested;

    requested = 0;
    if (((s16) lbl_80346C3C == 2) && (((s16) lbl_80302F18.mode == 1) || ((s16) lbl_80302F18.mode == 9)) && !(lbl_80310B3C.flags & 0x80000000) && !(lbl_80302F18.flags & 8) && ((s32) lbl_803473DC == 0) && (scptTskHasControlledActor(lbl_80347450) == 0) && ((s32) lbl_80347408 == 0)) {
        actor = lbl_80347450;
        lbl_802E0084.mode = 0xC;
        lbl_802E0084.fields = 0;
        lbl_802E0084.flags = 0;
        /* [V] The preceding 8015F1F0 call already dereferences the player;
         * it has no stores or calls, so this local null test is redundant. */
        {
            if (scptTskHasControlledActor(actor) != 0) {
                parent = actor->parent;
                if (parent != 0) {
                    parentActor = parent->actor;
                    if (parentActor != 0) {
                        actor = parentActor;
                    }
                }
            }
            vecBackwardUpFromAngles(&backward, &up, &actor->angles);
        }
        vecAnglesFromForwardUp(&basisAngles, &backward, &up);
        lbl_802E0084.fields |= 0x4000;
        lbl_802E0084.basis.x = (s32) basisAngles.x;
        lbl_802E0084.basis.y = basisAngles.y;
        lbl_802E0084.basis.z = basisAngles.z;
        eyeHeight = fldPlayerGetEyeHeight();
        lbl_802E0084.fields |= 4;
        requested = 1;
        lbl_802E0084.offset.x = 0.0f;
        lbl_802E0084.offset.y = eyeHeight;
        lbl_802E0084.offset.z = 4.0f;
        lbl_802E0084.flags &= 0xFE;
    }
    return requested;
}

/* NON_MATCHING: cameraUpdateFollowMode - pass 1: entry dereference and read-only intervening callees prove both actor outputs; word wrap and local layout differ. */
void cameraUpdateFollowMode(CameraState *camera) {
    CameraProbe probe;
    vecAngles3 actorAngles;
    vec3f orbitOffset;
    CameraActorCollision *actorCollision;
    CameraCollider *collider;
    f32 minDesiredY;
    f32 minPositionY;
    f32 targetDeltaZ;
    f32 stationaryDeltaZ;
    f32 desiredHorizontalSquared;
    f32 positionHorizontalSquared;
    f32 lookDeltaX;
    f32 previousLift;
    f32 innerRadius;
    f32 desiredDeltaY;
    f32 previousX;
    f32 previousY;
    f32 previousZ;
    f32 positionDeltaY;
    f32 lookDeltaZ;
    f32 targetDeltaX;
    f32 stationaryDeltaX;
    f32 desiredDeltaX;
    f32 positionDeltaX;
    f32 targetDeltaY;
    f32 stationaryDeltaY;
    f32 desiredDeltaZ;
    f32 positionDeltaZ;
    f32 liftFactor;
    s16 movement;
    s32 targetMoved;

    /* [V] 80095934 already dereferences the player. Before the two angle
     * outputs below, 8015F1F0 only reads parent links and 90DBC only writes
     * the input latch. Neither can clear the player pointer. This is a local
     * argument-domain fact, not a camera-dispatch lifetime invariant. */
    actorCollision = lbl_80347450->collision;
    if (actorCollision != 0) {
        if ((s32) (actorCollision->flags & 0x1800) == 0x1800) {
            camera->flags |= 0x20;
            return;
        }
        if (camera->flags & 0x20) {
            camera->moving.x = lbl_80311970.position.x;
            camera->moving.y = lbl_80311970.position.y;
            camera->moving.z = lbl_80311970.position.z;
            camera->movingAngles.x = (s32) (u16) lbl_80311970.angles.x;
            camera->movingAngles.y = (s32) (u16) lbl_80311970.angles.y;
            camera->movingAngles.z = (s32) (u16) lbl_80311970.angles.z;
            camera->transition = 4;
            camera->nextTransition = 6;
            camera->speed = 0.5f;
            camera->angleStep = 0x100;
            camera->timer = 0x78;
            camera->flags &= 0xFFFFFFDF;
        }

    }
    if (!(camera->flags & 0x10) && (scptTskHasControlledActor(lbl_80347450) == 0)) {
        camera->turn = cameraGetTurnInput(1);
    }
    movement = camera->movement;
    targetMoved = 0;
    switch (movement) {                              
    case 0:
        cameraGetActorPose(lbl_80347450, &camera->target, &actorAngles);
        camera->yaw = (s32) ((u32) actorAngles.y + 0x8000U);
        targetDeltaY = camera->previousTarget.y - camera->target.y;
        targetDeltaX = camera->previousTarget.x - camera->target.x;
        targetDeltaZ = camera->previousTarget.z - camera->target.z;
        if (!(((targetDeltaZ * targetDeltaZ) + ((targetDeltaX * targetDeltaX) + (targetDeltaY * targetDeltaY))) < 0.010000001f)) {
            targetMoved = 1;
            cameraUpdateMovingFollowCenter(camera);
        } else {
        case 1:
            camera->movement = 2;
        case 2:
            cameraGetActorPose(lbl_80347450, &camera->target, &actorAngles);
            camera->yaw = (s32) ((u32) actorAngles.y + 0x8000U);
            stationaryDeltaY = camera->previousTarget.y - camera->target.y;
            stationaryDeltaX = camera->previousTarget.x - camera->target.x;
            stationaryDeltaZ = camera->previousTarget.z - camera->target.z;
            if (((stationaryDeltaZ * stationaryDeltaZ) + ((stationaryDeltaX * stationaryDeltaX) + (stationaryDeltaY * stationaryDeltaY))) < 0.010000001f) {
                innerRadius = camera->smooth.inner;
                camera->smooth.inner = 0.0f;
                cameraSmoothFollow(&camera->target, &camera->smooth);
                camera->smooth.inner = innerRadius;
                camera->center.x = camera->smooth.position.x;
                camera->center.y = camera->smooth.position.y + camera->offset.y;
                camera->center.z = camera->smooth.position.z;
                cameraResolveStationaryOrbit(camera);
                collider = camera->collider;
                collider->flags &= 0xFFFFBFFF;
            } else {
            case 3:
                camera->movement = 0;
                targetMoved = 1;
                cameraUpdateMovingFollowCenter(camera);
            }
        }
        break;
    }
    calcForwardOffsetFromAngles(&orbitOffset, &camera->desiredAngles, -camera->distance);
    camera->desired.x = camera->center.x + orbitOffset.x;
    camera->desired.y = camera->center.y + orbitOffset.y;
    camera->desired.z = camera->center.z + orbitOffset.z;
    desiredDeltaZ = camera->desired.z - camera->target.z;
    desiredDeltaX = camera->desired.x - camera->target.x;
    desiredDeltaY = camera->desired.y - camera->center.y;
    desiredHorizontalSquared = (desiredDeltaX * desiredDeltaX) + (desiredDeltaZ * desiredDeltaZ);
    if (((desiredDeltaY * desiredDeltaY) + desiredHorizontalSquared) < 144.0f) {
        minDesiredY = camera->center.y + (0.5f * fn_80291A5C(144.0f - desiredHorizontalSquared));
        if (camera->desired.y < minDesiredY) {
            camera->desired.y = minDesiredY;
        }
    }
    previousX = camera->position.x;
    camera->position.x = previousX + ((camera->desired.x - previousX) / 5.0f);
    previousY = camera->position.y;
    camera->position.y = previousY + ((camera->desired.y - previousY) / 5.0f);
    previousZ = camera->position.z;
    camera->position.z = previousZ + ((camera->desired.z - previousZ) / 5.0f);
    positionDeltaZ = camera->position.z - camera->target.z;
    positionDeltaX = camera->position.x - camera->target.x;
    positionDeltaY = camera->position.y - camera->center.y;
    positionHorizontalSquared = (positionDeltaX * positionDeltaX) + (positionDeltaZ * positionDeltaZ);
    if (((positionDeltaY * positionDeltaY) + positionHorizontalSquared) < 144.0f) {
        minPositionY = camera->center.y + (0.5f * fn_80291A5C(144.0f - positionHorizontalSquared));
        if (camera->position.y < minPositionY) {
            camera->position.y = minPositionY;
        }
    }
    probe.position.x = camera->position.x;
    probe.position.y = camera->position.y;
    probe.position.z = camera->position.z;
    collisionProbeSurfaceHeights(0U, &probe, 1);
    if ((probe.valid != 0) && (probe.flags & 0x400)) {
        camera->position.y = probe.height;
    }
    colliderUpdateWorldShapes(camera->collider);
    cameraUpdateAdjustedPitch(camera);
    lookDeltaZ = camera->position.z - camera->center.z;
    lookDeltaX = camera->position.x - camera->center.x;
    if (((lookDeltaX * lookDeltaX) + (lookDeltaZ * lookDeltaZ)) < 144.0f) {
        liftFactor = 0.5f * -njSin(camera->desiredAngles.x);
    } else {
        liftFactor = 0.0f;
    }
    previousLift = camera->lift;
    camera->lift = previousLift + (((12.0f * liftFactor) - previousLift) / 10.0f);
    camera->lookAt.x = camera->center.x;
    camera->lookAt.y = camera->center.y + camera->lift;
    camera->lookAt.z = camera->center.z;
    if (targetMoved != 0) {
        camera->previousTarget.x = camera->target.x;
        camera->previousTarget.y = camera->target.y;
        camera->previousTarget.z = camera->target.z;
    }
}

/* NON_MATCHING: cameraInitFollowMode - pass 1: floating expression scheduling and typed local layout differ. */
void cameraInitFollowMode(CameraState *camera, CameraParameters *parameters) {
    vec3f orbitOffset;
    vecAngles3 angles;
    vec3f toDesired;
    vec3f toPosition;
    CameraCollider *collider;
    f32 temp_f1;
    f32 temp_f1_2;
    f32 temp_f1_3;
    f32 temp_f1_4;
    f32 centerX;
    f32 temp_f2;
    f32 temp_f2_2;
    f32 centerZ;
    f32 temp_f3;
    f32 temp_f3_2;
    f32 distanceLimit;
    f32 centerY;
    s16 fields;
    s16 transition;
    u16 pitch;

    collider = camera->collider;
    if (collider != 0) {
        collider->flags &= 0xFFFF7FFF;
    }
    /* [V] 80095E50 skips this output when null; the existing smooth.position
     * remains the input to every later path, including saved-state restore. */
    if ((CameraActor *) lbl_80347450 != 0) {
        cameraGetActorPose(lbl_80347450, &camera->smooth.position, 0);
    }
    camera->smooth.inner = 4.0f;
    camera->smooth.outer = 10.0f;
    camera->turn = 0;
    camera->flags &= 0xFFFFFFDF;
    if (camera->flags & 4) {
        centerY = camera->smooth.position.y + camera->offset.y;
    } else {
        if (!(parameters->fields & 4)) {
            camera->offset.z = 0.0f;
            camera->offset.x = 0.0f;
            camera->offset.y = 14.0f;
        }
        camera->desiredAngles.z = 0;
        camera->lift = 0.0f;
        if (parameters->fields & 0x400) {
            pitch = parameters->pitch;
        } else {
            pitch = 0xF800;
        }
        camera->pitch = (s32) pitch;
        camera->adjustedPitch = (s32) pitch;
        camera->desiredAngles.x = camera->pitch;
        if (parameters->fields & 0x800) {
            distanceLimit = parameters->limit;
        } else {
            distanceLimit = 50.0f;
        }
        camera->limit = distanceLimit;
        camera->position.x = lbl_80311970.position.x;
        camera->position.y = lbl_80311970.position.y;
        camera->position.z = lbl_80311970.position.z;
        camera->angles.x = (s32) (u16) lbl_80311970.angles.x;
        camera->angles.y = (s32) (u16) lbl_80311970.angles.y;
        camera->angles.z = (s32) (u16) lbl_80311970.angles.z;
        centerX = camera->smooth.position.x;
        centerY = camera->smooth.position.y + camera->offset.y;
        centerZ = camera->smooth.position.z;
        if (parameters->fields & 0x10) {
            camera->desired.x = centerX + camera->displacement.x;
            camera->desired.y = camera->smooth.position.y + camera->displacement.y;
            camera->desired.z = camera->smooth.position.z + camera->displacement.z;
            parameters->fields &= 0xFFFFFFEF;
            parameters->fields |= 8;
        }
        fields = parameters->fields;
        if (fields & 8) {
            toDesired.x = centerX - camera->desired.x;
            toDesired.y = centerY - camera->desired.y;
            toDesired.z = centerZ - camera->desired.z;
            vecAnglesFromDirection(&angles, &toDesired);
            temp_f2 = centerY - camera->desired.y;
            temp_f3 = centerX - camera->desired.x;
            temp_f1 = centerZ - camera->desired.z;
            camera->distance = fn_80291A5C((temp_f1 * temp_f1) + ((temp_f3 * temp_f3) + (temp_f2 * temp_f2)));
            temp_f1_2 = camera->limit;
            if (temp_f1_2 < camera->distance) {
                camera->distance = temp_f1_2;
                calcForwardOffsetFromAngles(&orbitOffset, &angles, -camera->limit);
                camera->desired.x = centerX + orbitOffset.x;
                camera->desired.y = centerY + orbitOffset.y;
                camera->desired.z = centerZ + orbitOffset.z;
            }
            camera->desiredAngles.x = (s32) angles.x;
            camera->desiredAngles.y = angles.y;
        } else if (fields & 0x20) {
            calcForwardOffsetFromAngles(&orbitOffset, &camera->desiredAngles, -camera->limit);
            camera->desired.x = centerX + orbitOffset.x;
            camera->desired.y = centerY + orbitOffset.y;
            camera->desired.z = centerZ + orbitOffset.z;
            camera->distance = camera->limit;
        } else {
            toPosition.x = centerX - camera->position.x;
            toPosition.y = centerY - camera->position.y;
            toPosition.z = centerZ - camera->position.z;
            vecAnglesFromDirection(&camera->desiredAngles, &toPosition);
            temp_f2_2 = centerY - camera->position.y;
            temp_f3_2 = centerX - camera->position.x;
            temp_f1_3 = centerZ - camera->position.z;
            camera->distance = fn_80291A5C((temp_f1_3 * temp_f1_3) + ((temp_f3_2 * temp_f3_2) + (temp_f2_2 * temp_f2_2)));
            temp_f1_4 = camera->limit;
            if (temp_f1_4 < camera->distance) {
                camera->distance = temp_f1_4;
            }
            calcForwardOffsetFromAngles(&orbitOffset, &camera->desiredAngles, -camera->distance);
            camera->desired.x = centerX + orbitOffset.x;
            camera->desired.y = centerY + orbitOffset.y;
            camera->desired.z = centerZ + orbitOffset.z;
        }
    }
    camera->center.x = camera->smooth.position.x;
    transition = 4;
    camera->center.y = centerY;
    camera->center.z = camera->smooth.position.z;
    camera->unkCC = camera->distance;
    camera->position.x = camera->desired.x;
    camera->position.y = camera->desired.y;
    camera->position.z = camera->desired.z;
    camera->angles.x = camera->desiredAngles.x;
    camera->angles.y = camera->desiredAngles.y;
    camera->angles.z = camera->desiredAngles.z;
    if (camera->flags & 1) {
        transition = 6;
    }
    camera->transition = transition;
    camera->nextTransition = 6;
    camera->speed = 0.5f;
    camera->angleStep = 0x100;
    camera->timer = 0x78;
}

void cameraSetRenderMode7(CameraState *camera) {
    camera->render.mode = 7;
}

void cameraInitRenderMode7(CameraState *camera, CameraParameters *parameters) {
    CameraCollider *collider;

    collider = camera->collider;
    if (collider != 0) {
        collider->flags |= 0x8000;
    }
    camera->render.mode = 7;
}
