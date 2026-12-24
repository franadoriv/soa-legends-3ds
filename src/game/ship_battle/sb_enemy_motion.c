#include "game/ship_battle/sb_enemy_motion.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

typedef sbEnemyActorWork Work;
typedef sbEnemyShipState Ship;
typedef sbEnemyShipBundle Bundle;
typedef sbEnemyRenderWork Render;
typedef sbEnemyLayoutView Control;
typedef sbEnemyMotionConfig Config;
typedef sbEnemyMotionState State;
typedef sbEnemyMotionAction Row;
typedef sbEnemySpringWork MotionWork;
typedef sbEnemyMotion Motion;
typedef sbEnemyMotionTable Motions;
typedef sbEnemyVector Vec;
typedef sbEnemyAngles Angles;
typedef sbEnemyPose Pose;
typedef sbEnemyAngleSpring Spring;
typedef sbEnemyMatrix Matrix;
typedef struct Scene { u8 unk0[0xC0]; s8 enemyMotionState; } Scene;
typedef struct Actor { u8 unk0[0x61C]; s32 unk61C; } Actor;
typedef struct Battle { u8 unk0[0x2D4]; s8 unk2D4; } Battle;
typedef struct Manager { u8 unk0[0x4C]; s32 unk4C; } Manager;
typedef struct Byte2 { s8 v[2]; } Byte2;
typedef struct Byte3 { s8 v[3]; } Byte3;
typedef struct Byte4 { s8 v[4]; } Byte4;
typedef struct Byte5 { s8 v[5]; } Byte5;
typedef struct Byte6 { s8 v[6]; } Byte6;
typedef struct Byte7 { s8 v[7]; } Byte7;
typedef struct Byte8 { s8 v[8]; } Byte8;
typedef struct Byte10 { s8 v[10]; } Byte10;

extern Scene lbl_80310A1C;
extern Actor *lbl_80346FC8[2];
extern Battle lbl_8030B4D4;
extern Manager *lbl_803472A4;
extern s32 lbl_803472B0,lbl_803472B4,lbl_8034753C;
u32 lbl_80346EC8[2];

extern const f32 sbEnemyFastMotionRateMultiplier;
extern const f32 lbl_8034A35C,sbEnemyDefaultMovementProbeFrameOffset,lbl_8034A364,sbEnemyDefaultCompletionLeadFrames,sbEnemyAlternateCompletionLeadFrames,sbEnemyAlternateCompletionOffset;
extern const char sbEnemyMissingLeaderMessage[],sbArmMissingLeaderMessage[];

extern void *memset(void *,s32,u32),*fn_801E1C7C(u32);
extern void memFree(void *),memCopy(void *,void *,u32);
extern void sbSampleShipTrackPose(Pose *,s32,f32),sbSampleShipTrackPathPose(Pose *,s32,f64);
extern void motionSamplePoseOffset(Pose *,Work *,Motion *,f32);
extern Motion *mldFindMotionWithAppends(Work *,s32);
extern void actorRecordModelWithCurrentState(Work *),actorDrawMotionBlend(Work *,Ship *),actorDrawMotion(Work *,Ship *);
extern void sbDrawAnimatedActorWithMatrix(Work *,void *),sbDrawActorWithMatrix(Work *,void *);
extern void sbSampleActorMotionPose(Work *,Work *),workApplyTransformToMatrix(void *,Work *),sbSetShipMatrixPair(s32,void *,void *);
extern void sbBuildAttachedActorMatrix(void *,Work *,Vec *,Angles *,void *),sbBindTrajectoryActor(s32,Work *,void *,void *);
extern void njUnitMatrix(void *),sbResetActorLayout(Control *),sbUpdateActorEffectTransform(Control *,void *),sbUpdateActorLayout(Control *);
extern UnkTask *mldFindTaskById(u32);
extern void debugPrintf(const char *,...);
extern void shipFindById(s32),directionVectorToAngles(Vec *,Angles *);
extern void sbInitShipImpactEffect(sbEnemyImpactEffectStorage *),sbConfigureShipImpactEffect(sbEnemyImpactEffectStorage *,void *,s32,s32),sbTriggerShipImpactEffect(sbEnemyImpactEffectStorage *,f32,f32,f32);
extern void scptRequestTaskOff(s32),scptRequestTaskOn(s32);
extern f32 njSin(s32),njScalor(Vec *);
extern f64 atan2(f64,f64);
extern void texLoadTexList(void *),texListRelease(void *,s32),mapReleaseTaskRecordAndCollider(UnkTask *),scptTskInit(UnkTask *);
extern s32 scptTskUpdateActor(Work *);
extern void scptTskReleaseActor(Work *),scptTskSetActorCallback(Work *,s32,void (*)(Work *));
extern void *fn_801E1A74(s32,u32);

#pragma dont_inline on
#define COPY_VEC(a,b) do { (a).x=(b).x; (a).y=(b).y; (a).z=(b).z; } while (0)
#define COPY_ANGLES(a,b) do { (a).x=(b).x; (a).y=(b).y; (a).z=(b).z; } while (0)
#define NORMALIZE(a) do { if ((a)>=32768) (a)-=65536; if ((a)<=-32768) (a)+=65536; } while (0)
#define SHORT_ANGLE(a) ((s32)(s16)(a))
#define NARROW_STORED(a) do { (a)&=65535; if ((a)>=32768) (a)-=65536; } while (0)
#define FINISHED(work,ship,result) do { \
    if ((work)->motion==0) (result)=0; \
    else if ((work)->motionFrame>((f32)(work)->motion->frameCount-(ship)->config.completionLeadFrames*(work)->motionRate)-(ship)->config.completionOffset) (result)=1; \
    else (result)=0; \
} while (0)
#define SET_MOTION(work,ship) do { \
    Motion *next; Motions *table; \
    if ((ship)->blendFrames!=0) { \
        next=mldFindMotionWithAppends(work,(ship)->requestedMotion); (work)->motionWrapped=0; (work)->previousMotion=(work)->motion; \
        (work)->motion=next; (work)->motionBlendComplete=0; (work)->previousMotionFrame=(work)->motionFrame; \
        (work)->motionFrame=0.0f; (work)->motionBlendWeight=0.0f; \
    } else { \
        (work)->motionFrame=0.0f; table=(work)->resource->motions; \
        if (table->count>(ship)->requestedMotion) next=table->entries[(ship)->requestedMotion]; else next=0; (work)->motion=next; \
    } \
} while (0)
#define CHANGE_MOTION(work,ship) do { \
    (ship)->motionStarted=1; if ((ship)->requestedMotion==-1) (ship)->requestedMotion=0; (ship)->currentMotion=(ship)->requestedMotion; \
    SET_MOTION(work,ship); sbStoreEnemyMotionAnchor(work,ship); \
} while (0)

void sbCopyEnemyParentPose(Work *work) { memCopy(&work->pose,&work->parent->actor->pose,sizeof(Pose)); }
/* [V] This callback views the polymorphic work pointer as a controller payload,
 * rather than the sixteen-byte Bundle allocated by sbCreateEnemyShipBundle. */
void sbResetEnemyTrajectoryLayout(Work *work) { sbResetActorLayout(&((sbEnemyInlineLayoutWork *)work->bundle)->layout); }
s32 sbGetShipHitPlacementMode(s32 kind)
{
#ifdef PORT_GUEST
    if (port_naval_scene()) return 0; /* a match has ships only: nothing in it follows the great beasts' courses */
#endif
    if (kind==28) return 1;
    if (kind==29 && lbl_80310A1C.enemyMotionState==0) return 2;
    return 0;
}

/* NON_MATCHING: sbSignalEnemyMotionFrameEvents - Scoped table initializers, scalar arrays and aggregate forms retain local-pair stack positions and signed-versus-unsigned equality opcodes; all frame events and the original uninitialized threshold path are preserved. */
void sbSignalEnemyMotionFrameEvents(Work *work,Ship *ship,UnkTask *unused)
{
    f32 eventFrame; s16 frameIndex;
    switch (ship->kind) {
    case 24:
        if ((u8)ship->requestedMotion==1) {
            for (frameIndex=0;frameIndex<4;frameIndex++) {
                f32 frames[4]={15.0f,51.0f,70.5f,112.5f};
                if (work->motionFrame==frames[frameIndex]) { lbl_80346FC8[1]->unk61C=1; break; }
            }
        }
        break;
    case 25:
        if ((ship->requestedMotion==1)|(ship->requestedMotion==3)) {
            for (frameIndex=0;frameIndex<2;frameIndex++) {
                f32 first[2]={30.0f,90.0f},second[2]={2.0f,64.0f},selected[2];
                if ((u8)ship->requestedMotion==1) { selected[0]=first[0]; selected[1]=first[1]; }
                else { selected[0]=second[0]; selected[1]=second[1]; }
                if (work->motionFrame==selected[frameIndex]) { lbl_80346FC8[1]->unk61C=1; break; }
            }
        }
        break;
    case 35:
        if ((u8)ship->requestedMotion!=1 && 15.0f==work->motionFrame) lbl_80346FC8[1]->unk61C=1;
        break;
    case 26:
        if (ship->requestedMotion!=0) {
            /* [V] Other nonzero modes leave the eventFrame uninitialized. */
            if (ship->requestedMotion==1) eventFrame=20.0f;
            if (ship->requestedMotion==3) eventFrame=32.0f;
            if (work->motionFrame==eventFrame) lbl_80346FC8[1]->unk61C=1;
        }
        break;
    }
}

