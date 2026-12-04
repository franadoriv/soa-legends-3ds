#include "game/field/fld_house.h"

/* [V] Complete bodies and owned data checked against 800DE228-800E126C.
 * [I] Helper boundaries reconstruct repeated inline sequences, not names. */
extern s32 fldActorHasRecord(fldHouseWork *);
extern s32 fldActorHasParameterCount(fldHouseWork *, u32);
extern s32 fldActorHasRecordMotionIndex(fldHouseWork *, u32);
extern f32 fldActorGetScaledParameterAlt(fldHouseWork *, u32);
extern s32 fn_801C5E94(fldHouseWork *);
extern void fldActorAcceptColliderIdOne(void);
extern f32 fldActorStepFadeOffset(f32, f32);
extern fldHouseEventRecord *scptEventFindLowestOrderRecord(s32, s32);
extern fldHouseEventRecord *scptEventFindLowestOrderMatch(s32 (*)(fldHouseEventRecord *, fldHouseEventRecord *), fldHouseEventRecord *);
extern s32 scptEventRemoveRecordByKey(s32, s32, void *);
extern s32 scptEventTryAddRecord(s32, s32, void *, s32);
extern void *memAllocField(u32);
extern void memFreeField(void *);
extern void taskRequestDestroyAndDetach(UnkTask *);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern void mldUnregisterGroupOrId(s32, fldHouseMldFile *);
extern void mldRegisterGroupById(s32, fldHouseMldFile *);
extern void texReleaseMldTextures(fldHouseMldFile *, s32);
extern void memFree(fldHouseMldFile *);
extern void collisionReleaseObjectSlot(u16);
extern void collisionBuildObjectSlotWithNeighbors(u16, fldHouseMldFile *);
extern s32 mldTaskIsLoadComplete(void *);
extern fldHouseMldFile *mldTaskTakeLoadedData(void *);
extern void mldTaskRequestRelease(void *);
extern s32 mldGetLoadGate(void);
extern void *mldTaskLoadMldDataAll(UnkTask *, char *);
extern UnkTask *mapCreateFileRecordChildTask(UnkTask *, u32, fldHouseMldFile *);
extern void texLoadTexList(fldHouseTextureList *);
extern void texListRelease(fldHouseTextureList *, s32);
extern void fldActorSetCameraPreset(s32, fldHouseWork *);
extern void colliderListRemove(fldHouseCollider *);
extern void colliderListInsert(fldHouseCollider *);
typedef struct fldHouseDrawState { u32 unk0[10]; } fldHouseDrawState;
extern void drawStateCopyCurrent(fldHouseDrawState *);
extern void drawStatePush(fldHouseDrawState *);
extern void drawStatePop(void *);
extern void actorDrawMotion(fldHouseWork *);
extern s32 sprintf(char *, const char *, ...);
extern char *lbl_8034746C;
extern s32 lbl_803475C0;
extern struct { s32 unk0, unk4; s8 unk8; } lbl_80311AC0;

const fldHouseTransitionCallbacks fldHouseYawTransitionCallbacks = {
    fldHouseResetTargetRotation, fldHouseStartYawToConfiguredAngle, fldHouseSetConfiguredYaw, fldHouseStartYawToZero, fldHouseResetYawTransition, fldHouseStepYawTransition
};
const fldHouseTransitionCallbacks fldHouseMotionTransitionCallbacks = {
    fldHouseInitializeMotionTransition, fldHouseStartForwardMotion, fldHouseSetMotionToLastFrame, fldHouseStartReverseMotion, fldHouseResetMotionTransition, fldHouseIsMotionComplete
};
const char fldHouseModelSuffixLetters[] = "abcdefghijklmnopqrstuvwxyz";
const char fldHouseModelPathFormat[] = "%sa0%02d%c%c.mld";

#pragma dont_inline on
s32 fldVisibilityStepFadeToEndpoint(f32 *value, f32 step)
{
    s32 result = 1;
    if (value != 0) {
        f32 next;
        result = 0;
        next = fldActorStepFadeOffset(*value, step);
        if (0.0f == step) result = 1;
        else if (step < 0.0f && next <= -1.0f) {
            next = -1.0f; result = 1;
        } else if (step > 0.0f && next >= 0.0f) {
            next = 0.0f; result = 1;
        }
        *value = next;
    }
    return result;
}

