#include "game/ship_battle/sb_ship_actors.h"
#ifdef PORT_GUEST
#include "port_naval.h"
#endif

typedef sbShipActorWork Work;
typedef sbShipActorState Ship;
typedef sbShipActorLayout Layout;
typedef sbShipActorControl Control;
typedef sbActorVector Vec;
typedef sbActorAngles Angles;
typedef sbActorPose Sample;
typedef sbActorMatrix Matrix;
typedef sbActorMotionState Anim;
typedef sbActorWeaponEffect Effect;
typedef sbGunActorState Gun;
typedef sbLargeGunState Lgun;
typedef sbActorWeaponCounters Counter;

/* [V] Owned numeric vectors, short diagnostic strings and direction pairs.
 * Encoded diagnostic text is kept as ASCII source escapes, as in the
 * neighboring ship-camera unit; no asset or executable data is embedded. */
const struct { Vec up,forward; Angles zeroAngles; } sbAttachmentBasisDefaults = {
    {0.0f,1.0f,0.0f},{0.0f,0.0f,1.0f},{0,0,0}
};
const char sbMissingLeaderShipFormat[] = "Leader Ship Is Nothing %d";
const struct { char invalidLeader[32],invalidWeaponSlot[28],leftShotDelay[32],rightShotDelay[32]; u32 unk7C; } sbGunDiagnosticFormats = {
    "Leader Ship Miss {%d} opt=%d",
    "Gun \x8E\xED\x97\xDE\x83\x7E\x83\x58 \x94\x7A\x92\x75%d Val=%d",
    "\x8D\xB6\x94\xAD\x8E\xCB\x83\x5E\x83\x43\x83\x7E\x83\x93\x83\x4F\x82\xAA""11\x88\xC8\x8F\xE3 %d %d",
    "\x89\x45\x94\xAD\x8E\xCB\x83\x5E\x83\x43\x83\x7E\x83\x93\x83\x4F\x82\xAA""11\x88\xC8\x8F\xE3 %d %d",0
};
sbUvDirectionPair sbWindowUvDirections[12] = {
    {0,0},{-1,1},{0,1},{1,1},{-1,0},{0,0},{1,0},{-1,-1},{0,-1},{1,-1},{0,0},{0,0}
};
u32 sbShipTaskFlags[2];
const char sbShipStateTag[4] = "shp";

extern sbShipActorRoot *lbl_80346FC8[2];
extern Work *lbl_80347450;
extern Vec lbl_803119E0;
extern UnkTask *mldLookupTaskById(s32);
extern s32 sbGetShipModelKind(Work *),scptTskUpdateActor(Work *),scptTskInit(UnkTask *);
extern s32 shipFindIndexById(s32);
extern void *fn_801E1A74(s32,u32),*memset(void *,s32,u32),*strcpy(char *,const char *);
extern s32 strcmp(const char *,const char *),rand(void);
extern void memFree(void *),scptTskReleaseActor(Work *),mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 texLoadTexList(void *);
extern void texListRelease(void *,s32);
extern void debugPrintf(const char *,...),sbRecordFirstErrorTwoValues(const char *,u32,u32);
extern void actorSetMotionByIndex(s32,Work *,f32);
extern void sbBuildAttachedActorMatrix(Matrix *,Work *,Vec *,Angles *,Matrix *);
extern void sbDrawActorWithMatrix(Work *,Matrix *),sbDrawAnimatedActorWithMatrix(Work *,Matrix *);
extern void sbBindTrajectoryActor(s32,Work *,Layout *,void (*)(Work *));
extern void sbSetShipMatrixPair(s32,Matrix *,Matrix *);
extern void scptTskSetActorCallback(Work *,s32,void (*)(Work *));
extern void workApplyTransformToMatrix(Matrix *,Work *),sbSampleActorMotionPose(Work *,Work *);
extern void sbSampleShipTrackPathPose(Sample *,s32,f64),sbSampleShipTrackPose(Sample *,s32,f32);
extern void sbVectorToFacingAngles(Angles *,Vec *);
extern void memCopy(void *,void *,u32);
extern void njUnitMatrix(Matrix *);
extern f32 njScalor(Vec *),njSin(s32);
extern f64 atan2(f64,f64),__fmadd(f64,f64,f64);
extern void sbUpdateActorEffectTransform(Layout *,Matrix *),sbUpdateActorLayout(Layout *),sbResetActorLayout(Layout *);
extern void sbSetWeaponEventDelay(Layout *,s32,s32),sbAddGunAimCoverage(Counter *,s32,s32,s32,s32,s32,s32,s32);
extern s32 sbTryLatchCommandEffect(Layout *,sbActorWeaponCommand *);
extern void modelClearTextureClamp(void *),modelOffsetUv(void *,s16,s16,s32),cameraRequestTaskStop(void);
extern void sbInitWeaponEffect(Effect *),sbResetWeaponShot(Effect *),sbFreeWeaponEffectTrigger(Effect *);
extern void sbConfigureWeaponEffect(Effect *,u32,s32,Control *,s32,s32,s32,s32,s32,s32,s32,s32);
extern void sbSetWeaponEffectShotMode(Effect *,s32);
extern void sbUpdateWeaponEffectTransform(Effect *,Matrix *,s32),sbTriggerWeaponShot(Effect *,Matrix *,Vec *,s32);
extern void *sndPlayById(u32,void *,s16);
extern void sbStopPresentationSound(void *);

