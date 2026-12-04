#ifndef GAME_FIELD_FLD_FLYCLOUD_H
#define GAME_FIELD_FLD_FLYCLOUD_H
#include "types.h"
#include "game/task.h"

/* [V] GEAE8P access-derived layouts; [I] descriptive field names. */
typedef struct fldEffectVector3 { f32 x, y, z; } fldEffectVector3;
typedef struct fldEffectUV { s16 u, v; } fldEffectUV;
typedef struct fldAnimationKey { s16 texture, duration; } fldAnimationKey;
typedef struct fldUvScrollSequence { s16 count, stop; fldAnimationKey frames[1]; } fldUvScrollSequence;
typedef struct fldTextureFrameSequence { u32 count; fldAnimationKey frames[1]; } fldTextureFrameSequence;
typedef union fldParameterPayload {
    u32 words[1]; fldUvScrollSequence animation; fldTextureFrameSequence textures;
} fldParameterPayload;
typedef struct fldParameterBlock { s16 words, kind; fldParameterPayload payload; } fldParameterBlock;
typedef struct fldFlycloudParameters {
    u32 count; f32 spawnSkipThreshold, spread, verticalSpread, movementOffsetScale, minMovementDistance;
    f32 scaleX, scaleY, driftSpeed; u32 unk24;
    s32 fadeInFrames, fadeOutStartFrame, lifetimeFrames, peakAlpha, turnAngleScale, verticalMotionScale, maxParticles, region;
    f32 maxHeight, minHeight;
} fldFlycloudParameters;
typedef struct fldFogRegion { f32 x, z, nearPlane, farPlane, red, green, blue; } fldFogRegion;
typedef struct fldFogParameters {
    u32 count; fldFogRegion regions[7]; u8 unkC8[8];
    f32 nearPlane, farPlane, red, green, blue;
} fldFogParameters;
typedef struct fldDispatchParameters { u32 count; u8 unk4[0x20]; fldParameterBlock blocks[1]; } fldDispatchParameters;
typedef struct fldUvAnimationParameters {
    u32 count; u8 unk4[0x20]; s32 tileWidth, tileHeight, mode; fldParameterBlock blocks[1];
} fldUvAnimationParameters;
typedef union fldEffectParameters {
    u32 count; fldFlycloudParameters particles; fldFogParameters fog;
    fldUvAnimationParameters model; fldDispatchParameters dispatch;
} fldEffectParameters;
typedef struct fldEffectRecordView {
    u8 unk0[0x10]; fldEffectParameters *parameters; u8 unk14[0xC]; void *textures;
} fldEffectRecordView;
typedef struct fldUvAnimationBindingView {
    void *object, *model, *textures, *unkC, *textureResource, *textureData;
    s16 frameCount, selector, tileWidth, tileHeight;
} fldUvAnimationBindingView;
typedef struct fldFlycloudRegionInfoView { u8 unk0[0x24]; u16 flags; } fldFlycloudRegionInfoView;
typedef struct fldEffectActorView {
    u8 unk0[0x38]; fldEffectVector3 position; s32 angles[3]; u8 unk50[0x94];
    void *model; u8 unkE8[0x18]; void *textures;
    fldEffectVector3 oldPosition; s32 oldAngles[3]; u8 unk11C[0x90];
    fldUvAnimationBindingView *bundle; void *textureAnimation; u8 unk1B4[4]; fldFlycloudRegionInfoView *info;
    u8 unk1BC[0xC]; fldEffectRecordView *record; u8 unk1CC[0x30];
    s16 animationMode, frame, remaining, texture; u8 unk204[8]; s32 particleCount;
    u8 unk210[0x4C]; fldUvScrollSequence *frames; fldTextureFrameSequence *textureFrames;
} fldEffectActorView;
typedef struct fldFlycloudParticle {
    u32 unk0; void *texture; fldEffectVector3 vertices[4]; u32 colors[4]; fldEffectUV uv[4];
    fldEffectVector3 *vertexData; u32 *colorData; fldEffectUV *uvData; s32 count;
    fldEffectVector3 position; s32 angles[3]; fldEffectVector3 scale, velocity;
    s32 age, fadeInFrames, fadeOutStartFrame, lifetimeFrames, peakAlpha; s32 *ownerCount;
} fldFlycloudParticle;
typedef struct fldFlycloudParticleTaskWork { UnkTask task; fldFlycloudParticle work; } fldFlycloudParticleTaskWork;
typedef struct fldParameterHandler {
    s16 kind, words;
    s32 (*callback)(UnkTask *, fldEffectActorView *, fldParameterPayload *, s16);
} fldParameterHandler;

void fldFlycloud(UnkTask *);
void fldFlycloudParticleTask(UnkTask *); /* Original external body: unresolved divw domain. */
fldParameterBlock *fldGetNextParameterBlock(fldParameterBlock *, s16);
fldParameterBlock *fldFindParameterBlock(fldParameterBlock *, s16);
s32 fldDispatchParameterBlocks(UnkTask *, fldParameterHandler *, s32);
void fldFogch(UnkTask *);
void fldActorInitUvAnimation(fldEffectActorView *);
void pchangeuv(UnkTask *);
#endif
