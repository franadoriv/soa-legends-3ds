#ifndef GAME_SHIP_BATTLE_SB_GEFF_H
#define GAME_SHIP_BATTLE_SB_GEFF_H

#include "game/task.h"

/* [V] Access widths, record strides and allocation/copy sizes checked in
 * 801491CC-8014B6F8 and the called particle/pool helpers. [I] Original
 * declarations and meanings of unnamed fields remain unknown. */
typedef struct sb_geffVector { f32 x,y,z; } sb_geffVector;
typedef union sb_geffVectorWords { sb_geffVector f; u32 u[3]; } sb_geffVectorWords;
typedef struct sb_geffAngles { s32 x,y,z; } sb_geffAngles;
typedef struct sb_geffMatrix { f32 elements[16]; } sb_geffMatrix;
typedef union sb_geffParameterValue { s32 s; u32 u; f32 f; } sb_geffParameterValue;
typedef struct sb_geffParameters { u32 wordCount; sb_geffParameterValue values[1]; } sb_geffParameters;
typedef struct sb_geffScheduleEntry { u32 actorIdOffset,triggerFrame; } sb_geffScheduleEntry;
typedef struct sb_geffScheduleParameters { u32 wordCount,playOnce; sb_geffScheduleEntry entries[1]; } sb_geffScheduleParameters;
typedef struct sb_geffColor { u8 a,r,g,b; } sb_geffColor;
typedef union sb_geffColorWord { sb_geffColor c; u32 u; } sb_geffColorWord;
typedef struct sb_geffTexturedVertex { f32 x,y,z,u,v; u32 color; } sb_geffTexturedVertex;
typedef struct sb_geffTextureMetadata { u32 unk0,unk4; void *unk8; } sb_geffTextureMetadata;
typedef struct sb_geffEventRequestStatus { u32 status; void *scriptTask; } sb_geffEventRequestStatus;
typedef struct sb_geffTextureOrEventRecord {
    sb_geffTextureMetadata *unk0; u32 unk4,unk8; sb_geffEventRequestStatus *unkC;
} sb_geffTextureOrEventRecord;
typedef struct sb_geffNodeAnglesView { u8 unk0[0x14]; sb_geffVectorWords angleWords; } sb_geffNodeAnglesView;
typedef struct sb_geffNodeView { u8 unk0[0x2C]; sb_geffNodeAnglesView *child; } sb_geffNodeView;
typedef struct sb_geffOwnerView { u8 unk0[0x2A]; u16 visibilityId; } sb_geffOwnerView;
typedef struct sb_geffResource {
    u32 unk0,actorId; u8 unk8[8]; sb_geffParameters *parameters;
    u8 unk14[0xC]; sb_geffTextureOrEventRecord *texture; char name[0x14]; UnkTask *firstTask;
} sb_geffResource;
typedef void (*sb_geffScriptCallback)(void);
typedef struct sb_geffScriptContext {
    u32 flags; UnkTask *task; u32 unk8; s16 unkC,unkE; s32 idSide;
    s16 idKey,idDigit,unk18; u8 unk1A[4]; s16 unk1E; u8 unk20[0x28];
    sb_geffVectorWords redMarkerChildAngles; u8 unk54[0x18]; u32 unk6C,unk70,unk74;
    u8 unk78[0xC]; sb_geffNodeView *redMarker,*greenMarker,*blueMarker;
    u32 unk90,unk94; u8 unk98[0x40]; u32 unkD8; u8 unkDC[4];
    u32 unkE0; u8 unkE4[0x40]; u32 unk124; u8 unk128[4]; u32 unk12C;
    u8 unk130[0x40]; u32 unk170; u8 unk174[4]; u32 attachmentMode,attachmentTargetId,attachmentNode;
    u8 unk184[0x18]; f32 unk19C; u32 drawBlocked; u8 unk1A4[0xBC];
    sb_geffScriptCallback callbacks[47],finishCallback;
} sb_geffScriptContext;
typedef struct sb_geffTexturedQuad {
    f32 width,height; s16 textureIndex,unkA; s32 premultiplyAlpha,useTint;
    sb_geffColor color; s16 unk18,unk1A; sb_geffTextureOrEventRecord *texture;
} sb_geffTexturedQuad;
typedef struct sb_geffDrawState { u32 unk0[7]; s32 unk1C,unk20; u32 renderFlags; } sb_geffDrawState;
typedef struct sb_geffSmokeParticle {
    sb_geffVector localPosition; s32 unkC,heading,unk14; sb_geffAngles emitterAngles;
    f32 speed,acceleration; s32 orbitStep; s16 age,textureTicks; s32 textureFrame;
    sb_geffMatrix emitterMatrix; f32 clipRadius,clipRadiusStep;
} sb_geffSmokeParticle;
typedef struct sb_geffSmokeEmitterController {
    u32 flags; f32 speedRandomRange,accelerationRandomRange; s32 orbitAcceleration,pitch; s16 fadeInFrames,lifetime,fadeOutFrames,orientationMode;
    f32 fadeInStep,fadeOutStep,scaleRatio; s32 textureFrameCount; u32 *textureFrames; f32 verticalSpeedFactor,radialSpeedFactor; s32 rollStep;
    f32 alphaFactor; sb_geffTexturedQuad sprite; sb_geffDrawState drawState;
    sb_geffSmokeParticle particleTemplate;
} sb_geffSmokeEmitterController;
typedef struct sb_geffEmissionPoint { sb_geffVector position; s32 angle,spawnDelay; f32 arcDegrees; } sb_geffEmissionPoint;
typedef struct sb_geffTaskPool { UnkTask **tasks; u32 count; } sb_geffTaskPool;
typedef struct sb_geffColorOffsets { f32 alpha,red,green,blue; } sb_geffColorOffsets;
typedef struct sb_geffWork {
    u8 unk0[0x14]; s32 unk14,flags; sb_geffColorOffsets colorOffsets; u32 renderFlags;
    s32 unk30,unk34; sb_geffVector position; sb_geffAngles angles;
    sb_geffVector scale,scaleStep; u8 unk68[0x7C]; sb_geffNodeView *model;
    void *motion; u32 unkEC; u8 unkF0[0x10]; sb_geffTextureOrEventRecord *texture;
    u8 unk104[0x72]; u16 unk176,inheritedFlags,actorId; u8 unk17C[8]; s32 unk184;
    u8 unk188[4]; f32 motionFrame,motionSpeed; u8 unk194[8]; s32 unk19C;
    u8 unk1A0[0x18]; sb_geffOwnerView *owner; void *unk1BC;
    u8 unk1C0[8]; sb_geffResource *resource; u8 unk1CC[0xC];
    sb_geffScriptContext *scriptContext; u32 actorIdOffset; u8 unk1E0[0xC]; s8 unk1EC;
    u8 unk1ED[0xD]; s8 startRequested,resetRequested; s16 phaseFrameCounter,scheduleEndOrParticleCount; u8 unk200[2]; s16 initialSpawnDelayRange;
    u8 unk204[8]; sb_geffAngles worldAngles; u8 unk218[0x14]; u16 emissionPointCount;
    u8 unk22E[8]; u16 poolCapacity,poolSlot; u8 unk23A[0x12]; sb_geffVector worldPosition;
    f32 spawnRadiusRandomRange; sb_geffEmissionPoint *emissionPoints; void *effectState;
    sb_geffTaskPool *taskPool; void *unk268; u8 initialized,unk26D[3];
} sb_geffWork;

