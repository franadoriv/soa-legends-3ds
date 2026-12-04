#ifndef GAME_FIELD_FSCRANIM_H
#define GAME_FIELD_FSCRANIM_H

#include "game/task.h"

/* [V] Layouts, signed fields and key strides checked in 800D59CC-800D6580.
 * [I] Original declarations and unlisted meanings remain unknown. */
typedef struct fscranimPoint2D { f32 x, y; } fscranimPoint2D;
typedef struct fscranimUv { s16 x, y; } fscranimUv;
typedef union fscranimArgbColor {
    struct { u8 a, r, g, b; } fields;
    u32 word;
} fscranimArgbColor;
typedef struct fscranimAlphaKey { s16 duration, alpha; } fscranimAlphaKey;
typedef struct fscranimAlphaTrack {
    u16 flags;
    u8 initialAlpha, keyCount;
    fscranimAlphaKey keys[1];
} fscranimAlphaTrack;
typedef struct fscranimTextureKey { s16 duration, textureIndex; f32 priority; } fscranimTextureKey;
typedef struct fscranimTextureTrack {
    u16 flags;
    s16 keyCount;
    fscranimTextureKey keys[1];
} fscranimTextureTrack;
typedef struct fscranimColorKey { u8 unk0, r, g, b; u32 duration; } fscranimColorKey;
typedef struct fscranimColorTrack {
    u8 unk0, r, g, b;
    u16 flags;
    s16 keyCount;
    fscranimColorKey keys[1];
} fscranimColorTrack;
typedef struct fscranimQuadBuffer {
    fscranimPoint2D *positions;
    u32 *colors;
    fscranimUv *uvs;
    s32 vertexCount;
    fscranimPoint2D positionStorage[4];
    u32 colorStorage[4];
    fscranimUv uvStorage[4];
} fscranimQuadBuffer;
typedef struct fscranimTextureReferenceView { u8 unk0[0xC]; s32 *textureId; } fscranimTextureReferenceView;
typedef struct fscranimTextureEntryView { u32 unk0, unk4; fscranimTextureReferenceView *reference; } fscranimTextureEntryView;
typedef struct fscranimTextureListView { fscranimTextureEntryView *entries; } fscranimTextureListView;
typedef struct fscranimResourceView { u8 unk0[0x20]; fscranimTextureListView *textures; } fscranimResourceView;
typedef struct fscranimWork {
    u8 unk0[0x1C];
    f32 alpha, red, green, blue;
    s32 fogEnabled, sourceBlend, destinationBlend;
    u8 unk38[0xC8];
    fscranimTextureListView *textures;
    u8 unk104[0x84];
    u32 trackFlags;
    u8 unk18C[0x3C];
    fscranimResourceView *resource;
    u8 unk1CC[0x30];
    s16 alphaKeyIndex, alphaTicksRemaining, textureKeyIndex, textureTicksRemaining, colorKeyIndex, colorTicksRemaining;
    u8 unk208[0x34];
    u32 textureId;
    u8 unk240[0xC];
    f32 targetAlpha, targetRed, targetGreen, targetBlue;
    fscranimAlphaTrack *alphaTrack;
    fscranimTextureTrack *textureTrack;
    fscranimColorTrack *colorTrack;
    fscranimQuadBuffer *quad;
} fscranimWork;

#ifdef __MWERKS__
typedef char fscranimWorkSize[sizeof(fscranimWork) == 0x26C ? 1 : -1];
typedef char fscranimQuadBufferSize[sizeof(fscranimQuadBuffer) == 0x50 ? 1 : -1];
typedef char fscranimAlphaTrackSize[sizeof(fscranimAlphaTrack) == 8 ? 1 : -1];
typedef char fscranimTextureTrackSize[sizeof(fscranimTextureTrack) == 12 ? 1 : -1];
typedef char fscranimColorTrackSize[sizeof(fscranimColorTrack) == 16 ? 1 : -1];
#endif

void fscranimDrawScreenQuad(fscranimWork *work);
s32 fscranimStepColorTrack(fscranimWork *work);
s32 fscranimStepAlphaTrack(fscranimWork *work);
s32 fscranimStepTextureTrack(fscranimWork *work);
void fscranimAllocScreenQuad(fscranimWork *work);
s32 fscranimSetColorTrack(void *taskContext, fscranimWork *work, fscranimColorTrack *track, s16 payloadWords);
s32 fscranimSetAlphaTrack(void *taskContext, fscranimWork *work, fscranimAlphaTrack *track, s16 payloadWords);
s32 fscranimSetTextureTrack(void *taskContext, fscranimWork *work, fscranimTextureTrack *track, s16 payloadWords);
void fscranim(UnkTask *task);

#endif
