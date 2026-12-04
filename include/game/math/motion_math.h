#ifndef GAME_MATH_MOTION_MATH_H
#define GAME_MATH_MOTION_MATH_H

#include "types.h"

/* [V] Three consecutive single-precision coordinates / signed angle words,
 * checked in all eight reference bodies. Original type names are unknown. */
typedef struct vecMathVector3 {
    f32 x, y, z;
} vecMathVector3;

typedef struct vecMathAngles3 {
    s32 x, y, z;
} vecMathAngles3;

typedef f32 vecMathMatrix4[4][4];

f32 easingGetRatio(s32, f32, f32);
void curveAlignControlPoints(vecMathVector3 *, const vecMathVector3 *, vecMathVector3 *);
void bezierEvalCubicVec3(const vecMathVector3 *, const vecMathVector3 *,
                const vecMathVector3 *, const vecMathVector3 *,
                vecMathVector3 *, f32, f32);
void curveComputeSegmentControlPoints(s32, vecMathVector3 **, vecMathVector3 **);
void vecCalcPitchYawBetweenPoints(const vecMathVector3 *, const vecMathVector3 *, vecMathAngles3 *);
void vecDirectionToPitchYaw(const vecMathVector3 *, vecMathAngles3 *);
void rotateVectorXYZ(const vecMathVector3 *, vecMathVector3 *, s32, s32, s32);
void vecCalcPointBehindRotation(const vecMathVector3 *, const vecMathAngles3 *, vecMathVector3 *, f32);

#endif
