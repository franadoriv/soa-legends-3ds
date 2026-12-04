#ifndef GAME_STATUS_MENU_STATUS_MENU_VM_AND_FIELD_EFFECTS_H
#define GAME_STATUS_MENU_STATUS_MENU_VM_AND_FIELD_EFFECTS_H
#include "game/status_menu/status_menu_widgets.h"

/* Original zero and unit-scale pool references used by statusMenuInitCardProgressSprites. */
extern const f32 lbl_8034B53C,lbl_8034B550;

/* [V] Access widths/offsets checked against the complete unit. [I] Field
 * names describe use; the original structure declarations are unknown. */
typedef struct fldSurfaceEffectVector { f32 x,y,z; } fldSurfaceEffectVector;
typedef struct fldSurfaceEffectAngles { u32 x,y,z; } fldSurfaceEffectAngles;
typedef struct fldTouchParticleRender {
    void *textureList,*object; fldSurfaceEffectVector position; fldSurfaceEffectAngles rotation; fldSurfaceEffectVector scale;
} fldTouchParticleRender;
typedef struct fldTouchParticle {
    u32 pad0; fldTouchParticleRender render; fldSurfaceEffectVector velocity;
    fldSurfaceEffectAngles angularVelocity; f32 horizontalDrag,gravity; u32 remainingFrames; u8 pad54[8];
} fldTouchParticle;
typedef struct fldStormModelInfo {
    u32 kind; u8 pad4[0x20]; s32 disableFlagIndex,mode,velocityStep,speedLimit,upperY,lowerY,headingOrCenterX,centerZ;
} fldStormModelInfo;
typedef struct fldTouchModelInfo {
    u32 kind; f32 spawnRejectionThreshold,horizontalDrag,lateralVelocityScale,baseVerticalVelocity,speedToVerticalVelocity,trailPositionScale,gravity,lateralOffset;
    s32 maxSpin; u32 lifetimeFrames; f32 minHorizontalSpeed,particleScale,pad34,particleYOffset,maxHeightAboveSurface; s32 surfaceKind;
} fldTouchModelInfo;
typedef struct fldSurfaceEffectModelView { u32 pad0,id; u8 pad8[8]; void *info; } fldSurfaceEffectModelView;
typedef struct fldSurfaceEffectCollisionView { u8 pad0[0x24]; u16 surfaceCode; u8 pad26[0xE]; } fldSurfaceEffectCollisionView;
typedef struct fldSurfaceEffectActorView {
    u8 pad0[0x38]; fldSurfaceEffectVector position; u8 pad44[4]; s32 forceHeading; u8 pad4C[0x98];
    void *objectChunk; u8 padE8[0x18]; void *textureList; fldSurfaceEffectVector previousPosition;
    u8 pad110[0x48]; fldSurfaceEffectVector externalVelocityStep; u8 pad164[0x16]; u16 id;
    u8 pad17C[0x3C]; fldSurfaceEffectCollisionView *collision; u8 pad1BC[0xC]; fldSurfaceEffectModelView *model;
    u8 pad1CC[0x40]; s32 flag,mode; u8 pad214[0x28]; u32 soundHandle;
    u8 pad240[0xC]; f32 velocityStep,speedLimit,upperY,lowerY;
} fldSurfaceEffectActorView;
typedef struct statusMenuVmRewardEntry { s16 itemId,quantity; } statusMenuVmRewardEntry;
typedef struct statusMenuVmRewardList { s16 count; statusMenuVmRewardEntry entries[]; } statusMenuVmRewardList;
typedef struct statusMenuVmPanelConfig { s32 mode; void *vmData; statusMenuVmRewardList *rewards; } statusMenuVmPanelConfig;
typedef struct statusMenuPanelOffset { s16 x,y; } statusMenuPanelOffset;

#ifdef __MWERKS__
typedef char fldTouchParticleSize[sizeof(fldTouchParticle)==0x5C?1:-1];
typedef char fldSurfaceEffectActorViewSize[sizeof(fldSurfaceEffectActorView)==0x25C?1:-1];
typedef char fldTouchModelInfoSize[sizeof(fldTouchModelInfo)==0x44?1:-1];
#endif
void statusMenuDrawCardProgressGauge(StatusMenuWidget *);
void statusMenuInitCardProgressSprites(StatusMenuSpriteLayout *),statusMenuInitVmPanelConfig(statusMenuVmPanelConfig *,s32),statusMenuVmPanelTask(UnkTask *);
void statusMenuDrawVmRewards(StatusMenuWidget *),statusMenuDrawVmLevelAndGold(StatusMenuWidget *),statusMenuDrawVmLevelAndRecord(StatusMenuWidget *);
void statusMenuInitVmPanelSprites(StatusMenuSpriteLayout *,s32),fldStormInitForceVolume(UnkTask *,fldSurfaceEffectActorView *);
void stormgrd(UnkTask *),fldTouch(UnkTask *),fldTouchParticleUpdate(UnkTask *);
#endif