#define ARG(work,index) ((work)->resource->parameters->count>(index) ? (work)->resource->parameters->values[index] : 0)
#define FIND_LEADER(work) do { \
    UnkTask *leader=mldLookupTaskById(ARG(work,14)); (work)->leaderTask=leader; \
    if (leader==0) debugPrintf(sbMissingLeaderShipFormat,(work)->objectId); \
} while (0)
#define LEADER_STATE(work) ((Ship *)((Work *)(work)->leaderTask->unk24)->state)
#define CHECK_LEADER(state,work) do { \
    if ((state)->leaderShip==0 || ((state)->leaderShip!=0 && strcmp((state)->leaderShip->tag,sbShipStateTag)!=0)) \
        debugPrintf(sbGunDiagnosticFormats.invalidLeader,(work)->objectId,((Work *)(work)->leaderTask->unk24)->objectId); \
} while (0)
#define INIT_ANIM(anim,work,loop) do { \
    memset(anim,0,sizeof(Anim)); (anim)->actor=(work); (anim)->currentMotion=-1; (anim)->defaultMotion=-1; (anim)->defaultMotion=0; \
    sbRequestActorMotion(anim,0,1,loop,10); \
} while (0)
#define STEP_ANIM(anim) do { \
    if ((anim)->loop!=0) { \
        if ((anim)->defaultMotion==(anim)->currentMotion) (anim)->actor->motionSpeed=1.0f; \
        else (anim)->actor->motionSpeed=(anim)->requestedSpeed; \
    } \
    if ((anim)->loop==0 && (anim)->actor->motionFrame >= (f32)(anim)->actor->motion->frameCount-1.0f) { \
        (anim)->actor->motionSpeed=0.0f; (anim)->priority=0; \
    } \
} while (0)
#define RELEASE_TASK(task,work) do { \
    scptTskReleaseActor((task)->unk24); \
    if ((work)->textureList!=0) texListRelease((work)->textureList,0); \
    mapReleaseTaskRecordAndCollider(task); \
} while (0)
#define CLEAN_TASK(task,work) do { memFree((work)->state); RELEASE_TASK(task,work); } while (0)
#define WRAP_ANGLE(out,value) do { (out)=(value)&0xFFFF; if ((out)>=0x8000) (out)=-(0x10000-(out)); } while (0)

#pragma dont_inline on

#define GUN_HEADING(state,work) do { \
    (state)->layout->shotPending=1; \
    if ((state)->aimEnabled!=0) (state)->layout->shotYaw=(state)->aimAngles.components[1]; \
    else { \
        (state)->layout->shotYaw=(s32)(182.04445f*(work)->resource->rotationDegrees.y); \
        WRAP_ANGLE((state)->layout->shotYaw,(state)->layout->shotYaw); \
    } \
} while (0)

#define GUN_EVENT(state) (&current->weapons[(state)->weaponSlot])
#define GUN_FIRST_EVENT(state) (&firstEvent->weapons[(state)->weaponSlot])

void sb_lgun(UnkTask *task)
{
    Matrix matrix;
    Work *work=task->unk24;
    Lgun *state;
    Effect *primaryEffect,*specialEffect;
    s32 launchEffectId,impactEffectId,specialImpactEffectId,specialImpact;
    sbActorEventFrame *frame;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state;
        primaryEffect=&state->primaryEffect; specialEffect=&state->specialEffect;
        memset(state,0,sizeof(*state));
        state->leaderShip=LEADER_STATE(work); CHECK_LEADER(state,work);
        sbSetWeaponEventDelay(&state->leaderShip->layout,2,70);
        state->enabled=1;
        INIT_ANIM(&state->animation,work,0);
        launchEffectId=ARG(work,18); impactEffectId=ARG(work,19); specialImpactEffectId=ARG(work,20);
        if (launchEffectId==0) launchEffectId=34800;
        if (impactEffectId==0) impactEffectId=30200;
        if (specialImpactEffectId==0) specialImpactEffectId=30500;
        sbInitWeaponEffect(primaryEffect);
        sbConfigureWeaponEffect(primaryEffect,work->objectId,state->leaderShip->side^1,((Work *)work->leaderTask->unk24)->control,
                     2,ARG(work,15),ARG(work,16),0,0,0,0,0);
        sbInitWeaponEffect(specialEffect);
        sbConfigureWeaponEffect(specialEffect,work->objectId,state->leaderShip->side^1,((Work *)work->leaderTask->unk24)->control,
                     3,ARG(work,17),0,launchEffectId,impactEffectId,specialImpactEffectId,0,0);
        state->leaderShip->layout.weapons[2].weaponCount++;
    case 2:
        state=work->state; primaryEffect=&state->primaryEffect; specialEffect=&state->specialEffect;
        if (state->leaderShip->layout.resetFrames!=0) {
            state->eventDelayIndex=(work->objectId&3)*2+(s32)(2.0*(0.99*(rand()*0.000030517578f)));
            if (state->soundHandle!=0) { sbStopPresentationSound(state->soundHandle); state->soundHandle=0; }
            sbResetWeaponShot(primaryEffect); sbResetWeaponShot(specialEffect);
        }
        sbBuildAttachedActorMatrix(&state->leaderShip->worldMatrix,work,0,0,&matrix);
        if (state->enabled!=0) {
            frame=&state->leaderShip->layout.eventHistory[state->eventDelayIndex];
            if (state->leaderShip->layout.control->peerTask!=0) {
                if (frame->weapons[2].attackStarted!=0) {
                    state->effectActive=1; sbRequestActorMotion(&state->animation,20,1,0,10);
                    state->leaderShip->layout.weapons[2].attackStartCount++;
                }
                if (frame->weapons[2].returnStarted!=0) {
                    sbRequestActorMotion(&state->animation,30,1,0,10); state->effectActive=0;
                }
                if (frame->weapons[2].fireStarted!=0) {
                    state->effectActive=0;
                    sndPlayById(primaryEffect->muzzleEffectId,primaryEffect->muzzleTask,state->leaderShip->side);
                    sbTriggerWeaponShot(primaryEffect,&matrix,&state->leaderShip->layout.frameDisplacement,0);
                    state->leaderShip->layout.weapons[2].fireCount++;
                }
                if (frame->weapons[3].attackStarted!=0) state->leaderShip->layout.weapons[3].attackStartCount++;
                if (frame->weapons[3].specialFireStarted!=0) {
                    specialImpact=sbTryLatchCommandEffect(&state->leaderShip->layout,&state->leaderShip->layout.control->weapons[3]);
                    sbTriggerWeaponShot(specialEffect,&matrix,&state->leaderShip->layout.frameDisplacement,specialImpact);
                    state->soundHandle=sndPlayById(specialEffect->launchEffectId,specialEffect->launchTask,state->leaderShip->side);
                    state->leaderShip->layout.weapons[3].fireCount++;
                }
            }
        }
        sbUpdateWeaponEffectTransform(primaryEffect,&matrix,state->effectActive);
        sbUpdateWeaponEffectTransform(specialEffect,&matrix,0);
        if (state->soundHandle!=0 && specialEffect->projectileTask!=0 &&
            ((Work *)specialEffect->projectileTask->unk24)->shotComplete!=0) {
            ((Work *)specialEffect->projectileTask->unk24)->shotComplete=0;
            sbStopPresentationSound(state->soundHandle); state->soundHandle=0;
        }
        if (scptTskUpdateActor(task->unk24)==0) {
            if (work->motion!=0) { STEP_ANIM(&state->animation); sbDrawAnimatedActorWithMatrix(work,&matrix); }
            else sbDrawActorWithMatrix(work,&matrix);
        }
        break;
    case 255: {
        Lgun *cleanup=work->state;
        sbFreeWeaponEffectTrigger(&cleanup->primaryEffect); sbFreeWeaponEffectTrigger(&cleanup->specialEffect);
        memFree(cleanup); RELEASE_TASK(task,work);
        break;
    }
    }
}

