#include "game/script/scpt_actor_helpers.h"
#include "game/memory.h"
#include "game/system/mem_string.h"

#pragma dont_inline on

typedef scptPathVector Vec;
typedef scptPathAngles Angles;
typedef scptPathPose Pose;
typedef scptPathCurve Curve;
typedef scptPathWaypoint Waypoint;
typedef scptWaypointPathCommand Path;
typedef scptPathActor Actor;
typedef scptPathContext Context;
typedef scptPathTextureEntry TextureEntry;
typedef scptPathTextureList TextureList;
typedef scptPathModelNode ModelNode;
typedef scptPathModelPart ModelPart;
typedef scptPathModelResource ModelResource;

extern void *memset(void *,s32,u32);
extern u32 strlen(const char *);
extern s32 strncmp(const char *,const char *,u32);
extern s32 __abs(s32);
extern f32 fn_80291A5C(f32),njInnerProduct(Vec *,Vec *);
extern void actorSetMotionByIndex(u16,Actor *,f32),colliderUpdateWorldShapes(scptPathCollider *);
extern s32 collisionSnapPointToSurface(Vec *,scptPathGroundContact *),collisionSnapPointToObjectSurface(Vec *,scptPathGroundContact *,u16,u16);
extern void motionSamplePoseOffset(Pose *,Actor *,void *,f32),actorRecordModelWithCurrentState(Actor *);
extern struct { u32 unk0,sceneId; u8 scenePartBytes[4]; } lbl_80311AC0;
extern Actor *lbl_80347450;
extern const f32 scptWaypointTerrainHeight;
extern struct scptPathMaterialChunk { s16 kind; u16 sizeInHalfwords; u32 colors[3]; } *mldFindPolygonChunkInRange(void *,s32,s32);

const struct { Angles angles; u32 padding; } scptActorPartTurnLimitsDegrees={{{90,60,30}},0};
struct { Vec value; u32 padding; } scptWaypointForwardVelocity={{0.0f,0.0f,0.0f},0};

#define P(w) ((w)->pose.position)
#define R(w) ((w)->pose.rotation.v)
#define D(w) ((w)->rotationStep.v)
#define T(w) ((w)->targetRotation.v)
#define VALID(work,path) ((work)->scriptContext && (path) && (path)->waypoints && (path)->waypointCount && (path)->waypointCount>(u32)(s32)(work)->scriptContext->waypointIndex)
#define CHECK_VALID(result,work,path) do { \
    if (VALID(work,path)) (result)=1; else (result)=0; \
} while (0)
#define SYNC(work) do { \
    if ((work) && (work)->collider) { \
        Vec *position=(work)->collider->position; \
        f32 x=P(work).x,y=P(work).y,z=P(work).z; \
        position->z=z; position->y=y; position->x=x; \
        (work)->collider->rotation->v[0]=R(work)[0]; (work)->collider->rotation->v[1]=R(work)[1]; \
        (work)->collider->rotation->v[2]=R(work)[2]; colliderUpdateWorldShapes((work)->collider); \
    } \
} while (0)
#pragma dont_inline off
static inline s32 step_axis(Actor *actor,u32 axis)
{
    if (actor && axis<3) {
        s16 remaining;
        R(actor)[axis]+=D(actor)[axis];
        remaining=(s16)(T(actor)[axis]-R(actor)[axis]);
        if ((D(actor)[axis]>0 && remaining<=0) || (D(actor)[axis]<=0 && remaining>=0)) {
            R(actor)[axis]=T(actor)[axis]; return 1;
        }
    }
    return 0;
}
#pragma dont_inline on
#define STEP_AXIS(result,work,index) ((result)=step_axis(work,index))
#define ROTATION_STEP(work,index) do { \
    s32 fallback=0; \
    if ((work) && (u32)(index)<3) { \
        s16 difference=(s16)(T(work)[index]-R(work)[index]); \
        if (difference<0) fallback=-182; else if (difference>0) fallback=182; \
    } \
    D(work)[index]=fallback; \
} while (0)
#define COMPUTE_STEPS(work,frames) do { \
    s32 axis; s32 duration=(frames); \
    if ((work)) { \
        if (duration<=0) duration=1; \
        for (axis=0;axis<3;axis++) { \
            s16 difference=(s16)(T(work)[axis]-R(work)[axis]); \
            D(work)[axis]=(s16)(difference/(s16)duration); \
            if (D(work)[axis]==0 && difference!=0) { ROTATION_STEP(work,axis); } \
        } \
    } \
} while (0)

