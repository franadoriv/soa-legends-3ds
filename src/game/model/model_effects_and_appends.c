#include "game/model/model_effects_and_appends.h"
#include "game/memory.h"
#include "game/battle/b_action_match.h"

extern UnkTask *bEffectCreateCountedTask(UnkTaskCallback);
extern s32 memAllocFilled(void **, u32, u8);
extern UnkTask *bActorGetTaskByIdOrDefault(s8);
extern void effShrinkFadeTask(UnkTask *);
extern void bEffectDetachedPartBounceTask(UnkTask *);
extern void bEffectTargetFadeSequenceTask(UnkTask *);
extern UnkTask *mldFindTaskById(u32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 texLoadTexList(mldAppendTextureListView *);
extern s32 texListRelease(mldAppendTextureListView *, s32);

extern s16 *lbl_80302D48[];
extern u32 lbl_80347494;
/* [V] This unit owns the 0x30-byte state at 80302D78-80302DA8.
 * The C object's BSS alignment is 8; the reference object's alignment is 4.
 * Keep the assembly fallback until the code and section metadata both match. */
bEffectDetachedPart *bEffectDetachedPartLists[12];

s32 bEffectStartShrinkFade(bEffectCommandView *command, UnkTask *owner)
{
    UnkTask *task;
    bEffectOwnerWorkView *work;
    bEffectActorRenderView *actor;
    bEffectActorRequestView *request;
    bEffectModelWorkView *effect;

    work = owner->unk24;
    request = command->request;
    actor = work->render;
    if (bActorMatchesActionCondition((bActionConditionView *)request,
                   (bActionMatchActorView *)actor) != 0) {
        task = bEffectCreateCountedTask(effShrinkFadeTask);
        memAllocFilled(&task->unk24, 0x100, 0);
        effect = task->unk24;
        effect->owner = owner;
        effect->request = request;
        effect->modelNode = actor->modelRoot;
        effect->textureList = work->textureList;
        effect->scaleX = work->scaleX;
        effect->scaleY = work->scaleY;
        effect->scaleZ = work->scaleZ;
        effect->drawMode = work->drawMode;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartDetachedPartBounce(bEffectCommandView *command, UnkTask *owner)
{
    UnkTask *task;
    bEffectOwnerWorkView *work;
    bEffectActorRenderView *actor;
    bEffectActorRequestView *request;
    bEffectModelWorkView *effect;

    work = owner->unk24;
    request = command->request;
    actor = work->render;
    if (bActorMatchesActionCondition((bActionConditionView *)request,
                   (bActionMatchActorView *)actor) != 0) {
        task = bEffectCreateCountedTask(bEffectDetachedPartBounceTask);
        memAllocFilled(&task->unk24, 0x114, 0);
        effect = task->unk24;
        effect->owner = owner;
        effect->request = request;
        effect->modelNode = bFindModelNodeByPreorderIndex(actor->modelRoot, (u16)request->unk10);
        effect->textureList = work->textureList;
        effect->scaleX = work->scaleX;
        effect->scaleY = work->scaleY;
        effect->scaleZ = work->scaleZ;
        effect->drawMode = work->drawMode;
    } else {
        return 0;
    }
    return 1;
}

s32 bEffectStartTargetFadeSequence(bEffectCommandView *command, UnkTask *owner)
{
    UnkTask *task;
    bEffectActorRequestView *request;
    bEffectModelWorkView *effect;

    request = command->request;
    if (bActorMatchesActionCondition((bActionConditionView *)request,
                   (bActionMatchActorView *)((bEffectOwnerWorkView *)owner->unk24)->render) != 0) {
        task = bEffectCreateCountedTask(bEffectTargetFadeSequenceTask);
        memAllocFilled(&task->unk24, 0x28, 0);
        effect = task->unk24;
        effect->owner = owner;
        effect->request = request;
    } else {
        return 0;
    }
    return 1;
}

void bEffectSetDetachedPartState(s16 actorIndex, s16 partId, u32 state)
{
    bEffectFindDetachedPart(bEffectDetachedPartLists[actorIndex], partId)->stateWord = state;
}

bEffectDetachedPart *bEffectFindDetachedPart(bEffectDetachedPart *node, s16 partId)
{
    if (node->partId == partId) {
        return node;
    }
    if (node->next == 0) {
        return 0;
    }
    return bEffectFindDetachedPart(node->next, partId);
}

bEffectDetachedPart *bEffectGetLastDetachedPart(bEffectDetachedPart *node)
{
    if (node->next == 0) {
        return node;
    }
    return bEffectGetLastDetachedPart(node->next);
}

s32 bEffectRemoveDetachedPart(s16 actorIndex, s16 partId)
{
    bEffectDetachedPart *node;
    bEffectDetachedPart *previous;

    if (bEffectDetachedPartLists[actorIndex] == 0) {
        return 0;
    }
    node = bEffectFindDetachedPart(bEffectDetachedPartLists[actorIndex], partId);
    if (node == 0) {
        return 0;
    }
    previous = node->previous;
    if (previous == 0) {
        if (node->next == 0) {
            bEffectDetachedPartLists[actorIndex] = 0;
            memFree(lbl_80302D48[actorIndex]);
            lbl_80302D48[actorIndex] = 0;
        } else {
            bEffectDetachedPartLists[actorIndex] = node->next;
            bEffectDetachedPartLists[actorIndex]->previous = 0;
        }
    } else {
        previous->next = node->next;
    }
    /* [V] The original does not repair the successor's previous link. */
    memFree(node);
    return 1;
}

s32 bEffectRegisterDetachedPart(s16 actorIndex, s16 partId)
{
    bEffectDetachedPart **head;
    bEffectDetachedPart *last;
    bEffectDetachedPart *allocated;
    bEffectDetachedPart *node;
    bEffectOwnerWorkView *work;
    s16 **partIds;
    s32 slotIndex;
    s16 modelNodeCount;

    /* [V] Task lookup narrows to s8; the state actorIndex narrows only to s16. */
    work = bActorGetTaskByIdOrDefault((s8)actorIndex)->unk24;
    if (partId == 0) {
        return 0;
    }
    head = &bEffectDetachedPartLists[actorIndex];
    if (*head == 0) {
        memAllocFilled((void **)head, 0x14, 0);
        if (*head == 0) {
            return 0;
        }
        partIds = &lbl_80302D48[actorIndex];
        memAllocFilled((void **)partIds, work->modelNodeCount * 2, 0);
        if (*partIds == 0) {
            memFree(*head);
            *head = 0;
            return 0;
        }
        node = *head;
    } else {
        if (bEffectFindDetachedPart(*head, partId) != 0) {
            return 0;
        }
        last = bEffectGetLastDetachedPart(*head);
        memAllocFilled((void **)&last->next, 0x14, 0);
        allocated = last->next;
        if (allocated == 0) {
            return 0;
        }
        node = allocated;
        allocated->previous = last;
    }
    node->partId = partId;
    node->stateWord = 0;
    modelNodeCount = work->modelNodeCount;
    for (slotIndex = 0; slotIndex < modelNodeCount; slotIndex++) {
        if (lbl_80302D48[actorIndex][slotIndex] == 0) {
            lbl_80302D48[actorIndex][slotIndex] = partId;
            break;
        }
    }
    /* [V] A full or nonpositive-length table still returns success. */
    return 1;
}

void fn_8008F75C(char *file, char *message, char *context, const char *detail)
{
    /* [V] A single return; both 68190/68348 callers pass four strings and
     * discard R3 (80068300/800683B8). */
}

void append(UnkTask *task)
{
    UnkTask *owner;
    mldAppendWorkView *work;
    mldAppendWorkView *other;
    mldAppendWorkView *next;
    mldAppendModelWord *entry;
    mldAppendModelTableView *models;
    mldAppendModelBlockView *model;
    mldAppendTextureListView *resource;
    s32 modelIndex;

    work = task->unk24;
    switch (task->unk19[0]) {
    case 0xFE:
    case 0:
        owner = mldFindTaskById(work->sourceObjectId);
        if (owner == 0) {
            mapReleaseTaskRecordAndCollider(task);
            return;
        }
        if (work->record->textures != 0) {
            texLoadTexList(work->record->textures);
        }
        models = work->record->models;
        entry = (mldAppendModelWord *)models;
        for (modelIndex = 0; modelIndex < models->count; entry++, modelIndex++) {
            model = entry[1].model;
            if (model != 0) {
                resource = &model->textures;
                if (resource->count != 0) {
                    texLoadTexList(resource);
                }
            }
        }
        other = owner->unk24;
        next = other->nextAppend;
        other->nextAppend = work;
        work->nextAppend = next;
        task->unk19[0] = 10;
        return;
    case 0xFF:
        owner = mldFindTaskById(work->sourceObjectId);
        if (owner != 0) {
            other = owner->unk24;
            while (other != 0) {
                next = other->nextAppend;
                if (next == work) {
                    other->nextAppend = work->nextAppend;
                    break;
                }
                other = next;
            }
        }
        if (work->record->textures != 0) {
            texListRelease(work->record->textures, 0);
        }
        models = work->record->models;
        entry = (mldAppendModelWord *)models;
        for (modelIndex = 0; modelIndex < models->count; entry++, modelIndex++) {
            model = entry[1].model;
            if (model != 0) {
                resource = &model->textures;
                if (resource->count != 0) {
                    texListRelease(resource, 0);
                }
            }
        }
        mapReleaseTaskRecordAndCollider(task);
        /* fallthrough */
    case 10:
        return;
    }
}

/* NON_MATCHING: mldFindMotionWithAppends - pass 1: Two motion-temporary forms retain signed bounds and first nonzero lookup; indexed load scheduling differs. */
mldAppendMotionView *mldFindMotionWithAppends(mldAppendWorkView *work, s32 motionIndex)
{
    mldAppendMotionTableView *motions;
    mldAppendMotionTableView *appendMotions;
    mldAppendWorkView *other;
    mldAppendMotionView *motion;
    mldAppendMotionView *appendMotion;

    motions = work->record->motions;
    if (motions->count > motionIndex) {
        motion = motions->entries[motionIndex];
    } else {
        motion = 0;
    }
    if (motion != 0) {
        return motion;
    }
    for (other = work->nextAppend; other != 0; other = other->nextAppend) {
        appendMotions = other->record->motions;
        if (appendMotions->count > motionIndex) {
            appendMotion = appendMotions->entries[motionIndex];
        } else {
            appendMotion = 0;
        }
        if (appendMotion != 0) {
            return appendMotion;
        }
    }
    return 0;
}

u32 mapGenerateAppendObjectId(void)
{
    if (lbl_80347494++ > 0xFFDCU) {
        lbl_80347494 = 0xFDE8;
    }
    return lbl_80347494;
}

void mapResetAppendObjectIdCounter(void)
{
    lbl_80347494 = 0xFDE8;
}
