#include "game/math/motion_math.h"

extern f64 sin(f64);
extern f64 cos(f64);
extern f64 atan2(f64, f64);
extern f64 __frsqrte(f64);
extern f64 __fnmsub(f64, f64, f64);
extern f64 __fmadd(f64, f64, f64);
extern f32 __fmadds(f32, f32, f32);
extern f32 fn_80291A5C(f32);
extern void njUnitMatrix(vecMathMatrix4 *);
extern void njRotateXYZ(vecMathMatrix4 *, s32, s32, s32);
extern void njCalcPoint(const vecMathMatrix4 *, const vecMathVector3 *, vecMathVector3 *);
extern const f32 __float_nan[];
extern const f32 __float_huge[];

__declspec(section ".data") volatile f32 vecRotationOffsetScratch[4] = {0.0f, 0.0f, 0.0f, 0.0f};
/* [V] Volatile accesses preserve the reference's store-before-angle-load
 * order when the input record overlaps this parameter table. */

__declspec(section ".sdata2") extern const f32 vecMathZeroF32;
__declspec(section ".sdata2") extern const f32 vecMathOneF32;
__declspec(section ".sdata2") extern const f32 vecMathHalfF32;
__declspec(section ".sdata2") extern const f64 vecMathOneF64;
__declspec(section ".sdata2") extern const f32 vecMathHalfPiF32;
__declspec(section ".sdata2") extern const f64 vecMathHalfF64;
__declspec(section ".sdata2") extern const f32 vecMathPiF32;
__declspec(section ".sdata2") extern const f64 vecMathZeroF64;
__declspec(section ".sdata2") extern const f64 vecMathThreeF64;
__declspec(section ".sdata2") extern const f32 vecMathThreeF32;
__declspec(section ".sdata2") extern const f32 bezierNumeratorThreshold;
__declspec(section ".sdata2") extern const f32 vecMathOneThirdF32;
__declspec(section ".sdata2") extern const f32 vecMathTwoF32;
__declspec(section ".sdata2") extern const f32 vecMathRadiansToAngleScale[2];

f32 easingGetRatio(s32 easingMode, f32 elapsed, f32 duration)
{
    f32 easedValue;
    if (elapsed < vecMathZeroF32) {
        return vecMathZeroF32;
    }
    if (elapsed > duration) {
        return vecMathOneF32;
    }
    switch (easingMode) {
    case 0:
        return elapsed / duration;
    case 1:
        if (elapsed <= vecMathHalfF32 * duration) {
            easedValue = vecMathOneF64 - cos(vecMathHalfPiF32 * (elapsed / duration));
            return easedValue * easedValue;
        } else {
            easedValue = vecMathOneF64 - sin(vecMathHalfPiF32 * (vecMathOneF32 - elapsed / duration));
            return easedValue * easedValue;
        }
    case 2:
        if (elapsed <= vecMathHalfF32 * duration) {
            easedValue = sin(vecMathHalfPiF32 * (elapsed / duration));
            return easedValue * easedValue;
        } else {
            easedValue = cos(vecMathHalfPiF32 * (vecMathOneF32 - elapsed / duration));
            return easedValue * easedValue;
        }
    case 3:
        if (elapsed <= vecMathHalfF32 * duration) {
            easedValue = __fnmsub(vecMathHalfF64, cos(vecMathPiF32 * (elapsed / duration)), vecMathHalfF64);
            return easedValue * easedValue;
        } else {
            easedValue = __fmadd(vecMathHalfF64, sin(vecMathPiF32 * (elapsed / duration - vecMathHalfF32)), vecMathHalfF64);
            return easedValue * easedValue;
        }
    }
    return *(const volatile f32 *)&vecMathZeroF32;
}

/* [V] The reference expands this four-step double refinement six times.
 * Zero, unordered and negative inputs follow the MSL special-value branches;
 * the single-precision rounding occurs only after the final multiplication. */
