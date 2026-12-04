#ifndef GAME_MATH_MATH3D_H
#define GAME_MATH_MATH3D_H

#include "types.h"

typedef struct vec3f {
    f32 x, y, z;
} vec3f;

typedef struct vecAngles3 {
    s32 x, y, z;
} vecAngles3;

typedef f32 matrix4f[4][4];

void unprojectScreenPointAtDepth(vec3f *, f32, f32, f32);
void vecRotateY(vec3f *, const vec3f *, s32);
void calcForwardOffsetFromAngles(vec3f *, const vecAngles3 *, f32);
void vecRotatedUpOffset(vec3f *, const vecAngles3 *, s32, f32);
u32 vecGetRollFromAngles(const vec3f *, const vecAngles3 *);
u32 vecGetRollAroundDirection(const vec3f *, const vec3f *);
void vecAnglesFromForwardUp(vecAngles3 *, const vec3f *, const vec3f *);
void vecAnglesFromBackwardUp(vecAngles3 *, const vec3f *, const vec3f *);
void anglesToForwardUpVectors(vec3f *, vec3f *, const vecAngles3 *);
void vecBackwardUpFromAngles(vec3f *, vec3f *, const vecAngles3 *);
void vecForwardFromAngles(vec3f *, const vecAngles3 *);
u32 vecGetYawAngle(f32, f32);
u32 vecGetPitchAngle(const vec3f *);
void vecAnglesFromDirection(vecAngles3 *, const vec3f *);
void matrixStackPop(matrix4f *);
void matrixStackPush(const matrix4f *);
void matrixStackReset(void);

#endif