#ifdef __MWERKS__
typedef char sb_geffTexturedVertexSize[sizeof(sb_geffTexturedVertex)==0x18 ? 1 : -1];
typedef char sb_geffEmissionPointSize[sizeof(sb_geffEmissionPoint)==0x18 ? 1 : -1];
typedef char sb_geffResourceSize[sizeof(sb_geffResource)==0x3C ? 1 : -1];
typedef char sb_geffDrawStateSize[sizeof(sb_geffDrawState)==0x28 ? 1 : -1];
typedef char sb_geffColorOffsetsSize[sizeof(sb_geffColorOffsets)==0x10 ? 1 : -1];
typedef char sb_geffScriptContextSize[sizeof(sb_geffScriptContext)==0x320 ? 1 : -1];
typedef char sb_geffTexturedQuadSize[sizeof(sb_geffTexturedQuad)==0x20 ? 1 : -1];
typedef char sb_geffSmokeParticleSize[sizeof(sb_geffSmokeParticle)==0x80 ? 1 : -1];
typedef char sb_geffSmokeEmitterControllerSize[sizeof(sb_geffSmokeEmitterController)==0x108 ? 1 : -1];
typedef char sb_geffWorkSize[sizeof(sb_geffWork)==0x270 ? 1 : -1];
#endif

void sb_geff_man(UnkTask *);
s32 sb_geff_scptTskInit(UnkTask *);
void sb_geffResetScheduledChildren(sb_geffWork *);
s32 sb_geffStepChildSchedule(sb_geffWork *,s32);
void sb_geff_smoke3(UnkTask *);
void sb_geffInitSmokeEmitterController(sb_geffWork *,sb_geffSmokeEmitterController *);
void sb_geffSmokeParticleTask(UnkTask *);
void sb_geffDrawSmokeParticle(sb_geffWork *,sb_geffWork *);
void drawCenteredTexturedQuad(sb_geffTexturedQuad *);

#endif
