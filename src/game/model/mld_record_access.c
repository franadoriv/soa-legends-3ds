#include "game/model/mld_record_access.h"

/* UNIT_STATUS: Matching */

typedef char mldRecordSizeCheck[(sizeof(mldRecord) == 0x68) ? 1 : -1];

u32 mldGetRecordMotion(mldRecordDirectory *directory, void **outMotion, u32 motionIndex, s32 recordIndex)
{
    mldRecordMotionList *motions = directory->records[recordIndex].motions;

    if (motionIndex >= motions->count) {
        return 0;
    }
    *outMotion = motions->motions[motionIndex];
    return 1;
}

void mldGetRecordFirstModelBlock(mldRecordDirectory *directory, mldRecordModelBlock **outModelBlock, s32 recordIndex)
{
    mldRecord *records = directory->records;

    if (records->models->count != 0) {
        *outModelBlock = records[recordIndex].models->firstModel;
    }
}