/* NON_MATCHING: sbUpdateEnemyScriptedMotion - Scalar, aggregate and volatile position backups retain motion-change argument/load scheduling; the sample, sound, frame transition and reverse position restoration follow the reference. */
void sbUpdateEnemyScriptedMotion(Work *work,Ship *ship)
{
    Pose sample; volatile Vec saved; s32 mode;
    switch (ship->kind) {
    case 24:
        saved.y=work->pose.position.y; saved.z=work->pose.position.z; saved.x=work->pose.position.x;
        sbSampleShipTrackPose(&sample,1,0.0f);
        if (sample.position.x!=ship->initialTrackPosition.x || sample.position.y!=ship->initialTrackPosition.y || sample.position.z!=ship->initialTrackPosition.z) {
            if (ship->scriptedUpdateLatched==0) scptRequestTaskOff(0x74CC);
            mode=0;
        } else mode=2;
        sbDrawEnemyFlattenedSecondaryModel(work,ship,mode);
        work->pose.position.z=saved.z; work->pose.position.y=saved.y; work->pose.position.x=saved.x;
        break;
    case 29:
        if ((u8)lbl_80310A1C.enemyMotionState==1) {
            if (ship->requestedMotion==0) { ship->requestedMotion=1; ship->currentMotion=-1; ship->requestedState=1; ship->motionStarted=0; }
        } else if ((u8)ship->requestedMotion==1) { ship->requestedMotion=0; ship->currentMotion=-1; ship->requestedState=0; ship->motionStarted=0; }
        if (ship->motionStarted==0 && ship->requestedMotion!=ship->currentMotion) CHANGE_MOTION(work,ship);
        break;
    }
    ship->scriptedUpdateLatched=1;
}

void sbDrawEnemyActiveSecondaryModel(Work *work,Ship *ship)
{
    switch (ship->kind) { case 24: sbDrawEnemyFlattenedSecondaryModel(work,ship,1); if (ship->scriptedUpdateLatched==1) scptRequestTaskOn(0x74CC); break; }
}

/* NON_MATCHING: sbDrawEnemyFlattenedSecondaryModel - Aggregate/scalar/volatile backups and staged vector sums retain FP scratch registers and load scheduling; model, pose, offsets, angle words, render modes and global drawing state are restored with the original widths. */
void sbDrawEnemyFlattenedSecondaryModel(Work *work,Ship *ship,s32 mode)
{
    Pose sample,savedPose; volatile Vec savedPosition,savedPivotOffset; Vec motionPosition; Angles savedPivotAngles;
    void *savedModel; sbEnemyModel *replacement;
    s16 savedPivotMode,savedBillboardMode; f32 savedMaterialValue; s32 savedDrawOverride;
    savedModel=work->model; replacement=work->resource->models->entries[1];
    if (replacement!=0) {
        work->model=replacement->object;
        savedPosition.y=work->pose.position.y; savedPosition.z=work->pose.position.z; savedPosition.x=work->pose.position.x; memCopy(&savedPose,&work->pose,sizeof(Pose));
        savedPivotOffset.y=work->pivotOffset.y; savedPivotOffset.z=work->pivotOffset.z; savedPivotOffset.x=work->pivotOffset.x; COPY_ANGLES(savedPivotAngles,work->pivotAngles);
        motionSamplePoseOffset(&sample,work,work->motion,work->motionFrame);
        motionPosition.z=work->pose.position.z+sample.position.z; motionPosition.y=work->pose.position.y+sample.position.y; motionPosition.x=work->pose.position.x+sample.position.x;
        work->pose.position.z=motionPosition.z; work->pose.position.y=motionPosition.y; work->pose.position.x=motionPosition.x;
        work->pivotOffset.y+=5.0f;
        work->pose.scale.x=1.0f; work->pose.scale.y=0.1f; work->pose.scale.z=1.0f;
        sbAnimateEnemySecondaryModel(work,ship,mode);
        savedPivotMode=work->usePivotTransform; savedBillboardMode=work->billboardMode; work->usePivotTransform=1; work->billboardMode=0;
        savedMaterialValue=work->unk1C; work->unk1C=170.0f; savedDrawOverride=lbl_8034753C; lbl_8034753C=1;
        actorRecordModelWithCurrentState(work);
        work->unk1C=savedMaterialValue; lbl_8034753C=savedDrawOverride; work->usePivotTransform=savedPivotMode; work->billboardMode=savedBillboardMode;
        work->pivotOffset.z=savedPivotOffset.z; work->pivotOffset.y=savedPivotOffset.y; work->pivotOffset.x=savedPivotOffset.x; COPY_ANGLES(work->pivotAngles,savedPivotAngles);
        memCopy(&work->pose,&savedPose,sizeof(Pose)); work->pose.position.z=savedPosition.z; work->pose.position.y=savedPosition.y; work->pose.position.x=savedPosition.x; work->model=savedModel;
    }
}

void sbAnimateEnemySecondaryModel(Work *work,Ship *ship,s32 mode)
{
    f32 delta; s16 duration;
    if (mode==0) return;
    ship->secondaryModelCounter++; if (work->motionFrame==0.0f) ship->secondaryModelCounter=0;
    if (ship->requestedMotion==0) {
        delta=0.0f;
        if (mode==1) { duration=40; if (ship->secondaryModelCounter>=80) ship->secondaryModelCounter=0; }
        else { duration=60; if (ship->secondaryModelCounter>=120) ship->secondaryModelCounter=0; }
        if (ship->secondaryModelCounter/duration==0) delta=delta-0.002f*ship->secondaryModelCounter;
        else { delta=-(0.002f*duration); delta+=0.002f*(ship->secondaryModelCounter-duration); }
        work->pose.scale.x+=delta; work->pose.scale.z+=delta;
    }
    if (ship->requestedMotion==4) work->pivotOffset.y-=0.15f*ship->secondaryModelCounter;
    if (ship->requestedMotion==1) { work->pivotOffset.y-=6.0f; work->pivotOffset.y-=0.15f*ship->secondaryModelCounter; }
    if (ship->requestedMotion==5) { work->pivotOffset.y-=6.0f; work->pivotOffset.y+=0.15f*ship->secondaryModelCounter; }
}

/* NON_MATCHING: sbDrawShipModel - Nested, cached-model and branch-shaped draw guards retain the model-pointer load schedule; both animation and static rendering paths keep their original arguments. */
void sbDrawShipModel(Work *work,Bundle *bundle)
{
    Ship *ship=bundle->ship; void *model;
    if ((ship->flags&0x2000)!=0) {
        if (ship->visible!=0) { model=ship->attachmentMatrix; if (work->motion!=0) sbDrawAnimatedActorWithMatrix(work,model); else sbDrawActorWithMatrix(work,model); }
    } else if (ship->visible!=0) { if (ship->blendFrames!=0) actorDrawMotionBlend(work,ship); else actorDrawMotion(work,ship); }
}

