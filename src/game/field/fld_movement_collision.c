#include "game/field/fld_movement_collision.h"

#pragma dont_inline on

typedef fldMoveActor Work;
typedef fldMoveVector Vec;
typedef fldMoveAngles Angles;
typedef fldMoveCollisionView Collision;
typedef fldMoveSurfaceFilter Filter;
typedef struct fldMoveShipParameters { f32 radius; u32 traversalFlags; u8 unk8[0x18]; } fldMoveShipParameters;
typedef struct fldMoveCharacterParameters { u8 unk0[0x2C]; f32 eyeHeight; u8 unk30[0x74]; } fldMoveCharacterParameters;
extern struct { u8 unk0[6]; s8 shipIndex; u8 unk7[0x119]; } lbl_80310A1C;
extern fldMoveShipParameters lbl_802E1154[];
extern fldMoveCharacterParameters lbl_802E54B0[];
extern struct { u32 aboveObjectId,belowObjectId,wallObjectId; } lbl_8030A3C8;
extern struct { u32 unk0; s32 mapNumber; u8 unk8[0xC]; } lbl_80311AC0;
extern struct { u32 unk0; s32 yawDegenerate; u8 unk8[4]; } lbl_8030EA10;
extern Work *lbl_80347450;
extern u16 lbl_8034740C;
extern s32 lbl_80346E80;
__declspec(section ".sdata2") extern const f32 fldShipAlternateLateralScale[2];
extern void vecRotatedUpOffset(Vec *,Angles *,s32,f32),vecAnglesFromDirection(Angles *,Vec *),vecBackwardUpFromAngles(Vec *,Vec *,Angles *);
extern s32 vecGetRollAroundDirection(Vec *,Vec *),vecGetYawAngle(f32,f32),vecGetPitchAngle(Vec *),angleDiffWrapped16(s32,s32),angleApproachEased(s32,s32,s32,s32),fldPlayerGetCharacterIndex(void);
extern s32 collisionSegmentHitNeighborObjects(Vec *,Vec *,Vec *,Collision *),collisionCastSegment(Vec *,Vec *,Vec *,Collision *),collisionSnapPointToSurface(Vec *,Collision *),collisionSnapPointToObjectSurface(Vec *,Collision *,u16,u16);
extern void collisionContactInit(u16,u16,Collision *),njOuterProduct(Vec *,Vec *,Vec *),vecRotateY(Vec *,Vec *,s32),colliderUpdateWorldShapes(Collision *);
extern f32 njUnitVector(Vec *),njInnerProduct(Vec *,Vec *),fn_80291A5C(f32),njSin(s32),njCos(s32);
extern Collision *colliderFindHitByMaskAndNotify(u16,Collision *);
extern s32 collisionFindSegmentTriangleEdgeHitXZ(Vec *,Vec *,Vec *,Collision *);
extern void fn_80290668(Vec *,Vec *,Vec *,Vec *);
extern void triangleGetEdgeVertices(Collision *,s32,Collision *);
extern f64 __fabs(f64);

