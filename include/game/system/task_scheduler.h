#ifndef GAME_SYSTEM_TASK_SCHEDULER_H
#define GAME_SYSTEM_TASK_SCHEDULER_H

#include "game/task.h"

/* [V] Root pointers at +0/+4, sentinel task at +8, from scheduler accesses.
 * [I] This is a partial representation of the detached external state. */
typedef struct taskSchedulerState {
    UnkTask *previousTask;
    UnkTask *currentTask;
    UnkTask sentinelTask;
} taskSchedulerState;

extern taskSchedulerState lbl_80311A78;
extern UnkTask *lbl_80347580, *lbl_80347584, *lbl_80347588;
extern UnkTask *lbl_8034758C, *lbl_80347590, *lbl_80347594;
extern UnkTask *lbl_80347598, *lbl_8034759C, *lbl_803475A0;
extern UnkTask *lbl_803475A4, *lbl_803475A8;
extern UnkTaskCallback const taskCompactRootCallbacks[4];
extern UnkTaskCallback const taskFullRootCallbacks[10];
extern UnkTask *taskOrderedQueue[1024];
extern s32 taskOrderedQueueCount, taskPriorityLimit;

BOOL taskRequestDestroy(UnkTask *);
void taskInvokeCallback(UnkTask *);
void taskInitFullRootList(void);
void fn_80226240(UnkTask *);
void fn_80226254(UnkTask *);
void taskBindOrderedQueueRoot(UnkTask *);
void fn_80226298(UnkTask *);
void fn_802262B0(UnkTask *);
void fn_802262C8(UnkTask *);
void fn_802262DC(UnkTask *);
void fn_802262F0(UnkTask *);
void fn_80226304(UnkTask *);
void fn_80226318(UnkTask *);
void fn_80226334(UnkTask *);
UnkTask *taskFindInList(UnkTask *);
UnkTask *taskCreateAfterPrevious(UnkTask *, UnkTaskCallback);
UnkTask *taskCreateAfterParent(UnkTask *, UnkTaskCallback);
UnkTask *taskCreateAfterCurrentWithWork(UnkTask *, UnkTaskCallback, u32);
void taskSetPriorityLimit(s32);
void taskRunOrderedQueue(void);
void taskInsertSortedByOrder(UnkTask *);

#endif