void curveFree(Curve *curve)
{
    u32 i;
    if (curve) {
        if (curve->pointCount) {
            if (curve->points[0]) { memFreeField(curve->points[0]); curve->points[0]=0; }
            for (i=0;i<curve->pointCount-1;i++) {
                if (curve->points[i+1]) { memFreeField(curve->points[i+1]); curve->points[i+1]=0; }
                if (curve->controlPoints[2*i]) { memFreeField(curve->controlPoints[2*i]); curve->controlPoints[2*i]=0; }
                if (curve->controlPoints[2*i+1]) { memFreeField(curve->controlPoints[2*i+1]); curve->controlPoints[2*i+1]=0; }
            }
            if (curve->points) { memFreeField(curve->points); curve->points=0; }
            if (curve->controlPoints) { memFreeField(curve->controlPoints); curve->controlPoints=0; }
            if (curve->segmentFrames) { memFreeField(curve->segmentFrames); curve->segmentFrames=0; }
        }
        if (curve) memFreeField(curve);
    }
}

/* NON_MATCHING: curveSampleAtFrame - Curve/tangent index bases and argument-load scheduling use different GPRs; segment subtraction and inclusive endpoint behavior agree. */
s32 curveSampleAtFrame(Curve *curve,s32 frame,Vec *positionOut)
{
    Vec **points,**tangents;
    u32 segmentIndex;
    Vec *startPoint,*startControl,*endControl,*endPoint;
    f32 time,duration;
    if (frame<0) return -1;
    if (!curve) return -1;
    for (segmentIndex=0;segmentIndex<curve->pointCount-1;segmentIndex++) {
        if (frame<=curve->segmentFrames[segmentIndex]) break;
        frame-=curve->segmentFrames[segmentIndex];
    }
    if (segmentIndex>=curve->pointCount-1) return -1;
    points=curve->points; tangents=curve->controlPoints;
    time=(f32)frame; duration=(f32)curve->segmentFrames[segmentIndex];
    startPoint=points[segmentIndex]; startControl=tangents[2*segmentIndex]; endControl=tangents[2*segmentIndex+1]; endPoint=points[segmentIndex+1];
    bezierEvalCubicVec3(startPoint,startControl,endControl,endPoint,positionOut,time,duration);
    return segmentIndex;
}

Curve *curveCreateFromSpeedWaypoints(s32 count,Waypoint *waypoints,Vec *start)
{
    Curve *curve;
    u32 i;
    f32 speed,dx,dy,dz;
    if (count<=0) return 0;
    curve=memCallocField(1,28); if (!curve) return 0;
    curve->pointCount=count+1;
    curve->points=memCallocField(1,curve->pointCount*4);
    curve->controlPoints=memCallocField(1,curve->pointCount*8);
    curve->segmentFrames=memCallocField(1,curve->pointCount*4);
    curve->points[0]=memCallocField(1,12);
    curve->points[0]->x=start->x; curve->points[0]->y=start->y; curve->points[0]->z=start->z;
    for (i=0;i<curve->pointCount-1;i++) {
        curve->points[i+1]=memCallocField(1,12);
        curve->controlPoints[2*i]=memCallocField(1,12); curve->controlPoints[2*i+1]=memCallocField(1,12);
        curve->points[i+1]->x=waypoints[i].position.x;
        curve->points[i+1]->y=waypoints[i].position.y; curve->points[i+1]->z=waypoints[i].position.z;
    }
    for (i=0;i<curve->pointCount-1;i++) {
        speed=waypoints[i].speed;
        dx=curve->points[i+1]->x-curve->points[i]->x;
        dy=curve->points[i+1]->y-curve->points[i]->y;
        dz=curve->points[i+1]->z-curve->points[i]->z;
        if (speed==3.402823466e38f) speed=0.35f;
        curve->segmentFrames[i]=(s32)(fn_80291A5C(dz*dz+(dx*dx+dy*dy))/speed);
    }
    curveComputeSegmentControlPoints(curve->pointCount,curve->points,curve->controlPoints);
    return curve;
}