#define COPY_FILTER(dst,src) do { (dst).objectKey.word=(src)->objectKey.word; (dst).slotIndex=(src)->slotIndex; (dst).objectIndex=(src)->objectIndex; (dst).options=(src)->options; } while (0)
#define COPY_VEC(dst,src) do { (dst).x=(src).x; (dst).y=(src).y; (dst).z=(src).z; } while (0)
#define CORRECT_POSITION(w,hit,end) do { (w)->position.x+=(hit).x-(end).x; (w)->position.y+=(hit).y-(end).y; (w)->position.z+=(hit).z-(end).z; } while (0)
#define PROBE_START(w,start,dx,dy,dz) do { (start).x=(w)->position.x+dx; (start).y=(w)->position.y+dy; (start).z=(w)->position.z+dz; } while (0)
s32 fldMoveResolveSurfaceObstructions(Work *work,s32 surfaceHeading,Angles *surfaceAngles)
{
    Collision collision; Vec start,end,hit,offset; f32 normalOffsetX,normalOffsetY,normalOffsetZ; s32 hitCount;
    vecRotatedUpOffset(&offset,surfaceAngles,surfaceHeading-0x4000,4.0f);
    normalOffsetX=4.0f*work->up.x; normalOffsetY=4.0f*work->up.y; normalOffsetZ=4.0f*work->up.z;
    hitCount=0; PROBE_START(work,start,normalOffsetX,normalOffsetY,normalOffsetZ); end.x=start.x+offset.x; end.y=start.y+offset.y; end.z=start.z+offset.z;
    COPY_FILTER(collision,work->groundContact);
    if (collisionSegmentHitNeighborObjects(&hit,&start,&end,&collision) && (collision.surfaceFlags&0x4800)==0x4800) {
        hitCount=1; CORRECT_POSITION(work,hit,end); PROBE_START(work,start,normalOffsetX,normalOffsetY,normalOffsetZ);
    }
    end.x=start.x-offset.x; end.y=start.y-offset.y; end.z=start.z-offset.z;
    COPY_FILTER(collision,work->groundContact);
    if (collisionSegmentHitNeighborObjects(&hit,&start,&end,&collision) && (collision.surfaceFlags&0x4800)==0x4800) {
        hitCount++; CORRECT_POSITION(work,hit,end); PROBE_START(work,start,normalOffsetX,normalOffsetY,normalOffsetZ);
    }
    end.x=6.0f*work->backward.x+start.x; end.y=6.0f*work->backward.y+start.y; end.z=6.0f*work->backward.z+start.z;
    COPY_FILTER(collision,work->groundContact);
    if (collisionSegmentHitNeighborObjects(&hit,&start,&end,&collision) && (collision.surfaceFlags&0x4800)==0x4800) { hitCount++; CORRECT_POSITION(work,hit,end); }
    return ((0U-(u32)hitCount)|(u32)hitCount)>>31;
}

#define GROUND_PROBE(index) do { start.x=normalOffsetX+(work->position.x+probeOffsets[index].x); start.y=normalOffsetY+(work->position.y+probeOffsets[index].y); start.z=normalOffsetZ+(work->position.z+probeOffsets[index].z); end.x=start.x-probeSpanX; end.y=start.y-probeSpanY; end.z=start.z-probeSpanZ; COPY_FILTER(collision,work->groundContact); } while (0)
s32 fldMoveAlignToSurface(Work *work,s32 surfaceHeading,Angles *surfaceAngles)
{
    Vec surfacePoints[3],probeOffsets[3]; Collision collision; Vec start,end;
    f32 normalOffsetX,normalOffsetY,normalOffsetZ,probeSpanX,probeSpanY,probeSpanZ;
    vecRotatedUpOffset(&probeOffsets[0],surfaceAngles,surfaceHeading+0x2AAA,6.0f);
    vecRotatedUpOffset(&probeOffsets[1],surfaceAngles,surfaceHeading-0x2AAA,6.0f);
    vecRotatedUpOffset(&probeOffsets[2],surfaceAngles,surfaceHeading+0x8000,6.0f);
    normalOffsetX=4.0f*work->up.x; normalOffsetY=4.0f*work->up.y; normalOffsetZ=4.0f*work->up.z;
    probeSpanX=8.0f*work->up.x; probeSpanY=8.0f*work->up.y; probeSpanZ=8.0f*work->up.z;
    GROUND_PROBE(0); if (collisionCastSegment(&surfacePoints[0],&start,&end,&collision)) {
    GROUND_PROBE(1); if (collisionCastSegment(&surfacePoints[1],&start,&end,&collision)) {
    GROUND_PROBE(2); if (collisionCastSegment(&surfacePoints[2],&start,&end,&collision)) {
    fn_80290668(&surfacePoints[0],&surfacePoints[1],&surfacePoints[2],&work->up); njUnitVector(&work->up);
    PROBE_START(work,start,normalOffsetX,normalOffsetY,normalOffsetZ); end.x=start.x-probeSpanX; end.y=start.y-probeSpanY; end.z=start.z-probeSpanZ;
    return collisionCastSegment(&work->position,&start,&end,work->groundContact);
    } } }
    return 0;
}

