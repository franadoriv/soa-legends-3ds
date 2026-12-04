#ifndef GAME_EFFECT_EFF_MODEL_H
#define GAME_EFFECT_EFF_MODEL_H

#include "types.h"

typedef struct EffectTask EffectTask;
typedef struct EffectWork EffectWork;
struct EffectTask { void (*callback)(EffectTask *); EffectTask *next,*parent,*children; u32 unk10; s32 unk14; u8 flags,state,unk1A,unk1B; u32 unk1C; f32 sortDepth; EffectWork *work; u8 unk28[0x18]; };


/* [V] Access widths, record strides and allocation/copy sizes checked in
 * 800B96D8-800C1A34 and the called particle/pool helpers. [I] Original
 * declarations and meanings of unnamed fields remain unknown. */
typedef struct EffectVec { f32 x,y,z; } EffectVec;
typedef union EffectWordVec { EffectVec f; u32 u[3]; } EffectWordVec;
typedef struct EffectAngles { s32 x,y,z; } EffectAngles;
typedef struct EffectMatrix { f32 elements[16]; } EffectMatrix;
typedef union EffectValue { s32 s; u32 u; f32 f; } EffectValue;
typedef struct EffectParameters { u32 count; EffectValue values[256]; } EffectParameters;
typedef struct EffectPair { u32 unk0,unk4; } EffectPair;
typedef struct EffectPairs { u32 unk0,unk4; EffectPair unk8[1]; } EffectPairs;
typedef struct EffectColor { u8 a,r,g,b; } EffectColor;
typedef union EffectWordColor { EffectColor c; u32 u; } EffectWordColor;
typedef struct EffectVertex { f32 x,y,z,u,v; u32 color; } EffectVertex;
typedef struct EffectTextureMeta { u32 unk0,unk4; void *unk8; } EffectTextureMeta;
typedef struct EffectTextureStatus { u32 unk0; void *unk4; } EffectTextureStatus;
typedef struct EffectTexture {
    EffectTextureMeta *unk0; u32 unk4,unk8; EffectTextureStatus *unkC;
} EffectTexture;
typedef struct EffectTransform { u8 unk0[0x14]; EffectWordVec unk14; } EffectTransform;
typedef struct EffectNode { s32 unk0; u32 unk4; u8 unk8[0x24]; EffectTransform *unk2C; } EffectNode;
typedef struct EffectOwner { u8 unk0[0x2A]; u16 unk2A; } EffectOwner;
typedef struct EffectMotion { u32 unk0,frameCount; } EffectMotion;
typedef struct EffectResource {
    u32 unk0,unk4; u8 unk8[8]; EffectParameters *parameters;
    u8 unk14[0xC]; EffectTexture *unk20; char unk24[0x14]; EffectTask *unk38;
} EffectResource;
typedef void *(*EffectCallback)(void *, void *);
typedef struct EffectContext {
    u32 unk0; EffectTask *unk4; EffectWork *unk8; s16 unkC,unkE; s32 unk10;
    s16 unk14,unk16,unk18; u8 unk1A[4]; s16 unk1E; u8 unk20[0x28];
    EffectWordVec unk48; u8 unk54[0x18]; u32 unk6C,unk70,unk74;
    u8 unk78[0xC]; EffectNode *unk84,*unk88,*unk8C;
    u32 unk90,unk94; u8 unk98[0x40]; u32 unkD8; u8 unkDC[4];
    u32 unkE0; u8 unkE4[0x40]; u32 unk124; u8 unk128[4]; u32 unk12C;
    u8 unk130[0x40]; u32 unk170; u8 unk174[4]; u32 unk178,unk17C,unk180;
    u8 unk184[0x18]; f32 unk19C; u32 unk1A0; u8 unk1A4[0xBC];
    EffectCallback unk260[47],unk31C;
} EffectContext;
typedef struct EffectQuad {
    f32 width,height; s16 textureFrame,unkA; s32 unkC,unk10;
    EffectColor color; s16 scrollU,scrollV; EffectTexture *texture;
} EffectQuad;
typedef struct EffectDrawState { u32 unk0[7]; s32 unk1C,unk20; u32 unk24; } EffectDrawState;
typedef struct EffectParticle {
    EffectVec localPosition; s32 unkC,heading,unk14; EffectAngles orientation;
    f32 speed,acceleration; s32 orbitStep; s16 age,textureTicks; s32 textureIndex;
    EffectMatrix emitterMatrix; f32 clipRadius,clipRadiusStep;
} EffectParticle;
typedef struct EffectParticleEmitterController {
    u32 flags; f32 speedRandomRange,accelerationRandomRange; s32 orbitAcceleration,pitch; s16 fadeInFrames,lifetime,fadeOutFrames,orientationMode;
    f32 fadeInStep,fadeOutStep,scaleRatio; s32 textureFrameCount; u32 *textureFrames; f32 verticalSpeedFactor,radialSpeedFactor; s32 rollStep;
    f32 alphaFactor; EffectQuad sprite; EffectDrawState drawState;
    EffectParticle particleTemplate;
} EffectParticleEmitterController;
typedef struct EffectPoint { EffectVec position; s32 angle,spawnDelay; f32 arcDegrees; } EffectPoint;
typedef struct EffectPool { EffectTask **tasks; u32 count; } EffectPool;
typedef struct EffectColorOffsets { f32 alpha,red,green,blue; } EffectColorOffsets;
struct EffectWork {
    u8 unk0[0x14]; s32 unk14,flags; EffectColorOffsets colorOffsets; u32 unk2C;
    s32 unk30,unk34; EffectVec position; EffectAngles angles;
    EffectVec scale,scaleModifier; EffectAngles matrixAngles; u8 unk74[0x34]; u8 unkA8[0xC]; EffectVec attachmentOffset; EffectAngles attachmentAngles; u8 unkCC[0x18]; EffectNode *modelNode;
    EffectMotion *motion; u32 unkEC; u8 unkF0[0x10]; EffectTexture *texture;
    u8 unk104[0x18]; EffectVec animatedScale,animationOffset; u8 unk134[0x38]; u8 unk16C; u8 unk16D[9]; u16 unk176,unk178,unk17A; u8 unk17C[8]; s32 unk184;
    u8 unk188[4]; f32 motionFrame,motionSpeed; u32 unk194,unk198; s32 unk19C;
    u8 unk1A0[0x18]; EffectOwner *unk1B8; void *unk1BC;
    u8 unk1C0[8]; EffectResource *resource; u8 unk1CC[0xC];
    EffectContext *context; u32 unk1DC; u8 unk1E0[0xC]; s8 unk1EC;
    u8 unk1ED[0xD]; s8 startPending,stopPending; s16 remainingFrames,processedParticles; u8 unk200[2]; s16 initialSpawnDelayRange;
    s16 scrollStepU,scrollStepV,scrollU,scrollV; EffectAngles worldAngles; u8 unk218[4]; u8 unk21C,motionEndState; u8 unk21E[0xE]; u16 emissionPointCount;
    u8 unk22E[4]; s16 unk232; u8 unk234[2]; u16 poolCapacity,poolSlot,unk23A; u8 unk23C[0x10]; EffectVec worldPosition;
    f32 spawnRadiusRandomRange; EffectPoint *unk25C; void *unk260;
    EffectPool *taskPool; void *unk268; u8 unk26C,unk26D[3];
};