#define MOTION_MATH_SQRT(result, input) do { \
    f64 root = vecMathZeroF64; \
    f64 magnitude = (input); \
    if (magnitude > root) { \
        f64 estimate = __frsqrte(magnitude); \
        estimate = (vecMathHalfF64 * estimate) * __fnmsub(magnitude, estimate * estimate, vecMathThreeF64); \
        estimate = (vecMathHalfF64 * estimate) * __fnmsub(magnitude, estimate * estimate, vecMathThreeF64); \
        estimate = (vecMathHalfF64 * estimate) * __fnmsub(magnitude, estimate * estimate, vecMathThreeF64); \
        estimate = (vecMathHalfF64 * estimate) * __fnmsub(magnitude, estimate * estimate, vecMathThreeF64); \
        root = magnitude * estimate; \
    } else if (root == magnitude) { \
    } else if (magnitude != root) { \
        root = __float_nan[0]; \
    } else { \
        root = __float_huge[0]; \
    } \
    (result) = (f32)root; \
} while (0)

#pragma fp_contract off
/* NON_MATCHING: curveAlignControlPoints - Register allocation and local-vector scheduling differ after scalar, volatile-stack and eight rounding/lifetime probes; all six four-step roots, separate products, fused mean square and zero/NaN paths were reviewed. */
void curveAlignControlPoints(vecMathVector3 *incomingControl, const vecMathVector3 *waypoint, vecMathVector3 *outgoingControl)
{
    /* [V] Force the local-vector single-precision round trips seen in the
     * reference. These qualifiers describe stack accesses, not shared state. */
    volatile vecMathVector3 incomingOffset, outgoingOffset;
    f32 incomingX, incomingY, incomingZ, outgoingX, outgoingY, outgoingZ;
    f32 meanX, meanY, meanZ, xSquared, ySquared, zSquared, lengthSquared, vectorLength, lengthScale;
    incomingOffset.x = waypoint->x - incomingControl->x;
    incomingOffset.y = waypoint->y - incomingControl->y;
    incomingOffset.z = waypoint->z - incomingControl->z;
    outgoingOffset.x = outgoingControl->x - waypoint->x;
    outgoingOffset.y = outgoingControl->y - waypoint->y;
    outgoingOffset.z = outgoingControl->z - waypoint->z;
    xSquared = incomingOffset.x;
    xSquared = xSquared * xSquared;
    ySquared = incomingOffset.y;
    ySquared = ySquared * ySquared;
    zSquared = incomingOffset.z;
    zSquared = zSquared * zSquared;
    lengthSquared = zSquared + (xSquared + ySquared);
    MOTION_MATH_SQRT(vectorLength, lengthSquared);
    if (vecMathZeroF32 != vectorLength) {
        incomingX = incomingOffset.x / vectorLength;
        incomingY = incomingOffset.y / vectorLength;
        incomingZ = incomingOffset.z / vectorLength;
    } else {
        incomingX = incomingY = incomingZ = vecMathZeroF32;
    }
    xSquared = outgoingOffset.x;
    xSquared = xSquared * xSquared;
    ySquared = outgoingOffset.y;
    ySquared = ySquared * ySquared;
    zSquared = outgoingOffset.z;
    zSquared = zSquared * zSquared;
    lengthSquared = zSquared + (xSquared + ySquared);
    MOTION_MATH_SQRT(vectorLength, lengthSquared);
    if (vecMathZeroF32 != vectorLength) {
        outgoingX = outgoingOffset.x / vectorLength;
        outgoingY = outgoingOffset.y / vectorLength;
        outgoingZ = outgoingOffset.z / vectorLength;
    } else {
        outgoingX = outgoingY = outgoingZ = vecMathZeroF32;
    }
    meanX = vecMathHalfF32 * (incomingX + outgoingX);
    meanY = vecMathHalfF32 * (incomingY + outgoingY);
    meanZ = vecMathHalfF32 * (incomingZ + outgoingZ);
    lengthSquared = meanY * meanY;
    lengthSquared = __fmadds(meanX, meanX, lengthSquared);
    lengthSquared = __fmadds(meanZ, meanZ, lengthSquared);
    MOTION_MATH_SQRT(vectorLength, lengthSquared);
    if (vecMathZeroF32 != vectorLength) {
        f32 originalLength;
        xSquared = incomingOffset.x;
        xSquared = xSquared * xSquared;
        ySquared = incomingOffset.y;
        ySquared = ySquared * ySquared;
        zSquared = incomingOffset.z;
        zSquared = zSquared * zSquared;
        MOTION_MATH_SQRT(originalLength, zSquared + (xSquared + ySquared));
        lengthScale = originalLength / vectorLength;
        incomingOffset.x = meanX * lengthScale;
        incomingOffset.y = meanY * lengthScale;
        incomingOffset.z = meanZ * lengthScale;
    } else {
        incomingOffset.z = incomingOffset.y = incomingOffset.x = vecMathZeroF32;
    }
    MOTION_MATH_SQRT(vectorLength, lengthSquared);
    if (vecMathZeroF32 != vectorLength) {
        f32 originalLength;
        xSquared = outgoingOffset.x;
        xSquared = xSquared * xSquared;
        ySquared = outgoingOffset.y;
        ySquared = ySquared * ySquared;
        zSquared = outgoingOffset.z;
        zSquared = zSquared * zSquared;
        MOTION_MATH_SQRT(originalLength, zSquared + (xSquared + ySquared));
        lengthScale = originalLength / vectorLength;
        outgoingOffset.x = meanX * lengthScale;
        outgoingOffset.y = meanY * lengthScale;
        outgoingOffset.z = meanZ * lengthScale;
    } else {
        outgoingOffset.z = outgoingOffset.y = outgoingOffset.x = vecMathZeroF32;
    }
    incomingX = waypoint->x - incomingOffset.x;
    incomingY = waypoint->y - incomingOffset.y;
    incomingZ = waypoint->z - incomingOffset.z;
    incomingControl->z = incomingZ;
    incomingControl->y = incomingY;
    incomingControl->x = incomingX;
    outgoingX = waypoint->x + outgoingOffset.x;
    outgoingY = waypoint->y + outgoingOffset.y;
    outgoingZ = waypoint->z + outgoingOffset.z;
    outgoingControl->z = outgoingZ;
    outgoingControl->y = outgoingY;
    outgoingControl->x = outgoingX;
}
#pragma fp_contract reset

