#include "game/system/task_scheduler.h"
#include "game/memory.h"

extern void drawQueueRenderAll(s32);
/* [V] Only the word at +4 of this external scene state is read here. */
extern struct { s32 unk0; s32 sceneNumber; u8 unk8[4]; } lbl_80311AC0;

UnkTaskCallback const taskCompactRootCallbacks[4] = {
    fn_80226304, fn_802262F0, fn_80226334, 0
};
UnkTaskCallback const taskFullRootCallbacks[10] = {
    fn_80226304, fn_802262F0, fn_802262DC, fn_802262C8,
    fn_802262B0, fn_80226298, taskBindOrderedQueueRoot, fn_80226254,
    fn_80226240, 0
};

BOOL taskRequestDestroy(UnkTask *task)
{
    BOOL callbackInvoked = 0;
    if (task != 0) {
        register UnkTaskCallback callback;
        if ((task->unk18 & 8) && (callback = task->unk0) != 0) {
            task->unk19[0] = 0xFF;
            callback(task);
            callbackInvoked = 1;
        } else if (task->unk0 != 0) {
            task->unk18 |= 0x40;
        }
        task->unk18 |= 0x10;
        return callbackInvoked;
    }
    return (BOOL)task;
}

void taskInvokeCallback(UnkTask *task)
{
    if (task != 0 && task->unk0 != 0) {
        task->unk0(task);
    }
}

#pragma dont_inline on
/* NON_MATCHING: taskInitFullRootList - Root and priorityLimit use different registers after local-root, register and store-order probes. */
void taskInitFullRootList(void)
{
    register taskSchedulerState *root = &lbl_80311A78;
    taskPriorityLimit = 0x7FFFFFFF;
    root->sentinelTask.unk0 = 0;
    root->sentinelTask.unk4 = 0;
    root->sentinelTask.unk1B = 0;
    taskCreateRootList((UnkTaskCallback *)taskFullRootCallbacks);
    taskUpdateAll();
}

/* NON_MATCHING: taskInitCompactRootList - Initial root/priorityLimit register allocation differs after explicit factory expansion and root/store-order probes. */
void taskInitCompactRootList(void)
{
    register taskSchedulerState *root = &lbl_80311A78;
    UnkTask *parent;
    UnkTask *task;
    taskPriorityLimit = 0x7FFFFFFF;
    root->sentinelTask.unk0 = 0;
    root->sentinelTask.unk4 = 0;
    root->sentinelTask.unk1B = 0;
    taskCreateRootList((UnkTaskCallback *)taskCompactRootCallbacks);
    taskUpdateAll();
    parent = lbl_803475A8;
    task = fn_801E1A74(1, 0x40);
    if (task != 0) {
        task->unk20 = 0.0f;
        task->unk4 = parent->unk4;
        parent->unk4 = task;
        if (lbl_80311A78.currentTask == parent) {
            lbl_80311A78.currentTask = task;
        }
        task->unk0 = fn_80226318;
        task->unk8 = parent;
        task->unk10 = 0;
        task->unk14 = parent->unk14;
        task->unk18 = 0;
        task->unk1B = parent->unk1B + 1;
    }
    lbl_803475A4 = task;
}
#pragma dont_inline reset

#define REQUIRE_TASK(task) if ((task) == 0) { for (;;) {} }

void fn_80226240(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_80347580 = task;
}
void fn_80226254(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_80347584 = task;
}
void taskBindOrderedQueueRoot(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_80347588 = task;
    taskRunOrderedQueue();
}
void fn_80226298(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_8034758C = task;
    lbl_803475A4 = task;
}
void fn_802262B0(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_80347590 = task;
    lbl_803475A8 = task;
}
void fn_802262C8(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_80347594 = task;
}
void fn_802262DC(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_80347598 = task;
}
void fn_802262F0(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_8034759C = task;
}
void fn_80226304(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_803475A0 = task;
}
void fn_80226318(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_803475A4 = task;
    lbl_80347580 = task;
    lbl_8034758C = task;
}
void fn_80226334(UnkTask *task)
{
    REQUIRE_TASK(task);
    lbl_803475A8 = task;
    lbl_80347590 = task;
    lbl_80347594 = task;
    lbl_80347598 = task;
}

UnkTask *taskFindInList(UnkTask *task)
{
    UnkTask *entry = &lbl_80311A78.sentinelTask;
    lbl_80311A78.previousTask = entry;
    while ((entry = entry->unk4) != 0) {
        if (entry == task) {
            return entry;
        }
    }
    return 0;
}

