#include "game/graphics/texture_animation.h"
#include "game/memory.h"

extern void *modelCreateUvSnapshot(void *);
extern void modelRestoreUvAndFreeSnapshot(void *);

void animFreeFrameSequence(void *frameSequence)
{
    if (frameSequence != 0) {
        memFree(frameSequence);
    }
}

void *animAllocFrameSequence(void)
{
    return fn_801E1A74(0x14, 1);
}

s32 texAnimCacheReleaseBinding(texAnimCache *table, texAnimBinding *value)
{
    s32 result = -1;
    texAnimCacheEntry *entry = (texAnimCacheEntry *)((u8 *)value - 4);

    if ((u32)entry >= (u32)table->entries &&
        (u32)entry < (u32)(table->entries + table->capacity) &&
        ((u32)entry - (u32)table->entries) % 0x24 == 0 && entry->references > 0) {
        entry->references--;
        result = entry->references;
        if (result == 0) {
            entry->references = -1;
            if (value->uvSnapshot != 0) {
                modelRestoreUvAndFreeSnapshot(value->uvSnapshot);
                value->uvSnapshot = 0;
            }
            if (value->unkC != 0) {
                memFree(value->unkC);
                value->unkC = 0;
            }
            if (value->atlasFrames != 0) {
                memFree(value->atlasFrames);
                value->atlasFrames = 0;
            }
            table->liveCount--;
        }
    }
    return result;
}

texAnimBinding *texAnimCacheAcquireBinding(texAnimCache *table, void *model,
    texAnimTextureList *modelTextures, texAnimTextureList *frameTextures, s16 *tileSize)
{
    texAnimCacheEntry *entry;
    s32 i;
    texAnimCacheEntry *found;
    s32 fresh = 1;

    if (table->liveCount != 0) {
        entry = table->entries;
        found = 0;
        for (i = 0; i < table->capacity; entry++, i++) {
            if (entry->references > -1) {
                if (model == entry->binding.model && texAnimTextureRefsEqual(entry->binding.frameTextures, frameTextures)) {
                    entry->references++;
                    found = entry;
                    fresh = 0;
                    break;
                }
            } else if (found == 0) {
                found = entry;
            }
        }
    } else {
        found = table->entries;
    }
    if (found != 0) {
        if (fresh) {
            if (tileSize != 0) {
                found->binding.tileWidth = tileSize[0];
                found->binding.tileHeight = tileSize[1];
                found->binding.uvSnapshot = 0;
                found->binding.model = model;
                found->binding.modelTextures = modelTextures;
                found->binding.frameTextures = frameTextures;
                found->binding.atlasFrames = 0;
                found->binding.currentFrame = -1;
                found->binding.unkC = 0;
                found->binding.uvSnapshot = modelCreateUvSnapshot((u8 *)model + 8);
                found->binding.atlasFrames = texAnimBuildAtlasFrames(&found->binding.frameCount, frameTextures,
                    found->binding.tileWidth, found->binding.tileHeight);
            } else {
                found->binding.uvSnapshot = 0;
                found->binding.model = model;
                found->binding.modelTextures = modelTextures;
                found->binding.frameTextures = frameTextures;
                found->binding.atlasFrames = 0;
                found->binding.unkC = 0;
                found->binding.atlasFrames = 0;
                found->binding.currentFrame = found->binding.tileWidth = found->binding.tileHeight = -1;
                found->binding.frameCount = (u32)frameTextures->count / (u32)modelTextures->count;
            }
            table->liveCount++;
            found->references = 1;
        }
        return &found->binding;
    }
    return 0;
}

s32 texAnimTextureRefsEqual(texAnimTextureList *left, texAnimTextureList *right)
{
    if (left->count == right->count) {
        texAnimTextureEntry *leftTexture = left->textures;
        texAnimTextureEntry *rightTexture = right->textures;
        s32 result = 1;
        s32 i;
        for (i = left->count; i > 0; i--) {
            if (leftTexture->textureRef == 0 || leftTexture->textureRef != rightTexture->textureRef) {
                result = 0;
                break;
            }
            leftTexture++;
            rightTexture++;
        }
        return result;
    }
    return 0;
}