s32 scptStepActorWaypointMove(Actor *work,Path *path)
{
    Context *context=work->scriptContext;
    Actor *actor=context->actor;
    s32 result=scptStepActorTowardWaypoint(work,path),valid;
    CHECK_VALID(valid,work,path);
    if (valid) {
        Waypoint *point=&path->waypoints[context->waypointIndex];
        u16 motion=actor->defaultMotionIndex;
        if (actor->motionIndex!=motion && point->motionFlags!=1 && actor->motionWrapped!=0)
            actorSetMotionByIndex(motion,actor,1.0f);
    }
    return result;
}

#pragma dont_inline off
/* NON_MATCHING: scptStepActorWaypointTurn - Inlined step-loop GPRs and boolean normalization differ; all three axes run before the scene-specific x/z restoration and model update. */
s32 scptStepActorWaypointTurn(Actor *work,Path *path)
{
    Context *context=work->scriptContext;
    Actor *actor=context->actor;
    s32 done=1,axisDone,axis,savedPitch,savedRoll;
    f32 savedMotionSpeed;
    if (actor) {
        savedMotionSpeed=context->savedMotionSpeed; savedPitch=R(actor)[0]; savedRoll=R(actor)[2];
        for (axis=0;axis<3;axis++) { STEP_AXIS(axisDone,actor,axis); done=axisDone?!!done:0; }
        if (lbl_80311AC0.sceneId!=28 || lbl_80311AC0.scenePartBytes[0]!=98) { R(actor)[0]=savedPitch; R(actor)[2]=savedRoll; }
        SYNC(actor); if (done) actor->motionSpeed=savedMotionSpeed;
        done=!!done;
        if (VALID(work,path) && path->waypoints[context->waypointIndex].motionFlags!=1 && actor->motionWrapped!=0)
            actorSetMotionByIndex(actor->defaultMotionIndex,actor,1.0f);
    }
    return done;
}

#pragma dont_inline on

s32 scptHasCurrentWaypoint(Actor *work,Path *path)
{
    u32 count;
    if (work->scriptContext && path && path->waypoints && path->waypointCount &&
        (count=path->waypointCount)>(u32)(s32)work->scriptContext->waypointIndex) return 1;
    return 0;
}

/* NON_MATCHING: scptStepActorTowardWaypoint - Path/subvector predicates are simplified and vector/FP scratch is scheduled differently; both ground modes, NaN-sensitive arrival and the work-versus-actor snap are preserved. */
s32 scptStepActorTowardWaypoint(Actor *work,Path *path)
{
    Context *context=work->scriptContext;
    Actor *actor=context->actor;
    Waypoint *point;
    Vec delta,velocity,flatDelta,flatVelocity;
    s32 result=2,passed;
    if (actor && VALID(work,path)) {
        f32 x=P(actor).x+actor->velocity.x,y=P(actor).y+actor->velocity.y,z=P(actor).z+actor->velocity.z;
        P(actor).z=z; P(actor).y=y; P(actor).x=x;
        point=&path->waypoints[context->waypointIndex];
        if (point->position.y==scptWaypointTerrainHeight) collisionSnapPointToSurface(&P(actor),actor->ground);
        result=0;
        if (point->position.y==scptWaypointTerrainHeight) {
            passed=1;
            if (&actor->velocity && &P(actor) && &actor->targetPosition) {
                flatDelta.x=actor->targetPosition.x-P(actor).x; flatDelta.y=0.0f; flatDelta.z=actor->targetPosition.z-P(actor).z;
                flatVelocity.x=actor->velocity.x; flatVelocity.y=0.0f; flatVelocity.z=actor->velocity.z;
                if (!(njInnerProduct(&flatDelta,&flatVelocity)<=0.0f)) passed=0;
            }
            if (passed) goto arrived;
        }
        if (point->position.y!=scptWaypointTerrainHeight) {
            passed=1;
            if (&actor->velocity && &P(actor) && &actor->targetPosition) {
                delta.x=actor->targetPosition.x-P(actor).x; delta.y=actor->targetPosition.y-P(actor).y; delta.z=actor->targetPosition.z-P(actor).z;
                velocity=actor->velocity;
                if (!(njInnerProduct(&delta,&velocity)<=0.0f)) passed=0;
            }
            if (!passed) goto update;
arrived:
            actor->velocity.x=actor->velocity.y=actor->velocity.z=0.0f;
            P(work).z=work->targetPosition.z; P(work).y=work->targetPosition.y; P(work).x=work->targetPosition.x;
            if (point->position.y==scptWaypointTerrainHeight) collisionSnapPointToSurface(&P(actor),actor->ground);
            if (path->waypointCount && (u32)(s32)context->waypointIndex<path->waypointCount-1) result=1; else result=3;
        }
update:
        SYNC(actor);
    }
    return result;
}