/* NON_MATCHING: sb_gun - state, parameter and clamped-angle temporaries retain different register and load scheduling */
void sb_gun(UnkTask *task)
{
    Matrix matrix;
    Work *work=task->unk24,*leaderWork;
    Gun *state;
    Ship *ship;
    Layout *layout;
    Control *control;
    Counter *counter;
    sbActorEventFrame *current,*firstEvent;
    Effect *leftEffect,*rightEffect;
    s32 launchEffectId,impactEffectId,specialImpactEffectId,projectileTaskId,effectMode,angle,span,targetIndex,targets[2],differences[2],step,shotLeft,shotRight,specialImpact;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        leaderWork=work->leaderTask->unk24; control=leaderWork->control;
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state;
        leftEffect=&state->leftEffect; rightEffect=&state->rightEffect;
        memset(state,0,sizeof(*state));
        state->leaderModelKind=sbGetShipModelKind(work->leaderTask->unk24);
        if (state->leaderModelKind==0) {
            leaderWork=work->leaderTask->unk24; ship=leaderWork->state;
            if (ship==0 || (ship!=0 && strcmp(ship->tag,sbShipStateTag)!=0))
                debugPrintf(sbGunDiagnosticFormats.invalidLeader,work->objectId,((Work *)work->leaderTask->unk24)->objectId);
            if (((Work *)work->leaderTask->unk24)->objectId==0) state->side=0;
            else state->side=1;
        } else state->side=1;
        state->layout=lbl_80346FC8[state->side]->layout;
        state->aimInterpolation=sbCreateInterpolationGroup(3);
        sbConfigureInterpolationEntry(state->aimInterpolation,0,2,0.0f,0,0.0f,0.0f,0.0f,0.0f,0);
        state->enabled=1;
        state->weaponSlot=ARG(work,15);
        if (state->weaponSlot<0 || state->weaponSlot>1) {
            sbRecordFirstErrorTwoValues(sbGunDiagnosticFormats.invalidWeaponSlot,work->objectId,state->weaponSlot); state->weaponSlot=0;
        }
        state->maxCoverageYaw=(s32)(182.04445f*(f32)ARG(work,16));
        state->minCoverageYaw=-(s32)(182.04445f*(f32)ARG(work,17));
        state->minCoveragePitch=(s32)(182.04445f*(f32)ARG(work,18));
        state->maxCoveragePitch=(s32)(182.04445f*(f32)ARG(work,19));
        state->maxAimYaw=(s32)(182.04445f*(f32)ARG(work,20));
        state->minAimYaw=-(s32)(182.04445f*(f32)ARG(work,21));
        state->leftProjectileId=ARG(work,22); state->leftShotDelay=ARG(work,23);
        state->rightProjectileId=ARG(work,24); state->rightShotDelay=ARG(work,25);
        angle=(s32)(182.04445f*work->resource->rotationDegrees.y);
        WRAP_ANGLE(state->baseYaw,angle);
        state->maxTargetYaw=state->baseYaw+(state->maxAimYaw+state->maxCoverageYaw);
        state->minTargetYaw=state->baseYaw+(state->minAimYaw+state->minCoverageYaw);
        span=(state->maxTargetYaw-state->minTargetYaw)/8;
        state->maxTargetYaw+=span+1820; state->minTargetYaw-=span+1820;
        if (state->leftShotDelay>10) {
            sbRecordFirstErrorTwoValues(sbGunDiagnosticFormats.leftShotDelay,work->objectId,state->leftShotDelay); state->leftShotDelay=10;
        }
        if (state->rightShotDelay>10) {
            sbRecordFirstErrorTwoValues(sbGunDiagnosticFormats.rightShotDelay,work->objectId,state->rightShotDelay); state->rightShotDelay=10;
        }
        if (state->minAimYaw!=0 || state->maxAimYaw!=0) {
            state->aimEnabled=1; sbSetWeaponEventDelay(state->layout,state->weaponSlot,120);
        }
        launchEffectId=ARG(work,27); impactEffectId=ARG(work,28); specialImpactEffectId=ARG(work,29); projectileTaskId=ARG(work,22); effectMode=0;
        if (projectileTaskId<-1) { projectileTaskId=-projectileTaskId; effectMode=1; state->leftProjectileId=projectileTaskId; launchEffectId=impactEffectId=specialImpactEffectId=0; }
        sbInitWeaponEffect(leftEffect);
        sbConfigureWeaponEffect(leftEffect,work->objectId,state->side^1,control,state->weaponSlot,projectileTaskId,ARG(work,26),launchEffectId,impactEffectId,specialImpactEffectId,0,effectMode);
        launchEffectId=ARG(work,27); impactEffectId=ARG(work,28); specialImpactEffectId=ARG(work,29); projectileTaskId=ARG(work,24); effectMode=0;
        if (projectileTaskId<-1) { projectileTaskId=-projectileTaskId; state->rightProjectileId=projectileTaskId; launchEffectId=impactEffectId=specialImpactEffectId=0; effectMode=1; }
        if (projectileTaskId>0) {
            sbInitWeaponEffect(rightEffect);
            sbConfigureWeaponEffect(rightEffect,work->objectId,state->side^1,control,state->weaponSlot,projectileTaskId,ARG(work,26),launchEffectId,impactEffectId,specialImpactEffectId,0,effectMode);
        }
        INIT_ANIM(&state->animation,work,0);
        angle=(s32)(182.04445f*work->resource->rotationDegrees.y);
        WRAP_ANGLE(angle,angle);
        sbAddGunAimCoverage(&state->layout->weapons[state->weaponSlot],angle,
            state->maxCoverageYaw*90/100,state->minCoverageYaw*90/100,-state->minCoveragePitch*90/100,
            state->maxCoveragePitch*90/100,state->maxAimYaw*90/100,state->minAimYaw*90/100);
        state->layout->weapons[state->weaponSlot].weaponCount++;
    case 2:
        state=work->state; shotLeft=0; shotRight=0;
        leaderWork=work->leaderTask->unk24; control=leaderWork->control;
        layout=state->layout; leftEffect=&state->leftEffect; rightEffect=&state->rightEffect;
        if (layout->resetFrames!=0) {
            state->targetInRange=0; state->skipAttack=0;
            state->eventDelayIndex=(work->objectId&3)*2+(s32)(2.0*(0.99*(rand()*0.000030517578f)));
            if (state->leftSoundHandle!=0) { sbStopPresentationSound(state->leftSoundHandle); state->leftSoundHandle=0; }
            if (state->rightSoundHandle!=0) { sbStopPresentationSound(state->rightSoundHandle); state->rightSoundHandle=0; }
            state->attackPending=0; state->attackPhase=0; state->targetYawLatched=0; state->targetInRange=0;
            sbResetWeaponShot(leftEffect); sbResetWeaponShot(rightEffect);
            state->targetYawOffsets[0]=0; state->targetYawOffsets[1]=0;
#ifdef PORT_GUEST
            if (port_naval_scene()) navalReadyGun(state);
#endif
        }
        layout=state->layout;
        current=&layout->eventHistory[state->eventDelayIndex]; firstEvent=&layout->eventHistory[0];
        if (state->enabled==0) state->skipAttack=1;
        if (state->skipAttack==0) {
            if (control->peerTask!=0 && (GUN_FIRST_EVENT(state)->aiming!=0 || GUN_FIRST_EVENT(state)->firing!=0)) {
                targets[0]=layout->attackYawAngles.components[0]; targets[1]=layout->attackYawAngles.components[2];
                if (targets[0]>=state->minTargetYaw && targets[0]<=state->maxTargetYaw) state->targetInRange=1;
                for (targetIndex=0;targetIndex<2;targetIndex++) {
                    if (targetIndex==0 && state->targetYawLatched!=0) continue;
                    state->targetYawLatched=1;
                    differences[targetIndex]=targets[targetIndex]-state->baseYaw;
                    if (differences[targetIndex]<0) {
                        if (differences[targetIndex]<-32768) differences[targetIndex]+=65536;
                    } else if (differences[targetIndex]>32768) differences[targetIndex]-=65536;
                    state->targetYawOffsets[targetIndex]=differences[targetIndex]<state->maxAimYaw ? differences[targetIndex] : state->maxAimYaw;
                    state->targetYawOffsets[targetIndex]=state->targetYawOffsets[targetIndex]>state->minAimYaw ? state->targetYawOffsets[targetIndex] : state->minAimYaw;
                }
            }
            if (GUN_EVENT(state)->returnStarted!=0) {
                sbConfigureInterpolationEntry(state->aimInterpolation,0,2,(f32)state->aimAngles.components[1],0,0.0f,0.0f,0.0f,0.0f,0);
                sbStartInterpolationGroup(state->aimInterpolation,60,1.0f); state->returning=1;
            }
            switch (state->attackPhase) {
            case 0:
                if (GUN_FIRST_EVENT(state)->attackStarted!=0) {
                    state->firing=0; state->returning=0;
#ifdef PORT_GUEST
                    if (port_naval_scene()) { navalMeasureGun(state,work); state->targetInRange=1; state->attackPhase=3; break; }
#endif
                    if (state->targetInRange!=0) state->layout->weapons[state->weaponSlot].aimedGunCount++;
                    else state->skipAttack=1;
                    state->attackPhase=1;
                }
                break;
            case 1:
                counter=&state->layout->weapons[state->weaponSlot];
                if (counter->aimedGunCount>=8) { state->skipAttack=counter->alternationCounter&1; counter->alternationCounter++; }
                state->attackPhase=2;
                break;
#ifdef PORT_GUEST
            case 3: /* a match: all its battery's guns have been measured, and those that bear are counted for case 1 */
                if (navalGunBears(state,work)) state->layout->weapons[state->weaponSlot].aimedGunCount++;
                else state->skipAttack=1;
                state->attackPhase=1;
                break;
#endif
            }
            if (GUN_EVENT(state)->attackStarted!=0) state->attackPending=1;
            if (state->attackPending!=0 && (u8)state->attackPhase==2) {
                state->attackPending=0;
                if (state->skipAttack==0) {
                    effectMode=control->weapons[state->weaponSlot].presentationIndex!=-1 ? 1 : 0;
                    sbSetWeaponEffectShotMode(rightEffect,effectMode); sbSetWeaponEffectShotMode(leftEffect,effectMode);
                    if (state->targetInRange!=0) {
                        if (state->aimEnabled!=0) {
                            sbConfigureInterpolationEntry(state->aimInterpolation,0,2,(f32)state->aimAngles.components[1],0,
                                0.0f,0.0f,(f32)state->targetYawOffsets[0],0.0f,0);
                            sbStartInterpolationGroup(state->aimInterpolation,52,1.0f);
                            state->firing=1; state->layout->weapons[state->weaponSlot].attackStartCount++;
                        } else {
                            state->firing=1; state->layout->weapons[state->weaponSlot].attackStartCount++;
                        }
                    }
                }
            }
            if (GUN_EVENT(state)->fireStarted!=0 && state->firing!=0) {
                state->layout->weapons[state->weaponSlot].fireCount++;
                if (state->leftProjectileId>=0) state->leftShotCountdown=state->leftShotDelay+1;
                if (state->rightProjectileId>=0) state->rightShotCountdown=state->rightShotDelay+1;
            }
            if (state->leftShotCountdown>0) {
                state->leftShotCountdown--;
                if (state->leftShotCountdown==0) {
                    sbRequestActorMotion(&state->animation,10,1,0,10);
                    if (state->leftShotCountdown==0 && state->rightShotCountdown==0) state->firing=0;
                    shotLeft=1; GUN_HEADING(state,work);
                }
            }
            if (state->rightShotCountdown>0) {
                state->rightShotCountdown--;
                if (state->rightShotCountdown==0) {
                    if (state->leftShotCountdown==0 && state->rightShotCountdown==0) state->firing=0;
                    shotRight=1; GUN_HEADING(state,work);
                }
            }
#ifdef PORT_GUEST
            if (!port_naval_scene())
#endif
            if (state->aimEnabled!=0 && state->targetInRange!=0) {
                if (state->firing!=0 && GUN_EVENT(state)->aiming!=0) {
                    sbUpdateInterpolationGroup(state->aimInterpolation);
                    angle=(s32)sbGetInterpolationValue(state->aimInterpolation,0);
                    WRAP_ANGLE(state->aimAngles.components[1],angle);
                }
                if (GUN_EVENT(state)->firing!=0) {
                    step=state->targetYawOffsets[1]-state->aimAngles.components[1];
                    if (step>=0) step=step<200 ? step : 200;
                    else step=step>-200 ? step : -200;
                    state->aimAngles.components[1]+=step;
                    state->aimAngles.components[1]=state->aimAngles.components[1]<state->maxAimYaw ? state->aimAngles.components[1] : state->maxAimYaw;
                    state->aimAngles.components[1]=state->aimAngles.components[1]>state->minAimYaw ? state->aimAngles.components[1] : state->minAimYaw;
                }
                if (state->returning!=0 && GUN_EVENT(state)->returning!=0) {
                    sbUpdateInterpolationGroup(state->aimInterpolation);
                    angle=(s32)sbGetInterpolationValue(state->aimInterpolation,0);
                    WRAP_ANGLE(state->aimAngles.components[1],angle);
                }
            }
        }
#ifdef PORT_GUEST
        if (port_naval_scene()) navalTurnGun(state,work,state->skipAttack==0 && (state->firing!=0 || shotLeft!=0 || shotRight!=0));
#endif
        sbBuildAttachedActorMatrix(lbl_80346FC8[state->side]->worldMatrix,work,0,&state->aimAngles,&matrix);
        if (shotLeft!=0) {
            specialImpact=sbTryLatchCommandEffect(state->layout,&control->weapons[state->weaponSlot]);
            sbTriggerWeaponShot(leftEffect,&matrix,&state->layout->frameDisplacement,specialImpact);
            if (state->weaponSlot==0) {
                sndPlayById(leftEffect->muzzleEffectId,leftEffect->muzzleTask,state->side);
                state->leftSoundHandle=sndPlayById(leftEffect->launchEffectId,leftEffect->launchTask,state->side);
            } else sndPlayById(leftEffect->muzzleEffectId,leftEffect->muzzleTask,state->side);
        }
        if (shotRight!=0) {
            specialImpact=sbTryLatchCommandEffect(state->layout,&control->weapons[state->weaponSlot]);
            sbTriggerWeaponShot(rightEffect,&matrix,&state->layout->frameDisplacement,specialImpact);
            if (state->weaponSlot==0) {
                sndPlayById(rightEffect->muzzleEffectId,rightEffect->muzzleTask,state->side);
                state->rightSoundHandle=sndPlayById(rightEffect->launchEffectId,rightEffect->launchTask,state->side);
            } else sndPlayById(rightEffect->muzzleEffectId,rightEffect->muzzleTask,state->side);
        }
        sbUpdateWeaponEffectTransform(leftEffect,&matrix,(s8)state->firing);
        if (state->leftProjectileId>=0 && state->leftSoundHandle!=0 && leftEffect->projectileTask!=0 &&
            ((Work *)leftEffect->projectileTask->unk24)->shotComplete!=0) {
            ((Work *)leftEffect->projectileTask->unk24)->shotComplete=0;
            sbStopPresentationSound(state->leftSoundHandle); state->leftSoundHandle=0;
        }
        if (state->rightProjectileId>=0) {
            sbUpdateWeaponEffectTransform(rightEffect,&matrix,(s8)state->firing|state->rightShotCountdown);
            if (state->rightSoundHandle!=0 && rightEffect->projectileTask!=0 &&
                ((Work *)rightEffect->projectileTask->unk24)->shotComplete!=0) {
                ((Work *)rightEffect->projectileTask->unk24)->shotComplete=0;
                sbStopPresentationSound(state->rightSoundHandle); state->rightSoundHandle=0;
            }
        }
        if (scptTskUpdateActor(task->unk24)==0) {
            if (work->motion!=0) { STEP_ANIM(&state->animation); sbDrawAnimatedActorWithMatrix(work,&matrix); }
            else sbDrawActorWithMatrix(work,&matrix);
        }
        break;
    case 255:
        state=work->state;
        sbFreeInterpolationGroup(state->aimInterpolation);
        sbFreeWeaponEffectTrigger(&state->rightEffect); sbFreeWeaponEffectTrigger(&state->leftEffect);
        memFree(state); RELEASE_TASK(task,work);
        break;
    }
}