#ifdef __MWERKS__
typedef char EffectVertexSize[sizeof(EffectVertex)==0x18 ? 1 : -1];
typedef char EffectPointSize[sizeof(EffectPoint)==0x18 ? 1 : -1];
typedef char EffectResourceSize[sizeof(EffectResource)==0x3C ? 1 : -1];
typedef char EffectDrawStateSize[sizeof(EffectDrawState)==0x28 ? 1 : -1];
typedef char EffectFactorsSize[sizeof(EffectColorOffsets)==0x10 ? 1 : -1];
typedef char EffectContextSize[sizeof(EffectContext)==0x320 ? 1 : -1];
typedef char EffectQuadSize[sizeof(EffectQuad)==0x20 ? 1 : -1];
typedef char EffectParticleSize[sizeof(EffectParticle)==0x80 ? 1 : -1];
typedef char EffectControllerSize[sizeof(EffectParticleEmitterController)==0x108 ? 1 : -1];
typedef char EffectWorkSize[sizeof(EffectWork)==0x270 ? 1 : -1];
#endif


typedef struct EffectModelController {
    u32 flags; s32 textureFrameCount; u32 *textureFrames; s32 age,textureTicks,textureIndex; f32 radialOffset;
    EffectVec unk1C; EffectVec basePosition; EffectAngles baseAngles; EffectVec position;
    EffectAngles angles; u8 unk58[0xC]; EffectAngles accumulatedAngles; EffectQuad sprite;
    EffectDrawState drawState; EffectVec translationStep; u16 translationStart,translationEnd;
    EffectAngles rotationStep; s16 rotationStart,rotationEnd; EffectVec scaleStep1; s16 scaleStart1,scaleFrames1;
    EffectVec scaleStep2; s16 scaleStart2,scaleFrames2; s8 billboardMode; u8 spriteAlpha; s16 lifetime,fadeInStart,fadeOutStart;
    s16 fadeInFrames,fadeOutFrames; f32 fadeInStep,fadeOutStep; s16 trailStart,trailEnd,trailFadeFrames,trailDelay,trailSpawnTicks,trailSpawnInterval;
    EffectWordColor trailFogColor; f32 trailFogDistance,trailAlphaFactor;
} EffectModelController;
typedef struct EffectTrail {
    EffectVec position; EffectAngles angles; EffectVec scale; f32 alpha,alphaStep;
    s16 textureIndex,remainingFrames; f32 motionFrame; struct EffectTrail *next;
} EffectTrail;
void eff_smoke3clip(EffectTask *);
void eff_putmodelEx(EffectTask *);
void effModel3ChildTask(EffectTask *);
void eff_putmodel3(EffectTask *);
void effSmoke3ParticleTask(EffectTask *);
void eff_smoke3(EffectTask *);
void eff_motLight(EffectTask *);
void effConfigureModelExColor(EffectWork *,EffectModelController *);
void effAdvanceModelExLifetimeAndMotion(EffectWork *,EffectModelController *);
void effDrawModelTrail(EffectWork *,EffectModelController *);
void effDrawSpriteTrail(EffectWork *,EffectModelController *);
void effDrawModelExWithTrail(EffectWork *,EffectModelController *);
void effDrawModelExSpriteWithTrail(EffectWork *,EffectModelController *);
void effUpdateModelExAnimation(EffectWork *,EffectModelController *);
void effInitModelExController(EffectWork *,EffectModelController *);
void effConfigureModel3Sprite(EffectWork *,EffectModelController *);
void effLoadModel3AnimationParameters(EffectWork *,EffectModelController *);
void effResetModelExAnimation(EffectTask *,EffectModelController *);
void effResetModel3ChildController(EffectTask *,EffectModelController *);
void effUpdateModelExActive(EffectTask *,EffectWork *);
void effUpdateModelExIdle(EffectTask *,EffectWork *);
void effInitModelExTask(EffectTask *,EffectWork *);
void effUpdateModel3Animation(EffectWork *,EffectWork *,EffectModelController *);
void effDrawSmokeParticle(EffectWork *,EffectWork *);
void effFreeWorkBuffers(EffectWork *);
void effResetEmissionPoints(EffectWork *);
void effMotLightCreate(EffectWork *);
void effResetLightAnimation(EffectWork *);
void effVecRotateXZAroundPoint(EffectVec *,EffectVec *,s32);
void effInitParticleFromEmitterTemplate(EffectParticleEmitterController *,EffectParticle *);
void effInitSmokeEmitterController(EffectWork *,EffectParticleEmitterController *);
void effLightTrackSample(s32,EffectVec *,f32 *);
s32 effUsesSpriteParticle(EffectWork *);
s32 effOffsetPointRadially(EffectVec *,EffectVec *,s32,f32);


