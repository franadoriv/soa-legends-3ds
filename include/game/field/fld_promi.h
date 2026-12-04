#ifndef GAME_FIELD_FLD_PROMI_H
#define GAME_FIELD_FLD_PROMI_H

#include "game/task.h"

/* [V] Literal values checked against original object bytes and target loads. */
extern const f32 fldPromiParameterScale;
extern const f32 fldPromiLaunchHeightFactor;
extern const f32 fldPromiFlightTimeFactor;
extern const f32 fldPromiParticleMinSpeed;
extern const f32 fldPromiParticleSpeedRange;
extern const f32 fldPromiRandomUnitScale;
extern const f32 fldPromiParticleSpawnOffset;
extern const f32 fldPromiParticleTargetScale;
extern const f32 fldPromiParticleScaleTicks;
extern const f32 fldPromiFullTurn;
extern const f32 fldPromiZero;
extern const f32 fldPromiGravity;
extern const f32 fldPromiParticleSpinRange;
extern const f32 fldPromiParticleFadeTarget;
extern const f32 fldPromiSoundRadius;
extern const f32 fldPromiParticleBatchRange;

/* [V] Field widths/offsets follow 800CD270-800CE2B4 and its resource accesses.
 * [I] Original declarations and meanings of unnamed fields remain unknown. */
typedef struct fldPromiVector3 { f32 x, y, z; } fldPromiVector3;
typedef struct fldPromiAngles3 { s32 x, y, z; } fldPromiAngles3;
typedef struct fldPromiTextureBinding {
    u8 unk0[0x18];
    s16 frameCount;
} fldPromiTextureBinding;
typedef struct fldPromiFrameSequence { s16 currentFrame; } fldPromiFrameSequence;
typedef struct fldPromiParameters {
    u32 count;
    u8 unk4[0x20];
    s32 burstMotionSpeedPercent, launchIntervalTicks, launchHeightHundredths, targetXHundredths, targetYHundredths, targetZHundredths;
} fldPromiParameters;
typedef struct fldPromiAssetList { u32 count; void *entries[1]; } fldPromiAssetList;
typedef struct fldPromiRecord {
    u8 unk0[0x10];
    fldPromiParameters *parameters;
    fldPromiAssetList *models;
    u8 unk18[4];
    fldPromiAssetList *motions;
} fldPromiRecord;
typedef struct fldPromiWork {
    u8 unk0[0x1C];
    f32 fadeOffset;
    u8 unk20[0x18];
    fldPromiVector3 position;
    fldPromiAngles3 rotation;
    fldPromiVector3 scale, velocity;
    u8 unk68[8];
    s32 rollStep;
    u8 unk74[0x58];
    fldPromiVector3 emitterDirection;
    u8 unkD8[0xC];
    void *model, *motion, *secondaryMotion;
    u8 unkF0[0x10];
    void *textureList;
    fldPromiVector3 targetPosition;
    u8 unk110[0xC];
    fldPromiVector3 scaleStep;
    u8 unk128[0x34];
    f32 gravity;
    u8 unk160[0xE];
    s16 billboardMode;
    u8 unk170[8];
    u16 recordIndex;
    u8 unk17A[6];
    s32 ticksRemaining, hidden;
    u8 unk188[8];
    f32 motionSpeed;
    u8 unk194[4];
    s32 motionWrapped;
    u8 unk19C[0x10];
    fldPromiTextureBinding *textureBinding;
    fldPromiFrameSequence *frameSequence;
    u8 unk1B4[0x14];
    fldPromiRecord *record;
    u8 unk1CC[0x30];
    s16 activeBurstCount, activeProjectileCount, burstLayerIndex, attachmentIndex, unk204, particleVariantIndex;
    u8 unk208[4];
    s32 particleLaunchAngle;
    u8 unk210[0x3C];
    f32 particleSpeed;
} fldPromiWork;

#ifdef __MWERKS__
typedef char fldPromiWorkSize[sizeof(fldPromiWork) == 0x250 ? 1 : -1];
#endif

void fldPromiInitParticle(fldPromiWork *work);
void fldPromiParticleTask(UnkTask *task);
void fldPromiAnimatedAttachmentTask(UnkTask *task);
void fldPromiScrollingAttachmentTask(UnkTask *task);
void fldPromiProjectileTask(UnkTask *task);
void fldPromiBurstTask(UnkTask *task);
void promi(UnkTask *task);

#endif
