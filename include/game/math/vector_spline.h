#ifndef GAME_MATH_VECTOR_SPLINE_H
#define GAME_MATH_VECTOR_SPLINE_H

#include "types.h"

/* [V] Access widths and 0xC/0x8 strides checked in 8011A8B0-8011B128.
 * [I] Original declarations and type names remain unknown. */
typedef struct vecFloat3 { f32 x,y,z; } vecFloat3;
typedef struct vecFloat2 { f32 x,y; } vecFloat2;

f32 vecDistanceWithDeadzone(vecFloat3 *,vecFloat3 *);
void vec3Sub(vecFloat3 *,vecFloat3 *,vecFloat3 *);
f32 bsplineBasisEval(s32,s32,s32,s32,f32);
void bsplineEvalPoint2D(vecFloat2 *,s32,s32,vecFloat2 *,f32);
void bsplineEvalScalar(f32 *,s32,s32,f32 *,f32);

#endif
