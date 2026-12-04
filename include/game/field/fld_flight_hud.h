#ifndef GAME_FIELD_FLD_FLIGHT_HUD_H
#define GAME_FIELD_FLD_FLIGHT_HUD_H

#include "types.h"

/* [V] Layouts checked against every access in 8016AA0C-8016D12C and
 * the complete draw consumer 801D5DD8. [I] Original declarations unknown. */
typedef struct fldFlightHudAtlas { s32 texture; f32 u0,v0,u1,v1; } fldFlightHudAtlas;
typedef struct fldFlightHudSpriteCorner { u32 color,unk4; } fldFlightHudSpriteCorner;
typedef struct fldFlightHudSprite {
    s32 atlasIndex; f32 x0,y0,x1,y1; fldFlightHudSpriteCorner corners[4];
} fldFlightHudSprite;
typedef struct fldFlightHudImage {
    fldFlightHudAtlas *atlas; fldFlightHudSprite *sprites;
    s32 count; f32 width,height,x,y;
} fldFlightHudImage;
typedef struct fldFlightHudDrawArgs {
    fldFlightHudImage *draw; f32 depth,angle; s32 flags,selector; f32 colorBrightness,colorOpacity;
} fldFlightHudDrawArgs;
typedef struct fldFlightHudTransition {
    f32 x,y,targetX,targetY,stepX,stepY; s32 remaining;
} fldFlightHudTransition;
typedef struct fldFlightHudAltitudeWork {
    s8 kind,hidden,mode,unk3; fldFlightHudTransition transition;
    f32 targetAltitude,markerTravel,altitudeRange,unk2C,altitude,minimumAltitude,acceleration,accelerationValue,maxSpeed,speed;
} fldFlightHudAltitudeWork;
typedef struct fldFlightHudCompassWork {
    s8 kind,hidden,mode,pendingMode; fldFlightHudTransition transition;
    s32 targetSteeringAngle,steeringAngle,steeringAcceleration,appliedSteeringAcceleration,maxSteeringSpeed,steeringSpeed;
    s32 targetHeadingAngle,headingAngle,headingAcceleration,appliedHeadingAcceleration,maxHeadingSpeed,headingSpeed;
} fldFlightHudCompassWork;
typedef struct fldFlightHudExtraPanelWork {
    s8 kind,hidden,mode,unk3; fldFlightHudTransition transition;
    f32 indicatorX,targetIndicatorX; s8 animationPhase; u8 unk29[3]; f32 segmentBrightness,pulseDirection,pulseOpacity;
} fldFlightHudExtraPanelWork;
typedef struct fldFlightHudTask fldFlightHudTask;
struct fldFlightHudTask {
    void (*callback)(fldFlightHudTask *); fldFlightHudTask *next,*parent;
    u32 unkC,workSize; s32 unk14; u8 flags,state,unk1A,unk1B; u32 unk1C;
    f32 depth; void *work; fldFlightHudImage **draws; u8 unk2C[0x14];
};

#ifdef __MWERKS__
typedef char fldFlightHudAtlasSize[sizeof(fldFlightHudAtlas)==0x14?1:-1];
typedef char fldFlightHudSpriteSize[sizeof(fldFlightHudSprite)==0x34?1:-1];
typedef char fldFlightHudImageSize[sizeof(fldFlightHudImage)==0x1C?1:-1];
typedef char fldFlightHudDrawArgsSize[sizeof(fldFlightHudDrawArgs)==0x1C?1:-1];
typedef char fldFlightHudTransitionSize[sizeof(fldFlightHudTransition)==0x1C?1:-1];
typedef char fldFlightHudAltitudeWorkSize[sizeof(fldFlightHudAltitudeWork)==0x48?1:-1];
typedef char fldFlightHudCompassWorkSize[sizeof(fldFlightHudCompassWork)==0x50?1:-1];
typedef char fldFlightHudExtraPanelWorkSize[sizeof(fldFlightHudExtraPanelWork)==0x38?1:-1];
typedef char fldFlightHudTaskSize[sizeof(fldFlightHudTask)==0x40?1:-1];
#endif

s32 fldFlightHudStepTransition(fldFlightHudTransition *);
void fldFlightHudStartTransition(fldFlightHudTransition *,f32,f32);
void fldFlightHudDrawKind3Image(fldFlightHudDrawArgs *),fldFlightHudDrawKind2Image(fldFlightHudDrawArgs *);
void fldFlightHudDrawKind1Image(fldFlightHudDrawArgs *),fldFlightHudDrawKind0Image(fldFlightHudDrawArgs *);
void fldFlightHudRelease(void),fldFlightHudCreateForFieldMode(void),fldFlightHudLoadForFieldMode(void),fldFlightHudReleaseResources(void),fldFlightHudLoadKindResource(s8);
s32 fldFlightHudUpdateAltitude(fldFlightHudTask *);
void fldFlightHudDrawAltitude(void),fldFlightHudAltitudeTask(fldFlightHudTask *),fldFlightHudInitAltitudeImages(void);
void fldFlightHudDeleteAltitude(void),fldFlightHudCreateAltitude(s8),fldFlightHudSetAltitude(f32,f32),fldFlightHudSetAltitudeTarget(f32),fldFlightHudSetAltitudeMode(s8),fldFlightHudSetAltitudeHidden(s8);
s32 fldFlightHudUpdateCompass(fldFlightHudTask *);
void fldFlightHudDrawCompass(void),fldFlightHudCompassTask(fldFlightHudTask *),fldFlightHudInitCompassImages(void);
void fldFlightHudDeleteCompass(void),fldFlightHudCreateCompass(s8),fldFlightHudResetCompassMotion(void),fldFlightHudSetCompassHeading(s32,s32),fldFlightHudSetCompassSteering(s32,s32);
void fldFlightHudSetCompassHeadingTarget(s32),fldFlightHudSetCompassSteeringTarget(s32),fldFlightHudSetCompassMode(s8),fldFlightHudSetCompassHidden(s8);
s32 fldFlightHudUpdateExtraPanel(fldFlightHudTask *);
void fldFlightHudDrawExtraPanel(void),fldFlightHudAnimateExtraPanel(s32),fldFlightHudExtraPanelTask(fldFlightHudTask *),fldFlightHudDeleteExtraPanel(void),fldFlightHudCreateExtraPanel(s8),fldFlightHudSetExtraPanelMode(s8);

#endif
