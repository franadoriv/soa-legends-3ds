#include "game/math/math3d.h"

extern void *memcpy(void *, const void *, u32);
extern f64 atan2(f64, f64);
extern f32 fn_80291A5C(f32);
extern void njUnitMatrix(matrix4f *);
extern void njRotateX(matrix4f *, s32);
extern void njRotateY(matrix4f *, s32);
extern void njRotateZXY(matrix4f *, s32, s32, s32);
extern void njCalcVector(const matrix4f *, const vec3f *, vec3f *);
extern void debugPrintf(const char *, ...);

/* [V] Detached state remains owned by its original assembly units. */
extern f32 lbl_80345878[];
extern s32 lbl_8030EA10[3];
extern matrix4f lbl_8030EA1C[128];
extern s32 lbl_8034754C;

const char matrixStackOverflowMessage[22] = "MATRIX STACK OVER !!!";
__declspec(section ".rodata") const u16 gap_04_802C46AE_rodata = 0;
vec3f vecForwardAxis = {0.0f, 0.0f, -1.0f};
vec3f vecBasisForwardAxis = {0.0f, 0.0f, -1.0f};
vec3f vecBasisUpAxis = {0.0f, 1.0f, 0.0f};
vec3f vecUpOffsetScratch = {0.0f, 1.0f, 0.0f};
const f32 vecNegativeOne[1] = {-1.0f};
const f32 vecZero[1] = {0.0f};
const f32 vecRadiansToAngleScale[2] = {10430.381f, 0.0f};

/* NON_MATCHING: unprojectScreenPointAtDepth - Floating-point register allocation differs after expression, temporary lifetime, operation-order and compiler-option probes; arithmetic and rounding order agree with the reference. */
void unprojectScreenPointAtDepth(vec3f *out, f32 screenX, f32 screenY, f32 viewZ)
{
    f32 screenDeltaX, scaledScreenX, viewY, projectionScaleX, projectionScaleY, depthScale, screenDeltaY, scaledScreenY;
    depthScale = vecNegativeOne[0] * viewZ;
    screenDeltaX = screenX - lbl_80345878[2];
    screenDeltaY = screenY - lbl_80345878[3];
    scaledScreenX = depthScale * screenDeltaX;
    screenDeltaY = depthScale * screenDeltaY;
    projectionScaleX = lbl_80345878[6] * lbl_80345878[7];
    scaledScreenY = vecNegativeOne[0] * screenDeltaY;
    projectionScaleY = lbl_80345878[6] * lbl_80345878[8];
    screenDeltaX = scaledScreenX / projectionScaleX;
    viewY = scaledScreenY / projectionScaleY;
    out->x = screenDeltaX;
    out->y = viewY;
    out->z = viewZ;
}

void vecRotateY(vec3f *out, const vec3f *vector, s32 angle)
{
    matrix4f matrix;
    f32 sourceCopy[3];
    njUnitMatrix(&matrix);
    njRotateY(&matrix, angle);
    if (out != vector) {
        njCalcVector(&matrix, vector, out);
    } else {
        /* [V] Preserve the reference's component-by-component copy order. */
        ((volatile f32 *)sourceCopy)[0] = ((const volatile f32 *)vector)[0];
        ((volatile f32 *)sourceCopy)[1] = ((const volatile f32 *)vector)[1];
        ((volatile f32 *)sourceCopy)[2] = ((const volatile f32 *)vector)[2];
        njCalcVector(&matrix, (vec3f *)sourceCopy, out);
    }
}

void calcForwardOffsetFromAngles(vec3f *out, const vecAngles3 *angles, f32 distance)
{
    matrix4f matrix;
    vec3f localOffset;
    localOffset.x = localOffset.y = vecZero[0];
    localOffset.z = -distance;
    njUnitMatrix(&matrix);
    njRotateZXY(&matrix, angles->x, angles->y, angles->z);
    njCalcVector(&matrix, &localOffset, out);
}

void vecRotatedUpOffset(vec3f *out, const vecAngles3 *angles, s32 roll, f32 distance)
{
    matrix4f matrix;
    vecUpOffsetScratch.y = distance;
    njUnitMatrix(&matrix);
    njRotateZXY(&matrix, angles->x, angles->y, roll);
    njCalcVector(&matrix, &vecUpOffsetScratch, out);
}

/* [V] The roll paths leave the external x/y degeneracy flags alone. */
#define MATH3D_ROLL(value, vector) \
    if (vecZero[0] != (vector).x || vecZero[0] != (vector).y) { \
        f32 angle = (f32)atan2((vector).x, (vector).y); \
        (value) = (s32)(vecRadiansToAngleScale[0] * angle); \
        (value) = -(value); \
        (value) &= 0xFFFF; \
        lbl_8030EA10[2] = 0; \
    } else { \
        (value) = 0; \
        lbl_8030EA10[2] = 1; \
    }

u32 vecGetRollFromAngles(const vec3f *up, const vecAngles3 *angles)
{
    matrix4f matrix;
    vec3f localUp;
    u32 roll;
    njUnitMatrix(&matrix);
    njRotateX(&matrix, -angles->x);
    njRotateY(&matrix, -angles->y);
    njCalcVector(&matrix, up, &localUp);
    MATH3D_ROLL(roll, localUp);
    return roll;
}