#define UPDATE_DIRECTION() do { surfaceHeading=vecGetRollAroundDirection(&work->backward,&work->up); vecAnglesFromDirection(&angles,&work->up); vecRotatedUpOffset(&work->backward,&angles,surfaceHeading,1.0f); } while (0)
s32 fldMoveAlongSurface(Work *work,s32 headingStep,f32 speed)
{
    Angles angles; s32 surfaceHeading,result;
    surfaceHeading=vecGetRollAroundDirection(&work->backward,&work->up); surfaceHeading+=headingStep; vecAnglesFromDirection(&angles,&work->up); vecRotatedUpOffset(&work->backward,&angles,surfaceHeading,1.0f);
    if (speed!=0.0f) { work->position.x=work->backward.x*speed+work->position.x; work->position.y=work->backward.y*speed+work->position.y; work->position.z=work->backward.z*speed+work->position.z; }
    result=fldMoveAlignToSurface(work,surfaceHeading,&angles); UPDATE_DIRECTION();
    if (fldMoveResolveSurfaceObstructions(work,surfaceHeading,&angles)) { result=fldMoveAlignToSurface(work,surfaceHeading,&angles); UPDATE_DIRECTION(); }
    return result;
}

s32 fldShipIsPositionValid(Work *work)
{
    Collision collision; Vec surfacePoint; s32 result;
    COPY_VEC(surfacePoint,work->position); collision.options=4;
    result=fldMoveClampPointToGroundObjects(&surfacePoint,0,&collision);
    if (result) {
        if (fldMoveIsSurfacePointRejected(1,&work->position,&collision,work->position.y)) result=0;
        else { f32 heightDifference=work->position.y-surfacePoint.y,heightLimitScale=0.5f,magnitude=(f32)__fabs(heightDifference),shipRadius=lbl_802E1154[lbl_80310A1C.shipIndex].radius; if (magnitude>shipRadius*heightLimitScale) result=0; else if (colliderFindHitByMaskAndNotify(0x4800,work->bodyCollider)) result=0; }
    }
    return result;
}

s32 fldShipIsBlockingSurfaceHit(s32 hit,Vec *point,Collision *collision,f32 referenceHeight)
{
    if (hit) {
        hit=1;
        if (150.0f>=referenceHeight && (collision->surfaceFlags&0x8000)) {
            switch ((collision->surfaceFlags>>8)&0x7F) {
            case 1: case 3: case 30: hit=0; break;
            case 5: case 7: if (-150.0f<=referenceHeight) hit=0; break;
            }
        }
    } else hit=0;
    return hit;
}

s32 fldShipIsPassableSurfaceHit(s32 hit,Vec *point,Collision *collision,f32 referenceHeight)
{
    s32 result=0;
    if (hit && 150.0f>=referenceHeight && (collision->surfaceFlags&0x8000)) {
        switch ((collision->surfaceFlags>>8)&0x7F) {
        case 1: case 3: case 30: result=1; break;
        case 5: case 7: if (-150.0f<=referenceHeight) result=1; break;
        }
    }
    return result;
}

s32 fldMoveIsSurfacePointRejected(s32 useShipRules,Vec *point,Collision *collision,f32 referenceHeight)
{
    s32 result=0;
    if (!useShipRules) {
        f32 heightDifference;
        if ((collision->surfaceFlags&0x1800)==0x1800) return 1;
        heightDifference=point->y-referenceHeight; if (0.0f>heightDifference) heightDifference=-heightDifference;
        if (8.0f<=heightDifference) result=1;
    } else {
        fldMoveShipParameters *shipParameters=&lbl_802E1154[lbl_80310A1C.shipIndex];
        if (collision->surfaceFlags&0x8000) {
            switch ((collision->surfaceFlags>>8)&0x7F) {
            case 1: case 30: if (!(shipParameters->traversalFlags&1)) result=1; break;
            case 3: if (!(shipParameters->traversalFlags&2)) result=1; else if (150.0f>=point->y) result=1; break;
            case 5: if (!(shipParameters->traversalFlags&4)) result=1; break;
            case 7: if (!(shipParameters->traversalFlags&8)) result=1; break;
            }
        }
        if (lbl_80311AC0.mapNumber==99) {
            if (!(shipParameters->traversalFlags&16) && 150.0f<point->y) result=1;
            if (!(shipParameters->traversalFlags&32) && -150.0f>point->y) result=1;
        }
    }
    return result;
}


