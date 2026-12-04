#ifndef GAME_GRAPHICS_PRESENTATION_H
#define GAME_GRAPHICS_PRESENTATION_H

#include "types.h"
#include "game/task.h"

/* [V] Layouts follow loads/stores in 801C8B18-801CBD48 and the texture
 * consumers 80299040/80297DC8. Descriptive field names are [I]. */
typedef struct GfxDrawState {
    u32 flags;
    u32 attributeAndMask;
    u32 attributeOrMask;
    union { f32 values[4]; u32 words[4]; } constantMaterial;
    s32 sourceBlend;
    s32 destinationBlend;
    s32 fogEnabled;
} GfxDrawState;

typedef struct GfxVec2 { f32 x, y; } GfxVec2;
typedef union MldPosition {
    struct { f32 x, y, z; } position;
    u32 words[3];
} MldPosition;
typedef struct GfxColorVertex { f32 x, y, z; u32 color; } GfxColorVertex;
typedef struct GfxTexturedVertex {
    f32 x, y, z, u, v;
    u32 color;
} GfxTexturedVertex;
typedef struct GfxSpriteRect {
    u32 textureIndex;
    f32 left, top, right, bottom;
    f32 u0, v0, u1, v1;
} GfxSpriteRect;
typedef struct GfxTextureImage {
    u8 reserved[0xC];
    u32 *textureId;
} GfxTextureImage;
typedef struct GfxTextureSlot {
    u32 reserved0, reserved4;
    GfxTextureImage *image;
} GfxTextureSlot;
typedef struct GfxTextureList {
    GfxTextureSlot *slots;
    u32 count;
    u8 reserved[0x18];
} GfxTextureList;
typedef struct GfxTextureBank {
    u8 reserved[0x20];
    GfxTextureList *handle;
} GfxTextureBank;
typedef struct GfxTextureArchive {
    u32 reserved;
    GfxTextureBank *list;
} GfxTextureArchive;
typedef struct EndingTexturePair {
    GfxTextureArchive *archive;
    GfxTextureList *list;
} EndingTexturePair;
typedef struct EndingTileMap {
    u16 leftTextureList;
    u16 leftTiles[4];
    u16 rightTextureList;
    u16 rightTiles[2];
} EndingTileMap;
typedef struct EndingLayer {
    f32 depth, alpha;
    s32 image, orderIndex;
    f32 x, y;
} EndingLayer;
typedef struct EndingWork {
    u32 reserved0, timer, reserved8, reservedC;
    u32 scrollEnabled, frames, scrollFrames;
    f32 scrollStep;
    s32 order[36];
    EndingLayer background, overlay, firstPanel, secondPanel, banner;
    EndingLayer scrollText, scrollHeading;
} EndingWork;
typedef struct GfxFadeOverlay { f32 alpha; u32 color; f32 depth; } GfxFadeOverlay;

/* [V] Packed vertex records use a four-byte header, word-sized payload,
 * unsigned header/count halfwords and a low-byte opcode (801CB12C-801CB448).
 * The separate material stream uses signed halfwords (801CB51C-801CB734). */
typedef union MldChunkWord {
    u32 word;
    f32 value;
    struct { u16 vertexCount, vertexIndex; } halves;
} MldChunkWord;
typedef struct MldVertexChunk {
    u16 payloadWords;
    u16 opcode;
    MldChunkWord payload[1];
} MldVertexChunk;

/* [V] Reference assembly at 801CBC50/58 and its .sdata2 pool verify these
 * constants are 0.0f and 30.0f, respectively. */
extern const f32 lbl_8034BCE0, lbl_8034BCE4;
/* [V] Original .sdata2 entries are 1.0f and -1.0f. */
extern const f32 lbl_8034BCEC;
extern const f32 lbl_8034BCF4;

void fn_801C8B18(void);
void drawSpriteYCulled(GfxTextureList *, const GfxSpriteRect *, u32, f32, f32, f32);
void drawTexlistQuad(GfxTextureList *, const GfxVec2 *, u32, u16, s32, f32, f32, f32);
void endingStaffRollUpdate(void);
void endingStaffRollTaskUpdate(UnkTask *);
void endingInitBackgroundOrder(UnkTask *);
void gfxPopClipZ(void);
void gfxPushClipZ(void);
void gfxSetClipZ(f32, f32);
void drawStateApplyFog(void);
void drawStateApplyCurrent(void);
void gfxApplyDrawState(void);
void drawStateApply(const GfxDrawState *);
GfxDrawState *drawStateCopyCurrent(GfxDrawState *);
s32 drawStatePop(GfxDrawState *);
s32 drawStatePush(const GfxDrawState *);
s32 drawStateInitConstantAttributes(GfxDrawState *);
s32 drawStateInitDefault(GfxDrawState *);
s32 drawStateInit(s32, GfxDrawState *);
void gfxResetDrawState(void);
s32 fn_801CAE84(void);
void fn_801CAE8C(void);
void fn_801CAE90(void);
void fn_801CAE94(void);
void scptClearTransientVariables(void);
void scptClearSavedVariables(void);
s32 mldGetVertexChunkStride(s32);
MldVertexChunk *mldSkipNullVertexChunks(MldVertexChunk *);
s32 mldCountChunkVertices(const MldVertexChunk *);
s32 mldCollectUniqueChunkPositions(MldPosition *, const MldVertexChunk *, s32);
s32 mldCopyChunkPositions(MldPosition *, const MldVertexChunk *, s32);
s32 mldGetPolygonChunkStride(s32);
s16 *mldFindNextPolygonChunk(s16 *, s16);
s16 *mldFindPolygonChunkInRange(s16 *, s16, s16);
s16 *mldFindPolygonChunk(s16 *, s16);
void fadeResetIdleTimer(void);
void idleInputFadeTask(UnkTask *);
void fadeDrawQueued(void);
void fadeQueueOverlay(f32, f32);
void fadeTaskUpdate(UnkTask *);
void fadeStartIn(f32);
void fadeStartOut(f32);
void fadeSetTransparent(void);
void fadeSetOpaque(void);
void fadeRequestTaskStop(void);
void fadeClearQueue(void);
void fadeCreateTask(void);
void fadeInitTasks(void);
void fadeInitOverlayAndTask(void);

#endif
