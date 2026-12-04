#include "game/battle/b_mld_file_refs.h"

/* UNIT_STATUS: Matching */

extern void debugPrintf(const char *, ...);

const char bMldFileRefUnderflowMessage[] = "Error: bFreeMldFileId MINUS";

s32 bAreAllMldFileIdsReleased(void)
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

void bFreeMldFileId(s32 modelFileId)
{
    bMldFileReference *fileRef = lbl_8034739C;

    if (fileRef == 0) {
        return;
    }
    for (;;) {
        if (fileRef->modelFileId == modelFileId) {
            fileRef->referenceCount--;
            if ((s32)fileRef->referenceCount < 0) {
                debugPrintf(bMldFileRefUnderflowMessage);
            }
            break;
        }
        if (fileRef->next != 0) {
            fileRef = fileRef->next;
        } else {
            break;
        }
    }
}
