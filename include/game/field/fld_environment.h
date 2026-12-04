#ifndef GAME_FIELD_FLD_ENVIRONMENT_H
#define GAME_FIELD_FLD_ENVIRONMENT_H

#include "types.h"

/* [V] Field widths and record strides checked in 800D2048-800D3598.
 * [I] Original declarations and unlisted field meanings remain unknown. */
typedef struct fldEnvColor { u8 r, g, b, a; } fldEnvColor;
typedef struct fldEnvIdList { s32 count; s32 ids[1]; } fldEnvIdList;
typedef struct fldEnvMapRecord {
    u32 index, id;
    u8 unk8[4];
    fldEnvIdList *visibleRecords, *linkedSightIds;
    u8 unk14[0x20];
    s32 visibilityGeneration;
    u8 unk38[0x30];
} fldEnvMapRecord;
typedef struct fldEnvMapGroup {
    s32 count;
    fldEnvMapRecord *records;
} fldEnvMapGroup;
typedef struct fldEnvGroupNode {
    u8 unk0[4];
    fldEnvMapGroup *group;
    u8 unk8[0x28];
    struct fldEnvGroupNode *next;
} fldEnvGroupNode;
typedef struct fldEnvState {
    s8 enabled, fogEnabled, usePlayerSource, unk3;
    s16 visibilityEnabled, visibilityFilterActive;
    u32 backgroundColorA, backgroundColorB, fogColor;
    u8 unk14[4];
    f32 fogNear, fogStartLevel, fogFar, fogEndLevel;
    u16 sourceId, sightId;
    fldEnvMapRecord *sourceRecord, *sightRecord;
    fldEnvMapGroup *sourceGroup, *sightGroup;
    s32 visibilityGeneration;
} fldEnvState;
typedef struct fldEnvShakeState {
    s16 verticalMode, horizontalMode;
    f32 verticalAmplitude, verticalTarget, verticalDecay;
    s32 verticalPhase, verticalPhaseStep, verticalFadeFrames;
    f32 horizontalAmplitude, horizontalTarget, horizontalDecay;
    s32 horizontalPhase, horizontalPhaseStep, horizontalFadeFrames;
} fldEnvShakeState;
typedef struct fldEnvFogTransitionState {
    volatile u32 packedColor;
    u8 unk4[4];
    f32 red, green, blue;
    u8 unk14[4];
    f32 targetRed, targetGreen, targetBlue;
    s32 colorFrames;
    f32 nearDistance, targetNearDistance, startLevel, targetStartLevel, farDistance, targetFarDistance, endLevel, targetEndLevel;
    s32 rangeFrames;
} fldEnvFogTransitionState;
typedef struct fldEnvActorView {
    u8 unk0[0x184];
    s32 hiddenBySight;
    u8 unk188[0x30];
    struct { u8 unk0[0x2A]; u16 unk2A; } *groundInfo;
    u8 unk1BC[0xC];
    fldEnvMapRecord *mapRecord;
} fldEnvActorView;

#ifdef __MWERKS__
typedef char fldEnvMapRecordSize[sizeof(fldEnvMapRecord) == 0x68 ? 1 : -1];
typedef char fldEnvStateSize[sizeof(fldEnvState) == 0x40 ? 1 : -1];
typedef char fldEnvShakeStateSize[sizeof(fldEnvShakeState) == 0x34 ? 1 : -1];
typedef char fldEnvFogTransitionStateSize[sizeof(fldEnvFogTransitionState) == 0x4C ? 1 : -1];
#endif

void disableFog(void);
void fogSetColorAndDistance(u32 color, f32 distance);
void fogDisableForDraw(void);
void fogApplyCurrentSettings(void);
void fldStartDecayingVerticalShake(s32 initialPhase, s32 periodFrames, f32 amplitude, f32 decay);
void fldStartHorizontalShakeFade(s32 frames, s32 periodFrames, f32 startAmplitude, f32 targetAmplitude);
void fldStartVerticalShakeFade(s32 frames, s32 periodFrames, f32 startAmplitude, f32 targetAmplitude);
void fogStartLevelTransition(s32 frames, f32 targetStartLevel, f32 currentStartLevel, f32 targetEndLevel, f32 currentEndLevel);
void fogSetLevels(f32 startLevel, f32 endLevel);
void fogStartRangeTransition(s32 frames, f32 nearDistance, f32 farDistance);
void fogStartColorTransition(u32 color, s32 frames);
void fogUpdateTransitions(void);
s32 fldEnvUpdateActorVisibility(fldEnvActorView *work);
void fldEnvStampVisibleRecords(s32 generation, fldEnvMapGroup *group, fldEnvIdList *ids);
void fldEnvInitGroupVisibility(fldEnvMapGroup *group);
s32 fldEnvDetachGroup(fldEnvMapGroup *group);
void fldEnvSetSourceId(u16 sourceId);
void fogSetPendingRange(f32 nearDistance, f32 farDistance);
void fogSetPendingColor(u32 color);
void fldEnvSetPlayerSourceEnabled(s8 enabled);
void fldEnvSetVisibilityEnabled(s8 enabled);
void fogSetPendingEnabled(s8 enabled);
void fldEnvSetEnabled(s8 enabled);
void fldEnvSelectSightRecords(void);
void fldEnvUpdate(void);
void fldEnvInit(void);

#endif
