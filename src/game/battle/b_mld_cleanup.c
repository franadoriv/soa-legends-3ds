#include "game/battle/b_mld_cleanup.h"

/* UNIT_STATUS: Matching */

extern s32 mldBuildFileNameFromId(s32, char *);
extern s32 strcmp(const char *, const char *);
extern void bDestroyMldResource(mldResource *, s32);
extern void bPruneReleasedMldFileRefs(void);
extern void memFree(void *);

static s32 all_zero_refs(void)
{
    bMldFileReference *fileRef = lbl_8034739C;

    if (fileRef == 0) {
        return 0;
    }
    for (;;) {
        if ((s32)fileRef->referenceCount != 0 && fileRef->modelFileId > 0) {
            return 0;
        }
        if (fileRef->next != 0) {
            fileRef = fileRef->next;
        } else {
            break;
        }
    }
    return 1;
}

static mldResource *find_resource(char *fileName)
{
    mldResource *resource = lbl_803473A0;

    if (resource->modelData == 0) {
        return 0;
    }
    for (;;) {
        if (resource->modelData != 0 && strcmp(fileName, (char *)resource->fileNameBytes) == 0) {
            return resource;
        }
        if (resource->next != 0) {
            resource = resource->next;
        } else {
            break;
        }
    }
    return 0;
}

static s32 keep_id(s32 modelFileId)
{
    switch (modelFileId / 100) {
    case 0:
    case 1:
    case 5:
    case 1002:
        return 1;
    }
    switch (modelFileId / 100000) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 13:
    case 14:
    case 17:
    case 18:
    case 21:
    case 22:
    case 50:
    case 51:
    case 99:
        return 1;
    }
    switch (modelFileId / 100) {
    case 23034:
        return 1;
    }
    return 0;
}

s32 bTryCleanupReleasedMldResources(void)
{
    bMldFileReference *fileRef = lbl_8034739C;
    mldResource *resource;
    char fileName[0x20];
    char keptFileName[0x20];

    if (fileRef == 0) {
        return 1;
    }
    if (all_zero_refs() == 0) {
        return 0;
    }
    for (;;) {
        if ((s32)fileRef->referenceCount == 0 && fileRef->modelFileId > 0) {
            if (keep_id(fileRef->modelFileId) == 0) {
                mldBuildFileNameFromId(fileRef->modelFileId, fileName);
                resource = find_resource(fileName);
                if (resource != 0) {
                    bDestroyMldResource(resource, 1);
                }
            } else {
                mldBuildFileNameFromId(fileRef->modelFileId, keptFileName);
                resource = find_resource(keptFileName);
                if (resource != 0 && resource->nodeTemplate != 0) {
                    memFree(resource->nodeTemplate);
                    resource->nodeTemplate = 0;
                }
            }
        }
        if (fileRef->next != 0) {
            fileRef = fileRef->next;
        } else {
            break;
        }
    }
    bPruneReleasedMldFileRefs();
    return 1;
}