/* NON_MATCHING: pathSetWaypointTargetVelocity - Compiler removes redundant subvector-address checks; local vector and angle scratch scheduling differs after cached/scalar forms. */
void pathSetWaypointTargetVelocity(Actor *work,Path *path)
{
    Context *context=work->scriptContext;
    Actor *actor=context->actor;
    Waypoint *point;
    Vec delta,velocity;
    Angles angles;
    if (!VALID(work,path)) {
        actor->velocity.x=actor->velocity.y=actor->velocity.z=0.0f;
        actor->targetPosition.z=P(actor).z; actor->targetPosition.y=P(actor).y; actor->targetPosition.x=P(actor).x;
    } else {
        point=&path->waypoints[context->waypointIndex];
        if (point->groundSelector!=0x7FFFFFFF && actor && actor->ground)
            collisionSnapPointToObjectSurface(&P(actor),actor->ground,65535,(u16)point->groundSelector);
        actor->targetPosition.x=point->position.x; actor->targetPosition.y=point->position.y; actor->targetPosition.z=point->position.z;
        if (point->position.y==scptWaypointTerrainHeight) actor->targetPosition.y=P(actor).y;
        if (&P(actor) && &actor->targetPosition) {
            delta.x=actor->targetPosition.x-P(actor).x; delta.y=actor->targetPosition.y-P(actor).y; delta.z=actor->targetPosition.z-P(actor).z;
            vecDirectionToPitchYaw(&delta,&angles.named);
        }
        actor->movementSpeed=point->speed; scptWaypointForwardVelocity.value.z=actor->movementSpeed;
        rotateVectorXYZ(&scptWaypointForwardVelocity.value,&velocity,angles.v[0],angles.v[1],angles.v[2]);
        actor->velocity.x=velocity.x; actor->velocity.y=velocity.y; actor->velocity.z=velocity.z;
    }
}

__declspec(section ".sdata2") const f32 scptWaypointTerrainHeight=1.17549435e-38f;

void vecCalcAnglesToPoint(Vec *from,Vec *to,Angles *anglesOut)
{
    Vec delta;
    if (from && to && anglesOut) {
        delta.x=to->x-from->x; delta.y=to->y-from->y; delta.z=to->z-from->z;
        vecDirectionToPitchYaw(&delta,&anglesOut->named);
    }
}

s32 scptRestoreActorPartRotationAxis(Actor *work,s32 axis)
{
    Context *context=work->scriptContext;
    ModelPart *transform;
    s32 remaining,absolute;
    if (!context->taggedPart) return 1;
    transform=context->taggedPart->part;
    if (context->taggedPart->part) {
        remaining=context->partRotationOffsets[axis]; if (context->partRotationOffsets[axis]==0) return 0;
        if (remaining>0) { context->partRotationOffsets[axis]-=728; transform->rotation.v[axis]-=728; }
        else { context->partRotationOffsets[axis]+=728; transform->rotation.v[axis]+=728; }
        remaining=context->partRotationOffsets[axis]; absolute=remaining;
        if (absolute<0) absolute=-absolute;
        if (absolute<728) { transform->rotation.v[axis]-=remaining; context->partRotationOffsets[axis]=0; return 0; }
    }
    return 1;
}