/* NON_MATCHING: bezierEvalCubicVec3 - Coefficient/coordinate registers and scheduling differ after eight staged-coefficient, endpoint-cache and declaration-order probes; fused accumulation, endpoint copies and per-coordinate small-value fallbacks are preserved. */
void bezierEvalCubicVec3(const vecMathVector3 *startPoint, const vecMathVector3 *startControl,
                const vecMathVector3 *endControl, const vecMathVector3 *endPoint,
                vecMathVector3 *output, f32 elapsed, f32 duration)
{
    f32 remaining = duration - elapsed;
    f32 remainingSquared = remaining * remaining;
    f32 elapsedRemaining = elapsed * remaining;
    f32 remainingCubed = remaining * remainingSquared;
    f32 weightedX, weightedY, weightedZ, startWeight, startControlWeight, endControlWeight, endWeight;
    if (elapsed <= vecMathZeroF32) {
        output->x = startPoint->x;
        output->y = startPoint->y;
        output->z = startPoint->z;
        return;
    }
    if (elapsed >= duration) {
        output->x = endPoint->x;
        output->y = endPoint->y;
        output->z = endPoint->z;
        return;
    }
    startWeight = remainingCubed;
    weightedX = startPoint->x * startWeight;
    weightedY = startPoint->y * startWeight;
    weightedZ = startPoint->z * startWeight;
    startControlWeight = vecMathThreeF32 * (remaining * elapsedRemaining);
    weightedX = startControl->x * startControlWeight + weightedX;
    weightedY = startControl->y * startControlWeight + weightedY;
    weightedZ = startControl->z * startControlWeight + weightedZ;
    endControlWeight = vecMathThreeF32 * (elapsedRemaining * elapsed);
    weightedX = endControl->x * endControlWeight + weightedX;
    weightedY = endControl->y * endControlWeight + weightedY;
    weightedZ = endControl->z * endControlWeight + weightedZ;
    endWeight = elapsed * (elapsed * elapsed);
    weightedX = endPoint->x * endWeight + weightedX;
    weightedY = endPoint->y * endWeight + weightedY;
    weightedZ = endPoint->z * endWeight + weightedZ;
    if (vecMathZeroF32 == duration) {
        output->x = weightedX;
        output->y = weightedY;
        output->z = weightedZ;
    } else {
        f32 outputX = endPoint->x;
        if ((weightedX < vecMathZeroF32 ? -weightedX : weightedX) > bezierNumeratorThreshold) {
            outputX = ((weightedX / duration) / duration) / duration;
        }
        output->x = outputX;
        output->y = (weightedY < vecMathZeroF32 ? -weightedY : weightedY) > bezierNumeratorThreshold ?
            ((weightedY / duration) / duration) / duration : endPoint->y;
        output->z = (weightedZ < vecMathZeroF32 ? -weightedZ : weightedZ) > bezierNumeratorThreshold ?
            ((weightedZ / duration) / duration) / duration : endPoint->z;
    }
}

