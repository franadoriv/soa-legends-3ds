#include "game/script/scpt_actor_movement.h"

/* [V] Complete reference bodies and assigned data read in 8015F6C0-80165C84.
 * Ground-query output writes require complete0x18/0x24 records, verified in
 * 802241B0/8022436C/8022445C/80224588. [I] Original declarations unknown. */

typedef scptMoveActor Work;
typedef scptMoveContext Context;
typedef scptMoveCommand Command;
typedef scptMoveVector Vec;
typedef scptMoveAngles Angles;
typedef scptMoveMatrix Matrix;
typedef scptMoveWaypoint Point;
typedef scptMoveCurve Curve;
typedef scptMoveMotion Motion;
typedef scptMoveFloorProbe Probe;
typedef struct scptMoveSceneKey { u32 unk0; s32 sceneId; s8 scenePart; } File;
extern File lbl_80311AC0;
extern void attachWorkToTargetNode(Work *),actorSyncColliderTransform(Work *),scptResetActorPartPitchYaw(Work *);
extern Motion *mldFindMotionWithAppends(Work *,s32);
extern void njSetMatrix(Matrix *,Angles *),fn_80291C44(Matrix *),njUnitTransPortion(Matrix *),njCalcVector(Matrix *,Vec *,Vec *);
extern f32 fn_80291A5C(f32);
extern f64 atan2(f64,f64),pow(f64,f64),floor(f64),__fabs(f64);
extern s32 collisionQueryFloorCeilingSamples(u16,scptMoveFloorCeilingSample *,s32),collisionProbeSurfaceHeights(u16,Probe *,s32);
extern s32 collisionSnapPointToSurface(Vec *,scptMoveGroundContact *),collisionSnapPointToObjectSurface(Vec *,scptMoveGroundContact *,u16,u16);
extern void collisionContactInit(u16,u16,scptMoveGroundContact *),vecCalcAnglesToPoint(Vec *,Vec *,Angles *),scptBeginActorTurn(Work *,Angles *,s32,f32 *);
extern s32 calcAngleTurnSteps(Angles *,Angles *),scptStepActorTurn(Work *,f32);
extern s32 scptHasCurrentWaypoint(Work *,Command *),scptStepActorWaypointMove(Work *,Command *),scptStepActorWaypointTurn(Work *,Command *);
extern void pathSetWaypointTargetVelocity(Work *,Command *),actorSetGroundObjectById(Work *,s32);
extern void *memCallocField(s32,u32);
extern s32 curveSampleAtFrame(Curve *,s32,Vec *);
extern void fldWorldToCellLocalPos(Vec *,Vec *),colliderUpdateWorldShapes(scptMoveCollider *);
extern UnkTask *mldLookupTaskById(u16);
extern u32 motionSampleTransformAtFrame(Motion *,Vec *,Angles *,Vec *,f32);
extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),njUnitMatrix(Matrix *);
extern void njTranslate(Matrix *,f32,f32,f32),njRotateXYZ(Matrix *,s32,s32,s32),njCalcPoint(Matrix *,Vec *,Vec *),effMatrixToAnglesYXZ(Matrix *,Angles *),njPopMatrixEx(void);

const Vec scptMoveMotionOrigin={0.0f,0.0f,0.0f};
const Angles scptMoveRotationZero={0,0,0};
const Angles scptMoveEasedRotationZero={0,0,0};
const Vec scptMoveMatrixXAxis={1.0f,0.0f,0.0f};
const struct { Vec vector; f32 unused; } scptMoveMatrixZAxis={{0.0f,0.0f,1.0f},0.0f};

#define UNCHANGED 3.4028234663852886e38f
#define TERRAIN 1.1754943508222875e-38f
#define TO_ANGLE 182.04445f
#define MOTION_START 0x7FFFFFFF
#define MOTION_END 0x7FFFFFFE
#define COPY3(out,in) do { (out).x=(in).x; (out).y=(in).y; (out).z=(in).z; } while(0)
#define SAVE_POSE(child) do { COPY3((child)->targetPosition,(child)->position); COPY3((child)->targetRotation,(child)->rotation); } while(0)
#define SAVE_PATH(child) COPY3((child)->previousPathPosition,(child)->position)
#define STOP_MOTION(child) do { \
    (child)->previousMotion=(child)->motion; (child)->previousMotionFrame=(child)->motionFrame; (child)->motion=0; \
    (child)->motionFrame=0.0f; (child)->motionSpeed=0.0f; (child)->motionBlendComplete=1; (child)->motionWrapped=1; \
} while(0)
#define SET_SECONDARY(child,id) do { \
    s32 secondaryId=(id); \
    if(secondaryId==MOTION_START) { (child)->previousSecondaryMotion=(child)->secondaryMotion; (child)->secondaryMotion=0; } \
    else { Motion *next=mldFindMotionWithAppends(child,secondaryId); if(next!=(child)->secondaryMotion) { (child)->previousSecondaryMotion=(child)->secondaryMotion; (child)->secondaryMotion=next; } } \
} while(0)
#define SET_POINT_MOTION(child,point) do { \
    f32 rate=(point)->motionRateDivisor; u32 motionId; \
    if(UNCHANGED==rate) rate=1.0f; \
    if(0.0f!=rate) rate=1.0f/rate; \
    motionId=(point)->motionId; \
    if(motionId==(u32)-1) { STOP_MOTION(child); } \
    else if(motionId==MOTION_START) motionSetById(255,child,rate); \
    else motionSetById(motionId,child,rate); \
    SET_SECONDARY(child,(point)->secondaryMotionOrEasing); \
} while(0)
#define SET_GROUND(child,point) do { u32 ground=(point)->groundSelector; if(ground!=MOTION_START && ground!=(u32)-1) actorSetGroundObjectById(child,ground); } while(0)
#define APPLY_FRAME(child,id) do { \
    s32 frameId=(id); \
    if(frameId==MOTION_START) (child)->motionFrame=0.0f; \
    else if(frameId==MOTION_END) (child)->motionFrame=(f32)(child)->motion->frameCount-1.0f; \
} while(0)
#define GROUND_QUERY(child,savedY) do { \
    if((child)->groundContact!=0) { if(collisionSnapPointToSurface(&(child)->position,(child)->groundContact)==0) (child)->position.y=(savedY); } \
    else { Probe probe; COPY3(probe.position,(child)->position); \
        if(collisionProbeSurfaceHeights(65535,&probe,1)!=0) { if(probe.valid!=0) (child)->position.y=probe.height; else (child)->position.y=(savedY); } \
    } \
} while(0)
#define GROUND_WITH_ID(child,savedY) do { \
    s32 ground=snapPositionToGround(&(child)->position); \
    if((child)->groundContact!=0) { if(collisionSnapPointToObjectSurface(&(child)->position,(child)->groundContact,65535,(u16)ground)==0) (child)->position.y=(savedY); } \
    else { Probe probe; COPY3(probe.position,(child)->position); \
        if(collisionProbeSurfaceHeights(65535,&probe,1)!=0) { if(probe.valid!=0) (child)->position.y=probe.height; else (child)->position.y=(savedY); } \
    } \
} while(0)

#pragma dont_inline on

void actorAttachToTargetNode(Work *work,u32 id,u32 flags,Vec *offset,Angles *rotation)
{
    Context *context=work->scriptContext;
    if(context!=0) {
        context->attachmentState=1; work->attachmentMode=1; context->attachmentTarget=id; context->attachmentNodeFlags=flags;
        if(offset!=0) COPY3(context->attachmentPosition,*offset);
        else { context->attachmentPosition.z=0.0f; context->attachmentPosition.y=0.0f; context->attachmentPosition.x=0.0f; }
        if(rotation!=0) COPY3(context->attachmentRotation,*rotation);
        else { context->attachmentRotation.z=0; context->attachmentRotation.y=0; context->attachmentRotation.x=0; }
        attachWorkToTargetNode(work);
    }
}

s32 actorIsAttachmentActive(Work *work)
{
    Context *context=work->scriptContext; s32 result;
    if(context==0) return 0;
    result=0;
    if(context->attachmentState==1 || context->attachmentState==3) result=1;
    return result!=0;
}

