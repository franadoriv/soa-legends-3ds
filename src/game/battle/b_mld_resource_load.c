#include "game/battle/b_mld_resource_load.h"

extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern s32 strcmp(const char *, const char *);
extern s32 sprintf(char *, const char *, ...);
extern void debugPrintf(const char *, ...);
extern mldRecordDirectory *mldLoadTexturesAndRelocate(void *);
extern mldRecordDirectory *mldLoadFile(char *);
extern s32 bParseResourceFileName(char *, s32 *);
extern const char lbl_803489F0[5];

const char bCrewMldMissingMessage[] = "CREW SET ERROR";
const char bMldRootPathPrefix[] = "/";
const char bCrewMldFileNameFormat[] = "%s.MLD";

static s32 bHasCrewModelPrefix(char *fileName)
{
    if ((s8)fileName[0] == 'c' || (s8)fileName[0] == 'C') {
        if ((s8)fileName[1] == 'r' || (s8)fileName[1] == 'R') {
            return 1;
        }
    }
    return 0;
}

static void *bFindPreloadedMldFileData(char *fileName)
{
    u32 requestIndex;
    bResourceFileRequestView *request;
    s32 fileId;

    for (requestIndex = 0; (fileId = (request = &lbl_80347398[requestIndex])->fileId) > 0; requestIndex++) {
        if (fileId == 9999999 && strcmp(fileName, request->fileName) == 0) {
            return lbl_80347398[(s16)requestIndex].fileData;
        }
    }
    return 0;
}

/* NON_MATCHING: bLoadMldResourceByName - Default request scan exchanges R3/R5 pointer roles; complete callee and caller R5 closure verified. */
void bLoadMldResourceByName(char *directory, char *fileName, mldResource *resource)
{
    char fullPath[0x40];
    char crewFileName[0x40];
    s32 resourceId;
    u32 requestIndex;

    if (directory[0] != '/') {
        strcpy(fullPath, bMldRootPathPrefix);
        strcat(fullPath, directory);
        strcat(fullPath, fileName);
    } else {
        sprintf(fullPath, lbl_803489F0, directory, fileName);
    }
    requestIndex = 0;
    if (bHasCrewModelPrefix(fileName)) {
        void *fileData;

        sprintf(crewFileName, bCrewMldFileNameFormat, fileName);
        fileData = bFindPreloadedMldFileData(crewFileName);
        if (fileData != 0) {
            resource->modelData = mldLoadTexturesAndRelocate(fileData);
        } else {
            debugPrintf(bCrewMldMissingMessage);
        }
    } else {
        bMldLoadContextView *battleState;

        /* [V] The classifier can leave this output slot unwritten. */
        bParseResourceFileName(fileName, &resourceId);
        battleState = &lbl_8030A10C;
        if (battleState->pendingMldData != 0) {
            resource->modelData = mldLoadTexturesAndRelocate(battleState->pendingMldData);
            battleState->pendingMldData = 0;
        } else {
            bResourceFileRequestView *request;
            bResourceFileRequestView *requests = lbl_80347398;

            request = requests;

            for (; request->fileId > 0; request++, requestIndex++) {
                if (resourceId == request->fileId) {
                    void *fileData = requests[(s16)requestIndex].fileData;

                    if (fileData != 0) {
                        resource->modelData = mldLoadTexturesAndRelocate(fileData);
                    }
                    break;
                }
            }
        }
    }
    if (resource->modelData == 0) {
        resource->modelData = mldLoadFile(fullPath);
    }
    bResolveModelChunkRoots(resource);
}