void sb_other(UnkTask *task)
{
    Matrix matrix;
    Work *work=task->unk24;
    sbStaticAttachmentState *state;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state; memset(state,0,sizeof(*state));
        state->leaderShip=LEADER_STATE(work);
        if (work->resource->parameters->count>=15) { state->enabled=1; actorSetMotionByIndex(0,work,1.0f); }
    case 2:
        state=work->state;
        sbBuildAttachedActorMatrix(&state->leaderShip->worldMatrix,work,0,0,&matrix);
        if (scptTskUpdateActor(task->unk24)==0) sbDrawActorWithMatrix(work,&matrix);
        break;
    case 255: CLEAN_TASK(task,work); break;
    }
}

void sb_wing(UnkTask *task)
{
    Matrix matrix;
    Work *work=task->unk24;
    sbAnimatedAttachmentState *state;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state; memset(state,0,sizeof(*state));
        state->leaderShip=LEADER_STATE(work); CHECK_LEADER(state,work);
        if (work->resource->parameters->count>=15) {
            state->enabled=1; INIT_ANIM(&state->animation,work,1);
        }
    case 2:
        state=work->state;
        sbBuildAttachedActorMatrix(&state->leaderShip->worldMatrix,work,0,0,&matrix);
        if (scptTskUpdateActor(task->unk24)==0) {
            if (work->motion!=0) { STEP_ANIM(&state->animation); sbDrawAnimatedActorWithMatrix(work,&matrix); }
            else sbDrawActorWithMatrix(work,&matrix);
        }
        break;
    case 255: CLEAN_TASK(task,work); break;
    }
}

