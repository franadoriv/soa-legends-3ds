#include "game/field/fld_man.h"

#pragma dont_inline on

/* [V] Complete reference range: 800F1DB4-800F8A50. The typed local helpers
 * below expand the repeated inline sequences visible in the reference. */
typedef fldManWork Work;
typedef fldManVector Vec;
typedef fldManAngles Angles;
typedef fldManRecord Resource;
typedef fldManGroundContact Probe;
typedef f32 Matrix[4][4];

extern s32 lbl_80347530, lbl_80347544, lbl_80347578;
extern s32 rand(void);
extern f64 __fabs(f64);
extern void memFreeField(void *);
extern s32 scptTskInit(UnkTask *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void fldActorSetCameraPreset(s32, Work *);
extern void fldActorDrawShadow(Work *);
extern s32 scptTskUpdateActor(Work *);
extern void scptTskSetActorCallback(Work *, s32, s32 (*)(UnkTask *));
extern void scptTskReleaseActor(Work *);
extern s32 fldEnvUpdateActorVisibility(Work *);
extern void calcRotatedOffsetXYZ(Angles *, Vec *, f32);
extern s32 hasPassedTargetXZ(Vec *, Vec *, Vec *);
extern s32 vecIsWithinDistanceXZ(Vec *, Vec *, f32);
extern void calcAnglesFromPointToPoint(Vec *, Vec *, Angles *);
extern void vecRotateXYZ(Vec *, Vec *, s32, s32, s32);
extern f32 vecDistanceXZOrZero(Vec *, Vec *);
extern f32 vec3DistanceOrZero(Vec *, Vec *);
extern void mathTransformPointChecked(Matrix, Vec *, Vec *);
extern void fldActorGetRecordAngles(Work *, Angles *);
extern void fldActorDrawCurrentMotion(Work *);
extern void fldActorResetMotionBlendState(Work *);
extern void animStartMotion(Work *, u32);
extern f32 fldActorGetScaledParameterAlt(Work *, u32);
extern void *fldActorGetRecordMotion(Work *, u32);
extern void fldActorSyncColliderTransform(Work *);
extern s32 fldActorHasRecordMotions(Work *);
extern s32 fldActorHasParameterCount(Work *, u32);
extern void actorDrawMotion(Work *);
extern void actorDrawStaticModel(Work *);
extern void colliderUpdateWorldShapes(fldManColliderView *);
extern void *colliderFindHitByMaskAndNotify(u32, fldManColliderView *);
extern s32 collisionSnapPointToSurface(Vec *, Probe *);
extern Probe *collisionContactCreate(u16, u16, s32);
extern void texListRelease(fldManTextureList *, s32);
extern void texLoadTexList(fldManTextureList *);
extern void njCalcVector(Matrix, Vec *, Vec *);
extern void njRotateXYZ(Matrix, s32, s32, s32);
extern void njRotateY(Matrix, s32);
extern void njScale(Matrix, f32, f32, f32);
extern f32 njScalor(Vec *);
extern void njUnitMatrix(Matrix);

const Vec fldManPatrolCornerOffsets[8] = {
    {0,0,1}, {1,0,1}, {1,0,0}, {0,0,0},
    {0,0,1}, {-1,0,1}, {-1,0,0}, {0,0,0}
};
const Vec fldManDefaultCornerOffset = {0,0,0};
const Vec fldManStationaryProbeOffset = {0,0,0};
const struct { Vec offset; u32 unkC; } fldManProbeForwardDefault = {{0,0,3},0};
#pragma force_active on
Vec fldManHomeProbeOffset = {0,0,0};
Angles fldManMovementAngles = {0,0,0};
Vec fldManDirectionProbeOffset = {0,0,0};
Vec fldManLinePatrolOffset = {0,0,0};
#pragma force_active off

#define COPY_VEC(dst,src) do { (dst).x=(src).x; (dst).y=(src).y; (dst).z=(src).z; } while (0)
#define ZERO_VELOCITY(w) do { (w)->velocity.x=0.0f; (w)->velocity.y=0.0f; (w)->velocity.z=0.0f; } while (0)
#define VALID_MOTION(w,out) do { \
    (out)=0; \
    if ((w) && fldActorHasRecordMotions(w) && fldActorHasParameterCount(w,14)) (out)=1; \
} while (0)
#define SET_MOTION(w,idx) do { \
    u8 motionIndex=(idx); \
    if (w) { (w)->motionIndex=motionIndex; animStartMotion(w,(w)->motionIndex); } \
} while (0)
#define CHANGE_MOTION(w,idx) do { \
    u8 motionIndex=(idx); \
    if ((w) && motionIndex!=(w)->motionIndex) { \
        if (w) { (w)->motionIndex=motionIndex; animStartMotion(w,(w)->motionIndex); } \
    } \
} while (0)
#define DEFAULT_MOTION(w) ((w) ? (w)->defaultMotionIndex : 1)
#define UPDATE_ANIMATION(w) do { \
    if (w) { \
        if (fldActorHasParameterCount(w,14) && (w)->record->parameters->motionMode==0) { \
            if (w) { fldActorDrawShadow(w); actorDrawMotion(w); } \
        } else { if (w) { fldActorDrawShadow(w); fldActorDrawCurrentMotion(w); } } \
    } \
} while (0)
#define FINAL_ANIMATION(w) do { \
    if (w) { fldActorHasRecordMotions(w); fldActorHasParameterCount(w,14); \
        if (w) { fldActorDrawShadow(w); actorDrawStaticModel(w); } } \
} while (0)
#define RESUME_ANIMATION(w) do { \
    if (w) { \
        if ((w)->previousMotion==(w)->motion) (w)->motionFrame=(w)->previousMotionFrame; \
        else if (!fldActorHasParameterCount(w,14) || (w)->record->parameters->motionMode!=0) fldActorResetMotionBlendState(w); \
    } \
} while (0)
#define BLEND_DEFAULT(w) do { \
    u8 motionIndex=DEFAULT_MOTION(w); \
    if (w) { \
        if (motionIndex!=(w)->motionIndex) { \
            (w)->motionIndex=motionIndex; (w)->motionFrame=0.0f; (w)->motionBlend=0.0f; \
            (w)->motionWrapped=0; (w)->motionBlendComplete=0; (w)->motion=fldActorGetRecordMotion(w,motionIndex); \
        } \
        RESUME_ANIMATION(w); \
    } \
} while (0)
#define DEC_SHORT(field) do { s16 timer=(field); if (timer>0) --timer; (field)=timer; } while (0)
#define DEC_WORD(field) do { s32 timer=(field); if (timer>0) --timer; (field)=timer; } while (0)

#pragma dont_inline off

static inline s32 turnDirection(Work *work, s32 step)
{
    s32 delta=0;
    if (work) {
        s16 difference=work->targetAngles.y-work->angles.y;
        if (difference<0) delta=-step;
        else if (difference>0) delta=step;
    }
    return delta;
}

void fldManStartTurnToYaw(Work *work, s16 yaw, s32 step, f32 *savedSpeed)
{
    if (work) {
        work->angularStep.x=0; work->angularStep.y=0; work->angularStep.z=0;
        ZERO_VELOCITY(work);
        work->angles.y=(s16)work->angles.y;
        work->targetAngles.x=work->angles.x;
        work->targetAngles.y=work->angles.y;
        work->targetAngles.z=work->angles.z;
        work->targetAngles.y=yaw;
        work->angularStep.y=turnDirection(work,step);
        if (savedSpeed) *savedSpeed=work->motionSpeed;
        work->motionSpeed*=lbl_80349A38;
    }
}