/* NON_MATCHING: fldMoveFindFilteredSurfaceEdge - collision-prefix pointer-copy scheduling and callback-result register moves differ */
s32 fldMoveFindFilteredSurfaceEdge(Vec *out,Vec *from,Vec *to,Collision *base,Filter endpointFilter,Filter crossedSurfaceFilter)
{
    Collision collision; Vec samplePoint,edgePoint; f32 dx,dz,stepLength; s32 hit,remainingEdges;
    COPY_FILTER(collision,base); samplePoint.x=to->x; edgePoint.x=to->x; samplePoint.y=to->y; edgePoint.y=to->y; samplePoint.z=to->z; edgePoint.z=to->z;
    hit=collisionSnapPointToSurface(&samplePoint,&collision); if (!endpointFilter(hit,&samplePoint,&collision,from->y)) return 0;
    remainingEdges=5; dx=(to->x-from->x)/5.0f; dz=(to->z-from->z)/5.0f; stepLength=dx*dx+dz*dz;
    if (1.0f<stepLength) { stepLength=fn_80291A5C(stepLength); dx/=stepLength; dz/=stepLength; }
    if (hit) {
        if (collision.objectKey.word==base->objectKey.word) {
            dx=-dx; dz=-dz;
            do {
                s32 edgeIndex=collisionFindSegmentTriangleEdgeHitXZ(&edgePoint,from,to,&collision); triangleGetEdgeVertices(base,edgeIndex,&collision);
                samplePoint.x=edgePoint.x+dx; samplePoint.y=from->y; samplePoint.z=edgePoint.z+dz;
                if (0.0f<=dx*(samplePoint.x-from->x)+dz*(samplePoint.z-from->z)) break;
                COPY_FILTER(collision,base); hit=collisionSnapPointToSurface(&samplePoint,&collision);
                if (crossedSurfaceFilter(hit,&samplePoint,&collision,from->y)) break;
            } while (--remainingEdges>0);
        } else {
            collision.prefix.unk0=base->prefix.unk0; collision.prefix.unkC=base->prefix.unkC; collision.prefix.unk18=base->prefix.unk18; collision.prefix.unk1C=base->prefix.unk1C; collision.prefix.unk20=base->prefix.unk20;
            do {
                s32 edgeIndex=collisionFindSegmentTriangleEdgeHitXZ(&edgePoint,to,from,&collision); triangleGetEdgeVertices(base,edgeIndex,&collision);
                samplePoint.x=edgePoint.x+dx; samplePoint.y=from->y; samplePoint.z=edgePoint.z+dz;
                if (0.0f<=dx*(samplePoint.x-to->x)+dz*(samplePoint.z-to->z)) break;
                COPY_FILTER(collision,base); hit=collisionSnapPointToSurface(&samplePoint,&collision);
                if (endpointFilter(hit,&samplePoint,&collision,from->y)) break;
            } while (--remainingEdges>0);
        }
    } else {
        collision.prefix.unk0=base->prefix.unk0; collision.prefix.unkC=base->prefix.unkC; collision.prefix.unk18=base->prefix.unk18; collision.prefix.unk1C=base->prefix.unk1C; collision.prefix.unk20=base->prefix.unk20;
        do {
            s32 edgeIndex=collisionFindSegmentTriangleEdgeHitXZ(&edgePoint,to,from,&collision); triangleGetEdgeVertices(base,edgeIndex,&collision);
            samplePoint.x=edgePoint.x+dx; samplePoint.y=from->y; samplePoint.z=edgePoint.z+dz;
            if (0.0f<=dx*(samplePoint.x-to->x)+dz*(samplePoint.z-to->z)) break;
            COPY_FILTER(collision,base); hit=collisionSnapPointToSurface(&samplePoint,&collision);
            if (endpointFilter(hit,&samplePoint,&collision,from->y)) break;
        } while (--remainingEdges>0);
    }
    if (remainingEdges!=0) { COPY_VEC(*out,edgePoint); return 1; }
    return 0;
}

s32 fldShipFindBlockingSurfaceEdge(Vec *out,Vec *from,Vec *to,Collision *collision) { return fldMoveFindFilteredSurfaceEdge(out,from,to,collision,fldShipIsBlockingSurfaceHit,fldShipIsPassableSurfaceHit); }
s32 fldShipFindPassableSurfaceEdge(Vec *out,Vec *from,Vec *to,Collision *collision) { return fldMoveFindFilteredSurfaceEdge(out,from,to,collision,fldShipIsPassableSurfaceHit,fldShipIsBlockingSurfaceHit); }