/* NON_MATCHING: sb_window - direction-pair parameter loop retains different iterator and table-address registers */
void sb_window(UnkTask *task)
{
    Matrix matrix;
    Work *work=task->unk24;
    sbWindowAttachmentState *state;
    s32 directionIndex,directionCode,pitchUvDelta,yawUvDelta,travelUvDelta;
    sbUvDirectionPair *pair;
    f32 travelScale;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state; memset(state,0,sizeof(*state));
        state->leaderShip=LEADER_STATE(work); CHECK_LEADER(state,work);
        if (work->resource->parameters->count>=20) {
            state->enabled=1;
            for (directionIndex=0,pair=state->uvDirections;directionIndex<5;directionIndex++,pair++) {
                directionCode=ARG(work,15+directionIndex);
                pair->x=sbWindowUvDirections[directionCode].x;
                pair->y=sbWindowUvDirections[directionCode].y;
            }
            state->appliedYaw=state->leaderShip->cameraYaw; state->appliedPitch=state->leaderShip->cameraPitch;
            state->travelAccumulator=0; state->unk18=0; state->appliedTravel=0; state->unk20=0;
            modelClearTextureClamp(work->model);
            state->angleX=182.04445f*work->resource->rotationDegrees.x;
            state->angleY=182.04445f*work->resource->rotationDegrees.y;
        }
    case 2:
        state=work->state;
        if (state->enabled!=0) {
            travelScale=256.0f*njSin(state->angleY);
            state->travelAccumulator=(s32)((f32)state->travelAccumulator+state->leaderShip->horizontalFrameDistance*travelScale);
            travelUvDelta=(state->travelAccumulator>>9)-(state->appliedTravel>>9);
            yawUvDelta=(state->leaderShip->cameraYaw>>4)-(state->appliedYaw>>4);
            pitchUvDelta=(state->leaderShip->cameraPitch>>4)-(state->appliedPitch>>4);
            if (travelUvDelta!=0) state->appliedTravel+=(s32)((u32)travelUvDelta<<9);
            if (pitchUvDelta!=0) state->appliedPitch+=(s32)((u32)pitchUvDelta<<4);
            if (yawUvDelta!=0) state->appliedYaw+=(s32)((u32)yawUvDelta<<4);
            modelOffsetUv(work->model,yawUvDelta+travelUvDelta,-pitchUvDelta,2);
        }
        sbBuildAttachedActorMatrix(&state->leaderShip->worldMatrix,work,0,0,&matrix);
        if (scptTskUpdateActor(task->unk24)==0) sbDrawActorWithMatrix(work,&matrix);
        break;
    case 255: CLEAN_TASK(task,work); break;
    }
}