const f32 fldHouseFadeOutStep[1] = {-0.04f};
const f32 fldHouseFadeInStep[1] = {0.04f};
const f32 fldHouseDefaultTaskOrder[1] = {-10000.0f};
const f32 fldHouseMotionFrameUnit[1] = {1.0f};

void fldHouseReadVisibilityEvent(fldHouseEventRecord *record, s8 *active, s8 *limit, s8 *targetIndex)
{
    if (record != 0 && active != 0 && limit != 0 && targetIndex != 0) {
        fldHouseVisibilityCommand *event = record->command;
        s32 type = record->orderOrRequest.word >> 16;
        if (event != 0) {
            switch (type) {
            case 0: *active = 1; *limit = event->visibilityLimit; *targetIndex = event->targetIndex; break;
            case 1: *active = 0; *limit = event->visibilityLimit; *targetIndex = event->targetIndex; break;
            case 4: *active = 1; *limit = event->visibilityLimit; *targetIndex = -1; break;
            }
        }
    }
}
#pragma dont_inline off

s32 fldHouseMatchOtherEventKey(fldHouseEventRecord *record, fldHouseEventRecord *key)
{
    s32 result = 0;
    if (record != 0 && key != 0 && record->kind == key->kind && record->key != key->key &&
        (record->orderOrRequest.word >> 16) == (key->orderOrRequest.word >> 16)) result = 1;
    return result;
}

s32 fldHouseMatchEventKey(fldHouseEventRecord *record, fldHouseEventRecord *key)
{
    s32 result = 0;
    if (record != 0 && key != 0 && record->kind == key->kind && record->key == key->key &&
        (record->orderOrRequest.word >> 16) == (key->orderOrRequest.word >> 16)) result = 1;
    return result;
}

static inline s32 valid_id(u32 id)
{
    s32 result = 0;
    if (id >= 20000 && id < 28599) result = 1;
    return result;
}

static inline s32 object_valid(fldHouseWork *work)
{
    s32 result = 0;
    if (fldActorHasRecord(work)) result = valid_id(work->resource->id);
    return result;
}

static inline s32 index_id(u32 id)
{
    s32 result = -1;
    if (valid_id(id)) {
        if (id < 23000) id -= 20000;
        else if (id < 26000) id -= 23000;
        else id -= 26000;
        result = (id % 10000) / 100;
    }
    return result;
}

static inline s32 object_index(fldHouseWork *work)
{
    s32 result = -1;
    if (fldActorHasRecord(work)) result = index_id(work->resource->id);
    return result;
}

fldHouseEventRecord *fldHouseFindVisibilityEvent(fldHouseWork *work)
{
    fldHouseEventRecord *result = 0;
    if (object_valid(work)) result = scptEventFindLowestOrderRecord(7, object_index(work));
    return result;
}

s32 fldVisibilityGetIdSide(u32 id)
{
    s32 result = -1;
    if (valid_id(id)) result = id >= 23000;
    return result;
}

s32 fldVisibilityGetIdDigit(u32 id)
{
    s32 result = -1;
    if (valid_id(id)) result = (id % 100) / 10;
    return result;
}

s32 fldVisibilityGetIdKey(u32 id)
{
    return index_id(id);
}

static inline void copy_flags(fldHouseWork *work, fldHouseEventRecord *record)
{
    if (work != 0 && record != 0) fldHouseReadVisibilityEvent(record, &work->visibilityActive, &work->visibilityLimit, &work->targetIndex);
}

static inline void set_event(fldHouseWork *work, fldHouseVisibilityCommand *event)
{
    if (work != 0) {
        work->activeCommand = event;
        if (event != 0) event->status = 1;
    } else {
        if (work != 0) work->activeCommand = 0;
        if (event != 0) event->status = 2;
    }
}

static inline void clear_event(fldHouseWork *work, fldHouseVisibilityCommand *event)
{
    if (work != 0) work->activeCommand = 0;
    if (event != 0) event->status = 2;
}

static inline void release_event(fldHouseWork *work)
{
    if (work != 0) clear_event(work, work->activeCommand);
}

