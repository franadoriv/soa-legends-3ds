#include "game/ship_battle/sb_trajectory.h"

/* [V] The allocator at 801560FC reserves 0x62C for each of two actors,
 * 0x4234C for each trajectory buffer, and 0x160 (four 0x58 records)
 * for each of 32 output banks. The sampler can write all 0x24 bytes,
 * including scale; stored trajectory poses occupy only 0x18 bytes. */
#pragma dont_inline on

typedef sbVector Vec;
typedef sbAngles Angles;
typedef sbPose Pose;
typedef sbMotionSample Sample;
typedef sbActorWork Work;
typedef sbTrajectoryTrack Track;
typedef sbTrajectories Root;
typedef sbSceneRecord Record;
typedef struct sbShipRegistryEntry { UnkTask *task; u8 unk4[0x10]; } sbShipRegistryEntry;
typedef struct sbSceneBank { u32 recordCount,unk4; Record *records; } sbSceneBank;

extern sbTrajectoryActor *lbl_80346FC8[2];
extern Root *lbl_80346FD4;
extern sbSceneAimMask *lbl_80346FD0;
extern s32 lbl_80346FC0,lbl_80346FC4,lbl_80347024,lbl_8034729C,lbl_803472BC,lbl_80347010,lbl_8034701C[2];
extern f32 lbl_803472E0;
extern char *lbl_80347008;
extern sbShipRegistryEntry lbl_80308EF8[8];
extern sbSceneBank lbl_80306B14[32],lbl_80308F98[32];
extern struct { s32 recordCount; u32 unk4; Record *records; } *lbl_803472A8;
extern s32 lbl_8030EA10[3];
extern s32 mldLookupTaskById(u16),sbGetShipModelKind(Work *);
extern void sbInitActorLayout(sbActorLayout *,u16,s32),sbInitShipSoundState(sbEffectSetup *,s32,s32,s32);
extern void debugPrintf(const char *,...);
extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),njPopMatrixEx(void);
extern void njSetMatrix(void *,Angles *),njTranslate(void *,f32,f32,f32),njRotateZXY(void *,s32,s32,s32);
extern void njGetTranslation(void *,Vec *),fn_80291C44(void *),njMultiMatrix(void *,void *);
extern void njUnitMatrix(void *),njCalcPoint(void *,Vec *,Vec *);
extern f32 njScalor(Vec *),fn_80291A5C(f32);
extern f64 atan2(f64,f64),__fabs(f64);
extern u32 motionSampleTransformAtFrame(sbMotion *,Vec *,Angles *,Vec *,f32);
extern void actorSetMotionByIndex(s32,Work *,f32),actorPushDrawState(Work *),modelDrawByMode(u16,void *);
extern void modelDrawWithMotion(u16,void *,sbMotion *,u32,f32),drawStatePop(s32);
extern void fn_80299040(sbTextureList *),fn_802974E0(Pose *);
extern void sbUpdateCameraPose(Pose *,f32 *,Vec *);
extern s32 sprintf(char *,const char *,...);
extern void *memcpy(void *,const void *,u32);

/* [V] The nine template words are two zero vectors and integer angles
 * {1,1,1}, not floating-point scale values. */
const struct { Vec scale,position; Angles angles; } sbMotionSampleInitializer={{0,0,0},{0,0,0},{1,1,1}};
const char sbEffectIdOverflowFormat[0x12]="HAICHI NO OVER %d";
__declspec(section ".rodata") const u8 gap_04_802B3F36_rodata[2]={0};
const char sbShipIndexErrorFormat[0x12]="Search Ship No %d";
__declspec(section ".rodata") const u8 gap_04_802B3F4A_rodata[6]={0};
char sbFirstErrorBuffer[0x100];

