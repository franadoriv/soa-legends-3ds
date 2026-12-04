#include "game/field/fld_parameter_effects.h"
#include "game/memory.h"

extern fldEffectActorView *lbl_80347450;
extern s32 lbl_803473A8;
extern s32 rand(void);
extern f64 atan2(f64, f64);
extern f32 njCos(s32), njSin(s32), fn_80291A5C(f32);
extern s32 texLoadTexList(void *);
extern void texListRelease(void *, s32);
extern void mapReleaseTaskRecordAndCollider(UnkTask *);
extern s32 mapIsSkyTravelScene(void);
extern f32 fldCalcBlendWeight(s32, s32, f32, f32);
extern void fogSetColor(u32), fogSetRange(f32, f32);
extern s32 fldActorLoadRecordTextures(fldEffectActorView *), fldActorLoadTextures(fldEffectActorView *), fldEnvUpdateActorVisibility(fldEffectActorView *);
extern void modelClearTextureClamp(void *), texAnimBindingReleaseResources(fldUvAnimationBindingView *);
extern void texAnimBindingInitAtlas(fldUvAnimationBindingView *, void *, void *, void *);
extern void *animAllocFrameSequence(void);
extern void animInitFrameSequence(void *, fldAnimationKey *, s32, s32);
extern void animStepFrameSequence(void *), animFreeFrameSequence(void *);
extern void actorDrawSequenceFrame(fldEffectActorView *);
extern void modelUvSnapshotShiftU(void *, s16), modelUvSnapshotShiftV(void *, s16);
extern void GXInvalidateVtxCache(void);

/* NON_MATCHING: fldGetNextParameterBlock - pass 1: typed variable-length block stride changes register allocation. */
fldParameterBlock *fldGetNextParameterBlock(fldParameterBlock *block, s16 remainingWords)
{
    fldParameterBlock *nextBlock = 0;
    if (block != 0 && block->kind != 0) {
        s32 blockWords = block->words + 1;
        if (remainingWords > blockWords) nextBlock = (fldParameterBlock *)((u32 *)block + blockWords);
    }
    return nextBlock;
}

#pragma dont_inline on
/* NON_MATCHING: fldFindParameterBlock - pass 1: structured typed block walk changes loop scheduling. */
fldParameterBlock *fldFindParameterBlock(fldParameterBlock *block, s16 blockKind)
{
    if (block != 0) {
        while (block->kind != 0 && block->kind != blockKind)
            block = (fldParameterBlock *)((u32 *)block + block->words + 1);
        if (block->kind == blockKind) return block;
    }
    return 0;
}
#pragma dont_inline off

/* NON_MATCHING: fldDispatchParameterBlocks - pass 1: typed handler iteration and unsigned remaining-word wrap differ; callback r3 result is retained. */
s32 fldDispatchParameterBlocks(UnkTask *task, fldParameterHandler *handlers, s32 handlerCount)
{
    fldEffectActorView *actor = task->unk24;
    fldEffectParameters *parameters;
    fldParameterBlock *block;
    fldParameterHandler *handler;
    u32 remainingWords;
    s32 dispatchResult = 0, handlerIndex;
    s16 payloadWords;
    if (actor == 0 || handlerCount <= 0) return 0;
    if (actor->record != 0) {
        parameters = actor->record->parameters;
        if (parameters->count > 8U) {
            remainingWords = parameters->count - 8U;
            block = parameters->dispatch.blocks;
            do {
                if (block->kind == 0) break;
                payloadWords = block->words;
                dispatchResult = 0;
                for (handlerIndex = 0, handler = handlers; handlerIndex < handlerCount; handlerIndex++, handler++) {
                    if (block->kind == handler->kind) {
                        if (handler->words < 0 || payloadWords == handler->words) {
                            if (handler->callback != 0) dispatchResult = handler->callback(task, actor, &block->payload, payloadWords);
                            else dispatchResult = 1;
                        }
                        break;
                    }
                }
                block = fldGetNextParameterBlock(block, (s16)remainingWords);
                remainingWords -= (u32)(payloadWords + 1);
            } while ((s32)remainingWords > 0 && dispatchResult != 0);
        }
    }
    return dispatchResult;
}

/* NON_MATCHING: fldFogch - Fog parameter pointer placement and accumulator initialization change register allocation and scheduling. */
void fldFogch(UnkTask *task)
{
    fldFogParameters *fogParameters = &((fldEffectActorView *)task->unk24)->record->parameters->fog;
    fldFogRegion *region;
    f32 totalWeight, nearPlane, farPlane, red, green, blue, regionWeight, targetX, targetZ;
    u32 redChannel, greenChannel, blueChannel;
    s32 regionIndex;
    if (mapIsSkyTravelScene() != 0) task->unk19[0] = 255;
    if (lbl_80347450 == 0 || (task->unk19[0] != 255 && lbl_803473A8 == 0)) return;
    switch (task->unk19[0]) {
    case 0:
        totalWeight = nearPlane = farPlane = red = green = blue = 0.0f;
        targetX = lbl_80347450->position.x; targetZ = lbl_80347450->position.z;
        if (lbl_80347450->position.y > -150.0f) {
            for (regionIndex = 0, region = fogParameters->regions; regionIndex < 7; regionIndex++, region++) {
                regionWeight = fldCalcBlendWeight((s32)region->x, (s32)region->z, targetX, targetZ);
                nearPlane += regionWeight * region->nearPlane; totalWeight += regionWeight;
                farPlane += regionWeight * region->farPlane;
                red += regionWeight * region->red; green += regionWeight * region->green; blue += regionWeight * region->blue;
            }
            nearPlane /= totalWeight; farPlane /= totalWeight;
            redChannel = (u32)(red / totalWeight); greenChannel = (u32)(green / totalWeight); blueChannel = (u32)(blue / totalWeight);
        } else {
            nearPlane = fogParameters->nearPlane; farPlane = fogParameters->farPlane;
            redChannel = (u32)fogParameters->red; greenChannel = (u32)fogParameters->green; blueChannel = (u32)fogParameters->blue;
        }
        fogSetColor(blueChannel | (redChannel << 16) | 0xFF000000U | (greenChannel << 8));
        fogSetRange(nearPlane, farPlane);
        break;
    case 1: break;
    case 255: mapReleaseTaskRecordAndCollider(task); break;
    }
}