/* NON_MATCHING: scptStepActorPartTurnAxis - Model/actor/phase GPRs and difference operands differ; the exact 728 boundary and null-transform return are retained. */
s32 scptStepActorPartTurnAxis(Actor *work,s32 axis)
{
    Context *context=work->scriptContext;
    Actor *actor=context->actor;
    ModelPart *transform;
    s32 difference,absolute;
    if (!context->taggedPart) return 1;
    if (context->partTurnProgress[axis]==T(actor)[axis]) return 1;
    transform=context->taggedPart->part;
    if (transform) {
        difference=T(actor)[axis]-context->partTurnProgress[axis]; absolute=difference;
        if (absolute<0) absolute=-absolute;
        if (absolute>728) {
            transform->rotation.v[axis]+=D(actor)[axis]; context->partTurnProgress[axis]+=D(actor)[axis]; return 0;
        }
        transform->rotation.v[axis]+=difference; context->partTurnProgress[axis]=T(actor)[axis];
    }
    return 1;
}

/* NON_MATCHING: scptBeginActorPartTurnAxis - The wrapped angle needs an extra move after local-versus-parameter probes; 32768 stays a positive stored word with negative signed-short direction. */
void scptBeginActorPartTurnAxis(Actor *work,s32 angle,s32 axis)
{
    Context *context=work->scriptContext;
    Actor *actor=context->actor;
    ModelPart *transform=context->taggedPart->part;
    if (transform) {
        angle=(u16)(angle-transform->rotation.v[axis]); if (angle>32768) angle-=65536;
        context->partTurnProgress[axis]=0; T(actor)[axis]=angle;
        if ((s16)angle>0) D(actor)[axis]=728;
        else if ((s16)angle<0) D(actor)[axis]=-728;
    }
}

/* NON_MATCHING: scptBeginClampedActorPartTurn - Angle/limit pointer GPRs and branch layout differ; all three signed-degree clamps and zero-angle negative-step behavior agree. */
s32 scptBeginClampedActorPartTurn(Actor *work,Angles *angles)
{
    Angles limits=scptActorPartTurnLimitsDegrees.angles;
    Context *context;
    Actor *actor;
    ModelPart *transform;
    u32 axis;
    s32 difference,lowerLimit,upperLimit;
    if (!lbl_80347450) return 0;
    context=work->scriptContext; actor=context->actor;
    if (!context->taggedPart) return 0;
    transform=context->taggedPart->part; if (!transform) return 0;
    for (axis=0;axis<3;axis++) {
        angles->v[axis]=(u16)(angles->v[axis]-R(actor)[axis]-transform->rotation.v[axis]);
        if (angles->v[axis]>32768) angles->v[axis]-=65536;
        lowerLimit=(s32)(182.04445f*(f32)-limits.v[axis]);
        if (transform->rotation.v[axis]+angles->v[axis]<lowerLimit) angles->v[axis]=lowerLimit-transform->rotation.v[axis];
        upperLimit=(s32)(182.04445f*(f32)limits.v[axis]);
        if (transform->rotation.v[axis]+angles->v[axis]>upperLimit) angles->v[axis]=upperLimit-transform->rotation.v[axis];
        context->partTurnProgress[axis]=0; T(actor)[axis]=angles->v[axis]; difference=-728;
        if ((s16)angles->v[axis]>0) difference=728;
        D(actor)[axis]=difference;
    }
    return 1;
}

#define MAX_DIFFERENCE(axis) do { \
    difference=__abs((s16)(toAngles->v[axis]-fromAngles->v[axis])); \
    if ((s16)maximum>(s16)difference) difference=maximum; \
    maximum=difference; \
} while (0)
/* NON_MATCHING: calcAngleTurnSteps - Maximum and absolute-difference GPRs/branches differ after loop, macro and typed-inline maximum probes; signed-short overflow and division by 2184 are retained. */
s32 calcAngleTurnSteps(Angles *fromAngles,Angles *toAngles)
{
    s32 maximum,difference,result=1;
    if (fromAngles && toAngles) {
        maximum=0; MAX_DIFFERENCE(0); MAX_DIFFERENCE(1); MAX_DIFFERENCE(2);
        result=(s16)maximum/2184;
    }
    return result;
}

/* NON_MATCHING: scptComputeActorTurnSteps - Walked work bases are coalesced and redundant increments removed; duration clamping, short division and minimum-step fallback agree. */
void scptComputeActorTurnSteps(Actor *actor,s32 frames) { COMPUTE_STEPS(actor,frames); }

