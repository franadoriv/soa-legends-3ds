#ifndef GAME_EFFECT_EFF_PARTICLE_TASKS_H
#define GAME_EFFECT_EFF_PARTICLE_TASKS_H
#include "types.h"

/* [I] Local layout names; [V] widths/offsets are the loads and stores in
 * 800A619C-800AE000. Configuration words have effect-specific integer/float
 * interpretations; no configuration contents are defined here. */
typedef struct EffectWork EffectWork;
typedef struct EffectTask EffectTask;
typedef struct EffectTexture EffectTexture;
typedef struct EffectPool EffectPool;
typedef struct EffectVec { f32 x, y, z; } EffectVec;
typedef struct EffectScreen { f32 x, y; } EffectScreen;
typedef struct EffectAngles { s32 x, y, z; } EffectAngles;
typedef struct EffectMatrix { f32 m[4][4]; } EffectMatrix;
typedef union EffectParameterWord { u32 u; s32 s; f32 f; } EffectParameterWord;
typedef struct EffectParameters {
    EffectParameterWord wordCount;
    EffectParameterWord unk4;
    EffectParameterWord unk8;
    EffectParameterWord unkC;
    EffectParameterWord unk10;
    EffectParameterWord unk14;
    EffectParameterWord unk18;
    EffectParameterWord unk1C;
    EffectParameterWord unk20;
    EffectParameterWord unk24;
    EffectParameterWord unk28;
    EffectParameterWord unk2C;
    EffectParameterWord unk30;
    EffectParameterWord unk34;
    EffectParameterWord unk38;
    EffectParameterWord unk3C;
    EffectParameterWord unk40;
    EffectParameterWord unk44;
    EffectParameterWord unk48;
    EffectParameterWord unk4C;
    EffectParameterWord unk50;
    EffectParameterWord unk54;
    EffectParameterWord unk58;
    EffectParameterWord unk5C;
    EffectParameterWord unk60;
    EffectParameterWord unk64;
    EffectParameterWord unk68;
    EffectParameterWord unk6C;
    EffectParameterWord unk70;
    EffectParameterWord unk74;
    EffectParameterWord unk78;
    EffectParameterWord unk7C;
    EffectParameterWord unk80;
    EffectParameterWord unk84;
    EffectParameterWord unk88;
    EffectParameterWord unk8C;
    EffectParameterWord unk90;
    EffectParameterWord unk94;
    EffectParameterWord unk98;
    EffectParameterWord unk9C;
    EffectParameterWord unkA0;
    EffectParameterWord unkA4;
    EffectParameterWord unkA8;
    EffectParameterWord unkAC;
    EffectParameterWord unkB0;
    EffectParameterWord unkB4;
    EffectParameterWord unkB8;
    EffectParameterWord unkBC;
    EffectParameterWord unkC0;
    EffectParameterWord unkC4;
    EffectParameterWord unkC8;
    EffectParameterWord unkCC;
    EffectParameterWord unkD0;
    EffectParameterWord unkD4;
    EffectParameterWord unkD8;
    EffectParameterWord unkDC;
    EffectParameterWord unkE0;
    EffectParameterWord unkE4;
    EffectParameterWord unkE8;
    EffectParameterWord unkEC;
    EffectParameterWord unkF0;
    EffectParameterWord unkF4;
    EffectParameterWord unkF8;
    EffectParameterWord unkFC;
    EffectParameterWord unk100;
    EffectParameterWord unk104;
} EffectParameters;
typedef struct EffectConfig {
    u8 unk0[0x10]; EffectParameters *parameters;
} EffectConfig;
typedef void *(*EffectCallback)(void *, void *);
typedef struct EffectScript {
    u8 unk0[4]; EffectTask *task; u8 unk8[0x170]; s32 attachmentState;
    u8 unk17C[0x24]; s32 hidden; u8 unk1A4[0xBC];
    EffectCallback drawCallback; u8 unk264[0xB8]; EffectCallback cleanupCallback;
} EffectScript;
typedef struct EffectTextureInfo { u8 unk0[8]; u32 unk8; } EffectTextureInfo;
struct EffectTexture { EffectTextureInfo *entries; u32 count; };
typedef struct EffectMotion { u32 unk0, frameCount; } EffectMotion;
struct EffectTask {
    void (*callback)(EffectTask *); EffectTask *next, *parent, *children;
    u32 workSize; s32 unk14; u8 flags, state, unk1A, priority;
    u8 unk1C[4]; f32 sortDepth; EffectWork *work; u8 unk28[0x18];
};
struct EffectWork {
    f32 unk0, unk4, unk8; u8 unkC[0xC]; s32 flags; f32 alphaOffset;
    u8 unk20[0xC]; s32 renderMode, blendSource, blendDestination;
    f32 positionX, positionY, positionZ; s32 rotationX, rotationY, rotationZ;
    f32 scaleX, scaleY, scaleZ, motionScaleX, motionScaleY, motionScaleZ;
    u8 unk68[0x4C]; f32 localPositionX, localPositionY, localPositionZ; s32 localRotationX, localRotationY, localRotationZ;
    u8 unkCC[0x18]; void *model; EffectMotion *motion; u8 unkEC[0x14];
    EffectTexture *texture; u8 unk104[0x68]; u16 localTransform, unk16E;
    u16 unk170, unk172, unk174, drawFlags; s16 unk178; u16 unk17A;
    u8 unk17C[8]; s32 drawSuppressed; u32 unk188; f32 motionFrame, motionSpeed;
    u32 unk194; s32 motionEnded, blendDisabled; u8 unk1A0[0x28];
    EffectConfig *config; u8 unk1CC[0xC]; EffectScript *script;
    u8 unk1DC[0x10]; s8 groundId; u8 unk1ED[0xD]; u8 needsReset, cycleComplete;
    s16 unk1FC; u16 unk1FE; s16 unk200, unk202, unk204, unk206, scrollU, scrollV;
    s32 worldRotationX, worldRotationY, worldRotationZ, unk218; u8 unk21C, motionEndState; u8 unk21E[0xE];
    u16 unk22C, unk22E, unk230, childCount, unk234, poolCapacity; u16 poolIndex;
    u8 unk23A[0x12]; f32 worldPositionX, worldPositionY, worldPositionZ, unk258;
    void *unk25C, *effectData; EffectPool *taskPool; u32 unk268; u8 scriptEnabled;
};
typedef struct EffectColor { u8 a, r, g, b; } EffectColor;
typedef struct EffectTrailPoint { f32 x, y, z; f32 unkC; u32 unk10; } EffectTrailPoint;
typedef struct EffectTrail {
    EffectTrailPoint *points; s32 finished, pointCount, lifetime, age; u8 unk14[8];
    f32 velocityX, velocityY, velocityZ, gravityVelocity, spreadFactor; u8 unk30, red, green, blue;
    f32 redStep, greenStep, blueStep;
} EffectTrail;
typedef struct EffectGeometry { EffectVec *positions; EffectColor *colors; void *uv; s32 count; } EffectGeometry;
typedef struct EffectDraw { EffectGeometry *geometry; u32 vertexCount, primitiveFlags, unkC; } EffectDraw;
typedef struct EffectBillboard {
    f32 width, height; u16 textureFrame; u8 unkA[2]; u32 premultiply, colored;
    u8 alpha; u8 unk15[3]; s16 scrollU, scrollV; EffectTexture *texture;
} EffectBillboard;
typedef struct EffectRenderState { u8 unk0[0x1C]; s32 blendSource, blendDestination, renderMode; } EffectRenderState;
typedef struct EffectAnimation {
    EffectTask *parentTask; s32 loopTexture; EffectTexture *texture; s32 textureFrameCount;
    u32 *textureFrames; u32 age; s32 textureFrameTimer, textureFrameIndex; f32 baseWidth, baseHeight; u32 unk28;
} EffectAnimation;
typedef struct EffectParticle {
    u16 *childCount; EffectVec *origin; EffectAngles *originRotation;
    f32 offsetX, offsetY, offsetZ; u8 unk18[0xC];
    f32 speed, speedSpread, acceleration, accelerationSpread; s32 unk34, unk38, orbitAngle, orbitStep, launchAngleDegrees;
    s32 fadeInFrames, lifetime, fadeOutFrames; f32 scaleFactor; s32 loopTexture; EffectTexture *texture;
    s32 textureFrameCount; u32 *textureFrames; s32 age, textureFrameTimer, textureFrameIndex; f32 unk74, unk78;
} EffectParticle;
typedef struct EffectEmitter { f32 x, y, z; u32 unkC; s32 spawnTimer; u32 unk14; } EffectEmitter;
typedef struct EffectQuadVertex { f32 x, y; EffectColor color; } EffectQuadVertex;
typedef struct EffectQuad {
    u8 unk0[8]; u16 textureFrame; u8 alpha, unkB;
    EffectQuadVertex vertices[4]; s16 scrollU, scrollV; EffectTexture *texture;
} EffectQuad;
typedef struct EffectArea { u32 unk0; s32 sceneId; } EffectArea;
typedef struct EffectTransformDefaults {
    EffectVec smokeOrigin; u8 unkC[0x6C]; EffectVec putModelOffset; EffectAngles putModelRotation; EffectVec putModelWorldOffset;
    EffectVec putModel2Offset, putModel2Scale; EffectAngles putModel2Rotation; EffectVec motionPosition;
    EffectAngles motionRotation; EffectVec motionScale, putModel2WorldOffset;
} EffectTransformDefaults;
typedef char EffectWorkSize[(sizeof(EffectWork)==0x270)?1:-1];
typedef char EffectTrailSize[(sizeof(EffectTrail)==0x40)?1:-1];
typedef char EffectGeometrySize[(sizeof(EffectGeometry)==0x10)?1:-1];
typedef char EffectBillboardSize[(sizeof(EffectBillboard)==0x20)?1:-1];
typedef char EffectEmitterSize[(sizeof(EffectEmitter)==0x18)?1:-1];
typedef char EffectQuadSize[(sizeof(EffectQuad)==0x44)?1:-1];
typedef char EffectParticleSize[(sizeof(EffectParticle)==0x7C)?1:-1];
void effSparkTrailTask(EffectTask *);
void effPutModel2ChildTask(EffectTask *);
void effPutModelChildTask(EffectTask *);
void effSmoke2ParticleTask(EffectTask *);
void effSmokeParticleTask(EffectTask *);
void eff_Sprite2D(EffectTask *);
void eff_sparcAnim(EffectTask *);
void effSpawnSparkTrailTask(EffectTask *);
void eff_sparcLine(EffectTask *);
void eff_putmodel2(EffectTask *);
void eff_putmodel(EffectTask *);
void eff_smoke2(EffectTask *);
void eff_smoke(EffectTask *);
void effUpdatePutModel2Animation(EffectWork *, EffectAnimation *);
void effUpdatePutModelAnimation(EffectWork *, EffectAnimation *);
void *effFinishEffectCycle(void *, void *);
void *effScriptDrawNoOp(void *, void *);
void effInitPutModel2Work(EffectWork *);
void *effFinishPutModelChild(void *, void *);
void effInitSmoke2Emitters(EffectWork *, EffectParticle *);
void *effResetSmokeEmission(void *, void *);
void *effEmitSmokeFromActor(void *, void *);
void effParticleCopyRandomized(EffectParticle *, EffectParticle *);
void effInitSmokeEmitters(EffectWork *, EffectParticle *);
/* [V] Original R3 is retained on no-call paths and forwarded on call paths;
 * these word returns require compatible shared DCA8/A0028 declarations. */
void effUpdateAttachmentFromParameters(EffectWork *, EffectScript *);
void effInitAttachmentFromParameters(EffectWork *);
#endif