#pragma dont_inline on
void curveComputeSegmentControlPoints(s32 pointCount, vecMathVector3 **points, vecMathVector3 **controls)
{
    s32 pointIndex;
    for (pointIndex = 0; pointIndex < pointCount - 1; pointIndex++) {
        controls[2 * pointIndex]->x = vecMathOneThirdF32 * (vecMathTwoF32 * points[pointIndex]->x + points[pointIndex + 1]->x);
        controls[2 * pointIndex]->y = vecMathOneThirdF32 * (vecMathTwoF32 * points[pointIndex]->y + points[pointIndex + 1]->y);
        controls[2 * pointIndex]->z = vecMathOneThirdF32 * (vecMathTwoF32 * points[pointIndex]->z + points[pointIndex + 1]->z);
        controls[2 * pointIndex + 1]->x = vecMathOneThirdF32 * (vecMathTwoF32 * points[pointIndex + 1]->x + points[pointIndex]->x);
        controls[2 * pointIndex + 1]->y = vecMathOneThirdF32 * (vecMathTwoF32 * points[pointIndex + 1]->y + points[pointIndex]->y);
        controls[2 * pointIndex + 1]->z = vecMathOneThirdF32 * (vecMathTwoF32 * points[pointIndex + 1]->z + points[pointIndex]->z);
    }
    for (pointIndex = 1; pointIndex < pointCount - 1; pointIndex++) {
        curveAlignControlPoints(controls[2 * pointIndex - 1], points[pointIndex], controls[2 * pointIndex]);
    }
}
#pragma dont_inline reset

#pragma fp_contract off
/* NON_MATCHING: vecCalcPitchYawBetweenPoints - Pitch conversion registers differ; horizontal products remain separately rounded and only the vertical addition is fused. */
void vecCalcPitchYawBetweenPoints(const vecMathVector3 *startPoint, const vecMathVector3 *endPoint, vecMathAngles3 *outputAngles)
{
    if (startPoint != 0 && endPoint != 0 && outputAngles != 0) {
        f32 deltaX, deltaY, deltaZ;
        f32 horizontalSquared;
        deltaX = endPoint->x - startPoint->x;
        deltaY = endPoint->y - startPoint->y;
        deltaZ = endPoint->z - startPoint->z;
        horizontalSquared = deltaX * deltaX + deltaZ * deltaZ;
        if (__fmadds(deltaY, deltaY, horizontalSquared) == vecMathZeroF32) {
            outputAngles->x = outputAngles->y = 0;
        } else {
            f32 radians = atan2(-deltaY, fn_80291A5C(horizontalSquared));
            outputAngles->x = (s32)(vecMathRadiansToAngleScale[0] * radians);
            if (vecMathZeroF32 == deltaX && vecMathZeroF32 == deltaZ) {
                outputAngles->y = 0;
            } else {
                radians = atan2(deltaX, deltaZ);
                outputAngles->y = (s32)(vecMathRadiansToAngleScale[0] * radians);
            }
        }
        outputAngles->z = 0;
    }
}