#define COPY_VEC(d,s) do { (d).x=(s).x; (d).y=(s).y; (d).z=(s).z; } while (0)
#define COPY_ANGLES(d,s) do { (d).x=(s).x; (d).y=(s).y; (d).z=(s).z; } while (0)
#define NORMALIZE(value) do { (value)&=0xFFFF; if ((value)>=0x8000) (value)=- (0x10000-(value)); } while (0)

/* NON_MATCHING: sbGetRelativeShipYaw - Sample-size, declaration-order and signed-wrap probes retain different actor/output and angular-temporary registers; both ship indices, rotated offset and optional outputs follow the reference. */
void sbGetRelativeShipYaw(s32 sourceSide,s32 targetSide,s32 *sourceYawOffset,s32 *targetYawOffset,f32 frame)
{
    f32 matrix[4][4]; Sample targetPose,sourcePose; Vec delta; Angles direction; Vec offset; s32 angle;
    s32 *savedTargetYawOffset=targetYawOffset;
    sbTrajectoryActor *targetActor=lbl_80346FC8[targetSide];
    sbSampleShipTrackPose(&targetPose,targetSide,frame);
    njUnitMatrix(matrix); njRotateZXY(matrix,targetPose.angles.x,targetPose.angles.y,targetPose.angles.z);
    njCalcPoint(matrix,&targetActor->aimOffset,&offset);
    targetPose.position.x+=offset.x; targetPose.position.y+=offset.y; targetPose.position.z+=offset.z;
    sbSampleShipTrackPose(&sourcePose,sourceSide,frame);
    delta.x=targetPose.position.x-sourcePose.position.x; delta.y=0.0f; delta.z=targetPose.position.z-sourcePose.position.z;
    delta.x=-delta.x; delta.y=-delta.y; delta.z=-delta.z;
    sbVectorToFacingAngles(&direction,&delta);
    if (sourceYawOffset!=0) { angle=direction.y-sourcePose.angles.y; NORMALIZE(angle); *sourceYawOffset=angle; }
    if (savedTargetYawOffset!=0) { angle=direction.y-targetPose.angles.y; NORMALIZE(angle); *savedTargetYawOffset=angle; }
}

f32 sbGetShipTrackHorizontalDistance(s32 firstSide,s32 secondSide,f32 secondSideFrame,f32 firstSideFrame)
{
    Sample secondPose,firstPose; Vec delta;
    sbSampleShipTrackPose(&secondPose,secondSide,secondSideFrame); sbSampleShipTrackPose(&firstPose,firstSide,firstSideFrame);
    delta.x=secondPose.position.x-firstPose.position.x; delta.y=0.0f; delta.z=secondPose.position.z-firstPose.position.z;
    delta.x=-delta.x; delta.y=-delta.y; delta.z=-delta.z;
    return njScalor(&delta);
}

void sbBindTrajectoryActor(s32 side,Work *work,sbActorLayout *layout,void *updateCallback)
{
    s32 taskHandle=mldLookupTaskById(work->id);
    lbl_80346FC8[side]->taskHandle=taskHandle; lbl_80346FC8[side]->work=work; lbl_80346FC8[side]->updateCallback=updateCallback;
    lbl_80346FC8[side]->mode=sbGetShipModelKind(work); lbl_80346FC8[side]->layout=layout;
    sbInitActorLayout(layout,work->id,side);
    sbInitShipSoundState(&lbl_80346FC8[side]->effectSetup,side,sbGetShipModelKind(work),taskHandle);
}

s32 sbAllocateEffectIdRange(void)
{
    if (lbl_80347024>=65000) debugPrintf(sbEffectIdOverflowFormat,lbl_80347024);
    lbl_80347024+=30;
    return lbl_80347024-30;
}

#pragma dont_inline off
s32 shipFindIndexById(s32 id)
{
    s32 i;
    for (i=0;i<lbl_8034729C;i++) {
        if (id==((Work *)lbl_80308EF8[i].task->unk24)->id) return i;
    }
    debugPrintf(sbShipIndexErrorFormat,id);
    return -1;
}

