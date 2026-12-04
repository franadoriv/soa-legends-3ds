#include "game/script/scpt_actor.h"

/* [V] Complete bodies and assigned data checked against 8015C8F4-8015F6C0.
 * The three constant sections compare exactly. The faithful build retains the
 * assembly for this partially matching unit. [I] Original declarations unknown. */

typedef scptActorWork Work;
typedef scptActorContext Context;
typedef scptActorCommand Command;
typedef scptActorPart Part;
typedef scptActorVector Vec;
typedef scptActorAngles Angles;
typedef scptActorTextureEntry Texture;
typedef scptActorEventRecord Record;
typedef scptActorEventKey Key;
typedef scptActorGroundProbe Probe;
typedef scptActorCallback Callback;

typedef struct scptActorScriptFlagsView { u8 unk0[0x88]; u32 cameraFlags; } Flags;
typedef struct scptActorCameraView { u8 unk0[0x10]; Vec position; } Camera;
typedef struct scptActorSceneView { u32 mode; s32 sceneId; s8 part; } File;
typedef struct scptActorRegistrationView { u32 present,unk4; } Owner;
typedef struct scptActorReplacementDrawState { Context *context; u32 unk4; } Current;

extern Work *lbl_80347450;
extern s32 lbl_80347408,lbl_80347518;
extern void *lbl_80347444;
extern Flags lbl_80310B3C;
extern Camera lbl_80311970;
extern File lbl_80311AC0;
extern struct { u8 unk0[0x18]; Owner actors[256]; } lbl_8030CEA0;
extern const scptActorDispatchEntry lbl_802B4118[47];
extern void actorSequenceSetCursor(Work *,s16),actorSetMotionByIndex(u16,Work *,f32);
extern void scptBeginActorTurn(Work *,Angles *,s32,f32 *);
extern void vecCalcAnglesToPoint(Vec *,Vec *,Angles *);
extern s32 calcAngleTurnSteps(Angles *,Angles *),scptBeginClampedActorPartTurn(Work *,Angles *),scptStepActorTurn(Work *,f32);
extern Part *effGetNodeTransformWithOffset(Work *,u32,Vec *,void *,void *,void *,s32);
extern void debugPrintf(const char *,...);
extern void scptStartActorPartRotation(u16,s32,s32,s32,f32,f32,f32);
extern void vecDirectionToPitchYaw(Vec *,Angles *);
extern f32 easingGetRatio(u32,f32,f32);
extern void scptResetActorPartPitchYaw(Work *),colliderListRemove(void *),colliderListInsert(void *);
extern u32 mldFindModelChunkByIndex(Work *,s32);
extern void *mldFindModelTextureListByIndex(Work *,s32);
extern void texLoadTexList(void *);
extern void scptBeginActorPartTurnAxis(Work *,s32,s32);
extern s32 scptStepActorPartTurnAxis(Work *,s32),collisionSnapPointToSurface(Vec *,scptActorGround *),collisionProbeSurfaceHeights(u16,Probe *,s32);
extern void actorSetGroundObjectById(Work *,u32),actorSyncColliderTransform(Work *);
extern Texture *actorFindResourceTextureByIndex(Work *,u32),*actorFindTextureByNamePrefix(Work *,Texture *);
extern void actorDetachFromTargetNode(Work *),scptComputeActorTurnSteps(Work *,s32);
extern s32 scptRestoreActorPartRotationAxis(Work *,s32);
extern void memFreeField(void *),memZeroFill(void *,u32);
extern void *memCallocField(s32,u32),*memset(void *,s32,u32);
extern void memCopy(void *,void *,u32),cameraTryExitFirstPerson(void);
extern scptActorGround *collisionContactCreate(u16,u16,s32);
extern Record *scptEventFindLowestOrderMatchUpTo(s32 (*)(Key *,Key *),Key *,s32),*scptEventFindRecordAtOrAfterOrder(s32,u32,s32),*scptEventFindLowestOrderRecord(s32,u16);
extern s32 fldVisibilityTestThreshold(s32,s16,u32),strcmp(const char *,const char *);
extern void attachWorkToTargetNode(Work *),scptTskDestructForActor(void *,Work *),texListRelease(void *,s32),scptReleaseActorCommandRecords(u16);
extern s16 scptFindEnteredActorSlot(u16);
extern s32 fldVisibilityGetIdSide(u16),fldVisibilityGetIdKey(u16),fldVisibilityGetIdDigit(u16),fldVisibilityIsEncodedId(u16);
extern void *mldGetChunkPayload(void *);
extern Part *mldFindNodeBySpecularColor(void *,u32);
extern UnkTask *mldLookupTaskById(u16);
extern void scptTskDestruct(void *),fn_80291C44(scptActorMatrix *),fldActorDrawShadow(Work *);
extern void modelRegisterNodeCallback(void (*)(Part *)),modelRemoveNodeCallback(void (*)(Part *)),fldActorDrawWithPlayerPause(Work *),actorPushDrawState(Work *);
extern void njPushMatrixEx(void),fn_80286EE8(void),fn_8028B498(void),fn_80299040(void *);
extern void njSetMatrix(s32,scptActorMatrix *),modelDrawByMode(u16,u32),njPopMatrixEx(void),drawStatePop(s32);
extern f64 __frsqrte(f64),__fnmsub(f64,f64,f64);
extern const f32 __float_nan[],__float_huge[];

const char scptMissingRecognitionPartMessage[29]="NO -NINSIKI- POLYGON! in #%d";
const char scptMissingScalePartMessage[22]="NO PARTS -PSC- in #%d";
const char scptMissingReplacementPartMessage[30]="NO PARTS -CHANGEPARTS- in #%d";
const char scptActorInitTwiceMessage[40]="ERROR:scptTskInit twice call!! #%d (%s)";
__declspec(section ".sdata") Current scptReplacementDrawContext;
extern const char scptShadowResourceName[4];