/* NON_MATCHING: sbUpdateEnemyShipMotion - Indexed and walking vectors, separate state storage and motion-change forms retain stack/GPR scheduling; the 0x8000 scope, selected row, two countdown decrements, ordered comparisons and unchecked leader path were checked against the full body. */
void sbUpdateEnemyShipMotion(Work *work,Bundle *bundle)
{
    Work motionPose; Pose currentPose,nextPose; Vec relativePosition; Angles targetAngles,angleDelta; Ship *leader,*ship=bundle->ship;
    Render *render; MotionWork *motion; Row *row; UnkTask *task; u32 leaderId; s16 axis; s32 *actorAngle,*targetAngle,*axisDelta;
    sbUpdateEnemyKindMotionState(work,ship);
    if ((ship->flags&0x40)!=0) sbAdvanceEnemyIdleMotionSequence(work,ship);
    else { sbAdvanceEnemyMotionSequence(work,ship); sbUpdateEnemyMovementMotionState(work,ship); if (ship->blendFrames!=0) ship->blendFrames--; }
    if ((ship->flags&8)!=0 && ((ship->pairedMotionRequest&127)|ship->rampFlags)==0 && ship->specialMotionState==0) {
        sbSampleShipTrackPose(&currentPose,1,0.0f); sbSampleShipTrackPose(&nextPose,1,5.0f);
        if (ship->requestedState<=1) { if (currentPose.position.y-nextPose.position.y>=1.0f) ship->requestedState=1; else ship->requestedState=0; }
        lbl_80310A1C.enemyMotionState=ship->requestedState;
    }
    if ((ship->flags&0x4000)!=0 && lbl_80310A1C.enemyMotionState!=ship->requestedState && lbl_80310A1C.enemyMotionState>=0 && lbl_80310A1C.enemyMotionState<ship->stateCount) {
        ship->requestedState=lbl_80310A1C.enemyMotionState; ship->requestedMotion=ship->config.states[ship->requestedState].baseMotion; ship->motionStarted=0;
    }
    if ((ship->flags&0x10)!=0) {
        row=&ship->config.actions[ship->actionIndex];
        if (ship->requestedMotion==row->exitMotion && ship->rampCounter==(s8)row->impactFrame) sbTriggerShipImpactEffect(bundle->impactEffect,work->pose.position.x,work->pose.position.y,work->pose.position.z);
    }
    render=bundle->render;
    if ((ship->flags&0x10000)!=0) sbBuildEnemyMotionMatrixPair(work,render);
    else { njUnitMatrix(render->modelMatrix); workApplyTransformToMatrix(render->modelMatrix,work); }
    if ((ship->flags&0x20)!=0) {
        motion=bundle->motionWork;
        if ((ship->flags&0x400)!=0) { work->pose.angles.x=0; work->pose.angles.y=0; work->pose.angles.z=0; }
        else sbUpdateEnemySpringAngles(work,motion);
        sbSampleShipTrackPose(&motion->currentPose,1,0.0f); sbSampleShipTrackPose(&motion->previousPose,1,-1.0f);
        render->frameDisplacement.x=motion->currentPose.position.x-motion->previousPose.position.x;
        render->frameDisplacement.y=motion->currentPose.position.y-motion->previousPose.position.y;
        render->frameDisplacement.z=motion->currentPose.position.z-motion->previousPose.position.z;
    }
    if ((ship->flags&0x1000)!=0) work->pose.angles.y+=32768;
    if (ship->kind==28 || ship->kind==36) {
        shipFindById(lbl_803472B0); sbSampleShipTrackPose(&currentPose,0,0.0f); sbSampleShipTrackPose(&nextPose,1,0.0f);
        relativePosition.x=currentPose.position.x-nextPose.position.x; relativePosition.y=currentPose.position.y-nextPose.position.y; relativePosition.z=currentPose.position.z-nextPose.position.z;
        directionVectorToAngles(&relativePosition,&targetAngles);
        actorAngle=&work->pose.angles.x; targetAngle=&targetAngles.x; axisDelta=&angleDelta.x;
        for (axis=0;axis<3;axis++,axisDelta++,targetAngle++,actorAngle++) { *axisDelta=*targetAngle-*actorAngle; NORMALIZE(*axisDelta); *actorAngle+=*axisDelta; }
    }
    if ((ship->flags&0x380)!=0) sbApplyEnemyLockedAngles(work,ship);
    if ((ship->flags&0x8000)==0) {
        if (ship->blendFrames!=0) ship->blendFrames--;
        if (ship->motionStarted==0 && ship->requestedMotion!=ship->currentMotion) { if (ship->kind==26 || ship->kind==27) ship->blendFrames=1; else ship->blendFrames=5; }
    }
    if ((ship->flags&1)!=0) {
        switch (ship->config.actions[ship->actionIndex].aimMode) { case 0: sbUpdateEnemyMotionRamp(work,ship); break; case 1: sbUpdateEnemyAimBlend(work,ship); break; }
    }
    if (ship->motionStarted==0 && ship->requestedMotion!=ship->currentMotion) CHANGE_MOTION(work,ship);
    if ((ship->flags&0x2000)==0) {
        render=bundle->render;
        if ((ship->flags&0x10000)!=0) sbBuildEnemyMotionMatrixPair(work,render);
        else {
            njUnitMatrix(render->worldMatrix); workApplyTransformToMatrix(render->worldMatrix,work);
            if (work->motion!=0) { sbSampleActorMotionPose(work,&motionPose); workApplyTransformToMatrix(render->worldMatrix,&motionPose); }
            sbSetShipMatrixPair(1,render->modelMatrix,render->worldMatrix);
        }
        if ((ship->flags&0x1800)!=0 && ship->requestedState==2) ship->unk134=0;
    } else {
        leaderId=work->resource->parameters->count>14 ? work->resource->parameters->values[14] : 0;
        task=mldFindTaskById(leaderId); if (task==0) debugPrintf(sbEnemyMissingLeaderMessage,work->actorId);
        leader=((Work *)task->unk24)->bundle->ship;
        if (ship->requestedMotion!=ship->currentMotion) ship->motionStarted=0;
        if (leader->requestedState<ship->stateCount && ship->requestedState!=leader->requestedState) ship->requestedState=leader->requestedState;
        if (leader->unk134!=0 && (leader->unk134&(1<<ship->unk134))!=0) ship->visible=0;
    }
}

/* NON_MATCHING: sbUpdateEnemyKindMotionState - Indexed/walking coordinates and explicit completion forms retain FP/GPR allocation and switch scheduling; cached scene state and every kind-specific transition are preserved. */
void sbUpdateEnemyKindMotionState(Work *work,Ship *ship)
{
    Pose currentPose,nextPose; s32 finished,changed; s8 sceneState; s16 axis; f32 *currentCoordinate,*anchorCoordinate;
    switch (ship->kind) {
    case 36:
        if (ship->requestedState==2) {
            FINISHED(work,ship,finished);
            if (finished==1 && ship->requestedMotion==2) { ship->requestedState=0; lbl_80310A1C.enemyMotionState=0; }
        } else {
            sbSampleShipTrackPose(&currentPose,1,0.0f); sbSampleShipTrackPose(&nextPose,1,1.0f);
            if (nextPose.position.y-currentPose.position.y>=0.1f) ship->trackRiseLatched=1;
            else if (ship->trackRiseLatched==1) { ship->trackRiseLatched=0; ship->requestedState=2; lbl_80310A1C.enemyMotionState=2; }
        }
        break;
    case 27:
        sceneState=lbl_80310A1C.enemyMotionState;
        if (ship->trackMovementArmed!=0) {
            changed=0; currentCoordinate=&work->pose.position.x; anchorCoordinate=&ship->anchorPosition.x;
            for (axis=0;axis<3;axis++,currentCoordinate++,anchorCoordinate++) if ((*currentCoordinate-*anchorCoordinate<=-1.0f)|(*currentCoordinate-*anchorCoordinate>=1.0f)) { *anchorCoordinate=*currentCoordinate; changed=1; }
            if (changed!=0) ship->requestedState=1;
            lbl_80310A1C.enemyMotionState=ship->requestedState;
        }
        if (sceneState==2) { sbStoreEnemyMotionAnchor(work,ship); ship->requestedState=0; ship->trackMovementArmed=1; lbl_80310A1C.enemyMotionState=0; }
        break;
    case 25:
        sceneState=lbl_80310A1C.enemyMotionState;
        if (ship->trackMovementArmed!=0) {
            changed=0; currentCoordinate=&work->pose.position.x; anchorCoordinate=&ship->anchorPosition.x;
            for (axis=0;axis<3;axis++,currentCoordinate++,anchorCoordinate++) if ((*currentCoordinate-*anchorCoordinate<=-1.0f)|(*currentCoordinate-*anchorCoordinate>=1.0f)) { *anchorCoordinate=*currentCoordinate; changed=1; }
            if (changed!=0) { ship->requestedState=3; lbl_80310A1C.enemyMotionState=3; }
        } else if (sceneState==2) { sbStoreEnemyMotionAnchor(work,ship); ship->requestedState=2; ship->flags|=0x40; ship->trackMovementArmed=1; lbl_80310A1C.enemyMotionState=2; }
        break;
    case 26:
        if ((u8)lbl_80310A1C.enemyMotionState==2) { ship->requestedState=2; ship->flags&=~8; }
        break;
    case 29: ship->requestedState=(u8)lbl_80310A1C.enemyMotionState==1 ? 1 : 0; break;
    }
}

void sbApplyEnemyLockedAngles(Work *work,Ship *ship)
{
    if ((ship->flags&0x80)!=0) { NORMALIZE(ship->anchorAngles.x); work->pose.angles.x=ship->anchorAngles.x; }
    if ((ship->flags&0x100)!=0) { NORMALIZE(ship->anchorAngles.y); work->pose.angles.y=ship->anchorAngles.y; }
    if ((ship->flags&0x200)!=0) { NORMALIZE(ship->anchorAngles.z); work->pose.angles.z=ship->anchorAngles.z; }
}

/* NON_MATCHING: sbUpdateEnemyMovementMotionState - Both pose declaration orders and indexed/walking coordinate probes retain pose stack slots and sample setup; all ordered thresholds, counter comparisons and anchor updates are preserved. */
void sbUpdateEnemyMovementMotionState(Work *work,Ship *ship)
{
    Pose probePose,currentPose; f32 frame; f32 *currentCoordinate,*savedCoordinate; s32 changed; s16 axis;
    if (ship->unkA!=0) return;
    if (ship->requestedState==0 && ship->requestedMotion==0) {
        changed=0; currentCoordinate=&work->pose.position.x; savedCoordinate=&ship->anchorPosition.x;
        for (axis=0;axis<3;axis++,currentCoordinate++,savedCoordinate++) if ((*currentCoordinate-*savedCoordinate<=-0.01f)|(*currentCoordinate-*savedCoordinate>=0.01f)) { *savedCoordinate=*currentCoordinate; changed=1; }
        if (changed!=0) { ship->requestedState=1; lbl_80310A1C.enemyMotionState=1; }
    }
    if (ship->requestedState==1 && ship->requestedMotion==1) {
        frame=1.0f+ship->config.movementProbeFrameOffset; sbSampleShipTrackPose(&currentPose,1,0.0f); sbSampleShipTrackPose(&probePose,1,frame);
        changed=0; currentCoordinate=&currentPose.position.x; savedCoordinate=&probePose.position.x;
        for (axis=0;axis<3;axis++,currentCoordinate++,savedCoordinate++) if ((*currentCoordinate-*savedCoordinate<=-0.01f)|(*currentCoordinate-*savedCoordinate>=0.01f)) { changed=1; break; }
        if (changed==0 && lbl_803472B4==ship->unk20-1) { sbStoreEnemyMotionAnchor(work,ship); ship->requestedState=0; lbl_80310A1C.enemyMotionState=0; }
    }
}

/* [V] The signed selector is compared with 255, so -1 does not terminate the
 * search. Its last successor can be the following state's first byte. */