u32 vecGetRollAroundDirection(const vec3f *up, const vec3f *direction)
{
    matrix4f matrix;
    vec3f localUp;
    vecAngles3 angles;
    u32 roll;
    vecAnglesFromDirection(&angles, direction);
    njUnitMatrix(&matrix);
    njRotateX(&matrix, -angles.x);
    njRotateY(&matrix, -angles.y);
    njCalcVector(&matrix, up, &localUp);
    MATH3D_ROLL(roll, localUp);
    return roll;
}

void vecAnglesFromForwardUp(vecAngles3 *out, const vec3f *forward, const vec3f *up)
{
    matrix4f matrix;
    vec3f localUp;
    u32 roll;
    vecAnglesFromDirection(out, forward);
    njUnitMatrix(&matrix);
    njRotateX(&matrix, -out->x);
    njRotateY(&matrix, -out->y);
    njCalcVector(&matrix, up, &localUp);
    MATH3D_ROLL(roll, localUp);
    out->z = roll;
}

void vecAnglesFromBackwardUp(vecAngles3 *out, const vec3f *backward, const vec3f *up)
{
    matrix4f matrix;
    vec3f forward;
    vec3f localUp;
    u32 roll;
    /* [V] Each negated component is stored before the next source load. */
    *(volatile f32 *)&forward.x = -((const volatile vec3f *)backward)->x;
    *(volatile f32 *)&forward.y = -((const volatile vec3f *)backward)->y;
    *(volatile f32 *)&forward.z = -((const volatile vec3f *)backward)->z;
    vecAnglesFromDirection(out, &forward);
    njUnitMatrix(&matrix);
    njRotateX(&matrix, -out->x);
    njRotateY(&matrix, -out->y);
    njCalcVector(&matrix, up, &localUp);
    MATH3D_ROLL(roll, localUp);
    out->z = roll;
}

void anglesToForwardUpVectors(vec3f *forward, vec3f *up, const vecAngles3 *angles)
{
    matrix4f matrix;
    njUnitMatrix(&matrix);
    njRotateZXY(&matrix, angles->x, angles->y, angles->z);
    njCalcVector(&matrix, &vecBasisForwardAxis, forward);
    njCalcVector(&matrix, &vecBasisUpAxis, up);
}

void vecBackwardUpFromAngles(vec3f *backward, vec3f *up, const vecAngles3 *angles)
{
    matrix4f matrix;
    njUnitMatrix(&matrix);
    njRotateZXY(&matrix, angles->x, angles->y, angles->z);
    njCalcVector(&matrix, &vecBasisForwardAxis, backward);
    njCalcVector(&matrix, &vecBasisUpAxis, up);
    backward->x = -backward->x;
    backward->y = -backward->y;
    backward->z = -backward->z;
}

void vecForwardFromAngles(vec3f *out, const vecAngles3 *angles)
{
    matrix4f matrix;
    njUnitMatrix(&matrix);
    njRotateZXY(&matrix, angles->x, angles->y, angles->z);
    njCalcVector(&matrix, &vecForwardAxis, out);
}

u32 vecGetYawAngle(f32 x, f32 z)
{
    if (vecZero[0] != x || vecZero[0] != z) {
        f32 radians = (f32)atan2(x, z);
        lbl_8030EA10[1] = 0;
        return ((s32)(vecRadiansToAngleScale[0] * radians) + 0x8000) & 0xFFFF;
    } else {
        lbl_8030EA10[1] = 1;
        return 0;
    }
}

u32 vecGetPitchAngle(const vec3f *direction)
{
    f32 squaredX = direction->x * direction->x;
    f32 squaredZ = direction->z * direction->z;
    f32 horizontalLength = fn_80291A5C(squaredX + squaredZ);
    if (vecZero[0] != direction->y || vecZero[0] != horizontalLength) {
        f32 radians = (f32)atan2(direction->y, horizontalLength);
        lbl_8030EA10[0] = 0;
        return (s32)(vecRadiansToAngleScale[0] * radians) & 0xFFFF;
    } else {
        lbl_8030EA10[0] = 1;
        return 0;
    }
}

void vecAnglesFromDirection(vecAngles3 *out, const vec3f *direction)
{
    f32 squaredX = direction->x * direction->x;
    f32 squaredZ = direction->z * direction->z;
    f32 horizontalLength = fn_80291A5C(squaredX + squaredZ);
    if (vecZero[0] != direction->y || vecZero[0] != horizontalLength) {
        f32 radians = (f32)atan2(direction->y, horizontalLength);
        out->x = (s32)(vecRadiansToAngleScale[0] * radians) & 0xFFFF;
        lbl_8030EA10[0] = 0;
    } else {
        out->x = 0;
        lbl_8030EA10[0] = 1;
    }
    if (vecZero[0] != direction->x || vecZero[0] != direction->z) {
        f32 radians = (f32)atan2(direction->x, direction->z);
        out->y = ((s32)(vecRadiansToAngleScale[0] * radians) + 0x8000) & 0xFFFF;
        lbl_8030EA10[1] = 0;
    } else {
        out->y = 0;
        lbl_8030EA10[1] = 1;
    }
    out->z = 0;
}

void matrixStackPop(matrix4f *out)
{
    if (lbl_8034754C > 0) {
        lbl_8034754C--;
        if (out != 0) {
            memcpy(out, &lbl_8030EA1C[lbl_8034754C], 0x40);
        }
    }
}

void matrixStackPush(const matrix4f *matrix)
{
    memcpy(&lbl_8030EA1C[lbl_8034754C], matrix, 0x40);
    if (++lbl_8034754C > 128) {
        debugPrintf(matrixStackOverflowMessage);
    }
}

void matrixStackReset(void)
{
    lbl_8034754C = 0;
}
