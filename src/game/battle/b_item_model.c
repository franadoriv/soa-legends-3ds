#include "game/battle/b_item_model.h"

#pragma readonly_strings on

typedef struct bItemModelCountTable { s8 byPartyIndex[6]; } bItemModelCountTable;
static const bItemModelCountTable bActorItemModelCounts = {{2, 2, 0, 1, 1, 1}};

extern UnkTask *lbl_80347394;
extern bItemModelStatsView *lbl_80309DE4[];
extern s32 lbl_80346AA8, lbl_80347204;
extern s32 sprintf(char *, const char *, ...);
extern s8 bActorModelFileNameToPartyIndex(char *);
extern s32 bParseResourceFileName(char *, s32 *);
extern s32 bStdQueueMissingResource(void *, s32, s32);
extern void *fn_801E1C7C(u32);
extern void memFree(void *);
extern s32 bAddGetMotMat(void *, void *, s32, u8);
extern void bDelGetMotMatByNodeIndex(void *, void *, s32);
extern void vecCopy(bItemModelVector *, bItemModelVector *);
extern s32 mldGetRecordMotion(void *, bItemModelMotionHeader **, u32, s32);
extern s32 bReleaseMldResource(bItemModelResourceView *, s32);
extern void drawStateInitDefault(void *);
extern s32 drawStatePush(void *);
extern void drawStatePop(s32);
extern s32 drawGetObjectFlags(void);
extern void drawSetObjectFlags(s32);
extern void bEffectApplyDrawState(void *, f32, u32, u8 *);
extern void fn_80299040(void *);
extern void drawTransformedObjectMotion(bItemModelTemplateView *, s16, void *, void *, f32);
extern void mldLoadModelInstanceById(s32, bItemModelTemplateView *);

#pragma dont_inline on
u32 bGetWeaponElementColor(s8 element, s8 alternate, bWeaponElementColor *outColor)
{
    bItemModelVector primary[6] = {
        {0.231f, 1.0f, 0.655f}, {1.0f, 0.146f, 0.468f},
        {0.711f, 0.446f, 1.0f}, {0.0f, 1.0f, 1.0f},
        {1.0f, 1.0f, 0.446f}, {1.0f, 1.0f, 1.0f}
    };
    bItemModelVector secondary[6] = {
        {0.0f, 0.5f, 0.0f}, {0.5f, 0.0f, 0.0f},
        {0.25f, 0.0f, 0.5f}, {0.0f, 0.5f, 1.0f},
        {0.5f, 0.5f, 0.0f}, {0.5f, 0.5f, 0.5f}
    };
    u8 r, g, b, a;

    if (element > 5) element = 5;
    if (alternate == 0) {
        r = 255.0f * primary[element].x;
        g = 255.0f * primary[element].y;
        b = 255.0f * primary[element].z;
        a = 127;
    } else {
        r = 255.0f * secondary[element].x;
        g = 255.0f * secondary[element].y;
        b = 255.0f * secondary[element].z;
        a = 127;
    }
    if (outColor != 0) {
        outColor->red = r;
        outColor->green = g;
        outColor->blue = b;
    }
    return ((u32)b << 24) | ((u32)g << 16) | ((u32)r << 8) | a;
}

#pragma dont_inline reset

s32 bActorGetWeaponElement(s32 actorSlot)
{
    if (lbl_80347394 != 0) {
        bItemModelTaskWork *work = lbl_80347394->unk24;
        return (s8)work->weaponElement;
    }
    return lbl_80309DE4[(s8)actorSlot]->weaponElement;
}

#pragma dont_inline on
void bActorApplyWeaponElementColor(bStageModelNode *node, s8 element)
{
    u32 color = bGetWeaponElementColor(element, 0, 0);
    bModelRecolorNodesWithChunk(node, 0x40, color, -1, 0);
}

#pragma dont_inline reset

/* NON_MATCHING: bActorQueueItemModelResources - Count-copy scheduling, signed partyIndex temporary lifetime and the halfword/format pool relocations differ. */
s8 bActorQueueItemModelResources(void *requests, char *actorModelFileName, s32 unusedModelId, s8 actorSlot, s32 cacheId)
{
    bItemModelCountTable counts = bActorItemModelCounts;
    char fileName[0x20];
    s32 resourceId;
    s8 partyIndex = bActorModelFileNameToPartyIndex(actorModelFileName);
    s8 modelVariant, itemModelCount, itemIndex;

    if (partyIndex >= 0 && partyIndex != 2) {
        modelVariant = bActorGetWeaponModelVariant(actorSlot);
        itemModelCount = counts.byPartyIndex[partyIndex];
        for (itemIndex = 0; itemIndex < itemModelCount; itemIndex++) {
            switch (itemIndex) {
            case 0:
                sprintf(fileName, "E99%02d%02d%d", partyIndex, modelVariant, itemIndex);
                break;
            default:
                switch (modelVariant) {
                case 16: case 17:
                    sprintf(fileName, "E99%02d%02d%d", partyIndex, modelVariant, itemIndex);
                    break;
                default:
                    sprintf(fileName, "E99%02d00%d", partyIndex, itemIndex);
                    break;
                }
                break;
            }
            bParseResourceFileName(fileName, &resourceId);
            bStdQueueMissingResource(requests, resourceId, cacheId);
        }
        return itemIndex;
    }
    return 0;
}