typedef struct SequenceWindow { s8 v[13]; } SequenceWindow;
#define FOLLOW_SEQUENCE(ship,current,index) ((ship)->requestedMotion=((SequenceWindow *)(current)->sequence)->v[(index)+1])
/* NON_MATCHING: sbAdvanceEnemyMotionSequence - Direct/cached configuration, signed counter and sequence-window probes retain selector addresses and loop registers; the signed-255 test and terminal successor read are preserved. */
void sbAdvanceEnemyMotionSequence(Work *work,Ship *ship)
{
    Config *config=&ship->config;
    State *current=&config->states[ship->requestedState]; s32 finished; s16 sequenceIndex; s8 motionSelector;
    if (ship->requestedMotion==current->baseMotion) return;
    FINISHED(work,ship,finished);
    if (finished==1) {
        ship->motionStarted=0;
        for (sequenceIndex=0;sequenceIndex<12;sequenceIndex++) { motionSelector=current->sequence[sequenceIndex]; if (motionSelector==255) break;
            if (ship->currentMotion==motionSelector) { FOLLOW_SEQUENCE(ship,current,sequenceIndex); ship->blendFrames=2; break; }
        }
    } else if (ship->requestedState==1 && ship->requestedMotion==config->states[1].sequence[0]) {
        ship->motionStarted=0; ship->currentMotion=-2; ship->requestedMotion=config->states[1].sequence[1]; ship->blendFrames=5; scptRequestTaskOn(0x74CC);
    }
}
/* NON_MATCHING: sbAdvanceEnemyIdleMotionSequence - Boolean/bitwise guards, direct/cached configuration and explicit completion probes retain predicate and loop scheduling; no blend-count write is added to this transition path. */
void sbAdvanceEnemyIdleMotionSequence(Work *work,Ship *ship)
{
    Config *config=&ship->config;
    State *current; s32 finished; s16 sequenceIndex; s8 motionSelector;
    if ((((ship->pairedMotionRequest&127)!=0)|(ship->rampFlags!=0))==0 && ship->specialMotionState==0) {
        current=&config->states[ship->requestedState];
        if (ship->requestedMotion==current->baseMotion) return;
        FINISHED(work,ship,finished);
        if (finished==1) {
            ship->motionStarted=0;
            for (sequenceIndex=0;sequenceIndex<12;sequenceIndex++) { motionSelector=current->sequence[sequenceIndex]; if (motionSelector==255) break;
                if (ship->currentMotion==motionSelector) { FOLLOW_SEQUENCE(ship,current,sequenceIndex); break; }
            }
        }
    }
}

void sbFreeEnemyShipBundle(Bundle *bundle)
{
    MotionWork *motion;
    if (bundle!=0) {
        memFree(bundle->ship); memFree(bundle->render);
        if (bundle->impactEffect!=0) memFree(bundle->impactEffect);
        motion=bundle->motionWork;
        if (motion!=0) { memset(&motion->rollSpring,0,sizeof(Spring)); memset(&motion->yawSpring,0,sizeof(Spring)); memset(&motion->pitchSpring,0,sizeof(Spring)); memFree(motion); }
        memset(bundle,0,sizeof(Bundle)); memFree(bundle);
    }
}

/* NON_MATCHING: sbCreateEnemyShipBundle - Byte/word kind, switch-order and aggregate allocation probes retain parameter registers and the unused original stack reservation; all allocations, initializers and unchecked leader-kind paths remain complete. */
Bundle *sbCreateEnemyShipBundle(Work *work)
{
    Bundle *bundle; Ship *ship,*leader; UnkTask *task; MotionWork *motion;
    sbEnemyImpactEffectStorage *effect; Render *render; u32 kindOrLeaderId; s8 kind;
    f32 bankScale,springRadius,damping,lookAheadFrames;
    bundle=fn_801E1C7C(sizeof(Bundle)); memset(bundle,0,sizeof(Bundle));
    kindOrLeaderId=work->resource->parameters->count>14 ? work->resource->parameters->values[14] : 0;
    if ((kindOrLeaderId&0xFF00)!=0) {
        task=mldFindTaskById(kindOrLeaderId); if (task==0) debugPrintf(sbEnemyMissingLeaderMessage,work->actorId);
        leader=((Work *)task->unk24)->bundle->ship;
        if (leader->kind==32) kind=51;
        if (leader->kind==28) kind=50;
    } else kind=(s8)(u8)kindOrLeaderId;
    ship=fn_801E1C7C(sizeof(Ship)); memset(ship,0,sizeof(Ship));
    ship->visible=1; ship->kind=kind; ship->motionStarted=1; ship->unk20=lbl_8030B4D4.unk2D4;
    bundle->ship=ship; ship->requestedMotion=0; sbStoreEnemyMotionAnchor(work,ship); sbInitEnemyMotionConfig(work,ship); ship->initialFlags=ship->flags;
    render=fn_801E1C7C(sizeof(Render)); memset(render,0,sizeof(Render)); bundle->render=render;
    if ((ship->flags&0x20)!=0) {
        switch (ship->kind) {
        case 29: case 32: case 51: bankScale=25.0f; springRadius=2.0f; damping=0.96f; lookAheadFrames=50.0f; break;
        case 26: bankScale=32.0f; springRadius=6.0f; damping=0.96f; lookAheadFrames=40.0f; break;
        default: bankScale=32.0f; springRadius=12.0f; damping=0.96f; lookAheadFrames=30.0f; break;
        }
        motion=fn_801E1C7C(sizeof(MotionWork)); memset(motion,0,sizeof(MotionWork));
        motion->initialized=0; motion->bankScale=bankScale; motion->springRadius=springRadius; motion->damping=damping; motion->lookAheadFrames=lookAheadFrames; bundle->motionWork=motion;
    } else bundle->motionWork=0;
    if ((ship->flags&0x10)!=0) {
        effect=fn_801E1C7C(sizeof(sbEnemyImpactEffectStorage)); memset(effect,0,sizeof(sbEnemyImpactEffectStorage));
        sbInitShipImpactEffect(effect); sbConfigureShipImpactEffect(effect,work->control,0xB5A4,0x2904); bundle->impactEffect=effect;
    } else bundle->impactEffect=0;
    return bundle;
}

void sbUpdateEnemyLayoutMotionRequests(Work *work,Control *control,Ship *ship)
{
    sbUpdateActorLayout(control);
    if ((ship->flags&1)!=0) { sbRequestEnemyPairedMotion(control,ship); sbUpdateEnemyPairedMotion(work,ship); }
    if ((ship->flags&4)!=0) {
        if (control->stateChanged!=0 && control->state==2) { ship->timedMotionState=1; ship->timedMotionIndex=0; }
        sbUpdateEnemyTimedMotion(work,ship);
    }
    if ((ship->flags&2)!=0) {
        if (control->specialMotionPending!=0) {
            if (ship->config.specialMotions[ship->requestedState]==-1) ship->specialMotionIndex=0; else ship->specialMotionIndex=ship->requestedState;
            ship->specialMotionState=1;
        }
        sbUpdateEnemySpecialMotion(work,ship);
    }
}

/* NON_MATCHING: sbUpdateEnemySpecialMotion - Direct/cached configuration, cached/reloaded selectors and completion forms retain animation argument scheduling; signed-halfword midpoint, restart and special-state completion paths are preserved. */
void sbUpdateEnemySpecialMotion(Work *work,Ship *ship)
{
    Config *config=&ship->config;
    s8 desired; s32 finished;
    if (ship->specialMotionState==0) return;
    if (ship->specialMotionState==1) {
        ship->specialMotionState=2; sbStoreEnemyMotionAnchor(work,ship); desired=config->specialMotions[ship->specialMotionIndex];
        if (ship->requestedMotion!=desired) {
            ship->motionStarted=0; desired=config->specialMotions[ship->specialMotionIndex]; if (desired==-1) ship->requestedMotion=config->specialMotions[0]; else ship->requestedMotion=desired;
        } else {
            if (work->motionFrame<(f32)((s16)work->motion->frameCount>>1)) return;
            ship->motionStarted=1; ship->currentMotion=ship->requestedMotion; SET_MOTION(work,ship);
        }
    }
    FINISHED(work,ship,finished);
    if (finished==1) {
        sbStoreEnemyMotionAnchor(work,ship); ship->specialMotionState=0; ship->motionStarted=0;
        if (ship->requestedMotion==ship->currentMotion) ship->currentMotion=-1;
        ship->requestedMotion=config->states[ship->requestedState].baseMotion;
    }
}

void sbBuildEnemyMotionMatrixPair(Work *work,Render *render)
{
    Work worldMotionPose,modelMotionPose;
    njUnitMatrix(render->worldMatrix); workApplyTransformToMatrix(render->worldMatrix,work);
    if (work->motion!=0) { sbSampleActorMotionPose(work,&worldMotionPose); workApplyTransformToMatrix(render->worldMatrix,&worldMotionPose); }
    njUnitMatrix(render->modelMatrix); workApplyTransformToMatrix(render->modelMatrix,work);
    if (work->motion!=0) { sbSampleActorMotionPose(work,&modelMotionPose); workApplyTransformToMatrix(render->modelMatrix,&modelMotionPose); }
    sbSetShipMatrixPair(1,render->modelMatrix,render->worldMatrix);
}

void sbUpdateEnemyEffectTransform(Work *work,Control *control,u8 unused)
{
    Matrix matrix; njUnitMatrix(matrix); workApplyTransformToMatrix(matrix,work); sbUpdateActorEffectTransform(control,matrix);
}
void sbResetEnemy02TrajectoryLayout(Work *work)
{
    if (work->bundle!=0) { sbResetActorLayout(&work->bundle->render->layout); sbRefreshEnemyTrackMotionState(work); }
}
void sbSampleEnemyTrackPose(Pose *out,s32 side,f32 frame) { sbSampleShipTrackPose(out,side,frame); }

/* [V] Each spring performs the float additions/multiplication before the
 * double-precision circumference conversion, as at 801268D8 and its copies. */