u16 fldHouseResolveLoadEventState(fldHouseWork *work)
{
    u16 state = 1;
    if (work != 0) {
        fldHouseEventRecord *record = 0;
        state = work->loadState;
        if (fldActorHasParameterCount(work, 9)) record = scptEventFindLowestOrderRecord(7, work->resource->parameters->houseIndex);
        if (record != 0) {
            fldHouseVisibilityCommand *event = record->command;
            s32 type = record->orderOrRequest.word >> 16;
            if (event != 0) {
                switch (type) {
                case 0: copy_flags(work, record); set_event(work, event); state = 7; break;
                case 1: copy_flags(work, record); set_event(work, event); state = 10; break;
                case 2:
                    if (work->loadedMld == 0) { set_event(work, event); state = 2; }
                    else clear_event(work, event);
                    break;
                case 3:
                    clear_event(work, event);
                    if (work->loadedMld == 0) state = 4;
                    break;
                case 4: clear_event(work, event); copy_flags(work, record); break;
                case 5:
                    if (work->childTasks == 0) {
                        if (work->loadedMld != 0) { set_event(work, event); state = 6; }
                        else clear_event(work, event);
                    } else clear_event(work, event);
                    break;
                default: copy_flags(work, record); break;
                }
            }
        }
    }
    return state;
}

static inline fldHouseEventRecord *find_record(fldHouseWork *work, u32 type,
    s32 (*compare)(fldHouseEventRecord *, fldHouseEventRecord *))
{
    fldHouseEventRecord *result = 0;
    if (fldActorHasParameterCount(work, 9)) {
        fldHouseEventRecord key;
        u32 id = work->resource->parameters->houseIndex;
        key.kind = 7; key.key = id; key.orderOrRequest.word = type << 16;
        result = scptEventFindLowestOrderMatch(compare, &key);
    }
    return result;
}

static inline void cancel_record(fldHouseWork *work, u32 type)
{
    if (work != 0) {
        fldHouseEventRecord *record = find_record(work, type, fldHouseMatchEventKey);
        if (record != 0) {
            fldHouseVisibilityCommand *event = record->command;
            if (event != 0) event->status = 2;
        }
    }
}

static inline s32 other_records(fldHouseWork *work)
{
    s32 result = 0;
    if (find_record(work, 0, fldHouseMatchOtherEventKey) != 0 || find_record(work, 2, fldHouseMatchOtherEventKey) != 0 ||
        find_record(work, 3, fldHouseMatchOtherEventKey) != 0) result = 1;
    return result;
}

static inline void free_tasks(fldHouseWork *work)
{
    if (work != 0) {
        UnkTask **tasks = work->childTasks;
        if (tasks != 0) {
            if (tasks != 0) {
                UnkTask **taskCursor = tasks;
                while (*taskCursor != 0) { taskRequestDestroyAndDetach(*taskCursor); taskCursor++; }
                memFreeField(tasks);
            }
            work->childTasks = 0;
        }
    }
}

static inline s32 model_id(fldHouseWork *work)
{
    s32 result = 0;
    if (fldActorHasParameterCount(work, 9)) result = work->resource->parameters->houseIndex + 1;
    return result;
}

static inline void free_model(fldHouseWork *work)
{
    if (work != 0) {
        free_tasks(work);
        {
            s32 id = model_id(work);
            if (id > 0) collisionReleaseObjectSlot(id);
            if (work->loadedMld != 0) {
                mldUnregisterGroupOrId(-1, work->loadedMld);
                texReleaseMldTextures(work->loadedMld, 0);
                memFree(work->loadedMld);
                work->loadedMld = 0;
            }
        }
    }
}

static inline s32 finish_load(fldHouseWork *work)
{
    s32 result = 1;
    if (work != 0 && work->loadTask != 0) {
        result = 0;
        if (mldTaskIsLoadComplete(work->loadTask)) {
            work->loadedMld = mldTaskTakeLoadedData(work->loadTask);
            work->loadTask = 0;
            result = 1;
        }
    }
    return result;
}

static inline char *model_name(fldHouseWork *work, char *out)
{
    char *result = 0;
    if (fldActorHasParameterCount(work, 9) && out != 0) {
        s32 index = work->resource->parameters->houseIndex;
        s32 area = lbl_80311AC0.unk0;
        s32 letter = lbl_80311AC0.unk8;
        result = out;
        if (out != 0) {
            s8 suffix;
            if (index < 0 || (u32)index >= 27) suffix = 0;
            else suffix = fldHouseModelSuffixLetters[index];
            if (suffix == 0) result = 0;
            else sprintf(out, fldHouseModelPathFormat, lbl_8034746C, area, letter, suffix);
        }
    }
    return result;
}

