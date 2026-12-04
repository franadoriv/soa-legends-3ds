#include "game/battle/b_mld_resource_cleanup.h"

/* UNIT_STATUS: Matching */

extern s32 mldBuildFileNameFromId(s32, char *);
extern s32 strcmp(const char *, const char *);
extern void bDestroyMldResource(mldResource *, s32);
extern void bPruneReleasedMldFileRefs(void);

static s32 bAllMldFileRefsReleased(void)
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

static mldResource *bFindMldResourceByFileName(char *fileName)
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

static s32 bIsKeptMldFileId(s32 modelFileId)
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

void bFreeReleasedMldResources(void)
{
    bMldFileReference *fileRef = lbl_8034739C;
    mldResource *resource;
    char fileName[0x20];

    if (fileRef == 0) {
        return;
    }
    if (bAllMldFileRefsReleased() == 0) {
        return;
    }
    for (;;) {
        if ((s32)fileRef->referenceCount == 0 && fileRef->modelFileId > 0) {
            mldBuildFileNameFromId(fileRef->modelFileId, fileName);
            resource = bFindMldResourceByFileName(fileName);
            if (resource != 0 && bIsKeptMldFileId(fileRef->modelFileId) == 0) {
                bDestroyMldResource(resource, 1);
            }
        }
        if (fileRef->next != 0) {
            fileRef = fileRef->next;
        } else {
            break;
        }
    }
    bPruneReleasedMldFileRefs();
}