void actorMatrixToAnglesXYZ(Angles *sourceMatrix,Angles *out)
{
    Matrix matrix; Vec xAxis=scptMoveMatrixXAxis,zAxis=scptMoveMatrixZAxis.vector,rotated,transformedXAxis,transformedZAxis;
    f32 x,y,z,length;
    if(sourceMatrix!=0) njSetMatrix(&matrix,sourceMatrix); else fn_80291C44(&matrix);
    njUnitTransPortion(&matrix); njCalcVector(&matrix,&xAxis,&transformedXAxis); njCalcVector(&matrix,&zAxis,&transformedZAxis);
    x=transformedXAxis.x; y=transformedXAxis.y; z=transformedXAxis.z; length=fn_80291A5C(x*x+y*y);
    if(0.0f==x && 0.0f==y) out->z=0;
    else out->z=-(s32)(10430.381f*(f32)atan2(y,x));
    rotateVectorXYZ(&transformedXAxis,&rotated,0,0,out->z); COPY3(transformedXAxis,rotated);
    rotateVectorXYZ(&transformedZAxis,&rotated,0,0,out->z); COPY3(transformedZAxis,rotated);
    if(0.0f==z && 0.0f==length) out->y=0;
    else out->y=10430.381f*(f32)atan2(z,length);
    rotateVectorXYZ(&transformedXAxis,&rotated,0,out->y,0); COPY3(transformedXAxis,rotated);
    rotateVectorXYZ(&transformedZAxis,&rotated,0,out->y,0); COPY3(transformedZAxis,rotated);
    if(0.0f==transformedZAxis.y && 0.0f==transformedZAxis.z) out->x=0;
    else out->x=10430.381f*(f32)atan2(transformedZAxis.y,transformedZAxis.z);
    rotateVectorXYZ(&transformedXAxis,&rotated,out->x,0,0); COPY3(transformedXAxis,rotated);
    rotateVectorXYZ(&transformedZAxis,&rotated,out->x,0,0); COPY3(transformedZAxis,rotated);
    out->x*=-1; out->y*=-1; out->z*=-1;
}

s32 snapPositionToGround(Vec *position)
{
    scptMoveFloorCeilingSample probe; f32 height; u32 id=-1;
    COPY3(probe.position,*position); probe.position.y+=1.0f;
    if(collisionQueryFloorCeilingSamples(65535,&probe,1)==1) {
        if(probe.floorValid!=0) { id=probe.floorObjectId; height=probe.floorHeight; }
        else if(probe.ceilingValid!=0) { id=probe.ceilingObjectId; height=probe.ceilingHeight; }
    }
    if(id!=(u32)-1) position->y=height;
    return id;
}

void actorSetSecondaryMotionById(s32 id,Work *work)
{
    Motion *motion=mldFindMotionWithAppends(work,id);
    if(motion!=work->secondaryMotion) { work->previousSecondaryMotion=work->secondaryMotion; work->secondaryMotion=motion; }
}

#define MOTION_BODY(sameCheck,hasBlend) do { \
    f32 oldSpeed; \
    if(motion==0) { work->previousMotion=work->motion; work->motion=0; work->motionSpeed=0.0f; work->motionBlendComplete=1; work->motionWrapped=1; return 0; } \
    oldSpeed=work->motionSpeed; work->motionWrapped=0; work->motionSpeed=speed; \
    work->previousMotion=work->motion; work->motion=motion; work->previousMotionFrame=work->motionFrame; work->motionFrame=0.0f; work->motionBlend=0.0f; \
    if(!(hasBlend)) work->motionBlendStep=0.2f; \
    if(0.0f!=oldSpeed && 0.0f!=work->previousMotionFrame) work->motionBlendComplete=0; \
    else if(work->previousMotion!=0 && (!(sameCheck) || motion!=work->previousMotion)) work->motionBlendComplete=0; \
    else work->motionBlendComplete=1; \
    if(0.0f>speed) work->motionFrame=(f32)work->motion->frameCount-1.0f; \
    if(hasBlend) { if(0.0f!=blend) work->motionBlendStep=1.0f/blend; else { work->motionBlendStep=0.2f; work->motionBlendComplete=1; } } \
    return 1; \
} while(0)

s32 actorRestartMotionWithBlend(Motion *motion,Work *work,f32 speed,f32 blend) { MOTION_BODY(0,1); }
s32 actorRestartMotionByIdWithBlend(s32 id,Work *work,f32 speed,f32 blend) { Motion *motion=mldFindMotionWithAppends(work,id); MOTION_BODY(0,1); }
s32 actorRestartMotionById(s32 id,Work *work,f32 speed) { f32 blend; Motion *motion=mldFindMotionWithAppends(work,id); MOTION_BODY(1,0); }
s32 motionSetById(s32 id,Work *work,f32 speed)
{
    f32 oldSpeed; Motion *motion=mldFindMotionWithAppends(work,id);
    if(motion==0) { work->previousMotion=work->motion; work->motion=0; work->motionSpeed=0.0f; work->motionBlendComplete=1; work->motionWrapped=1; return 0; }
    oldSpeed=work->motionSpeed; work->motionWrapped=0; work->motionSpeed=speed;
    if(motion==work->motion) return 1;
    work->previousMotion=work->motion; work->motion=motion; work->previousMotionFrame=work->motionFrame;
    work->motionFrame=0.0f; work->motionBlend=0.0f; work->motionBlendStep=0.2f;
    if(0.0f!=oldSpeed && 0.0f!=work->previousMotionFrame) work->motionBlendComplete=0;
    else if(work->previousMotion!=0 && motion!=work->previousMotion) work->motionBlendComplete=0;
    else work->motionBlendComplete=1;
    if(0.0f>speed) work->motionFrame=(f32)work->motion->frameCount-1.0f;
    return 1;
}

void actorCopyTransformState(Work *out,Work *in)
{
    COPY3(out->position,in->position); COPY3(out->rotation,in->rotation); COPY3(out->scale,in->scale);
    COPY3(out->targetPosition,in->targetPosition); COPY3(out->targetRotation,in->targetRotation); COPY3(out->targetScale,in->targetScale);
    COPY3(out->attachmentPosition,in->attachmentPosition); COPY3(out->attachmentRotation,in->attachmentRotation); out->attachmentMode=in->attachmentMode;
}

void actorDetachFromTargetNode(Work *work)
{
    if(work!=0) {
        Context *context=work->scriptContext; Work *owner=context->task->unk24;
        if(context->attachmentState==3) {
            context->attachmentState=2; attachWorkToTargetNode(owner); context->attachmentState=0; work->attachmentMode=0;
            work->attachmentPosition.x=0.0f; work->attachmentPosition.y=0.0f; work->attachmentPosition.z=0.0f;
            work->attachmentRotation.x=0; work->attachmentRotation.y=0; work->attachmentRotation.z=0;
        }
    }
}

void scptPrepareActorWaypointTurn(Work *work,Command *command)
{
    Vec target; Context *context=work->scriptContext; Work *child=context->actor;
    Point *point=&command->param1.points[context->pathFrameOrPoint]; f32 rate,length; s32 turn;
    if(work!=0) {
        rate=UNCHANGED==point->motionRateDivisor?1.0f:point->motionRateDivisor; if(0.0f!=rate) rate=1.0f/rate;
        if(point->motionId==MOTION_START) motionSetById(255,child,rate); else motionSetById(point->motionId,child,rate);
        SET_SECONDARY(child,point->secondaryMotionOrEasing);
        if(scptHasCurrentWaypoint(child,command)==0) { scptBeginActorTurn(child,&child->rotation,1,&context->savedMotionSpeed); }
        else {
            COPY3(target,point->position); if(TERRAIN==target.y) target.y=child->position.y;
            vecCalcAnglesToPoint(&child->position,&target,&child->targetRotation);
            if(lbl_80311AC0.sceneId!=28 || lbl_80311AC0.scenePart!=98) {
                child->targetRotation.x=child->rotation.x; child->targetRotation.z=child->rotation.z; child->rotationStep.z=0; child->rotationStep.x=0;
            }
            length=fn_80291A5C(point->speedOrDuration); turn=calcAngleTurnSteps(&child->rotation,&child->targetRotation);
            { f32 scaled=(f32)turn/length; turn=scaled; } scptBeginActorTurn(child,&child->targetRotation,turn,&context->savedMotionSpeed);
        }
    }
}

s32 curveSampleEasedAtFrame(Curve *curve,Vec *out,s32 easing,f32 frame)
{
    u32 i;
    if(frame<0.0f) return -1;
    if(curve==0) return -1;
    for(i=0;i<curve->pointCount-1;i++) { if(frame<=(f32)curve->segmentFrames[i]) break; frame-=(f32)curve->segmentFrames[i]; }
    if(i>=curve->pointCount-1) return -1;
    frame=easingGetRatio(easing,frame,(f32)curve->segmentFrames[i]);
    bezierEvalCubicVec3(curve->points[i],curve->handles[2*i],curve->handles[2*i+1],curve->points[i+1],out,frame,(f32)curve->segmentFrames[i]);
    return i;
}