/* NON_MATCHING: fldActorInitUvAnimation - pass 1: typed payloads retain signed halfword fields and wrapped texture-size validation; allocation scheduling differs. */
void fldActorInitUvAnimation(fldEffectActorView *actor)
{
    fldEffectRecordView *record = actor->record;
    fldUvAnimationParameters *modelParameters = &record->parameters->model;
    fldParameterBlock *block;
    s32 texturesLoaded = 0;
    if (fldActorLoadRecordTextures(actor) != 0) texturesLoaded = 1;
    else if (fldActorLoadTextures(actor) != 0) { texturesLoaded = 1; record = 0; }
    if (texturesLoaded != 0) {
        modelClearTextureClamp(actor->model);
        actor->bundle = fn_801E1C7C(sizeof(fldUvAnimationBindingView));
        if (actor->bundle != 0) {
            actor->bundle->object = 0;
            if (modelParameters->count > 10U) {
                actor->animationMode = modelParameters->mode; actor->texture = 1;
                actor->bundle->tileWidth = modelParameters->tileWidth; actor->bundle->tileHeight = modelParameters->tileHeight;
                if (actor->bundle->tileWidth > 0 && actor->bundle->tileHeight > 0) {
                    if (record != 0) texAnimBindingInitAtlas(actor->bundle, actor->model, actor->textures, record->textures);
                    else texAnimBindingInitAtlas(actor->bundle, actor->model, actor->textures, actor->textures);
                }
            }
            actor->textureAnimation = 0;
            if (actor->bundle->object != 0 && actor->bundle->textureData != 0) actor->textureAnimation = animAllocFrameSequence();
            if (actor->textureAnimation == 0) {
                texAnimBindingReleaseResources(actor->bundle); memFree(actor->bundle); actor->bundle = 0;
            }
        }
    }
    modelParameters = &actor->record->parameters->model;
    block = modelParameters->count > 11U ? fldFindParameterBlock(modelParameters->blocks, 2) : 0;
    if (block != 0) {
        fldTextureFrameSequence *frameKeys = &block->payload.textures;
        s32 payloadBytes = (s32)((frameKeys->count - 1U) * 4U + 8U);
        /* [V] Divisor 4 cannot be zero or produce INT_MIN/-1 overflow. */
        if (block->words == payloadBytes / 4 && actor->textureAnimation != 0) {
            actor->textureFrames = frameKeys;
            animInitFrameSequence(actor->textureAnimation, frameKeys->frames, (s32)frameKeys->count, 1);
        }
    }
    modelParameters = &actor->record->parameters->model;
    block = modelParameters->count > 11U ? fldFindParameterBlock(modelParameters->blocks, 3) : 0;
    if (block != 0) {
        fldUvScrollSequence *scrollKeys = &block->payload.animation;
        if (block->words == scrollKeys->count + 1) {
            actor->frames = scrollKeys; actor->frame = 0;
            actor->texture = scrollKeys->frames[0].texture; actor->remaining = scrollKeys->frames[0].duration;
        }
    }
}

/* NON_MATCHING: pchangeuv - pass 1: typed animation state machine and explicit halfword narrowing change control-flow/register layout. */
void pchangeuv(UnkTask *task)
{
    fldEffectActorView *actor = task->unk24;
    fldUvScrollSequence *scrollFrames;
    switch (task->unk19[0]) {
    case 0: case 254:
        fldActorInitUvAnimation(actor); task->unk19[0] = actor->bundle != 0 ? 1 : 2;
        break;
    case 1:
        if (fldEnvUpdateActorVisibility(actor) != 0) {
            actorDrawSequenceFrame(actor);
            if (actor->bundle != 0 && actor->texture != 0) {
                actor->bundle->selector = -1;
                if (actor->animationMode == 0) modelUvSnapshotShiftU(actor->bundle->object, actor->texture);
                else modelUvSnapshotShiftV(actor->bundle->object, actor->texture);
            }
            if (actor->textureFrames != 0) animStepFrameSequence(actor->textureAnimation);
            scrollFrames = actor->frames;
            if (scrollFrames != 0) {
                if (actor->remaining <= 1) {
                    actor->frame = (s16)(actor->frame + 1);
                    if (actor->frames->count <= actor->frame) {
                        if (actor->frames->stop == 0) actor->frame = 0;
                        else actor->frame = (s16)(actor->frames->count - 1);
                    }
                    actor->texture = scrollFrames->frames[actor->frame].texture;
                    actor->remaining = scrollFrames->frames[actor->frame].duration;
                } else actor->remaining = (s16)(actor->remaining - 1);
            }
            GXInvalidateVtxCache();
        }
        break;
    case 2: break;
    default:
        if (actor->bundle != 0) {
            texListRelease(actor->bundle->textureResource, 0); texAnimBindingReleaseResources(actor->bundle);
            memFree(actor->bundle); actor->bundle = 0;
        }
        if (actor->textureAnimation != 0) { animFreeFrameSequence(actor->textureAnimation); actor->textureAnimation = 0; }
        mapReleaseTaskRecordAndCollider(task);
        break;
    }
}