#define TO_DEGREES 0.0054931640625f
#define TO_ANGLE 182.04445f
#define UNCHANGED 3.4028234663852886e38f
#define TERRAIN 1.1754943508222875e-38f
#define COPY_VEC(out,in) do { f32 vx=(in).x,vy=(in).y,vz=(in).z; (out).z=vz; (out).y=vy; (out).x=vx; } while(0)
#define ADD_VEC(out,x_,y_,z_) do { f32 vx=(out).x+(x_),vy=(out).y+(y_),vz=(out).z+(z_); (out).z=vz; (out).y=vy; (out).x=vx; } while(0)
/* [V] The terrain query restores only Y on failure. D768 first assigns the
 * supplied Y, including its sentinel, whereas D910 saves the existing Y. */
#define TERRAIN_Y(actor,value) do { \
    f32 savedY=(actor)->position.y; \
    if (TERRAIN==(value)) { \
        if ((actor)->ground!=0) { \
            if (collisionSnapPointToSurface(&(actor)->position,(actor)->ground)==0) (actor)->position.y=savedY; \
        } else { \
            Probe probe; probe.position.x=(actor)->position.x; probe.position.y=savedY; probe.position.z=(actor)->position.z; \
            if (collisionProbeSurfaceHeights(65535,&probe,1)!=0) (actor)->position.y=probe.hit!=0?probe.height:savedY; \
        } \
    } else (actor)->position.y=(value); \
} while(0)

#pragma dont_inline on

s32 scptCmdSetAutomaticVisibility(Work *work,Command *command)
{
    u32 value=command->param0.u;
    Context *context=work->scriptContext;
    if(value!=0) context->flags|=0x10;
    else context->flags&=~0x10;
    return 0;
}

s32 scptCmdSetActorSequenceCursor(Work *work,Command *command)
{
    actorSequenceSetCursor(work->scriptContext->actor,(s16)command->param0.u);
    return 0;
}

/* NON_MATCHING: scptCmdTurnActorToPlayer - two redundant mode-dispatch branches are folded after stack, signed-count and shared-transition probes */
s32 scptCmdTurnActorToPlayer(Work *work)
{
    Vec facingPoint,facingDelta; Angles angles; Vec playerPartPosition,actorPartPosition;
    Context *context=work->scriptContext; Work *actor=context->actor;
    if(lbl_80347450==work) return 0;
    switch(actor->commandPhase) {
    case 0:
        context->unk1C=actor->resource->parameters->count>8?actor->resource->parameters->playerFacingMode:0;
        actorSetMotionByIndex(actor->defaultMotionIndex,actor,actor->motionSpeed);
        switch(context->unk1C) {
        case 10:
            if(lbl_80347450==0) scptBeginActorTurn(actor,&actor->rotation,1,&context->savedMotionSpeed);
            else {
                facingPoint.x=lbl_80347450->position.x; facingPoint.y=actor->position.y; facingPoint.z=lbl_80347450->position.z;
                vecCalcAnglesToPoint(&actor->position,&facingPoint,&actor->targetRotation);
                { s32 turn=calcAngleTurnSteps(&actor->rotation,&actor->targetRotation); scptBeginActorTurn(actor,&actor->targetRotation,turn,&context->savedMotionSpeed); }
                context->flags|=4;
            }
            goto beginTurn;
        case 11:
            effGetNodeTransformWithOffset(lbl_80347450,0,&playerPartPosition,0,0,0,1);
            effGetNodeTransformWithOffset(actor,0,&actorPartPosition,0,0,0,1);
            context->flags|=4;
            facingDelta.x=playerPartPosition.x-actorPartPosition.x; facingDelta.y=playerPartPosition.y-actorPartPosition.y; facingDelta.z=playerPartPosition.z-actorPartPosition.z;
            vecDirectionToPitchYaw(&facingDelta,&angles);
            if(scptBeginClampedActorPartTurn(work,&angles)==0) debugPrintf(scptMissingRecognitionPartMessage,work->id);
            scptStartActorPartRotation(work->id,0,3,10,TO_DEGREES*actor->targetRotation.x,TO_DEGREES*actor->targetRotation.y,TO_DEGREES*actor->targetRotation.z);
            return 0;
        default: return 0;
        }
beginTurn:
        actor->commandPhase=1;
        /* fall through */
    case 1:
        switch(context->unk1C) { case 10: return !scptStepActorTurn(actor,context->savedMotionSpeed); case 11: break; }
        return 0;
    }
    return 1;
}

s32 scptCmdRotateActorPartTo(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *actor=context->actor;
    Part *part=effGetNodeTransformWithOffset(actor,command->param0.u,0,0,0,0,0);
    f32 ratio;
    if(part==0) return 0;
    if(command->param0.u<1000) part=part->child;
    switch(actor->commandPhase) {
    case 0:
        if(command->param8.u<=1) {
            part->rotation.x=TO_ANGLE*command->param1.f;
            part->rotation.y=TO_ANGLE*command->param2.f;
            part->rotation.z=TO_ANGLE*command->param3.f;
            if(command->param0.u==0) {
                context->partRotationOffsets.x=TO_ANGLE*command->param1.f;
                context->partRotationOffsets.y=TO_ANGLE*command->param2.f;
                context->partRotationOffsets.z=TO_ANGLE*command->param3.f;
            }
            return 0;
        }
        command->param4.f=TO_DEGREES*part->rotation.x;
        command->param5.f=TO_DEGREES*part->rotation.y;
        command->param6.f=TO_DEGREES*part->rotation.z;
        { f32 x=command->param1.f-command->param4.f,y=command->param2.f-command->param5.f,z=command->param3.f-command->param6.f;
          command->param1.f=x; command->param2.f=y; command->param3.f=z; }
        command->param9.u=0; actor->commandPhase=1;
        /* fall through */
    case 1:
        if(++command->param9.u==command->param8.u) {
            part->rotation.x=TO_ANGLE*(command->param4.f+command->param1.f);
            part->rotation.y=TO_ANGLE*(command->param5.f+command->param2.f);
            part->rotation.z=TO_ANGLE*(command->param6.f+command->param3.f);
            if(command->param0.u==0) { context->partRotationOffsets.x=part->rotation.x; context->partRotationOffsets.y=part->rotation.y; context->partRotationOffsets.z=part->rotation.z; }
            return 0;
        }
        ratio=easingGetRatio(command->param7.u,(f32)command->param9.u,(f32)command->param8.u);
        part->rotation.x=TO_ANGLE*(command->param1.f*ratio+command->param4.f);
        part->rotation.y=TO_ANGLE*(command->param2.f*ratio+command->param5.f);
        part->rotation.z=TO_ANGLE*(command->param3.f*ratio+command->param6.f);
        if(command->param0.u==0) { context->partRotationOffsets.x=part->rotation.x; context->partRotationOffsets.y=part->rotation.y; context->partRotationOffsets.z=part->rotation.z; }
    }
    return 1;
}

