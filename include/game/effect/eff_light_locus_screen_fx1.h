#ifndef GAME_EFFECT_EFF_LIGHT_LOCUS_SCREEN_FX1_H
#define GAME_EFFECT_EFF_LIGHT_LOCUS_SCREEN_FX1_H
#include "types.h"
#include "game/task.h"

/* [V] Offsets follow BAE8-D02C and actual callees. [I] Descriptive names. */
typedef struct effScreenEffectVec2 { f32 x, y; } effScreenEffectVec2;
typedef struct effScreenEffectVec3 { f32 x, y, z; } effScreenEffectVec3;
typedef struct effScreenEffectMatrix { f32 m[4][4]; } effScreenEffectMatrix;
typedef struct effScreenEffectRenderState {
    u32 unk0[7]; s32 sourceBlend, destinationBlend; u32 fogEnabled;
} effScreenEffectRenderState;
typedef struct effLightLocusColorVertex { f32 x, y, z; u32 color; } effLightLocusColorVertex;
typedef struct effScreenFx1TextureVertex { f32 x, y, z, u, v; u32 color; } effScreenFx1TextureVertex;
typedef struct effLightLocusParameters {
    u32 count; u8 unk4[0x20];
    u32 model, modelFlags;
    effScreenEffectVec3 offset;
    s32 rotationX, rotationY, rotationZ;
    s32 sourceBlend, destinationBlend;
    u32 width, historyCount;
    u32 red, green, blue, alpha;
    u32 endRed, endGreen, endBlue, endAlpha;
    u32 followDepth; f32 depth; u32 perspectiveWidth;
} effLightLocusParameters;
typedef struct effScreenFx1Parameters {
    u32 count; u8 unk4[0x20];
    s32 mode, widthIndex, heightIndex;
    f32 firstDepth, secondDepth;
    u32 mirror, depthTest, red, green, blue, alpha, blend;
    s32 firstSelector, secondSelector;
    u32 grayscale;
} effScreenFx1Parameters;
typedef union effScreenEffectParameters {
    effLightLocusParameters trail; effScreenFx1Parameters filter;
} effScreenEffectParameters;
typedef struct effScreenEffectRecord {
    u8 unk0[0x10]; effScreenEffectParameters *parameters;
} effScreenEffectRecord;
typedef struct effScreenEffectContext {
    u8 unk0[4]; UnkTask *task; u8 unk8[0x198]; s32 hidden;
} effScreenEffectContext;
typedef struct effLightLocusState {
    u32 flags; u16 width, count; s16 sourceBlend, destinationBlend;
    u8 alpha, red, green, blue, endAlpha, endRed, endGreen, endBlue;
    f32 depth; effScreenEffectVec3 *position; effScreenEffectVec2 screen;
    effScreenEffectVec2 *screenHistory; effScreenEffectVec3 *worldHistory;
    f32 previousLength;
} effLightLocusState;
typedef struct effScreenFx1State {
    u32 flags, initialized; s32 mode; s16 width, height; u32 bufferBytes;
    f32 firstDepth, secondDepth; s16 firstSelector, secondSelector; u32 color;
    u16 *pixels, *mirroredPixels; u32 textureId; u8 texture[8]; u32 textureInfo;
    void *textureObject; u32 textureCount; u8 textureDescriptor[0x44];
    u32 translucent; f32 unk8C;
} effScreenFx1State;
typedef struct effScreenEffectActor {
    u8 unk0[0x38]; effScreenEffectVec3 position; u8 unk44[0x70];
    effScreenEffectVec3 offset; u8 unkC0[0xBA]; u16 id; u8 unk17C[0x4C];
    effScreenEffectRecord *record; u8 unk1CC[0xC]; effScreenEffectContext *context;
    s32 target; u8 unk1E0[0x1A]; u8 initialize; u8 unk1FB[0x61];
    union { effLightLocusState *trail; effScreenFx1State *filter; } effect;
    u8 unk260[4]; UnkTask *drawTask; u8 unk268[4]; u8 scriptEnabled;
} effScreenEffectActor;
typedef union effScreenFx1DrawTask {
    UnkTask task;
    struct { u8 unk0[0x28]; effScreenEffectActor *owner; UnkTask *ownerTask; } links;
} effScreenFx1DrawTask;

void effInitTrailFromParameters(effScreenEffectActor *, effLightLocusState *);
s32 effLightLocusUpdateAndDraw(effScreenEffectActor *);
void Eff_LightLocus(UnkTask *);
void effInitFilterFromParameters(effScreenEffectActor *, effScreenFx1State *);
s32 effScreenFx1CleanupNoOp(void);
void Eff_ScreenFX1(UnkTask *);
s32 effScreenFx1DrawNoOp(void);
void effScreenFx1Draw(UnkTask *);
#endif