#pragma dont_inline on

/* The original keeps explicit nullable address checks in its inline helpers. */
#pragma dont_inline off

static inline s32 testPoint(Vec *point, Probe *probe)
{
    s32 hit=0;
    if (point && probe && collisionSnapPointToSurface(point,probe)==1 && (probe->surfaceFlags&0x2800)!=0x2800) hit=1;
    return hit;
}

/* NON_MATCHING: fldManCanMoveToOffset - saved-rotation/result registers, nullable local-point guards and fan-loop scheduling differ. */
s32 fldManCanMoveToOffset(Work *work, Angles *angles, Vec *offset)
{
    Matrix matrix;
    Probe savedProbe;
    Vec candidate, test, transformed;
    Vec forward=fldManProbeForwardDefault.offset;
    s32 savedPitch,savedYaw,savedRoll,hit;
    s32 result=0;
    if (work && work->collider && work->groundContact && angles && offset) {
        Vec *position=work->collider->position;
        Angles *rotation=work->collider->angles;
        f32 savedX=position->x, savedY=position->y, savedZ=position->z;
        savedPitch=rotation->x; savedYaw=rotation->y; savedRoll=rotation->z;
        savedProbe=*work->groundContact;
        njUnitMatrix(matrix);
        njRotateXYZ(matrix,angles->x,angles->y,angles->z);
        mathTransformPointChecked(matrix,offset,&transformed);
        candidate.x=work->position.x+transformed.x;
        candidate.y=work->position.y+transformed.y;
        candidate.z=work->position.z+transformed.z;
        COPY_VEC(*work->collider->position,candidate);
        work->collider->angles->x=angles->x;
        work->collider->angles->y=angles->y;
        work->collider->angles->z=angles->z;
        colliderUpdateWorldShapes(work->collider);
        if (!colliderFindHitByMaskAndNotify(0x2800,work->collider)) {
            hit=testPoint(&candidate,work->groundContact);
            if (hit) {
                f32 length=njScalor(offset);
                s32 sampleIndex;
                if (0.0f!=length) {
                    forward.x=3.0f*offset->x/length;
                    forward.y=3.0f*offset->y/length;
                    forward.z=3.0f*offset->z/length;
                }
                njRotateY(matrix,-0x2000);
                for (sampleIndex=0;sampleIndex<5;++sampleIndex) {
                    mathTransformPointChecked(matrix,&forward,&transformed);
                    test.x=candidate.x+transformed.x;
                    test.y=candidate.y+transformed.y;
                    test.z=candidate.z+transformed.z;
                    hit=testPoint(&test,work->groundContact);
                    if (!hit) break;
                    njRotateY(matrix,0xCCC);
                }
                if (sampleIndex==5) result=1;
            }
        }
        *work->groundContact=savedProbe;
        work->collider->position->x=savedX;
        work->collider->position->y=savedY;
        work->collider->position->z=savedZ;
        work->collider->angles->x=savedPitch;
        work->collider->angles->y=savedYaw;
        work->collider->angles->z=savedRoll;
        colliderUpdateWorldShapes(work->collider);
    }
    return result;
}

#pragma dont_inline on

/* NON_MATCHING: fldManGetPatrolCorner - matrix and placement text agrees; unsigned-conversion/scale pool associations differ. */
void fldManGetPatrolCorner(Work *work, u8 cornerIndex, Vec *outputPosition)
{
    Matrix matrix;
    Vec offset;
    Angles angles;
    f32 scale;
    if (!work) return;
    { u32 radius=work->record->parameters->rangeQuarterUnits; scale=4.0f*radius; }
    if (!fldActorHasParameterCount(work,14)) { COPY_VEC(*outputPosition,work->position); return; }
    cornerIndex=(s32)cornerIndex%4;
    switch ((s32)work->record->parameters->behaviorKind) {
    case 5: case 6: offset=fldManPatrolCornerOffsets[cornerIndex+4]; break;
    case 7: case 8: offset=fldManPatrolCornerOffsets[cornerIndex]; break;
    default: offset=fldManDefaultCornerOffset; break;
    }
    njUnitMatrix(matrix);
    fldActorGetRecordAngles(work,&angles);
    njRotateXYZ(matrix,angles.x,angles.y,angles.z);
    njScale(matrix,scale,scale,scale);
    njCalcVector(matrix,&offset,&offset);
    outputPosition->x=work->record->homePosition.x+offset.x;
    outputPosition->y=work->record->homePosition.y+offset.y;
    outputPosition->z=work->record->homePosition.z+offset.z;
}

#define PICK_MOTION(w,start,out) do { \
    u8 motionList[5]; u32 motionCount; (out)=0; motionCount=0; \
    if (fldActorHasRecordMotions(w)) { \
        s32 motionLimit=5; s32 available=(w)->record->motions->count-(start); \
        if (available<=5) motionLimit=available; \
        if (motionLimit>0) { \
            s32 motionEnd=motionLimit+(start)-1; u8 motionId; u8 *motionSlot=motionList; \
            motionCount=0; \
            for (motionId=(start); motionId<=motionEnd; ++motionId) { \
                if ((w)->record->motions->entries[motionId]) { *motionSlot++=motionId; ++motionCount; } \
            } \
        } \
    } \
    if (motionCount) (out)=motionList[(u32)(motionCount*(0.000030517578f*rand()))]; \
} while (0)
#define RANDOM_MOTION(w,start,out) do { \
    (out)=0; \
    if (0.000030517578f*rand()<0.5f) { \
        (out)=0; if (fldActorHasRecordMotions(w)) { PICK_MOTION(w,start,out); } \
    } \
} while (0)
#define START_RANDOM(w,idx) do { \
    u8 selectedMotion=(idx); \
    if (w) { ZERO_VELOCITY(w); CHANGE_MOTION(w,selectedMotion); } \
} while (0)
#define MOVE_STEP(w,out) do { \
    (out)=0; \
    if (w) { \
        f32 savedY=(w)->position.y, savedZ=(w)->position.z, savedX=(w)->position.x; \
        (w)->position.x+= (w)->velocity.x; (w)->position.y+=(w)->velocity.y; (w)->position.z+=(w)->velocity.z; \
        fldActorSyncColliderTransform(w); (out)=fldManCanMoveToOffset(w,&(w)->angles,(Vec *)&fldManStationaryProbeOffset); \
        if (!(out)) { (w)->position.x=savedX; (w)->position.y=savedY; (w)->position.z=savedZ; fldActorSyncColliderTransform(w); } \
    } \
} while (0)
#define SET_VELOCITY(w,rotation) do { \
    if (w) { if (rotation) { calcRotatedOffsetXYZ(rotation,&(w)->velocity,(w)->movementSpeed); (w)->velocity.y=0.0f; } } \
} while (0)
#define CHECK_DIRECTION(w,angle,out) do { \
    f32 directionSpeed=(w)->movementSpeed; (out)=0; \
    if (w) { fldManDirectionProbeOffset.z=directionSpeed; \
        if (fldManCanMoveToOffset(w,angle,&fldManDirectionProbeOffset)) (out)=1; } \
} while (0)
#define TEST_DIRECTION_WITH(w,idx,stride,out,angles) do { \
    u8 directionIndex=(idx); (out)=0; \
    if ((w) && (w)->record) { \
        s32 directionClear; \
        fldActorGetRecordAngles(w,angles); (angles)->y+=directionIndex*(stride); \
        CHECK_DIRECTION(w,angles,directionClear); if (directionClear) (out)=1; \
    } \
} while (0)
#define TEST_DIRECTION(w,idx,stride,out) do { \
    Angles directionAngles; TEST_DIRECTION_WITH(w,idx,stride,out,&directionAngles); \
} while (0)
#define TEST_QUARTER_WITH(w,idx,out,angles) do { \
    u8 directionIndex=(idx); (out)=0; \
    if ((w) && fldActorHasParameterCount(w,14)) { \
        s32 directionSign; s32 directionClear; Resource *directionResource=(w)->record; \
        switch (directionResource->parameters->behaviorKind) { \
        case 5: case 6: directionSign=-1; break; \
        case 7: case 8: directionSign=1; break; default: directionSign=1; break; } \
        (out)=0; \
        if ((w) && directionResource) { \
            fldActorGetRecordAngles(w,angles); \
            (angles)->y+=(s32)(182.04445f*((360.0f*directionSign)*0.25f))*directionIndex; \
            CHECK_DIRECTION(w,angles,directionClear); if (directionClear) (out)=1; \
        } \
    } \
} while (0)
#define ROTATE_STEP(w,out) do { \
    (out)=0; \
    if (w) { \
        s16 remaining; (w)->angles.y+=(w)->angularStep.y; remaining=(w)->targetAngles.y-(w)->angles.y; \
        if (((w)->angularStep.y>0 && remaining<=0) || ((w)->angularStep.y<=0 && remaining>=0)) { \
            (w)->angles.x=(w)->targetAngles.x; (w)->angles.y=(w)->targetAngles.y; (w)->angles.z=(w)->targetAngles.z; (out)=1; } \
    } \
} while (0)
#define DAMP_TURN(w) do { \
    if ((w) && (w)->angularStep.y!=0) { \
        s32 reduced=(s32)((w)->angularStep.y-0.016666668f*(w)->angularStep.y); \
        if (!reduced) reduced=(w)->angularStep.y; (w)->angularStep.y=reduced; } \
} while (0)
#define UPDATE_TURN(w,speed,out) do { \
    f32 turnSpeed=(speed); (out)=1; \
    if (w) { ROTATE_STEP(w,out); fldActorSyncColliderTransform(w); DAMP_TURN(w); UPDATE_ANIMATION(w); \
        if (out) (w)->motionSpeed=turnSpeed; } \
} while (0)
#define UPDATE_PROBE(w) do { \
    Probe *updatedProbe=(w)->groundContact; if (&(w)->position && updatedProbe) collisionSnapPointToSurface(&(w)->position,updatedProbe); \
} while (0)

