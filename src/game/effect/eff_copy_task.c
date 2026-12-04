#include "game/effect/eff_copy_task.h"

extern void eff_man2(UnkTask *);
extern void *mldRecordGetModelByIndex(void **, effCopyRecord *, s32);
extern void *mldRegisterOwnedGroup(s32, effCopyGroup *, const char *);
extern UnkTask *mldLookupTaskById(u32);
extern void debugPrintf(const char *, ...);
extern void *memCopy(void *, const void *, u32);
extern void *memAllocField(u32);
extern char *strcpy(char *, const char *);
extern const char lbl_802B0F88[];
extern UnkTask *lbl_80347590;

static UnkTask *effCopySourceChildTasks[64];

/* [V] The original uses fctiwz, including saturation and the NaN word.
 * Keep the target instruction and define the same conversion on other hosts. */
static inline s32 truncateRotation(f32 value)
{
#ifdef __MWERKS__
    return (s32)value;
#else
    union { f32 value; u32 bits; } input;
    u32 magnitude;
    input.value = value;
    magnitude = input.bits & 0x7FFFFFFF;
    if (magnitude > 0x7F800000) return -2147483647 - 1;
    if (magnitude >= 0x4F000000) return (input.bits & 0x80000000) ? -2147483647 - 1 : 2147483647;
    return (s32)value;
#endif
}

UnkTask *effCreateTaskFromRecord(UnkTask *parent, UnkTaskCallback callback, s16 recordIndex,
                    effCopyRecord *record) {
    UnkTask *task;
    effCopyTaskWork *work;
    effCopyParameters *parameters;
    effCopyMotionList *motionList;
    u32 fogDisabled;
    s32 parameterValue;
    f32 x;
    f32 y;
    f32 z;

    task = taskCreateAfterParentWithWork(parent, callback, sizeof(effCopyTaskWork));
    if (task == 0) {
        for (;;) {
        }
    }
    task->unk18 |= 1;
    task->unk24 = task + 1;
    work = task->unk24;
    work->sourceBlend = 8;
    work->destinationBlend = 6;
    work->fogEnabled = 1;
    work->motionSpeed = 1.0f;
    work->motionBlendStep = 0.2f;
    work->record = record;
    record->binding.task = task;
    work->recordIndex = recordIndex;
    work->recordId = record->id;
    work->id = record->id;
    x = record->position.x;
    y = record->position.y;
    z = record->position.z;
    work->position.z = z;
    work->position.y = y;
    work->position.x = x;
    work->rotation[0] = truncateRotation(182.04445f * record->rotation.x);
    work->rotation[1] = truncateRotation(182.04445f * record->rotation.y);
    work->rotation[2] = truncateRotation(182.04445f * record->rotation.z);
    x = record->scale.x;
    y = record->scale.y;
    z = record->scale.z;
    work->scale.z = z;
    work->scale.y = y;
    work->scale.x = x;
    parameters = record->parameters;
    if (parameters != 0) {
        if (parameters->count > 6) {
            fogDisabled = parameters->values[6];
        } else {
            fogDisabled = 0;
        }
        if (fogDisabled != 0) {
            work->fogEnabled = 0;
        }
        if (parameters->count > 7) {
            parameterValue = parameters->values[7];
        } else {
            parameterValue = 0;
        }
        work->unk16E = parameterValue;
    }
    work->model = 0;
    work->textures = 0;
    if (record != 0) {
        work->model = mldRecordGetModelByIndex(&work->textures, record, 0);
        motionList = record->motions;
        if (motionList->count != 0) {
            work->motion = motionList->entries[0];
            motionList = record->motions;
            if (motionList->count > 1) {
                work->secondaryMotion = motionList->entries[1];
            }
        }
    }
    return task;
}