/* NON_MATCHING: scptResolveWaypointGroundHeights - inherited-height branches and saved collision/loop registers differ after cursor and signedness probes */
void scptResolveWaypointGroundHeights(s32 count,Point *points,Work *work)
{
    u32 previous; u16 savedId,extra; s32 i,hadCollision=0; Vec position; Probe probe;
    for(i=0;i<count;i++,points++) {
        if(points->groundSelector==MOTION_START) {
            if(i==0) { if(work->groundContact!=0) points->groundSelector=work->groundContact->objectIndex; else points->groundSelector=0; }
            else points->groundSelector=points[-1].groundSelector;
        }
        if(TERRAIN!=points->position.y) continue;
        if((s32)points->groundSelector==-1) { if(i==0) points->position.y=work->position.y; else points->position.y=points[-1].position.y; continue; }
        if(work->groundContact!=0) { savedId=work->groundContact->objectId; hadCollision=1; previous=work->groundContact->slotId; }
        else previous=65535;
        position.x=points->position.x; position.y=work->position.y; position.z=points->position.z;
        if(work->groundContact!=0) {
            extra=work->groundContact->options; collisionContactInit(65535,(u16)points->groundSelector,work->groundContact);
            if(collisionSnapPointToObjectSurface(&position,work->groundContact,65535,(u16)points->groundSelector)==0) position.y=work->position.y;
            work->groundContact->options=extra;
        } else {
            COPY3(probe.position,position);
            if(collisionProbeSurfaceHeights(65535,&probe,1)!=0) { if(probe.valid!=0) position.y=probe.height; else position.y=work->position.y; }
        }
        points->position.y=position.y; position.x=work->position.x; position.z=work->position.z;
        if((previous!=65535 || hadCollision!=0) && work->groundContact!=0) collisionSnapPointToObjectSurface(&position,work->groundContact,65535,savedId);
        else work->position.y=position.y;
    }
}

Curve *curveCreateFromTimedPoints(s32 count,Point *points,Vec *start)
{
    Curve *curve; u32 i;
    if(count<=0) return 0;
    curve=memCallocField(1,0x1C); if(curve==0) return 0;
    curve->pointCount=count+1;
    curve->points=memCallocField(1,curve->pointCount*4); curve->handles=memCallocField(1,curve->pointCount*8); curve->segmentFrames=memCallocField(1,curve->pointCount*4);
    curve->points[0]=memCallocField(1,12); COPY3(*curve->points[0],*start);
    for(i=0;i<curve->pointCount-1;i++) {
        curve->points[i+1]=memCallocField(1,12); curve->handles[2*i]=memCallocField(1,12); curve->handles[2*i+1]=memCallocField(1,12);
        curve->segmentFrames[i]=points[i].speedOrDuration;
        curve->points[i+1]->x=points[i].position.x; curve->points[i+1]->z=points[i].position.z; curve->points[i+1]->y=points[i].position.y;
    }
    curveComputeSegmentControlPoints(curve->pointCount,curve->points,curve->handles);
    return curve;
}

s32 scptCmdSetControlledActorPose(Work *work,Command *command)
{
    Work *child=work->scriptContext->actor;
    if(UNCHANGED!=command->param0.f) child->position.x=command->param0.f;
    if(UNCHANGED!=command->param1.f) child->position.y=command->param1.f;
    if(UNCHANGED!=command->param2.f) child->position.z=command->param2.f;
    if(UNCHANGED!=command->param3.f) child->rotation.x=TO_ANGLE*command->param3.f;
    if(UNCHANGED!=command->param4.f) child->rotation.y=TO_ANGLE*command->param4.f;
    if(UNCHANGED!=command->param5.f) child->rotation.z=TO_ANGLE*command->param5.f;
    actorSyncColliderTransform(child); fldWorldToCellLocalPos(&child->position,&child->targetPosition); return 0;
}

#define ACTIVE(context,result) do { \
    if((context)==0) (result)=0; \
    else { (result)=0; if((context)->attachmentState==1 || (context)->attachmentState==3) (result)=1; (result)=((result)!=0); } \
} while(0)
#define FINAL_POSITION(child,command) do { \
    (child)->position.x=(command)->param1.points[(command)->param0.u-1].position.x; \
    if(TERRAIN!=(command)->param1.points[(command)->param0.u-1].position.y) (child)->position.y=(command)->param1.points[(command)->param0.u-1].position.y; \
    (child)->position.z=(command)->param1.points[(command)->param0.u-1].position.z; \
} while(0)
#define FINAL_ROTATION(child,command) do { \
    if(UNCHANGED!=(command)->param1.points[(command)->param0.u-1].rotationDegrees.x) (child)->rotation.x=TO_ANGLE*(command)->param1.points[(command)->param0.u-1].rotationDegrees.x; \
    if(UNCHANGED!=(command)->param1.points[(command)->param0.u-1].rotationDegrees.y) (child)->rotation.y=TO_ANGLE*(command)->param1.points[(command)->param0.u-1].rotationDegrees.y; \
    if(UNCHANGED!=(command)->param1.points[(command)->param0.u-1].rotationDegrees.z) (child)->rotation.z=TO_ANGLE*(command)->param1.points[(command)->param0.u-1].rotationDegrees.z; \
} while(0)
#define ANGLE_INCREMENT(out,value,previous,duration) do { \
    if(UNCHANGED!=(value)) { s32 difference=(s32)(TO_ANGLE*(value))-(previous); \
        if(difference>32768) difference-=65536; else if(-difference>32768) difference+=65536; \
        (out)=difference/(duration); \
    } \
} while(0)
#define ORIENT_PATH_BODY(query,initial) do { \
    s32 duration,segment,active; Work *child; Context *context=work->scriptContext; \
    f32 savedY; Angles increments; \
    child=context->actor; ACTIVE(context,active); if(active) return 0; \
    switch(child->commandPhase) { \
    case 0: \
        context->pathSegment=0; context->pathFrameOrPoint=0; SAVE_PATH(child); COPY3(child->savedRotation,child->rotation); \
        child->savedRotation.x=(u16)child->savedRotation.x; child->savedRotation.y=(u16)child->savedRotation.y; child->savedRotation.z=(u16)child->savedRotation.z; \
        actorSyncColliderTransform(child); child->commandPhase=1; \
    case 1: \
        savedY=child->position.y; SAVE_POSE(child); segment=(query); \
        if(segment==-1) { \
            FINAL_POSITION(child,command); FINAL_ROTATION(child,command); \
            if(TERRAIN==command->param1.points[command->param0.u-1].position.y) { GROUND_WITH_ID(child,savedY); } \
            actorSyncColliderTransform(child); actorCopyTransformState(work,child); return 0; \
        } \
        if(segment!=context->pathSegment) context->pathSegment=segment; \
        if(TERRAIN==command->param1.points[segment].position.y) { GROUND_WITH_ID(child,savedY); } \
        increments=(initial); duration=command->param1.points[segment].speedOrDuration; if(duration==0) duration=1; \
        if(segment==0) { \
            ANGLE_INCREMENT(increments.x,command->param1.points[segment].rotationDegrees.x,child->savedRotation.x,duration); \
            ANGLE_INCREMENT(increments.y,command->param1.points[segment].rotationDegrees.y,child->savedRotation.y,duration); \
            ANGLE_INCREMENT(increments.z,command->param1.points[segment].rotationDegrees.z,child->savedRotation.z,duration); \
            child->rotation.x+=increments.x; child->rotation.y+=increments.y; child->rotation.z+=increments.z; \
        } else { \
            ANGLE_INCREMENT(increments.x,command->param1.points[segment].rotationDegrees.x,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.x),duration); \
            ANGLE_INCREMENT(increments.y,command->param1.points[segment].rotationDegrees.y,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.y),duration); \
            ANGLE_INCREMENT(increments.z,command->param1.points[segment].rotationDegrees.z,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.z),duration); \
            child->rotation.x+=increments.x; child->rotation.y+=increments.y; child->rotation.z+=increments.z; \
        } \
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child); \
    } \
    actorCopyTransformState(work,child); return 1; \
} while(0)

