#include "game/field/fld_material_animation.h"
#include "game/field/fld_actor_resources.h"

extern texAnimCache lbl_803474EC;
extern void actorSetUvScroll(fldMaterialWork *, s16 *);
extern fldMaterialParameterBlock *fldFindParameterBlock(fldMaterialParameterBlock *, s16);
extern void actorDrawAndStepSequenceMotion(fldMaterialWork *);
extern void actorDrawAndStepSequence(fldMaterialWork *);
extern void actorDrawStaticModel(fldMaterialWork *);
extern void actorSetMotionByIndex(u32, fldMaterialWork *, f32);
extern u32 modelOffsetUv(void *, s32, s32, s32);

#pragma dont_inline on
/* NON_MATCHING: fldActorStepMaterialColorKeys - pass 1: typed key-pointer scheduling and floating register allocation differ after two source shapes; all countdown and key paths reviewed. */
s32 fldActorStepMaterialColorKeys(fldMaterialWork *work)
{
    f32 value;
    f32 green;
    f32 blue;
    f32 time;
    s16 remaining;
    fldMaterialColorKey *key;

    remaining = work->colorTicksRemaining;
    if (remaining <= 1) {
        work->red = work->targetRed;
        work->green = work->targetGreen;
        work->blue = work->targetBlue;
        work->colorKeyIndex++;
        key = work->colors->keys;
        if (work->colors->count <= work->colorKeyIndex) {
            work->colorKeyIndex = 0;
        }
        key += work->colorKeyIndex;
        work->targetRed = (f32)(key->red - 255) / 255.0f;
        work->targetGreen = (f32)(key->green - 255) / 255.0f;
        work->targetBlue = (f32)(key->blue - 255) / 255.0f;
        work->colorTicksRemaining = key->duration;
    } else {
        /* [V] This branch has signed remaining > 1, hence a nonzero divisor. */
        value = work->red;
        time = remaining;
        work->red = value + ((work->targetRed - value) / time);
        green = work->green;
        work->green = green + ((work->targetGreen - green) / time);
        blue = work->blue;
        work->blue = blue + ((work->targetBlue - blue) / time);
        work->colorTicksRemaining--;
    }
    return 3;
}

#pragma dont_inline reset

/* NON_MATCHING: fldActorDrawAndStepMaterialAnimation - pass 1: typed alpha-key scheduling differs after disabling unintended helper inlining; signed values and all flag paths reviewed. */
s32 fldActorDrawAndStepMaterialAnimation(fldMaterialWork *work)
{
    f32 value;
    s16 remaining;
    fldMaterialAlphaKey *key;

    if (work->animationFlags & 1) {
        if (work->motion != 0) {
            actorDrawAndStepSequenceMotion(work);
        } else {
            actorDrawAndStepSequence(work);
        }
        animStepFrameSequence(work->frameSequence);
    } else {
        actorDrawStaticModel(work);
    }
    if (work->animationFlags & 2) {
        remaining = work->alphaTicksRemaining;
        if (remaining <= 1) {
            work->alpha = work->targetAlpha;
            work->alphaKeyIndex++;
            key = work->alphas->keys;
            if (work->alphaKeyIndex >= (s16)work->alphas->count) {
                work->alphaKeyIndex = 0;
            }
            key += work->alphaKeyIndex;
            work->targetAlpha = (f32)(key->value - 255) / 255.0f;
            work->alphaTicksRemaining = key->duration;
        } else {
            /* [V] The signed countdown is > 1 on this division path. */
            value = work->alpha;
            work->alpha = value + ((work->targetAlpha - value) / (f32)remaining);
            work->alphaTicksRemaining--;
        }
    }
    if (work->animationFlags & 4) {
        fldActorStepMaterialColorKeys(work);
    }
    if (work->animationFlags & 8) {
        modelOffsetUv(work->model, work->uvScrollU, work->uvScrollV,
            work->uvScrollMode);
    }
    return 1;
}