static inline s32 start_load(UnkTask *task)
{
    s32 result = 1;
    if (task != 0) {
        fldHouseWork *work = task->unk24;
        if (work != 0) {
            char name[0x40];
            if (model_name(work, name) != 0) {
                result = 0;
                if (mldGetLoadGate() == 0) {
                    work->loadTask = mldTaskLoadMldDataAll(task, name);
                    if (work->loadTask != 0) result = 1;
                }
            }
        }
    }
    return result;
}

static inline UnkTask **make_tasks(UnkTask *task, fldHouseMldFile *model)
{
    UnkTask **result = 0;
    if (model != 0) {
        if (model->recordCount != 0) result = memAllocField((model->recordCount + 1) * sizeof(UnkTask *));
        if (result != 0) {
            UnkTask **taskCursor = result;
            u32 recordIndex = 0;
            while (recordIndex < model->recordCount) {
                *taskCursor = mapCreateFileRecordChildTask(task, recordIndex, model);
                if (*taskCursor == 0) break;
                taskCursor++; recordIndex++;
            }
            result[recordIndex] = 0;
        }
    }
    return result;
}

/* NON_MATCHING: fldHouseUpdateModelLoad - A three-worker permuter run and three source trials left inline lookup key stack order, register allocation and suffix sign extension differences. */
void fldHouseUpdateModelLoad(UnkTask *task)
{
    if (task != 0) {
        fldHouseWork *work = task->unk24;
        if (work != 0) {
            cancel_record(work, 4);
            switch (work->loadState) {
            case 0: work->loadState = 1;
            case 1:
                if (other_records(work)) free_model(work);
                {
                    u16 state = 1;
                    if (work != 0) {
                        state = fldHouseResolveLoadEventState(work);
                        switch (state) {
                        case 10: release_event(work); state = 1; break;
                        }
                    }
                    work->loadState = state;
                }
                break;
            case 2: case 3: case 4: case 5:
                cancel_record(work, 3);
                if (other_records(work)) {
                    if (work->loadTask != 0) {
                        if (!finish_load(work)) { mldTaskRequestRelease(work->loadTask); work->loadTask = 0; }
                    }
                    free_model(work); release_event(work); work->loadState = 1;
                } else {
                    switch (work->loadState) {
                    case 2: case 4:
                        if (start_load(task)) work->loadState++;
                        break;
                    case 3: case 5:
                        if (finish_load(work)) {
                            s32 id = model_id(work);
                            if (id > 0 && work->loadedMld != 0) {
                                collisionBuildObjectSlotWithNeighbors(id, work->loadedMld);
                                mldRegisterGroupById(id, work->loadedMld);
                            }
                            release_event(work); work->loadState = 1;
                        }
                        break;
                    }
                }
                break;
            case 6:
                if (work != 0 && work->loadedMld != 0 && work->childTasks == 0)
                    work->childTasks = make_tasks(task, work->loadedMld);
                release_event(work); work->loadState = 1;
                break;
            case 7:
                if (work != 0 && work->loadedMld != 0 && work->childTasks == 0)
                    work->childTasks = make_tasks(task, work->loadedMld);
                if (work != 0) work->fadeStep = fldHouseFadeOutStep[0];
                work->visibilityActive = 1; work->loadState = 8;
                break;
            case 8:
                if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) { release_event(work); work->loadState = 9; }
                break;
            case 9:
                {
                    u16 state = 9;
                    if (work != 0) {
                        state = fldHouseResolveLoadEventState(work);
                        switch (state) {
                        case 2: case 4: case 6: release_event(work); state = 9; break;
                        case 7: release_event(work); state = 9; break;
                        case 1: state = 9; break;
                        }
                    }
                    work->loadState = state;
                }
                break;
            case 10:
                if (work != 0) work->fadeStep = fldHouseFadeInStep[0];
                if (work->transitionRequest == 0) {
                    fldHouseTransitionRequest *request = 0;
                    if (fldActorHasParameterCount(work, 9)) {
                        request = memAllocField(sizeof(*request));
                        if (request != 0) {
                            u32 id = work->resource->parameters->houseIndex;
                            request->targetIndex = work->targetIndex; request->visibilityLimit = work->visibilityLimit;
                            request->createdFrame = lbl_803475C0; request->status = 0;
                            if (scptEventTryAddRecord(10, id, request, 0) == 0) {
                                memFreeField(request); request = 0;
                            }
                        }
                    }
                    work->transitionRequest = request;
                }
                work->loadState = 11;
                break;
            case 11:
                if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) {
                    fldHouseTransitionRequest *request = work->transitionRequest;
                    s32 done = 1;
                    if (request != 0) {
                        if ((request->status == 0 && lbl_803475C0 == request->createdFrame) ||
                            (request->status == 1 && lbl_803475C0 != request->createdFrame)) done = 0;
                    }
                    if (done) {
                        release_event(work); free_tasks(work);
                        request = work->transitionRequest;
                        {
                            s32 removed = 0;
                            if (request != 0 && fldActorHasParameterCount(work, 9)) {
                                removed = scptEventRemoveRecordByKey(10, work->resource->parameters->houseIndex, request);
                                if (removed == 1) memFreeField(request);
                            }
                            if (removed != 0) work->transitionRequest = 0;
                        }
                        work->loadState = 1;
                    }
                }
                break;
            case 12: break;
            }
        }
    }
}