/* NON_MATCHING: fldManUpdateCornerPatrol - inlined motion selection and update temporaries, branch joins and turn registers differ. */
void fldManUpdateCornerPatrol(Work *work)
{
    Vec nextTarget;
    Angles targetAngles, directionAngles;
    if (!work) return;
    switch (work->behaviorState) {
    case 0:
    {
        s32 valid;
        VALID_MOTION(work,valid);
        if (!valid) { work->behaviorState=10; break; }
        SET_MOTION(work,(u8)work->movementMotionIndex);
        work->routeIndexOrResumeState=0;
        fldManGetPatrolCorner(work,work->routeIndexOrResumeState,&work->movementReference);
        work->randomMotionTimer=90; work->behaviorState=1;
        /* fall through */

    }
    case 1:
    {
        s32 clear;
        TEST_QUARTER_WITH(work,work->routeIndexOrResumeState,clear,&directionAngles);
        if (!clear) { UPDATE_ANIMATION(work); work->behaviorState=3; break; }
        SET_VELOCITY(work,&work->angles);
        CHANGE_MOTION(work,(u8)work->movementMotionIndex);
        work->behaviorState=2;
        /* fall through */

    }
    case 2:
    {
        s32 clear;
        u8 motion;
        DEC_SHORT(work->randomMotionTimer);
        motion=0;
        if (work->randomMotionTimer<=0) { RANDOM_MOTION(work,40,motion); }
        if (motion) { START_RANDOM(work,motion); work->behaviorState=6; }
        else {
            MOVE_STEP(work,clear);
            if (!clear) work->behaviorState=3;
            else if (hasPassedTargetXZ(&work->position,&work->movementReference,&work->velocity)) {
                u8 direction=4;
                if (work) {
                    u8 old=work->routeIndexOrResumeState;
                    direction=(old+1)%4;
                    fldManGetPatrolCorner(work,direction,&nextTarget);
                    if (vecIsWithinDistanceXZ(&work->position,&nextTarget,work->movementSpeed*0.5f)) direction=old;
                }
                if (direction==4) work->behaviorState=10;
                else { work->routeIndexOrResumeState=direction; work->behaviorState=8; }
            }
        }
        UPDATE_PROBE(work);
        if (work->randomMotionTimer<=0) work->randomMotionTimer=90;
        UPDATE_ANIMATION(work);
        break;

    }
    case 3:
    {
        CHANGE_MOTION(work,DEFAULT_MOTION(work));
        ZERO_VELOCITY(work); work->idleTimer=90; work->behaviorState=4;
        /* fall through */

    }
    case 4:
    {
        UPDATE_ANIMATION(work); DEC_SHORT(work->randomMotionTimer); DEC_WORD(work->idleTimer);
        if (work->idleTimer<=0) { work->motionWrapped=0; work->behaviorState=5; }
        break;

    }
    case 5:
    {
        u8 motion;
        UPDATE_ANIMATION(work); DEC_SHORT(work->randomMotionTimer);
        if (!work->motionWrapped) break;
        motion=0;
        if (work->randomMotionTimer<=0) { RANDOM_MOTION(work,40,motion); }
        if (motion) { START_RANDOM(work,motion); work->behaviorState=6; }
        else { work->randomMotionTimer=90; work->behaviorState=1; }
        break;

    }
    case 6:
    {
        u8 motion;
        UPDATE_ANIMATION(work); DEC_SHORT(work->randomMotionTimer);
        if (!work->motionWrapped) break;
        motion=0;
        if (work->randomMotionTimer<=0) { RANDOM_MOTION(work,40,motion); }
        if (motion) { START_RANDOM(work,motion); }
        else { work->randomMotionTimer=90; work->behaviorState=1; }
        break;

    }
    case 7:
    {
        s32 valid;
        VALID_MOTION(work,valid);
        if (!valid) { work->behaviorState=10; break; }
        BLEND_DEFAULT(work); work->randomMotionTimer=90; work->behaviorState=8;
        /* fall through */

    }
    case 8:
    {
        if (work) {
            fldManGetPatrolCorner(work,work->routeIndexOrResumeState,&work->movementReference);
            calcAnglesFromPointToPoint(&work->position,&work->movementReference,&targetAngles);
            fldManStartTurnToYaw(work,targetAngles.y,0x888,&work->savedTurnMotionSpeed);
        }
        work->behaviorState=9;
        /* fall through */

    }
    case 9:
    {
        s32 reached;
        u8 motion;
        UPDATE_TURN(work,work->savedTurnMotionSpeed,reached);
        if (!reached) break;
        if (!vecIsWithinDistanceXZ(&work->position,&work->record->homePosition,work->movementSpeed*0.5f)) { work->behaviorState=1; break; }
        work->position.x=work->record->homePosition.x;
        work->position.y=work->record->homePosition.y;
        work->position.z=work->record->homePosition.z;
        RANDOM_MOTION(work,45,motion);
        if (!motion) { work->behaviorState=1; break; }
        CHANGE_MOTION(work,motion); work->behaviorState=6;
        break;

    }
    case 10: default:
    {
FINAL_ANIMATION(work); break;
    }

    }
}

