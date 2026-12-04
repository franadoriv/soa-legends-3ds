#include "game/model/mld_model_roots.h"

/* UNIT_STATUS: Matching */

extern s32 strncmp(const char *, const char *, u32);
extern void nodeModifyHierarchyFlags(char *, u32, s32);

const char bMldNjcmTag[] = "NJCM";
const char bMldNjbmTag[] = "NJBM";

void bResolveModelChunkRoots(mldResource *resource)
{
    u8 recordIndex;
    mldRecord *records;
    mldRecordDirectory *directory = resource->modelData;
    mldRecordModelBlock *modelBlock;

    records = directory->records;
    for (recordIndex = 0; recordIndex < directory->recordCount; recordIndex++) {
        modelBlock = records[recordIndex].models->firstModel;
        if (modelBlock != 0) {
            if (strncmp(modelBlock->modelData, bMldNjcmTag, 4) == 0) {
                modelBlock->modelData += 8;
                nodeModifyHierarchyFlags(modelBlock->modelData, 0x80000000, 0);
            } else if (strncmp(modelBlock->modelData, bMldNjbmTag, 4) == 0) {
                modelBlock->modelData += 8;
            }
        }
    }
}