#pragma dont_inline on
void sbBuildAttachedActorMatrix(Angles *parentMatrix,Work *work,Vec *offset,Angles *extraRotation,void *outMatrix)
{
    njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); njSetMatrix(0,parentMatrix);
    COPY_VEC(work->pose.position,work->definition->position);
    work->pose.angles.x=182.04445f*work->definition->rotationDegrees.x;
    work->pose.angles.y=182.04445f*work->definition->rotationDegrees.y;
    work->pose.angles.z=182.04445f*work->definition->rotationDegrees.z;
    if (offset!=0) { work->pose.position.x+=offset->x; work->pose.position.y+=offset->y; work->pose.position.z+=offset->z; }
    njTranslate(0,work->pose.position.x,work->pose.position.y,work->pose.position.z);
    njRotateZXY(0,work->pose.angles.x,work->pose.angles.y,work->pose.angles.z);
    if (extraRotation!=0) njRotateZXY(0,extraRotation->x,extraRotation->y,extraRotation->z);
    njGetTranslation(0,&work->pose.position);
    if (outMatrix!=0) fn_80291C44(outMatrix);
    njPopMatrixEx();
}

void workApplyTransformToMatrix(void *matrix,Work *work)
{
    njTranslate(matrix,work->pose.position.x,work->pose.position.y,work->pose.position.z);
    njRotateZXY(matrix,work->pose.angles.x,work->pose.angles.y,work->pose.angles.z);
}

/* NON_MATCHING: sbSampleActorMotionPose - Separate initializer, assignment and combined-template probes retain the first two template loads before argument-pointer setup; all nine typed defaults and animation output copies are preserved. */
void sbSampleActorMotionPose(Work *work,Work *out)
{
    Vec scale; Vec position; Angles angles;
    scale=sbMotionSampleInitializer.scale; position=sbMotionSampleInitializer.position; angles=sbMotionSampleInitializer.angles;
    motionSampleTransformAtFrame(work->motion,&position,&angles,&scale,work->motionFrame);
    COPY_VEC(out->pose.position,position); COPY_ANGLES(out->pose.angles,angles);
}

/* NON_MATCHING: sbDrawActorWithMatrix - Compound, nested and early-exit guards retain an omitted unconditional branch at the work flag; the original NaN-sensitive draw guard and render calls are preserved. */
void sbDrawActorWithMatrix(Work *work,void *matrix)
{
    if (work->model!=0) {
        if (work->unk1C<=-1.0f) goto done;
        if (work->hidden==0) {
            if (work->textureList!=0) fn_80299040(work->textureList);
            njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); fn_802974E0(&work->pose);
            actorPushDrawState(work); njMultiMatrix(0,matrix); modelDrawByMode(work->drawMode,work->model);
            drawStatePop(0); njPopMatrixEx();
        }
    }
done:;
}

#define ADVANCE_MOTION(work) do { \
    (work)->motionFrame+=(work)->motionSpeed; \
    if (0.0f>(work)->motionSpeed) { \
        if (0.0f>(work)->motionFrame) { (work)->motionFinished=1; (work)->motionFrame=(f32)(work)->motion->frameCount-1.0f; } \
    } else { \
        if ((work)->motionFrame>(f32)(work)->motion->frameCount-1.0f) { (work)->motionFinished=1; (work)->motionFrame=0.0f; } \
    } \
} while (0)

void sbDrawAnimatedActorWithMatrix(Work *work,void *matrix)
{
    sbTextureList *originalTextureList; u32 textureCount; sbTextureList textureList;
    originalTextureList=work->textureList; if (originalTextureList!=0) textureCount=originalTextureList->textureCount; else textureCount=0;
    if (work->model!=0) {
        if (work->hidden!=0 || -1.0f>=work->unk1C) {
            if (work->motion!=0) ADVANCE_MOTION(work); else work->motionFinished=1;
        } else {
            if (originalTextureList!=0) { textureList.textureCount=textureCount; textureList.textures=work->textureList->textures; fn_80299040(&textureList); }
            njPushMatrixEx(); fn_80286EE8(); fn_8028B498(); fn_802974E0(&work->pose);
            actorPushDrawState(work); njMultiMatrix(0,matrix);
            if (work->motion!=0) {
                modelDrawWithMotion(work->drawMode,work->model,work->motion,work->secondaryMotion,work->motionFrame);
                ADVANCE_MOTION(work);
            } else { modelDrawByMode(work->drawMode,work->model); work->motionFinished=1; }
            drawStatePop(0); njPopMatrixEx();
        }
    }
}

