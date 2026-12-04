#ifndef GAME_MODEL_MLD_RECORD_ACCESS_H
#define GAME_MODEL_MLD_RECORD_ACCESS_H

#include "types.h"

typedef struct mldRecordModelBlock mldRecordModelBlock;
typedef struct mldRecordTextureList mldRecordTextureList;

typedef struct mldRecordModelListHead {
    u32 count;
    mldRecordModelBlock *firstModel;
} mldRecordModelListHead;

typedef struct mldRecordMotionList {
    u32 count;
    void *motions[1];
} mldRecordMotionList;

typedef struct mldRecord {
    u8 unk0[0x14];
    mldRecordModelListHead *models;
    u8 unk18[4];
    mldRecordMotionList *motions;
    mldRecordTextureList *textures;
    u8 unk24[0x44];
} mldRecord;

typedef struct mldRecordDirectory {
    u32 recordCount;
    mldRecord *records;
} mldRecordDirectory;

u32 mldGetRecordMotion(mldRecordDirectory *, void **, u32, s32);
void mldGetRecordFirstModelBlock(mldRecordDirectory *, mldRecordModelBlock **, s32);

#endif
