#ifndef GAME_MATH_VECTOR_MATH_H
#define GAME_MATH_VECTOR_MATH_H

#include "types.h"

/* [V] Complete80071A78-80072190 uses three consecutive32-bit components.
 * [I] Historical declarations unknown; arrays retain indexed float accesses. */
typedef struct vec3Components { f32 components[3]; } vec3Components;
typedef struct vecAngleComponents { s32 components[3]; } vecAngleComponents;
typedef struct actorPositionView {
    u8 unk0[0x1C];
    vec3Components position;
} actorPositionView;

void vecPullTogether(vec3Components *, vec3Components *, f32);
void vecDisplacement(vec3Components *, vec3Components *, vec3Components *);
void vecSetPolarXZ(vec3Components *, s32, f32);
s32 calcYawBetweenPointsXZ(f32, f32, f32, f32);
s32 actorCalcYawToPointXZ(actorPositionView *, f32, f32);
void vecAddAssign(vec3Components *, vec3Components *);
void vecCopy(vec3Components *, vec3Components *);
void calcPointOffsetByAngles(vec3Components *, vec3Components *, vecAngleComponents *, f32);
f32 vecDistanceXZ(vec3Components *, vec3Components *);
f32 vecDistance3D(vec3Components *, vec3Components *);
void vecAnglesFromPointsReversed(vecAngleComponents *, vec3Components *, vec3Components *);
void vecAnglesFromPoints(vecAngleComponents *, vec3Components *, vec3Components *);
void vecDirectionToAngles(vecAngleComponents *, vec3Components *);
void vecNormalizeInPlace(vec3Components *);

#endif
