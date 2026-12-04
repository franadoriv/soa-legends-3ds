#ifndef GAME_FIELD_FLD_MOTION_TASKS_H
#define GAME_FIELD_FLD_MOTION_TASKS_H

#include "game/task.h"

/* [V] Field widths, the 0x10-byte step stride and option layout checked in
 * 80107C24-80108828. [I] Original declarations and unused fields remain open. */
typedef struct fldMotionTaskVector { f32 x,y,z; } fldMotionTaskVector;
typedef struct fldMotionTaskAngles { s32 x,y,z; } fldMotionTaskAngles;
typedef struct motloopSequenceStep { s32 delayFrames,motionIndex,speedPercent,repeatCount; } motloopSequenceStep;
typedef struct motloopSequence {
    s32 unk0,unk4,stepCount;
    motloopSequenceStep steps[1];
} motloopSequence;
typedef struct fldMotionTaskParameters {
    s32 optionCount;
    u8 unk4[0x20];
    motloopSequence callbackOptions;
} fldMotionTaskParameters;
typedef struct fldMotionTaskMotion { u32 keyData,frameCount; } fldMotionTaskMotion;
typedef struct fldMotionTaskMotionTable { s32 count; void *entries[1]; } fldMotionTaskMotionTable;
typedef struct fldMotionTaskResource {
    u32 unk0,id;
    u8 unk8[8];
    fldMotionTaskParameters *parameters;
    u8 unk14[8];
    fldMotionTaskMotionTable *motions;
} fldMotionTaskResource;
typedef struct motloopSavedState { s32 taskState; } motloopSavedState;
typedef struct fldMotionTaskWork {
    u32 unk0,unk4;
    u8 unk8[0xAC];
    fldMotionTaskVector pivotTranslation;
    fldMotionTaskAngles pivotRotation;
    u8 unkCC[0x18];
    void *model;
    fldMotionTaskMotion *motion;
    u8 unkEC[0x80];
    s16 usePivotTransform;
    u8 unk16E[0xC];
    u16 objectId;
    u8 unk17C[4];
    s32 stepDelayFrames;
    u8 unk184[8];
    f32 motionFrame,motionSpeed;
    u8 unk194[4];
    s32 motionWrapped;
    u8 unk19C[0x2C];
    fldMotionTaskResource *resource;
    u8 unk1CC[0x30];
    s16 uvOffsetMode,uOffset,vOffset;
    u8 unk202[0xA];
    s32 stepIndexOrCompletionFlag,repeatsRemaining;
    u8 unk214[0x28];
    s32 savedTaskState;
    u8 unk240[0xC];
    f32 playbackSpeed;
    u8 unk250[0xC];
    motloopSequence *motionSequence;
} fldMotionTaskWork;

#ifdef __MWERKS__
typedef char fldMotionTaskWorkSize[sizeof(fldMotionTaskWork)==0x260 ? 1 : -1];
typedef char motloopSequenceStepSize[sizeof(motloopSequenceStep)==0x10 ? 1 : -1];
#endif

s32 motloopAdvanceSequence(fldMotionTaskWork *);
s32 motloopApplyTaskRequest(UnkTask *);
void motloopInit(UnkTask *);
void motloop(UnkTask *);
s8 onemotionInitFromTaskData(fldMotionTaskWork *);
void onemotion(UnkTask *);
void modlight(UnkTask *);

#endif
