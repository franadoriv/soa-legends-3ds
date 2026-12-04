#ifndef GAME_GRAPHICS_TEXTURE_CACHE_H
#define GAME_GRAPHICS_TEXTURE_CACHE_H

#include "types.h"

/* [V] Offsets and strides checked against every access in this unit.
 * [I] Partial target layouts; original type and field names are unknown. */
typedef struct texStorageRecord {
    u32 idOrPixels, format, unk8, unkC, width, height, byteSize, storageFlags;
    void *pixels;
    u8 textureObject[0x20];
    s32 referenceCount;
} texStorageRecord;

typedef struct texReference {
    u32 unk0, unk4;
    s32 key;
    texStorageRecord *storage;
    s32 referenceCount;
    u32 unk14;
} texReference;

typedef struct texListEntry {
    void *nameOrDescriptor;
    u32 attributes;
    texReference *textureOrValue;
} texListEntry;

typedef struct texList {
    texListEntry *entries;
    u32 count;
} texList;

typedef struct texNameCacheEntry {
    s8 name[0x20];
    texListEntry texture;
    s32 mldLoadCount;
    struct texNameCacheEntry *next;
} texNameCacheEntry;

typedef struct texMldTextureEntry {
    s8 name[0x20];
    texListEntry texture;
} texMldTextureEntry;

typedef struct texMldHeader {
    u8 unk0[0x10];
    u32 textureDirectoryOffset;
} texMldHeader;

void texDrawScreenCapture(f32, f32);
void gfxCaptureFrameToTexture(void);
void texReleaseScreenCapture(void);
BOOL texReloadScreenCaptureFromFile(void);
BOOL texEnsureScreenCapture(s32);
texReference *texAcquireTextureStorage(u32, u32, u32, u32);
s32 texReleaseMldTextures(texMldHeader *, s32);
s32 texListRelease(texList *, s32);
s32 texLoadTexList(texList *);
/* [V] Returns the package entry's saved +28 word, including on a cache hit.
 * Callers in mld_loader test it for zero. Only count <= index is rejected;
 * the reference does not reject negative indices or null package pointers. */
u32 texLoadMldTexture(s32, texMldHeader *);
s32 texRegisterGvrTexture(texListEntry *, u32, void *);
u32 texAllocTextureId(void);
texReference *texFindTextureById(u32);
void texResetTexturesAndCache(void);
void texFreeNameCache(void);
void texReleaseSceneTextures(void);
void texResetTextureStorage(void);
void texClearTextureReference(texReference *);

#endif