s32 scptCmdSetActorDefaultMotion(Work *work,Command *command)
{
    work->scriptContext->defaultMotionIndex=(s16)command->param0.u;
    return 0;
}

/* NON_MATCHING: scptCmdScaleActorPartTo - delta, reciprocal and addition FP registers differ after a timed permuter and three manual staging/declaration probes */
s32 scptCmdScaleActorPartTo(Work *work,Command *command)
{
    Work *actor=work->scriptContext->actor; Part *part; Vec delta;
    f32 *partY; f32 step; f32 deltaZ;
    switch(actor->commandPhase) {
    case 0:
        if(command->param3.u<1) command->param3.u=1;
        part=effGetNodeTransformWithOffset(actor,command->partId,0,0,0,0,1);
        command->param4.part=part;
        if(part==0) { debugPrintf(scptMissingScalePartMessage,work->id); return 0; }
        partY=&part->scale.y;
        delta.x=command->param0.f-part->scale.x;
        deltaZ=command->param2.f-part->scale.z;
        delta.y=command->param1.f-*partY;
        delta.z=deltaZ;
        step=1.0f/(f32)command->param3.u;
        { Vec *values=&delta; command->param0.f=values->x*step; command->param1.f=values->y*step; command->param2.f=values->z*step; }
        actor->commandPhase=1;
        /* fall through */
    case 1:
        part=command->param4.part;
        ADD_VEC(part->scale,command->param0.f,command->param1.f,command->param2.f);
        if(command->param3.u<=1) return 0;
        --command->param3.u;
    }
    return 1;
}

/* NON_MATCHING: scptCmdScaleActorTo - addition input temporaries receive different FP registers after operand and vector-shape probes */
s32 scptCmdScaleActorTo(Work *work,Command *command)
{
    Work *actor=work->scriptContext->actor; Vec delta; f32 step;
    switch(actor->commandPhase) {
    case 0:
        if(command->param3.u<=1) {
            f32 x=command->param0.f,y=command->param1.f,z=command->param2.f;
            actor->scale.z=z; actor->scale.y=y; actor->scale.x=x; return 0;
        }
        delta.x=command->param0.f-actor->scale.x;
        delta.y=command->param1.f-actor->scale.y;
        delta.z=command->param2.f-actor->scale.z;
        step=1.0f/(f32)command->param3.u;
        command->param0.f=delta.x*step; command->param1.f=delta.y*step; command->param2.f=delta.z*step;
        actor->commandPhase=1;
        /* fall through */
    case 1:
        ADD_VEC(actor->scale,command->param0.f,command->param1.f,command->param2.f);
        if(command->param3.u<=1) return 0;
        --command->param3.u;
    }
    return 1;
}

s32 scptCmdFadeOutActor(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *actor=context->actor;
    if(command->param0.u==0) {
        actor->visibilityOffset=-1.0f; context->flags|=8;
        colliderListRemove(actor->collider); actor->collider=0; return 0;
    }
    switch(actor->commandPhase) {
    case 0:
        scptResetActorPartPitchYaw(work); colliderListRemove(actor->collider); actor->collider=0;
        context->flags|=8; actor->commandPhase=1;
        /* fall through */
    case 1:
        actor->visibilityOffset-=1.0f/(f32)command->param0.u;
        if(actor->visibilityOffset< -1.0f) { actor->visibilityOffset=-1.0f; return 0; }
    }
    return 1;
}

s32 scptCmdFadeInActor(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *actor=context->actor;
    if(command->param0.u==0) { actor->visibilityOffset=0.0f; context->flags&=~8; context->flags&=~0x100; return 0; }
    switch(actor->commandPhase) {
    case 0:
        scptResetActorPartPitchYaw(work);
        if(actor->collider==0) { colliderListInsert(work->collider); actor->collider=work->collider; }
        context->flags&=~8; actor->commandPhase=1;
        /* fall through */
    case 1:
        actor->visibilityOffset+=1.0f/(f32)command->param0.u;
        if(actor->visibilityOffset>=0.0f) { actor->visibilityOffset=0.0f; return 0; }
    }
    return 1;
}

s32 scptCmdFadeOutActorOverride(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *actor=context->actor;
    context->flags|=0x100;
    if(command->param0.u==0) { actor->visibilityOffset=-1.0f; return 0; }
    switch(actor->commandPhase) {
    case 0:
        scptResetActorPartPitchYaw(work); colliderListRemove(actor->collider); actor->collider=0; actor->commandPhase=1;
        /* fall through */
    case 1:
        actor->visibilityOffset-=1.0f/(f32)command->param0.u;
        if(actor->visibilityOffset< -1.0f) { actor->visibilityOffset=-1.0f; return 0; }
    }
    return 1;
}