#define LINE_TARGET_WITH(w,idx,out,angles,offset) do { \
    u8 targetIndex=(idx); \
    if (w) { \
        if (!fldActorHasParameterCount(w,14)) { COPY_VEC(*(out),(w)->position); } \
        else if (targetIndex==1) { COPY_VEC(*(out),(w)->record->homePosition); } \
        else { \
            Resource *targetResource; f32 radius; \
            fldActorGetRecordAngles(w,angles); targetResource=(w)->record; \
            radius=4.0f*targetResource->parameters->rangeQuarterUnits; \
            if (angles) { fldManLinePatrolOffset.z=radius; \
                vecRotateXYZ(&fldManLinePatrolOffset,offset,(angles)->x,(angles)->y,(angles)->z); \
                (out)->y=0.0f; (out)->x=targetResource->homePosition.x+(offset)->x; \
                (out)->z=targetResource->homePosition.z+(offset)->z; } \
        } \
    } \
} while (0)
#define LINE_TARGET(w,idx,out) do { \
    Angles targetAngles; Vec targetOffset; LINE_TARGET_WITH(w,idx,out,&targetAngles,&targetOffset); \
} while (0)
#define OTHER_LINE(w,old,out) do { \
    u8 previousDirection=(old); (out)=2; \
    if (w) { Vec otherTarget; (out)=!previousDirection; \
        LINE_TARGET(w,out,&otherTarget); \
        if (vecIsWithinDistanceXZ(&(w)->position,&otherTarget,(w)->movementSpeed*0.5f)) (out)=previousDirection; \
    } \
} while (0)

/* NON_MATCHING: fldManChooseLineDirection - line-target local layout, address guards and alternate-direction register lifetimes differ. */
u8 fldManChooseLineDirection(Work *work, u8 lineDirection)
{
    Vec otherTarget;
    u8 result=2;
    s32 clear;
    if (work && work->record) {
        TEST_DIRECTION(work,lineDirection,0x8000,clear);
        if (clear) result=lineDirection;
        else if (0.000030517578f*rand()<0.5f) {
            u8 direction;
            direction=2;
            if (work) {
                direction=!lineDirection; LINE_TARGET(work,direction,&otherTarget);
                if (vecIsWithinDistanceXZ(&work->position,&otherTarget,work->movementSpeed*0.5f)) direction=lineDirection;
            }
            TEST_DIRECTION(work,direction,0x8000,clear);
            if (clear) result=direction;
        }
    }
    return result;
}

/* NON_MATCHING: fldManUpdateLinePatrol - shared movement/result registers, line-target guards and animation branch joins differ. */
void fldManUpdateLinePatrol(Work *work)
{
    Vec otherTarget, turnPosition;
    Angles turnAngles, initAngles, walkAngles, otherAngles, turnSourceAngles, afterTurnAngles;
    Vec initOffset, otherOffset, turnOffset, afterTurnOffset;
    if (!work) return;
    switch (work->behaviorState) {
    case 0:
    {
        s32 valid;
        VALID_MOTION(work,valid);
        if (!valid) { work->behaviorState=10; break; }
        SET_MOTION(work,(u8)work->movementMotionIndex);
        work->randomMotionTimer=90; work->routeIndexOrResumeState=0;
        if (work) { LINE_TARGET_WITH(work,work->routeIndexOrResumeState,&work->movementReference,&initAngles,&initOffset); }
        work->behaviorState=1;
        /* fall through */

    }
    case 1:
    {
        s32 clear;
        TEST_DIRECTION_WITH(work,work->routeIndexOrResumeState,0x8000,clear,&walkAngles);
        if (!clear) { UPDATE_ANIMATION(work); work->behaviorState=3; break; }
        SET_VELOCITY(work,&work->angles);
        CHANGE_MOTION(work,(u8)work->movementMotionIndex); work->behaviorState=2;
        /* fall through */

    }
    case 2:
    {
        s32 clear;
        u8 motion;
        DEC_SHORT(work->randomMotionTimer); motion=0;
        if (work->randomMotionTimer<=0) { RANDOM_MOTION(work,40,motion); }
        if (motion) { START_RANDOM(work,motion); work->behaviorState=6; }
        else {
            MOVE_STEP(work,clear);
            if (!clear) work->behaviorState=3;
            else if (hasPassedTargetXZ(&work->position,&work->movementReference,&work->velocity)) {
                if (!work->routeIndexOrResumeState) work->routeIndexOrResumeState=1;
                else { work->routeIndexOrResumeState=0;
                    if (vecIsWithinDistanceXZ(&work->position,&work->record->homePosition,work->movementSpeed*0.5f)) {
                        COPY_VEC(work->position,work->record->homePosition);
                    }
                }
                work->behaviorState=8;
            }
        }
        UPDATE_PROBE(work); if (work->randomMotionTimer<=0) work->randomMotionTimer=90;
        UPDATE_ANIMATION(work); break;

    }
    case 3:
    {
        CHANGE_MOTION(work,DEFAULT_MOTION(work)); ZERO_VELOCITY(work);
        work->idleTimer=90; work->behaviorState=4;
        /* fall through */

    }
    case 4:
    {
        UPDATE_ANIMATION(work); DEC_SHORT(work->randomMotionTimer); DEC_WORD(work->idleTimer);
        if (work->idleTimer<=0) { work->motionWrapped=0; work->behaviorState=5; } break;

    }
    case 5:
    {
        u8 motion;
        UPDATE_ANIMATION(work); DEC_SHORT(work->randomMotionTimer);
        if (!work->motionWrapped) break;
        motion=0; if (work->randomMotionTimer<=0) { RANDOM_MOTION(work,40,motion); }
        if (motion) { START_RANDOM(work,motion); work->behaviorState=6; }
        else {
            u8 previousDirection=work->routeIndexOrResumeState;
            u8 direction=2;
            if (work) {
                direction=!previousDirection;
                LINE_TARGET_WITH(work,direction,&otherTarget,&otherAngles,&otherOffset);
                if (vecIsWithinDistanceXZ(&work->position,&otherTarget,work->movementSpeed*0.5f)) direction=previousDirection;
            }
            if (direction==2) { work->behaviorState=10; break; }
            if (direction==work->routeIndexOrResumeState) { work->randomMotionTimer=90; work->behaviorState=1; break; }
            CHANGE_MOTION(work,(u8)work->movementMotionIndex);
            work->routeIndexOrResumeState=direction; work->behaviorState=8;
        }
        break;

    }
    case 6:
    {
        u8 motion;
        UPDATE_ANIMATION(work); DEC_SHORT(work->randomMotionTimer);
        if (!work->motionWrapped) break;
        motion=0; if (work->randomMotionTimer<=0) { RANDOM_MOTION(work,40,motion); }
        if (motion) { START_RANDOM(work,motion); }
        else {
            u8 direction=fldManChooseLineDirection(work,work->routeIndexOrResumeState);
            if (direction==2) { work->behaviorState=3; break; }
            if (direction==work->routeIndexOrResumeState) { work->randomMotionTimer=90; work->behaviorState=1; break; }
            CHANGE_MOTION(work,(u8)work->movementMotionIndex);
            work->routeIndexOrResumeState=direction; work->behaviorState=8;
        }
        break;

    }
    case 7:
    {
        s32 valid;
        VALID_MOTION(work,valid);
        if (!valid) { work->behaviorState=10; break; }
        BLEND_DEFAULT(work); work->randomMotionTimer=90; work->behaviorState=8;
        /* fall through */

    }
    case 8:
    {
        if (work && work->record) {
            u8 direction=work->routeIndexOrResumeState;
            if (direction==1) {
                if (work && work->record && &turnAngles) calcAnglesFromPointToPoint(&work->position,&work->record->homePosition,&turnAngles);
            } else {
                LINE_TARGET_WITH(work,direction,&turnPosition,&turnSourceAngles,&turnOffset);
                calcAnglesFromPointToPoint(&work->position,&turnPosition,&turnAngles);
            }
            fldManStartTurnToYaw(work,turnAngles.y,0x888,&work->savedTurnMotionSpeed);
        }
        work->behaviorState=9;
        /* fall through */

    }
    case 9:
    {
        s32 reached;
        u8 motion;
        UPDATE_TURN(work,work->savedTurnMotionSpeed,reached);
        if (!reached) break;
        if (work) { LINE_TARGET_WITH(work,work->routeIndexOrResumeState,&work->movementReference,&afterTurnAngles,&afterTurnOffset); }
        vecDistanceXZOrZero(&work->position,&work->movementReference);
        if (!work->routeIndexOrResumeState && vecIsWithinDistanceXZ(&work->position,&work->record->homePosition,work->movementSpeed*0.5f)) {
            RANDOM_MOTION(work,45,motion);
            if (motion) { CHANGE_MOTION(work,motion); work->behaviorState=6; break; }
        }
        work->behaviorState=1; break;

    }
    case 10: default:
    {
FINAL_ANIMATION(work); break;
    }

    }
}

