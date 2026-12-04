#ifndef GAME_SHIP_BATTLE_SB_PRESENTATION_EVENTS_H
#define GAME_SHIP_BATTLE_SB_PRESENTATION_EVENTS_H

#include "game/ship_battle/sb_presentation.h"
#include "game/ship_battle/sb_camera_selection.h"
#include "game/ship_battle/sb_camera_motion.h"

/* [V] Widths, 0xA8/0xD0/0x214 strides and allocation extents checked in
 * 8014EF34-801502B8 and callers. [I] Offset names are not original names. */
typedef struct sbWeaponLayoutState {
    s16 alternationCounter, aimedGunCount, attackStartCount, fireCount, weaponCount, aimCheckPhase;
    u32 aimBlockMask;
    s16 eventDelay, eventDelayRemaining;
    s8 yawCoverage[129];
    u8 unk95;
    s16 yawSegmentCount, firstYawStart, firstYawEnd, secondYawStart, secondYawEnd;
    s32 minPitch, maxPitch;
} sbWeaponLayoutState;

typedef struct sbCameraTriggerEntry { s8 present, value; } sbCameraTriggerEntry;

typedef struct sbCameraTrigger {
    sbCameraTriggerEntry entries[7];
    u8 unkE[2];
    s16 side, unk12;
    s32 sourceAttackYaw, targetAttackYaw, sourceEarlyYaw, targetEarlyYaw;
    s16 bearingSector, targetSlot;
    s8 resolved, requested;
    u8 unk2A[2];
    s32 selectedEvent;
} sbCameraTrigger;

typedef struct sbActorEventLayout {
    UnkTask *task;
    sbShipActorWork *work;
    sbShipActorControl *control;
    s16 modelKind, side, state, command, stateChanged, commandChanged;
    s32 unk18, pendingSoundId;
    s16 unk20, unk22, commandSoundPending, unk26;
    s32 soundCommandIndex;
    s16 shotAnimationPending, shotAnimationCooldown, shotPending, unk32;
    s32 shotYaw;
    sbWeaponLayoutState weapons[4];
    s32 commandEffectLatched;
    sbActorEventFrame eventHistory[8];
    sbAttachedEffect attachedEffects[2];
    u32 unk9A4;
    s32 effectLoadDelay, pendingEffectId, streamPrepareDelay, pendingStreamIndex, bankLoadDelay, pendingBankId;
    sbCameraTrigger cameraTrigger;
    s32 resetFrames;
    sbActorVector frameDisplacement;
} sbActorEventLayout;

typedef struct sbCameraEntry {
    u8 unk0[0x20];
    sbCameraMotion state;
} sbCameraEntry;

typedef struct sbCameraSample {
    f32 position[3];
    s32 angles[3];
    f32 fieldOfView, target[3], previousTarget[3], previousPosition[3];
    s32 previousAngles[3];
} sbCameraSample;

typedef struct sbCameraBlendState {
    s32 activeIndex, previousIndex, blendDuration, blendRemaining;
    sbCameraEntry *entries;
    sbCameraSample *samples[128];
    sbCameraSample output;
} sbCameraBlendState;

typedef struct sbCameraPose {
    sbActorVector position;
    sbActorAngles angles;
} sbCameraPose;

typedef struct sbPresentationScratch { u8 bytes[0x1616]; } sbPresentationScratch;

#ifdef __MWERKS__
typedef char sbWeaponLayoutStateSize[sizeof(sbWeaponLayoutState) == 0xA8 ? 1 : -1];
typedef char sbCameraTriggerSize[sizeof(sbCameraTrigger) == 0x30 ? 1 : -1];
typedef char sbActorEventLayoutSize[sizeof(sbActorEventLayout) == 0xA00 ? 1 : -1];
typedef char sbCameraEntrySize[sizeof(sbCameraEntry) == 0x214 ? 1 : -1];
typedef char sbCameraBlendStateSize[sizeof(sbCameraBlendState) == 0x260 ? 1 : -1];
typedef char sbCameraSampleSize[sizeof(sbCameraSample) == 0x4C ? 1 : -1];
typedef char sbCameraPoseSize[sizeof(sbCameraPose) == 0x18 ? 1 : -1];
#endif

void sbUpdateActorLayout(sbActorEventLayout *), sbClearActorLayoutFrameFlags(sbActorEventLayout *);
void sbResolveCameraTrigger(sbCameraTrigger *), sbRequestCameraTrigger(sbCameraTrigger *);
void sbInitCameraTrigger(sbCameraTrigger *, s16), sbFindGunAimSegments(sbWeaponLayoutState *);
void sbAddGunAimCoverage(sbWeaponLayoutState *, u16, s32, s32, s32, s32, s32, s32);
void sbStopActorPresentation(sbActorEventLayout *), sbUpdateActorEffectTransform(sbActorEventLayout *, sbActorMatrix *);
void sbResetActorLayout(sbActorEventLayout *);
s32 sbGetGunAimBlockMask(sbActorEventLayout *, s32);
s32 sbTryLatchCommandEffect(sbActorEventLayout *, sbActorWeaponCommand *);
void sbSetWeaponEventDelay(sbActorEventLayout *, s32, s16);
void sbInitActorLayout(sbActorEventLayout *, u32, s16);
void sbFreeCameraSystem(void), sbAllocateCameraSystem(void);
void sbUpdateCameraPose(sbCameraPose *, f32 *, sbActorVector *);
void sbResetCameraScenePhase(void);

#endif
