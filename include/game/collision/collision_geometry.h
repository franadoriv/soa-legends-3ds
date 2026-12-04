#ifndef GAME_COLLISION_COLLISION_GEOMETRY_H
#define GAME_COLLISION_COLLISION_GEOMETRY_H

#include "types.h"

/* [V] Three consecutive floats per vertex; signed halfword indices in
 * the two four-edge tests. Checked against all accesses in this unit.
 * [I] These are local representations, not recovered source type names. */
typedef struct collisionMathVector3 {
    f32 x;
    f32 y;
    f32 z;
} collisionMathVector3;

BOOL triangleSolvePlaneHeightAtXZ(collisionMathVector3 *triangleVertices, f32 *heightOut, f32 pointX, f32 pointZ);
BOOL collisionQuadContainsPointYZ(s16 *vertexIndices, collisionMathVector3 *vertices, f32 pointY, f32 pointZ);
BOOL collisionQuadContainsPointXY(s16 *vertexIndices, collisionMathVector3 *vertices, f32 pointX, f32 pointY);

#endif