#define SPRING_STEP(spring,value) do { \
    if ((spring)->initialized==0) (value)=(spring)->currentAngle; \
    else { \
        (spring)->velocity+=(f32)(0.005444444444444445*njSin((s32)((spring)->targetAngle-(spring)->currentAngle))); \
        (spring)->velocity*=(spring)->damping; \
        (spring)->currentAngle+=(f32)(65536.0*((f64)(spring)->velocity/(3.14159265*(2.0f*(spring)->radius)))); \
        (value)=(spring)->currentAngle; \
    } \
} while (0)
#define SPRING_INIT(spring,angle,motion) do { \
    s32 initial; f32 damping,coefficient; \
    memset(spring,0,sizeof(Spring)); initial=(angle); damping=(motion)->damping; coefficient=(motion)->springRadius; \
    (spring)->currentAngle=(f32)initial; (spring)->velocity=0.0f; (spring)->unkC=0.0f; \
    (spring)->targetAngle=(f32)initial; (spring)->radius=coefficient; (spring)->damping=damping; (spring)->initialized=1; \
} while (0)

/* NON_MATCHING: sbUpdateEnemySpringAngles - Short casts, explicit stored-word normalization and cached spring initializer probes retain normalization arithmetic and conversion scratch scheduling; all samples, damping, float/double boundaries and trigonometric calls agree with the reference. */
void sbUpdateEnemySpringAngles(Work *work,MotionWork *motion)
{
    Vec delta; f32 speed,springValue,bankRadians; s32 headingDelta,firstAngle,secondAngle;
    if (motion->initialized==0) {
        motion->initialized=1; sbSampleShipTrackPathPose(&work->pose,1,0.0);
        SPRING_INIT(&motion->rollSpring,work->pose.angles.z,motion);
        SPRING_INIT(&motion->yawSpring,work->pose.angles.y,motion);
        SPRING_INIT(&motion->pitchSpring,work->pose.angles.x,motion);
    }
    sbSampleShipTrackPose(&motion->currentPose,1,0.0f); sbSampleShipTrackPose(&motion->nextPose,1,1.0f); sbSampleShipTrackPose(&motion->previousPose,1,-1.0f);
    sbSampleShipTrackPose(&motion->lookAheadPose,1,motion->lookAheadFrames); sbSampleShipTrackPose(&motion->previousLookAheadPose,1,(f32)(motion->lookAheadFrames-1.0));
    NARROW_STORED(work->pose.angles.x);
    NARROW_STORED(work->pose.angles.y);
    NARROW_STORED(work->pose.angles.z);
    delta.x=motion->currentPose.position.x-motion->previousPose.position.x;
    delta.y=motion->currentPose.position.y-motion->previousPose.position.y;
    delta.z=motion->currentPose.position.z-motion->previousPose.position.z;
    speed=njScalor(&delta);
    NARROW_STORED(work->pose.angles.x);
    NARROW_STORED(work->pose.angles.y);
    NARROW_STORED(work->pose.angles.z);
    firstAngle=SHORT_ANGLE(work->pose.angles.y); NARROW_STORED(motion->previousPose.angles.y);
    headingDelta=SHORT_ANGLE(firstAngle-motion->previousPose.angles.y);
    springValue=njSin(headingDelta*30); springValue=speed*springValue;
    bankRadians=(f32)atan2(30.0f*springValue,5.0);
    motion->rollSpring.targetAngle=(motion->bankScale/90.0f)*(f32)(s32)(10430.381f*bankRadians);
    SPRING_STEP(&motion->rollSpring,springValue);
    work->pose.angles.z-=SHORT_ANGLE((s32)springValue);
    motion->yawSpring.targetAngle=(f32)SHORT_ANGLE(motion->lookAheadPose.angles.y);
    SPRING_STEP(&motion->yawSpring,springValue);
    work->pose.angles.y=SHORT_ANGLE((s32)springValue);
    firstAngle=SHORT_ANGLE(motion->lookAheadPose.angles.x); secondAngle=SHORT_ANGLE(motion->currentPose.angles.x);
    motion->pitchSpring.targetAngle=((f32)firstAngle-(f32)secondAngle)*0.5f+(f32)secondAngle;
    SPRING_STEP(&motion->pitchSpring,springValue);
    work->pose.angles.x=SHORT_ANGLE((s32)springValue);
}

void sbInitEnemyMotionConfig(Work *work,Ship *ship)
{
    memset(&ship->config,255,sizeof(Config));
    switch (ship->kind) {
    case 24: ship->stateCount=sbInitEnemyMotionConfigKind24(&ship->config); work->motionRate*=sbEnemyFastMotionRateMultiplier; ship->flags=0x8000; break;
    case 25: ship->stateCount=sbInitEnemyMotionConfigKind25(&ship->config); ship->flags=0x8000; break;
    case 35: ship->stateCount=sbInitEnemyMotionConfigKind35(&ship->config); ship->flags=0x6A; break;
    case 26: ship->stateCount=sbInitEnemyMotionConfigKind26(&ship->config); ship->flags=0x68; ship->requestedState=1; break;
    case 27: ship->stateCount=sbInitEnemyMotionConfigKind27(&ship->config); work->motionRate*=sbEnemyFastMotionRateMultiplier; ship->flags=0x60; break;
    case 36: ship->stateCount=sbInitEnemyMotionConfigKind36(&ship->config); ship->flags=0x6E2; break;
    case 37: ship->stateCount=sbInitEnemyMotionConfigKind37(&ship->config); ship->flags=0x62; break;
    case 38: ship->stateCount=sbInitEnemyMotionConfigKind38(&ship->config); ship->flags=0x20; break;
    case 40: case 41: ship->stateCount=sbInitEnemyMotionConfigKinds40And41(&ship->config); ship->flags=0x62; break;
    case 29: ship->stateCount=sbInitEnemyMotionConfigKind29(&ship->config); ship->flags=0x10062; break;
    case 30: case 31: ship->stateCount=sbInitEnemyMotionConfigKinds30And31(&ship->config); ship->flags=0x62; break;
    case 32: ship->stateCount=sbInitEnemyMotionConfigKind32(&ship->config); ship->flags=0x1062; break;
    case 51: ship->stateCount=sbInitEnemyMotionConfigKind51(&ship->config); ship->flags=0x3060; break;
    case 28: ship->stateCount=sbInitEnemyMotionConfigKind28(&ship->config); ship->flags=0x14840; break;
    case 50: ship->stateCount=sbInitEnemyMotionConfigKind50(&ship->config); ship->flags=0x2040; break;
    default: ship->kind=0; ship->stateCount=sbInitEnemyMotionConfigDefault(&ship->config); ship->flags=0x40; break;
    }
}

void sbSetEnemyMotionBlendFrames(Ship *ship,s32 count) { ship->blendFrames=count; }
/* NON_MATCHING: sbEnemyTrackAnglesDiffer - Pointer/index and scalar-pool binding shapes retain different owned float relocations; angle-word differences and both ordered threshold tests follow the reference. */
s32 sbEnemyTrackAnglesDiffer(Work *unused,f32 firstFrame,f32 secondFrame)
{
    Pose firstPose,secondPose; s32 *secondAngles,*firstAngles; s16 axis;
    sbSampleShipTrackPose(&firstPose,1,firstFrame); sbSampleShipTrackPose(&secondPose,1,secondFrame);
    secondAngles=&secondPose.angles.x; firstAngles=&firstPose.angles.x;
    for (axis=0;axis<3;axis++) if (((f32)(firstAngles[axis]-secondAngles[axis])<=-10.0f)|((f32)(firstAngles[axis]-secondAngles[axis])>=10.0f)) return 1;
    return 0;
}

void sbStoreEnemyMotionAnchor(Work *work,Ship *ship)
{
    if ((ship->flags&0x400)!=0) return;
    COPY_VEC(ship->anchorPosition,work->pose.position);
    if ((ship->flags&0x80)==0) ship->anchorAngles.x=work->pose.angles.x;
    if ((ship->flags&0x100)==0) ship->anchorAngles.y=work->pose.angles.y;
    if ((ship->flags&0x200)==0) ship->anchorAngles.z=work->pose.angles.z;
}

/* NON_MATCHING: sbUpdateEnemyMotionRamp - Byte/word selector and direct/cached configuration probes retain predicate/load scheduling; unsigned byte duration and signed halfword countdown boundaries are preserved. */
void sbUpdateEnemyMotionRamp(Work *work,Ship *ship)
{
    Config *config=&ship->config; s32 baseMotion=config->states[ship->requestedState].baseMotion; Row *row=&config->actions[ship->actionIndex];
    s32 entryMotion=row->entryMotion,exitMotion=row->exitMotion,rampFrames=row->rampFrames;
    if (ship->requestedMotion==baseMotion && (ship->rampFlags&1)!=0) return;
    if (ship->requestedMotion==baseMotion && (ship->rampFlags&4)!=0) {
        ship->rampCounter--; if (ship->rampCounter<=0) { ship->rampCounter=0; ship->rampFlags=0; } return;
    }
    if ((ship->pairedMotionRequest&127)==0) return;
    if (ship->requestedMotion==entryMotion) { if (ship->rampCounter<(u8)rampFrames) ship->rampCounter++; }
    else if (ship->requestedMotion==exitMotion && ship->rampCounter>0) ship->rampCounter--;
}

/* The four cases use distinct sample pairs in the reference. Keep those
 * temporaries separate while sharing the reviewed angle arithmetic. */