s32 scptCmdChangeParts(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *actor=context->actor;
    u32 id=mldFindModelChunkByIndex(work,command->param1.s);
    if(id==0) { debugPrintf(scptMissingReplacementPartMessage,work->id); return 0; }
    switch(command->param0.s) {
    case 0:
        if(command->param1.u==0) context->greenPartReplacement.enabled=0;
        else {
            context->greenPartReplacement.textures=mldFindModelTextureListByIndex(actor,command->param1.u); texLoadTexList(context->greenPartReplacement.textures);
            context->greenPartReplacement.modelId=id; context->greenPartReplacement.enabled=1;
        }
        break;
    case 1:
        if(command->param1.u==0) context->bluePartReplacement.enabled=0;
        else {
            context->bluePartReplacement.textures=mldFindModelTextureListByIndex(actor,command->param1.u); texLoadTexList(context->bluePartReplacement.textures);
            context->bluePartReplacement.modelId=id; context->bluePartReplacement.enabled=1;
        }
        break;
    case 2:
        if(command->param1.u==0) context->redPartReplacement.enabled=0;
        else {
            context->redPartReplacement.textures=mldFindModelTextureListByIndex(actor,command->param1.u); texLoadTexList(context->redPartReplacement.textures);
            context->redPartReplacement.modelId=id; context->redPartReplacement.enabled=1;
        }
        break;
    }
    return 0;
}

s32 scptCmdCountDownFrames(Work *work,Command *command)
{
    return --command->param0.s!=0;
}

s32 scptCmdRotateActorPartYawBy(Work *work,Command *command)
{
    Context *context=work->scriptContext; Work *actor=context->actor; s32 angle;
    switch(actor->commandPhase) {
    case 0:
        angle=TO_ANGLE*command->param0.f;
        if(actor->model!=0) scptBeginActorPartTurnAxis(work,angle,1);
        context->partRotationOffsets.y+=angle; actor->commandPhase=1;
        /* fall through */
    case 1: return !scptStepActorPartTurnAxis(work,1);
    }
    return 0;
}

s32 scptCmdPlaceActorFacingPoint(Work *work,Command *command)
{
    Work *actor=work->scriptContext->actor; Vec delta;
    if(UNCHANGED!=command->param0.f) actor->position.x=command->param0.f;
    if(UNCHANGED!=command->param1.f) actor->position.y=command->param1.f;
    if(UNCHANGED!=command->param2.f) actor->position.z=command->param2.f;
    TERRAIN_Y(actor,command->param1.f);
    if(command->param6.u!=0x7FFFFFFF) actorSetGroundObjectById(actor,command->param6.u);
    delta.x=command->param3.f-actor->position.x;
    delta.y=command->param4.f==TERRAIN?0.0f:command->param4.f-actor->position.y;
    delta.z=command->param5.f-actor->position.z;
    vecDirectionToPitchYaw(&delta,&actor->rotation); actorSyncColliderTransform(actor);
    work->targetPosition.x=work->position.x; work->targetPosition.y=work->position.y; work->targetPosition.z=work->position.z;
    return 0;
}

s32 scptCmdSetActorPose(Work *work,Command *command)
{
    Work *actor=work->scriptContext->actor;
    if(command->param6.u!=0x7FFFFFFF) actorSetGroundObjectById(actor,command->param6.u);
    if(UNCHANGED!=command->param0.f) actor->position.x=command->param0.f;
    TERRAIN_Y(actor,command->param1.f);
    if(UNCHANGED!=command->param2.f) actor->position.z=command->param2.f;
    if(UNCHANGED!=command->param3.f) actor->rotation.x=TO_ANGLE*command->param3.f;
    if(UNCHANGED!=command->param4.f) actor->rotation.y=TO_ANGLE*command->param4.f;
    if(UNCHANGED!=command->param5.f) actor->rotation.z=TO_ANGLE*command->param5.f;
    actorSyncColliderTransform(actor); work->targetPosition.x=work->position.x; work->targetPosition.y=work->position.y; work->targetPosition.z=work->position.z; return 0;
}

s32 scptCmdReplaceActorTexture(Work *work,Command *command)
{
    s32 id=command->param0.s; Context *context=work->scriptContext; Texture *texture;
    if(work->scriptContext->actor==0) return 0;
    texture=actorFindResourceTextureByIndex(work,id); if(texture==0) return 0;
    if(context->liveTexture==0) context->liveTexture=actorFindTextureByNamePrefix(work,work->resource->textures->entries);
    if(id==0) {
        if(context->liveTexture!=0) *context->liveTexture=*work->resource->textures->entries;
        return 0;
    }
    if(context->liveTexture!=0) {
        context->replacementTexture=actorFindResourceTextureByIndex(work,id);
        if(context->replacementTexture!=0) *context->liveTexture=*context->replacementTexture;
    }
    return 0;
}

s32 scptCmdSetActorRestoreTexture(Work *work,Command *command)
{
    Context *context=work->scriptContext; Texture *texture;
    context->restoreTextureIndex=(s16)command->param0.u;
    if(context->savedTexture.name==0) {
        texture=actorFindTextureByNamePrefix(work,work->resource->textures->entries);
        if(texture!=0) context->savedTexture=*texture;
    }
    return 0;
}

s32 scptCmdDisableActorShadow(Work *work) { work->scriptContext->flags&=~0x80; return 0; }
s32 scptCmdEnableActorShadow(Work *work,Command *command) { Context *context=work->scriptContext; context->flags|=0x80; context->shadowParameter=command->param0.f; return 0; }