void texAnimCacheDestroy(texAnimCache *table)
{
    if (table->liveCount != 0) {
        texAnimCacheEntry *entry = table->entries;
        s32 count = table->capacity;
        while (count > 0) {
            if (entry->references > 0) {
                if (entry->binding.uvSnapshot != 0) {
                    modelRestoreUvAndFreeSnapshot(entry->binding.uvSnapshot);
                    entry->binding.uvSnapshot = 0;
                }
                if (entry->binding.unkC != 0) {
                    memFree(entry->binding.unkC);
                    entry->binding.unkC = 0;
                }
                if (entry->binding.atlasFrames != 0) {
                    memFree(entry->binding.atlasFrames);
                    entry->binding.atlasFrames = 0;
                }
            }
            entry++;
            count--;
        }
    }
    memFree(table->entries);
    table->entries = 0;
    table->capacity = 0;
    table->liveCount = 0;
}

s32 texAnimCacheInit(texAnimCache *table, s16 count)
{
    texAnimCacheEntry *entry;
    s32 i;
    table->entries = entry = fn_801E1C7C(count * 0x24);
    if (entry == 0) {
        return 0;
    }
    for (i = 0; i < count; i++) {
        entry->references = -1;
        entry++;
    }
    table->capacity = count;
    table->liveCount = 0;
    return 1;
}

void texAnimBindingReleaseResources(texAnimBinding *value)
{
    if (value->uvSnapshot != 0) {
        modelRestoreUvAndFreeSnapshot(value->uvSnapshot);
        value->uvSnapshot = 0;
    }
    if (value->unkC != 0) {
        memFree(value->unkC);
        value->unkC = 0;
    }
    if (value->atlasFrames != 0) {
        memFree(value->atlasFrames);
        value->atlasFrames = 0;
    }
}

void texAnimBindingInitAtlas(texAnimBinding *value, void *model,
    texAnimTextureList *modelTextures, texAnimTextureList *frameTextures)
{
    value->uvSnapshot = 0;
    value->model = model;
    value->modelTextures = modelTextures;
    value->frameTextures = frameTextures;
    value->atlasFrames = 0;
    value->currentFrame = -1;
    value->unkC = 0;
    value->uvSnapshot = modelCreateUvSnapshot((u8 *)model + 8);
    value->atlasFrames = texAnimBuildAtlasFrames(&value->frameCount, frameTextures, value->tileWidth, value->tileHeight);
}

/* NON_MATCHING: texAnimBuildAtlasFrames - Register allocation and unrolled floating-point scheduling differ after loop/local-order, inline and GC 1.3-2.7 probes. */
texAnimAtlasFrame *texAnimBuildAtlasFrames(s16 *outCount, texAnimTextureList *list, s16 width, s16 height)
{
    s32 count = 0;
    texAnimAtlasFrame *allocation;
    texAnimAtlasFrame *out;
    texAnimTextureEntry *record;
    s32 i;
    s32 x, y;
    s32 columns, rows;
    s32 pixelBoundary;
    s32 vOffset;
    texAnimTextureMemory *textureMemory;

    *outCount = 0;
    record = list->textures;
    for (i = 0; i < (s32)list->count; i++, record++) {
        if (record->textureRef != 0) {
            textureMemory = record->textureRef->memory;
            columns = 1;
            for (pixelBoundary = width * 2; pixelBoundary <= (s32)textureMemory->width; pixelBoundary += width) {
                columns++;
            }
            rows = 1;
            for (pixelBoundary = height * 2; pixelBoundary <= (s32)textureMemory->height; pixelBoundary += height) {
                rows++;
            }
            count += columns * rows;
        }
    }
    if (count == 0) {
        return 0;
    }
    allocation = fn_801E1C7C(count * 8);
    if (allocation == 0) {
        return 0;
    }
    *outCount = count;
    out = allocation;
    record = list->textures;
    for (i = 0; i < (s32)list->count; record++, i++) {
        if (record->textureRef != 0) {
            textureMemory = record->textureRef->memory;
            columns = 1;
            for (pixelBoundary = width * 2; pixelBoundary <= (s32)textureMemory->width; pixelBoundary += width) {
                columns++;
            }
            rows = 1;
            for (pixelBoundary = height * 2; pixelBoundary <= (s32)textureMemory->height; pixelBoundary += height) {
                rows++;
            }
            for (y = 0; y < rows; y++) {
                vOffset = (s32)(256.0f * ((f32)height * (f32)y / (f32)textureMemory->height));
                for (x = 0; x < columns; x++) {
                    out->vOffset = vOffset;
                    out->uOffset = (s32)(256.0f * ((f32)width * (f32)x / (f32)textureMemory->width));
                    out->textureIndex = i;
                    out++;
                }
            }
        }
    }
    return allocation;
}
