#ifndef GAME_EFFECT_EFF_COPY_TASK_H
#define GAME_EFFECT_EFF_COPY_TASK_H

#include "types.h"
#include "game/task.h"

/* [V] Layouts checked against every load/store in 800A3ED4-800A432C.
 * [I] Names describe uses; the original declarations are unknown. */
typedef struct effCopyVector {
    f32 x;
    f32 y;
    f32 z;
} effCopyVector;

typedef struct effCopyParameters {
    s32 count;
    u32 values[1];
} effCopyParameters;

typedef struct effCopyMotionList {
    u32 count;
    u32 entries[1];
} effCopyMotionList;

typedef struct effCopyRecord {
    u32 index;
    u32 id;
    u8 unk8[8];
    effCopyParameters *parameters;
    void *models;
    void *unk18;
    effCopyMotionList *motions;
    u8 unk20[4];
    char name[0x14];
    union {
        UnkTaskCallback callback;
        UnkTask *task;
    } binding;
    u8 unk3C[8];
    effCopyVector position;
    effCopyVector rotation;
    effCopyVector scale;
} effCopyRecord;

typedef struct effCopyGroup {
    s32 count;
    effCopyRecord *records;
    u32 auxiliaryArea;
    u32 resourceArea;
    u32 textureDirectory;
} effCopyGroup;

typedef struct effCopyTaskWork {
    u16 id;
    u8 unk2[0x2A];
    u32 fogEnabled;
    u32 sourceBlend;
    u32 destinationBlend;
    effCopyVector position;
    s32 rotation[3];
    effCopyVector scale;
    u8 unk5C[0x88];
    void *model;
    u32 motion;
    u32 secondaryMotion;
    u8 unkF0[0x10];
    void *textures;
    u8 unk104[0x6A];
    u16 unk16E;
    u8 unk170[8];
    s16 recordIndex;
    u16 recordId;
    u8 unk17C[0x14];
    f32 motionSpeed;
    u8 unk194[0x14];
    f32 motionBlendStep;
    u8 unk1AC[0x1C];
    effCopyRecord *record;
    effCopyGroup *ownedGroup;
    u8 unk1D0[0xC];
    s32 actorIdOffset;
    u8 unk1E0[0x8C];
    u8 initialized;
    u8 unk26D[3];
} effCopyTaskWork;

typedef char effCopyRecordSize[(sizeof(effCopyRecord) == 0x68) ? 1 : -1];
typedef char effCopyGroupSize[(sizeof(effCopyGroup) == 0x14) ? 1 : -1];
typedef char effCopyTaskWorkSize[(sizeof(effCopyTaskWork) == 0x270) ? 1 : -1];

UnkTask *effCreateTaskFromRecord(UnkTask *, UnkTaskCallback, s16, effCopyRecord *);
UnkTask *effCopyTask(u16, u16);

#endif