#pragma dont_inline on

#pragma dont_inline off
/* NON_MATCHING: scptStepActorTurn - Inlined axis-loop GPRs and boolean handling differ; all axis updates, model synchronization and completion-speed store are reviewed. */
s32 scptStepActorTurn(Actor *actor,f32 restoredMotionSpeed)
{
    s32 done=1,axisDone,axis;
    if (actor) {
        for (axis=0;axis<3;axis++) { STEP_AXIS(axisDone,actor,axis); done=axisDone?!!done:0; }
        SYNC(actor); if (done) actor->motionSpeed=restoredMotionSpeed;
    }
    return done;
}

#pragma dont_inline on

#pragma dont_inline off
/* NON_MATCHING: scptBeginActorTurn - Walked axis bases and fallback temporaries are coalesced after macro/inline and signed-duration probes. */
void scptBeginActorTurn(Actor *actor,Angles *target,s32 frames,f32 *savedSpeed)
{
    if (actor) {
        memset(&actor->rotationStep,0,12); actor->velocity.x=actor->velocity.y=actor->velocity.z=0.0f;
        R(actor)[0]=(s16)R(actor)[0]; R(actor)[1]=(s16)R(actor)[1]; R(actor)[2]=(s16)R(actor)[2];
        T(actor)[0]=(s16)target->v[0]; T(actor)[1]=(s16)target->v[1]; T(actor)[2]=(s16)target->v[2];
        COMPUTE_STEPS(actor,frames);
        if (savedSpeed) *savedSpeed=actor->motionSpeed;
        actor->motionSpeed*=0.5f;
    }
}

#pragma dont_inline on

void actorSyncColliderTransform(Actor *actor) { SYNC(actor); }

#define SWAP_WORD(value) (((value)>>24)|(((value)>>8)&0xFF00)|(((value)<<8)&0xFF0000)|((value)<<24))
ModelNode *mldFindNodeBySpecularColor(ModelNode *node,u32 colorRgb)
{
    ModelNode *found=0;
    struct scptPathMaterialChunk *material;
    u32 specularRgb;
    if (node) {
        if (node->chunkModel) {
            material=mldFindPolygonChunkInRange(node->chunkModel->polygonChunks,20,23);
            if (material) {
                specularRgb=0;
                switch ((u8)material->kind) {
                case 20: specularRgb=SWAP_WORD(material->colors[0])&0xFFFFFF; break;
                case 21: case 22: specularRgb=SWAP_WORD(material->colors[1])&0xFFFFFF; break;
                case 23: specularRgb=SWAP_WORD(material->colors[2])&0xFFFFFF; break;
                }
                if (specularRgb==colorRgb) found=node;
            }
        }
        if (!found && node->sibling) found=mldFindNodeBySpecularColor(node->sibling,colorRgb);
        if (!found && node->child) found=mldFindNodeBySpecularColor(node->child,colorRgb);
    }
    return found;
}

void scptResetActorPartPitchYaw(Actor *work)
{
    Context *context=work->scriptContext;
    if (context && context->taggedPart && context->taggedPart->part) {
        context->taggedPart->part->rotation.v[0]-=context->partRotationOffsets[0];
        context->taggedPart->part->rotation.v[1]-=context->partRotationOffsets[1];
        context->partRotationOffsets[0]=context->partRotationOffsets[1]=context->partTurnProgress[0]=context->partTurnProgress[1]=0;
    }
}

s32 actorSetGroundObjectById(Actor *actor,s32 ground)
{
    if (actor && actor->ground) return collisionSnapPointToObjectSurface(&P(actor),actor->ground,65535,(u16)ground);
    return 0;
}

TextureEntry *actorFindResourceTextureByIndex(Actor *work,u32 index)
{
    TextureList *bank=work->resource->textures;
    Actor *next;
    if (index<bank->count) return &bank->entries[index];
    for (next=work->next;next;next=next->next) {
        bank=next->resource->textures; if (index<bank->count) return &bank->entries[index];
    }
    return 0;
}