#pragma dont_inline off

typedef struct Directions { u8 entries[8]; } Directions;

static inline u32 filterDirections(Directions *source, Directions *target, u8 baseDirection, u8 maxOctantDistance)
{
    u32 count;
    s32 directionIndex;
    if (source && target) {
        u8 *input=source->entries;
        count=0;
        directionIndex=0;
        do {
            f32 difference=(f32)(*input-(s32)baseDirection);
            u32 distance=(u32)(f32)__fabs(difference)%8;
            if (distance>4) distance=8-distance;
            if (distance<=maxOctantDistance) { target->entries[count]=*input; ++count; }
            ++directionIndex; ++input;
        } while (directionIndex<8);
    }
    return count;
}

static inline u8 selectDirection(Directions *input, u8 count)
{
    u8 result=8;
    if (input) {
        u32 selected=(u32)(((s32)count+1)*(0.000030517578f*rand()));
        if (selected<count) result=input->entries[selected];
        else result=8;
    }
    return result;
}

/* NON_MATCHING: fldManPickClearDirectionInRange - filter inlining removes local-array null guards and uses a moving output pointer; register allocation differs. */
u8 fldManPickClearDirectionInRange(Work *work, u8 baseDirection, u8 maxOctantDistance)
{
    u8 result=8;
    if (work && work->record && baseDirection<8) {
        Directions all;
        Directions filtered;
        u32 count;
        s32 clear;
        u8 candidate;
        all.entries[0]=0; all.entries[1]=1; all.entries[2]=2; all.entries[3]=3; all.entries[4]=4; all.entries[5]=5; all.entries[6]=6; all.entries[7]=7;
        count=filterDirections(&all,&filtered,baseDirection,maxOctantDistance);
        candidate=selectDirection(&filtered,count);
        result=candidate;
        if (candidate!=8) { TEST_DIRECTION(work,candidate,0x2000,clear); if (!clear) result=8; }
    }
    return result;
}

/* NON_MATCHING: fldManPickNearbyClearDirection - filter array guards, output-pointer induction and selected-direction register lifetimes differ. */
u8 fldManPickNearbyClearDirection(Work *work, u8 baseDirection)
{
    u8 result=8;
    if (work && work->record && baseDirection<8) {
        Directions all;
        Directions filtered;
        u8 count=8;
        s32 clear;
        u8 candidate;
        all.entries[0]=0; all.entries[1]=1; all.entries[2]=2; all.entries[3]=3; all.entries[4]=4; all.entries[5]=5; all.entries[6]=6; all.entries[7]=7;
        /* [V] The >=0.9 branch retains count 8 without filling filtered.
         * Its stack contents are unspecified in the reference too. */
        if (0.000030517578f*rand()<0.9f) { count=filterDirections(&all,&filtered,baseDirection,1); }
        candidate=selectDirection(&filtered,count);
        result=candidate;
        if (candidate!=8) { TEST_DIRECTION(work,candidate,0x2000,clear); if (!clear) result=8; }
    }
    return result;
}

#pragma dont_inline on

#define AT_RADIUS(w,out) do { \
    (out)=1; \
    if (w) { \
        s32 hasRadius=0; (out)=0; \
        if (fldActorHasParameterCount(w,14) && 0.0f!=4.0f*(w)->record->parameters->rangeQuarterUnits) hasRadius=1; \
        if (hasRadius && vec3DistanceOrZero(&(w)->position,&(w)->record->homePosition)>=4.0f*(w)->record->parameters->rangeQuarterUnits) (out)=1; \
    } \
} while (0)
#define RELATIVE_DIRECTION(w,yaw,out) do { \
    s32 desiredYaw; (out)=0; desiredYaw=(yaw); \
    if (w) { Angles baseAngles; s8 octant; fldActorGetRecordAngles(w,&baseAngles); \
        octant=((desiredYaw-baseAngles.y+0x1000)/0x2000)%8; \
        if (octant<0) octant+=8; (out)=(u8)octant; } \
} while (0)
#define TO_ORIGIN(w,out) do { \
    if ((w) && (w)->record && (out)) calcAnglesFromPointToPoint(&(w)->position,&(w)->record->homePosition,out); \
} while (0)
#define ORIGIN_DIRECTION(w,out) do { \
    (out)=0; if (w) { Angles originAngles; TO_ORIGIN(w,&originAngles); RELATIVE_DIRECTION(w,originAngles.y,out); } \
} while (0)
#define DIRECTION_YAW(w,idx,out) do { \
    (out)=0; if (w) { Angles baseAngles; fldActorGetRecordAngles(w,&baseAngles); (out)=(baseAngles.y+(u8)(idx)*0x2000)%0x10000; } \
} while (0)
#define APPLY_DIRECTION(w,idx,failed,next,out) do { \
    u8 appliedDirection=(idx); (out)=21; \
    if (w) { \
        if (appliedDirection==8) (out)=(failed); \
        else { s32 desiredYaw; DIRECTION_YAW(w,appliedDirection,desiredYaw); \
            if ((w)->desiredYaw!=desiredYaw) { DIRECTION_YAW(w,appliedDirection,desiredYaw); \
                (w)->desiredYaw=desiredYaw; (w)->routeIndexOrResumeState=(next); (out)=7; \
            } else (out)=(next); \
        } \
    } \
} while (0)
#define SEEK_ORIGIN(w,selectFn,out) do { \
    (out)=8; if ((w) && (w)->record) { u8 relativeDirection; ORIGIN_DIRECTION(w,relativeDirection); \
        (out)=selectFn(w,relativeDirection); } \
} while (0)
#define SEEK_ORIGIN_LIMIT(w,out) do { \
    (out)=8; if ((w) && (w)->record) { u8 relativeDirection; ORIGIN_DIRECTION(w,relativeDirection); \
        (out)=fldManPickClearDirectionInRange(w,relativeDirection,1); } \
} while (0)
#define HAS_MOTION(w,start,out) do { \
    (out)=0; if (fldActorHasRecordMotions(w)) { \
        s32 motionLimit=5, available=(w)->record->motions->count-(start); \
        if (available<=5) motionLimit=available; \
        if (motionLimit>0) { s32 end=motionLimit+(start)-1; u8 id; (out)=0; \
            for (id=(start);id<=end;++id) if ((w)->record->motions->entries[id]) { (out)=1; break; } } \
    } \
} while (0)
#define RANDOM_HAS_MOTION(w,out) do { \
    (out)=(0.000030517578f*rand()<0.5f); \
    if (out) { s32 availableMotion; HAS_MOTION(w,45,availableMotion); (out)=(availableMotion!=0); } \
} while (0)
#define RANDOM_PAUSE(w,state) do { \
    u8 pauseMotion=0; \
    if ((w)->randomMotionTimer<=0) { RANDOM_MOTION(w,40,pauseMotion); } \
    if (pauseMotion) { \
        if (w) { ZERO_VELOCITY(w); COPY_VEC((w)->movementReference,(w)->position); CHANGE_MOTION(w,pauseMotion); } \
        return (state); \
    } \
} while (0)