/* NON_MATCHING: scptCmdMoveActorEasedCurveWithRotation - signed frame conversion and segment-index scratch registers differ after bounded permuter and three manual probes */
s32 scptCmdMoveActorEasedCurveWithRotation(Work *work,Command *command)
{
    s32 duration,segment,active; Work *child; Context *context=work->scriptContext;
    f32 savedY; Angles increments;
    child=context->actor;
    if(work->scriptContext==0) active=0;
    else { active=0; if(context->attachmentState==1 || context->attachmentState==3) active=1; active=(active!=0); }
    if(active) return 0;
    switch(child->commandPhase) {
    case 0:
        context->pathSegment=0; context->pathFrameOrPoint=0; SAVE_PATH(child); COPY3(child->savedRotation,child->rotation);
        child->savedRotation.x=(u16)child->savedRotation.x; child->savedRotation.y=(u16)child->savedRotation.y; child->savedRotation.z=(u16)child->savedRotation.z;
        actorSyncColliderTransform(child); child->commandPhase=1;
    case 1:
        savedY=child->position.y; SAVE_POSE(child); segment=curveSampleEasedAtFrame(command->param2.curve,&child->position,command->param1.points[context->pathSegment].secondaryMotionOrEasing,(f32)context->pathFrameOrPoint);
        if(segment==-1) {
            FINAL_POSITION(child,command); FINAL_ROTATION(child,command);
            if(TERRAIN==command->param1.points[command->param0.u-1].position.y) { GROUND_WITH_ID(child,savedY); }
            actorSyncColliderTransform(child); actorCopyTransformState(work,child); return 0;
        }
        if(segment!=context->pathSegment) context->pathSegment=segment;
        if(TERRAIN==command->param1.points[segment].position.y) { GROUND_WITH_ID(child,savedY); }
        increments=scptMoveEasedRotationZero; duration=command->param1.points[segment].speedOrDuration; if(duration==0) duration=1;
        if(segment==0) {
            ANGLE_INCREMENT(increments.x,command->param1.points[segment].rotationDegrees.x,child->savedRotation.x,duration);
            ANGLE_INCREMENT(increments.y,command->param1.points[segment].rotationDegrees.y,child->savedRotation.y,duration);
            ANGLE_INCREMENT(increments.z,command->param1.points[segment].rotationDegrees.z,child->savedRotation.z,duration);
            child->rotation.x+=increments.x; child->rotation.y+=increments.y; child->rotation.z+=increments.z;
        } else {
            ANGLE_INCREMENT(increments.x,command->param1.points[segment].rotationDegrees.x,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.x),duration);
            ANGLE_INCREMENT(increments.y,command->param1.points[segment].rotationDegrees.y,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.y),duration);
            ANGLE_INCREMENT(increments.z,command->param1.points[segment].rotationDegrees.z,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.z),duration);
            child->rotation.x+=increments.x; child->rotation.y+=increments.y; child->rotation.z+=increments.z;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child);
    }
    actorCopyTransformState(work,child); return 1;
}

/* [V] End-marker writes are deferred to the following update. The positive
 * endpoint tolerance and negative zero case are deliberately different. */
#define CHECK_ANIMATION(child,id,positiveEnd,negativeEnd) do { \
    if(0.0f<(child)->motionSpeed) { \
        if((child)->motionFrame>=(f32)(child)->motion->frameCount-1.001f) { positiveEnd; } \
        else if((child)->motionFrame+(child)->motionSpeed>(f32)(child)->motion->frameCount-1.0f) (id)=MOTION_END; \
    } else { \
        if((child)->motionFrame<(f32)__fabs((child)->motionSpeed)) { \
            if(0.0f!=(child)->motionFrame) (id)=MOTION_START; else { negativeEnd; } \
        } else if((child)->motionFrame+(child)->motionSpeed<0.0f) (id)=MOTION_START; \
    } \
} while(0)
#define ANIMATION_RETURN(child,id) CHECK_ANIMATION(child,id, \
    (child)->motionSpeed=0.0f; (child)->motionFrame=(f32)(child)->motion->frameCount-1.0f; return 0, \
    (child)->motionSpeed=0.0f; (child)->motionFrame=0.0f; return 0)

s32 scptCmdPlayActorMotionWithEasing(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *child=context->actor; f32 rate; u32 motionId;
    switch(child->commandPhase) {
    case 0:
        motionId=command->param0.u; child->commandMotionId=motionId; rate=command->param2.f;
        if(UNCHANGED==rate) rate=1.0f; if(0.0f==rate) return 0; rate=1.0f/rate;
        if(motionId==(u32)-1) { STOP_MOTION(child); return 0; }
        if(actorRestartMotionByIdWithBlend(child->commandMotionId,child,rate,command->param3.f)==0) return 0;
        child->motionBlendStep=0.0f; SET_SECONDARY(child,command->param1.s);
        if((u16)command->param4.u==1) { context->defaultMotion=child->motion; child->defaultMotionId=child->commandMotionId; return 0; }
        child->blendElapsedFrames=0.0f; child->commandPhase=1;
    case 1:
        child->motionBlend=easingGetRatio(command->param4.u>>16,child->blendElapsedFrames,command->param3.f);
        child->blendElapsedFrames+=1.0f;
        if(!(child->motionBlend>=1.0f)) break;
        child->motionBlendComplete=1; child->motionBlend=0.0f; child->commandPhase=2;
    case 2:
        APPLY_FRAME(child,command->param0.s); ANIMATION_RETURN(child,command->param0.s);
        break;
    }
    return 1;
}

s32 scptCmdMoveActorWithRotation(Work *work,Command *command)
{
    s32 duration,segment,active; Work *child; Context *context=work->scriptContext;
    f32 savedY; Angles increments;
    child=context->actor;
    if(work->scriptContext==0) active=0;
    else { active=0; if(context->attachmentState==1 || context->attachmentState==3) active=1; active=(active!=0); }
    if(active) return 0;
    switch(child->commandPhase) {
    case 0:
        context->pathSegment=0; context->pathFrameOrPoint=0; SAVE_PATH(child); COPY3(child->savedRotation,child->rotation);
        child->savedRotation.x=(u16)child->savedRotation.x; child->savedRotation.y=(u16)child->savedRotation.y; child->savedRotation.z=(u16)child->savedRotation.z;
        actorSyncColliderTransform(child); child->commandPhase=1;
    case 1:
        savedY=child->position.y; SAVE_POSE(child); segment=curveSampleAtFrame(command->param2.curve,context->pathFrameOrPoint,&child->position);
        if(segment==-1) {
            FINAL_POSITION(child,command); FINAL_ROTATION(child,command);
            if(TERRAIN==command->param1.points[command->param0.u-1].position.y) { GROUND_WITH_ID(child,savedY); }
            actorSyncColliderTransform(child); actorCopyTransformState(work,child); return 0;
        }
        if(segment!=context->pathSegment) context->pathSegment=segment;
        if(TERRAIN==command->param1.points[segment].position.y) { GROUND_WITH_ID(child,savedY); }
        increments=scptMoveRotationZero; duration=command->param1.points[segment].speedOrDuration; if(duration==0) duration=1;
        if(segment==0) {
            ANGLE_INCREMENT(increments.x,command->param1.points[segment].rotationDegrees.x,child->savedRotation.x,duration);
            ANGLE_INCREMENT(increments.y,command->param1.points[segment].rotationDegrees.y,child->savedRotation.y,duration);
            ANGLE_INCREMENT(increments.z,command->param1.points[segment].rotationDegrees.z,child->savedRotation.z,duration);
            child->rotation.x+=increments.x; child->rotation.y+=increments.y; child->rotation.z+=increments.z;
        } else {
            ANGLE_INCREMENT(increments.x,command->param1.points[segment].rotationDegrees.x,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.x),duration);
            ANGLE_INCREMENT(increments.y,command->param1.points[segment].rotationDegrees.y,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.y),duration);
            ANGLE_INCREMENT(increments.z,command->param1.points[segment].rotationDegrees.z,(s32)(TO_ANGLE*command->param1.points[segment-1].rotationDegrees.z),duration);
            child->rotation.x+=increments.x; child->rotation.y+=increments.y; child->rotation.z+=increments.z;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child);
    }
    actorCopyTransformState(work,child); return 1;
}

s32 scptCmdPlayActorMotionWithBlend(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *child=context->actor; f32 rate; u32 motionId;
    switch(child->commandPhase) {
    case 0:
        motionId=command->param0.u; child->commandMotionId=motionId; rate=command->param2.f;
        if(UNCHANGED==rate) rate=1.0f; if(0.0f==rate) return 0; rate=1.0f/rate;
        if(motionId==(u32)-1) { STOP_MOTION(child); return 0; }
        if(actorRestartMotionByIdWithBlend(child->commandMotionId,child,rate,command->param3.f)==0) return 0;
        SET_SECONDARY(child,command->param1.s);
        if(command->param4.u==1) { context->defaultMotion=child->motion; child->defaultMotionId=child->commandMotionId; return 0; }
        child->commandPhase=1;
    case 1:
        if(child->motionBlendComplete!=1 && 0.0f!=child->motionBlendStep) break;
        child->commandPhase=2;
    case 2:
        APPLY_FRAME(child,command->param0.s); ANIMATION_RETURN(child,command->param0.s);
        break;
    }
    return 1;
}