TextureEntry *actorFindTextureByNamePrefix(Actor *work,TextureEntry *query)
{
    Actor *next;
    TextureList *bank;
    TextureEntry *entry;
    u32 i;
    for (i=0;i<work->textures->count;i++) {
        bank=work->textures; entry=&bank->entries[i];
        if (strncmp(entry->name,query->name,strlen(entry->name))==0) return entry;
    }
    for (next=work->next;next;next=next->next) {
        for (i=0;i<next->textures->count;i++) {
            bank=next->textures; entry=&bank->entries[i];
            if (strncmp(entry->name,query->name,strlen(entry->name))==0) return entry;
        }
    }
    return 0;
}

/* NON_MATCHING: mldFindModelTextureListByIndex - The fallback bank index uses addi/lwzx instead of add/lwz; signed upper-bound-only lookup and texture-list offset are preserved. */
scptPathModelTextureList *mldFindModelTextureListByIndex(Actor *work,s32 index)
{
    scptPathModelResourceList *bank=work->resource->models;
    ModelResource *entry;
    Actor *next;
    if (bank->count>index) entry=bank->entries[index]; else entry=0;
    if (entry) return &entry->textureList;
    for (next=work->next;next;next=next->next) {
        bank=next->resource->models;
        if (bank->count>index) entry=bank->entries[index]; else entry=0;
        if (entry) return &entry->textureList;
    }
    return 0;
}

/* NON_MATCHING: mldFindModelChunkByIndex - The fallback bank index uses addi/lwzx instead of add/lwz; signed bounds, null entries and ordered fallback lookup are preserved. */
u32 mldFindModelChunkByIndex(Actor *work,s32 index)
{
    scptPathModelResourceList *bank=work->resource->models;
    ModelResource *entry;
    Actor *next;
    if (bank->count>index) entry=bank->entries[index]; else entry=0;
    if (entry) return entry->modelChunk;
    for (next=work->next;next;next=next->next) {
        bank=next->resource->models;
        if (bank->count>index) entry=bank->entries[index]; else entry=0;
        if (entry) return entry->modelChunk;
    }
    return 0;
}

#pragma dont_inline off
/* NON_MATCHING: actorRecordModelWithMotionOffset - FP-add GPRs and backup load/store scheduling differ; the volatile float backup preserves the original stack round trip and all restored fields. */
void actorRecordModelWithMotionOffset(Actor *work)
{
    Pose poseOffset,savedPose;
    volatile Vec savedAttachmentPosition;
    s32 rotationX,rotationY,rotationZ;
    void *savedModel;
    s16 savedUseOffsetTransform,savedBillboardMode;
    if (work && (savedModel=work->model)!=0) {
        memCopy(&savedPose,&work->pose,36);
        savedAttachmentPosition.y=work->attachmentPosition.y; savedAttachmentPosition.z=work->attachmentPosition.z; savedAttachmentPosition.x=work->attachmentPosition.x;
        rotationX=work->attachmentRotation.v[0]; rotationY=work->attachmentRotation.v[1]; rotationZ=work->attachmentRotation.v[2];
        motionSamplePoseOffset(&poseOffset,work,work->motion,work->motionFrame);
        { f32 x=P(work).x+poseOffset.position.x,y=P(work).y+poseOffset.position.y,z=P(work).z+poseOffset.position.z;
          P(work).z=z; P(work).y=y; P(work).x=x; }
        R(work)[0]+=poseOffset.rotation.v[0]; R(work)[1]+=poseOffset.rotation.v[1]; R(work)[2]+=poseOffset.rotation.v[2];
        savedUseOffsetTransform=work->useOffsetTransform; savedBillboardMode=work->billboardMode; work->useOffsetTransform=1; work->billboardMode=0;
        actorRecordModelWithCurrentState(work); work->useOffsetTransform=savedUseOffsetTransform; work->billboardMode=savedBillboardMode;
        work->attachmentPosition.z=savedAttachmentPosition.z; work->attachmentPosition.y=savedAttachmentPosition.y; work->attachmentPosition.x=savedAttachmentPosition.x;
        work->attachmentRotation.v[0]=rotationX; work->attachmentRotation.v[1]=rotationY; work->attachmentRotation.v[2]=rotationZ;
        memCopy(&work->pose,&savedPose,36); work->model=savedModel;
    }
}

#pragma dont_inline on

__declspec(section ".sdata2") const f32 lbl_8034AB04=0.0f;