/* NON_MATCHING: hload - A three-worker permuter run and three source trials left the child list and traversal pointer in opposite preserved registers. */
void hload(UnkTask *task)
{
    if (task != 0) {
        UnkTask **tasks;
        register fldHouseWork *work = task->unk24;
        if (work != 0) {
            switch (task->unk19[0]) {
            case 0:
                if (work != 0) {
                    work->loadTask = 0; work->loadedMld = 0; work->childTasks = 0; work->activeCommand = 0;
                    work->transitionRequest = 0; work->visibilityActive = 0; work->visibilityLimit = 0; work->targetIndex = -1;
                }
                if (work != 0) work->loadState = 0;
                task->unk19[0] = 1; break;
            case 1: fldHouseUpdateModelLoad(task); break;
            case 2: case 255:
                if (work != 0) {
                    if (work != 0) {
                        tasks = work->childTasks;
                        if (tasks != 0) {
                            if (tasks != 0) {
                                UnkTask **taskCursor = tasks;
                                while (*taskCursor != 0) { taskRequestDestroyAndDetach(*taskCursor); taskCursor++; }
                                memFreeField(tasks);
                            }
                            work->childTasks = 0;
                        }
                    }
                    {
                        s32 id = model_id(work);
                        if (id > 0) collisionReleaseObjectSlot(id);
                        if (work->loadedMld != 0) {
                            mldUnregisterGroupOrId(-1, work->loadedMld);
                            texReleaseMldTextures(work->loadedMld, 0);
                            memFree(work->loadedMld);
                            work->loadedMld = 0;
                        }
                    }
                }
                mapReleaseTaskRecordAndCollider(task); break;
            case 254: break;
            }
        }
    }
}

static inline s32 object_digit(fldHouseWork *work)
{
    s32 result = -1;
    if (fldActorHasRecord(work)) result = fldVisibilityGetIdDigit(work->resource->id);
    return result;
}
static inline s32 object_side(fldHouseWork *work)
{
    s32 result = -1;
    if (fldActorHasRecord(work)) result = fldVisibilityGetIdSide(work->resource->id);
    return result;
}
static inline s32 range_test(s32 side, s32 digit, s32 limit)
{
    s32 result = 0;
    if (digit > 0 && ((side == 0 && digit >= limit) || (side == 1 && digit > limit))) result = 1;
    return result;
}
static inline s32 in_range(fldHouseWork *work, s32 limit)
{
    s32 digit = object_digit(work);
    s32 side = object_side(work);
    return range_test(side, digit, limit);
}
static inline s32 same_object(fldHouseWork *work)
{
    s32 result = 0;
    if (fldActorHasParameterCount(work, 9) && (u32)(s32)work->targetIndex == work->resource->parameters->houseIndex) result = 1;
    return result;
}
static inline void draw_object(fldHouseWork *work)
{
    if (work != 0) {
        if (work->textureList == 0 || work->textureList->textureCount == 0) {
            fldHouseDrawState state;
            drawStateCopyCurrent(&state); drawStatePush(&state); actorDrawMotion(work); drawStatePop(0);
        } else actorDrawMotion(work);
    }
}
static inline void end_task(UnkTask *task)
{
    if (task != 0) {
        fldHouseWork *work = task->unk24;
        if (work != 0) {
            if (work->textureList != 0 && work->textureList->textureCount != 0) texListRelease(work->textureList, 0);
            mapReleaseTaskRecordAndCollider(task);
        }
    }
}
static inline void set_request(fldHouseWork *work, fldHouseTransitionRequest *request)
{
    if (work != 0) {
        work->transitionRequest = request;
        if (request != 0) request->status = 1;
    } else {
        if (work != 0) work->transitionRequest = 0;
        if (request != 0) request->status = 2;
    }
}
static inline void clear_request(fldHouseWork *work)
{
    if (work != 0) {
        fldHouseTransitionRequest *request = work->transitionRequest;
        if (work != 0) work->transitionRequest = 0;
        if (request != 0) request->status = 2;
    }
}
static inline fldHouseEventRecord *get_record(fldHouseWork *work, s32 category)
{
    fldHouseEventRecord *result = 0;
    if (object_valid(work) && fldActorHasParameterCount(work, 9)) result = scptEventFindLowestOrderRecord(category, object_index(work));
    return result;
}