s32 scptCmdDetachActorFromTarget(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *child=context->actor; s32 active;
    ACTIVE(context,active); if(!active) return 0;
    if(context->attachmentTarget==command->targetId) {
        if(context->attachmentState!=3) return 0;
        context->attachmentState=2; attachWorkToTargetNode(work); context->attachmentState=0; child->attachmentMode=0;
        child->attachmentPosition.x=0.0f; child->attachmentPosition.y=0.0f; child->attachmentPosition.z=0.0f;
        child->attachmentRotation.x=0; child->attachmentRotation.y=0; child->attachmentRotation.z=0;
    }
    return 0;
}

s32 scptCmdAttachActorToTarget(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *child=context->actor; f32 value;
    if(command->targetId!=65535 && mldLookupTaskById(command->targetId)==0) return 0;
    context->attachmentState=1; context->attachmentTarget=0; context->attachmentTarget|=command->targetId; context->attachmentNodeFlags=command->param0.u;
    value=command->param1.f; if(UNCHANGED==value) value=0.0f; context->attachmentPosition.x=value;
    value=command->param2.f; if(UNCHANGED==value) value=0.0f; context->attachmentPosition.y=value;
    value=command->param3.f; if(UNCHANGED==value) value=0.0f; context->attachmentPosition.z=value;
    value=UNCHANGED==command->param4.f?0.0f:(f32)(s32)(TO_ANGLE*command->param4.f); context->attachmentRotation.x=value;
    value=UNCHANGED==command->param5.f?0.0f:(f32)(s32)(TO_ANGLE*command->param5.f); context->attachmentRotation.y=value;
    value=UNCHANGED==command->param6.f?0.0f:(f32)(s32)(TO_ANGLE*command->param6.f); context->attachmentRotation.z=value;
    child->attachmentMode=1; attachWorkToTargetNode(work); return 0;
}

/* NON_MATCHING: scptCmdJumpActor - merged jump-state branches, owner registers and pow temporaries differ after ID, boolean and staging probes */
s32 scptCmdJumpActor(Work *work,Command *command)
{
    Work *child; Context *context=work->scriptContext; s32 ground,active,unspecifiedY;
    Angles direction; Vec position; f32 duration,height,a,b,t;
    child=context->actor;
    ACTIVE(context,active); if(active) return 0;
    SAVE_POSE(child);
    switch(child->commandPhase) {
    case 0:
        scptResetActorPartPitchYaw(work);
        if(UNCHANGED==command->param7.jump->start.position.x) command->param7.jump->start.position.x=child->position.x;
        else child->position.x=command->param7.jump->start.position.x;
        if(UNCHANGED==command->param7.jump->start.position.z) command->param7.jump->start.position.z=child->position.z;
        else child->position.z=command->param7.jump->start.position.z;
        if(UNCHANGED==command->param7.jump->start.position.y) command->param7.jump->start.position.y=child->position.y;
        else child->position.y=command->param7.jump->start.position.y;
        if(TERRAIN==command->param7.jump->start.position.y &&
           (command->param7.jump->start.groundSelector==(u32)-1 || command->param7.jump->start.groundSelector==MOTION_START)) child->position.y=command->param7.jump->start.position.y;
        ground=command->param7.jump->start.groundSelector;
        if(ground!=-1) {
            if(ground>=MOTION_START) {
                command->param7.jump->start.groundSelector=snapPositionToGround(&child->position);
                if(child->groundContact!=0) collisionSnapPointToObjectSurface(&child->position,child->groundContact,65535,(u16)command->param7.jump->start.groundSelector);
            } else if(child->groundContact!=0) collisionSnapPointToObjectSurface(&child->position,child->groundContact,65535,(u16)ground);
        }
        COPY3(command->param6.points->position,command->param7.jump->end.position);
        command->param6.points->speedOrDuration=command->param7.jump->middle.speedOrDuration;
        command->param6.points->motionId=command->param7.jump->middle.motionId;
        command->param6.points->secondaryMotionOrEasing=command->param7.jump->middle.secondaryMotionOrEasing;
        command->param6.points->motionRateDivisor=command->param7.jump->middle.motionRateDivisor;
        command->param6.points->groundSelector=command->param7.jump->end.groundSelector;
        command->param6.points->motionFlags=command->param7.jump->middle.motionFlags;
        position.x=command->param6.points->position.x;
        position.y=command->param6.points->position.y;
        unspecifiedY=0; if(UNCHANGED==position.y || TERRAIN==position.y) unspecifiedY=1; if(unspecifiedY) position.y=child->position.y;
        position.z=command->param6.points->position.z;
        ground=command->param6.points->groundSelector;
        if(ground!=-1) {
            if(ground>=MOTION_START) {
                command->param6.points->groundSelector=snapPositionToGround(&position);
                if(child->groundContact!=0) collisionSnapPointToObjectSurface(&position,child->groundContact,65535,(u16)command->param6.points->groundSelector);
            } else if(child->groundContact!=0) collisionSnapPointToObjectSurface(&position,child->groundContact,65535,(u16)ground);
        }
        command->param6.points->position.y=position.y;
        vecCalcPitchYawBetweenPoints(&child->position,&position,&direction); child->rotation.y=direction.y;
        if(child->groundContact!=0) collisionSnapPointToObjectSurface(&child->position,child->groundContact,65535,(u16)command->param7.jump->start.groundSelector);
        actorSyncColliderTransform(child); context->pathSegment=0; context->pathFrameOrPoint=0;
        duration=(f32)command->param7.jump->middle.groundSelector;
        if(command->param7.jump->middle.position.y<command->param6.points->position.y || command->param7.jump->middle.position.y<child->position.y)
            command->param7.jump->middle.position.y=command->param6.points->position.y>child->position.y?command->param6.points->position.y:command->param7.jump->middle.position.y;
        if(command->param6.points->position.y>child->position.y) height=command->param7.jump->middle.position.y-command->param6.points->position.y;
        else height=command->param7.jump->middle.position.y-child->position.y;
        command->param5.f=command->param6.points->position.y-child->position.y;
        a=(f32)pow((2.0f*(height+(f32)__fabs(command->param5.f)))/0.49f,0.4166666567325592);
        t=(2.0f*height)/0.49f; b=(f32)pow(t,0.4166666567325592);
        command->param2.f=b+a;
        if(command->param7.jump->middle.groundSelector==MOTION_START) {
            pow(child->position.x-command->param6.points->position.x,2.0);
            pow(child->position.z-command->param6.points->position.z,2.0);
            duration=1.6f*command->param2.f;
            command->param7.jump->middle.groundSelector=(u32)(f32)floor(duration);
        }
        command->param3.f=command->param2.f/duration;
        if(0.0f>command->param5.f) a=(f32)pow(t,0.4166666567325592);
        else a=(f32)pow((2.0f*(height+(f32)__fabs(command->param5.f)))/0.49f,0.4166666567325592);
        command->param2.f=a;
        command->param5.f=command->param6.points->position.y>child->position.y?command->param6.points->position.y:child->position.y;
        command->param1.f=0.0f; command->param4.f=0.0f; SAVE_PATH(child);
        if(child->collider!=0) colliderUpdateWorldShapes(child->collider);
        child->commandPhase=1;
    case 1:
        child->commandMotionId=command->param7.jump->start.motionId;
        a=command->param7.jump->start.motionRateDivisor; if(UNCHANGED==a) a=1.0f;
        if(0.0f==a) { child->commandPhase=3; goto jumpUpdated; }
        a=1.0f/a; ground=command->param7.jump->start.motionId;
        if(ground==-1) { STOP_MOTION(child); }
        else if(ground==MOTION_START) motionSetById(255,child,a); else motionSetById(ground,child,a);
        SET_SECONDARY(child,command->param7.jump->start.secondaryMotionOrEasing);
        child->commandPhase=child->motion==0?3:2;
    case 2:
        APPLY_FRAME(child,command->param7.jump->start.motionId);
        CHECK_ANIMATION(child,command->param7.jump->start.motionId,
            child->motionSpeed=0.0f; child->commandPhase=3; goto jumpUpdated,
            child->motionSpeed=0.0f; child->commandPhase=3; goto jumpUpdated);
        break;
    case 3:
        child->commandMotionId=command->param7.jump->middle.motionId;
        SET_POINT_MOTION(child,&command->param7.jump->middle);
        child->commandPhase=4;
    case 4:
        if((u32)(s32)context->pathFrameOrPoint>command->param7.jump->middle.groundSelector) {
            COPY3(child->position,command->param6.points->position);
            if(command->param6.points->groundSelector!=(u32)-1 && child->groundContact!=0)
                collisionSnapPointToObjectSurface(&child->position,child->groundContact,65535,(u16)command->param6.points->groundSelector);
            actorSyncColliderTransform(child); child->commandPhase=5; break;
        }
        if(context->pathFrameOrPoint!=0) {
            command->param1.f+=command->param3.f;
            a=(f32)pow((f32)__fabs(command->param1.f-command->param2.f),2.4000000953674316);
            command->param4.f=0.5f*(0.49f*a);
            child->position.x+=(command->param6.points->position.x-command->param7.jump->start.position.x)/(f32)command->param7.jump->middle.groundSelector;
            child->position.z+=(command->param6.points->position.z-command->param7.jump->start.position.z)/(f32)command->param7.jump->middle.groundSelector;
            child->position.y=command->param7.jump->middle.position.y-command->param4.f;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child); break;
    case 5:
        child->commandMotionId=command->param7.jump->end.motionId;
        a=command->param7.jump->end.motionRateDivisor; if(UNCHANGED==a) a=1.0f;
        if(0.0f==a) { child->motionSpeed=0.0f; child->commandPhase=7; goto jumpUpdated; }
        a=1.0f/a; ground=command->param7.jump->end.motionId;
        if(ground==-1) { STOP_MOTION(child); }
        else if(ground==MOTION_START) motionSetById(255,child,a); else motionSetById(ground,child,a);
        SET_SECONDARY(child,command->param7.jump->end.secondaryMotionOrEasing);
        if(child->motion==0) child->commandPhase=7;
        else { command->param7.jump->start.motionId=0; child->commandPhase=6; }
    case 6:
        /* [V] Landing still reads/writes the start record's marker. */
        APPLY_FRAME(child,command->param7.jump->start.motionId);
        CHECK_ANIMATION(child,command->param7.jump->start.motionId,
            child->motionSpeed=0.0f; child->commandPhase=7; goto jumpUpdated,
            child->motionSpeed=0.0f; child->commandPhase=7; goto jumpUpdated);
        break;
    case 7: actorCopyTransformState(work,child); return 0;
    }
jumpUpdated:
    actorCopyTransformState(work,child); return 1;
}

