/* UNIT_STATUS: Matching */
#include "types.h"

/* Partial layouts: only fields used by this unit are described. */
typedef struct fldObjectWork {
    u8 pad0[4];
    s32 unk4;
    s32 unk8;
    f32 unkC;
    f32 unk10;
    s32 attributeAndMask;
    s32 attributeOrMask;
    u8 pad1C[0x10];
    s32 fogEnabled;
    s32 sourceBlend;
    s32 destinationBlend;
    u8 pad38[0x18];
    f32 scaleX;
    f32 scaleY;
    f32 scaleZ;
    u8 pad5C[0x134];
    f32 motionSpeed;
    u8 pad194[0x14];
    f32 motionBlendStep;
} fldObjectWork;

typedef struct fldObjectTask {
    u8 pad0[0x18];
    u8 flags;
    u8 pad19[0xB];
    fldObjectWork *work;
    u8 pad28[0x18];
    fldObjectWork inlineWork;
} fldObjectTask;

extern fldObjectTask *taskCreateAfterParentWithWork(s32, void (*)(fldObjectTask *), s32);

void fldInitObjectWork(fldObjectWork *work)
{
    work->motionSpeed = work->scaleX = work->scaleY = work->scaleZ = 1.0f;
    work->attributeAndMask = -1;
    work->attributeOrMask = 0;
    work->sourceBlend = 8;
    work->destinationBlend = 6;
    work->fogEnabled = 1;
    work->unk4 = 1;
    work->unkC = 9000.0f;
    work->unk10 = 10000.0f;
    work->unk8 = 0;
    work->motionSpeed = 1.0f;
    work->motionBlendStep = 0.2f;
}

void taskMarkForRemoval(fldObjectTask *task)
{
    task->flags |= 0x40;
}

fldObjectTask *fldCreateObjectTask(s32 parent, void (*callback)(fldObjectTask *))
{
    fldObjectTask *task = taskCreateAfterParentWithWork(parent, callback, 0x270);
    task->flags |= 1;
    task->work = &task->inlineWork;
    fldInitObjectWork(task->work);
    return task;
}