void fldHouseUpdateInteriorTransition(UnkTask *task, const fldHouseTransitionCallbacks *functions)
{
    if (task != 0) {
        fldHouseWork *work = task->unk24;
        if (work != 0) {
            s32 valid = 0;
            if (functions != 0 && functions->initialize != 0 && functions->startEnter != 0 && functions->finishEnter != 0 &&
                functions->startExit != 0 && functions->reset != 0 && functions->step != 0) valid = 1;
            if (valid) {
                fldHouseEventRecord *record = get_record(work, 7);
                copy_flags(work, record);
                switch (task->unk19[0]) {
                case 0:
                    if (work->textureList != 0 && work->textureList->textureCount != 0) texLoadTexList(work->textureList);
                    if (work != 0) {
                        fldActorSetCameraPreset(0, work); work->unk74 = 5; work->transitionFrames = 0; work->transitionRequest = 0;
                        if (work->collider != 0) work->collider->acceptCollision = fldActorAcceptColliderIdOne;
                    }
                    functions->initialize(work); task->unk19[0] = 1; task->unk20 = fldHouseDefaultTaskOrder[0];
                case 1:
                    if (work->visibilityActive != 0) {
                        if (!in_range(work, work->visibilityLimit)) task->unk19[0] = 6;
                        else {
                            if (work != 0) work->fadeStep = fldHouseFadeOutStep[0];
                            if (same_object(work)) { functions->startEnter(work); task->unk19[0] = 3; }
                            else task->unk19[0] = 2;
                        }
                        colliderListRemove(work->collider);
                    }
                    draw_object(work); break;
                case 2:
                    if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) task->unk19[0] = 4;
                    draw_object(work); break;
                case 3:
                    {
                        s32 ready = functions->step(work);
                        if (ready) functions->finishEnter(work);
                        if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep) && ready) task->unk19[0] = 4;
                        draw_object(work);
                    }
                    break;
                case 4:
                    if (work->visibilityActive == 0 || !in_range(work, work->visibilityLimit)) {
                        if (work != 0) work->fadeStep = fldHouseFadeInStep[0];
                        functions->reset(work);
                        if (work->visibilityActive == 0) {
                            if (same_object(work)) task->unk19[0] = 8;
                            else task->unk19[0] = 7;
                        } else task->unk19[0] = 5;
                    }
                    break;
                case 5:
                    if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) task->unk19[0] = 6;
                    draw_object(work); break;
                case 6:
                    if (work->visibilityActive == 0) {
                        if (work != 0) work->fadeStep = fldHouseFadeInStep[0];
                        functions->reset(work); task->unk19[0] = 7;
                    } else if (in_range(work, work->visibilityLimit)) {
                        if (work != 0) work->fadeStep = fldHouseFadeOutStep[0];
                        functions->reset(work); task->unk19[0] = 2;
                    }
                    draw_object(work); break;
                case 7:
                    if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) { colliderListInsert(work->collider); task->unk19[0] = 1; }
                    draw_object(work); break;
                case 8:
                    functions->finishEnter(work); work->transitionFrames = 30; task->unk19[0] = 9;
                case 9:
                    if (work->transitionRequest == 0) {
                        record = get_record(work, 10);
                        if (work != 0 && record != 0) {
                            fldHouseTransitionRequest *request = record->orderOrRequest.request;
                            s32 type = (s32)record->command;
                            if (request != 0) {
                                switch (type) {
                                case 0:
                                    if (work->transitionRequest == 0 && request->status == 0) set_request(work, request);
                                    break;
                                }
                            }
                        }
                    }
                    {
                        s32 count = work->transitionFrames;
                        if (count > 0) count--;
                        work->transitionFrames = count;
                        if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep) && work->transitionFrames <= 0) task->unk19[0] = 10;
                    }
                    draw_object(work); break;
                case 10: functions->startExit(work); task->unk19[0] = 11;
                case 11:
                    if (functions->step(work)) {
                        colliderListInsert(work->collider); functions->reset(work); clear_request(work); task->unk19[0] = 1;
                    }
                    draw_object(work); break;
                case 13: case 255: end_task(task); break;
                case 254: break;
                }
            }
        }
    }
}