#define AIM_ANGLES(work,first,second,delta,rotation,difference,divisor,multiplier) do { \
    s32 *actual,*desired,*change; s16 axis; \
    (delta).x=(first).position.x-(second).position.x; \
    (delta).y=(first).position.y-(second).position.y; (delta).z=(first).position.z-(second).position.z; \
    directionVectorToAngles(&(delta),&(rotation)); actual=&(work)->pose.angles.x; desired=&(rotation).x; change=&(difference).x; \
    for (axis=0;axis<3;axis++) { change[axis]=desired[axis]-actual[axis]; NORMALIZE(change[axis]); \
        change[axis]/=(divisor); change[axis]*=(multiplier); actual[axis]+=change[axis]; } \
} while (0)
/* NON_MATCHING: sbUpdateEnemyAimBlend - Indexed/walking angle loops, independent sample locals and signed duration probes retain sample stack slots and GPR allocation; all four aiming paths preserve signed division before multiplication and the original angle wraps. */
void sbUpdateEnemyAimBlend(Work *work,Ship *ship)
{
    Pose directSource,directTarget,releaseSource,releaseTarget,entrySource,entryTarget,exitSource,exitTarget; Angles rotation,difference; Vec directDelta,releaseDelta,entryDelta,exitDelta;
    Row *row=&ship->config.actions[ship->actionIndex]; s8 baseMotion=ship->config.states[ship->requestedState].baseMotion;
    s8 entryMotion=row->entryMotion,exitMotion=row->exitMotion,rampFrames=row->rampFrames; s32 remaining; f32 frame;
    if (ship->requestedMotion==baseMotion && (ship->rampFlags&1)!=0) {
        shipFindById(lbl_803472B0); sbSampleShipTrackPose(&directSource,0,0.0f); sbSampleShipTrackPose(&directTarget,1,0.0f);
        AIM_ANGLES(work,directSource,directTarget,directDelta,rotation,difference,1,1);
    } else if (ship->requestedMotion==baseMotion && (ship->rampFlags&4)!=0) {
        ship->rampCounter--; if (ship->rampCounter<=0) { ship->rampCounter=0; ship->rampFlags=0; }
        remaining=ship->rampCounter; frame=(f32)remaining; shipFindById(lbl_803472B0);
        sbSampleShipTrackPose(&releaseSource,0,(f32)remaining); sbSampleShipTrackPose(&releaseTarget,1,frame);
        AIM_ANGLES(work,releaseSource,releaseTarget,releaseDelta,rotation,difference,(u8)rampFrames,ship->rampCounter);
    } else if ((ship->pairedMotionRequest&127)!=0) {
        if (ship->requestedMotion==entryMotion) {
            if (ship->rampCounter<(u8)rampFrames) ship->rampCounter++;
            remaining=(s16)(u8)rampFrames-ship->rampCounter; frame=(f32)remaining; shipFindById(lbl_803472B0);
            sbSampleShipTrackPose(&entrySource,0,(f32)remaining); sbSampleShipTrackPose(&entryTarget,1,frame);
            AIM_ANGLES(work,entrySource,entryTarget,entryDelta,rotation,difference,(s16)(u8)rampFrames,ship->rampCounter);
        } else if (ship->requestedMotion==exitMotion) {
            if (ship->rampCounter>0) ship->rampCounter--;
            shipFindById(lbl_803472B0); sbSampleShipTrackPose(&exitSource,0,0.0f); sbSampleShipTrackPose(&exitTarget,1,0.0f);
            AIM_ANGLES(work,exitSource,exitTarget,exitDelta,rotation,difference,1,1);
        }
    }
}

void sbUpdateEnemyTimedMotion(Work *work,Ship *ship)
{
    Config *config=&ship->config;
    if (ship->timedMotionState==0) return;
    if (ship->timedMotionState==1) {
        ship->timedMotionState=2; ship->motionStarted=1; sbStoreEnemyMotionAnchor(work,ship); ship->requestedMotion=config->actions[ship->timedMotionIndex].timedMotion;
    }
    if (work->motionFrame<(f32)work->motion->frameCount-config->completionLeadFrames*work->motionRate) return;
    sbStoreEnemyMotionAnchor(work,ship); ship->timedMotionState=0; ship->motionStarted=0;
    if (ship->requestedMotion==ship->currentMotion) ship->currentMotion=-1;
    ship->requestedMotion=config->states[ship->requestedState].baseMotion;
}

/* NON_MATCHING: sbUpdateEnemyPairedMotion - Signed/unsigned flags and halfword/word delay-local probes retain control predicate scheduling; both sound counters, start/stop flags and animation completion paths follow the reference. */
void sbUpdateEnemyPairedMotion(Work *work,Ship *ship)
{
    Config *config=&ship->config; Row *row=&config->actions[ship->actionIndex]; s8 rampFrames,exitRampFrames;
    u8 entryMotion,exitMotion; s32 stopDelay,startDelay;
    if (ship->taskStopCountdown!=0) {
        ship->taskStopCountdown--; if (ship->taskStopCountdown==0 && ship->activeTaskId!=0) { scptRequestTaskOff(ship->activeTaskId); ship->activeTaskId=0; }
    }
    if (ship->taskStartCountdown!=0) {
        ship->taskStartCountdown--; if (ship->taskStartCountdown<=0) { ship->taskStartCountdown=0; ship->activeTaskId=row->taskId; scptRequestTaskOn(ship->activeTaskId); }
    }
    if ((ship->pairedMotionRequest&127)==0) return;
    rampFrames=row->rampFrames; exitRampFrames=row->exitRampFrames; entryMotion=row->entryMotion; exitMotion=row->exitMotion; stopDelay=row->taskStopDelay; startDelay=row->taskStartDelay;
    if ((ship->pairedMotionRequest&128)!=0) {
        ship->pairedMotionRequest&=127; ship->motionStarted=0;
        if (ship->requestedMotion==ship->currentMotion) ship->currentMotion=-1;
        sbStoreEnemyMotionAnchor(work,ship);
        if ((ship->pairedMotionRequest&127)==1) { ship->rampFlags=0; ship->rampCounter=0; ship->requestedMotion=entryMotion; ship->taskStartCountdown=startDelay; ship->taskStopCountdown=stopDelay; }
        else { ship->rampFlags=2; ship->rampCounter=(u8)exitRampFrames; ship->requestedMotion=exitMotion; }
    } else {
        if (work->motionFrame<(f32)work->motion->frameCount-config->completionLeadFrames*work->motionRate) return;
        sbStoreEnemyMotionAnchor(work,ship); ship->pairedMotionRequest=0; ship->unk8=0; ship->motionStarted=0;
        if (ship->requestedMotion==(s8)exitMotion) { ship->rampCounter=(u8)rampFrames; ship->rampFlags=4; }
        else ship->rampFlags=1;
        ship->requestedMotion=config->states[ship->requestedState].baseMotion;
    }
}

void sbRequestEnemyPairedMotion(Control *control,Ship *ship)
{
    s32 controlFlag;
    if (control->unk2E4!=0) {
        control->attackStartCount++;
        if (lbl_803472A4->unk4C==0) { controlFlag=control->control->unk24; ship->pairedMotionRequest=(u8)-127; ship->actionIndex=0; if (controlFlag!=0) ship->unk16=1; }
    }
    if (control->unk2F0!=0) {
        control->fireCount++;
        if (lbl_803472A4->unk4C==0) { controlFlag=control->control->unk24; ship->pairedMotionRequest=(u8)-126; ship->actionIndex=0; if (controlFlag!=0) ship->unk16=1; }
    }
}

/* NON_MATCHING: sb_arm - Switch and separated initialization dispatch plus explicit unused-argument probes retain task GPR allocation; initialization fallthrough, unchecked leader lookup and complete cleanup are preserved. */
void sb_arm(UnkTask *task)
{
    Work *work=task->unk24; Bundle *bundle,*leaderBundle; Ship *ship; Render *render,*leaderRender; void *matrix; u32 leaderId;
    switch (task->unk19[0]) {
    case 0: case 254: texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1; break;
    case 1:
        work->bundle=sbCreateEnemyShipBundle(work); ship=work->bundle->ship;
        matrix=fn_801E1C7C(sizeof(Matrix)); memset(matrix,0,sizeof(Matrix)); ship->attachmentMatrix=matrix;
        ship->unk134=work->resource->parameters->count>13 ? work->resource->parameters->values[13] : 0;
        leaderId=work->resource->parameters->count>14 ? work->resource->parameters->values[14] : 0;
        work->leaderTask=mldFindTaskById(leaderId); if (work->leaderTask==0) debugPrintf(sbArmMissingLeaderMessage,work->actorId);
        work->leaderBundle=((Work *)work->leaderTask->unk24)->bundle; task->unk19[0]=2;
        /* fall through */
    case 2:
        if (scptTskUpdateActor(task->unk24)!=0) break;
        bundle=work->bundle; leaderBundle=work->leaderBundle; ship=bundle->ship; render=bundle->render; matrix=ship->attachmentMatrix; leaderRender=leaderBundle->render;
        sbDrawShipModel(work,bundle); sbBuildAttachedActorMatrix(leaderRender->worldMatrix,work,0,0,matrix);
        sbUpdateEnemyShipMotion(work,bundle); sbUpdateEnemyEffectTransform(work,&render->layout,(u8)ship->kind); break;
    case 255:
        bundle=work->bundle; ship=bundle->ship;
        if (ship!=0 && ship->attachmentMatrix!=0) { memFree(ship->attachmentMatrix); ship->attachmentMatrix=0; }
        sbFreeEnemyShipBundle(bundle); work->bundle=0; scptTskReleaseActor(task->unk24);
        if (work->textureList!=0) texListRelease(work->textureList,0);
        mapReleaseTaskRecordAndCollider(task); break;
    }
}

