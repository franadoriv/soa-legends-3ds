#include "game/field/fld_object_actions.h"

#pragma dont_inline on

typedef fldMultipleWork Work;
typedef fldMultipleVector Vec;

extern Work *lbl_80347450;
extern s32 lbl_803473A8;
extern void *memcpy(void *,void *,u32);
extern void scptTskInit(UnkTask *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void fldPlayerUpdate(UnkTask *);
extern s32 scptTskUpdateActor(Work *);
extern s32 scptTskConsumeActorTaskRequest(Work *);
extern void scptTskReleaseActor(Work *);
extern void taskMarkForRemoval(UnkTask *);
extern void actorDrawMotion(Work *);
extern void texListRelease(void *,s32);
extern void texLoadTexList(void *);
extern f32 njCos(s32);
extern f32 njSin(s32);

/* NON_MATCHING: fldMultiple - wrapped-X and signed-yaw register allocation still differs after bounded permutation and temporary probes. */
void fldMultiple(UnkTask *task)
{
    Work *work=task->unk24;
    Work *player=lbl_80347450;
    if (!player) return;
    if (task->unk19[0]!=255) { if (!lbl_803473A8) return; }
    switch (task->unk19[0]) {
    case 0:
        texLoadTexList(work->textureList);
        work->radiusTenths=work->mapRecord->parameters->radiusTenths;
        work->heightOffsetTenths=work->mapRecord->parameters->heightOffsetTenths;
        work->movementLagScale=(f32)work->mapRecord->parameters->movementLagScale66ths/66.0f;
        memcpy(&work->previousPlayerPosition,&lbl_80347450->position,12);
        scptTskInit(task); ++task->unk19[0];
        /* fall through */
    case 1:
        if (scptTskConsumeActorTaskRequest(work)==1) task->unk19[0]=2;
        break;
    case 2: {
        Vec previousPlayerPosition,scaledPlayerDelta;
        f32 radius=(f32)work->radiusTenths/10.0f,height=(f32)work->heightOffsetTenths/10.0f;
        s32 followBearing=0xC000-player->angles.y,targetYawOffset=player->rotationOffset.y;
        f32 *scaledDeltaY;
        s32 followerYaw;
        memcpy(&previousPlayerPosition,&work->previousPlayerPosition,12); player=lbl_80347450;
        scaledDeltaY=&scaledPlayerDelta.y;
        if (player->position.x>previousPlayerPosition.x+8400.0f) previousPlayerPosition.x+=16800.0f;
        else if (player->position.x<previousPlayerPosition.x-8400.0f) previousPlayerPosition.x-=16800.0f;
        if (player->position.z>previousPlayerPosition.z+7200.0f) previousPlayerPosition.z+=14400.0f;
        else if (player->position.z<previousPlayerPosition.z-7200.0f) previousPlayerPosition.z-=14400.0f;
        scaledPlayerDelta.x=work->movementLagScale*(player->position.x-previousPlayerPosition.x);
        scaledPlayerDelta.y=work->movementLagScale*(player->position.y-previousPlayerPosition.y);
        scaledPlayerDelta.z=work->movementLagScale*(player->position.z-previousPlayerPosition.z);
        work->smoothedMovementLag.x+=(scaledPlayerDelta.x-work->smoothedMovementLag.x)/5.0f;
        work->smoothedMovementLag.y+=(*scaledDeltaY-work->smoothedMovementLag.y)/5.0f;
        work->smoothedMovementLag.z+=(scaledPlayerDelta.z-work->smoothedMovementLag.z)/5.0f;
        if (work->smoothedYawOffset>0) { while (work->smoothedYawOffset>=0x10000) work->smoothedYawOffset-=0x10000; }
        else { while (work->smoothedYawOffset<0) work->smoothedYawOffset+=0x10000; }
        if (targetYawOffset>0) { while (targetYawOffset>=0x10000) targetYawOffset-=0x10000; }
        else { while (targetYawOffset<0) targetYawOffset+=0x10000; }
        if (targetYawOffset>work->smoothedYawOffset) {
            if (targetYawOffset-work->smoothedYawOffset>0x8000) work->smoothedYawOffset-=(0x10000-targetYawOffset+work->smoothedYawOffset)/5;
            else work->smoothedYawOffset+=(targetYawOffset-work->smoothedYawOffset)/5;
        } else {
            if (targetYawOffset-work->smoothedYawOffset< -0x8000) work->smoothedYawOffset+=(targetYawOffset+0x10000-work->smoothedYawOffset)/5;
            else work->smoothedYawOffset+=(targetYawOffset-work->smoothedYawOffset)/5;
        }
        work->position.x=(radius*njCos(followBearing-work->smoothedYawOffset)+lbl_80347450->position.x)-work->smoothedMovementLag.x;
        work->position.y=(lbl_80347450->position.y-height)-work->smoothedMovementLag.y;
        work->position.z=(radius*njSin(followBearing-work->smoothedYawOffset)+lbl_80347450->position.z)-work->smoothedMovementLag.z;
        followerYaw=lbl_80347450->rotationOffset.y/3;
        followerYaw+=lbl_80347450->angles.y;
        work->angles.y=followerYaw-0x4000;
        memcpy(&work->previousPlayerPosition,&lbl_80347450->position,12);
        if (!scptTskUpdateActor(work)) {
            actorDrawMotion(work);
            if (scptTskConsumeActorTaskRequest(work)==2) task->unk19[0]=1;
        }
        break;
    }
    case 255:
        if (work->textureList) {
            texListRelease(work->textureList,0); work->textureList=0; scptTskReleaseActor(work); mapReleaseTaskRecordAndCollider(task);
        }
        break;
    }
}

/* NON_MATCHING: objDefaultAct - the compiler removes the byte-switch upper-bound branch at 255. */
void objDefaultAct(UnkTask *task)
{
    Work *work=task->unk24;
    switch (task->unk19[0]) {
    case 0:
        work->state=0; work->statePhase=0;
        if (work->textureList) texLoadTexList(work->textureList);
        task->unk19[0]=1; break;
    case 1: actorDrawMotion(work); break;
    case 2: actorDrawMotion(work); break;
    case 3: fldPlayerUpdate(task); break;
    case 255:
        if (work->textureList) texListRelease(work->textureList,0);
        taskMarkForRemoval(task); break;
    }
}

void objPeopleAct(UnkTask *task)
{
    if (task->unk19[0]==0) {
        Work *work=task->unk24;
        work->state=0; work->statePhase=0;
        if (work->textureList) texLoadTexList(work->textureList);
        task->unk19[0]=2;
    } else objDefaultAct(task);
}