#define PATH_ANIMATION(child,point,context) CHECK_ANIMATION(child,(point)->motionId, \
    if((context)->defaultMotion==0) (child)->motionSpeed=0.0f; else (child)->motion=(context)->defaultMotion, \
    if((context)->defaultMotion==0) (child)->motionSpeed=0.0f; else (child)->motion=(context)->defaultMotion)

/* [V] The frame-zero collision query changes the actor position even though
 * its failed-query Y is written to the separate look-ahead target. */
#define LOOK_AHEAD_GROUND(child,target,savedY) do { \
    if((child)->groundContact!=0) { if(collisionSnapPointToSurface(&(child)->position,(child)->groundContact)==0) (target).y=(savedY); } \
    else { Probe probe; COPY3(probe.position,(child)->position); \
        if(collisionProbeSurfaceHeights(65535,&probe,1)!=0) { if(probe.valid!=0) (target).y=probe.height; else (target).y=(savedY); } \
    } \
} while(0)

#define LOOP_CASE_0
#define LOOP_CASE_1 case 2:

#define LOOP_PATH_BODY(snap,finalFace,allAngles,curveLook,extraState,specialEnd) do { \
    s32 initialMode,segment,active; Work *child; Context *context=work->scriptContext; \
    Vec target; Angles direction; f32 savedY; \
    child=context->actor; ACTIVE(context,active); if(active) return 0; \
    switch(child->commandPhase) { \
    case 0: \
        context->pathSegment=0; context->pathFrameOrPoint=0; \
        if(snap) initialMode=command->param1.points[0].speedOrDuration; \
        SET_POINT_MOTION(child,&command->param1.points[0]); \
        if((snap) && (initialMode==0 || initialMode==1)) { child->position.x=command->param1.points[0].position.x; child->position.z=command->param1.points[0].position.z; } \
        SET_GROUND(child,&command->param1.points[0]); SAVE_PATH(child); \
        if(child->collider!=0) colliderUpdateWorldShapes(child->collider); child->commandPhase=1; \
    case 1: \
        if(extraState) child->commandPhase=2; \
    LOOP_CASE_##extraState \
        savedY=child->position.y; SAVE_POSE(child); segment=curveSampleAtFrame(command->param2.curve,context->pathFrameOrPoint,&child->position); \
        if(segment==-1) { \
            FINAL_POSITION(child,command); \
            if(finalFace) vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&child->rotation); \
            actorSyncColliderTransform(child); SET_GROUND(child,&command->param1.points[command->param0.u-1]); \
            if(!(specialEnd) || command->unk14==0) { \
                if(context->defaultMotion==0) child->motionSpeed=0.0f; else actorRestartMotionWithBlend(context->defaultMotion,child,child->motionSpeed,5.0f); \
            } \
            actorCopyTransformState(work,child); return 0; \
        } \
        if(segment!=context->pathSegment) { \
            SET_POINT_MOTION(child,&command->param1.points[segment]); SET_GROUND(child,&command->param1.points[segment]); context->pathSegment=segment; \
        } \
        if(specialEnd) { \
            if((u32)segment<command->param0.u-1 && command->param1.points[segment+1].groundSelector!=MOTION_START && command->param1.points[segment+1].groundSelector!=(u32)-1 && TERRAIN==command->param1.points[segment].position.y) \
                actorSetGroundObjectById(child,command->param1.points[segment].groundSelector); \
        } \
        if(TERRAIN==command->param1.points[segment].position.y && command->param1.points[segment].groundSelector!=(u32)-1) { GROUND_QUERY(child,savedY); } \
        if(context->pathFrameOrPoint!=0) { \
            vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&direction); \
            if(allAngles) COPY3(child->rotation,direction); else child->rotation.y=direction.y; \
        } else { \
            if(curveLook) { \
                COPY3(target,*command->param2.curve->points[segment+1]); \
                if(TERRAIN==command->param2.curve->points[segment]->y) { LOOK_AHEAD_GROUND(child,target,savedY); } \
            } else { \
                COPY3(target,command->param1.points[segment].position); \
                if(TERRAIN==target.y && command->param1.points[segment].groundSelector!=(u32)-1) { LOOK_AHEAD_GROUND(child,target,savedY); } \
            } \
            vecCalcPitchYawBetweenPoints(&child->position,&target,&direction); child->rotation.y=direction.y; \
        } \
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child); \
        if(specialEnd) { APPLY_FRAME(child,command->param1.points[segment].motionId); } \
        if(command->param1.points[segment].motionFlags==0) { PATH_ANIMATION(child,&command->param1.points[segment],context); } \
        break; \
    } \
    actorCopyTransformState(work,child); return 1; \
} while(0)