void vecDirectionToPitchYaw(const vecMathVector3 *direction, vecMathAngles3 *outputAngles)
{
    f32 horizontalSquared = direction->x * direction->x + direction->z * direction->z;
    f32 lengthSquared = horizontalSquared + direction->y * direction->y;
    if (vecMathZeroF32 == lengthSquared) {
        outputAngles->x = outputAngles->y = 0;
    } else {
        f32 radians = atan2(-direction->y, fn_80291A5C(horizontalSquared));
        outputAngles->x = (s32)(vecMathRadiansToAngleScale[0] * radians);
        if (vecMathZeroF32 == direction->x && vecMathZeroF32 == direction->z) {
            outputAngles->y = 0;
        } else {
            radians = atan2(direction->x, direction->z);
            outputAngles->y = (s32)(vecMathRadiansToAngleScale[0] * radians);
        }
    }
    outputAngles->z = 0;
}
#pragma fp_contract reset

void rotateVectorXYZ(const vecMathVector3 *input, vecMathVector3 *output, s32 angleX, s32 angleY, s32 angleZ)
{
    vecMathMatrix4 matrix;
    if (input != 0 && output != 0) {
        njUnitMatrix(&matrix);
        njRotateXYZ(&matrix, angleX, angleY, angleZ);
        njCalcPoint(&matrix, input, output);
    }
}

void vecCalcPointBehindRotation(const vecMathVector3 *origin, const vecMathAngles3 *angles, vecMathVector3 *output, f32 distance)
{
    vecMathVector3 rotatedOffset;
    if (angles != 0) {
        vecRotationOffsetScratch[2] = distance;
        rotateVectorXYZ((vecMathVector3 *)vecRotationOffsetScratch, &rotatedOffset,
            ((const volatile vecMathAngles3 *)angles)->x,
            ((const volatile vecMathAngles3 *)angles)->y,
            ((const volatile vecMathAngles3 *)angles)->z);
        output->x = origin->x - rotatedOffset.x;
        output->y = origin->y - rotatedOffset.y;
        output->z = origin->z - rotatedOffset.z;
    }
}

__declspec(section ".sdata2") const f32 vecMathZeroF32 = 0.0f;
__declspec(section ".sdata2") const f32 vecMathOneF32 = 1.0f;
__declspec(section ".sdata2") const f32 vecMathHalfF32 = 0.5f;
__declspec(section ".sdata2") const f64 vecMathOneF64 = 1.0;
__declspec(section ".sdata2") const f32 vecMathHalfPiF32 = 1.570796f;
__declspec(section ".sdata2") const f64 vecMathHalfF64 = 0.5;
__declspec(section ".sdata2") const f32 vecMathPiF32 = 3.141592f;
__declspec(section ".sdata2") const f64 vecMathZeroF64 = 0.0;
__declspec(section ".sdata2") const f64 vecMathThreeF64 = 3.0;
__declspec(section ".sdata2") const f32 vecMathThreeF32 = 3.0f;
__declspec(section ".sdata2") const f32 bezierNumeratorThreshold = 0.01f;
__declspec(section ".sdata2") const f32 vecMathOneThirdF32 = 0.33333334f;
__declspec(section ".sdata2") const f32 vecMathTwoF32 = 2.0f;
__declspec(section ".sdata2") const f32 vecMathRadiansToAngleScale[2] = {10430.381f, 0.0f};