/* NON_MATCHING: effCopyTask - pass 1: register allocation and diagnostic-base addi/mr differ after two attempts; all loop and call paths reviewed against assembly. */
UnkTask *effCopyTask(u16 sourceId, u16 destinationId) {
    UnkTask *source;
    effCopyTaskWork *sourceWork;
    effCopyParameters *parameters;
    UnkTask **savedChildTask;
    u32 *scheduledChildId;
    s32 childCount;
    s32 parameterWordCount;
    s32 parameterWordLimit;
    s32 actorIdOffset;
    s32 parameterWordIndex;
    s32 copyWordIndex;
    s32 childIndex;
    s32 remainingRecords;
    UnkTask *child;
    effCopyGroup *group;
    effCopyRecord *root;
    effCopyRecord *nextCopiedRecord;
    effCopyRecord *createRecord;
    effCopyRecord *registeredRecord;
    effCopyRecord *childRecord;
    effCopyTaskWork *work;
    UnkTask *task;
    UnkTaskCallback callback;
    const char *diagnostic;

    diagnostic = lbl_802B0F88;
    if (sourceId == destinationId) {
        debugPrintf(diagnostic, sourceId);
    }
    source = mldLookupTaskById(sourceId);
    if (source == 0) {
        debugPrintf(diagnostic + 0x20, sourceId);
    }
    sourceWork = source->unk24;
    savedChildTask = effCopySourceChildTasks;
    childCount = 0;
    parameters = sourceWork->record->parameters;
    actorIdOffset = destinationId - sourceId;
    parameterWordCount = parameters->count;
    scheduledChildId = &parameters->values[1];
    parameterWordLimit = (s32)((u32)parameterWordCount - 1);
    for (parameterWordIndex = 1; parameterWordIndex < parameterWordLimit; parameterWordIndex += 2) {
        child = mldLookupTaskById(*scheduledChildId);
        if (child != 0 && ((effCopyTaskWork *)child->unk24)->initialized == 1) {
            childCount++;
        }
        *savedChildTask = child;
        savedChildTask++;
        scheduledChildId += 2;
    }
    group = memAllocField((childCount + 1) * sizeof(effCopyRecord) + sizeof(effCopyGroup));
    group->count = childCount + 1;
    root = (effCopyRecord *)(group + 1);
    group->records = root;
    group->textureDirectory = 0;
    group->resourceArea = 0;
    group->auxiliaryArea = 0;
    memCopy(root, sourceWork->record, sizeof(effCopyRecord));
    savedChildTask = effCopySourceChildTasks;
    nextCopiedRecord = root + 1;
    root->id = sourceWork->recordId + actorIdOffset;
    root->binding.callback = source->unk0;
    for (copyWordIndex = 1; copyWordIndex < (s32)((u32)parameterWordCount - 1); copyWordIndex += 2) {
        child = *savedChildTask++;
        if (child != 0) {
            work = child->unk24;
            if (work->initialized == 1) {
                childRecord = work->record;
                memCopy(nextCopiedRecord, childRecord, sizeof(effCopyRecord));
                nextCopiedRecord->id = childRecord->id + actorIdOffset;
                nextCopiedRecord->binding.callback = child->unk0;
                nextCopiedRecord++;
            }
        }
    }
    createRecord = root + 1;
    strcpy(root->name, diagnostic + 0x3C);
    root->binding.task = 0;
    task = effCreateTaskFromRecord(lbl_80347590, eff_man2, 0, root);
    work = task->unk24;
    work->actorIdOffset = actorIdOffset;
    work->id = sourceId;
    work->recordId = destinationId;
    for (childIndex = 1; childIndex < childCount + 1; childIndex++) {
        callback = createRecord->binding.callback;
        createRecord->binding.task = 0;
        effCreateTaskFromRecord(task, callback, 0, createRecord);
        createRecord++;
    }
    mldRegisterOwnedGroup(0x7FFF, group, 0);
    registeredRecord = group->records;
    remainingRecords = group->count;
    do {
        child = registeredRecord->binding.task;
        remainingRecords--;
        registeredRecord++;
        work = child->unk24;
        work->actorIdOffset = actorIdOffset;
        work->id = work->recordId;
        work->recordId = work->recordId + actorIdOffset;
    } while (remainingRecords != 0);
    ((effCopyTaskWork *)task->unk24)->ownedGroup = group;
    return task;
}

/* [V] The three expression literals precede this unused zero word in .sdata2. */
__declspec(section ".sdata2") const f32 effCopyTaskPoolTail = 0.0f;