/* NON_MATCHING: scptCmdMoveActorTimedCurveFacing3D - separate angle and rate temporaries reproduce stack/FPR layout; owner/segment registers differ after bounded permuter and three manual probes */
s32 scptCmdMoveActorTimedCurveFacing3D(Work *work,Command *command)
{
    s32 initialMode,segment,active; Context *context=work->scriptContext;
    Angles direction,lookDirection; Vec target; Work *child; f32 savedY;
    child=context->actor; ACTIVE(context,active); if(active) return 0;
    switch(child->commandPhase) {
    case 0:
        context->pathSegment=0; context->pathFrameOrPoint=0;
        initialMode=command->param1.points[0].speedOrDuration;
        {
            f32 sourceRate=command->param1.points[0].motionRateDivisor,rate; u32 motionId;
            if(UNCHANGED==sourceRate) sourceRate=1.0f;
            rate=sourceRate;
            if(0.0f!=sourceRate) rate=1.0f/sourceRate;
            motionId=command->param1.points[0].motionId;
            if(motionId==(u32)-1) { STOP_MOTION(child); }
            else if(motionId==MOTION_START) motionSetById(255,child,rate);
            else motionSetById(motionId,child,rate);
            SET_SECONDARY(child,command->param1.points[0].secondaryMotionOrEasing);
        }
        if(initialMode==0 || initialMode==1) {
            child->position.x=command->param1.points[0].position.x;
            child->position.z=command->param1.points[0].position.z;
        }
        SET_GROUND(child,&command->param1.points[0]); SAVE_PATH(child);
        if(child->collider!=0) colliderUpdateWorldShapes(child->collider); child->commandPhase=1;
    case 1:
        savedY=child->position.y; SAVE_POSE(child);
        segment=curveSampleAtFrame(command->param2.curve,context->pathFrameOrPoint,&child->position);
        if(segment==-1) {
            FINAL_POSITION(child,command);
            vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&child->rotation);
            actorSyncColliderTransform(child); SET_GROUND(child,&command->param1.points[command->param0.u-1]);
            if(context->defaultMotion==0) child->motionSpeed=0.0f;
            else actorRestartMotionWithBlend(context->defaultMotion,child,child->motionSpeed,5.0f);
            actorCopyTransformState(work,child); return 0;
        }
        if(segment!=context->pathSegment) {
            SET_POINT_MOTION(child,&command->param1.points[segment]);
            SET_GROUND(child,&command->param1.points[segment]); context->pathSegment=segment;
        }
        if(TERRAIN==command->param1.points[segment].position.y && command->param1.points[segment].groundSelector!=(u32)-1) { GROUND_QUERY(child,savedY); }
        if(context->pathFrameOrPoint!=0) {
            vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&direction); COPY3(child->rotation,direction);
        } else {
            COPY3(target,*command->param2.curve->points[segment+1]);
            if(TERRAIN==command->param2.curve->points[segment]->y) { LOOK_AHEAD_GROUND(child,target,savedY); }
            vecCalcPitchYawBetweenPoints(&child->position,&target,&lookDirection); child->rotation.y=lookDirection.y;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child);
        if(command->param1.points[segment].motionFlags==0) { PATH_ANIMATION(child,&command->param1.points[segment],context); }
        break;
    }
    actorCopyTransformState(work,child); return 1;
}
/* NON_MATCHING: scptCmdMoveActorSpeedCurveFacing3D - separate angle records reproduce stack layout; path-owner/segment registers still differ after bounded permuter and declaration-order probes */
s32 scptCmdMoveActorSpeedCurveFacing3D(Work *work,Command *command)
{
    s32 segment,active; Context *context=work->scriptContext;
    Angles direction,lookDirection; Vec target; Work *child; f32 savedY;
    child=context->actor; ACTIVE(context,active); if(active) return 0;
    switch(child->commandPhase) {
    case 0:
        context->pathSegment=0; context->pathFrameOrPoint=0;
        SET_POINT_MOTION(child,&command->param1.points[0]);
        SET_GROUND(child,&command->param1.points[0]); SAVE_PATH(child);
        if(child->collider!=0) colliderUpdateWorldShapes(child->collider); child->commandPhase=1;
    case 1:
        savedY=child->position.y; SAVE_POSE(child);
        segment=curveSampleAtFrame(command->param2.curve,context->pathFrameOrPoint,&child->position);
        if(segment==-1) {
            FINAL_POSITION(child,command);
            actorSyncColliderTransform(child); SET_GROUND(child,&command->param1.points[command->param0.u-1]);
            if(context->defaultMotion==0) child->motionSpeed=0.0f;
            else actorRestartMotionWithBlend(context->defaultMotion,child,child->motionSpeed,5.0f);
            actorCopyTransformState(work,child); return 0;
        }
        if(segment!=context->pathSegment) {
            SET_POINT_MOTION(child,&command->param1.points[segment]);
            SET_GROUND(child,&command->param1.points[segment]); context->pathSegment=segment;
        }
        if(TERRAIN==command->param1.points[segment].position.y && command->param1.points[segment].groundSelector!=(u32)-1) { GROUND_QUERY(child,savedY); }
        if(context->pathFrameOrPoint!=0) {
            vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&direction); COPY3(child->rotation,direction);
        } else {
            COPY3(target,command->param1.points[segment].position);
            if(TERRAIN==target.y && command->param1.points[segment].groundSelector!=(u32)-1) { LOOK_AHEAD_GROUND(child,target,savedY); }
            vecCalcPitchYawBetweenPoints(&child->position,&target,&lookDirection); child->rotation.y=lookDirection.y;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child);
        if(command->param1.points[segment].motionFlags==0) { PATH_ANIMATION(child,&command->param1.points[segment],context); }
        break;
    }
    actorCopyTransformState(work,child); return 1;
}
/* NON_MATCHING: scptCmdMoveActorTimedCurveFacingYaw - separate angle records reproduce stack layout; owner/segment registers and initial rate temporary differ after bounded permuter and three manual probes */
s32 scptCmdMoveActorTimedCurveFacingYaw(Work *work,Command *command)
{
    s32 initialMode,segment,active; Context *context=work->scriptContext;
    Angles direction,lookDirection; Vec target; Work *child; f32 savedY;
    child=context->actor; ACTIVE(context,active); if(active) return 0;
    switch(child->commandPhase) {
    case 0:
        context->pathSegment=0; context->pathFrameOrPoint=0;
        initialMode=command->param1.points[0].speedOrDuration;
        SET_POINT_MOTION(child,&command->param1.points[0]);
        if(initialMode==0 || initialMode==1) {
            child->position.x=command->param1.points[0].position.x;
            child->position.z=command->param1.points[0].position.z;
        }
        SET_GROUND(child,&command->param1.points[0]); SAVE_PATH(child);
        if(child->collider!=0) colliderUpdateWorldShapes(child->collider); child->commandPhase=1;
    case 1:
        savedY=child->position.y; SAVE_POSE(child);
        segment=curveSampleAtFrame(command->param2.curve,context->pathFrameOrPoint,&child->position);
        if(segment==-1) {
            FINAL_POSITION(child,command);
            actorSyncColliderTransform(child); SET_GROUND(child,&command->param1.points[command->param0.u-1]);
            if(context->defaultMotion==0) child->motionSpeed=0.0f;
            else actorRestartMotionWithBlend(context->defaultMotion,child,child->motionSpeed,5.0f);
            actorCopyTransformState(work,child); return 0;
        }
        if(segment!=context->pathSegment) {
            SET_POINT_MOTION(child,&command->param1.points[segment]);
            SET_GROUND(child,&command->param1.points[segment]); context->pathSegment=segment;
        }
        if(TERRAIN==command->param1.points[segment].position.y && command->param1.points[segment].groundSelector!=(u32)-1) { GROUND_QUERY(child,savedY); }
        if(context->pathFrameOrPoint!=0) {
            vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&direction); child->rotation.y=direction.y;
        } else {
            COPY3(target,*command->param2.curve->points[segment+1]);
            if(TERRAIN==command->param2.curve->points[segment]->y) { LOOK_AHEAD_GROUND(child,target,savedY); }
            vecCalcPitchYawBetweenPoints(&child->position,&target,&lookDirection); child->rotation.y=lookDirection.y;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child);
        if(command->param1.points[segment].motionFlags==0) {
            PATH_ANIMATION(child,&command->param1.points[segment],context);
        }
        break;
    }
    actorCopyTransformState(work,child); return 1;
}

#define TURN_BODY(fromPosition) do { \
    Context *context=work->scriptContext; Work *child=context->actor; s32 active,id,useDefault; f32 rate; Vec target; Angles saved; \
    ACTIVE(context,active); if(active) return 0; \
    switch(child->commandPhase) { \
    case 0: \
        if(fromPosition) { \
            target.x=command->param0.f; target.y=command->param1.f; target.z=command->param2.f; \
            if(TERRAIN==target.y) target.y=child->position.y; vecCalcAnglesToPoint(&child->position,&target,&child->targetRotation); \
        } else { child->targetRotation.x=TO_ANGLE*command->param0.f; child->targetRotation.y=TO_ANGLE*command->param1.f; child->targetRotation.z=TO_ANGLE*command->param2.f; } \
        scptBeginActorTurn(child,&child->targetRotation,command->param3.s,&context->savedMotionSpeed); useDefault=0; COPY3(child->savedRotation,child->targetRotation); \
        rate=command->param6.f; if(fromPosition) { if(UNCHANGED==rate || 0.0f==rate) useDefault=1; if(useDefault) rate=1.0f; } else if(UNCHANGED==rate) rate=1.0f; \
        if(0.0f!=rate) rate=1.0f/rate; id=command->param4.s; \
        if((u32)id==(u32)-1) { STOP_MOTION(child); } else if(id==MOTION_START) motionSetById(255,child,rate); else motionSetById(id,child,rate); \
        SET_SECONDARY(child,command->param5.s); child->commandPhase=2; \
    case 1: case 2: \
        COPY3(child->targetPosition,child->position); COPY3(saved,child->rotation); COPY3(child->targetRotation,child->savedRotation); \
        if(scptStepActorTurn(child,context->savedMotionSpeed)!=0) { COPY3(child->targetRotation,saved); actorCopyTransformState(work,child); return 0; } \
        break; \
    } \
    COPY3(child->targetRotation,saved); actorCopyTransformState(work,child); return 1; \
} while(0)

