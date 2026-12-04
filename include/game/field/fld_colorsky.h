#ifndef GAME_FIELD_FLD_COLORSKY_H
#define GAME_FIELD_FLD_COLORSKY_H

#include "game/task.h"
#include "game/graphics/texture_cache.h"

/* [V] Access widths, offsets and strides checked in 80099F28-8009B3F4.
 * [I] Local views and descriptive field names, not recovered source types. */
typedef struct fldSkySamplePoint { s32 x, z; } fldSkySamplePoint;
typedef struct fldSkySampleOffset { f32 x, z; } fldSkySampleOffset;
typedef struct fldSkyColor { u32 channel[3]; } fldSkyColor;
typedef struct fldSkyVertex {
    union { f32 x; u32 terminator; } xOrTerminator;
    f32 y, z;
    u8 padC[0xC];
    u32 color;
} fldSkyVertex;
typedef struct fldSkyMeshView {
    u8 pad0[8];
    fldSkyVertex vertices[1];
} fldSkyMeshView;
typedef struct fldSkyMeshRef { fldSkyMeshView *mesh; } fldSkyMeshRef;
typedef struct fldSkyGeometryView {
    u8 pad0[0xC];
    fldSkyMeshRef *meshes;
} fldSkyGeometryView;
typedef struct fldSkyParameters {
    u8 pad0[0x14];
    u32 flags;
    u8 pad18[0x14];
    fldSkyColor sampleColors[7];
    fldSkyColor upperColor;
    u32 blendHeight;
    fldSkySamplePoint samplePoints[7];
} fldSkyParameters;
typedef struct fldSkyRecordView {
    u8 pad0[0x10];
    fldSkyParameters *parameters;
} fldSkyRecordView;
typedef struct fldSkyActorView {
    u8 pad0[0x2C];
    u32 drawMode;
    u8 pad30[8];
    f32 x, y, z;
    s32 rotationX, rotationY, rotationZ;
    f32 scaleX, scaleY, scaleZ;
    u8 pad5C[0x88];
    fldSkyGeometryView *geometry;
    u8 padE8[0x18];
    texList *textureList;
    u8 pad104[0x72];
    u16 flags;
    u8 pad178[0x50];
    fldSkyRecordView *record;
} fldSkyActorView;
typedef struct fldSkyFlightStateView {
    u8 pad0[0x1774];
    f32 flightX, flightY, flightZ, flightHeadingDegrees;
} fldSkyFlightStateView;
typedef struct fldSkyCameraView {
    u8 pad0[0x20];
    s32 yaw;
} fldSkyCameraView;
typedef struct fldSkyFlagsView {
    u8 pad0[0x160];
    u32 flags;
} fldSkyFlagsView;

#ifdef __MWERKS__
typedef char fldSkyVertexSizeCheck[sizeof(fldSkyVertex) == 0x1C ? 1 : -1];
typedef char fldSkyParametersSizeCheck[sizeof(fldSkyParameters) == 0xC8 ? 1 : -1];
typedef char fldSkyActorSizeCheck[sizeof(fldSkyActorView) == 0x1CC ? 1 : -1];
#endif

void fldColorsky2(UnkTask *task);
void fldColorsky(UnkTask *task);

#endif
