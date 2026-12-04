#include "game/model/model_instance_motion.h"

typedef nodeObject Node;
typedef mldInstanceResourceView Resource;
typedef mldInstanceTextureList TextureList;
typedef mldModelInstanceView ModelInstance;
typedef bActorMotionStateView Actor;
typedef bActorMotionWorkView Work;
typedef bActorMotionDescriptorView ActionDescriptor;

typedef struct mldInstanceObjectBlockView {
    Node *model;
    u32 byteSize;
    TextureList textures;
} mldInstanceObjectBlockView;

/* [V] Three separately referenced scalar constants. The original extra
 * alignment word is not synthesized as an unused initializer. */
static const f32 mldDefaultInstanceScale = 1.0f;
static const f32 bActorMotionZero = 0.0f;
static const f32 bActorMotionUnit = 1.0f;

extern void *memset(void *, s32, u32);
extern u32 bAcquireMldResourceByName(char *, char *, Resource **);
extern void mldGetRecordFirstModelBlock(mldInstanceDirectoryView *, mldInstanceObjectBlockView **, s32);
extern s32 texLoadTexList(TextureList *);
extern s32 bActorFindDescriptorIndex(Work *, s16, s16);
extern s32 bIsMldLoadedByName(char *);
extern void bDestroyMldResource(Resource *, s32);
extern void bActorBuildExternalMotionModelName(s16, s16, s16, char *);
extern s32 bActorLoadExternalMotionModel(s16, s16, s16, void *);
extern s32 mldGetRecordMotion(mldInstanceDirectoryView *, void **, u32, s32);

Resource *mldLoadModelInstance(char *directory, char *name, ModelInstance *out, s16 recordIndex, u8 textureMode)
{
    ModelInstance *descriptor;
    char *filename;
    s32 status;
    Resource *resource;
    mldInstanceObjectBlockView *found;
    mldInstanceRecordView *record;

    descriptor = out;
    filename = name;
    memset(descriptor, 0, 0x4C);
    descriptor->recordIndex = recordIndex;
    descriptor->scaleX = mldDefaultInstanceScale;
    descriptor->scaleY = mldDefaultInstanceScale;
    descriptor->scaleZ = mldDefaultInstanceScale;
    status = bAcquireMldResourceByName(directory, filename, &resource);
    if ((s16)status != 0) {
        descriptor->resource = resource;
        descriptor->recordIndex = recordIndex;
    } else {
        return 0;
    }
    mldGetRecordFirstModelBlock(resource->modelData, &found, recordIndex);
    if (found != 0) {
        descriptor->model = found->model;
        descriptor->textures = &found->textures;
        nodeCountTree(descriptor->model, &descriptor->nodeCount);
    }
    if (descriptor->textures != 0) {
        record = resource->modelData->records;
        if (textureMode == 3) {
            if (record->textures->count != 0) {
                descriptor->recordTextures = record->textures;
            }
        } else {
            if (found != 0 && record->textures->count != 0) {
                descriptor->textures = record->textures;
            } else if (found == 0 && record->textures->count != 0) {
                descriptor->textures = record->textures;
            } else if (found == 0) {
                return 0;
            }
        }
    }
    if ((s16)status == 1) {
        if (descriptor->textures != 0) {
            if (descriptor->textures->entries != 0) {
                if (!(resource->flags & 0x20000000)) {
                    descriptor->textureLoadResult = texLoadTexList(descriptor->textures);
                }
            } else {
                descriptor->textures = 0;
            }
        }
        if (descriptor->model != 0) {
            nodeApplyModelNameHideRule((s8 *)filename, descriptor->model);
            nodeCloneTree(descriptor->model, &resource->nodeTemplate);
            if (descriptor->recordTextures != 0 && !(resource->flags & 0x20000000)) {
                texLoadTexList(descriptor->recordTextures);
            }
        }
    } else if (descriptor->model != 0 && resource->nodeTemplate == 0) {
        nodeCloneTree(descriptor->model, &resource->nodeTemplate);
    }
    return resource;
}

void nodeModifyHierarchyFlags(Node *node, u32 mask, u8 operation)
{
    nodeModifyFlagsRecursive(node, mask, operation);
}

void nodeModifyFlagsRecursive(Node *node, u32 mask, u8 operation)
{
    switch (operation) {
    case 0: node->evalFlags |= mask; break;
    case 1: node->evalFlags &= mask; break;
    case 2: node->evalFlags ^= mask; break;
    }
    if (node->child != 0) nodeModifyFlagsRecursive(node->child, mask, operation);
    if (node->sibling != 0) nodeModifyFlagsRecursive(node->sibling, mask, operation);
}