s8 bActorGetWeaponModelVariant(s32 actorSlot)
{
    s8 modelVariant;
    if (lbl_80347394 == 0) {
        modelVariant = lbl_80309DE4[(s8)actorSlot]->weaponId;
        if (modelVariant >= 0 && modelVariant < 0x10) {
        } else if (modelVariant >= 0x10 && modelVariant < 0x20) modelVariant = (s8)(modelVariant - 0x10);
        else if (modelVariant >= 0x20 && modelVariant < 0x30) modelVariant = (s8)(modelVariant - 0x20);
        else if (modelVariant >= 0x30 && modelVariant < 0x3A) modelVariant = (s8)(modelVariant - 0x30);
        else if (modelVariant >= 0x3A && modelVariant < 0x40) modelVariant = (s8)(modelVariant - 0x3A);
        else if (modelVariant >= 0x40 && modelVariant < 0x47) modelVariant = (s8)(modelVariant - 0x40);
        else if (modelVariant == 0x47 || modelVariant == 0x48) modelVariant = 16;
        else if (modelVariant == 0x49) modelVariant = 17;
        else modelVariant = -1;
        if (modelVariant < 0) modelVariant = 0;
        if (modelVariant > 17) modelVariant = 17;
        return modelVariant;
    }
    return (s8)((bItemModelTaskWork *)lbl_80347394->unk24)->weaponModelVariant;
}

s32 bActorGetItemModelTask(UnkTask *task, UnkTask **outTask, s16 slot)
{
    bItemModelTaskWork *work = task->unk24;
    bItemModelActorView *actor = work->data;
    switch (slot) {
    case 1:
        if (actor->itemModelTask1 != 0) { *outTask = actor->itemModelTask1; return 1; }
        break;
    case 2:
        if (actor->itemModelTask2 != 0) { *outTask = actor->itemModelTask2; return 1; }
        break;
    }
    return 0;
}

void bActorRequestItemModelsStop(UnkTask *task)
{
    bItemModelTaskWork *work = task->unk24;
    bItemModelActorView *actor = work->data;
    if (actor->itemModelTask1 != 0) {
        bItemModelTaskWork *child = actor->itemModelTask1->unk24;
        ((bItemModelEffectWork *)child->data)->renderFlags |= 0x400000;
    }
    if (actor->itemModelTask2 != 0) {
        bItemModelTaskWork *child = actor->itemModelTask2->unk24;
        ((bItemModelEffectWork *)child->data)->renderFlags |= 0x400000;
    }
    if (actor->itemModelTask3 != 0) {
        bItemModelTaskWork *child = actor->itemModelTask3->unk24;
        ((bItemModelEffectWork *)child->data)->renderFlags |= 0x400000;
    }
}

static inline s32 enabled(bItemModelEffectWork *effect, bItemModelActorView *actor)
{
    if (effect->flags & 0x80000000) {
        if (actor->hiddenItemModelFlags & 0x80000000) return 0;
        return 1;
    } else if (effect->flags & 0x40000000) {
        if (actor->hiddenItemModelFlags & 0x40000000) return 0;
        return 1;
    }
    return 1;
}

