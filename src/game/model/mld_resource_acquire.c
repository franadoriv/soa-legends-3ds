#include "game/model/mld_resource_acquire.h"

/* UNIT_STATUS: Matching */

extern mldResource *lbl_803473A0;
extern void bLoadMldResourceByName(char *, char *, mldResource *);
extern mldRecordDirectory *mldLoadTexturesAndRelocate(void *);
extern char *strcpy(char *, const char *);
extern s32 strcmp(const char *, const char *);
extern void *fn_801E1C7C(u32);
extern void *memset(void *, s32, u32);

typedef char bMldResourceEntrySizeCheck[(sizeof(bMldResourceEntry) == 0x44) ? 1 : -1];

s32 bAcquireMldResourceInternal(char *directory, char *fileName, mldResource **resourceOut, void *fileData)
{
    mldResource *newResource;
    mldResource *resource = lbl_803473A0;

    if (lbl_803473A0->modelData == 0) {
        if (fileData == 0) {
            bLoadMldResourceByName(directory, fileName, resource);
        } else {
            resource->modelData = mldLoadTexturesAndRelocate(fileData);
            bResolveModelChunkRoots(resource);
        }
        strcpy((char *)resource->fileNameBytes, fileName);
        resource->referenceCount = 1;
        *resourceOut = resource;
        return resource->referenceCount;
    }
    for (;;) {
        if (resource->modelData != 0 && strcmp(fileName, (char *)resource->fileNameBytes) == 0) {
            *resourceOut = resource;
            resource->referenceCount++;
            return resource->referenceCount;
        }
        if (resource->next != 0) {
            resource = resource->next;
        } else {
            resource->next = fn_801E1C7C(sizeof(bMldResourceEntry));
            newResource = resource->next;
            memset(newResource, 0, sizeof(bMldResourceEntry));
            newResource->previous = resource;
            if (fileData == 0) {
                bLoadMldResourceByName(directory, fileName, newResource);
            } else {
                newResource->modelData = mldLoadTexturesAndRelocate(fileData);
                bResolveModelChunkRoots(newResource);
            }
            strcpy((char *)newResource->fileNameBytes, fileName);
            newResource->referenceCount = 1;
            *resourceOut = newResource;
            return newResource->referenceCount;
        }
    }
}

s32 bAcquireMldResourceWithData(char *directory, char *fileName, mldResource **resourceOut, void *fileData)
{
    return bAcquireMldResourceInternal(directory, fileName, resourceOut, fileData);
}

s32 bAcquireMldResourceByName(char *directory, char *fileName, mldResource **resourceOut)
{
    return bAcquireMldResourceInternal(directory, fileName, resourceOut, 0);
}
