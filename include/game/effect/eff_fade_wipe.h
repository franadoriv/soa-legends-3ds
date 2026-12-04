#ifndef GAME_EFFECT_EFF_FADE_WIPE_H
#define GAME_EFFECT_EFF_FADE_WIPE_H

#include "game/task.h"

/* [V] Widths, offsets, the 0x98 allocation and four 0x18 drawing records
 * checked in 8011B128-8011BAE8. [I] Original declarations remain unknown. */
typedef struct effFadeWipeVertex { f32 x,y,z,u,v; u32 color; } effFadeWipeVertex;
typedef struct effFadeWipeState {
    u32 flags; s32 elapsedFrames,delayFrames,durationFrames; f32 curvePoints[4],depth;
    s16 sourceBlend,destinationBlend; f32 left,top,right,bottom; effFadeWipeVertex vertices[4];
} effFadeWipeState;
typedef struct effFadeWipeCurveParams { f32 depthOffset; u32 curveEnabled,firstControlPercent,secondControlPercent,blendOverrideEnabled,sourceBlend,destinationBlend; } effFadeWipeCurveParams;
typedef struct effFadeWipeParams {
    u8 unk0[0x24]; u32 alphaFadeEnabled; s32 horizontalSlideMode,verticalSlideMode,delayFrames,durationFrames;
    effFadeWipeCurveParams curve;
} effFadeWipeParams;
typedef struct effFadeWipeResource { u8 unk0[0x10]; effFadeWipeParams *parameters; } effFadeWipeResource;
typedef struct effFadeWipeScriptContext { u8 unk0[0x1A0]; u32 unk1A0; } effFadeWipeScriptContext;
typedef struct effFadeWipeWork {
    u8 unk0[0x1C8]; effFadeWipeResource *resource; u8 unk1CC[0xC]; effFadeWipeScriptContext *scriptContext;
    u8 unk1DC[0x1E]; u8 initializeRequested,resetRequested; u8 unk1FC[0x60]; effFadeWipeState *fade;
    u8 unk260[0xC]; u8 unk26C;
} effFadeWipeWork;
typedef struct effFadeWipeRenderState { u32 unk0[7]; s32 sourceBlend,destinationBlend; u32 fogEnabled; } effFadeWipeRenderState;

#ifdef __MWERKS__
typedef char effFadeWipeVertexSize[sizeof(effFadeWipeVertex)==0x18 ? 1 : -1];
typedef char effFadeWipeStateSize[sizeof(effFadeWipeState)==0x98 ? 1 : -1];
typedef char effFadeWipeRenderStateSize[sizeof(effFadeWipeRenderState)==0x28 ? 1 : -1];
#endif

s32 debugFormatAndDiscardLines(u32,const char *,...);
void debugDiagnosticNoOp(u32,const char *,...);
s32 effFadeWipeCleanupNoOp(UnkTask *,effFadeWipeWork *),effFadeWipeDrawNoOp(UnkTask *,effFadeWipeWork *);
s32 effFadeWipeInitFromParams(effFadeWipeWork *,effFadeWipeState *);
void Eff_FadeWipe(UnkTask *);
void effFadeWipeBuildScreenQuad(effFadeWipeState *),effFadeWipeUpdateSlideRect(effFadeWipeState *),effFadeWipeUpdateAndDraw(void);
void effFadeWipeOverlayTask(UnkTask *),effFadeWipeResetOverlay(void);
s32 effLightLocusCleanupNoOp(void);

#endif