#pragma dont_inline off
/* NON_MATCHING: sbQueueShipPathWork - Call, explicit/index/pointer search and inline-scope probes retain different inlined-search registers and loop/move layout; diagnostics and the failed-search index -1 write are preserved. */
void sbQueueShipPathWork(s32 id,s32 pathWork)
{
    s32 side=shipFindIndexById(id);
    /* [V] A failed search still writes at index -1 in the reference. */
    lbl_8034701C[side]=pathWork; lbl_80347010=0;
}

#pragma dont_inline on
/* [V] With no mask bank, the second word reuses the first word's bits. */
#define WRITE_FLAGS(firstField,secondField) do { \
    bits=0; if (lbl_80346FD0!=0) bits=lbl_80346FD0[lbl_803472BC].sideFlags[side][i].facing0; \
    bits|=2*track->aimBlocked199Limit0 | track->aimBlocked199Limit1; \
    record->firstField=bits; \
    if (lbl_80346FD0!=0) bits=lbl_80346FD0[lbl_803472BC].sideFlags[side][i].facing1; \
    bits|=2*track->aimBlocked439Limit0 | track->aimBlocked439Limit1; \
    record->secondField=bits; \
} while (0)

void sbWriteSceneAimFlags(s32 side)
{
    s32 count,i,bits; Record *record; Track *track;
    if (lbl_803472A8!=0) {
        count=lbl_803472A8->recordCount; record=lbl_803472A8->records;
        for (i=0;i<count;i++,record++) {
            track=&lbl_80346FD4->sides[side].tracks[i];
            if (side==0) { WRITE_FLAGS(side0Facing0Flags,side0Facing1Flags); }
            else { WRITE_FLAGS(side1Facing0Flags,side1Facing1Flags); }
        }
    }
}

/* NON_MATCHING: sbUpdateTrajectoryAimLimitFlags - Three-worker permutation and three manual probes retain flag-pointer and first-yaw register differences; all four byte clears, signed divisions, biased lookups and asymmetric pitch writes are preserved. */
void sbUpdateTrajectoryAimLimitFlags(s32 side)
{
    sbAimLimits *firstLimits=&lbl_80346FC8[side]->layout->aimLimits[0];
    sbAimLimits *secondLimits=&lbl_80346FC8[side]->layout->aimLimits[1];
    Track *track; s32 count,i,yawIndex439,pitch199,pitch439;
    if (lbl_803472A8!=0) {
        for (count=lbl_803472A8->recordCount,i=0;i<count;i++) {
            s32 yawIndex199;
            track=&lbl_80346FD4->sides[side].tracks[i];
            track->aimBlocked199Limit0=0; track->aimBlocked199Limit1=0; track->aimBlocked439Limit0=0; track->aimBlocked439Limit1=0;
            /* [V] Normalized yaw is divided with signed truncation; class bias is 84. */
            yawIndex199=(track->aimAngles[199].y*128)/65536; yawIndex439=(track->aimAngles[439].y*128)/65536;
            if (firstLimits->yawAllowed[yawIndex199+84]==0) track->aimBlocked199Limit0|=1;
            if (secondLimits->yawAllowed[yawIndex199+84]==0) track->aimBlocked199Limit1|=1;
            if (firstLimits->yawAllowed[yawIndex439+84]==0) track->aimBlocked439Limit0|=1;
            if (secondLimits->yawAllowed[yawIndex439+84]==0) track->aimBlocked439Limit1|=1;
            pitch199=track->aimAngles[199].x; pitch439=track->aimAngles[439].x;
            if (pitch199<firstLimits->minPitch || pitch199>firstLimits->maxPitch) track->aimBlocked199Limit0|=1;
            if (pitch199<secondLimits->minPitch || pitch199>secondLimits->maxPitch) track->aimBlocked199Limit1=1;
            if (pitch439<firstLimits->minPitch || pitch439>firstLimits->maxPitch) track->aimBlocked439Limit0=1;
            if (pitch439<secondLimits->minPitch || pitch439>secondLimits->maxPitch) track->aimBlocked439Limit1=1;
        }
    }
}

