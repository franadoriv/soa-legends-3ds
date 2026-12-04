#ifndef GAME_FIELD_FLD_WATER_EFFECTS_H
#define GAME_FIELD_FLD_WATER_EFFECTS_H
#include "game/task.h"

/* [V] Layouts follow the complete six-function reference and drawing callees.
 * [I] Unnamed fields and original declarations remain unknown. */
typedef struct fldWaterVector3 { f32 x,y,z; } fldWaterVector3;
typedef struct fldWaterUV { s16 u,v; } fldWaterUV;
typedef struct fldTouch2Mesh {
    fldWaterVector3 *positions; u32 *colors; fldWaterUV *uvs; s32 vertexCount;
} fldTouch2Mesh;
typedef struct fldWaterTexturedVertex { f32 x,y,z,u,v; u32 color; } fldWaterTexturedVertex;
typedef struct fldTouch2Trail {
    fldWaterVector3 positions[48]; u32 colors[48]; fldWaterUV uvs[48];
    fldTouch2Mesh mesh;
    f32 historyX[50],historyZ[50],halfWidths[50]; s32 historyIndex;
} fldTouch2Trail;
typedef struct fldWaterEffectOptions {
    u32 count; f32 spawnThreshold,minMovementDistance,maxSurfaceHeightOffset; s32 surfaceType,turnSpeed,lifetimeFrames;
    f32 outwardSpeed,spawnOffsetScale,movementSizeScale,minSpawnSpread,minSizeFactor,widthScale;
} fldWaterEffectOptions;
typedef struct fldWaterEffectRecordView {
    u8 unk0[0x10]; fldWaterEffectOptions *options; u8 unk14[0xC]; void *textureList;
} fldWaterEffectRecordView;
typedef struct fldWaterEffectWork {
    u8 unk0[0xE4]; void *model; u8 unkE8[0x18]; void *textureList;
    u8 unk104[0xC4]; fldWaterEffectRecordView *record; u8 unk1CC[0x40];
    s32 soundActivity,rippleSpawned; u8 unk214[0x28]; u32 soundHandle;
    u8 unk240[0x1C]; fldTouch2Trail *trail;
} fldWaterEffectWork;
typedef struct fldWaterSurfaceContactView { u8 unk0[0x24]; u16 surfaceFlags; u8 unk26[0xE]; } fldWaterSurfaceContactView;
typedef struct fldWaterPlayerView {
    u8 unk0[0x38]; fldWaterVector3 position; u8 unk44[4]; s32 heading;
    u8 unk4C[0xB8]; fldWaterVector3 previousPosition; u8 unk110[0xA8];
    fldWaterSurfaceContactView *surfaceContact;
} fldWaterPlayerView;
typedef struct fldWaveWork {
    void *textureList,*object; fldWaterVector3 position; s32 rotationX,rotationY,rotationZ;
    fldWaterVector3 scale,velocity; f32 size,widthScale;
    s32 turnSpeed,lifetimeFrames,remainingFrames; s32 *ownerSoundActivity; s32 positiveWidth;
} fldWaveWork;
typedef struct fldRippleWork {
    void *textureList; fldWaterVector3 points[4]; u32 colors[4]; fldWaterUV texcoords[4];
    fldWaterVector3 *positions; u32 *vertexColors; fldWaterUV *uvs; s32 vertexCount;
    fldWaterVector3 position; s32 rotationX,rotationY,rotationZ;
    fldWaterVector3 scale; s32 remainingFrames;
} fldRippleWork;
typedef struct fldWaveDrawState { u32 controlFlags,attributeAndMask,attributeOrMask; f32 materialAlpha; u32 unk10[6]; } fldWaveDrawState;

#ifdef __MWERKS__
typedef char fldTouch2MeshSize[sizeof(fldTouch2Mesh)==0x10?1:-1];
typedef char fldTouch2TrailSize[sizeof(fldTouch2Trail)==0x62C?1:-1];
typedef char fldWaterEffectOptionsSize[sizeof(fldWaterEffectOptions)==0x34?1:-1];
typedef char fldWaterEffectWorkSize[sizeof(fldWaterEffectWork)==0x260?1:-1];
typedef char fldWaterSurfaceContactViewSize[sizeof(fldWaterSurfaceContactView)==0x34?1:-1];
typedef char fldWaterPlayerViewSize[sizeof(fldWaterPlayerView)==0x1BC?1:-1];
typedef char fldWaveWorkSize[sizeof(fldWaveWork)==0x54?1:-1];
typedef char fldRippleWorkSize[sizeof(fldRippleWork)==0x8C?1:-1];
typedef char fldWaveDrawStateSize[sizeof(fldWaveDrawState)==0x28?1:-1];
typedef char fldWaterTexturedVertexSize[sizeof(fldWaterTexturedVertex)==0x18?1:-1];
#endif
void fldWave(UnkTask *),fldRipple(UnkTask *),fldWaveTaskUpdate(UnkTask *),fldRippleUpdate(UnkTask *),fldTouch2(UnkTask *);
void fldTouch2DrawRibbon(fldTouch2Mesh *,f32 *,f32 *,f32 *);
#endif
