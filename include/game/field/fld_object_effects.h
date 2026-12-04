#ifndef GAME_FIELD_FLD_OBJECT_EFFECTS_H
#define GAME_FIELD_FLD_OBJECT_EFFECTS_H

#include "game/task.h"

/* [V] Constants checked in this unit's reference .sdata2. */
extern __declspec(section ".sdata2") const f32 fldObjectZero;
extern __declspec(section ".sdata2") const f32 fldObjectPercentDivisor;
extern __declspec(section ".sdata2") const f32 fldObjectRandomUnitScale;

/* [V] Access widths and offsets checked in 80101E64-80107C24.
 * [I] Partial types retain unknown names; unused fields remain open. */
typedef struct fldObjectVec3 { f32 x,y,z; } fldObjectVec3;
typedef union fldObjectAngles3 {
    struct { s32 x,y,z; } fields;
    s32 axis[3];
} fldObjectAngles3;
typedef struct fldObjectParameters {
    s32 count;
    u32 unk4,unk8,unkC;
    s32 sortOrder;
    u32 renderFlags,unk18,unk1C,unk20;
    s32 unk24;
    u32 unk28,unk2C,unk30,unk34,unk38,unk3C,unk40,unk44;
    u32 unk48,unk4C,unk50,unk54;
} fldObjectParameters;
typedef struct fldObjectTextureList { void *textures; u32 count; } fldObjectTextureList;
typedef struct fldObjectMotion { u32 dataAddress,frameCount; } fldObjectMotion;
typedef struct fldObjectMotionList { u32 count; void *entries[1]; } fldObjectMotionList;
typedef struct fldObjectRecord {
    u32 index,id;
    u8 unk8[8];
    fldObjectParameters *parameters;
    u8 unk14[8];
    fldObjectMotionList *motions;
    fldObjectTextureList *textures;
    u8 unk24[0x20];
    fldObjectVec3 position;
    u8 unk50[0xC];
    fldObjectVec3 scale;
} fldObjectRecord;
typedef struct fldObjectGroundContact {
    u8 unk0[0x24];
    u16 surfaceFlags;
    u8 unk26[4];
    u16 objectId;
} fldObjectGroundContact;
typedef struct fldObjectFrameSequence {
    u16 current,count;
    u32 *table;
    s32 wrapped;
    s16 cursor,timer,delay;
} fldObjectFrameSequence;
typedef struct fldObjectTileSize { s16 width,height; } fldObjectTileSize;
typedef struct fldObjectWork {
    u8 unk0[0x1C];
    f32 fadeOffset;
    u8 unk20[0x18];
    fldObjectVec3 position;
    fldObjectAngles3 rotation;
    fldObjectVec3 scale,movement;
    fldObjectAngles3 angularStep;
    s16 cameraPriority;
    u8 unk76[0x3E];
    fldObjectVec3 translationOffset;
    fldObjectAngles3 rotationOffset;
    u8 unkCC[0x18];
    void *model;
    fldObjectMotion *motion;
    void *secondaryMotion;
    u8 unkF0[0x10];
    fldObjectTextureList *textureList;
    fldObjectVec3 referencePosition;
    u8 unk110[0xC];
    fldObjectVec3 scaleStep,endPosition;
    u8 unk134[0x34];
    s16 visibilityFadeState;
    u8 unk16A[2];
    s16 useOffsetTransform,billboardMode;
    u8 unk170[6];
    u16 drawMode,recordIndex;
    u8 unk17A[6];
    s32 ticksRemaining;
    u8 unk184[8];
    f32 motionFrame,motionSpeed;
    u8 unk194[4];
    s32 motionWrapped;
    u8 unk19C[0xC];
    f32 motionBlendStep;
    void *textureBinding;
    fldObjectFrameSequence *sequence;
    u8 unk1B4[4];
    fldObjectGroundContact *groundContact;
    void *collider;
    u8 unk1C0[8];
    fldObjectRecord *record;
    u8 unk1CC[0x20];
    s8 stopRequested;
    u8 unk1ED[2];
    s8 visibilityActive,visibilityLimit,visibilityTargetIndex;
    u8 unk1F2[0xA];
    s16 savedSequenceCursor;
    u8 unk1FE[0xE];
    s32 unk20C,unk210,unk214;
    u8 unk218[4];
    u8 unk21C,textureCount,firstTexture;
    u8 unk21F[0xD];
    u16 childSlot,childCount;
    u8 unk230[0x1C];
    f32 unk24C,unk250,bounceSpeed,gravityAcceleration;
    UnkTask **children;
} fldObjectWork;

#ifdef __MWERKS__
typedef char fldObjectWorkSize[sizeof(fldObjectWork)==0x260 ? 1 : -1];
#endif

void motmv(UnkTask *);
void fldFallingBallCalcTargetVelocity(fldObjectWork *,fldObjectVec3 *,fldObjectVec3 *);
void fldFallingBallReset(fldObjectWork *);
void tamaoti(UnkTask *);
void fldSnowChooseSpawnPosition(fldObjectWork *,fldObjectVec3 *);
UnkTask *fldSnowCreateParticleTask(UnkTask *,s32,s32);
void fldSnowParticleTask(UnkTask *);
void yuki(UnkTask *);
f32 vecProjectionRatio(fldObjectVec3 *,fldObjectVec3 *);
void hasi(UnkTask *);
void kagi(UnkTask *);
void wall(UnkTask *);
void rollmot(UnkTask *);
void rollax(UnkTask *);
void roll1(UnkTask *);
void fldSmokeStepAndDrawParticle(fldObjectWork *,UnkTask *);
void fldSmokeReadVelocity(fldObjectWork *,fldObjectVec3 *);
void fldSmokeInitParticle(fldObjectWork *);
void fldSmokeParticleTask(UnkTask *);
void fldSmokeStepVisibilityFade(fldObjectWork *);
void smoke1(UnkTask *);
s32 fldObjectStepTimedAnimation(fldObjectWork *);
void timingPmot(UnkTask *);
void pcharandever(UnkTask *);
void pcharand(UnkTask *);
void sndTaskPlayAfterDelay(UnkTask *);
void motrandse(UnkTask *);
void motrand(UnkTask *);
void pchangemot(UnkTask *);
s32 fldObjectInitTextureSequence(fldObjectWork *,fldObjectTileSize *,u32,u32,u32 *,fldObjectTextureList *);
void onepic(UnkTask *);

#endif
