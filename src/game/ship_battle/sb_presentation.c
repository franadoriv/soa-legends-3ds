#include "game/ship_battle/sb_presentation.h"

typedef sbShipSoundState sbShipSound;
typedef sbEffectTaskWork sbPresentationTaskWork;
typedef sbAttachedEffect sbAttachedEffectState;
typedef sbPresentationRecord sbPresentationEntry;
typedef sbActorWeaponEffect Effect;
typedef sbShipActorControl Control;
typedef sbActorVector Vec;
typedef sbActorAngles Angles;
typedef sbActorMatrix Matrix;
typedef struct sbWeaponEffectTriggerView { s32 active; u8 unk4[0x50]; } sbWeaponEffectTriggerView;

extern void *memset(void *,s32,u32),*memcpy(void *,const void *,u32);
extern char *strcpy(char *,const char *);
extern u32 sbPlaySoundSequence(s32,s32,s32,s32),sbPlayLoadedBankSequence(s32,s32),sbStartCachedStream(s32);
extern void sbStopSound(u32),sndAttachPositionalHandle(u32,s32,s32,UnkTask *,f32,f32,f32,f32);
extern void sbQueueRumblePattern(s32,s32),setFirstErrorMessage(const char *,s32),fn_801575C4(s32),fn_801575C0(s32);
extern u32 sbAllocateEffectIdRange(void);
extern UnkTask *mldLookupTaskById(s32),*effCopyTask(u16,u16);
extern void effDestroyCopiedTaskById(u16),scptRequestTaskOn(u32),scptRequestTaskOff(u32),fn_80155A8C(void *);
extern void njCalcPoint(Matrix *,Vec *,Vec *),njSetMatrix(Matrix *,Matrix *),njUnitTransPortion(Matrix *);
extern void sbVectorToFacingAngles(Angles *,Vec *);
extern void sbActivateWeaponImpactTrigger(void *,Vec *,Angles *,Vec *),sbResetWeaponImpactTrigger(void *),sbUpdateWeaponImpactTrigger(void *),sbFreeWeaponImpactTrigger(void *);
extern void *sbCreateWeaponImpactTrigger(void);
extern void sbBindWeaponImpactTrigger(void *,void *,s32,s32,s32,Control *,UnkTask *);
extern void mldUnloadGroupByName(char *);
extern u32 mldRequestGroupLoad(char *,s32);
extern void *mldTakeLoadedGroup(u32);
extern sbShipActorRoot *lbl_80346FC8[2];

extern const char sbCommandSoundIndexError[28],sbCommandEffectIndexError[28],sbStatePresentationIndexError[20],sbPresentationEffectPathPrefix[11];

sbShipSoundParameterRow sbShipSoundParameters[30]={
    {0,800,-1,2,0},{0,800,-1,2,0},{0,800,-1,2,20},{-127,0,0,0,0},{-127,0,0,0,0},
    {10,800,-1,2,0},{-127,0,0,0,0},{10,1800,-1,2,0},{-127,0,0,0,0},{-127,0,0,0,0},
    {0,1800,-1,1,0},{0,1800,-1,1,0},{0,1200,-1,0,0},{0,1800,-1,0,0},{0,2000,-1,0,0},
    {0,2000,-1,0,0},{10,2400,1,0,0},{0,2400,1,0,0},{0,2400,1,0,0},{0,3200,1,0,0},
    {10,3200,1,0,0},{0,3200,1,0,0},{0,3200,1,0,0},{0,3200,-1,0,0},{0,3200,-1,0,0},
    {0,3200,-1,0,0},{0,2400,0,0,0},{0,2000,0,0,0},{-127,0,0,0,0},{-127,0,0,0,0}
};

