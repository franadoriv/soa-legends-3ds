#include "game/battle/b_mld_resource_release.h"

/* UNIT_STATUS: Matching */

extern void memFree(void *);
extern void bStdFreeEntries(void *);
extern s32 texListRelease(mldRecordTextureList *, s32);
extern s32 texReleaseMldTextures(mldRecordDirectory *, s32);

s32 bReleaseMldResource(mldResource *resource, s32 releaseTextures)
{
    s16 referenceCount;

    if (resource->referenceCount == 0) {
        return 0;
    }
    resource->referenceCount--;
    if ((referenceCount = resource->referenceCount) == 0) {
        bDestroyMldResource(resource, releaseTextures);
        return 0;
    }
    return referenceCount;
}

void bDestroyMldResource(mldResource *resource, s32 releaseTextures)
{
    mldRecordModelBlock *modelBlock;
    u16 recordCursor;
    u32 recordIndex;
    mldRecordDirectory *modelDirectory;
    mldResource *nextResource;
    mldResource *previousResource;

    if (resource->nodeTemplate != 0) {
        memFree(resource->nodeTemplate);
    }
    if (resource->stdEntries != 0) {
        bStdFreeEntries(resource->stdEntries);
    }
    if (releaseTextures != 0) {
        modelDirectory = resource->modelData;
        for (recordCursor = 0; (recordIndex = recordCursor) < modelDirectory->recordCount; recordCursor++) {
            mldRecord *records = modelDirectory->records;

            /* [V] The original leaves the prior modelBlock value when this count is zero. */
            if (records->models->count != 0) {
                modelBlock = records[recordIndex].models->firstModel;
            }
            if (records->textures != 0 && records->textures->entries != 0) {
                texListRelease(records->textures, 0);
            }
            if (modelBlock != 0 && modelBlock->textures.entries != 0) {
                texListRelease(&modelBlock->textures, 0);
            }
        }
        texReleaseMldTextures(modelDirectory, 0);
    }
    nextResource = resource->next;
    previousResource = resource->previous;
    if (nextResource != 0) {
        nextResource->previous = previousResource;
    } else if (releaseTextures != 0) {
        if (previousResource != 0) {
            lbl_8030A10C.unk0 = previousResource->unk0;
        } else {
            lbl_8030A10C.unk0 = 0x100;
        }
    }
    if (previousResource != 0) {
        previousResource->next = nextResource;
    }
    memFree(resource->modelData);
    memFree(resource);
}
