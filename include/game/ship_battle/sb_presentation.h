#ifndef GAME_SHIP_BATTLE_SB_PRESENTATION_H
#define GAME_SHIP_BATTLE_SB_PRESENTATION_H

#include "game/ship_battle/sb_ship_actors.h"

/* [V] Access widths and record sizes checked against 80152284-801539C8.
 * [I] Original declarations and unnamed field meanings remain unknown. */
typedef struct sbShipSoundState {
    s32 side,playbackMode; UnkTask *ownerTask; s32 sequenceIndex,volumeOffset,radiusScale,restartPending,enabled,playing; u32 soundHandle;
} sbShipSoundState;
typedef struct sbEffectTaskWork {
    u8 unk0[0x38]; sbActorVector position; sbActorAngles angles;
    u8 unk50[0x178]; sbActorResource *resource; u8 unk1CC[0x18];
    sbShipActorControl *control; UnkTask *unk1E8;
    s8 shotPending,slotIndex,positionOnly,shotComplete,shotMode,side,effectBound; u8 unk1F3[0x39];
    u16 launchEffectId,impactEffectId,specialImpact;
} sbEffectTaskWork;
typedef struct sbAttachedEffect {
    s32 unk0,taskId,remainingFrames; UnkTask *task;
    struct { u32 unk0,unk4,unk8,unkC,unk10; } unk10;
} sbAttachedEffect;
typedef struct sbShipSoundParameterRow { s16 values[5]; } sbShipSoundParameterRow;
typedef struct sbPresentationRecord {
    u32 id; s8 requiresEffectLoad,streamIndex,bankIndex,priority,unk8,suppressAdjacentRequests,sequenceIndex,volumeOffset;
    s16 radius; u8 panChannel; s8 rumbleIndex,rumbleDelay; u8 unk11[3];
} sbPresentationRecord;
typedef struct sbEffectGroupLoadState {
    s32 resourceId,pending,loaded; char path[0x40]; u32 requestHandle;
} sbEffectGroupLoadState;

#ifdef __MWERKS__
typedef char sbShipSoundStateSize[sizeof(sbShipSoundState)==0x28 ? 1 : -1];
typedef char sbEffectTaskWorkSize[sizeof(sbEffectTaskWork)==0x234 ? 1 : -1];
typedef char sbAttachedEffectSize[sizeof(sbAttachedEffect)==0x24 ? 1 : -1];
typedef char sbShipSoundParameterRowSize[sizeof(sbShipSoundParameterRow)==10 ? 1 : -1];
typedef char sbPresentationRecordSize[sizeof(sbPresentationRecord)==20 ? 1 : -1];
typedef char sbEffectGroupLoadStateSize[sizeof(sbEffectGroupLoadState)==0x50 ? 1 : -1];
#endif

void sbUpdatePendingShipSound(sbShipSoundState *);
u32 sbSetShipSoundEnabled(sbShipSoundState *,s32,s32,s32,s32);
void sbInitShipSoundState(sbShipSoundState *,s32,s32,UnkTask *);
void sbInitShipImpactEffect(sbActorWeaponEffect *);
void sbTriggerShipImpactEffect(sbActorWeaponEffect *,f32,f32,f32);
void sbConfigureShipImpactEffect(sbActorWeaponEffect *,sbShipActorControl *,s32);
void sbFreeWeaponEffectTrigger(sbActorWeaponEffect *);
void sbUpdateWeaponEffectTransform(sbActorWeaponEffect *,sbActorMatrix *);
void sbTriggerWeaponShot(sbActorWeaponEffect *,sbActorMatrix *,sbActorVector *,s32);
void sbResetWeaponShot(sbActorWeaponEffect *);
void sbConfigureWeaponEffect(sbActorWeaponEffect *,u32,s32,sbShipActorControl *,s32,s32,s32,s32,s32,s32,s32,s32);
void sbSetWeaponEffectShotMode(sbActorWeaponEffect *,s32),sbInitWeaponEffect(sbActorWeaponEffect *);
u32 sbPlayCommandSound(s32,UnkTask *,s32);
s32 sbGetCommandStreamIndex(s32);
u32 sbGetCommandPresentationId(s32);
void sbUpdateAttachedEffect(sbAttachedEffect *,sbActorMatrix *);
s32 sbStartAttachedEffect(sbAttachedEffect *,s32);
void sbStopAttachedEffect(sbAttachedEffect *),sbInitAttachedEffect(sbAttachedEffect *);
u32 sbPlayStateSound(s32,UnkTask *,s32);
void sbGetStateSoundSources(s32,s32 *,s32 *,s32 *);
u32 sbGetStateLoadableEffectId(s32),sbGetStatePresentationId(s32,s32);
void sbFreePresentationEffectGroup(void),sbInitPresentationEffectGroup(void),sbRequestPresentationEffectGroup(s32),sbUnloadPresentationEffectGroup(void),sbPollPresentationEffectGroup(void);
u32 sndPlayById(s32,UnkTask *,s32);
void sbStopPresentationSound(u32),sbAdvancePresentationSoundHistory(void),fn_801539C0(void),fn_801539C4(void);

#endif