void modelSetHierarchyVisible(Node *node, u8 visible)
{
    modelSetHierarchyVisibleRecursive(node, visible);
}

void modelSetHierarchyVisibleRecursive(Node *node, u8 visible)
{
    if (node->model != 0) {
        if (visible == 0) node->evalFlags |= 8;
        else node->evalFlags &= ~8;
    }
    if (node->child != 0) modelSetHierarchyVisibleRecursive(node->child, visible);
    if (node->sibling != 0) modelSetHierarchyVisibleRecursive(node->sibling, visible);
}

s32 bActorIsActionMotionAtStart(UnkTask *task, s16 actionKind, s16 actionSubtype)
{
    Work *work = task->unk24;
    Actor *actor = work->actor;
    s32 index;
    s16 motionId;

    if (actor->motionFlags & 2) {
        index = bActorFindDescriptorIndex(work, actionKind, actionSubtype);
        if ((actionKind == 2 || actionKind == 7) && actor->idleDescriptorOverride != 0) {
            motionId = actor->descriptors[actor->idleDescriptorOverride].motionId;
        } else {
            motionId = actor->descriptors[(s16)index].motionId;
        }
        if (actor->motionId == motionId) return 1;
        return 0;
    }
    return 0;
}

void bActorUpdateMotionStartFlag(UnkTask *task)
{
    Actor *actor = ((Work *)task->unk24)->actor;

    /* Keep the separately referenced zero out of the compiler's literal pool. */
    if (*(const volatile f32 *)&bActorMotionZero == actor->frameOrBlendWeight) {
        actor->motionFlags |= 2;
    } else {
        if (actor->motionFlags & 2) actor->motionFlags &= ~2;
    }
}

s32 bActorPollMotionBlendComplete(UnkTask *task)
{
    Actor *actor = ((Work *)task->unk24)->actor;

    if (!(actor->actionFlags & 0x80000000)) return 1;
    /* Keep the separately referenced scalar out of the compiler's literal pool. */
    if (actor->frameOrBlendWeight >= *(const volatile f32 *)&bActorMotionUnit) {
        actor->actionFlags &= ~0x80000000;
        return 1;
    }
    return 0;
}

#pragma dont_inline on
s32 bActorSetMotion(Work *work, u32 motionId, f32 startFrame, f32 frameStep,
                 u32 flags, s16 actionKind, s16 actionSubtype)
{
    char name[32];
    void *primary;
    void *secondary = 0;
    Actor *actor = work->actor;
    mldInstanceDirectoryView *model;
    s16 selected;

    if ((u16)motionId == actor->motionId && !(flags & 0x04000000) &&
        !(actor->actionFlags & 1) && !(actor->motionFlags & 0x80000)) {
        return 1;
    }
    if (flags & 0x80000) {
        bActorBuildExternalMotionModelName(actor->actionKind, actor->actionSubtype, actor->modelId, name);
        if (bIsMldLoadedByName(name) == 0) {
            if (actor->motionResource.resource != 0) bDestroyMldResource(actor->motionResource.resource, 1);
        }
        bActorLoadExternalMotionModel(actionKind, actionSubtype, actor->modelId, &actor->motionResource);
        model = actor->motionResource.resource->modelData;
        selected = 0;
    } else {
        model = work->base.resource->modelData;
        selected = motionId;
    }
    if (mldGetRecordMotion(model, &primary, selected, work->base.recordIndex) == 0) return 0;
    if (flags & 0x40000000) {
        if (mldGetRecordMotion(model, &secondary, selected + 1, work->base.recordIndex) == 0) return 0;
    }
    actor->motion = primary;
    actor->motionId = motionId;
    actor->frameOrBlendWeight = startFrame;
    actor->frameOrBlendStep = frameStep;
    actor->motionComplete = 0;
    actor->shapeMotion = secondary;
    return 1;
}

#pragma dont_inline reset