/* [I] As in the reference, the turn commands require states0-2. The other
 * states reach the saved-angle restoration without initializing those words. */
/* NON_MATCHING: scptCmdTurnActorTowardPoint - default-speed boolean and saved target-angle scratch registers differ after initialization-order probes */
s32 scptCmdTurnActorTowardPoint(Work *work,Command *command) { TURN_BODY(1); }
s32 scptCmdTurnActorToAngles(Work *work,Command *command) { TURN_BODY(0); }

#define START_ANIMATION(child,command) do { \
    f32 rate=(command)->param2.f; \
    if(UNCHANGED==rate) rate=1.0f; if(0.0f==rate) return 0; rate=1.0f/rate; \
    if(motionId==(u32)-1) { STOP_MOTION(child); return 0; } \
    if(actorRestartMotionById((child)->commandMotionId,child,rate)==0) return 0; \
    SET_SECONDARY(child,(command)->param1.s); (child)->commandPhase=1; \
} while(0)

s32 scptCmdPlayActorColliderMotion(Work *work,Command *command)
{
    Work *child=work->scriptContext->actor; Vec position,scale; Angles angles; Vec origin; Angles savedAngles;
    f32 x,y,z; u32 flags,motionId; u16 rotationFlags;
    switch(child->commandPhase) {
    case 0:
        motionId=command->param0.u; child->commandMotionId=motionId; SAVE_PATH(child); COPY3(child->savedRotation,child->rotation);
        START_ANIMATION(child,command);
    case 1:
        APPLY_FRAME(child,command->param0.s);
        flags=motionSampleTransformAtFrame(child->motion,&position,&angles,&scale,child->motionFrame);
        if(child->collider!=0) {
            x=child->position.x; y=child->position.y; z=child->position.z; COPY3(savedAngles,child->rotation); origin=scptMoveMotionOrigin;
            njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njUnitMatrix(0);
            position.x*=child->scale.x; position.y*=child->scale.y; position.z*=child->scale.z;
            njTranslate(0,child->previousPathPosition.x,child->previousPathPosition.y,child->previousPathPosition.z);
            njRotateXYZ(0,child->savedRotation.x,child->savedRotation.y,child->savedRotation.z);
            rotationFlags=flags;
            if(flags&1) njTranslate(0,position.x,position.y,position.z);
            if(rotationFlags&2) njRotateXYZ(0,angles.x,angles.y,angles.z);
            njCalcPoint(0,&origin,&position); effMatrixToAnglesYXZ(0,&angles);
            child->collider->position->x=position.x; child->collider->position->y=position.y; child->collider->position->z=position.z;
            child->collider->rotation->x=angles.x; child->collider->rotation->y=angles.y; child->collider->rotation->z=angles.z;
            njPopMatrixEx(); colliderUpdateWorldShapes(child->collider);
            child->position.x=x; child->position.y=y; child->position.z=z; COPY3(child->rotation,savedAngles);
        }
        ANIMATION_RETURN(child,command->param0.s);
        break;
    }
    return 1;
}

s32 scptCmdPlayActorMotion(Work *work,Command *command)
{
    Work *child=work->scriptContext->actor; u32 motionId;
    switch(child->commandPhase) {
    case 0: motionId=command->param0.u; child->commandMotionId=motionId; START_ANIMATION(child,command);
    case 1: APPLY_FRAME(child,command->param0.s); ANIMATION_RETURN(child,command->param0.s); break;
    }
    return 1;
}

s32 scptCmdSetActorDefaultMotionById(Work *work,Command *command)
{
    Work *child; Context *context=work->scriptContext; f32 rate=command->param2.f; u32 selected;
    child=context->actor;
    if(UNCHANGED==rate) rate=1.0f; if(0.0f==rate) return 0; rate=1.0f/rate;
    child->defaultMotionId=command->param0.s==MOTION_START?0:command->param0.s;
    if(command->param0.u==(u32)-1) { STOP_MOTION(child); child->defaultMotionId=0; return 0; }
    if(actorRestartMotionById(child->defaultMotionId,child,rate)==0) { child->motionSpeed=0.0f; return 0; }
    SET_SECONDARY(child,command->param1.s); context->defaultMotion=child->motion; return 0;
}

s32 scptCmdMoveActorWaypoints(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *child=context->actor; s32 active,result;
    ACTIVE(context,active); if(active) return 0;
    switch(child->commandPhase) {
    case 0: context->pathFrameOrPoint=0;
    case 1: scptPrepareActorWaypointTurn(work,command); child->commandPhase=2;
    case 2:
        if(scptStepActorWaypointTurn(work,command)!=0) child->commandPhase=3;
        break;
    case 3:
        pathSetWaypointTargetVelocity(work,command); COPY3(child->previousPathPosition,child->targetPosition); child->commandPhase=4;
    case 4:
        COPY3(child->targetRotation,child->rotation); COPY3(child->targetPosition,child->previousPathPosition);
        result=scptStepActorWaypointMove(work,command);
        switch(result) {
        case 0: break;
        case 1: ++context->pathFrameOrPoint; child->commandPhase=1; break;
        case 3:
            FINAL_POSITION(child,command); SET_GROUND(child,&command->param1.points[command->param0.u-1]);
            if(context->defaultMotion==0) child->motionSpeed=0.0f; else actorRestartMotionWithBlend(context->defaultMotion,child,child->motionSpeed,5.0f);
        default: COPY3(child->targetPosition,child->position); actorCopyTransformState(work,child); return 0;
        }
        break;
    }
    COPY3(child->targetPosition,child->position); actorCopyTransformState(work,child); return 1;
}

/* NON_MATCHING: scptCmdMoveActorSpeedCurveFacingYaw - separate angle records reproduce stack layout; path-owner/segment registers still differ after bounded permuter and local-scope probes */
s32 scptCmdMoveActorSpeedCurveFacingYaw(Work *work,Command *command)
{
    s32 segment,active; Work *child; Context *context=work->scriptContext;
    Angles direction,lookDirection; Vec target; f32 savedY;
    child=context->actor; ACTIVE(context,active); if(active) return 0;
    switch(child->commandPhase) {
    case 0:
        context->pathSegment=0; context->pathFrameOrPoint=0;
        SET_POINT_MOTION(child,&command->param1.points[0]);
        SET_GROUND(child,&command->param1.points[0]); SAVE_PATH(child);
        if(child->collider!=0) colliderUpdateWorldShapes(child->collider); child->commandPhase=1;
    case 1:
        child->commandPhase=2;
    case 2:
        savedY=child->position.y; SAVE_POSE(child);
        segment=curveSampleAtFrame(command->param2.curve,context->pathFrameOrPoint,&child->position);
        if(segment==-1) {
            FINAL_POSITION(child,command);
            actorSyncColliderTransform(child); SET_GROUND(child,&command->param1.points[command->param0.u-1]);
            if(command->unk14==0) {
                if(context->defaultMotion==0) child->motionSpeed=0.0f;
                else actorRestartMotionWithBlend(context->defaultMotion,child,child->motionSpeed,5.0f);
            }
            actorCopyTransformState(work,child); return 0;
        }
        if(segment!=context->pathSegment) {
            SET_POINT_MOTION(child,&command->param1.points[segment]);
            SET_GROUND(child,&command->param1.points[segment]); context->pathSegment=segment;
        }
        if((u32)segment<command->param0.u-1 && command->param1.points[segment+1].groundSelector!=MOTION_START && command->param1.points[segment+1].groundSelector!=(u32)-1 && TERRAIN==command->param1.points[segment].position.y)
            actorSetGroundObjectById(child,command->param1.points[segment].groundSelector);
        if(TERRAIN==command->param1.points[segment].position.y && command->param1.points[segment].groundSelector!=(u32)-1) { GROUND_QUERY(child,savedY); }
        if(context->pathFrameOrPoint!=0) {
            vecCalcPitchYawBetweenPoints(&child->previousPathPosition,&child->position,&direction); child->rotation.y=direction.y;
        } else {
            COPY3(target,command->param1.points[segment].position);
            if(TERRAIN==target.y && command->param1.points[segment].groundSelector!=(u32)-1) { LOOK_AHEAD_GROUND(child,target,savedY); }
            vecCalcPitchYawBetweenPoints(&child->position,&target,&lookDirection); child->rotation.y=lookDirection.y;
        }
        actorSyncColliderTransform(child); ++context->pathFrameOrPoint; SAVE_PATH(child);
        APPLY_FRAME(child,command->param1.points[segment].motionId);
        if(command->param1.points[segment].motionFlags==0) { PATH_ANIMATION(child,&command->param1.points[segment],context); }
        break;
    }
    actorCopyTransformState(work,child); return 1;
}
