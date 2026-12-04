#include "game/battle/b_resource_requests.h"

extern s32 strcmp(const char *, const char *);
extern char *strcpy(char *, const char *);
extern s32 mldBuildFileNameFromId(s32, char *);
extern mldResource *lbl_803473A0;

typedef char bNamedFileRequestSizeCheck[(sizeof(bResourceFileRequest) == 28) ? 1 : -1];

static void add_file(bResourceFileRequest *requests, s16 requestIndex, char *fileName, u32 resourceId)
{
    strcpy(requests[requestIndex].fileName, fileName);
    requests[requestIndex].fileId = 9999999;
    requests[requestIndex].fileData = 0;
    requests[requestIndex].resourceId = resourceId;
}

/* NON_MATCHING: bAddUniqueNamedFileRequest - Search name and file pointer registers remain exchanged after a timed permuter search and three manual attempts; instructions, bounds and insertion effects reviewed. */
void bAddUniqueNamedFileRequest(bResourceFileRequest *requests, char *fileName, u32 resourceId)
{
    bResourceFileRequest *request = requests;
    s16 requestIndex = 0;

    while (request->fileId > 0) {
        if (strcmp(fileName, request->fileName) == 0) {
            return;
        }
        requestIndex++;
        request++;
        if ((s16)requestIndex >= 128) {
            return;
        }
    }
    add_file(requests, (s16)requestIndex, fileName, resourceId);
    /* [V] Insertion is reached only for an index in 0..127. */
    requests[requestIndex + 1].fileId = -1;
}

mldResource *bFindLoadedMldById(s32 resourceId)
{
    char fileName[0x20];
    mldResource *resource;

    mldBuildFileNameFromId(resourceId, fileName);
    resource = lbl_803473A0;
    if (lbl_803473A0->modelData == 0) {
        return 0;
    }
    for (;;) {
        if (resource->modelData != 0 && strcmp(fileName, (char *)resource->fileNameBytes) == 0) {
            return resource;
        }
        if (resource->next != 0) {
            resource = resource->next;
        } else {
            return 0;
        }
    }
}

s32 bIsMldLoadedByName(char *fileName)
{
    mldResource *resource = lbl_803473A0;

    if (lbl_803473A0->modelData == 0) {
        return 0;
    }
    for (;;) {
        if (resource->modelData != 0 && strcmp(fileName, (char *)resource->fileNameBytes) == 0) {
            return 1;
        }
        if (resource->next != 0) {
            resource = resource->next;
        } else {
            return 0;
        }
    }
}