void sbUpdateCamera(Pose *pose,f32 *value,Vec *target) { sbUpdateCameraPose(pose,value,target); }
void sbRecordFirstErrorTwoValues(const char *format,u32 first,u32 second)
{
    if (lbl_80347008==0) { lbl_80347008=sbFirstErrorBuffer; sprintf(sbFirstErrorBuffer,format,first,second); }
}
void setFirstErrorMessage(const char *format,u32 value)
{
    if (lbl_80347008==0) { lbl_80347008=sbFirstErrorBuffer; sprintf(sbFirstErrorBuffer,format,value); }
}
/* [V] Both empty reference functions contain only blr. */
void fn_801575C0(void) {}
void fn_801575C4(void) {}

void sbSampleShipTrackPathPose(Sample *out,s32 side,f64 frame)
{
    Sample next; Angles angles; Vec delta;
    sbSampleShipTrackPose(out,side,(f32)frame); sbSampleShipTrackPose(&next,side,(f32)(1.0+frame));
    delta.x=out->position.x-next.position.x; delta.y=out->position.y-next.position.y; delta.z=out->position.z-next.position.z;
    sbVectorToFacingAngles(&angles,&delta); COPY_ANGLES(out->angles,angles);
}

void sbSampleShipTrackPose(Sample *out,s32 side,f32 frame)
{
    f32 index=frame+(120.0f+(lbl_803472E0-lbl_80346FC4));
    Root *root=lbl_80346FD4; Pose *sample;
    if (root!=0 && root->ready!=0) {
        sample=&root->sides[side].tracks[lbl_80346FC0].poses[(s32)index];
        COPY_VEC(out->position,sample->position);
        out->angles.x=(s32)(f32)sample->angles.x; out->angles.y=(s32)(f32)sample->angles.y; out->angles.z=(s32)(f32)sample->angles.z;
    } else {
        out->position.x=0.0f; out->position.y=0.0f; out->position.z=0.0f;
        out->angles.x=0; out->angles.y=0; out->angles.z=0;
    }
}

/* NON_MATCHING: sbBuildTrackRelativeAimAngles - Indexed versus walking pose/angle pointers, normalization locals and staged/interleaved differences retain pointer/FP registers and address scheduling; all 941 samples and both signed wraps are preserved. */
void sbBuildTrackRelativeAimAngles(Root *root,s32 sourceSide,s32 targetSide,s32 motionIndex)
{
    Track *sourceTrack=&root->sides[sourceSide].tracks[motionIndex],*targetTrack=&root->sides[targetSide].tracks[motionIndex];
    sbTrajectoryActor *targetActor=lbl_80346FC8[targetSide];
    f32 matrix[4][4]; Vec delta,offset; Angles *angles=&sourceTrack->aimAngles[0]; Pose *sourcePose=&sourceTrack->poses[0],*targetPose=&targetTrack->poses[0]; s32 i,relativePitch,relativeYaw;
    for (i=0;i<0x3AD;i++,sourcePose++,targetPose++,angles++) {
        njUnitMatrix(matrix); njRotateZXY(matrix,targetPose->angles.x,targetPose->angles.y,targetPose->angles.z);
        njCalcPoint(matrix,&targetActor->aimOffset,&offset);
        delta.x=targetPose->position.x+offset.x-sourcePose->position.x;
        delta.y=targetPose->position.y+offset.y-sourcePose->position.y;
        delta.z=targetPose->position.z+offset.z-sourcePose->position.z;
        delta.x=-delta.x; delta.y=-delta.y; delta.z=-delta.z;
        sbVectorToFacingAngles(angles,&delta);
        angles->x-=sourcePose->angles.x; angles->y-=sourcePose->angles.y;
        relativePitch=angles->x; NORMALIZE(relativePitch); angles->x=relativePitch;
        relativeYaw=angles->y; NORMALIZE(relativeYaw); angles->y=relativeYaw;
    }
}