s32 scptCmdEndActorControl(Work *work)
{
    Context *context=work->scriptContext; Work *actor=context->actor;
    if(actor==0) return 0;
    actorDetachFromTargetNode(actor);
    context->bluePartReplacement.enabled=0; context->greenPartReplacement.enabled=0; context->redPartReplacement.enabled=0;
    if(work->resource->textures!=0) {
        if(context->restoreTextureIndex==-1) {
            if(context->liveTexture!=0) *context->liveTexture=*work->resource->textures->entries;
        } else if(context->liveTexture!=0) *context->liveTexture=work->resource->textures->entries[context->restoreTextureIndex];
        else {
            context->liveTexture=actorFindTextureByNamePrefix(work,work->resource->textures->entries);
            if(context->liveTexture!=0) *context->liveTexture=work->resource->textures->entries[context->restoreTextureIndex];
        }
    }
    if(context->flags&4) {
        if(actor->position.x==work->position.x && actor->position.y==work->position.y && actor->position.z==work->position.z) {
            switch(context->unk1C) {
            case 2: break;
            case 0:
                memset(&actor->rotationStep,0,12); memset(&actor->velocity,0,12);
                actor->rotation.x=(s16)actor->rotation.x;
                actor->rotation.y=(s16)actor->rotation.y;
                actor->rotation.z=(s16)actor->rotation.z;
                actor->targetRotation.x=(s16)context->initialRotation.x;
                actor->targetRotation.y=(s16)context->initialRotation.y;
                actor->targetRotation.z=(s16)context->initialRotation.z;
                { s32 turn=calcAngleTurnSteps(&actor->rotation,&actor->targetRotation); scptComputeActorTurnSteps(actor,turn); }
                context->savedMotionSpeed=actor->motionSpeed; actor->motionSpeed*=0.5f; context->unk1C=1;
                /* fall through */
            case 1:
                if(lbl_80347518==0) {
                    if(scptStepActorTurn(actor,context->savedMotionSpeed)!=0) context->unk1C=2;
                } else { work->rotation.x=context->initialRotation.x; work->rotation.y=context->initialRotation.y; work->rotation.z=context->initialRotation.z; context->unk1C=2; }
                break;
            default: break;
            }
        }
    } else context->unk1C=2;
    if(context->redTaggedNode!=0) {
        switch(actor->commandPhase) {
        case 2: break;
        case 0: actor->commandPhase=1;
            /* fall through */
        case 1:
            if(lbl_80347518==0) {
                if(scptRestoreActorPartRotationAxis(work,0)!=0 && scptRestoreActorPartRotationAxis(work,1)!=0) return 1;
                if(scptRestoreActorPartRotationAxis(work,0)!=0) return 1;
                if(scptRestoreActorPartRotationAxis(work,1)!=0) return 1;
            } else if(context->redTaggedNode!=0 && context->redTaggedNode->child!=0) {
                Part *part=context->redTaggedNode->child;
                part->rotation.x-=context->partRotationOffsets.x;
                part->rotation.y-=context->partRotationOffsets.y;
                part->rotation.z-=context->partRotationOffsets.z;
            }
            actor->commandPhase=2;
            break;
        default: break;
        }
    } else actor->commandPhase=2;
    if(context->unk1C!=2 || actor->commandPhase!=2) return 1;
    COPY_VEC(work->position,actor->position); work->rotation.x=actor->rotation.x; work->rotation.y=actor->rotation.y; work->rotation.z=actor->rotation.z; COPY_VEC(work->scale,actor->scale);
    work->previousMotion=actor->motion; work->previousMotionFrame=actor->motionFrame;
    if(!(context->flags&8)) {
        if(actor->collider==0) { colliderListInsert(work->collider); actor->collider=work->collider; }
        work->visibilityOffset=0.0f;
    } else { colliderListRemove(work->collider); actor->collider=0; work->visibilityOffset=-1.0f; }
    if(context->flags&2) {
        if(actor->ground!=0) { memFreeField(actor->ground); actor->ground=0; }
        context->flags&=~2;
    }
    /* [V] Re-read the actor pointer after the cleanup callback. */
    if(context->cleanup!=0) context->cleanup(context->task,actor);
    if(context->actor!=0) { memFreeField(context->actor); context->actor=0; }
    memZeroFill(context->commands,0xBC); context->flags&=~4; work->scriptControlActive=0;
    if(lbl_80347450==work) lbl_80347408=0;
    return 0;
}

s32 scptCmdBeginActorControl(Work *work)
{
    Work *actor; Context *context=work->scriptContext;
    if(context->actor==0) {
        if(lbl_80347450==work) { context->flags&=~0x100; lbl_80347408=1; cameraTryExitFirstPerson(); }
        context->actor=memCallocField(1,0x270); actor=context->actor;
        if(actor!=0) {
            memCopy(actor,work,0x270); actor->previousMotion=0; actor->commandPhase=0; context->flags&=~4;
            if(actor->ground==0) { actor->ground=collisionContactCreate(65535,65535,4); context->flags|=2; }
            COPY_VEC(context->initialPosition,work->position); COPY_VEC(context->initialTargetPosition,work->targetPosition);
            if(context->flags&8) { actor->collider=0; actor->visibilityOffset=-1.0f; }
            memset(&context->partRotationPhases,0,12); memset(&context->partRotationOffsets,0,12);
            context->initialRotation.x=work->rotation.x; context->initialRotation.y=work->rotation.y; context->initialRotation.z=work->rotation.z;
            if(context->defaultMotionIndex!=-1) actor->defaultMotionIndex=context->defaultMotionIndex; else actor->defaultMotionIndex=0;
            actor->secondaryMotion=0; work->scriptControlActive=1; context->pendingCommands=0;
        }
    }
    return 0;
}

/* [V] The complete reference is li r3,0; blr. */
s32 scptTskDefaultUpdate(void) { return 0; }

void scptTskStepVisibility(Work *work)
{
    s32 state; Context *context=work->scriptContext; Work *actor;
    if(!(context->flags&0x10)) return;
    state=context->visibilityState; actor=context->actor;
    if((s16)state==0) return;
    switch(state) {
    case 0:
        if(actor!=0) actor->visibilityOffset=0.0f; else work->visibilityOffset=0.0f;
        context->visibilityState=4; break;
    case 2:
        if(actor!=0) {
            if(actor->visibilityOffset> -1.0f) actor->visibilityOffset-=0.04f; else context->visibilityState=3;
        } else {
            if(work->visibilityOffset> -1.0f) work->visibilityOffset-=0.04f; else context->visibilityState=3;
        }
        break;
    case 1:
        if(actor!=0) {
            if(actor->visibilityOffset<0.0f) actor->visibilityOffset+=0.04f; else context->visibilityState=0;
        } else {
            if(work->visibilityOffset<0.0f) work->visibilityOffset+=0.04f; else context->visibilityState=0;
        }
        break;
    case 3:
        if(actor!=0) actor->visibilityOffset=-1.0f; else work->visibilityOffset=-1.0f;
        context->visibilityState=4; break;
    case 4: break;
    }
}

