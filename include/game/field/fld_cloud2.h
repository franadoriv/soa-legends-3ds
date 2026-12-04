#ifndef GAME_FIELD_FLD_CLOUD2_H
#define GAME_FIELD_FLD_CLOUD2_H

#include "game/task.h"

/* [V] Access widths and layouts checked in fldCloud2's original assembly.
 * [I] These are partial views; original names and full extents are unknown. */
typedef struct fldCloud2ColorSample {
    f32 x, z;
    f32 alpha, red, green, blue;
} fldCloud2ColorSample;

typedef struct fldCloud2Parameters {
    u8 unk0[0x20];
    fldCloud2ColorSample samples[7];
    s32 cameraYUpperThreshold, cameraYLowerThreshold;
} fldCloud2Parameters;

typedef struct fldCloud2ParameterBlock {
    u32 unk0;
    fldCloud2Parameters parameters;
} fldCloud2ParameterBlock;

typedef struct fldCloud2RecordView {
    u8 unk0[0x10];
    fldCloud2ParameterBlock *parameterBlock;
} fldCloud2RecordView;

/* [V] The first word is tested as an integer sentinel and loaded as a float. */
typedef union fldCloud2VertexWord {
    u32 bits;
    f32 value;
} fldCloud2VertexWord;

typedef struct fldCloud2Vertex {
    fldCloud2VertexWord x;
    f32 y, z;
    u8 unkC[0xC];
    u32 color;
} fldCloud2Vertex;

typedef struct fldCloud2VertexChunk {
    u32 unk0, unk4;
    fldCloud2Vertex vertices[1]; /* [I] Sentinel-terminated tail. */
} fldCloud2VertexChunk;

typedef struct fldCloud2ModelView {
    u8 unk0[0xC];
    fldCloud2VertexChunk **rootVertexChunks;
} fldCloud2ModelView;

typedef struct texList texList;

typedef struct fldCloud2Work {
    u8 unk0[0x2C];
    s32 fogEnabled;
    u8 unk30[8];
    f32 positionX, positionY, positionZ;
    u8 unk44[0xA0];
    fldCloud2ModelView *model;
    u8 unkE8[0x18];
    texList *textureList;
    f32 previousPositionX, previousPositionY, previousPositionZ;
    u8 unk110[0x66];
    u16 drawMode;
    u8 unk178[0x50];
    fldCloud2RecordView *record;
    u8 unk1CC[0x80];
    f32 scrollRemainderU, scrollRemainderV, positionOffsetX, scrollSpeedU;
} fldCloud2Work;

typedef struct fldCloud2CameraView {
    u8 unk0[0x14];
    f32 positionY;
} fldCloud2CameraView;

typedef struct fldCloud2ColorBlend {
    f32 unk0, unk4;
    f32 alpha, red, green, blue;
} fldCloud2ColorBlend;

#ifdef __MWERKS__
typedef char fldCloud2ColorSampleSize[sizeof(fldCloud2ColorSample) == 0x18 ? 1 : -1];
typedef char fldCloud2ParametersSize[sizeof(fldCloud2Parameters) == 0xD0 ? 1 : -1];
typedef char fldCloud2VertexSize[sizeof(fldCloud2Vertex) == 0x1C ? 1 : -1];
typedef char fldCloud2WorkSize[sizeof(fldCloud2Work) == 0x25C ? 1 : -1];
typedef char fldCloud2ColorBlendSize[sizeof(fldCloud2ColorBlend) == 0x18 ? 1 : -1];
#endif

void fldCloud2(UnkTask *task);

#endif