#define PAIR_NEGATIVE(dotReverse,clearChanged) do { firstSideCorrected=0; if (clearChanged) positionChanged=0; start.x=point->x-extent.x; start.y=point->y-extent.y; start.z=point->z-extent.z; end.x=point->x+extent.x; end.y=point->y+extent.y; end.z=point->z+extent.z; if (collisionCastSegment(&hit,&start,&end,&collision)) { delta.x=hit.x-(point->x+axis.x); delta.y=hit.y-(point->y+axis.y); delta.z=hit.z-(point->z+axis.z); if (0.0f>njInnerProduct(&delta,&axis)) { firstSideCorrected=1; positionChanged=1; point->x=hit.x-axis.x; point->y=hit.y-axis.y; point->z=hit.z-axis.z; } } if (!firstSideCorrected && collisionCastSegment(&hit,&end,&start,&collision)) { delta.x=(point->x-axis.x)-hit.x; delta.y=(point->y-axis.y)-hit.y; delta.z=(point->z-axis.z)-hit.z; if (0.0f>njInnerProduct(&delta,dotReverse)) { positionChanged=1; point->x=hit.x+axis.x; point->y=hit.y+axis.y; point->z=hit.z+axis.z; } } } while (0)
#define SCALE_AXIS(v) do { extent.x=(v).x*probeReach; extent.y=(v).y*probeReach; extent.z=(v).z*probeReach; axis.x=(v).x*clearance; axis.y=(v).y*clearance; axis.z=(v).z*clearance; } while (0)
s32 fldShipResolveAxisObstructions(Vec *point,Work *work)
{
    Collision collision; Vec start,end,hit,delta,axis,extent;
    f32 clearance,probeReach; s32 firstSideCorrected,positionChanged;
    if (lbl_8030A3C8.wallObjectId>=0xFFFF) return 0;
    collisionContactInit(0,(u16)lbl_8030A3C8.wallObjectId,&collision);
    vecBackwardUpFromAngles(&work->backward,&work->up,&work->angles);
    njOuterProduct(&work->backward,&work->up,&axis); njUnitVector(&axis);
    clearance=lbl_802E1154[lbl_80310A1C.shipIndex].radius; probeReach=2.0f*clearance+4.0f; clearance+=2.0f;
    extent.x=axis.x*probeReach; extent.y=axis.y*probeReach; extent.z=axis.z*probeReach;
    axis.x*=clearance; axis.y*=clearance; axis.z*=clearance;
    PAIR_NEGATIVE(&axis,1);
    SCALE_AXIS(work->up);
    firstSideCorrected=0; start.x=point->x+extent.x; start.y=point->y+extent.y; start.z=point->z+extent.z;
    end.x=point->x-extent.x; end.y=point->y-extent.y; end.z=point->z-extent.z;
    if (collisionCastSegment(&hit,&start,&end,&collision)) {
        delta.x=(point->x-axis.x)-hit.x; delta.y=(point->y-axis.y)-hit.y; delta.z=(point->z-axis.z)-hit.z;
        if (0.0f>njInnerProduct(&delta,&axis)) { firstSideCorrected=1; positionChanged=1; point->x=hit.x+axis.x; point->y=hit.y+axis.y; point->z=hit.z+axis.z; }
    }
    if (!firstSideCorrected && collisionCastSegment(&hit,&end,&start,&collision)) {
        delta.x=hit.x-(point->x+axis.x); delta.y=hit.y-(point->y+axis.y); delta.z=hit.z-(point->z+axis.z);
        if (0.0f>njInnerProduct(&delta,&axis)) { positionChanged=1; point->x=hit.x-axis.x; point->y=hit.y-axis.y; point->z=hit.z-axis.z; }
    }
    SCALE_AXIS(work->backward);
    PAIR_NEGATIVE(&extent,0);
    return positionChanged;
}