#pragma dont_inline on
void taskCreateRootList(UnkTaskCallback *callbacks)
{
    UnkTask *previous = &lbl_80311A78.sentinelTask;
    UnkTaskCallback callback;
    s32 index = 0;
    while ((callback = *callbacks++) != 0) {
        UnkTask *task = fn_801E1A74(1, 0x40);
        if (task == 0) {
            break;
        }
        task->unk20 = 0.0f;
        task->unk4 = previous->unk4;
        previous->unk4 = task;
        previous = task;
        task->unk0 = callback;
        task->unk14 = index++;
        task->unk18 = 0;
        task->unk1B = 0;
    }
}
#pragma dont_inline reset

/* NON_MATCHING: taskUpdateAll - Expanded insertion retains an extra pointer move after cached-count, counted-loop and register-pointer probes. */
void taskUpdateAll(void)
{
    UnkTask *task = &lbl_80311A78.sentinelTask;
    taskOrderedQueueCount = 0;
    lbl_80311A78.previousTask = task;
    while ((task = task->unk4) != 0) {
        if (task->unk8 != 0 && (task->unk8->unk18 & 0x20)) {
            task->unk18 |= 0x20;
        }
        if (!(task->unk18 & 0x40)) {
            lbl_80311A78.currentTask = task;
            if (task->unk14 <= taskPriorityLimit) {
                if (task->unk20 < 0.0f && taskOrderedQueueCount >= 0) {
                    register UnkTask **entry = taskOrderedQueue;
                    s32 index = 0;
                    UnkTask **end;
                    s32 remaining;
                    while (index < taskOrderedQueueCount && task->unk20 >= (*entry)->unk20) {
                        entry++;
                        index++;
                    }
                    end = taskOrderedQueue + taskOrderedQueueCount;
                    for (remaining = taskOrderedQueueCount; remaining > index; remaining--) {
                        *end = end[-1];
                        end--;
                    }
                    taskOrderedQueue[index] = task;
                    taskOrderedQueueCount++;
                } else {
                    task->unk18 |= 8;
                    task->unk0(task);
                }
            }
            lbl_80311A78.previousTask = task;
        } else if (task->unk18 & 0x10) {
            task->unk18 &= ~0x10;
        } else {
            if (task->unk10 == 0) {
                void **work = &task->unk24;
                s32 count = 6;
                do {
                    if (*work != 0) {
                        memFree(*work);
                    }
                    work++;
                } while (--count > 0);
            }
            lbl_80311A78.previousTask->unk4 = task->unk4;
            memFree(task);
            task = lbl_80311A78.previousTask;
        }
    }
    if (taskOrderedQueueCount > 0) {
        taskRunOrderedQueue();
    }
}

UnkTask *taskCreateAfterPrevious(UnkTask *parent, UnkTaskCallback callback)
{
    UnkTask *task = fn_801E1A74(1, 0x40);
    if (task != 0) {
        UnkTask *previous;
        task->unk20 = 0.0f;
        previous = lbl_80311A78.previousTask;
        task->unk4 = previous->unk4;
        previous->unk4 = task;
        lbl_80311A78.previousTask = task;
        task->unk0 = callback;
        task->unk8 = parent;
        task->unk10 = 0;
        task->unk14 = parent->unk14;
        task->unk18 = 0;
        task->unk1B = parent->unk1B + 1;
    }
    return task;
}

UnkTask *taskCreateAfterParentWithWork(UnkTask *parent, UnkTaskCallback callback, u32 workSize)
{
    UnkTask *task = fn_801E1A74(1, workSize + 0x40);
    if (task != 0) {
        task->unk20 = 0.0f;
        task->unk4 = parent->unk4;
        parent->unk4 = task;
        if (lbl_80311A78.currentTask == parent) {
            lbl_80311A78.currentTask = task;
        }
        task->unk0 = callback;
        task->unk8 = parent;
        task->unk10 = workSize;
        task->unk14 = parent->unk14;
        task->unk18 = 0;
        task->unk1B = parent->unk1B + 1;
    }
    return task;
}

