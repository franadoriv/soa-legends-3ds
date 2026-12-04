#include "game/battle/b_resource_load_start.h"

/* UNIT_STATUS: Matching */
#include "game/system/game_util.h"

extern UnkTask *lbl_803475A8;
extern void bLoadStdCacheTask(UnkTask *);
extern void bLoadResourceRequestsTask(UnkTask *);

typedef char bResourceLoaderWorkSizeCheck[(sizeof(bMlkLoaderWork) == 0xAC) ? 1 : -1];

static s32 acquire_loader(void)
{
    if (lbl_8030A10C.flags & 0x80000000) {
        return 0;
    }
    lbl_8030A10C.flags |= 0x80000000;
    return 1;
}

s32 bTryStartStdCacheLoad(void)
{
    UnkTask *loadTask;

    if (acquire_loader() == 0) {
        return 0;
    }
    loadTask = taskCreateAfterCurrent(lbl_803475A8, bLoadStdCacheTask);
    memAllocFilled(&loadTask->unk24, sizeof(bMlkLoaderWork), 0);
    ((bMlkLoaderWork *)loadTask->unk24)->requests = lbl_80347398;
    return 1;
}

s32 bTryStartResourceRequestLoad(void)
{
    UnkTask *loadTask;

    if (acquire_loader() == 0) {
        return 0;
    }
    loadTask = taskCreateAfterCurrent(lbl_803475A8, bLoadResourceRequestsTask);
    memAllocFilled(&loadTask->unk24, sizeof(bMlkLoaderWork), 0);
    ((bMlkLoaderWork *)loadTask->unk24)->requests = lbl_80347398;
    return 1;
}

s32 bTryStartActionMlkLoad(UnkTask *actorTask, s32 actionKind, s32 actionSubtype)
{
    UnkTask *loadTask;

    if (acquire_loader() == 0) {
        return 0;
    }
    loadTask = taskCreateAfterCurrent(lbl_803475A8, bLoadActionMlkSeriesTask);
    memAllocFilled(&loadTask->unk24, sizeof(bMlkLoaderWork), 0);
    ((bMlkLoaderWork *)loadTask->unk24)->actorTask = actorTask;
    ((bMlkLoaderWork *)loadTask->unk24)->actionKind = actionKind;
    ((bMlkLoaderWork *)loadTask->unk24)->actionSubtype = actionSubtype;
    return 1;
}