/* NON_MATCHING: fldManChooseReturnHomeState - radius/direction helper temporaries, selected-state registers and branch joins differ. */
u16 fldManChooseReturnHomeState(Work *work, s32 blocked)
{
    f32 distance;
    s32 atRadius;
    u8 direction;
    u16 result;
    Angles origin;
    if (!work) return 21;
    distance=vec3DistanceOrZero(&work->position,&work->movementReference);
    if (vecIsWithinDistanceXZ(&work->position,&work->record->homePosition,work->movementSpeed*0.5f)) {
        COPY_VEC(work->position,work->record->homePosition);
        fldActorGetRecordAngles(work,&origin); work->desiredYaw=origin.y; work->routeIndexOrResumeState=19; return 7;
    }
    RANDOM_PAUSE(work,18);
    if (distance>=4.0f) {
        AT_RADIUS(work,atRadius);
        if (atRadius) { SEEK_ORIGIN_LIMIT(work,direction); APPLY_DIRECTION(work,direction,11,9,result); return result; }
    }
    if (blocked || distance>=16.0f) {
        fldManHomeProbeOffset.z=work->movementSpeed; TO_ORIGIN(work,&origin);
        if (fldManCanMoveToOffset(work,&origin,&fldManHomeProbeOffset)) {
            work->desiredYaw=origin.y; work->routeIndexOrResumeState=14; return 7;
        }
        SEEK_ORIGIN(work,fldManPickNearbyClearDirection,direction); APPLY_DIRECTION(work,direction,16,14,result); return result;
    }
    return (u16)work->behaviorState;
}

/* NON_MATCHING: fldManChooseRadiusRecoveryState - relative-direction and radius temporaries, selected-state registers and branch joins differ. */
u16 fldManChooseRadiusRecoveryState(Work *work, s32 blocked)
{
    f32 distance;
    s32 atRadius;
    u8 direction;
    u16 result;
    if (!work) return 21;
    distance=vec3DistanceOrZero(&work->position,&work->movementReference);
    RANDOM_PAUSE(work,13);
    if (blocked || distance>=4.0f) {
        AT_RADIUS(work,atRadius);
        if (atRadius) { SEEK_ORIGIN_LIMIT(work,direction); APPLY_DIRECTION(work,direction,11,9,result); return result; }
        RELATIVE_DIRECTION(work,work->desiredYaw,direction);
        direction=fldManPickNearbyClearDirection(work,direction); APPLY_DIRECTION(work,direction,4,2,result); return result;
    }
    return (u16)work->behaviorState;
}

/* NON_MATCHING: fldManChooseWanderState - random motion/radius helper temporaries, selected-state registers and branch joins differ. */
u16 fldManChooseWanderState(Work *work, s32 blocked)
{
    f32 distance;
    s32 atRadius,hasMotion;
    u8 direction;
    u16 result;
    if (!work) return 21;
    distance=vec3DistanceOrZero(&work->position,&work->movementReference);
    RANDOM_PAUSE(work,6);
    if (distance>=4.0f) {
        AT_RADIUS(work,atRadius);
        if (atRadius) { SEEK_ORIGIN_LIMIT(work,direction); APPLY_DIRECTION(work,direction,11,9,result); return result; }
    }
    if (work->homeMotionTimer<=0) {
        RANDOM_HAS_MOTION(work,hasMotion);
        if (hasMotion) {
            work->homeMotionTimer=300; SEEK_ORIGIN(work,fldManPickNearbyClearDirection,direction);
            APPLY_DIRECTION(work,direction,16,14,result); return result;
        }
    }
    if (blocked || distance>=16.0f) {
        RELATIVE_DIRECTION(work,work->desiredYaw,direction); direction=fldManPickNearbyClearDirection(work,direction);
        APPLY_DIRECTION(work,direction,4,2,result); return result;
    }
    return (u16)work->behaviorState;
}