UnkTask *taskCreateAfterParent(UnkTask *parent, UnkTaskCallback callback)
{
    UnkTask *task = fn_801E1A74(1, 0x40);
    if (task != 0) {
        task->unk20 = 0.0f;
        task->unk4 = parent->unk4;
        parent->unk4 = task;
        if (lbl_80311A78.currentTask == parent) {
            lbl_80311A78.currentTask = task;
        }
        task->unk0 = callback;
        task->unk8 = parent;
        task->unk10 = 0;
        task->unk14 = parent->unk14;
        task->unk18 = 0;
        task->unk1B = parent->unk1B + 1;
    }
    return task;
}

UnkTask *taskCreateAfterCurrentWithWork(UnkTask *parent, UnkTaskCallback callback, u32 workSize)
{
    UnkTask *task = fn_801E1A74(1, workSize + 0x40);
    if (task != 0) {
        UnkTask *previous;
        task->unk20 = 0.0f;
        previous = lbl_80311A78.currentTask;
        task->unk4 = previous->unk4;
        previous->unk4 = task;
        lbl_80311A78.currentTask = task;
        task->unk0 = callback;
        task->unk8 = parent;
        task->unk10 = workSize;
        task->unk14 = parent->unk14;
        task->unk18 = 0;
        task->unk1B = parent->unk1B + 1;
    }
    return task;
}

UnkTask *taskCreateAfterCurrent(UnkTask *parent, UnkTaskCallback callback)
{
    UnkTask *task = fn_801E1A74(1, 0x40);
    if (task != 0) {
        UnkTask *previous;
        task->unk20 = 0.0f;
        previous = lbl_80311A78.currentTask;
        task->unk4 = previous->unk4;
        previous->unk4 = task;
        lbl_80311A78.currentTask = task;
        task->unk0 = callback;
        task->unk8 = parent;
        task->unk10 = 0;
        task->unk14 = parent->unk14;
        task->unk18 = 0;
        task->unk1B = parent->unk1B + 1;
    }
    return task;
}

void taskSetPriorityLimit(s32 priorityLimit)
{
    taskPriorityLimit = priorityLimit;
}

#pragma dont_inline on
void taskRunOrderedQueue(void)
{
    /* [V] A cursor array removes MWCC's extra pointer-initialization move. */
    UnkTask **entry[1];
    UnkTask *task;
    s32 queueIndex;
    BOOL initialFlushPending = 1;
    BOOL scene99FlushPending = lbl_80311AC0.sceneNumber == 99;
    BOOL minus255FlushPending = 0;
    if (lbl_80311AC0.sceneNumber == 99) {
        drawQueueRenderAll(0);
    }
    entry[0] = taskOrderedQueue;
    for (queueIndex = 0; queueIndex < taskOrderedQueueCount; entry[0]++, queueIndex++) {
        task = *entry[0];
        if (-255.0f == task->unk20 && lbl_80311AC0.sceneNumber == 99) {
            minus255FlushPending = 1;
        }
        if (scene99FlushPending && task->unk20 > -32.0f) {
            drawQueueRenderAll(0);
            scene99FlushPending = 0;
            minus255FlushPending = 0;
            initialFlushPending = 0;
        } else if (minus255FlushPending && task->unk20 > -255.0f) {
            drawQueueRenderAll(0);
            minus255FlushPending = 0;
            initialFlushPending = 0;
        } else if (initialFlushPending && task->unk20 > -256.0f) {
            drawQueueRenderAll(0);
            initialFlushPending = 0;
        }
        task->unk18 |= 8;
        task->unk0(task);
    }
    if (initialFlushPending || scene99FlushPending || minus255FlushPending) {
        drawQueueRenderAll(0);
    }
    taskOrderedQueueCount = -1;
}
#pragma dont_inline reset

/* NON_MATCHING: taskInsertSortedByOrder - Insertion loop setup uses different registers and an extra move after count, loop and pointer probes. */
void taskInsertSortedByOrder(UnkTask *task)
{
    register UnkTask **entry = taskOrderedQueue;
    s32 index = 0;
    UnkTask **end;
    s32 remaining;
    while (index < taskOrderedQueueCount && task->unk20 >= (*entry)->unk20) {
        entry++;
        index++;
    }
    end = taskOrderedQueue + taskOrderedQueueCount;
    for (remaining = taskOrderedQueueCount; remaining > index; remaining--) {
        *end = end[-1];
        end--;
    }
    taskOrderedQueue[index] = task;
    taskOrderedQueueCount++;
}

UnkTask *taskOrderedQueue[1024];
/* [V] Tentative small-data definitions are emitted in reverse order. */
s32 taskPriorityLimit;
s32 taskOrderedQueueCount;
