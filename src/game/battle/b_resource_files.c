#include "game/battle/b_resource_files.h"

/* UNIT_STATUS: Matching */

extern void *fn_801E1C7C(u32);
extern void *memset(void *, s32, u32);
extern s32 strcmp(const char *, const char *);

typedef char bMldFileRefNodeSizeCheck[(sizeof(bMldFileReference) == 0x14) ? 1 : -1];

s32 bRetainMldFileId(s32 modelFileId)
{
    bMldFileReference *newFileRef;
    bMldFileReference *fileRef = lbl_8034739C;

    if (modelFileId == 0) {
        return 0;
    }
    for (;;) {
        if (fileRef->modelFileId == modelFileId) {
            fileRef->referenceCount++;
            return (s32)fileRef->referenceCount;
        }
        if (fileRef->next != 0) {
            fileRef = fileRef->next;
        } else {
            break;
        }
    }
    fileRef->next = fn_801E1C7C(sizeof(bMldFileReference));
    newFileRef = fileRef->next;
    memset(newFileRef, 0, sizeof(bMldFileReference));
    newFileRef->previous = fileRef;
    newFileRef->modelFileId = modelFileId;
    newFileRef->referenceCount = 1;
    return 1;
}

s32 bShouldKeepMldFileId(s32 modelFileId)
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

bMlkPackage *bFindPreloadedFileByName(char *fileName)
{
    u32 fileIndex;

    for (fileIndex = 0; lbl_80347398[fileIndex].fileId > 0; fileIndex++) {
        if (lbl_80347398[fileIndex].fileId == 9999999 &&
            strcmp(fileName, lbl_80347398[fileIndex].fileName) == 0) {
            return lbl_80347398[(s16)fileIndex].fileData;
        }
    }
    return 0;
}