void scptTskResolveVisibilityEvents(Work *work)
{
    Context *context=work->scriptContext; s32 orderCursor=65535,subtype4Misses,subtype0Misses,subtype1Misses,rangeResult;
    Record *record; struct { Key key; u32 unused; } subtype0Search,subtype4Search,subtype1Search;
    subtype1Misses=0; subtype0Misses=0; subtype4Misses=0;
    subtype4Search.key.kind=subtype0Search.key.kind=subtype1Search.key.kind=7;
    subtype4Search.key.key=subtype0Search.key.key=subtype1Search.key.key=context->visibilityKey;
    subtype4Search.key.packedOrder=0x40000; subtype0Search.key.packedOrder=0; subtype1Search.key.packedOrder=0x10000;
    do {
        record=scptEventFindLowestOrderMatchUpTo(scptTskMatchVisibilityEventKey,&subtype4Search.key,orderCursor);
        if(record!=0) {
            rangeResult=fldVisibilityTestThreshold(context->visibilitySide,context->visibilityDigit,record->command->param0.u);
            { s32 state=1; if(rangeResult==1) state=2; context->visibilityState=state; } orderCursor=(u16)record->packedOrder-1;
        } else subtype4Misses++;
        record=scptEventFindLowestOrderMatchUpTo(scptTskMatchVisibilityEventKey,&subtype0Search.key,orderCursor);
        if(record!=0) {
            rangeResult=fldVisibilityTestThreshold(context->visibilitySide,context->visibilityDigit,record->command->param0.u);
            { s32 state=1; if(rangeResult==1) state=2; context->visibilityState=state; } orderCursor=(u16)record->packedOrder-1;
        } else subtype0Misses++;
        record=scptEventFindLowestOrderMatchUpTo(scptTskMatchVisibilityEventKey,&subtype1Search.key,orderCursor);
        if(record!=0) {
            rangeResult=fldVisibilityTestThreshold(context->visibilitySide,context->visibilityDigit,record->command->param0.u);
            { s32 state=2; if(rangeResult==1) state=1; context->visibilityState=state; } orderCursor=(u16)record->packedOrder-1;
        } else subtype1Misses++;
    } while(subtype4Misses==0 || subtype0Misses==0 || subtype1Misses==0);
}

#pragma dont_inline off
static inline f64 scptActorSquareRoot(f64 magnitude)
{
    f64 result=0.0;
    if(magnitude>result) {
        f64 estimate=__frsqrte(magnitude);
        estimate=(0.5*estimate)*__fnmsub(magnitude,estimate*estimate,3.0);
        estimate=(0.5*estimate)*__fnmsub(magnitude,estimate*estimate,3.0);
        estimate=(0.5*estimate)*__fnmsub(magnitude,estimate*estimate,3.0);
        estimate=(0.5*estimate)*__fnmsub(magnitude,estimate*estimate,3.0);
        result=magnitude*estimate; return result;
    } else if(result==magnitude) return result;
    else if(magnitude!=result) return __float_nan[0];
    else return __float_huge[0];
}

static inline s32 scptActorIsShipBattleScene(void)
{
    s32 result=0;
    if(lbl_80311AC0.sceneId>=500 && lbl_80311AC0.sceneId<600) result=1;
    return result;
}

s32 scptTskUpdateActor(Work *work)
{
    Context *context; Work *actor; Record *record; Command *command;
    s32 type=47; u32 cursor,count,id; s32 hadNoActor=0,inShipBattleScene;
    if(work==0) return 0;
    if(work->scriptContext==0) return 0;
    attachWorkToTargetNode(work); context=work->scriptContext; actor=context->actor;
    if(actor!=0) {
        if(!(context->flags&0x10)) actor->visibilityOffset=work->visibilityOffset;
        if(lbl_80347450==work) {
            if(lbl_80310B3C.cameraFlags&2) {
                f32 x=lbl_80311970.position.x-context->actor->position.x;
                f32 z=lbl_80311970.position.z-context->actor->position.z;
                f32 distance=scptActorSquareRoot(x*x+z*z);
                if(distance<=14.0f) { context->visibilityState=4; context->actor->visibilityOffset=-1.0f; }
                else if(!(context->flags&0x100) && !(context->flags&8)) { context->visibilityState=4; context->actor->visibilityOffset=0.0f; }
            } else if(!(context->flags&0x100) && !(context->flags&8)) { context->visibilityState=4; context->actor->visibilityOffset=0.0f; }
        }
        context->actor->unk184=0; context->actor->unk2C=work->unk2C;
        scptTskDrawActor(context->actor,context);
        context->callbacks[1](work,context->actor);
    } else hadNoActor=1;
    inShipBattleScene=scptActorIsShipBattleScene();
    if(!(((u32)inShipBattleScene!=0)&0xFFFFu) || work->unk26C==0) {
        id=lbl_80347450==work?65535:work->id;
        count=0; cursor=0;
        for(;;) {
            record=scptEventFindRecordAtOrAfterOrder(6,id,cursor);
            if(record==0) { if(count!=0) cursor=1; break; }
            command=record->command; count++; cursor=(u16)record->packedOrder+1;
            if(command==0) continue;
            type=record->packedOrder>>16;
            if(type>=47 || type==2) continue;
            if(context->commands[type]!=0 && type!=14) {
                context->commands[type]->status=2;
                scptTskDestructForActor(context->commands[type]->scriptRecord,work);
            }
            context->commands[type]=command;
            if(lbl_802B4118[type].continueDispatch==0) { cursor=1; break; }
        }
        if(cursor!=0) {
            cursor=0;
            for(;;) {
                u32 code;
                record=scptEventFindRecordAtOrAfterOrder(6,id,cursor);
                if(record==0) { context->pendingCommands=0; break; }
                code=record->packedOrder>>16;
                if(code==13 && context->pendingCommands!=0) { context->pendingCommands=0; break; }
                command=record->command; cursor=(u16)record->packedOrder+1;
                if(context->actor!=0 && command!=0) {
                    type=code;
                    if(type!=2) {
                        command->status=1; context->actor->commandPhase=command->phase;
                        context->unk1A=(s16)command->unkC; context->unk1C=(u16)command->unk10;
                        if(context->callbacks[type]!=0) {
                            if(context->callbacks[type](work,command)==0) {
                                if(context->actor!=0) context->actor->commandPhase=0;
                                if(context->pendingCommands>0) --context->pendingCommands;
                                context->commands[type]=0; command->status=2;
                                scptTskDestructForActor(command->scriptRecord,work);
                            } else {
                                ++context->pendingCommands;
                                if(context->actor!=0) {
                                    command->phase=context->actor->commandPhase;
                                    command->unkC=context->unk1A; command->unk10=context->unk1C;
                                }
                            }
                        }
                        if(lbl_802B4118[type].continueDispatch==0) { context->pendingCommands=0; break; }
                    } else command->status=2;
                } else if(code==2) {
                    context->callbacks[2](work,command);
                    command->status=2; context->commands[2]=0;
                    scptTskDestructForActor(command->scriptRecord,work); scptTskDrawActor(context->actor,context);
                } else if(code==13) command->status=2;
            }
            memZeroFill(context->commands,0xBC);
        }
    }
    inShipBattleScene=scptActorIsShipBattleScene();
    if(!(((u32)inShipBattleScene!=0)&0xFFFFu)) {
        if((context->flags&0x40) && lbl_80347450!=work) scptTskResolveVisibilityEvents(work);
        scptTskStepVisibility(work);
    }
    if(type==13 && hadNoActor==0) return 1;
    if(context->actor==0) return 0;
    return 1;
}
#pragma dont_inline on