s32 fldShipFindAlternateDestination(Vec *out,Vec *target,Vec *origin,Collision *collision)
{
    Vec delta,candidate; f32 verticalDelta,horizontalDistance,negativeDistance,lateralRadius; s32 travelYaw,result=0,searchAngle,attempt;
    Collision *body; Vec *savedPosition;
    delta.x=target->x-origin->x; delta.y=target->y-origin->y; delta.z=target->z-origin->z;
    verticalDelta=delta.y; travelYaw=vecGetYawAngle(delta.x,delta.z);
    if (lbl_8030EA10.yawDegenerate==0) {
        f32 squaredX=delta.x*delta.x,squaredZ=delta.z*delta.z;
        horizontalDistance=fn_80291A5C(squaredX+squaredZ); negativeDistance=-horizontalDistance; lateralRadius=fldShipAlternateLateralScale[0]*horizontalDistance;
        body=lbl_80347450->bodyCollider; savedPosition=body->prefix.unk18; body->prefix.unk18=&candidate;
        attempt=1; searchAngle=0x400; do {
            f32 heightScale;
            delta.x=lateralRadius*njSin(searchAngle); delta.z=njCos(searchAngle); heightScale=(f32)(f64)delta.z;
            delta.y=heightScale*verticalDelta; delta.z=heightScale*negativeDistance;
            vecRotateY(&delta,&delta,travelYaw);
            candidate.x=delta.x+origin->x; candidate.y=delta.y+origin->y; candidate.z=delta.z+origin->z;
            result=fldShipConstrainDestinationToSurface(&candidate,origin,collision);
            if (result) { colliderUpdateWorldShapes(body); if (!colliderFindHitByMaskAndNotify(0x4800,body)) break; }
            delta.x=lateralRadius*njSin(-searchAngle); delta.z=negativeDistance*njCos(-searchAngle);
            /* [V] The negative-angle branch reuses delta.y after the first rotation. */
            vecRotateY(&delta,&delta,travelYaw);
            candidate.x=delta.x+origin->x; candidate.y=delta.y+origin->y; candidate.z=delta.z+origin->z;
            result=fldShipConstrainDestinationToSurface(&candidate,origin,collision);
            if (result) { colliderUpdateWorldShapes(body); if (!colliderFindHitByMaskAndNotify(0x4800,body)) break; result=0; }
            attempt++; searchAngle+=0x400;
        } while (attempt<16);
        if (result) { COPY_VEC(*out,candidate); }
        body->prefix.unk18=savedPosition;
    }
    return result;
}

s32 fldMoveClampPointToGroundObjects(Vec *point,u16 *flags,Collision *collision)
{
    Collision belowContact; Vec above,below; s32 hitMask,result=1;
    COPY_VEC(above,*point);
    hitMask=collisionSnapPointToObjectSurface(&above,collision,0xFFFF,(u16)lbl_8030A3C8.aboveObjectId)!=0;
    COPY_VEC(below,*point); belowContact.options=4;
    if (collisionSnapPointToObjectSurface(&below,&belowContact,0xFFFF,(u16)lbl_8030A3C8.belowObjectId)) hitMask|=2;
    if (hitMask==3) {
        f64 belowMagnitude=__fabs(below.y-point->y),aboveMagnitude=__fabs(above.y-point->y);
        f32 belowDistance=(f32)belowMagnitude,aboveDistance=(f32)aboveMagnitude;
        if (aboveDistance>belowDistance) hitMask=2; else hitMask=1;
    }
    if (hitMask==1) { if (above.y>point->y) { point->y=above.y; if (flags) *flags=collision->surfaceFlags; } }
    else if (hitMask==2) { if (below.y<point->y) { point->y=below.y; if (flags) *flags=belowContact.surfaceFlags; } }
    else result=0;
    return result;
}