/* NON_MATCHING: sb_rudder - constant-angle copy base and double animation-speed temporaries are scheduled differently */
void sb_rudder(UnkTask *task)
{
    Matrix matrix;
    Angles angleOffset;
    Work *work=task->unk24;
    sbRudderAttachmentState *state;
    s32 *axisAngles;
    f32 motionSpeed;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state; memset(state,0,sizeof(*state));
        state->leaderShip=LEADER_STATE(work); CHECK_LEADER(state,work);
        work->motion=0;
        if (work->resource->parameters->count>=18) {
            state->enabled=1;
            state->axis=ARG(work,15);
            state->angleScale=(f32)ARG(work,17)/10.0f;
            if (ARG(work,16)!=0) state->angleScale=-state->angleScale;
            INIT_ANIM(&state->animation,work,1);
        }
    case 2:
        angleOffset=sbAttachmentBasisDefaults.zeroAngles;
        state=work->state;
        if (state->enabled!=0) {
            axisAngles=angleOffset.components;
            axisAngles[state->axis]=(s32)(state->angleScale*(f32)(state->leaderShip->lookAheadPose.angles.components[state->axis]-
                                                      state->leaderShip->currentPose.angles.components[state->axis]));
        }
        sbBuildAttachedActorMatrix(&state->leaderShip->worldMatrix,work,0,&angleOffset,&matrix);
        if (scptTskUpdateActor(task->unk24)==0) {
            if (work->motion!=0) {
                { f64 distance=state->leaderShip->frameTravelDistance; distance-=2.0; motionSpeed=1.0+distance*0.25; }
                if (state->animation.loop!=0) {
                    if (state->animation.defaultMotion==state->animation.currentMotion) state->animation.actor->motionSpeed=motionSpeed;
                    else state->animation.actor->motionSpeed=state->animation.requestedSpeed;
                }
                if (state->animation.loop==0 &&
                    state->animation.actor->motionFrame >= (f32)state->animation.actor->motion->frameCount-1.0f) {
                    state->animation.actor->motionSpeed=0.0f; state->animation.priority=0;
                }
                sbDrawAnimatedActorWithMatrix(work,&matrix);
            } else sbDrawActorWithMatrix(work,&matrix);
        }
        break;
    case 255: CLEAN_TASK(task,work); break;
    }
}

void sb_fun(UnkTask *task)
{
    Matrix matrix;
    Work *work=task->unk24;
    sbFanAttachmentState *state;
    switch (task->unk19[0]) {
    case 0: case 254:
        texLoadTexList(work->textureList); scptTskInit(task); task->unk19[0]=1;
        break;
    case 1:
        FIND_LEADER(work);
        task->unk19[0]=2;
        state=fn_801E1A74(1,sizeof(*state)); work->state=state; memset(state,0,sizeof(*state));
        state->leaderShip=LEADER_STATE(work); CHECK_LEADER(state,work);
        if (work->resource->parameters->count>=18) {
            state->enabled=1;
            state->axis=ARG(work,15);
            state->rotationStep=65536.0f*((f32)ARG(work,17)/30.0f/360.0f);
            if (ARG(work,16)!=0) state->rotationStep=-state->rotationStep;
        }
    case 2:
        state=work->state;
        if (state->enabled!=0) {
            if (state->rotationStep>=0.0f) state->angleOffset.components[2]+=0x3000;
            else state->angleOffset.components[2]-=0x3000;
        }
        sbBuildAttachedActorMatrix(&state->leaderShip->worldMatrix,work,0,&state->angleOffset,&matrix);
        if (scptTskUpdateActor(task->unk24)==0) sbDrawActorWithMatrix(work,&matrix);
        break;
    case 255: CLEAN_TASK(task,work); break;
    }
}

void sbCopyShipParentPose(Work *work)
{
    memCopy(&work->pose,&work->parentLink->actor->pose,0x24);
}