void scptTskSetActorCallback(Work *work,s32 type,Callback callback)
{
    Context *context=work->scriptContext;
    if(callback==0) { context->callbacks[type]=lbl_802B4118[type].callback; return; }
    if(context==0) return;
    if(type==13) { context->cleanup=(scptActorCleanup)callback; return; }
    if(type==2 || type>=47) return;
    context->callbacks[type]=callback;
}

void scptTskReleaseActor(Work *work)
{
    Context *context=work->scriptContext; Work *actor; Texture *texture; s16 index;
    if(context==0) return;
    actor=context->actor; actorDetachFromTargetNode(work);
    if(context->redTaggedNode!=0 && context->redTaggedNode->child!=0) {
        context->redTaggedNode->child->rotation.x=context->initialPartRotation.x;
        context->redTaggedNode->child->rotation.y=context->initialPartRotation.y;
        context->redTaggedNode->child->rotation.z=context->initialPartRotation.z;
    }
    context->partRotationPhases.z=0; context->partRotationPhases.y=0; context->partRotationPhases.x=0;
    context->bluePartReplacement.enabled=0; context->greenPartReplacement.enabled=0; context->redPartReplacement.enabled=0;
    if(context->savedTexture.name!=0 && context->liveTexture!=0) {
        texture=actorFindTextureByNamePrefix(work,context->liveTexture); *texture=context->savedTexture;
    }
    if(context->cleanup!=0 && actor!=0) context->cleanup(context->task,actor);
    if(context->actor!=0) { memFreeField(context->actor); context->actor=0; }
    if(work->scriptContext!=0 && work->resource!=0 && work->resource->textures!=0) texListRelease(work->resource->textures,0);
    if(work->scriptContext!=0) { memFreeField(work->scriptContext); work->scriptContext=0; }
    scptReleaseActorCommandRecords(work->id); index=scptFindEnteredActorSlot(work->id);
    if(index!=-1) lbl_8030CEA0.actors[index].present=0;
    work->scriptControlActive=0;
}

s32 scptTskInit(UnkTask *task)
{
    Work *work=task->unk24; Context *context; s32 i; u16 id;
    if(work->scriptContext!=0) debugPrintf(scptActorInitTwiceMessage,work->id,work->resource->name);
    if(work->scriptContext==0) {
        work->scriptContext=memCallocField(1,0x320);
        if(work->scriptContext==0) return 0;
    }
    context=work->scriptContext; context->task=task;
    for(i=0;i<47;i++) { Callback callback=lbl_802B4118[i].callback; context->callbacks[i]=callback; }
    context->cleanup=0; context->actor=0; context->motion=0; context->defaultMotionIndex=-1;
    context->flags&=~0x100; context->flags&=~8; context->flags&=~2; context->flags&=~0x80;
    context->attachmentState=0; context->attachmentFlags=0; context->attachmentTargetId=0;
    if(work->resource!=0) {
        if((work->id>=3000 && work->id<=3999) || (work->id>=50100 && work->id<=50999) || strcmp(scptShadowResourceName,work->resource->name)==0) {
            context->flags|=0x80; context->shadowParameter=1.0f;
        }
    }
    context->restoreTextureIndex=-1; context->replacementTexture=0; context->unk70=1; context->liveTexture=0; memset(&context->savedTexture,0,12);
    if(work->resource->textures!=0) texLoadTexList(work->resource->textures);
    if(work->ground!=0) { id=work->ground->objectId; if(id==65535) id=work->id; }
    else id=work->id;
    context->visibilitySide=fldVisibilityGetIdSide(id); context->visibilityKey=fldVisibilityGetIdKey(id); context->visibilityDigit=fldVisibilityGetIdDigit(id);
    context->visibilityState=0;
    if(fldVisibilityIsEncodedId(id)!=0) context->flags|=0x40; else context->flags&=~0x40;
    if(context->flags&0x40) { s32 initial=0; if(context->visibilitySide==1) initial=3; context->visibilityState=initial; }
    context->flags|=0x10;
    context->redTaggedNode=mldFindNodeBySpecularColor(mldGetChunkPayload(work->model),0xFF0000);
    context->greenTaggedNode=mldFindNodeBySpecularColor(mldGetChunkPayload(work->model),0xFF00);
    context->blueTaggedNode=mldFindNodeBySpecularColor(mldGetChunkPayload(work->model),0xFF);
    context->greenPartReplacement.enabled=0; context->bluePartReplacement.enabled=0; context->redPartReplacement.enabled=0;
    context->greenPartReplacement.textures=0; context->bluePartReplacement.textures=0; context->redPartReplacement.textures=0;
    context->pendingCommands=0; memZeroFill(context->commands,0xBC);
    if(context->redTaggedNode!=0 && context->redTaggedNode->child!=0) {
        context->initialPartRotation.x=context->redTaggedNode->child->rotation.x;
        context->initialPartRotation.y=context->redTaggedNode->child->rotation.y;
        context->initialPartRotation.z=context->redTaggedNode->child->rotation.z;
    }
    return 1;
}

