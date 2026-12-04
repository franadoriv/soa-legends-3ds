#ifndef GAME_FIELD_FLD_SOUND_FILTER_H
#define GAME_FIELD_FLD_SOUND_FILTER_H

#include "game/task.h"

/* [V] Layouts and allocated extents checked in 801677D0-8016AA0C.
 * [I] Historical declarations and unnamed field meanings remain unknown. */
typedef struct fldSfilterVector { f32 x,y,z; } fldSfilterVector;
typedef struct sndEmitterWork {
    u32 soundHandle,serialId;
    s32 unk8;
    u8 bank,sequence;
    s8 panChannel,lastVolume;
    s16 stopIfInaudible,unk12;
    u8 unk14[4];
    u32 packedSourceParameters;
    fldSfilterVector sourceOffset;
    f32 radius;
    UnkTask *ownerTask,*previousTask,*nextTask;
    u32 updateCounter;
    f32 targetVolume,currentVolume,volumeStep,fadeFramesRemaining;
} sndEmitterWork;
typedef struct sndEmitterRequest { UnkTask *task; s32 request; } sndEmitterRequest;
typedef struct fldSfilterVertex {
    fldSfilterVector position;
    f32 u,v;
    u32 color;
} fldSfilterVertex;
typedef struct fldSfilterBuffer {
    fldSfilterVertex vertices[482];
    u32 state,fadeFramesRemaining,firstEdgeAlpha,secondEdgeAlpha,firstEdgeTargetAlpha,secondEdgeTargetAlpha;
    s32 hidden,animationFrozen;
} fldSfilterBuffer;
typedef struct fldSfilterParameters {
    f32 maximumHeight,minimumHeight;
    s32 waveFrequency;
    f32 waveAmplitude,waveTaper;
    s32 wavePhaseStep;
    f32 textureScale;
    u32 alpha,fadeFrames,alternateBlend;
    f32 scrollU,scrollV;
    s32 mode,verticalStrips;
    f32 turnScrollScale,activeBandMaximumHeight,alphaBandMaximumHeight,upperFadeStartHeight,lowerFadeEndHeight,alphaBandMinimumHeight,activeBandMinimumHeight;
} fldSfilterParameters;
typedef struct fldSfilterParameterBlock { u32 unk0; fldSfilterParameters filter; } fldSfilterParameterBlock;
typedef struct fldSfilterTextureReferenceView { u8 unk0[0xC]; u32 *storage; } fldSfilterTextureReferenceView;
typedef struct fldSfilterTextureEntry { u32 unk0,unk4; fldSfilterTextureReferenceView *textureReference; } fldSfilterTextureEntry;
typedef struct fldSfilterTextureListView { fldSfilterTextureEntry *entries; } fldSfilterTextureListView;
typedef struct fldSfilterResourceView {
    u8 unk0[0x10];
    fldSfilterParameterBlock *parameters;
    u8 unk14[0xC];
    fldSfilterTextureListView *textures;
} fldSfilterResourceView;
typedef struct fldSfilterActorWork {
    u8 unk0[0x1C8];
    fldSfilterResourceView *resource;
    u8 unk1CC[0x20];
    s8 initialized;
    u8 unk1ED[0x1F];
    s32 wavePhase,previousPlayerYaw;
    u8 unk214[0x28];
    u32 textureId;
    u8 unk240[0xC];
    f32 textureOffsetU,textureOffsetV;
    u8 unk254[8];
    fldSfilterBuffer *filterBuffer;
} fldSfilterActorWork;
typedef struct fldSfilterGroundContactView { u8 unk0[0x24]; u16 surfaceFlags; u8 unk26[0xE]; } fldSfilterGroundContactView;
typedef struct fldSfilterPlayerView {
    u8 unk0[0x38];
    fldSfilterVector position;
    u32 unk44;
    s32 yaw;
    u8 unk4C[0x16C];
    fldSfilterGroundContactView *groundContact;
} fldSfilterPlayerView;

#ifdef __MWERKS__
typedef char sndEmitterWorkSize[sizeof(sndEmitterWork)==0x4C ? 1 : -1];
typedef char sndEmitterRequestSize[sizeof(sndEmitterRequest)==8 ? 1 : -1];
typedef char fldSfilterVertexSize[sizeof(fldSfilterVertex)==0x18 ? 1 : -1];
typedef char fldSfilterBufferSize[sizeof(fldSfilterBuffer)==0x2D50 ? 1 : -1];
typedef char fldSfilterGroundContactViewSize[sizeof(fldSfilterGroundContactView)==0x34 ? 1 : -1];
#endif

void sndAttachPositionalHandle(u32,u32,s8,UnkTask *,f32,f32,f32,f32);
void sndUpdateAttachedHandleTask(UnkTask *);
s32 sndCalcAttachedHandleVolume(sndEmitterWork *);
s32 sndCalcPlayerEmitterVolume(sndEmitterWork *);
void sndUpdatePlayerEmitterTask(UnkTask *);
void sndCreatePlayerEmitterTask(s32,u8,u8,u8,u32,u8,f32,f32,f32,f32);
void sndUpdateOwnerEmitterTask(UnkTask *);
void sndCreateOwnerEmitterTask(s32,u8,u8,s8,UnkTask *,f32,f32,f32,f32);
void sndFlushEmitterRequests(void);
s32 sndRequestEmitterSlot(UnkTask *,s32);
void sndStopEmitterBySerialId(u32);
s32 sndCalcCameraEmitterVolume(sndEmitterWork *);
void sndUpdateCameraEmitterTask(UnkTask *);
void sndCreateCameraEmitterTask(s32,u8,u8,s8,u32,u8,f32,f32,f32,f32);
void sndDestroyAllEmitterTasks(void);
void sndInitEmitterTasks(void);
void sndUpdateSequenceTask(UnkTask *);
void sndCreateSequenceTask(s32,u8,u8,u32,f32,f32,f32);
void fldSfilter(UnkTask *);
u32 fldSfilterCalcHeightAlpha(s32,u32,fldSfilterParameters *);

#endif