/* NON_MATCHING: fldManUpdateWander - inlined movement, countdown and turn register allocation and branch joins differ. */
void fldManUpdateWander(Work *work)
{
    if (!work) return;
    switch (work->behaviorState) {
    case 0: case 1:
    {
        s32 valid;
        work->routeIndexOrResumeState=21; VALID_MOTION(work,valid);
        if (!valid) { work->behaviorState=21; break; }
        COPY_VEC(work->movementReference,work->position);
        work->randomMotionTimer=90; work->homeMotionTimer=300; work->desiredYaw=work->angles.y; work->behaviorState=2;
        /* fall through */

    }
    case 2:
    {
        if (work) { fldManMovementAngles.y=work->desiredYaw; SET_VELOCITY(work,&fldManMovementAngles); }
        CHANGE_MOTION(work,(u8)work->movementMotionIndex); work->behaviorState=3;
        /* fall through */

    }
    case 3:
    {
        s32 clear;
        DEC_SHORT(work->randomMotionTimer); DEC_SHORT(work->homeMotionTimer); MOVE_STEP(work,clear);
        work->behaviorState=fldManChooseWanderState(work,!clear);
        if (clear && work->behaviorState!=3 && work->behaviorState!=6) { COPY_VEC(work->movementReference,work->position); }
        UPDATE_PROBE(work); if (work->randomMotionTimer<=0) work->randomMotionTimer=90;
        if (work->homeMotionTimer<=0) work->homeMotionTimer=300;
        UPDATE_ANIMATION(work); break;

    }
    case 4:
    {
        if (work) { CHANGE_MOTION(work,DEFAULT_MOTION(work)); if (work) { ZERO_VELOCITY(work); work->idleTimer=90; } }
        work->behaviorState=5;
        /* fall through */

    }
    case 5:
    {
        DEC_SHORT(work->homeMotionTimer); DEC_SHORT(work->randomMotionTimer);
        if (work) { UPDATE_ANIMATION(work); DEC_WORD(work->idleTimer); if (work->idleTimer<=0) work->motionWrapped=0; }
        work->behaviorState=6; break;

    }
    case 6:
    {
        DEC_SHORT(work->homeMotionTimer); DEC_SHORT(work->randomMotionTimer); UPDATE_ANIMATION(work);
        if (!work->motionWrapped) break;
        work->behaviorState=fldManChooseWanderState(work,1);
        if (work->behaviorState!=4) work->randomMotionTimer=90;
        if (work->homeMotionTimer<=0) work->homeMotionTimer=300;
        break;

    }
    case 7:
    {
        if (work) { fldManStartTurnToYaw(work,work->desiredYaw,0x888,&work->savedTurnMotionSpeed); CHANGE_MOTION(work,(u8)work->movementMotionIndex); }
        work->behaviorState=8;
        /* fall through */

    }
    case 8:
    {
        s32 reached;
        UPDATE_TURN(work,work->savedTurnMotionSpeed,reached);
        if (reached) work->behaviorState=work->routeIndexOrResumeState;
        break;

    }
    case 9:
    {
        if (work) { fldManMovementAngles.y=work->desiredYaw; SET_VELOCITY(work,&fldManMovementAngles); }
        CHANGE_MOTION(work,(u8)work->movementMotionIndex); work->behaviorState=10;
        /* fall through */

    }
    case 10:
    {
        s32 clear;
        DEC_SHORT(work->randomMotionTimer); MOVE_STEP(work,clear); work->behaviorState=fldManChooseRadiusRecoveryState(work,!clear);
        if (clear && work->behaviorState!=10 && work->behaviorState!=13) { COPY_VEC(work->movementReference,work->position); }
        UPDATE_PROBE(work); if (work->randomMotionTimer<=0) work->randomMotionTimer=90;
        UPDATE_ANIMATION(work); break;

    }
    case 11:
    {
        if (work) { CHANGE_MOTION(work,DEFAULT_MOTION(work)); if (work) { ZERO_VELOCITY(work); work->idleTimer=90; } }
        work->behaviorState=12;
        /* fall through */

    }
    case 12:
    {
        DEC_SHORT(work->randomMotionTimer);
        if (work) { UPDATE_ANIMATION(work); DEC_WORD(work->idleTimer); if (work->idleTimer<=0) work->motionWrapped=0; }
        work->behaviorState=13; break;

    }
    case 13:
    {
        DEC_SHORT(work->randomMotionTimer); UPDATE_ANIMATION(work);
        if (!work->motionWrapped) break;
        work->behaviorState=fldManChooseRadiusRecoveryState(work,1); if (work->behaviorState!=11) work->randomMotionTimer=90;
        break;

    }
    case 14:
    {
        if (work) { fldManMovementAngles.y=work->desiredYaw; SET_VELOCITY(work,&fldManMovementAngles); }
        CHANGE_MOTION(work,(u8)work->movementMotionIndex); work->behaviorState=15;
        /* fall through */

    }
    case 15:
    {
        s32 clear;
        DEC_SHORT(work->randomMotionTimer); MOVE_STEP(work,clear); work->behaviorState=fldManChooseReturnHomeState(work,!clear);
        if (clear && work->behaviorState!=15 && work->behaviorState!=18) { COPY_VEC(work->movementReference,work->position); }
        UPDATE_PROBE(work); if (work->randomMotionTimer<=0) work->randomMotionTimer=90;
        UPDATE_ANIMATION(work); break;

    }
    case 16:
    {
        if (work) { CHANGE_MOTION(work,DEFAULT_MOTION(work)); if (work) { ZERO_VELOCITY(work); work->idleTimer=90; } }
        work->behaviorState=17;
        /* fall through */

    }
    case 17:
    {
        DEC_SHORT(work->randomMotionTimer);
        if (work) { UPDATE_ANIMATION(work); DEC_WORD(work->idleTimer); if (work->idleTimer<=0) work->motionWrapped=0; }
        work->behaviorState=18; break;

    }
    case 18:
    {
        DEC_SHORT(work->randomMotionTimer); UPDATE_ANIMATION(work);
        if (!work->motionWrapped) break;
        work->behaviorState=fldManChooseReturnHomeState(work,1); if (work->behaviorState!=16) work->randomMotionTimer=90;
        break;

    }
    case 19:
    {
        u8 motion;
        motion=0; if (fldActorHasRecordMotions(work)) { PICK_MOTION(work,45,motion); }
        CHANGE_MOTION(work,motion); work->behaviorState=20;
        /* fall through */

    }
    case 20:
    {
        UPDATE_ANIMATION(work); if (work->motionWrapped) work->behaviorState=fldManChooseWanderState(work,1);
        break;

    }
    case 21: default:
    {
FINAL_ANIMATION(work); break;
    }

    }
}

/* NON_MATCHING: fldManResumeWander - radius and random-motion temporaries, default-motion blend registers and joins differ. */
void fldManResumeWander(Work *work)
{
    s32 atRadius,hasMotion;
    if (!work) return;
    switch (work->behaviorState) {
    case 0: return;
    case 21: work->behaviorState=21; return;
    case 8: work->motionSpeed=work->savedTurnMotionSpeed; break;
    }
    work->desiredYaw=work->angles.y;
    AT_RADIUS(work,atRadius);
    if (atRadius) {
        if (work) { BLEND_DEFAULT(work); if (work) { ZERO_VELOCITY(work); work->idleTimer=90; } }
        work->behaviorState=12;
    } else {
        RANDOM_HAS_MOTION(work,hasMotion);
        if (hasMotion) {
            if (work) { BLEND_DEFAULT(work); if (work) { ZERO_VELOCITY(work); work->idleTimer=90; } }
            work->behaviorState=17;
        } else {
            if (work) { BLEND_DEFAULT(work); if (work) { ZERO_VELOCITY(work); work->idleTimer=90; } }
            work->behaviorState=5;
        }
    }
}

/* NON_MATCHING: fldManUpdateIdleMotions - idle-motion selection temporaries and animation branch scheduling differ. */
void fldManUpdateIdleMotions(Work *work)
{
    if (!work) return;
    switch (work->behaviorState) {
    case 0: case 1:
    {
        s32 valid;
        if (work->behaviorState!=1) {
            VALID_MOTION(work,valid);
            if (valid) {
                SET_MOTION(work,DEFAULT_MOTION(work)); work->motionSpeed=fldActorGetScaledParameterAlt(work,12); work->motionBlendStep=0.33333334f;
            }
        } else { BLEND_DEFAULT(work); }
        work->idleTimer=90; work->behaviorState=3;
        /* fall through */

    }
    case 3:
    {
        u8 motion;
        UPDATE_ANIMATION(work);
        if (work->idleTimer>0) --work->idleTimer;
        if (work->idleTimer<=0) {
            work->idleTimer=90; motion=0;
            if (fldActorHasRecordMotions(work)) { PICK_MOTION(work,40,motion); }
            if (motion) { work->motionIndex=motion; work->motionWrapped=0; work->behaviorState=4; }
        }
        break;

    }
    case 4:
    {
        UPDATE_ANIMATION(work);
        if (work->motionWrapped) { animStartMotion(work,work->motionIndex); work->behaviorState=6; } break;

    }
    case 5:
    {
        work->motionFrame=0.0f; RESUME_ANIMATION(work); work->behaviorState=6;
        /* fall through */

    }
    case 6:
    {
        UPDATE_ANIMATION(work); if (work->motionWrapped) work->behaviorState=0; break;
    }

    }
}