/* NON_MATCHING: bActorPlayCurrentDescriptorMotion - The local pointer is spilled in a private stack word; scalar pooling and pure argument scheduling differ. */
s32 bActorPlayCurrentDescriptorMotion(UnkTask *task)
{
    Work *work = task->unk24;
    Actor *actor = work->actor;
    /* Keep the selected-record pointer live on the type-mismatch return. */
    ActionDescriptor *volatile currentDescriptor = &actor->descriptors[actor->descriptorIndex];
    s16 actionKind;
    s16 motionId;

    if (currentDescriptor->category != 1) return 0;
    actionKind = actor->actionKind;
    if ((actionKind == 2 || actionKind == 7) && actor->idleDescriptorOverride != 0) {
        motionId = actor->descriptors[actor->idleDescriptorOverride].motionId;
    } else {
        motionId = actor->descriptors[actor->descriptorIndex].motionId;
    }
    bActorSetMotion(work, (u16)motionId, bActorMotionZero, actor->descriptors[actor->descriptorIndex].frameStep,
        actor->descriptors[actor->descriptorIndex].flags, actionKind, actor->actionSubtype);
    return 1;
}

u32 bActorCurrentDescriptorUsesExternalMotion(UnkTask *task)
{
    Actor *actor = ((Work *)task->unk24)->actor;

    return (actor->descriptors[actor->descriptorIndex].flags >> 19) & 1;
}

/* NON_MATCHING: bActorPlayMotionByAction - Scalar pooling and pure selection/argument scheduling differ; both queries and all call contexts agree. */
s32 bActorPlayMotionByAction(UnkTask *task, s16 actionKind, s16 actionSubtype)
{
    Work *work = task->unk24;
    Actor *actor = work->actor;
    Work *fresh;
    Actor *selectedActor;
    s32 descriptorIndex;
    s32 index;
    s16 motionId;
    s32 result;

    if (actor->motionFlags & 0x80000) return 0;
    if (actor->motionFlags & 0x800) return 0;
    descriptorIndex = bActorFindDescriptorIndex(work, actionKind, actionSubtype);
    fresh = task->unk24;
    selectedActor = fresh->actor;
    index = bActorFindDescriptorIndex(fresh, actionKind, actionSubtype);
    if ((actionKind == 2 || actionKind == 7) && selectedActor->idleDescriptorOverride != 0) {
        motionId = selectedActor->descriptors[selectedActor->idleDescriptorOverride].motionId;
    } else {
        motionId = selectedActor->descriptors[(s16)index].motionId;
    }
    result = bActorSetMotion(work, (u16)motionId, bActorMotionZero, actor->descriptors[(s16)descriptorIndex].frameStep,
        actor->descriptors[(s16)descriptorIndex].flags, actionKind, actionSubtype);
    actor->requestedDescriptorIndex = descriptorIndex;
    return result;
}

s16 bActorGetMotionIdForAction(UnkTask *task, s16 actionKind, s16 actionSubtype)
{
    Work *work = task->unk24;
    Actor *actor = work->actor;
    s32 index = bActorFindDescriptorIndex(work, actionKind, actionSubtype);

    if ((actionKind == 2 || actionKind == 7) && actor->idleDescriptorOverride != 0) {
        return actor->descriptors[actor->idleDescriptorOverride].motionId;
    }
    return actor->descriptors[(s16)index].motionId;
}

/* NON_MATCHING: bActorStartMotionBlend - Scalar pooling and the independent motion-argument move differ; all calls, stores and returns agree. */
s32 bActorStartMotionBlend(Work *work, s16 motionId, s16 actionKind, s16 actionSubtype, f32 startFrame, f32 blendStep)
{
    Actor *actor = work->actor;
    bActorShapeMotionLinkView *blend = 0;
    u32 flags = 0;
    s32 index;
    s32 result;

    actor->sourceMotion = actor->motion;
    actor->sourceFrame = actor->frameOrBlendWeight;
    if (actor->shapeMotion != 0) {
        blend = &actor->shapeMotionLink;
        flags = 0x40000000;
        blend->sourceMotion = actor->shapeMotion;
        blend->sourceFrame = actor->frameOrBlendWeight;
    }
    index = bActorFindDescriptorIndex(work, actionKind, actionSubtype);
    if (actor->descriptors[(s16)index].flags & 0x80000) flags |= 0x80000;
    result = bActorSetMotion(work, (u16)motionId, startFrame, bActorMotionUnit, flags, actionKind, actionSubtype);
    if (result == 0) return result;
    actor->targetMotion = actor->motion;
    actor->targetFrame = startFrame;
    if (actor->shapeMotion != 0) {
        blend->targetMotion = actor->shapeMotion;
        blend->targetFrame = startFrame;
    }
    actor->frameOrBlendWeight = bActorMotionZero;
    actor->frameOrBlendStep = blendStep;
    actor->motionComplete = 0;
    return result;
}