/* NON_MATCHING: sbBuildShipTrajectory - Eight overall passes including sample width, switch/if mode shapes, delayed pointer lifetime and aggregate/separate extrapolation scalars retain loop/pose registers and instruction scheduling; both 120-record extensions, endpoint angle copy and mode-dependent writes follow the complete reference. */
void sbBuildShipTrajectory(Root *root,s32 side,s32 motionIndex,Work *work,s32 unused,s32 frameCount)
{
    Track *track; Sample pose; Pose *previous,*current; Angles angles; Vec delta; f32 startX,startY,startZ; s32 rotationX,rotationY,rotationZ;
    s32 orientationMode,i; u32 flags;
    actorSetMotionByIndex(motionIndex,work,1.0f);
    track=&root->sides[side].tracks[motionIndex]; previous=&track->poses[120];
    flags=sbSamplePathMotionPose(&pose,work,0.0f);
    current=&track->poses[121];
    COPY_VEC(previous->position,pose.position);
    if ((s8)work->definition->parameters->count<8) orientationMode=0;
    else orientationMode=(s8)(work->definition->parameters->count>7 ? work->definition->parameters->values[7] : 0);
    flags&=1;
    for (i=1;i<frameCount;i++,current++,previous++) {
        sbSamplePathMotionPose(&pose,work,i); COPY_VEC(current->position,pose.position);
        switch (orientationMode) {
        case 0:
            if ((flags&1)!=0) {
                delta.x=-(current->position.x-previous->position.x); delta.y=-(current->position.y-previous->position.y);
                delta.z=-(current->position.z-previous->position.z);
                sbVectorToFacingAngles(&angles,&delta); COPY_ANGLES(previous->angles,angles);
                break;
            }
        case 1: COPY_ANGLES(current->angles,pose.angles); break;
        }
    }
    COPY_ANGLES(track->poses[frameCount+119].angles,track->poses[frameCount+118].angles);
    track->motionFrameCount=frameCount;
    delta.x=track->poses[120].position.x-track->poses[121].position.x;
    delta.y=track->poses[120].position.y-track->poses[121].position.y;
    delta.z=track->poses[120].position.z-track->poses[121].position.z;
    startX=track->poses[120].position.x; startY=track->poses[120].position.y; startZ=track->poses[120].position.z;
    rotationX=track->poses[120].angles.x; rotationY=track->poses[120].angles.y; rotationZ=track->poses[120].angles.z;
    current=&track->poses[119];
    for (i=1;i<=120;i++,current--) {
        current->position.x=delta.x*i+startX; current->position.y=delta.y*i+startY; current->position.z=delta.z*i+startZ;
        current->angles.x=rotationX; current->angles.y=rotationY; current->angles.z=rotationZ;
    }
    track->leadingFrameCount=120;
    current=&track->poses[frameCount+119]; previous=&track->poses[frameCount+118];
    delta.x=current->position.x-previous->position.x; delta.y=current->position.y-previous->position.y;
    delta.z=current->position.z-previous->position.z;
    startX=current->position.x; startY=current->position.y; startZ=current->position.z;
    rotationX=current->angles.x; rotationY=current->angles.y; rotationZ=current->angles.z;
    current=&track->poses[frameCount+120];
    /* [V] The first trailing sample repeats the last position (multiplier 0). */
    for (i=0;i<120;i++,current++) {
        current->position.x=delta.x*i+startX; current->position.y=delta.y*i+startY; current->position.z=delta.z*i+startZ;
        current->angles.x=rotationX; current->angles.y=rotationY; current->angles.z=rotationZ;
    }
    track->trailingFrameCount=120; track->totalFrameCount=track->motionFrameCount+track->leadingFrameCount+track->trailingFrameCount;
    root->ready=1;
}