/* NON_MATCHING: fldShipConstrainDestinationToSurface - attempt/angle registers, integer absolute-value lowering and vertical-limit load scheduling differ */
s32 fldShipConstrainDestinationToSurface(Vec *point,Vec *origin,Collision *collision)
{
    Vec originalDelta,adjusted,delta; u16 flags;
    f32 x,y,z,distanceSquaredOrHeightScale,adjustedDistanceSquared;
    s32 adjustedPitch,result,pitch,pitchDifference; register s32 attempts;
    x=point->x; adjusted.x=x; attempts=2; y=point->y; adjusted.y=y; z=point->z; adjusted.z=z;
    do {
        result=fldMoveClampPointToGroundObjects(&adjusted,&flags,collision);
        if (attempts>=2 && adjusted.y!=y) {
            delta.x=adjusted.x-origin->x; delta.y=adjusted.y-origin->y; delta.z=adjusted.z-origin->z;
            adjustedPitch=vecGetPitchAngle(&delta);
            originalDelta.x=x-origin->x; originalDelta.y=y-origin->y; originalDelta.z=z-origin->z;
            if (y!=origin->y) pitch=vecGetPitchAngle(&originalDelta); else pitch=0;
            pitchDifference=angleDiffWrapped16(pitch,adjustedPitch); pitch=pitchDifference; if (pitchDifference<0) pitch=-pitchDifference;
            if (pitch<0xF00) {
                f32 originalSquaredX=originalDelta.x*originalDelta.x,originalSquaredY=originalDelta.y*originalDelta.y,originalSquaredZ=originalDelta.z*originalDelta.z;
                f32 adjustedSquaredX=delta.x*delta.x,adjustedSquaredY=delta.y*delta.y,adjustedSquaredZ=delta.z*delta.z;
                distanceSquaredOrHeightScale=originalSquaredZ+(originalSquaredX+originalSquaredY); adjustedDistanceSquared=adjustedSquaredZ+(adjustedSquaredX+adjustedSquaredY);
                if (adjustedDistanceSquared>distanceSquaredOrHeightScale) {
                    f32 originalDistance=fn_80291A5C(distanceSquaredOrHeightScale),distanceScale=originalDistance/fn_80291A5C(adjustedDistanceSquared);
                    x=delta.x*distanceScale+origin->x; adjusted.x=x;
                    y=delta.y*distanceScale+origin->y; adjusted.y=y;
                    z=delta.z*distanceScale+origin->z; adjusted.z=z; result=0;
                }
                lbl_8034740C=flags;
            } else { result=0; attempts=1; }
        } else attempts=1;
    } while (!result && --attempts>0);
    if (result) {
        delta.x=point->x-origin->x; z=(f32)__fabs(adjusted.y-origin->y); delta.y=point->y-origin->y; delta.z=point->z-origin->z;
        pitch=vecGetPitchAngle(&delta);
        if ((s16)pitch<0) pitch=angleApproachEased(0x4000,-pitch,0x800,1);
        else pitch=angleApproachEased(0x4000,pitch,0x800,1);
        distanceSquaredOrHeightScale=njSin(pitch);
        if (z>distanceSquaredOrHeightScale*lbl_802E1154[lbl_80310A1C.shipIndex].radius || fldMoveIsSurfacePointRejected(1,&adjusted,collision,origin->y)) result=0;
    }
    COPY_VEC(*point,adjusted);
    return result;
}

s32 fldShipResolveDestination(Work *work,Vec *point,Vec *origin)
{
    Vec candidate; Vec *savedPosition; s32 result;
    lbl_8034740C=0; COPY_VEC(candidate,*point);
    result=fldShipConstrainDestinationToSurface(&candidate,origin,work->groundContact);
    if (result) {
        savedPosition=work->bodyCollider->prefix.unk18; work->bodyCollider->prefix.unk18=&candidate;
        colliderUpdateWorldShapes(work->bodyCollider); if (colliderFindHitByMaskAndNotify(0x4800,work->bodyCollider)) result=0;
        work->bodyCollider->prefix.unk18=savedPosition;
    }
    if (!result) result=fldShipFindAlternateDestination(&candidate,point,origin,work->groundContact);
    if (!result) {
        if (point->y!=origin->y) {
            candidate.x=origin->x; candidate.z=origin->z; candidate.y=point->y;
            result=fldShipConstrainDestinationToSurface(&candidate,origin,work->groundContact);
            if (result) { COPY_VEC(*point,candidate); } else { COPY_VEC(*point,*origin); }
        } else { COPY_VEC(*point,*origin); }
    } else { COPY_VEC(*point,candidate); }
    return result;
}

void fldPlayerSetFirstPersonToggleLock(s32 lockValue) { lbl_80346E80=lockValue; }
f32 fldPlayerGetEyeHeight(void) { return lbl_802E54B0[fldPlayerGetCharacterIndex()].eyeHeight; }

__declspec(section ".sdata2") const f32 fldShipAlternateLateralScale[2]={0.4f,0.0f};