/* NON_MATCHING: bEffectItemModelTask - Three format operands use separate string objects instead of offsets inside the original shared format object. */
void bEffectItemModelTask(UnkTask *task)
{
    bItemModelActorView *parent;
    bItemModelTemplateView *base = task->unk24;
    bItemModelEffectWork *effect = ((bItemModelTaskWork *)base)->data;
    bItemModelTaskWork *parentWork = effect->owner->unk24;
    bItemModelTemplateView replacement;
    u32 drawState[10];
    char fileName[0x20];
    s32 resourceId;

    parent = parentWork->data;
    switch (task->unk19[0]) {
    case 0: {
        bItemModelActorView *actor;
        effect->weaponModelVariant = parent->weaponModelVariant;
        effect->weaponElement = parent->weaponElement;
        bActorApplyWeaponElementColor(base->model, effect->weaponElement);
        effect->attachmentMatrix = fn_801E1C7C(0x40);
        actor = ((bItemModelTaskWork *)effect->owner->unk24)->data;
        bAddGetMotMat(effect->attachmentMatrix, actor->modelNodes, (u16)effect->nodeIndex, 0);
        vecCopy(&effect->position, &base->position);
        base->angleX = 182.04445f * effect->rotationDegrees.x;
        base->angleY = 182.04445f * effect->rotationDegrees.y;
        base->angleZ = 182.04445f * effect->rotationDegrees.z;
        effect->unk14 = 5;
        if (actor->itemModelTask1 == 0) {
            actor->itemModelTask1 = task;
            effect->flags |= 0x80000000;
        } else if (actor->itemModelTask2 == 0) {
            actor->itemModelTask2 = task;
            effect->flags |= 0x40000000;
        } else if (actor->itemModelTask3 == 0) {
            actor->itemModelTask3 = task;
            effect->flags |= 0x20000000;
        }
        mldGetRecordMotion(base->resource->records, &base->motion, 0, base->unk16);
        task->unk19[0] = 2;
        break;
    }
    case 2: {
        s8 modelVariant;
        s32 weaponElement;
        bItemModelActorView *actor;
        if (!(effect->flags & 0x08000000)) effect->alphaDelta = parent->alphaDelta;
        actor = ((bItemModelTaskWork *)effect->owner->unk24)->data;
        if (enabled(effect, actor) && effect->alphaDelta > -1.0f) {
            u8 savedDrawFlags;
            drawStateInitDefault(drawState);
            lbl_80346AA8 = 0;
            if (lbl_80309DE4[(s8)parent->slotId]->weaponId == 0x1D) {
                lbl_80346AA8 = drawGetObjectFlags();
                drawSetObjectFlags(0x40000000);
            }
            savedDrawFlags = base->drawFlags;
            bEffectApplyDrawState(drawState, effect->alphaDelta, effect->renderFlags, &base->drawFlags);
            if (drawStatePush(drawState)) {
                fn_80299040(base->textures);
                drawTransformedObjectMotion(base, -1, effect->attachmentMatrix, base->motion, effect->motionFrame);
                drawStatePop(0);
            }
            base->drawFlags = savedDrawFlags;
            if (lbl_80346AA8 != 0) drawSetObjectFlags(lbl_80346AA8);
        } else task->unk19[0] = 3;
        if (effect->renderFlags & 0x400000) task->unk19[0] = 5;
        if (base->motion != 0) {
            effect->motionFrame += 1.0f;
            if (effect->motionFrame >= (f32)base->motion->frameCount - 1.0f) effect->motionFrame = 0.0f;
        }
        modelVariant = bActorGetWeaponModelVariant(parent->slotId);
        if ((modelVariant == 16 || modelVariant == 17) && modelVariant != parent->weaponModelVariant) {
            task->unk19[0] = 4;
        } else if ((parent->weaponModelVariant == 16 || parent->weaponModelVariant == 17) && modelVariant != parent->weaponModelVariant) {
            task->unk19[0] = 4;
        } else if ((effect->flags & 0x80000000) && modelVariant != parent->weaponModelVariant) {
            task->unk19[0] = 4;
        }
        weaponElement = bActorGetWeaponElement(parent->slotId);
        if ((s8)weaponElement != effect->weaponElement) {
            effect->weaponElement = weaponElement;
            bActorApplyWeaponElementColor(base->model, effect->weaponElement);
            parent->weaponElement = weaponElement;
        }
        break;
    }
    case 4: {
        s8 partyIndex = bActorModelFileNameToPartyIndex(parentWork->modelTemplate.resource->fileName);
        s8 modelVariant = bActorGetWeaponModelVariant(parent->slotId);
        if (modelVariant != effect->weaponModelVariant) {
            bReleaseMldResource(base->resource, 1);
            if (effect->flags & 0x80000000) sprintf(fileName, "E99%02d%02d0", partyIndex, modelVariant);
            else if (modelVariant == 16 || modelVariant == 17) sprintf(fileName, "E99%02d%02d1", partyIndex, modelVariant);
            else sprintf(fileName, "E99%02d001\0", partyIndex);
            bParseResourceFileName(fileName, &resourceId);
            lbl_80347204 = 1;
            mldLoadModelInstanceById(resourceId, &replacement);
            lbl_80347204 = 0;
            *base = replacement;
            vecCopy(&effect->position, &base->position);
            base->angleX = 182.04445f * effect->rotationDegrees.x;
            base->angleY = 182.04445f * effect->rotationDegrees.y;
            base->angleZ = 182.04445f * effect->rotationDegrees.z;
            mldGetRecordMotion(base->resource->records, &base->motion, 0, base->unk16);
            effect->weaponModelVariant = modelVariant;
            parent->weaponModelVariant = modelVariant;
            effect->weaponElement = bActorGetWeaponElement(parent->slotId);
            bActorApplyWeaponElementColor(base->model, effect->weaponElement);
        }
        task->unk19[0] = 2;
        break;
    }
    case 3:
        if (enabled(effect, parent)) task->unk19[0] = 2;
        break;
    case 5:
        if (effect->attachmentMatrix != 0) bDelGetMotMatByNodeIndex(effect->attachmentMatrix, parent->modelNodes, (u16)effect->nodeIndex);
        memFree(effect);
        task->unk18 |= 0x40;
        break;
    }
    /* [V] The common tail also runs after the state-5 free in the reference. */
    effect->frame++;
}

s32 bActorGetItemModelTemplate(UnkTask *task, s16 slot, bItemModelTemplateView **outModelTemplate)
{
    UnkTask *child;
    if (bActorGetItemModelTask(task, &child, slot)) {
        *outModelTemplate = child->unk24;
        return 1;
    }
    return 0;
}