s32 fldHouseIsMotionComplete(fldHouseWork *work) { return work->motionComplete != 0; }
void fldHouseResetMotionTransition(fldHouseWork *work)
{
    if (work != 0) { work->motionFrame = 0.0f; work->motionSpeed = 0.0f; work->motionComplete = 1; }
}
void fldHouseStartReverseMotion(fldHouseWork *work)
{
    if (work != 0) {
        f32 speed = fldHouseMotionFrameUnit[0];
        if (fldActorHasParameterCount(work, 10)) speed = fldActorGetScaledParameterAlt(work, 9);
        work->motionSpeed = -speed; work->motionComplete = 0;
    }
}
void fldHouseSetMotionToLastFrame(fldHouseWork *work)
{
    if (work != 0) {
        work->motionFrame = work->motion != 0 ? (f32)work->motion->unk4 - fldHouseMotionFrameUnit[0] : 0.0f;
        work->motionSpeed = 0.0f; work->motionComplete = 1;
    }
}
void fldHouseStartForwardMotion(fldHouseWork *work)
{
    if (work != 0) {
        f32 speed = fldHouseMotionFrameUnit[0];
        if (fldActorHasParameterCount(work, 10)) speed = fldActorGetScaledParameterAlt(work, 9);
        work->motionSpeed = speed; work->motionComplete = 0;
    }
}
void fldHouseInitializeMotionTransition(fldHouseWork *work)
{
    if (work != 0) {
        work->motionFrame = 0.0f; work->motionSpeed = 0.0f; work->motionComplete = 0;
        if (fldActorHasRecordMotionIndex(work, 1)) work->secondaryMotion = work->resource->motions->unk8;
    }
}
void housein2(UnkTask *task) { fldHouseUpdateInteriorTransition(task, &fldHouseMotionTransitionCallbacks); }

static inline s32 reached(s16 value, s16 target, f32 step)
{
    s32 result = 0;
    if (0.0f == step || (step < 0.0f && value <= target) ||
        (step > 0.0f && value >= target)) result = 1;
    return result;
}
static inline void set_angle(fldHouseWork *work, s32 angle)
{
    if (work != 0) {
        work->targetYaw = angle; work->yaw = work->targetYaw;
        if (fldActorHasRecord(work)) work->yaw += (s32)(182.04445f * work->resource->baseYawDegrees);
    }
}
static inline s32 advance_angle(fldHouseWork *work, s32 target, f32 step)
{
    s32 result = 0;
    s16 limit = target;
    if (work == 0) result = 1;
    else {
        s32 angle = work->targetYaw;
        s16 current = angle;
        if (reached(current, limit, step)) result = 1;
        else {
            angle += (s16)(s32)(182.04445f * step);
            current = angle;
            if (reached(current, limit, step)) { angle = target; result = 1; }
            set_angle(work, angle);
        }
    }
    return result;
}

/* NON_MATCHING: fldHouseStepYawTransition - signed halfword temporaries, redundant extensions and preserved register assignment differ. */
s32 fldHouseStepYawTransition(fldHouseWork *work)
{
    /* [V] The original reads both floats before the inline null check. */
    return advance_angle(work, (s32)(182.04445f * work->targetYawDegrees), work->yawStepDegrees);
}

