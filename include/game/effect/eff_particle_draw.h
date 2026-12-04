#ifndef GAME_EFFECT_EFF_PARTICLE_DRAW_H
#define GAME_EFFECT_EFF_PARTICLE_DRAW_H

#include "types.h"

/* [V] Field widths and offsets checked in 800A432C-800A4924 and its
 * drawing callees. [I] These are access-based types, not original names. */
typedef struct effParticleDrawVector { f32 x, y, z; } effParticleDrawVector;
typedef struct effParticleDrawAngles { s32 x, y, z; } effParticleDrawAngles;
typedef struct effParticleDrawScreenPoint { f32 x, y; } effParticleDrawScreenPoint;
typedef struct effParticleDrawColor { u8 a, r, g, b; } effParticleDrawColor;
typedef struct effParticleDrawTextureList {
    void *entries;
    u32 count;
} effParticleDrawTextureList;
typedef struct effParticleDrawMotion {
    u32 unk0, frameCount;
} effParticleDrawMotion;
typedef struct effParticleDrawTextureFrame {
    s32 textureId;
    u32 duration;
} effParticleDrawTextureFrame;
typedef struct effParticleDrawParameters {
    u8 unk0[0x4C];
    s32 blendMode;
    u8 unk50[4];
    u32 faceCamera;
    u8 unk58[4];
    u32 loopMotion;
} effParticleDrawParameters;
typedef struct effParticleDrawResource {
    u8 unk0[0x10];
    effParticleDrawParameters *parameters;
} effParticleDrawResource;
typedef struct effParticleDrawBlendState {
    u32 unk0[7];
    s32 blendSource, blendDestination;
} effParticleDrawBlendState;
typedef struct effParticleDrawSprite {
    f32 width, height;
    s16 textureFrame, orientation;
    s32 premultiply, colored;
    effParticleDrawColor color;
    s16 scrollU, scrollV;
    effParticleDrawTextureList *texture;
} effParticleDrawSprite;
typedef struct effParticleDrawRecord {
    effParticleDrawVector position;
    effParticleDrawAngles rotation;
    effParticleDrawVector scale;
    u8 textureFrameTimerBytes[4];
    s32 textureFrameIndex;
    u8 alpha, unk2D[3];
    f32 motionFrame;
} effParticleDrawRecord;
typedef struct effParticleDrawWork {
    u8 unk0[0x1C];
    f32 alphaOffset;
    u8 unk20[0x18];
    effParticleDrawVector position;
    effParticleDrawAngles rotation;
    effParticleDrawVector scale;
    u8 unk5C[0x8C];
    effParticleDrawMotion *motion;
    u8 unkEC[0x14];
    effParticleDrawTextureList *texture;
    u8 unk104[0x88];
    f32 motionFrame, motionSpeed;
    u8 unk194[4];
    u32 motionEnded;
    u8 unk19C[0x2C];
    effParticleDrawResource *resource;
    u8 unk1CC[0x40];
    effParticleDrawAngles worldRotation;
    s32 textureFrameCount;
    u8 opacity, motionEndState, red, green, blue, colored, sprite;
    u8 unk223[0x35];
    f32 cullRadius;
    effParticleDrawBlendState *drawState;
} effParticleDrawWork;

#ifdef __MWERKS__
typedef char effParticleDrawWorkSize[sizeof(effParticleDrawWork) == 0x260 ? 1 : -1];
typedef char effParticleDrawRecordSize[sizeof(effParticleDrawRecord) == 0x34 ? 1 : -1];
typedef char effParticleDrawSpriteSize[sizeof(effParticleDrawSprite) == 0x20 ? 1 : -1];
#endif

void effDrawParticleAndAdvanceMotion(effParticleDrawWork *, effParticleDrawWork *, effParticleDrawRecord *);

#endif