#define SET_SPEED(w,motionId) do { \
    if (w) { f32 speed=0.0f; \
        if (fldActorHasParameterCount(w,14)) speed=0.01f*(w)->record->parameters->movementSpeedHundredths; \
        (w)->movementSpeed=speed; (w)->movementMotionIndex=(motionId); } \
} while (0)
#define RESET_LINE(w) do { \
    if (w) { if ((w)->behaviorState==9) (w)->motionSpeed=(w)->savedTurnMotionSpeed; (w)->behaviorState=7; } \
} while (0)

/* NON_MATCHING: fldManResumeBehavior - compiler-generated unsigned-to-float conversion bias uses a different pool slot after bounded permuter and body probes. */
u8 fldManResumeBehavior(Work *work)
{
    s32 valid;
    u8 result=10;
    VALID_MOTION(work,valid);
    if (valid) {
        fldManScriptContext *control=work->scriptContext;
        s32 motion;
        if (control) motion=control->defaultMotionIndex; else motion=-1;
        if (motion>=0 && work) work->defaultMotionIndex=motion;
        switch (work->record->parameters->behaviorKind) {
        case 0:
            if (work) {
                if (work->behaviorState!=6) work->behaviorState=1;
                else work->behaviorState=5;
            }
            result=2;
            break;
        case 1: fldManResumeWander(work); SET_MODE_SPEED(work,20); result=3; break;
        case 2: fldManResumeWander(work); SET_MODE_SPEED(work,30); result=4; break;
        case 3: RESET_LINE(work); SET_MODE_SPEED(work,20); result=5; break;
        case 4: RESET_LINE(work); SET_MODE_SPEED(work,30); result=6; break;
        case 5: case 7: RESET_LINE(work); SET_MODE_SPEED(work,20); result=7; break;
        case 6: case 8: RESET_LINE(work); SET_MODE_SPEED(work,30); result=8; break;
        default: if (work) work->behaviorState=0; result=2; break;
        }
    }
    return result;
}

s32 fldManOnScriptRelease(UnkTask *task)
{
    u8 state=10;
    if (task) {
        Work *work=task->unk24;
        if (work) state=fldManResumeBehavior(work);
        task->unk19[0]=state;
    }
    return 1;
}

/* NON_MATCHING: fldManInitBehavior - unsigned conversion-bias pool relocation differs; speed scale uses the reference slot. */
u8 fldManInitBehavior(Work *work)
{
    u8 result=10;
    s32 kind;
    if (work && fldActorHasParameterCount(work,14)) {
        kind=work->record->parameters->behaviorKind;
        switch (kind) {
        case 0: if (work) work->behaviorState=0; result=2; break;
        case 1: if (work) work->behaviorState=0; SET_MODE_SPEED(work,20); result=3; break;
        case 2: if (work) work->behaviorState=0; SET_MODE_SPEED(work,30); result=4; break;
        case 3: if (work) work->behaviorState=0; SET_MODE_SPEED(work,20); result=5; break;
        case 4: if (work) work->behaviorState=0; SET_MODE_SPEED(work,30); result=6; break;
        case 5: case 7: if (work) work->behaviorState=0; SET_MODE_SPEED(work,20); result=7; break;
        case 6: case 8: if (work) work->behaviorState=0; SET_MODE_SPEED(work,30); result=8; break;
        default: if (work) work->behaviorState=0; result=2; break;
        }
    }
    return result;
}

#pragma dont_inline off

static inline u32 inputButtons(u32 buttons)
{
    s32 blocked=0;
    if (!lbl_80347578 && !lbl_80347544) blocked=1;
    return blocked ? 0 : buttons;
}

/* NON_MATCHING: fldManUpdateBehavior - validity branch layout and upper switch-bound dispatch differ after permuter and three source-shape probes; reference scalar slot and zero-mask input gate retained. */
void fldManUpdateBehavior(UnkTask *task)
{
    Work *work=task->unk24;
    if (scptTskUpdateActor(work)) return;
    if (work->visibilityOffset<=lbl_80349A6C) return;
    if (!fldEnvUpdateActorVisibility(work)) return;
    switch (task->unk19[0]) {
    case 2: fldManUpdateIdleMotions(work); break;
    case 3: fldManUpdateWander(work); break;
    case 4: fldManUpdateWander(work); break;
    case 5: fldManUpdateLinePatrol(work); break;
    case 6: fldManUpdateLinePatrol(work); break;
    case 7: fldManUpdateCornerPatrol(work); break;
    case 8: fldManUpdateCornerPatrol(work); break;
    case 9: {
        /* [V] The reference retains this input gate with a zero button mask. */
        if (inputButtons(0)) {
            if (work->motionIndex<work->record->motions->count-1) ++work->motionIndex;
            while (work->motionIndex<work->record->motions->count-1 && !work->record->motions->entries[work->motionIndex]) ++work->motionIndex;
            if (work->motionIndex>=work->record->motions->count-1) work->motionIndex=1;
            animStartMotion(work,work->motionIndex);
        }
        if (work) { fldActorDrawShadow(work); actorDrawMotion(work); } break;
    }
    case 10: FINAL_ANIMATION(work); break;
    case 255: break;
    }
    if (work->collider) {
        COPY_VEC(*work->collider->position,work->position);
        work->collider->angles->x=work->angles.x;
        work->collider->angles->y=work->angles.y;
        work->collider->angles->z=work->angles.z;
        colliderUpdateWorldShapes(work->collider);
    }
}

#pragma dont_inline on

/* NON_MATCHING: man - saved-global/work registers, default-motion temporaries and lifecycle branch scheduling differ. */
void man(UnkTask *task)
{
    Work *work;
    s32 savedActorUpdateMode=lbl_80347530;
    lbl_80347530=1;
    work=task->unk24;
    switch (task->unk19[0]) {
    case 0: {
        u32 groundObjectId=0;
        Probe *groundContact;
        if (fldActorHasParameterCount(work,14)) groundObjectId=work->record->parameters->groundObjectId;
        groundContact=collisionContactCreate(0xFFFF,(u16)groundObjectId,2); work->groundContact=groundContact;
        /* [V] This early allocation failure also skips restoring the global. */
        if (!groundContact) return;
        if (work->textureList && work->textureList->textureCount) texLoadTexList(work->textureList);
        task->unk19[0]=1;
    }
        /* fall through */
    case 1: {
        s32 valid;
        fldActorSetCameraPreset(0,work); work->cameraPriority=5; work->unk4=0;
        if (work) work->defaultMotionIndex=10;
        SET_MOTION(work,DEFAULT_MOTION(work)); work->motionSpeed=fldActorGetScaledParameterAlt(work,12);
        work->motionBlendStep=0.33333334f; work->movementMotionIndex=0;
        VALID_MOTION(work,valid);
        if (!valid) task->unk19[0]=10;
        else {
            task->unk19[0]=fldManInitBehavior(work); scptTskInit(task);
            scptTskSetActorCallback(work,13,fldManOnScriptRelease); fldManUpdateBehavior(task);
        }
        if ((work->record->parameters->count>3 ? work->record->parameters->unk10 : 0)>=0) work->unk176|=0x1000;
        break;
    }
    case 10: FINAL_ANIMATION(work); break;
    case 11: case 255:
        scptTskReleaseActor(work);
        if (work->textureList && work->textureList->textureCount) texListRelease(work->textureList,0);
        memFreeField(work->groundContact); work->groundContact=0; mapReleaseTaskRecordAndCollider(task); break;
    case 254: break;
    default: fldManUpdateBehavior(task); break;
    }
    lbl_80347530=savedActorUpdateMode;
}