void sbCopyEnemy02ParentPose(Work *work) { memCopy(&work->pose,&work->parent->actor->pose,sizeof(Pose)); }
void sbRefreshEnemyTrackMotionState(Work *work)
{
    Pose sample; Bundle *bundle=work->bundle; MotionWork *motion=bundle->motionWork; Ship *ship=bundle->ship;
    if (bundle->motionWork!=0) motion->initialized=0;
    if (ship->initialTrackPoseValid==0) {
        sbSampleEnemyTrackPose(&sample,1,lbl_8034A350);
        if (lbl_8034A350!=sample.position.x || lbl_8034A350!=sample.position.y || lbl_8034A350!=sample.position.z || sample.angles.x!=0 || sample.angles.y!=0 || sample.angles.z!=0) {
            COPY_VEC(ship->initialTrackPosition,sample.position); COPY_ANGLES(ship->initialTrackAngles,sample.angles); ship->initialTrackPoseValid=1;
        }
    }
    switch (ship->kind) {
    case 25:
        if (ship->requestedState==2 || !((lbl_803472B4==0)|(lbl_803472B4==ship->unk20))) break;
        if (ship->requestedState==3) {
            ship->trackMovementArmed=0; ship->requestedState=2; lbl_80310A1C.enemyMotionState=ship->requestedState; ship->motionStarted=0; ship->currentMotion=-1; ship->requestedMotion=2; sbSetEnemyMotionBlendFrames(ship,0); break;
        }
        /* fall through */
    case 24:
        if (ship->requestedState!=0 && ((lbl_803472B4==0)|(lbl_803472B4==ship->unk20))) {
            ship->requestedState=0; lbl_80310A1C.enemyMotionState=ship->requestedState; ship->motionStarted=0; ship->currentMotion=-1; ship->requestedMotion=0; sbSetEnemyMotionBlendFrames(ship,0); scptRequestTaskOff(0x74CC);
        }
        break;
    case 29: if (lbl_803472B4==0) sbSelectEnemyTrackAngleSource(work,ship,0x100); break;
    case 27: if (ship->requestedState!=0 && ((lbl_803472B4==0)|(lbl_803472B4==ship->unk20))) ship->requestedState=0; break;
    }
}

void sbSelectEnemyTrackAngleSource(Work *work,Ship *ship,u32 mask)
{
    sbSampleEnemyTrackPose(&work->pose,1,lbl_8034A350);
    if (sbEnemyTrackAnglesDiffer(work,lbl_8034A354,lbl_8034A358)!=0) {
        COPY_ANGLES(ship->anchorAngles,work->pose.angles); ship->flags&=~mask; ship->flags|=0x20;
    } else if (ship->initialTrackPoseValid!=0) {
        if ((mask&0x80)!=0) ship->anchorAngles.x=work->pose.angles.x=ship->initialTrackAngles.x;
        if ((mask&0x100)!=0) ship->anchorAngles.y=work->pose.angles.y=ship->initialTrackAngles.y;
        if ((mask&0x200)!=0) ship->anchorAngles.z=work->pose.angles.z=ship->initialTrackAngles.z;
        ship->flags&=~0x20; ship->flags|=mask;
    }
}

/* NON_MATCHING: sb_enemy02 - Switch/separate initialization dispatch and explicit unused argument probes retain task/render GPR allocation; both update modes and every cleanup operation were reviewed. */
void sb_enemy02(UnkTask *task)
{
    Work *work=task->unk24; Bundle *bundle; Ship *ship; Render *render; Control *control;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); work->control=fn_801E1A74(1,0x88); scptTskInit(task);
        scptTskSetActorCallback(work,1,sbCopyEnemy02ParentPose); work->bundle=sbCreateEnemyShipBundle(work); render=work->bundle->render;
        sbBindTrajectoryActor(1,work,&render->layout,sbResetEnemy02TrajectoryLayout); sbSetShipMatrixPair(1,render->modelMatrix,render->worldMatrix); task->unk19[0]=1; break;
    case 1:
        bundle=work->bundle; render=bundle->render; ship=bundle->ship;
        if (scptTskUpdateActor(work)!=0) {
            njUnitMatrix(render->worldMatrix); sbUpdateEnemyScriptedMotion(work,ship); workApplyTransformToMatrix(render->worldMatrix,work);
        } else {
            control=&render->layout; sbDrawEnemyActiveSecondaryModel(work,ship); sbDrawShipModel(work,bundle); sbSampleEnemyTrackPose(&work->pose,1,0.0f);
            sbUpdateEnemyLayoutMotionRequests(work,control,ship); sbUpdateEnemyShipMotion(work,bundle); sbSignalEnemyMotionFrameEvents(work,ship,task); sbUpdateEnemyEffectTransform(work,control,(u8)ship->kind); ship->scriptedUpdateLatched=0;
            if (render->countdown!=0) render->countdown--;
        }
        break;
    case 255:
        sbFreeEnemyShipBundle(work->bundle); work->bundle=0; memFree(work->control); work->control=0; lbl_80346EC8[0]=0;
        scptTskReleaseActor(task->unk24); if (work->textureList!=0) texListRelease(work->textureList,0); mapReleaseTaskRecordAndCollider(task); break;
    }
}

#define CONFIG_DEFAULTS(config) do { \
    (config)->unkB0=lbl_8034A35C; (config)->movementProbeFrameOffset=sbEnemyDefaultMovementProbeFrameOffset; (config)->unkBC=lbl_8034A364; \
    (config)->completionLeadFrames=sbEnemyDefaultCompletionLeadFrames; (config)->completionOffset=sbEnemyDefaultCompletionLeadFrames; \
} while (0)
#define COPY2(dst,src) do { (dst)[0]=(src).v[0]; (dst)[1]=(src).v[1]; } while (0)
#define COPY3(dst,src) do { COPY2(dst,src); (dst)[2]=(src).v[2]; } while (0)
#define COPY4(dst,src) do { COPY3(dst,src); (dst)[3]=(src).v[3]; } while (0)
#define COPY6(dst,src) do { COPY4(dst,src); (dst)[4]=(src).v[4]; (dst)[5]=(src).v[5]; } while (0)
#define COPY7(dst,src) do { COPY6(dst,src); (dst)[6]=(src).v[6]; } while (0)
#define COPY8(dst,src) do { COPY7(dst,src); (dst)[7]=(src).v[7]; } while (0)
#define SET_BASE2(config,base) do { (config)->states[0].baseMotion=(base).v[0]; (config)->states[1].baseMotion=(base).v[1]; } while (0)
#define SET_BASE3(config,base) do { SET_BASE2(config,base); (config)->states[2].baseMotion=(base).v[2]; } while (0)
#define SET_BASE4(config,base) do { SET_BASE3(config,base); (config)->states[3].baseMotion=(base).v[3]; } while (0)