void fldActorInitMaterialAnimation(fldMaterialWork *work)
{
    s16 range[2];
    fldMaterialParameterBlock *frameBlock;
    fldMaterialParameterBlock *alphaBlock;
    fldMaterialParameterBlock *colorBlock;
    fldMaterialParameterBlock *uvScrollBlock;
    s16 *uvScroll;
    fldMaterialAlphaTrack *alphas;
    fldMaterialColorTrack *colors;
    fldMaterialFrameTrack *frames;
    s32 extraKeyBytes;
    s16 payloadWordCount;
    s32 motionSpeedPercent;
    fldMaterialRecord *record;
    fldMaterialParameters *parameters;
    texList *recordTextures;
    texList *textures;
    s32 firstFrame;

    firstFrame = 0;
    record = work->record;
    parameters = record->parameters;
    if (parameters->count > 10) {
        firstFrame = parameters->firstFrame;
        if (firstFrame > 0 && parameters->lastFrame <= 0) {
            firstFrame = 0;
        }
    }
    if (firstFrame != 0) {
        recordTextures = record->textures;
        textures = work->textures;
        if (recordTextures != 0 && recordTextures->count != 0) {
            textures = recordTextures;
        }
        texLoadTexList(textures);
        /* [V] The two shared headers describe the same eight-byte textures
         * pair with different pointer types for its first word. */
        if (firstFrame < 0) {
            work->textureAnimation = texAnimCacheAcquireBinding(&lbl_803474EC, work->model,
                (texAnimTextureList *)work->textures, (texAnimTextureList *)textures, 0);
        } else {
            range[0] = firstFrame;
            range[1] = parameters->lastFrame;
            work->textureAnimation = texAnimCacheAcquireBinding(&lbl_803474EC, work->model,
                (texAnimTextureList *)work->textures, (texAnimTextureList *)textures, range);
        }
        if (work->textureAnimation != 0) {
            work->frameSequence = animAllocFrameSequence();
            if (work->frameSequence == 0) {
                texAnimCacheReleaseBinding(&lbl_803474EC, work->textureAnimation);
                work->textureAnimation = 0;
            }
        }
        work->textures = textures;
    } else {
        fldActorLoadTextures((fldActorResourceWork *)work);
    }
    if (record->motions->count != 0) {
        if (parameters->count > 11) {
            motionSpeedPercent = parameters->motionSpeedPercent;
        } else {
            motionSpeedPercent = 1;
        }
        actorSetMotionByIndex(0, work, (f32)motionSpeedPercent / 100.0f);
    }
    if (parameters->count > 12) {
        if (work->textureAnimation != 0) {
            frameBlock = fldFindParameterBlock(parameters->commands, 2);
            if (frameBlock != 0) {
                frames = &frameBlock->data.frames;
                /* [V] Signed 16-bit counts keep the byte-size arithmetic
                 * within s32; every size conversion divides by constant 4. */
                payloadWordCount = frameBlock->payloadWordCount;
                extraKeyBytes = (frames->count - 1) * 4;
                if ((extraKeyBytes + 8) / 4 == payloadWordCount) {
                    if (work->frameSequence != 0) {
                        work->frames = frames;
                        animInitFrameSequence(work->frameSequence, frames->keys, frames->count, 1);
                        work->animationFlags |= 1;
                    } else {
                        work->animationFlags &= ~1;
                    }
                }
            }
        }
        alphaBlock = fldFindParameterBlock(parameters->commands, 3);
        if (alphaBlock != 0) {
            alphas = &alphaBlock->data.alpha;
            payloadWordCount = alphaBlock->payloadWordCount;
            extraKeyBytes = (alphas->count - 1) * 4;
            if ((extraKeyBytes + 8) / 4 == payloadWordCount) {
                work->alphas = alphas;
                work->alphaKeyIndex = 0;
                work->alpha = (f32)(alphas->initial - 255) / 255.0f;
                work->targetAlpha = (f32)(alphas->keys[0].value - 255) / 255.0f;
                work->alphaTicksRemaining = alphas->keys[0].duration;
                work->animationFlags |= 2;
            }
        }
        colorBlock = fldFindParameterBlock(parameters->commands, 4);
        if (colorBlock != 0) {
            colors = &colorBlock->data.colors;
            payloadWordCount = colorBlock->payloadWordCount;
            extraKeyBytes = (colors->count - 1) * 8;
            if ((extraKeyBytes + 16) / 4 == payloadWordCount) {
                work->colors = colors;
                work->colorKeyIndex = 0;
                work->red = (f32)(colors->red - 255) / 255.0f;
                work->green = (f32)(colors->green - 255) / 255.0f;
                work->blue = (f32)(colors->blue - 255) / 255.0f;
                work->targetRed = (f32)(colors->keys[0].red - 255) / 255.0f;
                work->targetGreen = (f32)(colors->keys[0].green - 255) / 255.0f;
                work->targetBlue = (f32)(colors->keys[0].blue - 255) / 255.0f;
                work->colorTicksRemaining = colors->keys[0].duration;
                work->animationFlags |= 4;
            }
        }
        uvScrollBlock = fldFindParameterBlock(parameters->commands, 5);
        if (uvScrollBlock != 0) {
            uvScroll = uvScrollBlock->data.uvScroll;
            if ((u32)uvScrollBlock->payloadWordCount == 1) {
                actorSetUvScroll(work, uvScroll);
            }
        }
    }
}

/* [V] 803490E0 is read by lfs as 100.0f; its final word is zero.
 * Expression literals emit D0, D4 alignment, D8 conversion bias and E0. */
__declspec(section ".sdata2") const f32 fldMaterialAnimationPoolTail = 0.0f;
