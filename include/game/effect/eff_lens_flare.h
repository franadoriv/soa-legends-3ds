#ifndef GAME_EFFECT_EFF_LENS_FLARE_H
#define GAME_EFFECT_EFF_LENS_FLARE_H

#include "game/effect/eff_fade_wipe.h"
#include "game/math/vector_spline.h"

/* [V] Layouts checked in 8011D548-8011F000, including the 0xD8 effect,
 * 0x60 vertex group and 0x64 queue record. [I] Source declarations unknown. */
typedef effFadeWipeVertex effLensFlareVertex;
typedef vecFloat2 effLensFlarePoint;
typedef vecFloat3 effLensFlareVector;
typedef struct effLensFlareColorVertex { f32 x,y,z; u32 color; } effLensFlareColorVertex;
typedef struct effLensFlareQuad { effLensFlareVertex v[4]; } effLensFlareQuad;
typedef struct effLensFlareQueuedQuad { effLensFlareQuad quad; u32 texture; } effLensFlareQueuedQuad;
typedef struct effLensFlareColor { u8 a,r,g,b; } effLensFlareColor;
typedef struct effLensFlareState {
    u32 flags; effLensFlarePoint center;
    s32 startSize,middleSize,endSize;
    effLensFlareColor startColor,middleColor,endColor;
    s32 firstGroupCount,secondGroupCount,quadCount;
    f32 firstGroupPositionScale,secondGroupStart,secondGroupSpacing,sizeScale,depthParameter,innerFadeRadius,outerFadeRadius;
    s32 rotation; f32 singleQuadFraction; s16 sourceBlend,destinationBlend;
    effLensFlarePoint positionCurve[4],curvePoint;
    u32 texture,unk84; effLensFlareQuad *quads;
    effLensFlareColorVertex glareVertices[4];
    f32 glareDepth; s32 glareCenterAlpha,glareInnerRadiusAlpha;
} effLensFlareState;
typedef struct effLensFlareParameters {
    u32 parameterCount; u8 unk4[0x20]; s32 attachmentMode,attachmentNodeId;
    union {
        effLensFlareVector positions[2];
        struct {
            effLensFlareVector first;
            union { effLensFlareVector vector; struct { u32 unk0; s32 firstGroupCount,secondGroupCount; } counts; } second;
        } views;
    } attachment;
    s32 startSize,startRed,startGreen,startBlue,startAlpha,middleSize,middleRed,middleGreen,middleBlue,middleAlpha;
    s32 endSize,endRed,endGreen,endBlue,endAlpha;
    f32 sizeScale,secondGroupStart,secondGroupSpacing;
    s32 centerMode; u32 clipOffscreen; f32 depthDivisor; u32 enableDistanceFade; f32 innerFadeRadius,outerFadeRadius;
    u32 rotateAlongAxis,reverseRotation,refreshParameters,overrideBlend; s32 sourceBlend,destinationBlend; u32 enableGlare;
    u32 glareRed,glareGreen,glareBlue,glareAlpha; f32 glareDepth;
    u32 enableOuterGlare,glareInnerRadiusAlpha,usePositionCurve,curveAffectsSize,curveControlY1,curveControlY2,unkEC;
    f32 singleQuadFraction;
} effLensFlareParameters;
typedef struct effLensFlareTexture { u32 texture; } effLensFlareTexture;
typedef struct effLensFlareTextureNode { u8 unk0[0xC]; effLensFlareTexture *textureEntry; } effLensFlareTextureNode;
typedef struct effLensFlareTextureRoot { u8 unk0[8]; effLensFlareTextureNode *node; } effLensFlareTextureRoot;
typedef struct effLensFlareTextureOwner { effLensFlareTextureRoot *root; } effLensFlareTextureOwner;
typedef struct effLensFlareResource {
    u8 unk0[0x10]; effLensFlareParameters *parameters;
    u8 unk14[0xC]; effLensFlareTextureOwner *textures;
} effLensFlareResource;
typedef struct effLensFlareActorWork effLensFlareActorWork;
typedef struct effLensFlareScriptContext {
    u32 unk0; UnkTask *task; effLensFlareActorWork *actor;
    u8 unkC[0x194]; s32 drawSuppressed;
} effLensFlareScriptContext;
struct effLensFlareActorWork {
    u8 unk0[0x38]; effLensFlareVector position; u8 unk44[0x70];
    effLensFlareVector positionOffset; u8 unkC0[0xBA]; u16 actorId;
    u8 unk17C[0x4C]; effLensFlareResource *resource; u8 unk1CC[0xC];
    effLensFlareScriptContext *scriptContext; s32 attachmentActorIdOffset; u8 unk1E0[0x1A];
    s8 initializeEffect,resetEffect; u8 unk1FC[0x60]; effLensFlareState *effect;
    u8 unk260[0xC]; u8 isEffectActor;
};

#ifdef __MWERKS__
typedef char effLensFlareQuadSizeCheck[sizeof(effLensFlareQuad)==0x60?1:-1];
typedef char effLensFlareActorWorkSizeCheck[sizeof(effLensFlareActorWork)==0x270?1:-1];
typedef char effLensFlareStateSizeCheck[sizeof(effLensFlareState)==0xD8?1:-1];
typedef char effLensFlareQueuedQuadSizeCheck[sizeof(effLensFlareQueuedQuad)==0x64?1:-1];
typedef char effLensFlareParametersSizeCheck[sizeof(effLensFlareParameters)==0xF4?1:-1];
#endif

void effLensFlareFlushQuadQueue(void),effLensFlareQueueQuad(void *,u32);
s32 effLensFlareLoadParameters(effLensFlareActorWork *,effLensFlareState *,s32);
void Eff_ShamLensFx(UnkTask *);
s32 effLensFlareCleanupNoop(effLensFlareActorWork *);
f32 effLensFlareApplyDistanceFade(effLensFlareState *,f32,f32);
s32 effLensFlarePrepareQuads(effLensFlareState *,f32,f32,f32);
s32 effLensFlareUpdate(effLensFlareActorWork *);

#endif
