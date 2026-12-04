#include "game/collision/collision_geometry.h"

extern void fn_802905C8(collisionMathVector3 *, collisionMathVector3 *);

/* [V] One zero float followed by four zero padding bytes. Explicit section
 * placement preserves the reference's .sdata2 rather than MWCC's default
 * .sdata for this named aggregate; byte extent and alignment checked. */
__declspec(section ".sdata2") extern const f32 collisionMathZero[2];

BOOL triangleSolvePlaneHeightAtXZ(collisionMathVector3 *triangleVertices, f32 *heightOut, f32 pointX, f32 pointZ)
{
    collisionMathVector3 normal;
    f32 planeOffset;
    fn_802905C8(triangleVertices, &normal);
    if (collisionMathZero[0] != normal.y) {
        planeOffset = pointX - triangleVertices->x;
        planeOffset = normal.x * planeOffset;
        planeOffset += normal.z * (pointZ - triangleVertices->z);
        *heightOut = triangleVertices->y - planeOffset / normal.y;
        return 1;
    }
    return 0;
}

/* [V] Each edge uses two rounded products and a subtraction, without FMA. */
#pragma fp_contract off
/* NON_MATCHING: collisionQuadContainsPointYZ - Float registers differ after register declarations, all 16 coordinate-pair orders and eager/deferred loads; all four ordered comparisons retain separate rounded products. */
BOOL collisionQuadContainsPointYZ(s16 *vertexIndices, collisionMathVector3 *vertices, f32 pointY, f32 pointZ)
{
    f32 vertex1DeltaZ;
    f32 vertex1DeltaY;
    f32 vertex2DeltaZ;
    f32 vertex2DeltaY;
    f32 vertex0DeltaY;
    f32 vertex0DeltaZ;
    f32 vertex3DeltaY;
    f32 vertex3DeltaZ;
    vertex0DeltaZ = vertices[vertexIndices[0]].z - pointZ;
    vertex0DeltaY = vertices[vertexIndices[0]].y - pointY;
    vertex1DeltaY = vertices[vertexIndices[1]].y - pointY;
    vertex1DeltaZ = vertices[vertexIndices[1]].z - pointZ;
    if (collisionMathZero[0] > vertex1DeltaZ * vertex0DeltaY - vertex0DeltaZ * vertex1DeltaY) {
        return 0;
    }
    vertex2DeltaY = vertices[vertexIndices[2]].y - pointY;
    vertex2DeltaZ = vertices[vertexIndices[2]].z - pointZ;
    if (collisionMathZero[0] > vertex2DeltaZ * vertex1DeltaY - vertex1DeltaZ * vertex2DeltaY) {
        return 0;
    }
    vertex3DeltaY = vertices[vertexIndices[3]].y - pointY;
    vertex3DeltaZ = vertices[vertexIndices[3]].z - pointZ;
    if (collisionMathZero[0] > vertex3DeltaZ * vertex2DeltaY - vertex2DeltaZ * vertex3DeltaY) {
        return 0;
    }
    return !(collisionMathZero[0] > vertex0DeltaZ * vertex3DeltaY - vertex3DeltaZ * vertex0DeltaY);
}

/* NON_MATCHING: collisionQuadContainsPointXY - Five final-vertex float register differences remain after a three-minute permuter run and three manual probes; signed indices and all four ordered comparisons with separate rounded products match the reference. */
BOOL collisionQuadContainsPointXY(s16 *vertexIndices, collisionMathVector3 *vertices, f32 pointX, f32 pointY)
{
    f32 yTemporary;
    f32 vertex1DeltaX;
    f32 vertex2DeltaY;
    f32 vertex2DeltaX;
    f32 vertex0DeltaX;
    f32 vertex0DeltaY;
    f32 vertex3DeltaX;
    f32 vertex3DeltaY;
    vertex0DeltaX = vertices[vertexIndices[0]].x - pointX;
    yTemporary = vertices[vertexIndices[0]].y;
    vertex0DeltaY = yTemporary - pointY;
    vertex1DeltaX = vertices[vertexIndices[1]].x - pointX;
    yTemporary = vertices[vertexIndices[1]].y - pointY;
    if (collisionMathZero[0] > yTemporary * vertex0DeltaX - vertex0DeltaY * vertex1DeltaX) {
        return 0;
    }
    vertex2DeltaX = vertices[vertexIndices[2]].x - pointX;
    vertex2DeltaY = vertices[vertexIndices[2]].y - pointY;
    if (collisionMathZero[0] > vertex2DeltaY * vertex1DeltaX - yTemporary * vertex2DeltaX) {
        return 0;
    }
    vertex3DeltaX = vertices[vertexIndices[3]].x - pointX;
    vertex3DeltaY = vertices[vertexIndices[3]].y - pointY;
    if (collisionMathZero[0] > vertex3DeltaY * vertex2DeltaX - vertex2DeltaY * vertex3DeltaX) {
        return 0;
    }
    return !(collisionMathZero[0] > vertex0DeltaY * vertex3DeltaX - vertex3DeltaY * vertex0DeltaX);
}
#pragma fp_contract reset

__declspec(section ".sdata2") const f32 collisionMathZero[2] = {0.0f, 0.0f};