void sbSetSceneAimMasks(s32 sceneIndex,s32 trackIndex,s8 side0Facing0,s8 side0Facing1,s8 side1Facing0,s8 side1Facing1)
{
    if (lbl_80346FD0!=0) {
        lbl_80346FD0[sceneIndex].sideFlags[0][trackIndex].facing0=side0Facing0; lbl_80346FD0[sceneIndex].sideFlags[0][trackIndex].facing1=side0Facing1;
        lbl_80346FD0[sceneIndex].sideFlags[1][trackIndex].facing0=side1Facing0; lbl_80346FD0[sceneIndex].sideFlags[1][trackIndex].facing1=side1Facing1;
    }
}

void sbCopySceneRecordToWorkingBank(s32 sceneIndex,s32 recordIndex) { memcpy(&lbl_80306B14[sceneIndex].records[recordIndex],&lbl_80308F98[sceneIndex].records[recordIndex],0x58); }

u32 sbSamplePathMotionPose(Sample *out,Work *work,f32 frame)
{
    f32 matrix[4][4]; Vec offset; u32 flags=0;
    if (work->motion!=0) {
        if (frame>=(f32)work->motion->frameCount) frame=(f64)work->motion->frameCount-1.0;
        else if (frame<0.0f) frame=0.0f;
        motionSampleTransformAtFrame(work->motion,&out->position,&out->angles,&out->scale,frame);
        flags=work->motion->channelFlags&7;
    } else {
        out->position.x=0.0f; out->position.y=0.0f; out->position.z=0.0f; out->angles.x=0; out->angles.y=0; out->angles.z=0;
    }
    njUnitMatrix(matrix);
    njRotateZXY(matrix,(s32)(182.04445f*work->definition->rotationDegrees.x),(s32)(182.04445f*work->definition->rotationDegrees.y),(s32)(182.04445f*work->definition->rotationDegrees.z));
    njCalcPoint(matrix,&out->position,&offset);
    out->position.x=offset.x+work->definition->position.x; out->position.y=offset.y+work->definition->position.y;
    out->position.z=offset.z+work->definition->position.z;
    out->angles.x+=(s32)(182.04445f*work->definition->rotationDegrees.x);
    out->angles.y+=(s32)(182.04445f*work->definition->rotationDegrees.y);
    out->angles.z+=(s32)(182.04445f*work->definition->rotationDegrees.z);
    return flags;
}

void sbVectorToFacingAngles(Angles *out,Vec *delta)
{
    f32 stableZ,horizontalLength,radians;
    if ((f32)__fabs(delta->z)<0.0001) stableZ=0.0f; else stableZ=delta->z;
    horizontalLength=fn_80291A5C(stableZ*stableZ+delta->x*delta->x);
    if (delta->y!=0.0f || horizontalLength!=0.0f) {
        radians=atan2(delta->y,horizontalLength); out->x=(u16)(s32)(10430.381f*radians); lbl_8030EA10[0]=0;
    } else { out->x=0; lbl_8030EA10[0]=1; }
    if (delta->x!=0.0f || stableZ!=0.0f) {
        radians=atan2(delta->x,stableZ); out->y=(u16)((s32)(10430.381f*radians)+0x8000); lbl_8030EA10[1]=0;
    } else { out->y=0; lbl_8030EA10[1]=1; }
    out->z=0;
}