/* NON_MATCHING: sb_ship00 - spring conversion stack, floating-point temporaries and constant-pool scheduling differ */
void sb_ship00(UnkTask *task)
{
    Work scratch;
    Vec direction,delta;
    Work *work=task->unk24;
    Ship *ship;
    s32 side,action,priority,heading,previous,difference,roll,yaw,pitch,lookAheadPitch,currentPitch;
    f32 frameDistance,distance,value,rollRadians,rollScale;
    switch (task->unk19[0]) {
    case 0: case 254:
        side=shipFindIndexById(work->objectId);
        texLoadTexList(work->textureList);
        work->control=fn_801E1A74(1,sizeof(Control));
        scptTskInit(task);
        scptTskSetActorCallback(work,1,sbCopyShipParentPose);
        if (sbShipTaskFlags[0]==0 && work->objectId==0) {
            lbl_80347450=work; task->unk19[0]=1; sbShipTaskFlags[0]=1;
        } else {
            work->pose.position.x-=100.0f; task->unk19[0]=2;
        }
        ship=fn_801E1A74(1,sizeof(*ship)); memset(ship,0,sizeof(*ship)); work->state=ship;
        njUnitMatrix(&ship->worldMatrix);
        ship->actor=work;
        sbBindTrajectoryActor(side,work,&ship->layout,sbResetShipTrajectoryState);
        sbSetShipMatrixPair(side,&ship->modelMatrix,&ship->worldMatrix);
        strcpy(ship->tag,sbShipStateTag); ship->side=side;
        if (work->resource->parameters->count>=23) {
            ship->smoothingEnabled=1; ship->rollDegrees=(f32)ARG(work,19);
            if (ARG(work,18)!=0) ship->rollDegrees=-ship->rollDegrees;
            ship->springResponse=(f32)ARG(work,20); ship->springDamping=(f32)ARG(work,21)/100.0f;
            ship->lookAheadFrames=(f32)ARG(work,22);
        } else ship->lookAheadFrames=15.0f;
        INIT_ANIM(&ship->animation,work,1);
        break;
    case 1:
        task->unk19[0]=2;
    case 2:
        ship=work->state;
        if (scptTskUpdateActor(task->unk24)==1) {
            njUnitMatrix(&ship->worldMatrix); workApplyTransformToMatrix(&ship->worldMatrix,work);
            goto tail;
        }
        if (work->control->active==0) break;
        if (ship->poseInitialized==0 && ship->smoothingEnabled!=0) {
            sbSampleShipTrackPathPose(&work->pose,ship->side,0.0f);
            sbClearInterpolationHeader((sbInterpolationGroup *)&ship->rollSpring);
            sbConfigureAngleSpring(&ship->rollSpring,(f32)work->pose.angles.components[2],0.0f,0.0f,
                (f32)work->pose.angles.components[2],ship->springResponse,ship->springDamping);
            sbEnableSpringOscillator(&ship->rollSpring);
            sbClearInterpolationHeader((sbInterpolationGroup *)&ship->yawSpring);
            sbConfigureAngleSpring(&ship->yawSpring,(f32)work->pose.angles.components[1],0.0f,0.0f,
                (f32)work->pose.angles.components[1],2.5f,0.93f);
            sbEnableSpringOscillator(&ship->yawSpring);
            sbClearInterpolationHeader((sbInterpolationGroup *)&ship->pitchSpring);
            sbConfigureAngleSpring(&ship->pitchSpring,(f32)work->pose.angles.components[0],0.0f,0.0f,
                (f32)work->pose.angles.components[0],ship->springResponse,ship->springDamping);
            sbEnableSpringOscillator(&ship->pitchSpring);
        }
        if (work->motion!=0) {
            { f64 distance=ship->frameTravelDistance; distance-=2.0; value=1.0+distance*0.25; }
            sbUpdateShipMotionPlayback(&ship->animation,value);
            sbDrawAnimatedActorWithMatrix(work,&ship->modelMatrix);
        } else sbDrawActorWithMatrix(work,&ship->modelMatrix);
        action=-1; priority=0;
        sbUpdateActorEffectTransform(&ship->layout,&ship->modelMatrix); sbUpdateActorLayout(&ship->layout);
        if (ship->layout.stateChanged!=0) {
            switch (ship->layout.state) {
            case 0: work->motion=0; action=-1; priority=5; break;
            case 1: action=0; priority=5; break;
            case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10: break;
            }
        }
        if (ship->layout.shotAnimationPending!=0) {
            heading=ship->layout.shotYaw;
            if (heading>=-10922 && heading<=10922) action=10;
            if (heading>10922) action=12;
            if (heading<-10922) action=14;
            priority=15;
        }
        if (ship->layout.unk20!=0) { action=20; priority=20; }
        if (action!=-1) sbRequestActorMotion(&ship->animation,action,1,0,priority);
        sbSampleShipTrackPose(&work->pose,ship->side,0.0f);
        sbSampleShipTrackPose(&ship->nextPose,ship->side,1.0f);
        sbSampleShipTrackPose(&ship->currentPose,ship->side,0.0f);
        sbSampleShipTrackPose(&ship->previousPose,ship->side,-1.0f);
        sbSampleShipTrackPose(&ship->lookAheadPose,ship->side,ship->lookAheadFrames);
        sbSampleShipTrackPose(&ship->previousLookAheadPose,ship->side,(f32)((f64)ship->lookAheadFrames-1.0));
        WRAP_ANGLE(work->pose.angles.components[0],work->pose.angles.components[0]);
        WRAP_ANGLE(work->pose.angles.components[1],work->pose.angles.components[1]);
        WRAP_ANGLE(work->pose.angles.components[2],work->pose.angles.components[2]);
        ship->layout.frameDisplacement.x=ship->currentPose.position.x-ship->previousPose.position.x;
        ship->layout.frameDisplacement.y=ship->currentPose.position.y-ship->previousPose.position.y;
        ship->layout.frameDisplacement.z=ship->currentPose.position.z-ship->previousPose.position.z;
        frameDistance=njScalor(&ship->layout.frameDisplacement);
        ship->smoothedAcceleration=29.0f*ship->smoothedAcceleration/30.0f+(frameDistance-ship->frameTravelDistance)/30.0f;
        ship->frameTravelDistance=frameDistance;
        direction.x=ship->currentPose.position.x-ship->previousPose.position.x;
        direction.y=0.0f;
        direction.z=ship->currentPose.position.z-ship->previousPose.position.z;
        ship->horizontalTravelDistance=njScalor(&direction);
        ship->verticalDisplacement=ship->currentPose.position.y-ship->previousPose.position.y;
        direction.x=ship->lookAheadPose.position.x-ship->previousLookAheadPose.position.x;
        direction.y=ship->lookAheadPose.position.y-ship->previousLookAheadPose.position.y;
        direction.z=ship->lookAheadPose.position.z-ship->previousLookAheadPose.position.z;
        distance=njScalor(&direction);
        if (ship->poseInitialized!=0) ship->lookAheadAcceleration=29.0f*ship->lookAheadAcceleration/30.0f+(distance-ship->lookAheadTravelDistance)/30.0f;
        else ship->lookAheadAcceleration=0.0f;
        ship->lookAheadTravelDistance=distance;
        if (ship->smoothingEnabled!=0) {
            WRAP_ANGLE(heading,work->pose.angles.components[1]);
            WRAP_ANGLE(ship->previousPose.angles.components[1],ship->previousPose.angles.components[1]);
            previous=ship->previousPose.angles.components[1];
            WRAP_ANGLE(difference,heading-previous);
            value=frameDistance*njSin(difference*30);
            rollRadians=(f32)atan2(30.0f*value,5.0);
            rollScale=ship->rollDegrees/90.0f;
            roll=(s32)(10430.381f*rollRadians);
            sbSetAngleSpringTarget(&ship->rollSpring,rollScale*(f32)roll);
            roll=(s32)sbUpdateAngleSpring(&ship->rollSpring);
            WRAP_ANGLE(roll,roll);
            work->pose.angles.components[2]+=roll;
            WRAP_ANGLE(yaw,ship->lookAheadPose.angles.components[1]);
            sbSetAngleSpringTarget(&ship->yawSpring,(f32)yaw);
            yaw=(s32)sbUpdateAngleSpring(&ship->yawSpring);
            WRAP_ANGLE(yaw,yaw); work->pose.angles.components[1]=yaw;
            WRAP_ANGLE(lookAheadPitch,ship->lookAheadPose.angles.components[0]);
            WRAP_ANGLE(currentPitch,ship->currentPose.angles.components[0]);
            value=((f32)lookAheadPitch-(f32)currentPitch)*0.5f+(f32)currentPitch;
            sbSetAngleSpringTarget(&ship->pitchSpring,value);
            pitch=(s32)sbUpdateAngleSpring(&ship->pitchSpring);
            WRAP_ANGLE(pitch,pitch); work->pose.angles.components[0]=pitch;
        }
#ifdef PORT_GUEST
        if (port_naval_scene()) navalPoseShip(ship->side,&work->pose.position.x,work->pose.angles.components);
#endif
        njUnitMatrix(&ship->worldMatrix); workApplyTransformToMatrix(&ship->worldMatrix,work);
        if (work->motion!=0) { sbSampleActorMotionPose(work,&scratch); workApplyTransformToMatrix(&ship->worldMatrix,&scratch); }
        njUnitMatrix(&ship->modelMatrix); workApplyTransformToMatrix(&ship->modelMatrix,work);
tail:
        delta.x=work->pose.position.x-ship->previousPosition.x;
        delta.y=0.0f;
        delta.z=work->pose.position.z-ship->previousPosition.z;
        ship->horizontalFrameDistance=njScalor(&delta);
        delta.x=ship->previousPosition.x-lbl_803119E0.x;
        delta.y=ship->previousPosition.y-lbl_803119E0.y;
        delta.z=ship->previousPosition.z-lbl_803119E0.z;
        sbVectorToFacingAngles(&ship->relativeCameraAngles,&delta);
        ship->previousPosition.x=work->pose.position.x;
        ship->previousPosition.y=work->pose.position.y;
        ship->previousPosition.z=work->pose.position.z;
        ship->relativeCameraAngles.components[2]-=work->pose.angles.components[2];
        WRAP_ANGLE(ship->relativeCameraAngles.components[2],ship->relativeCameraAngles.components[2]); ship->cameraRoll=ship->relativeCameraAngles.components[2];
        ship->relativeCameraAngles.components[0]-=work->pose.angles.components[0];
        WRAP_ANGLE(ship->relativeCameraAngles.components[0],ship->relativeCameraAngles.components[0]); ship->cameraPitch=ship->relativeCameraAngles.components[0];
        ship->relativeCameraAngles.components[1]-=work->pose.angles.components[1];
        WRAP_ANGLE(ship->relativeCameraAngles.components[1],ship->relativeCameraAngles.components[1]); ship->cameraYaw=ship->relativeCameraAngles.components[1];
        ship->poseInitialized=1;
        if (ship->layout.resetFrames!=0) ship->layout.resetFrames--;
        break;
    case 255:
        ship=work->state;
        sbClearSpringOscillator(&ship->rollSpring); sbClearSpringOscillator(&ship->yawSpring); sbClearSpringOscillator(&ship->pitchSpring);
        memFree(ship); work->state=0; memFree(work->control);
        if (work->objectId==0) { cameraRequestTaskStop(); sbShipTaskFlags[0]=0; }
        scptTskReleaseActor(task->unk24);
        if (work->textureList!=0) texListRelease(work->textureList,0);
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}

void sbResetShipTrajectoryState(Work *work)
{
    Ship *ship=work->state;
    ship->poseInitialized=0;
    sbResetActorLayout(&ship->layout);
}

void sbUpdateShipMotionPlayback(Anim *state,f32 speed)
{
    if (state->defaultMotion==state->currentMotion) state->actor->motionSpeed=speed;
    else state->actor->motionSpeed=state->requestedSpeed;
    if (state->actor->motionFinished==1) {
        state->priority=0;
        if (state->loop!=0) {
            s32 frameCount;
            Work *actor;
            s32 motionFrame;
            actor=state->actor;
            motionFrame=(s32)(100.0f*actor->motionFrame);
            frameCount=(actor->motion->frameCount-1)*100;
            motionFrame=motionFrame%frameCount;
            actor->motionFrame=(f32)motionFrame/100.0f;
        } else state->actor->motionSpeed=0.0f;
        if (state->defaultMotion>=0) sbRequestActorMotion(state,state->defaultMotion,1,1,10);
    }
}

/* NON_MATCHING: sbRequestActorMotion - speed-guard floating registers and motion-table address formation differ */
void sbRequestActorMotion(Anim *state,s32 motionIndex,s32 speed,s32 loop,s32 priority)
{
    sbActorMotionList *motions;
    void **entries;
    u32 motionEntryIndex;
    void *secondaryMotion;
    if (0.0f==state->actor->motionSpeed || priority>=state->priority) {
    } else return;
    state->currentMotion=motionIndex; state->loop=loop; state->priority=priority; state->requestedSpeed=(f32)speed;
    actorSetMotionByIndex(motionIndex,state->actor,1.0f);
    if (state->actor->motion==0) state->currentMotion=-1;
    motions=state->actor->resource->motions;
    state->actor->secondaryMotion=0;
    motionEntryIndex=motionIndex+1;
    if (motionEntryIndex<motions->count) {
        entries=motions->entries;
        secondaryMotion=entries[motionEntryIndex];
        if (secondaryMotion!=0) state->actor->secondaryMotion=secondaryMotion;
    }
}
