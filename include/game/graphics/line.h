#ifndef GAME_GRAPHICS_LINE_H
#define GAME_GRAPHICS_LINE_H

#include "game/task.h"

/* [V] Access widths, command/point strides and the copied 0x270 work extent
 * checked in 800F0C68-800F1DB4. [I] Original declarations remain unknown. */
typedef struct lineVector { f32 x,y,z; } lineVector;
typedef struct lineAngles { s32 x,y,z; } lineAngles;
typedef struct lineValueKey { f32 time,value; } lineValueKey;
typedef struct lineValueKeyList { s32 keyCount; lineValueKey keys[1]; } lineValueKeyList;
typedef struct lineAlphaTarget { s16 keyCount,blendFrames; lineValueKey keys[1]; } lineAlphaTarget;
typedef struct linePathKey { lineVector position; f32 scale,alpha; } linePathKey;
typedef struct linePathKeys { s16 keyCount,frameCount; linePathKey keys[3]; } linePathKeys;
typedef struct lineEmitterParameters {
    u8 maxChildCount,spawnCountRange,spawnCount; s8 textureOffsetAndFlags;
    s16 spawnIntervalRange,spawnInterval;
    f32 childSpeed,childSpeedRange;
    u16 offsetYaw,offsetPitch;
    f32 offsetDistance,offsetDistanceRange;
} lineEmitterParameters;
typedef union lineParameterPayload {
    linePathKeys path;
    lineValueKeyList points;
    lineAlphaTarget target;
    lineEmitterParameters emitter;
    f32 speed;
} lineParameterPayload;
typedef struct lineParameterBlock { s16 payloadWords,kind; lineParameterPayload payload; } lineParameterBlock;
typedef struct lineParameters {
    s32 wordCount;
    u8 unk4[0x10];
    u32 flags;
    u8 unk18[0xC];
    lineParameterBlock blocks;
} lineParameters;
typedef struct lineTextureList { lineVector *entries; s32 count; } lineTextureList;
typedef struct lineResource {
    u32 unk0,unk4;
    u8 unk8[8];
    lineParameters *parameters;
    u8 unk14[0xC];
    lineTextureList *textureList;
} lineResource;
typedef struct lineSequence { u32 frames; s32 frameCount; } lineSequence;
typedef struct lineWork {
    u8 unk0[0x1C],colorStorage[0x28];
    lineAngles angles;
    lineVector scale,childSpeedOrOffset;
    u8 unk68[0x4C];
    lineVector pivot;
    u8 unkC0[0x24];
    void *motion,*secondaryMotion;
    u8 unkEC[0x14];
    lineTextureList *textureList;
    u8 unk104[0x54];
    lineVector offsetDirection;
    f32 offsetDistance;
    u32 unk168;
    s16 usePivotTransform,billboard;
    u8 unk170[0x10];
    s32 spawnTimer,unk184;
    u32 lineFlags;
    u8 unk18C[0x3C];
    lineResource *resource;
    u8 unk1CC[0x30];
    s16 spawnInterval,spawnIntervalRange,spawnCount,spawnCountRange,activeChildCount,maxChildCount,childTextureOffset,stateAfterBlend;
    s32 blendFramesRemaining;
    u8 unk210[0x3C];
    f32 frameTime,frameStep,childSpeedRange,offsetDistanceRange;
    lineSequence *sequence;
    lineValueKeyList *alphaKeys;
    lineAlphaTarget *alphaTarget;
    lineTextureList *lineTextures;
    u32 unk26C;
} lineWork;

#ifdef __MWERKS__
typedef char lineWorkSize[sizeof(lineWork)==0x270 ? 1 : -1];
typedef char linePathKeysSize[sizeof(linePathKeys)==0x40 ? 1 : -1];
typedef char lineEmitterParametersSize[sizeof(lineEmitterParameters)==0x1C ? 1 : -1];
#endif

s32 lineStepAlphaKeyBlend(lineWork *);
void lineEmitChildren(UnkTask *,lineWork *);
void lineUpdateAndDraw(lineWork *);
s32 lineApplyEmitterParameters(lineWork *,lineEmitterParameters *,s16);
void lineBeginTaskOffBlend(UnkTask *,lineWork *);
void lineBeginTaskOnBlend(UnkTask *,lineWork *);
s32 lineApplyParameterBlock(lineWork *,s16,s16,lineParameterPayload *);
s32 lineApplyParameters(lineWork *);
void lineCreateDefaultSequence(lineWork *);
void lineUpdateChild(UnkTask *);
void linePut(UnkTask *);

#endif
