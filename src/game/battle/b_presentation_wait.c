#include "game/battle/b_presentation_wait.h"

extern s16 bStatusPanelGetAnimationState(s32);

s32 bIsPresentationWorkIdle(void)
{
    s32 actorIndex;
    bMldFileRefNode *fileRef;
    bMldFileRefNode *fileRefHead;
    bResourceFileRequest *modelFile;
    s32 modelFileId;
    s16 refCount;

    if ((modelFile = lbl_80347398) == 0) {
        return 1;
    }
    fileRefHead = lbl_8034739C;
    for (;;) {
        if ((modelFileId = modelFile->fileId) <= 0) {
            break;
        }
        if (modelFile->fileData != 0) {
            fileRef = fileRefHead;
            if (fileRef == 0) {
                refCount = 0;
            } else {
                for (;;) {
                    if (fileRef->modelFileId == modelFileId) {
                        refCount = (s16)fileRef->refCount;
                        break;
                    }
                    fileRef = fileRef->next;
                    if (fileRef == 0) {
                        refCount = 0;
                        break;
                    }
                }
            }
            if (refCount != 0) {
                return 0;
            }
        } else {
            return 0;
        }
        modelFile++;
    }
    if ((s16)bGetMldFileRefCountTotal(1) != 0) {
        return 0;
    }
    for (actorIndex = 0; (s16)actorIndex < 12; actorIndex++) {
        if (bStatusPanelGetAnimationState(actorIndex) == 3) {
            return 0;
        }
    }
    return 1;
}

/* NON_MATCHING: bGetMldFileRefCountTotal - Redundant signed16 extension of the already narrowed accumulator before addition. */
s16 bGetMldFileRefCountTotal(s32 unused)
{
    s16 totalRefs = 0;
    bMldFileRefNode *fileRef = lbl_8034739C;

    if (fileRef == 0) {
        return 0;
    }
    do {
        if (fileRef->modelFileId > 0) {
            totalRefs += fileRef->refCount;
        }
        fileRef = fileRef->next;
    } while (fileRef != 0);
    return totalRefs;
}