void motionSetSecondaryByIndex(EffectWork *,s32);
void motionSetByIndex(EffectWork *,s32,f32);
EffectTask *effCreateParticleTask(EffectTask *,void (*)(EffectTask *),u16,EffectResource *);
EffectTask *effFindReusableTask(EffectPool *,s32);
s16 taskPoolInsertFirstFree(EffectPool *,EffectTask *,u16);
EffectPool *effAllocTaskPool(s32);
u8 effColorFloatToByte(f32);
f32 effColorByteToFloat(u8);
u8 effSignedColorFloatToByte(f32);
void taskRunList(EffectTask *);
void effClearTaskCallback(EffectTask *);
void effDestroyTaskPool(EffectPool *,u16);
void effInitParameterFlags(EffectWork *);
void attachWorkToTargetNode(EffectWork *);
void updateWorkWorldTransform(EffectWork *);
/* [V] 800A10A8-10C0 never reads the forwarded third argument. */
s32 effGetTextureFrameDuration(u32 *,s32,s32);
s32 effGetTextureFrameId(u32 *,s32,s32);
void vecExtendFromOrigin(EffectVec *,EffectVec *,f32);
void effMatrixToAnglesZYX(EffectMatrix *,EffectAngles *);
void effCopyCameraAnglesMasked(EffectVec *,EffectAngles *,s32);
u32 *effGetParameterWord(EffectWork *,s32);
s32 effCountTextureFrameEntries(EffectWork *,s32);
void effDrawTexturedSpriteStrip(EffectQuad *,EffectVec *,EffectAngles *,u16);
void effDrawSpriteQuad(EffectQuad *,EffectVec *,EffectAngles *);
void effDrawOrientedSprite(EffectQuad *,EffectVec *,EffectAngles *,s32,EffectVec *,u16,s32);
void *effScriptDrawNoOp(void *,void *);
void *effFinishEffectCycle(void *,void *);
void effUpdateAttachmentFromParameters(EffectWork *,EffectContext *);
void effSmoke3ClipParticleTask(EffectTask *);
void actorRestartMotionById(s32,EffectWork *,f32);
s32 motionSampleTranslationRotationAtFrame(EffectMotion *,EffectVec *,EffectAngles *,f32);
f64 pow(f64,f64);


