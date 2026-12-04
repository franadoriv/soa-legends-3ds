#include "game/battle/b_action_mlk_load.h"

/* UNIT_STATUS: Matching */

extern void mlkBuildFileName(UnkTask *, s16, s16, char *);
extern void stripFileExtension(char *);
extern s32 sprintf(char *, const char *, ...);
extern s32 dvdFileExists(char *);
extern void *fioRequestLoad(char *);
extern s32 fioIsLoadDone(void *);
extern bMlkPackage *fioTakeLoadedData(void *);
extern s32 bMlkHasUniqueResourceIds(bMlkPackage *);
extern s32 bLoadMlkTailBatch(bMlkPackage *, s16 *, s32, bMlkPackage **);
extern s32 bLoadMlkForwardBatch(bMlkPackage *, bMlkEntry **, s16 *, s16);
extern void memFree(void *);

const char bActionMlkNumberedPathFormat[] = "/BEFF/%s%02d.MLK";
const char bActionMlkPathFormat[] = "/BEFF/%s.MLK";

typedef char bActionMlkLoadWorkSizeCheck[(sizeof(bActionMlkLoadWork) == 0xA8) ? 1 : -1];
typedef char bMlkLoaderControlViewSizeCheck[(sizeof(bMlkLoaderControlView) == 0x1D0) ? 1 : -1];

void bLoadActionMlkSeriesTask(UnkTask *task)
{
    char filePath[0x40];
    char baseFileName[0x20];
    bMlkPackage *resizedPackage;
    bActionMlkLoadWork *work = task->unk24;

    switch (task->unk19[0]) {
    case 0:
        task->unk19[0] = 1;
        /* fall through */
    case 1:
        mlkBuildFileName(work->actorTask, work->actionKind, work->actionSubtype, baseFileName);
        stripFileExtension(baseFileName);
        sprintf(filePath, bActionMlkNumberedPathFormat, baseFileName, work->fileIndex);
        if (dvdFileExists(filePath) == 0 && work->fileIndex == 0) {
            sprintf(filePath, bActionMlkPathFormat, baseFileName);
        }
        if (dvdFileExists(filePath) == 0) {
            task->unk19[0] = 5;
            break;
        }
        work->loadRequest = fioRequestLoad(filePath);
        task->unk19[0] = 2;
        break;
    case 2:
        if (fioIsLoadDone(work->loadRequest) == 1) {
            work->currentPackage = fioTakeLoadedData(work->loadRequest);
            if (bMlkHasUniqueResourceIds(work->currentPackage) != 0) {
                task->unk19[0] = 3;
            } else {
                mlkBuildFileName(work->actorTask, work->actionKind, work->actionSubtype, baseFileName);
                task->unk19[0] = 4;
            }
        }
        break;
    case 3:
        if (bLoadMlkTailBatch(work->currentPackage, &work->processedEntryCount, 10, &resizedPackage) == 0) {
            work->currentPackage = resizedPackage;
            memFree(work->currentPackage);
            work->processedEntryCount = 0;
            work->fileIndex++;
            task->unk19[0] = 1;
        } else {
            work->currentPackage = resizedPackage;
        }
        break;
    case 4:
        if (bLoadMlkForwardBatch(work->currentPackage, &work->entryCursor, &work->processedEntryCount, 10) == 0) {
            memFree(work->currentPackage);
            work->processedEntryCount = 0;
            work->fileIndex++;
            task->unk19[0] = 1;
        }
        break;
    case 5:
        work->fileIndex = 0;
        task->unk19[0] = 6;
        break;
    case 6:
        lbl_8030A10C.flags &= 0x7FFFFFFF;
        task->unk18 |= 0x40;
        break;
    }
}
