#include "game/math/vector_spline.h"

extern f64 __frsqrte(f64);
extern f64 __fnmsub(f64,f64,f64);

/* [V] The scalar literals generate the complete 0x28-byte owned pool.
 * The root keeps the three double refinements and float store/reload.
 * [V] AEE4 clears its two output fields even for count <= 3; B024 leaves
 * its scalar output untouched for that case. The recursive base case
 * includes the final endpoint, and zero denominators skip recursion. */
f32 vecDistanceWithDeadzone(vecFloat3 *pointA,vecFloat3 *pointB)
{
    f32 deltaX=pointA->x-pointB->x;
    f32 deltaY=pointA->y-pointB->y;
    f32 deltaZ=pointA->z-pointB->z;
    f32 distanceSquared=deltaZ*deltaZ+(deltaX*deltaX+deltaY*deltaY);
    if (distanceSquared<0.025f) return 0.0f;
    else {
        f32 distance;
        if (distanceSquared>0.0f) {
            f64 inverseDistance=__frsqrte(distanceSquared);
            volatile f32 roundedDistance;
            inverseDistance=(0.5*inverseDistance)*__fnmsub(distanceSquared,inverseDistance*inverseDistance,3.0);
            inverseDistance=(0.5*inverseDistance)*__fnmsub(distanceSquared,inverseDistance*inverseDistance,3.0);
            inverseDistance=(0.5*inverseDistance)*__fnmsub(distanceSquared,inverseDistance*inverseDistance,3.0);
            roundedDistance=distanceSquared*inverseDistance;
            distance=roundedDistance;
        } else distance=distanceSquared;
        return distance;
    }
}

void vec3Sub(vecFloat3 *difference,vecFloat3 *vectorA,vecFloat3 *vectorB)
{
    f32 aX=vectorA->x,aY=vectorA->y,aZ=vectorA->z;
    f32 bX=vectorB->x,bY=vectorB->y,bZ=vectorB->z;
    difference->z=aZ-bZ;
    difference->y=aY-bY;
    difference->x=aX-bX;
}

/* [I] This source-local macro models the repeatedly inlined clamped knot. */
#define KNOT(out,index_) do { \
    s32 knotIndex=(index_); \
    if (knotIndex<firstInteriorKnotIndex) (out)=0.0f; \
    else if (knotIndex<=lastInteriorKnotIndex) (out)=(f32)(knotIndex-firstInteriorKnotIndex+1); \
    else (out)=(f32)(lastInteriorKnotIndex-firstInteriorKnotIndex+2); \
} while (0)

#pragma dont_inline on

/* NON_MATCHING: bsplineBasisEval - Endpoint integer-conversion reuse remains different after bounded permuter and weightedBasis-staging trials; recursive terms, knot clamps, zero denominators and the final endpoint exception follow the reference. */
f32 bsplineBasisEval(s32 basisIndex,s32 lastInteriorKnotIndex,s32 order,s32 firstInteriorKnotIndex,f32 knotParameter)
{
    f32 leftTerm,rightTerm,knotSpan,inverseKnotSpan,startKnot,endKnot;
    if (order==1) {
        KNOT(startKnot,basisIndex);
        if (startKnot<=knotParameter) {
            KNOT(endKnot,basisIndex+1);
            if (knotParameter<endKnot) return 1.0f;
        }
        if (knotParameter==lastInteriorKnotIndex-firstInteriorKnotIndex+2) {
            KNOT(startKnot,basisIndex);
            if (startKnot<=knotParameter) {
                KNOT(endKnot,basisIndex+1);
                if (knotParameter<=endKnot) return 1.0f;
            }
        }
        return 0.0f;
    }
    KNOT(endKnot,basisIndex+order-1);
    KNOT(startKnot,basisIndex);
    knotSpan=endKnot-startKnot;
    if (knotSpan==0.0f) leftTerm=0.0f;
    else {
        f32 weightedBasis;
        inverseKnotSpan=1.0f/knotSpan;
        KNOT(startKnot,basisIndex);
        weightedBasis=(knotParameter-startKnot)*bsplineBasisEval(basisIndex,lastInteriorKnotIndex,order-1,firstInteriorKnotIndex,knotParameter);
        leftTerm=weightedBasis*inverseKnotSpan;
    }
    KNOT(endKnot,basisIndex+order);
    KNOT(startKnot,basisIndex+1);
    knotSpan=endKnot-startKnot;
    if (knotSpan==0.0f) rightTerm=0.0f;
    else {
        inverseKnotSpan=1.0f/knotSpan;
        KNOT(endKnot,basisIndex+order);
        rightTerm=(endKnot-knotParameter)*bsplineBasisEval(basisIndex+1,lastInteriorKnotIndex,order-1,firstInteriorKnotIndex,knotParameter);
        rightTerm*=inverseKnotSpan;
    }
    return leftTerm+rightTerm;
}

/* NON_MATCHING: bsplineEvalPoint2D - Endpoint pointer staging improves strict similarity after a bounded permuter run and three manual trials; saved output/order/point registers remain different, with initial clearing, both clamps and the inclusive weighted loop preserved. */
void bsplineEvalPoint2D(vecFloat2 *controlPoints,s32 controlPointCount,s32 order,vecFloat2 *result,f32 normalizedParameter)
{
    f32 knotParameter,weightedX,weightedY,weight,controlX,controlY;
    vecFloat2 *lastPoint;
    s32 pointIndex;
    s32 savedOrder=order;
    result->x=0.0f;
    result->y=0.0f;
    if (controlPointCount>3) {
        knotParameter=(controlPointCount-2)*normalizedParameter;
        if (normalizedParameter<=0.0f) *result=controlPoints[0];
        else if (normalizedParameter>=1.0f) {
            lastPoint=controlPoints+(controlPointCount-1);
            *result=*lastPoint;
        }
        else {
            weightedX=0.0f;
            weightedY=0.0f;
            for (pointIndex=0;pointIndex<=controlPointCount-1;pointIndex++) {
                weight=bsplineBasisEval(pointIndex,controlPointCount-1,savedOrder,savedOrder,knotParameter);
                controlX=controlPoints[pointIndex].x;
                controlY=controlPoints[pointIndex].y;
                weightedX+=controlX*weight;
                weightedY+=controlY*weight;
            }
            result->x=weightedX;
            result->y=weightedY;
        }
    }
}

/* NON_MATCHING: bsplineEvalScalar - Five index/pointer-loop, endpoint-index, saved-order and product/local-load probes retain different saved registers, endpoint addressing, loop-update scheduling and FMA operand order; the small-count no-write path and both clamps are preserved. */
void bsplineEvalScalar(f32 *controlValues,s32 controlPointCount,s32 order,f32 *result,f32 normalizedParameter)
{
    f32 knotParameter,weightedSum,weight,controlValue;
    s32 pointIndex;
    s32 savedOrder=order;
    if (controlPointCount>3) {
        knotParameter=(controlPointCount-2)*normalizedParameter;
        if (normalizedParameter<=0.0f) *result=controlValues[0];
        else if (normalizedParameter>=1.0f) *result=*(controlValues+(controlPointCount-1));
        else {
            weightedSum=0.0f;
            for (pointIndex=0;pointIndex<=controlPointCount-1;pointIndex++) {
                weight=bsplineBasisEval(pointIndex,controlPointCount-1,savedOrder,savedOrder,knotParameter);
                controlValue=controlValues[pointIndex];
                weightedSum+=controlValue*weight;
            }
            *result=weightedSum;
        }
    }
}