s32 sbInitEnemyMotionConfigDefault(Config *config)
{
    config->states[0].baseMotion=0; CONFIG_DEFAULTS(config); return 1;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind38 - A combined six-byte initializer fixes all stack offsets; four zero/template relocations remain, while every row byte, delay, sound selector and default agrees with the reference. */
s32 sbInitEnemyMotionConfigKind38(Config *config)
{
    s8 baseMotions[1]={0},sequence[1]={0}; Byte6 row={{0,0,0,0,30,30}};
    config->states[0].baseMotion=baseMotions[0]; config->states[0].sequence[0]=sequence[0];
    config->actions[0].aimMode=row.v[0]; config->actions[0].entryMotion=row.v[1]; config->actions[0].exitMotion=row.v[2]; config->actions[0].unk3=row.v[3];
    config->actions[0].rampFrames=row.v[4]; config->actions[0].exitRampFrames=row.v[5]; config->actions[0].taskStopDelay=100;
    config->actions[0].taskId=0x2904; config->actions[0].impactFrame=90; config->actions[0].taskStartDelay=60;
    CONFIG_DEFAULTS(config); return 1;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind51 - Separate/combined base templates and aggregate/local-array probes retain initializer relocations; all three state sequences and both special selectors are preserved. */
s32 sbInitEnemyMotionConfigKind51(Config *config)
{
    Byte3 baseMotions={{0,1,2}}; Byte4 state0Sequence={{1,0,2,0}},state1Sequence={{0,1,2,1}},state2Sequence={{0,2,1,2}};
    SET_BASE3(config,baseMotions);
    COPY4(config->states[0].sequence,state0Sequence); COPY4(config->states[1].sequence,state1Sequence); COPY4(config->states[2].sequence,state2Sequence);
    config->specialMotions[0]=20; config->specialMotions[1]=20; CONFIG_DEFAULTS(config); return 3;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind32 - Separate/combined base templates and aggregate/local-array probes retain initializer relocations; all three sequences and distinct special selectors are preserved. */
s32 sbInitEnemyMotionConfigKind32(Config *config)
{
    Byte3 baseMotions={{0,1,2}}; Byte4 state0Sequence={{1,0,2,0}},state1Sequence={{0,1,2,1}},state2Sequence={{0,2,1,2}};
    SET_BASE3(config,baseMotions);
    COPY4(config->states[0].sequence,state0Sequence); COPY4(config->states[1].sequence,state1Sequence); COPY4(config->states[2].sequence,state2Sequence);
    config->specialMotions[0]=20; config->specialMotions[1]=21; CONFIG_DEFAULTS(config); return 3;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind50 - Aggregate/local-array and declaration-order probes retain initializer relocations; both state bases, the zero template and the second sequence are preserved. */
s32 sbInitEnemyMotionConfigKind50(Config *config)
{
    Byte2 baseMotions={{0,1}}; s8 state0Sequence[1]={0}; Byte2 state1Sequence={{0,1}};
    SET_BASE2(config,baseMotions); config->states[0].sequence[0]=state0Sequence[0]; COPY2(config->states[1].sequence,state1Sequence); CONFIG_DEFAULTS(config); return 2;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind28 - Separate/combined bases, local arrays and scoped defaults retain initializer relocations; all three state sequences and default parameters are preserved. */
s32 sbInitEnemyMotionConfigKind28(Config *config)
{
    Byte3 baseMotions={{0,1,2}}; s8 state0Sequence[1]={0}; Byte3 state1Sequence={{0,3,1}},state2Sequence={{1,4,2}};
    SET_BASE3(config,baseMotions); config->states[0].sequence[0]=state0Sequence[0];
    COPY3(config->states[1].sequence,state1Sequence); COPY3(config->states[2].sequence,state2Sequence); CONFIG_DEFAULTS(config); return 3;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKinds30And31 - Separate/combined bases and aggregate/local-array probes retain initializer relocations; the two six-selector transitions, third sequence and special selectors are preserved. */
s32 sbInitEnemyMotionConfigKinds30And31(Config *config)
{
    Byte3 baseMotions={{0,1,2}}; Byte6 state0Sequence={{2,0,50,1,51,0}},state1Sequence={{2,1,51,0,50,1}}; Byte4 state2Sequence={{1,2,0,2}};
    SET_BASE3(config,baseMotions);
    COPY6(config->states[0].sequence,state0Sequence); COPY6(config->states[1].sequence,state1Sequence); COPY4(config->states[2].sequence,state2Sequence);
    config->specialMotions[0]=20; config->specialMotions[1]=21; CONFIG_DEFAULTS(config); return 3;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind29 - External, aggregate and local-array initializers retain template relocations; both state sequences, special selectors and defaults are preserved. */
s32 sbInitEnemyMotionConfigKind29(Config *config)
{
    Byte2 baseMotions={{0,1}}; Byte3 state0Sequence={{1,41,0}}; Byte2 state1Sequence={{0,1}};
    SET_BASE2(config,baseMotions); COPY3(config->states[0].sequence,state0Sequence); COPY2(config->states[1].sequence,state1Sequence);
    config->specialMotions[0]=20; config->specialMotions[1]=21; CONFIG_DEFAULTS(config); return 2;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKinds40And41 - External, aggregate and local-array initializers retain template relocations; both bases/sequences and the single special selector are preserved. */
s32 sbInitEnemyMotionConfigKinds40And41(Config *config)
{
    Byte2 baseMotions={{0,1}},state0Sequence={{1,0}},state1Sequence={{0,1}};
    SET_BASE2(config,baseMotions); COPY2(config->states[0].sequence,state0Sequence); COPY2(config->states[1].sequence,state1Sequence);
    config->specialMotions[0]=20; CONFIG_DEFAULTS(config); return 2;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind36 - External/embedded templates, combined five-state base and loop forms retain initializer relocations; all five complete transition sequences are preserved. */
s32 sbInitEnemyMotionConfigKind36(Config *config)
{
    Byte5 baseMotions={{0,1,2,52,53}}; Byte10 state0Sequence={{1,50,0,2,51,0,52,0,53,2}};
    Byte6 state1Sequence={{0,50,1,2,51,0}},state2Sequence={{0,51,2,1,50,0}}; Byte8 state3Sequence={{0,52,1,50,0,2,51,0}},state4Sequence={{2,53,0,51,2,1,50,0}}; s8 selectorIndex;
    SET_BASE4(config,baseMotions); config->states[4].baseMotion=baseMotions.v[4];
    for (selectorIndex=0;selectorIndex<10;selectorIndex++) config->states[0].sequence[selectorIndex]=state0Sequence.v[selectorIndex];
    COPY6(config->states[1].sequence,state1Sequence); COPY6(config->states[2].sequence,state2Sequence); COPY8(config->states[3].sequence,state3Sequence); COPY8(config->states[4].sequence,state4Sequence);
    config->specialMotions[0]=20; config->specialMotions[1]=21; CONFIG_DEFAULTS(config); return 5;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind27 - Volatile seven-byte storage, three-byte template windows and loop/explicit copy probes retain load scheduling; the accepted C keeps the original 0x20 frame and all five indeterminate reads at offsets 0x0F and 0x13-0x16 without supplying invented selectors. */
s32 sbInitEnemyMotionConfigKind27(Config *config)
{
    Byte2 baseMotions={{0,1}}; Byte3 state0Sequence={{1,51,0}},state1Sequence={{0,50,1}};
    SequenceWindow *first=(SequenceWindow *)&state0Sequence,*second=(SequenceWindow *)&state1Sequence;
    /* [V] The reference copies seven selectors from three-byte local
     * templates. The widened read views preserve its uninitialized tail
     * reads; no zero fill or replacement selector is supplied. */
    SET_BASE2(config,baseMotions);
    COPY7(config->states[0].sequence,(*first));
    config->states[1].sequence[0]=second->v[0]; config->states[1].sequence[1]=second->v[1];
    config->states[1].sequence[2]=second->v[2]; config->states[1].sequence[3]=second->v[3];
    config->states[1].sequence[4]=first->v[0]; config->states[1].sequence[5]=first->v[1]; config->states[1].sequence[6]=first->v[2];
    CONFIG_DEFAULTS(config); config->completionLeadFrames=sbEnemyAlternateCompletionLeadFrames; config->completionOffset=sbEnemyAlternateCompletionOffset; return 2;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind25 - Instructions agree except for nine split initializer relocations; explicit word/halfword loads and external aggregate copies change scheduling, so pool ownership remains pending. */
s32 sbInitEnemyMotionConfigKind25(Config *config)
{
    Byte4 baseMotions={{0,1,2,3}}; Byte3 state0Sequence={{1,53,0}},state1Sequence={{0,52,1}}; Byte6 state2Sequence={{0,2,1,2,3,2}}; Byte3 state3Sequence={{2,54,3}};
    SET_BASE4(config,baseMotions); COPY3(config->states[0].sequence,state0Sequence); COPY3(config->states[1].sequence,state1Sequence); COPY6(config->states[2].sequence,state2Sequence); COPY3(config->states[3].sequence,state3Sequence);
    CONFIG_DEFAULTS(config); return 4;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind24 - A combined seven-byte initializer fixes every stack offset; the bounded permuter found no improvement and seven split template relocations remain. Both seven-selector transitions and distinct completion parameters follow the reference. */
s32 sbInitEnemyMotionConfigKind24(Config *config)
{
    Byte2 baseMotions={{0,1}}; Byte7 state0Sequence={{1,5,0,3,0,2,0}},state1Sequence={{0,4,1,3,1,2,1}};
    SET_BASE2(config,baseMotions); COPY7(config->states[0].sequence,state0Sequence);
    COPY7(config->states[1].sequence,state1Sequence);
    config->unkB0=lbl_8034A35C; config->movementProbeFrameOffset=sbEnemyDefaultMovementProbeFrameOffset; config->unkBC=lbl_8034A364; config->completionLeadFrames=sbEnemyAlternateCompletionLeadFrames; config->completionOffset=sbEnemyAlternateCompletionOffset; return 2;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind37 - External/embedded templates and combined base probes retain initializer relocations; all four transitions and the single special selector are preserved. */
s32 sbInitEnemyMotionConfigKind37(Config *config)
{
    Byte4 baseMotions={{0,1,51,52}}; Byte6 state0Sequence={{1,0,51,0,52,0}}; Byte7 state1Sequence={{0,50,1,51,1,52,1}}; Byte6 state2Sequence={{0,51,1,51,52,51}},state3Sequence={{0,51,1,51,51,51}};
    SET_BASE4(config,baseMotions); COPY6(config->states[0].sequence,state0Sequence); COPY7(config->states[1].sequence,state1Sequence); COPY6(config->states[2].sequence,state2Sequence); COPY6(config->states[3].sequence,state3Sequence);
    config->specialMotions[0]=20; CONFIG_DEFAULTS(config); return 4;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind26 - Separate/combined bases and aggregate/local-array probes retain initializer relocations; all three transition sequences and the special selector are preserved. */
s32 sbInitEnemyMotionConfigKind26(Config *config)
{
    Byte3 baseMotions={{1,0,3}}; Byte4 state0Sequence={{53,0,52,1}},state1Sequence={{52,1,53,0}},state2Sequence={{1,53,0,3}};
    SET_BASE3(config,baseMotions); COPY4(config->states[0].sequence,state0Sequence); COPY4(config->states[1].sequence,state1Sequence); COPY4(config->states[2].sequence,state2Sequence);
    config->specialMotions[0]=20; CONFIG_DEFAULTS(config); return 3;
}
/* NON_MATCHING: sbInitEnemyMotionConfigKind35 - Separate/combined sequence tails and local-array probes retain initializer relocations; both transitions and the special selector are preserved. */
s32 sbInitEnemyMotionConfigKind35(Config *config)
{
    Byte2 baseMotions={{0,1}}; Byte4 state0Sequence={{50,52,1,0}}; Byte5 state1Sequence={{0,1,50,52,1}};
    SET_BASE2(config,baseMotions); COPY4(config->states[0].sequence,state0Sequence);
    COPY4(config->states[1].sequence,state1Sequence); config->states[1].sequence[4]=state1Sequence.v[4];
    config->specialMotions[0]=20; CONFIG_DEFAULTS(config); return 2;
}

/* [V] Program selector sequences, interpreted by the state/transition loops
 * above. These are numeric motion selectors, not serialized asset payloads. */
__declspec(section ".rodata") const char sbEnemyMissingLeaderMessage[]="Leader Ship Is Nothing %d";
const Byte10 sbEnemyKind36State0Sequence={{1,50,0,2,51,0,52,0,53,2}};
__declspec(section ".rodata") const char sbArmMissingLeaderMessage[]="Leader Ship Is Nothing %d";


__declspec(section ".sdata2") const f32 lbl_8034A35C=31.0f,sbEnemyDefaultMovementProbeFrameOffset=40.0f,lbl_8034A364=41.0f,sbEnemyDefaultCompletionLeadFrames=1.0f,sbEnemyAlternateCompletionLeadFrames=1.5f,sbEnemyAlternateCompletionOffset=-0.5f;

__declspec(section ".sdata2") const f32 sbEnemyFastMotionRateMultiplier=1.5f;