/* [V] Numeric resource/control records, decoded by their accessed field widths. */
sbPresentationEntry sbEmptyPresentationRecord={0,0,-1,-1,2,0,0,-1,0,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord10000={10000,0,-1,-1,2,6,1,0,10,5300,255,10,0,{0}};
sbPresentationEntry sbPresentationRecord10100={10100,0,-1,-1,2,6,1,0,10,5300,255,11,0,{0}};
sbPresentationEntry sbPresentationRecord10200={10200,0,-1,-1,2,6,1,0,10,5300,255,12,0,{0}};
sbPresentationEntry sbPresentationRecord10300={10300,0,-1,-1,2,6,1,1,10,5300,255,13,0,{0}};
sbPresentationEntry sbPresentationRecord10400={10400,0,-1,-1,2,6,1,1,10,5300,255,14,0,{0}};
sbPresentationEntry sbPresentationRecord10500={10500,0,-1,-1,2,6,1,1,10,5300,255,15,0,{0}};
sbPresentationEntry sbPresentationRecord10600={10600,0,-1,-1,2,4,1,2,10,5300,255,16,10,{0}};
sbPresentationEntry sbPresentationRecord10700={10700,0,-1,-1,2,4,1,2,10,5300,255,17,25,{0}};
sbPresentationEntry sbPresentationRecord10800={10800,0,-1,-1,2,4,1,2,10,5300,255,18,26,{0}};
sbPresentationEntry sbPresentationRecord11000={11000,0,-1,-1,2,0,0,10,30,5300,255,19,0,{0}};
sbPresentationEntry sbPresentationRecord11100={11100,0,-1,-1,2,0,0,11,10,5300,255,20,0,{0}};
sbPresentationEntry sbPresentationRecord11200={11200,0,-1,-1,2,0,0,23,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord11300={11300,0,-1,-1,2,0,0,23,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord11400={11400,0,-1,-1,2,0,0,23,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord11500={11500,0,-1,-1,2,0,0,23,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord11600={11600,0,-1,-1,2,0,0,23,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord11700={11700,0,-1,-1,2,0,0,23,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord11800={11800,0,-1,-1,2,0,0,25,10,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord17100={17100,0,-1,-1,2,0,0,-1,0,5300,255,10,0,{0}};
sbPresentationEntry sbPresentationRecord30000={30000,0,-1,-1,2,4,1,5,-15,4300,255,28,0,{0}};
sbPresentationEntry sbPresentationRecord30100={30100,0,-1,-1,2,4,1,5,-15,4300,255,29,0,{0}};
sbPresentationEntry sbPresentationRecord30200={30200,0,-1,-1,2,4,1,5,-15,4300,255,30,0,{0}};
sbPresentationEntry sbPresentationRecord30300={30300,0,-1,-1,2,4,1,5,-15,4300,255,31,0,{0}};
sbPresentationEntry sbPresentationRecord30400={30400,0,-1,-1,2,4,1,5,-15,4300,255,32,0,{0}};
sbPresentationEntry sbPresentationRecord30500={30500,0,-1,-1,2,4,1,7,-15,4300,255,33,0,{0}};
sbPresentationEntry sbPresentationRecord30600={30600,1,0,-1,2,0,0,-1,-15,5300,255,34,0,{0}};
sbPresentationEntry sbPresentationRecord30700={30700,1,1,-1,2,0,0,-1,-15,5300,255,35,0,{0}};
sbPresentationEntry sbPresentationRecord30800={30800,1,2,-1,2,0,0,-1,-15,5300,255,36,0,{0}};
sbPresentationEntry sbPresentationRecord30900={30900,1,3,-1,2,0,0,-1,-15,5300,255,37,0,{0}};
sbPresentationEntry sbPresentationRecord31000={31000,1,4,-1,2,0,0,-1,-15,5300,255,38,0,{0}};
sbPresentationEntry sbPresentationRecord31100={31100,1,5,-1,2,0,0,-1,-15,5300,255,39,0,{0}};
sbPresentationEntry sbPresentationRecord31200={31200,1,6,-1,2,0,0,-1,-15,5300,255,40,0,{0}};
sbPresentationEntry sbPresentationRecord31300={31300,1,7,-1,2,0,0,-1,-15,5300,255,41,0,{0}};
sbPresentationEntry sbPresentationRecord31400={31400,1,8,-1,2,0,0,-1,-15,5300,255,42,0,{0}};
sbPresentationEntry sbPresentationRecord31500={31500,1,9,-1,2,0,0,-1,-15,5300,255,43,0,{0}};
sbPresentationEntry sbPresentationRecord31600={31600,1,10,-1,2,0,0,-1,-15,5300,255,44,0,{0}};
sbPresentationEntry sbPresentationRecord31700={31700,1,11,-1,2,0,0,-1,-15,5300,255,45,0,{0}};
sbPresentationEntry sbPresentationRecord31800={31800,1,12,-1,2,0,0,-1,-15,5300,255,46,0,{0}};
sbPresentationEntry sbPresentationRecord31900={31900,1,13,-1,2,0,0,-1,-15,5300,255,47,0,{0}};
sbPresentationEntry sbPresentationRecord32000={32000,1,14,-1,2,0,0,-1,-15,5300,255,48,0,{0}};
sbPresentationEntry sbPresentationRecord32100={32100,1,15,-1,2,0,0,-1,-15,5300,255,49,0,{0}};
sbPresentationEntry sbPresentationRecord32200={32200,1,16,-1,2,0,0,-1,-15,5300,255,50,0,{0}};
sbPresentationEntry sbPresentationRecord32300={32300,1,17,-1,2,0,0,-1,-15,5300,255,51,0,{0}};
sbPresentationEntry sbPresentationRecord32400={32400,1,18,-1,2,0,0,-1,-15,5300,255,52,0,{0}};
sbPresentationEntry sbPresentationRecord32500={32500,1,19,-1,2,0,0,-1,-15,5300,255,0,15,{0}};
sbPresentationEntry sbPresentationRecord32600={32600,1,20,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord32700={32700,1,21,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord32800={32800,1,22,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord32900={32900,1,-1,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33000={33000,1,-1,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33100={33100,1,23,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33200={33200,1,24,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33300={33300,1,25,-1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33400={33400,1,-1,0,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33500={33500,1,-1,1,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33600={33600,1,-1,2,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33700={33700,1,-1,3,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33800={33800,1,-1,4,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord33900={33900,1,-1,5,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34000={34000,1,-1,6,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34100={34100,1,-1,7,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34200={34200,1,-1,8,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34300={34300,1,-1,9,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34400={34400,1,-1,10,2,0,0,-1,-15,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34800={34800,0,-1,-1,2,0,0,12,50,2000,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord34900={34900,0,-1,-1,2,0,0,12,50,2000,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord35000={35000,0,-1,-1,2,0,0,12,50,2000,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord35100={35100,0,-1,0,2,0,0,13,0,5000,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord35400={35400,0,-1,0,2,0,0,13,0,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord35500={35500,0,-1,0,2,0,0,13,0,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord35600={35600,0,-1,0,2,0,0,13,0,5300,255,0,0,{0}};
sbPresentationEntry sbPresentationRecord35700={35700,0,-1,0,2,0,0,13,0,5300,255,0,0,{0}};

sbPresentationEntry *sbPresentationRecordsById[270]={
    &sbPresentationRecord10000,&sbPresentationRecord10100,&sbPresentationRecord10200,&sbPresentationRecord10300,&sbPresentationRecord10400,&sbPresentationRecord10500,&sbPresentationRecord10600,&sbPresentationRecord10700,&sbPresentationRecord10800,0,
    &sbPresentationRecord11000,&sbPresentationRecord11100,&sbPresentationRecord11200,&sbPresentationRecord11300,&sbPresentationRecord11400,&sbPresentationRecord11500,&sbPresentationRecord11600,&sbPresentationRecord11700,&sbPresentationRecord11800,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    &sbPresentationRecord17100,
    0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
    &sbPresentationRecord30000,&sbPresentationRecord30100,&sbPresentationRecord30200,&sbPresentationRecord30300,&sbPresentationRecord30400,&sbPresentationRecord30500,
    &sbPresentationRecord30600,&sbPresentationRecord30700,&sbPresentationRecord30800,&sbPresentationRecord30900,&sbPresentationRecord31000,&sbPresentationRecord31100,&sbPresentationRecord31200,&sbPresentationRecord31300,&sbPresentationRecord31400,&sbPresentationRecord31500,&sbPresentationRecord31600,&sbPresentationRecord31700,&sbPresentationRecord31800,&sbPresentationRecord31900,&sbPresentationRecord32000,&sbPresentationRecord32100,&sbPresentationRecord32200,&sbPresentationRecord32300,&sbPresentationRecord32400,&sbPresentationRecord32500,&sbPresentationRecord32600,&sbPresentationRecord32700,&sbPresentationRecord32800,&sbPresentationRecord32900,&sbPresentationRecord33000,&sbPresentationRecord33100,&sbPresentationRecord33200,&sbPresentationRecord33300,&sbPresentationRecord33400,&sbPresentationRecord33500,&sbPresentationRecord33600,&sbPresentationRecord33700,&sbPresentationRecord33800,&sbPresentationRecord33900,&sbPresentationRecord34000,&sbPresentationRecord34100,&sbPresentationRecord34200,&sbPresentationRecord34300,&sbPresentationRecord34400,
    0,0,0,&sbPresentationRecord34800,&sbPresentationRecord34900,&sbPresentationRecord35000,&sbPresentationRecord35100,0,0,&sbPresentationRecord35400,&sbPresentationRecord35500,&sbPresentationRecord35600,&sbPresentationRecord35700
};
sbPresentationEntry *sbStatePresentationRecords[28]={&sbEmptyPresentationRecord,&sbEmptyPresentationRecord,&sbPresentationRecord11000,&sbPresentationRecord11100,&sbPresentationRecord11200,&sbPresentationRecord11700,&sbPresentationRecord11800,&sbPresentationRecord32500,&sbPresentationRecord32600,&sbPresentationRecord32700,&sbPresentationRecord32800,&sbPresentationRecord33100,&sbPresentationRecord33200,&sbPresentationRecord33300,&sbPresentationRecord33400,&sbPresentationRecord33500,&sbPresentationRecord33500,&sbPresentationRecord33700,&sbPresentationRecord33800,&sbPresentationRecord33900,&sbPresentationRecord34000,&sbPresentationRecord34100,&sbPresentationRecord34200,&sbPresentationRecord34300,&sbPresentationRecord34400,&sbEmptyPresentationRecord,&sbPresentationRecord33600,&sbEmptyPresentationRecord};
sbPresentationEntry *sbStateVariantPresentationRecords[7]={&sbPresentationRecord11200,&sbPresentationRecord11300,&sbPresentationRecord11400,&sbPresentationRecord11500,&sbPresentationRecord11600,&sbEmptyPresentationRecord,&sbEmptyPresentationRecord};
sbPresentationEntry *sbCommandPresentationRecords[25]={&sbPresentationRecord30600,&sbPresentationRecord30700,&sbPresentationRecord30800,&sbPresentationRecord30900,&sbPresentationRecord31000,&sbPresentationRecord31100,&sbPresentationRecord31200,&sbPresentationRecord31300,&sbPresentationRecord31400,&sbPresentationRecord31500,&sbPresentationRecord31600,&sbPresentationRecord31700,&sbPresentationRecord31800,&sbPresentationRecord31900,&sbPresentationRecord32000,&sbPresentationRecord32100,&sbPresentationRecord32200,&sbPresentationRecord32300,&sbPresentationRecord32400,&sbPresentationRecord30600,&sbPresentationRecord31100,&sbPresentationRecord31400,&sbPresentationRecord31500,&sbPresentationRecord31900,&sbPresentationRecord32100};
sbEffectGroupLoadState sbPresentationEffectGroupLoad;
s8 sbPreviousPresentationSoundRequests[400];
s8 sbCurrentPresentationSoundRequests[400];

#define WORK(task) ((sbPresentationTaskWork *)(task)->unk24)
#pragma dont_inline on

/* NON_MATCHING: sbUpdatePendingShipSound - cached row/index lifetimes and signed scale-conversion call scheduling differ */
void sbUpdatePendingShipSound(sbShipSound *state)
{
    u32 handle; s32 index,volumeAdjustment,radiusScale; UnkTask *context;
    s32 volumeOffset,pan; f32 radius,zero=0.0f; sbShipSoundParameterRow *row;
    if (state->playbackMode==1 && state->restartPending!=0 && state->enabled!=0) {
        sbStopSound(state->soundHandle);
        index=state->sequenceIndex; context=state->ownerTask; radiusScale=state->radiusScale; volumeAdjustment=state->volumeOffset;
        handle=sbPlaySoundSequence(7,index,15,0);
        row=&sbShipSoundParameters[index];
        volumeOffset=row->values[0]+volumeAdjustment;
        pan=(s8)row->values[2];
        radius=(f32)radiusScale*(f32)row->values[1]/1000.0f;
        sndAttachPositionalHandle(handle,volumeOffset+28,pan,context,zero,zero,zero,radius);
        sbQueueRumblePattern(sbShipSoundParameters[index].values[3],sbShipSoundParameters[index].values[4]);
        state->soundHandle=handle; state->playing=1; state->restartPending=0;
    }
}
/* NON_MATCHING: sbSetShipSoundEnabled - cached row/index registers and scale-conversion argument scheduling differ */
u32 sbSetShipSoundEnabled(sbShipSound *state,s32 enabled,s32 index,s32 volumeAdjustment,s32 radiusScale)
{
    u32 handle=0; s32 volumeOffset,pan; UnkTask *context; f32 radius,zero=0.0f; sbShipSoundParameterRow *row;
    if (state->playbackMode==0) {
        if (enabled!=0) {
            if (state->playing==0) {
                context=state->ownerTask;
                handle=sbPlaySoundSequence(7,index,0,0);
                row=&sbShipSoundParameters[index];
                volumeOffset=row->values[0]+volumeAdjustment;
                pan=(s8)row->values[2];
                radius=(f32)radiusScale*(f32)row->values[1]/1000.0f;
                sndAttachPositionalHandle(handle,volumeOffset+28,pan,context,zero,zero,zero,radius);
                sbQueueRumblePattern(sbShipSoundParameters[index].values[3],sbShipSoundParameters[index].values[4]);
                state->playing=1; state->soundHandle=handle;
            }
        } else { state->playing=0; sbStopSound(state->soundHandle); }
    }
    if (state->playbackMode==1) {
        if (enabled!=0) {
            if (state->playing==0) { state->sequenceIndex=index; state->volumeOffset=volumeAdjustment; state->radiusScale=radiusScale; state->enabled=1; state->playing=0; }
        } else { state->sequenceIndex=0; state->volumeOffset=0; state->radiusScale=0; state->enabled=0; state->playing=0; sbStopSound(state->soundHandle); }
        state->restartPending=0;
    }
    return handle;
}
void sbInitShipSoundState(sbShipSound *state,s32 side,s32 playbackMode,UnkTask *context)
{
    memset(state,0,sizeof(*state)); state->side=side; state->playbackMode=playbackMode; state->ownerTask=context;
}
void sbInitShipImpactEffect(Effect *state)
{
    memset(state,0,sizeof(*state));
    state->muzzleCopyId=sbAllocateEffectIdRange(); state->launchCopyId=sbAllocateEffectIdRange();
    state->impactCopyId=sbAllocateEffectIdRange(); state->specialImpactCopyId=sbAllocateEffectIdRange(); state->impactTrigger=sbCreateWeaponImpactTrigger();
}
void sbTriggerShipImpactEffect(Effect *state,f32 x,f32 y,f32 z)
{
    if (state->ready!=0) {
        WORK(state->projectileTask)->position.x=x; WORK(state->projectileTask)->position.y=y; WORK(state->projectileTask)->position.z=z;
        WORK(state->projectileTask)->shotPending=1; WORK(state->projectileTask)->slotIndex=state->slotIndex;
        WORK(state->projectileTask)->positionOnly=1; WORK(state->projectileTask)->shotComplete=0;
        WORK(state->projectileTask)->shotMode=state->shotMode; WORK(state->projectileTask)->side=state->side;
        WORK(state->projectileTask)->launchEffectId=state->launchCopyId; WORK(state->projectileTask)->impactEffectId=state->impactCopyId;
        state->control->weapons[state->slotIndex].shotCount++;
    }
}
void sbConfigureShipImpactEffect(Effect *state,Control *control,s32 projectileTaskId)
{
    sbConfigureWeaponEffect(state,0,1,control,0,projectileTaskId,0,35100,30400,0,0,0);
}
void sbFreeWeaponEffectTrigger(Effect *state)
{
    if (state->impactTrigger!=0) { sbFreeWeaponImpactTrigger(state->impactTrigger); state->impactTrigger=0; }
}
/* NON_MATCHING: sbUpdateWeaponEffectTransform - automatic vector initializer pool references differ; instructions and complete control flow agree */
void sbUpdateWeaponEffectTransform(Effect *state,Matrix *matrix)
{
    Matrix scratch; Vec direction={0.0f,0.0f,0.1f},result={0.0f,0.0f,0.0f}; Angles angles;
    njCalcPoint(matrix,&state->localOffset,&state->worldPosition);
    if (state->muzzleTask!=0) {
        WORK(state->muzzleTask)->position.x=state->worldPosition.x; WORK(state->muzzleTask)->position.y=state->worldPosition.y; WORK(state->muzzleTask)->position.z=state->worldPosition.z;
        njSetMatrix(&scratch,matrix); njUnitTransPortion(&scratch); njCalcPoint(&scratch,&direction,&result);
        result.x=-result.x; result.y=-result.y; result.z=-result.z; sbVectorToFacingAngles(&angles,&result);
        WORK(state->muzzleTask)->angles.components[0]=angles.components[0]; WORK(state->muzzleTask)->angles.components[1]=angles.components[1]; WORK(state->muzzleTask)->angles.components[2]=angles.components[2];
    }
    if (((sbWeaponEffectTriggerView *)state->impactTrigger)->active!=0) sbUpdateWeaponImpactTrigger(state->impactTrigger);
}
void sbTriggerWeaponShot(Effect *state,Matrix *matrix,Vec *targetDirection,s32 specialImpact)
{
    Matrix scratch; Vec direction={0.0f,0.0f,0.1f},result={0.0f,0.0f,0.0f}; Angles angles;
    if (state->muzzleTask!=0) { scptRequestTaskOn(state->muzzleCopyId); state->unk40=180; }
    njCalcPoint(matrix,&state->localOffset,&state->worldPosition);
    if (state->ready!=0) {
        WORK(state->projectileTask)->position.x=state->worldPosition.x; WORK(state->projectileTask)->position.y=state->worldPosition.y; WORK(state->projectileTask)->position.z=state->worldPosition.z;
        njSetMatrix(&scratch,matrix); njUnitTransPortion(&scratch); njCalcPoint(&scratch,&direction,&result);
        result.x=-result.x; result.y=-result.y; result.z=-result.z; sbVectorToFacingAngles(&angles,&result);
        WORK(state->projectileTask)->angles.components[0]=angles.components[0]; WORK(state->projectileTask)->angles.components[1]=angles.components[1]; WORK(state->projectileTask)->angles.components[2]=angles.components[2];
        WORK(state->projectileTask)->shotPending=1; WORK(state->projectileTask)->slotIndex=state->slotIndex;
        WORK(state->projectileTask)->positionOnly=0; WORK(state->projectileTask)->shotComplete=0;
        WORK(state->projectileTask)->shotMode=state->shotMode; WORK(state->projectileTask)->side=state->side;
        WORK(state->projectileTask)->launchEffectId=state->launchCopyId;
        if (specialImpact!=0) { WORK(state->projectileTask)->impactEffectId=state->specialImpactCopyId; WORK(state->projectileTask)->specialImpact=1; }
        else { WORK(state->projectileTask)->impactEffectId=state->impactCopyId; WORK(state->projectileTask)->specialImpact=0; }
        sbActivateWeaponImpactTrigger(state->impactTrigger,&state->worldPosition,&angles,targetDirection);
        state->control->weapons[state->slotIndex].shotCount++;
    }
}
void sbResetWeaponShot(Effect *state)
{
    if (state->impactTrigger!=0) sbResetWeaponImpactTrigger(state->impactTrigger);
    if (state->projectileTask!=0) { WORK(state->projectileTask)->shotPending=0; WORK(state->projectileTask)->shotComplete=0; }
}
void sbConfigureWeaponEffect(Effect *state,u32 weaponId,s32 side,Control *control,s32 slotIndex,s32 projectileTaskId,s32 muzzleEffectId,s32 launchEffectId,s32 impactEffectId,s32 specialImpactEffectId,s32 shotMode,s32 unused)
{
    UnkTask *task;
    state->side=side; state->control=control; state->weaponId=weaponId; state->slotIndex=slotIndex; state->shotMode=shotMode;
    if (muzzleEffectId!=0) {
        if (mldLookupTaskById(muzzleEffectId)==0) { fn_801575C4(muzzleEffectId); state->muzzleTask=0; muzzleEffectId=10100; }
        if ((s32)state->muzzleEffectId!=muzzleEffectId) {
            if ((s32)state->muzzleEffectId!=0) effDestroyCopiedTaskById((u16)state->muzzleCopyId);
            state->muzzleEffectId=muzzleEffectId; state->muzzleTask=effCopyTask((u16)muzzleEffectId,(u16)state->muzzleCopyId);
        }
    }
    state->launchTask=0;
    if (launchEffectId!=0) {
        if (mldLookupTaskById(launchEffectId)==0) { fn_801575C4(launchEffectId); state->launchTask=0; }
        else if ((s32)state->launchEffectId!=launchEffectId) {
            if ((s32)state->launchEffectId!=0) effDestroyCopiedTaskById((u16)state->launchCopyId);
            state->launchEffectId=launchEffectId; state->launchTask=effCopyTask((u16)launchEffectId,(u16)state->launchCopyId);
        }
    }
    state->impactTask=0;
    if (impactEffectId!=0) {
        if (mldLookupTaskById(impactEffectId)==0) { fn_801575C4(impactEffectId); state->impactTask=0; }
        else if ((s32)state->impactEffectId!=impactEffectId) {
            if ((s32)state->impactEffectId!=0) effDestroyCopiedTaskById((u16)state->impactCopyId);
            state->impactEffectId=impactEffectId; state->impactTask=effCopyTask((u16)impactEffectId,(u16)state->impactCopyId);
        }
    }
    state->specialImpactTask=0;
    if (specialImpactEffectId!=0) {
        if (mldLookupTaskById(specialImpactEffectId)==0) { fn_801575C4(specialImpactEffectId); state->specialImpactTask=0; }
        else if ((s32)state->specialImpactEffectId!=specialImpactEffectId) {
            if ((s32)state->specialImpactEffectId!=0) effDestroyCopiedTaskById((u16)state->specialImpactCopyId);
            state->specialImpactEffectId=specialImpactEffectId; state->specialImpactTask=effCopyTask((u16)specialImpactEffectId,(u16)state->specialImpactCopyId);
        }
    }
    if (projectileTaskId!=0) {
        task=mldLookupTaskById(projectileTaskId);
        if (task==0) { fn_801575C4(projectileTaskId); state->projectileTask=0; state->localOffset.x=0.0f; state->localOffset.y=0.0f; state->localOffset.z=0.05f; }
        else {
            state->projectileTaskId=projectileTaskId; state->projectileTask=task; WORK(state->projectileTask)->control=control;
            if (WORK(state->projectileTask)->effectBound!=0) fn_801575C0(projectileTaskId);
            WORK(state->projectileTask)->effectBound=1;
        }
    }
    if (slotIndex<2) { if (state->launchTask!=0 && state->impactTask!=0 && state->projectileTask!=0) state->ready=1; }
    else if (slotIndex==3) { if (state->impactTask!=0 && state->projectileTask!=0) state->ready=1; }
    if (state->impactTrigger!=0 && state->ready!=0)
        sbBindWeaponImpactTrigger(state->impactTrigger,&lbl_80346FC8[side]->layout->unk18,slotIndex,impactEffectId,specialImpactEffectId,control,state->projectileTask);
    if (state->projectileTask!=0) {
        state->localOffset.x=WORK(state->projectileTask)->resource->position.x;
        state->localOffset.y=WORK(state->projectileTask)->resource->position.y;
        state->localOffset.z=(f32)(0.05+(f64)WORK(state->projectileTask)->resource->position.z);
    } else { state->localOffset.x=0.0f; state->localOffset.y=0.0f; state->localOffset.z=0.05f; }
}
void sbSetWeaponEffectShotMode(Effect *state,s32 shotMode) { state->shotMode=shotMode; }
void sbInitWeaponEffect(Effect *state)
{
    memset(state,0,sizeof(*state));
    state->muzzleCopyId=sbAllocateEffectIdRange(); state->launchCopyId=sbAllocateEffectIdRange();
    state->impactCopyId=sbAllocateEffectIdRange(); state->specialImpactCopyId=sbAllocateEffectIdRange(); state->impactTrigger=sbCreateWeaponImpactTrigger();
}
u32 sbPlayCommandSound(s32 index,UnkTask *context,s32 side)
{
    if (index!=-1) {
        if (index>24) { setFirstErrorMessage(sbCommandSoundIndexError,index); index=0; }
        return sndPlayById(sbCommandPresentationRecords[index]->id,context,side);
    }
    return (u32)index;
}
s32 sbGetCommandStreamIndex(s32 index)
{
    if (index>24) { setFirstErrorMessage(sbCommandEffectIndexError,index); index=0; }
    return sbCommandPresentationRecords[index]->streamIndex;
}
u32 sbGetCommandPresentationId(s32 index)
{
    if (index>24) { setFirstErrorMessage(sbCommandEffectIndexError,index); index=0; }
    return sbCommandPresentationRecords[index]->id;
}
/* NON_MATCHING: sbUpdateAttachedEffect - automatic vector initializer pool references differ; instructions and complete timer paths agree */
void sbUpdateAttachedEffect(sbAttachedEffectState *state,Matrix *matrix)
{
    Matrix scratch; Vec direction={0.0f,0.0f,0.1f},result={0.0f,0.0f,0.0f}; Angles angles;
    if (state->task!=0 && state->task->unk24!=0 && state->remainingFrames!=0) {
        state->remainingFrames--;
        if (state->remainingFrames==0) { state->task=0; scptRequestTaskOff(state->taskId); }
        else {
            njCalcPoint(matrix,&direction,&result);
            WORK(state->task)->position.x=result.x; WORK(state->task)->position.y=result.y; WORK(state->task)->position.z=result.z;
            njSetMatrix(&scratch,matrix); njUnitTransPortion(&scratch); njCalcPoint(&scratch,&direction,&result);
            result.x=-result.x; result.y=-result.y; result.z=-result.z; sbVectorToFacingAngles(&angles,&result);
            WORK(state->task)->angles.components[0]=angles.components[0]; WORK(state->task)->angles.components[1]=angles.components[1]; WORK(state->task)->angles.components[2]=angles.components[2];
        }
    }
}
s32 sbStartAttachedEffect(sbAttachedEffectState *state,s32 id)
{
    UnkTask *task;
    if (id!=0) {
        if (state->task!=0) { scptRequestTaskOff(state->taskId); state->task=0; }
        task=mldLookupTaskById(id);
        if (task!=0) { state->task=task; state->taskId=id; scptRequestTaskOn(state->taskId); state->remainingFrames=120; }
        else { fn_801575C4(id); return 0; }
    }
    return 1;
}
void sbStopAttachedEffect(sbAttachedEffectState *state) { if (state->task!=0) { scptRequestTaskOff(state->taskId); state->task=0; } }
void sbInitAttachedEffect(sbAttachedEffectState *state) { memset(state,0,sizeof(*state)); fn_80155A8C(&state->unk10); }
u32 sbPlayStateSound(s32 index,UnkTask *context,s32 side) { return sndPlayById(sbStatePresentationRecords[index]->id,context,side); }
void sbGetStateSoundSources(s32 index,s32 *streamIndex,s32 *bankIndex,s32 *sequenceIndex)
{
    if (index>26) setFirstErrorMessage(sbStatePresentationIndexError,index);
    *streamIndex=sbStatePresentationRecords[index]->streamIndex; *bankIndex=sbStatePresentationRecords[index]->bankIndex; *sequenceIndex=sbStatePresentationRecords[index]->sequenceIndex;
}
u32 sbGetStateLoadableEffectId(s32 index)
{
    u32 result=0;
    if (index>26) { setFirstErrorMessage(sbStatePresentationIndexError,index); return 0; }
    if (sbStatePresentationRecords[index]->requiresEffectLoad!=0) result=sbStatePresentationRecords[index]->id;
    return result;
}
u32 sbGetStatePresentationId(s32 index,s32 variant)
{
    if (index>26) { setFirstErrorMessage(sbStatePresentationIndexError,index); return 0; }
    if (index==4) return sbStateVariantPresentationRecords[variant]->id;
    return sbStatePresentationRecords[index]->id;
}
void sbFreePresentationEffectGroup(void)
{
    if (sbPresentationEffectGroupLoad.loaded!=0) mldUnloadGroupByName(sbPresentationEffectGroupLoad.path);
    sbPresentationEffectGroupLoad.loaded=0; sbPresentationEffectGroupLoad.resourceId=0;
}
void sbInitPresentationEffectGroup(void) { memset(&sbPresentationEffectGroupLoad,0,sizeof(sbPresentationEffectGroupLoad)); }
/* NON_MATCHING: sbRequestPresentationEffectGroup - signed decimal quotient registers and character-store scheduling differ */
void sbRequestPresentationEffectGroup(s32 id)
{
    char *path=sbPresentationEffectGroupLoad.path;
    if (mldLookupTaskById(id)==0) {
        if (sbPresentationEffectGroupLoad.loaded!=0) mldUnloadGroupByName(path);
        sbPresentationEffectGroupLoad.loaded=0; sbPresentationEffectGroupLoad.resourceId=0;
        strcpy(path,sbPresentationEffectPathPrefix);
        path[17]='l'; path[15]='.'; path[18]='d'; path[16]='m'; path[19]=0;
        path[10]='0'+id/10000; path[11]='0'+(id-id/10000*10000)/1000;
        path[12]='0'+(id-id/1000*1000)/100; path[13]='0'+(id-id/100*100)/10;
        path[14]='0'+(id-id/10*10);
        sbPresentationEffectGroupLoad.requestHandle=mldRequestGroupLoad(path,32767);
        sbPresentationEffectGroupLoad.pending=1; sbPresentationEffectGroupLoad.loaded=0; sbPresentationEffectGroupLoad.resourceId=id;
    }
}
void sbUnloadPresentationEffectGroup(void)
{
    if (sbPresentationEffectGroupLoad.loaded!=0) mldUnloadGroupByName(sbPresentationEffectGroupLoad.path);
    sbPresentationEffectGroupLoad.loaded=0; sbPresentationEffectGroupLoad.resourceId=0;
}
void sbPollPresentationEffectGroup(void)
{
    if (sbPresentationEffectGroupLoad.pending!=0 && mldTakeLoadedGroup(sbPresentationEffectGroupLoad.requestHandle)!=0) { sbPresentationEffectGroupLoad.pending=0; sbPresentationEffectGroupLoad.loaded=1; }
}
u32 sndPlayById(s32 id,UnkTask *context,s32 side)
{
    s32 current;
    s32 index=(id-10000)/100;
    u32 handle=0; sbPresentationEntry *record;
    s32 previous,repeated;
    if (id==0) return 0;
    record=sbPresentationRecordsById[index];
    if (record->suppressAdjacentRequests!=0) {
        current=sbCurrentPresentationSoundRequests[index]; previous=sbPreviousPresentationSoundRequests[index]; sbCurrentPresentationSoundRequests[index]=1;
        repeated=(current!=0 || previous!=0);
        if (repeated!=0) return 0;
    }
    if (record==0) return 0;
    if (record->sequenceIndex!=-1) handle=sbPlaySoundSequence(7,record->sequenceIndex,record->priority,record->unk8);
    else {
        if (record->bankIndex>=0) handle=sbPlayLoadedBankSequence(3,0);
        if (record->streamIndex>=0) handle=sbStartCachedStream(record->streamIndex);
    }
    if (handle!=0) {
        sndAttachPositionalHandle(handle,record->volumeOffset+128,record->panChannel,context,0.0f,0.0f,0.0f,(f32)record->radius);
        if (record->rumbleIndex>0 && (s16)side==0) sbQueueRumblePattern(record->rumbleIndex,record->rumbleDelay);
    }
    return handle;
}
void sbStopPresentationSound(u32 handle) { sbStopSound(handle); }
void sbAdvancePresentationSoundHistory(void) { memcpy(sbPreviousPresentationSoundRequests,sbCurrentPresentationSoundRequests,400); memset(sbCurrentPresentationSoundRequests,0,400); }
/* [V] These two complete reference functions contain only blr. */
void fn_801539C0(void) {}
void fn_801539C4(void) {}

__declspec(section ".rodata") const char sbCommandSoundIndexError[28]="\x92\x85\x92\x65\xE0\x8A\x8F\x70 SE \x8E\x77\x92\xE8 \x83\x47\x83\x89\x81\x5B%d";
__declspec(section ".rodata") const char sbCommandEffectIndexError[28]="\x92\x85\x92\x65\xE0\x8A\x8F\x70 EFC \x8E\x77\x92\xE8 \x83\x47\x83\x89\x81\x5B%d";
__declspec(section ".rodata") const char sbStatePresentationIndexError[20]="smode \x83\x49\x81\x5B\x83\x6F\x81\x5B%d";
__declspec(section ".rodata") const char sbPresentationEffectPathPrefix[11]="/field/sbe";

#pragma dont_inline reset
