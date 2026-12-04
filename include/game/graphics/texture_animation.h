#ifndef GAME_GRAPHICS_TEXTURE_ANIMATION_H
#define GAME_GRAPHICS_TEXTURE_ANIMATION_H

#include "types.h"

/* [V] Accessed offsets/strides checked against this unit's reference assembly.
 * [I] The original types and field meanings are not known. */
typedef struct texAnimTextureMemory {
    u8 unk0[0x10];
    u32 width;
    u32 height;
} texAnimTextureMemory;

typedef struct texAnimTextureRef {
    u8 unk0[0xC];
    texAnimTextureMemory *memory;
} texAnimTextureRef;

typedef struct texAnimTextureEntry {
    u32 nameAddress;
    u32 attributes;
    texAnimTextureRef *textureRef;
} texAnimTextureEntry;

typedef struct texAnimTextureList {
    texAnimTextureEntry *textures;
    u32 count;
} texAnimTextureList;

typedef struct texAnimBinding {
    void *uvSnapshot;
    void *model;
    texAnimTextureList *modelTextures;
    void *unkC;
    texAnimTextureList *frameTextures;
    void *atlasFrames;
    s16 frameCount;
    s16 currentFrame;
    s16 tileWidth;
    s16 tileHeight;
} texAnimBinding;

typedef struct texAnimCacheEntry {
    s32 references;
    texAnimBinding binding;
} texAnimCacheEntry;

typedef struct texAnimCache {
    texAnimCacheEntry *entries;
    s16 capacity;
    s16 liveCount;
} texAnimCache;

typedef struct texAnimAtlasFrame {
    s16 uOffset;
    s16 vOffset;
    s32 textureIndex;
} texAnimAtlasFrame;

void animFreeFrameSequence(void *);
void *animAllocFrameSequence(void);
s32 texAnimCacheReleaseBinding(texAnimCache *, texAnimBinding *);
texAnimBinding *texAnimCacheAcquireBinding(texAnimCache *, void *, texAnimTextureList *, texAnimTextureList *, s16 *);
s32 texAnimTextureRefsEqual(texAnimTextureList *, texAnimTextureList *);
void texAnimCacheDestroy(texAnimCache *);
s32 texAnimCacheInit(texAnimCache *, s16);
void texAnimBindingReleaseResources(texAnimBinding *);
void texAnimBindingInitAtlas(texAnimBinding *, void *, texAnimTextureList *, texAnimTextureList *);
texAnimAtlasFrame *texAnimBuildAtlasFrames(s16 *, texAnimTextureList *, s16, s16);

#endif