typedef struct EffectArea { u32 unk0; s32 unk4; } EffectArea;
extern EffectArea lbl_80311AC0;
extern EffectValue lbl_802B1168[128];
extern EffectVec lbl_802B11BC,lbl_802B11C8,lbl_802B11D4,lbl_802B127C;
extern EffectValue lbl_80311970[16];
extern EffectVec lbl_803119E0;
extern f32 lbl_80348F70,lbl_80348F74,lbl_80348F78,lbl_80348F7C,lbl_80348F80,lbl_80348F84,lbl_80348F88,lbl_80348F90,lbl_80348F94;
extern f64 lbl_80348F98;
extern f32 lbl_80346788,lbl_8034678C;
extern s32 lbl_80347530;
extern char lbl_802B1294[],lbl_802B12BC[],lbl_802B12E0[];


/* [V] Light animation allocation is 0x1E0, key stride 0x24; accesses in
 * 800C0368/800C04D8/eff_motLight. Tracks share the original flat key arena,
 * including writes across an eight-key channel boundary. */
typedef struct EffectLight {
    u8 type,unk1,count,unk3; s32 restore; u32 duration[9],total;
    EffectVec position[9]; u8 unk9C[0xD8]; f32 a[9],b[9]; EffectColor color[9];
} EffectLight;
typedef struct EffectLightKey {
    u32 duration; f32 a,b; EffectVec position,color;
} EffectLightKey;
typedef struct EffectLightDefault {
    EffectVec position; f32 a,b; EffectVec color; u8 unk20[8];
} EffectLightDefault;
typedef struct EffectLightDefaults {
    u8 unk0[0x30]; EffectVec spotPosition; f32 spotA,spotB; EffectVec spotColor;
    u8 unk50[0xE4]; EffectVec ambientColor; u8 unk140[8];
    EffectVec directionPosition; u8 unk154[8]; EffectVec directionColor; u8 unk168[8];
    EffectLightDefault point[4];
} EffectLightDefaults;
typedef union EffectLighting {
    /* [V] C038C/C0390 also address slot 7 when a type-5 light passes
     * index 4. This view preserves that overlap with the following words. */
    struct { u8 unk0[0xC84]; u16 count[8]; u32 frame[8]; } interpolation;
    struct {
        u8 unk0[0xC68]; s32 active[7]; u16 count[7],unkC92;
        u32 frame[7],total[7];
    } control;
    /* [V] The original 0x1920-byte object leaves 88 complete 0x24-byte
     * records after CC0. C0368 can address records beyond the usual tracks
     * through overlapping count/frame state; keep that storage in this view. */
    struct { u8 unk0[0xCC0]; EffectLightKey key[88]; } tracks;
    struct {
        u8 unk0[0x14AC]; s32 enabled[7]; u8 mode[8]; s32 transformed[7]; EffectVec position[7];
    } transform;
} EffectLighting;
extern EffectLighting lbl_8030CEA0;
extern EffectLightDefaults lbl_8030E830;

#ifdef __MWERKS__
typedef char EffectModelControllerSize[sizeof(EffectModelController)==0x124 ? 1:-1];
typedef char EffectLightSize[sizeof(EffectLight)==0x1E0 ? 1:-1];
typedef char EffectLightKeySize[sizeof(EffectLightKey)==0x24 ? 1:-1];
typedef char EffectLightDefaultSize[sizeof(EffectLightDefault)==0x28 ? 1:-1];
typedef char EffectLightingSize[sizeof(EffectLighting)==0x1920 ? 1:-1];
#endif

#endif