Work *scptTskGetControlledActor(Work *work)
{
    Context *context=work->scriptContext;
    if(context!=0 && context->actor!=0) return context->actor;
    return work;
}

Work *taskGetWorkById(u32 id)
{
    UnkTask *task;
    if((u16)id==65535) return lbl_80347450;
    task=mldLookupTaskById((u16)id);
    if(task!=0 && task->unk24!=0) return task->unk24;
    return 0;
}

s32 scptTskHasControlledActor(Work *work) { Context *context=work->scriptContext; if(context!=0) return context->actor!=0; return 0; }

s32 scptTskConsumeActorTaskRequest(Work *work)
{
    Record *record; Command *command; s32 type;
    if(work!=0 && work->resource!=0) {
        record=scptEventFindLowestOrderRecord(9,(u16)work->resource->id);
        if(record!=0) {
            command=record->command; command->status=2; type=record->packedOrder>>16;
            if(type<3) scptTskDestruct(command->scriptRecord);
            return type;
        }
    }
    return 0;
}

s32 scptTskMatchVisibilityEventKey(Key *recordKey,Key *searchKey)
{
    if(recordKey->kind==searchKey->kind && recordKey->kind==7 && recordKey->key==searchKey->key && (recordKey->packedOrder&0xFFFF0000)==(searchKey->packedOrder&0xFFFF0000)) return 1;
    return 0;
}

void scptTskCaptureReplacementMatrices(Part *part)
{
    Context *context=scptReplacementDrawContext.context;
    if(context==0) return;
    if(context->blueTaggedNode!=0 && context->blueTaggedNode->child==part && context->bluePartReplacement.enabled!=0) fn_80291C44(&context->bluePartReplacement.matrix);
    if(scptReplacementDrawContext.context->greenTaggedNode!=0 && scptReplacementDrawContext.context->greenTaggedNode->child==part && context->greenPartReplacement.enabled!=0) fn_80291C44(&context->greenPartReplacement.matrix);
    if(scptReplacementDrawContext.context->redTaggedNode!=0 && scptReplacementDrawContext.context->redTaggedNode->child==part && context->redPartReplacement.enabled!=0) fn_80291C44(&context->redPartReplacement.matrix);
}

void scptTskDrawActor(Work *work,Context *context)
{
    void *savedDrawContext;
    if(context->callbacks[0]!=0) { context->callbacks[0](work,0); return; }
    if(work==0) return;
    if((context->flags&0x80) && work->visibilityOffset>=-1.0f) fldActorDrawShadow(work);
    if(context->redPartReplacement.enabled!=0 || context->bluePartReplacement.enabled!=0 || context->greenPartReplacement.enabled!=0) {
        if(!(work->visibilityOffset> -1.0f)) return;
        savedDrawContext=lbl_80347444; scptReplacementDrawContext.context=context; lbl_80347444=0;
        if(context->redPartReplacement.enabled!=0 && context->redTaggedNode!=0) context->redTaggedNode->child->evalFlags|=8;
        if(context->bluePartReplacement.enabled!=0 && context->blueTaggedNode!=0) context->blueTaggedNode->child->evalFlags|=8;
        if(context->greenPartReplacement.enabled!=0 && context->greenTaggedNode!=0) context->greenTaggedNode->child->evalFlags|=8;
        modelRegisterNodeCallback(scptTskCaptureReplacementMatrices); fldActorDrawWithPlayerPause(work); modelRemoveNodeCallback(scptTskCaptureReplacementMatrices);
        if(context->redPartReplacement.enabled!=0 && context->redTaggedNode!=0) context->redTaggedNode->child->evalFlags^=8;
        if(context->bluePartReplacement.enabled!=0 && context->blueTaggedNode!=0) context->blueTaggedNode->child->evalFlags^=8;
        if(context->greenPartReplacement.enabled!=0 && context->greenTaggedNode!=0) context->greenTaggedNode->child->evalFlags^=8;
        actorPushDrawState(work); njPushMatrixEx(); fn_80286EE8(); fn_8028B498();
        if(context->redPartReplacement.enabled!=0) {
            fn_80299040(context->redPartReplacement.textures); njSetMatrix(0,&context->redPartReplacement.matrix); modelDrawByMode(work->modelId,context->redPartReplacement.modelId);
        }
        if(context->bluePartReplacement.enabled!=0) {
            fn_80299040(context->bluePartReplacement.textures); njSetMatrix(0,&context->bluePartReplacement.matrix); modelDrawByMode(work->modelId,context->bluePartReplacement.modelId);
        }
        if(context->greenPartReplacement.enabled!=0) {
            fn_80299040(context->greenPartReplacement.textures); njSetMatrix(0,&context->greenPartReplacement.matrix); modelDrawByMode(work->modelId,context->greenPartReplacement.modelId);
        }
        njPopMatrixEx(); drawStatePop(0); lbl_80347444=savedDrawContext; scptReplacementDrawContext.context=0;
    } else {
        savedDrawContext=lbl_80347444; lbl_80347444=0; fldActorDrawWithPlayerPause(work); lbl_80347444=savedDrawContext;
    }
}

void scptTskDetachActor(Work *work)
{
    Context *context=work->scriptContext;
    if(context!=0 && (context->attachmentState==1 || context->attachmentState==3)) {
        context->attachmentState=2; attachWorkToTargetNode(work); context->attachmentState=0; work->attachmentMode=0;
    }
}

__declspec(section ".sdata2") const char scptShadowResourceName[4]="man";