const f32 fldHouseYawSpeedDivisor[1] = {30.0f};
void fldHouseResetYawTransition(fldHouseWork *work)
{
    if (work != 0) { set_angle(work, 0); work->yawStepDegrees = 0.0f; work->targetYawDegrees = 0.0f; }
}
void fldHouseStartYawToZero(fldHouseWork *work)
{
    if (work != 0 && fldActorHasParameterCount(work, 11)) {
        if (&work->yawStepDegrees != 0 && &work->targetYawDegrees != 0) {
            work->targetYawDegrees = 0.0f;
            work->yawStepDegrees = (f32)work->resource->parameters->yawSpeed / fldHouseYawSpeedDivisor[0];
            if ((s16)work->targetYaw > 0) work->yawStepDegrees = -work->yawStepDegrees;
        }
    }
}
static inline f32 target_angle(fldHouseWork *work)
{
    f32 result = 0.0f;
    if (fldActorHasParameterCount(work, 11)) result = (f32)work->resource->parameters->targetYawDegrees;
    return result;
}
void fldHouseSetConfiguredYaw(fldHouseWork *work)
{
    if (work != 0) {
        f32 angle = target_angle(work);
        set_angle(work, (s32)(182.04445f * angle));
    }
}
static inline void angle_target(fldHouseWork *work, f32 *speed, f32 *target)
{
    if (speed != 0 && target != 0) {
        *speed = (f32)work->resource->parameters->yawSpeed / fldHouseYawSpeedDivisor[0];
        *target = target_angle(work);
        if (*target < 0.0f) *speed = -*speed;
    }
}
void fldHouseStartYawToConfiguredAngle(fldHouseWork *work)
{
    if (work != 0 && fldActorHasParameterCount(work, 11)) {
        angle_target(work, &work->yawStepDegrees, &work->targetYawDegrees);
    }
}
void fldHouseResetTargetRotation(fldHouseWork *work)
{
    if (work != 0) { work->targetPitch = 0; work->targetYaw = 0; work->targetRoll = 0; }
}
void housein1(UnkTask *task) { fldHouseUpdateInteriorTransition(task, &fldHouseYawTransitionCallbacks); }
s32 fldVisibilityTestThreshold(s32 side, s32 digit, s32 limit)
{
    return range_test(side, digit, limit);
}
s32 fldVisibilityTestActorThreshold(fldHouseWork *work, s32 limit) { return in_range(work, limit); }
s32 fldVisibilityIsEncodedId(u32 id) { return valid_id(id); }

/* NON_MATCHING: house - the guarded flag copy removes a redundant record initialization and changes the lookup branch span. */
void house(UnkTask *task)
{
    if (task != 0) {
        fldHouseWork *work = task->unk24;
        if (work != 0) {
            fldHouseEventRecord *record = 0;
            if (fldActorHasParameterCount(work, 8)) {
                record = fldHouseFindVisibilityEvent(work);
                copy_flags(work, record);
            }
            switch (task->unk19[0]) {
            case 0:
                if (work->textureList != 0 && work->textureList->textureCount != 0) texLoadTexList(work->textureList);
                fldActorSetCameraPreset(0, work); work->unk74 = 5; task->unk19[0] = 1;
            case 1:
                if (!fn_801C5E94(work)) break;
                task->unk19[0] = 2;
            case 2:
                if (work->visibilityActive != 0 && in_range(work, work->visibilityLimit)) {
                    if (work != 0) work->fadeStep = fldHouseFadeOutStep[0];
                    task->unk19[0] = 3;
                    if (work->id < 23000) {
                        fldHouseParameters *parameter = work->resource->parameters;
                        s32 value = parameter->count > 3 ? parameter->drawOrderOffset : 0;
                        task->unk20 = value > 0 ? (f32)-value : fldHouseDefaultTaskOrder[0];
                    }
                }
                draw_object(work); break;
            case 3:
                if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) task->unk19[0] = 4;
                draw_object(work); break;
            case 4:
                if (work->visibilityActive == 0 || !in_range(work, work->visibilityLimit)) {
                    if (work != 0) work->fadeStep = fldHouseFadeInStep[0];
                    task->unk19[0] = 5;
                }
                break;
            case 5:
                if (fldVisibilityStepFadeToEndpoint(&work->visibilityOffset, work->fadeStep)) { task->unk19[0] = 2; task->unk20 = 0.0f; }
                draw_object(work); break;
            case 7: case 255: end_task(task); break;
            case 254: break;
            }
        }
    }
}
