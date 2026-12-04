#include "game/graphics/texture_cache.h"
#include "game/system/fio.h"
#include "game/memory.h"
#include "game/system/mem_string.h"

#pragma common off
#pragma explicit_zero_data off

/* [V] The C-link trial reproduces all assigned non-text ranges and state
 * addresses. The linker supplies the final two .rodata and three .sdata2
 * padding bytes. Eight code differences still require the assembly fallback. */
/* [V] Owned resource identifiers, checked against the unit's reference pool.
 * These are code lookup keys; no texture payload or game text is included. */
const char texDefaultScreenCapturePath[] = "/field/ts000110.gvr";
const char texRootTextureBasename[] = "ts000899";
const char texRootTexturePath[] = "/ts000899.gvr";

texStorageRecord texScreenCaptureDescriptor;
struct {
    const char *path;
    u32 unk4;
} texScreenCaptureSettings = {texDefaultScreenCapturePath, 0};
texNameCacheEntry *texNameCacheHead;
s32 texNameCacheCount;
u32 texNextTextureId;
s32 texLastFoundSlot;

extern texListEntry lbl_80311894;
extern texList lbl_80347568;
extern texReference *lbl_803475EC;
extern void *mainFontAndTextureHeap;
extern s32 lbl_80347EC4;
extern u32 lbl_80347F10, lbl_80347F0C;

typedef struct texCaptureDrawState {
    u32 unk0[7];
    s32 sourceBlend, destinationBlend;
    u32 depthEnabled;
} texCaptureDrawState;

typedef struct texCaptureVertex {
    f32 x, y, z, u, v;
    u32 color;
} texCaptureVertex;

typedef struct texAllocationFormat {
    u32 format;
    u16 width, height;
} texAllocationFormat;

void drawStateInitDefault(texCaptureDrawState *);
void drawStatePush(texCaptureDrawState *);
void drawStatePop(s32);
f32 priorityToDepth(f32);
void gpCheckWaitDrawSyncOrAbortFrame(void);
void fn_80296ED4(s32);
void fn_80297DC8(u32);
void fn_80291064(texCaptureVertex *, s32, s32);
void fn_80299040(texList *);
void fn_80298ED0(s32);
void DCInvalidateRange(void *, u32);
void GXSetTexCopySrc(u16, u16, u16, u16);
void GXSetTexCopyDst(u16, u16, u16, BOOL);
void GXCopyTex(void *, BOOL);
void GXPixModeSync(void);
void GXInvalidateTexAll(void);
void fn_80297DB4(texStorageRecord *, void *, u32, u32, u32);
void fn_80297DA4(texListEntry *, texStorageRecord *, u32, u32);
s32 fn_802978F4(texList *);
s32 fn_80298700(texReference *);
s32 fn_80298210(texReference **, texStorageRecord **);
s32 fn_8029873C(texReference *, texAllocationFormat *);
void fn_80297E3C(texReference *);
s32 njLoadTexture(texList *);
void fn_80297B5C(u32);
void fn_802979B8(void);
void *OSAllocFromHeapClear(void *, u32);
void OSFreeToHeap(void *, void *);
char *strstr(const char *, const char *);
char *strcpy(char *, const char *);
s32 strncmp(const char *, const char *, u32);

/* [V] Explicit section declarations preserve the original constant-pool order. */
__declspec(section ".sdata2") extern const f32 texCaptureAlphaScale, texCaptureQuadZero;
__declspec(section ".sdata2") extern const f32 texCaptureQuadHeight, texCaptureVMax;
__declspec(section ".sdata2") extern const f32 texCaptureQuadWidth, texCaptureUMax;
__declspec(section ".sdata2") extern const char texGvrExtension[5];
__declspec(section ".sdata2") extern const char texGcixMagic[5];
__declspec(section ".sdata2") extern const char texGvrtMagic[5];

/* NON_MATCHING: texDrawScreenCapture - One floating move is scheduled before the quantized byte load; volatile, union, expression and compiler probes retain the difference. */
void texDrawScreenCapture(f32 priority, register f32 opacity)
{
    texCaptureDrawState state;
    texCaptureVertex vertices[4];
    u8 alpha;
    register u8 *quantized = &alpha;
    u32 color;
    f32 z;
    f32 u, width, v, height, zero;

    if (lbl_80311894.textureOrValue != 0) {
        drawStateInitDefault(&state);
        state.sourceBlend = 10;
        state.destinationBlend = 11;
        drawStatePush(&state);
        fn_80296ED4(0);
        opacity *= texCaptureAlphaScale;
        /* [V] GQR2 quantization is part of the original float-to-byte operation;
         * use the hardware primitive to retain saturation and rounding. */
        asm { psq_st opacity, 0(quantized), 1, 2 }
        color = ((u32)alpha << 24) | 0xFFFFFF;
        z = priorityToDepth(priority);
        zero = texCaptureQuadZero;
        height = texCaptureQuadHeight;
        v = texCaptureVMax;
        width = texCaptureQuadWidth;
        u = texCaptureUMax;

        vertices[0].x = zero;
        vertices[0].y = zero;
        vertices[0].z = z;
        vertices[0].u = zero;
        vertices[0].v = zero;
        vertices[0].color = color;
        vertices[1].x = zero;
        vertices[1].y = height;
        vertices[1].z = z;
        vertices[1].u = zero;
        vertices[1].v = v;
        vertices[1].color = color;
        vertices[2].x = width;
        vertices[2].y = zero;
        vertices[2].z = z;
        vertices[2].u = u;
        vertices[2].v = zero;
        vertices[2].color = color;
        vertices[3].x = width;
        vertices[3].y = height;
        vertices[3].z = z;
        vertices[3].u = u;
        vertices[3].v = v;
        vertices[3].color = color;
        fn_80297DC8(99998);
        fn_80291064(vertices, 4, 1);
        drawStatePop(0);
    }
}

void gfxCaptureFrameToTexture(void)
{
    void *data = lbl_80347568.entries->textureOrValue->storage->pixels;
    texStorageRecord *texture;
    u32 format;
    fn_80299040(&lbl_80347568);
    fn_80298ED0(0);
    DCInvalidateRange(data, 0x100000);
    gpCheckWaitDrawSyncOrAbortFrame();
    GXSetTexCopySrc(0, 0, lbl_80347F10, lbl_80347F0C);
    texture = lbl_80347568.entries->textureOrValue->storage;
    format = (u16)texture->format;
    GXSetTexCopyDst(texture->width, texture->height, format, 0);
    GXCopyTex(data, 1);
    GXPixModeSync();
    GXInvalidateTexAll();
}

/* [V] The original expands this 1024-entry lookup inline in three callers. */
static inline texReference *texFindScreenCaptureInline(void)
{
    s32 i;
    texReference *entry = lbl_803475EC;
    for (i = 0; i < 1024; entry++, i++) {
        if (entry->storage != 0 && entry->storage->idOrPixels == 99998) {
            texLastFoundSlot = i;
            return entry;
        }
    }
    return 0;
}

void texReleaseScreenCapture(void)
{
    texReference *entry = texFindScreenCaptureInline();
    if (entry != 0 && fn_80298700(entry) == 1) {
        texClearTextureReference(entry);
        lbl_80311894.textureOrValue = 0;
        if (lbl_80347EC4 == texLastFoundSlot + 1) {
            lbl_80347EC4--;
        }
    }
}

/* NON_MATCHING: texReloadScreenCaptureFromFile - Context-store registers and scheduling differ with GC 1.3.2 after initializer probes; GC 1.3 matches this function. */
BOOL texReloadScreenCaptureFromFile(void)
{
    void *data;
    BOOL result;
    lbl_80347568.entries = &lbl_80311894;
    lbl_80347568.count = 1;
    result = 0;
    data = akFioLoadFile(texScreenCaptureSettings.path);
    if (data != 0) {
        lbl_80311894.textureOrValue = texFindScreenCaptureInline();
        if (lbl_80311894.textureOrValue != 0) {
            fn_802978F4(&lbl_80347568);
        }
        if (texRegisterGvrTexture(&lbl_80311894, 99998, data) == 1) {
            result = 1;
        }
        memFree(data);
    }
    return result;
}

/* NON_MATCHING: texEnsureScreenCapture - Initializer and inlined lookup registers differ after pointer, volatile and ordering probes; GC 1.3 matches this function. */
BOOL texEnsureScreenCapture(s32 createEmpty)
{
    void *data;
    BOOL create;
    lbl_80347568.entries = &lbl_80311894;
    lbl_80347568.count = 1;
    lbl_80311894.textureOrValue = texFindScreenCaptureInline();
    create = 0;
    if (lbl_80311894.textureOrValue == 0) {
        if (createEmpty == 0) {
            const char *path = texScreenCaptureSettings.path;
            if (dvdFileExists(path) != 0) {
                data = akFioLoadFile(path);
                texRegisterGvrTexture(&lbl_80311894, 99998, data);
                if (data != 0) {
                    memFree(data);
                }
            } else {
                create = 1;
            }
        } else {
            create = 1;
        }
    }
    if (create != 0) {
        fn_80297DB4(&texScreenCaptureDescriptor, 0, 4, 1024, 512);
        fn_80297DA4(&lbl_80311894, &texScreenCaptureDescriptor, 99998, 0x08800000);
        lbl_80311894.textureOrValue = texAcquireTextureStorage(99998, 4, 1024, 512);
        if (lbl_80311894.textureOrValue == 0) {
            return 0;
        }
    }
    return 1;
}

texReference *texAcquireTextureStorage(u32 textureId, u32 pixelFormat, u32 width, u32 height)
{
    texReference *entry;
    texStorageRecord *data;
    texAllocationFormat format;
    s32 i;
    if (textureId > 0xFFFFFFEF) {
        return 0;
    }
    entry = lbl_803475EC;
    for (i = 0; i < 1024; i++, entry++) {
        data = entry->storage;
        if (data != 0 && data->idOrPixels == textureId) {
            entry->referenceCount++;
            entry->storage->referenceCount++;
            return entry;
        }
    }
    if (fn_80298210(&entry, &data) == -1) {
        return 0;
    }
    entry->storage = data;
    format.format = (u16)pixelFormat;
    format.width = width;
    format.height = height;
    if (fn_8029873C(entry, &format) == -1) {
        texClearTextureReference(entry);
        return 0;
    }
    if (textureId != 0xFFFFFFFF) {
        entry->storage->idOrPixels = textureId;
    }
    fn_80297E3C(entry);
    entry->key = -1;
    entry->storage->referenceCount = 1;
    entry->referenceCount = 1;
    lbl_80347EC4++;
    return entry;
}

static inline texNameCacheEntry *texFindCachedNameInline(const s8 *name)
{
    texNameCacheEntry *entry = texNameCacheHead;
    if (entry == 0) {
        return 0;
    }
    while (entry != 0) {
        if (strCompareIgnoreCase(entry->name, name) == 0) {
            return entry;
        }
        entry = entry->next;
    }
    return 0;
}

static inline BOOL texUnlinkCachedNameInline(const s8 *name)
{
    texNameCacheEntry *entry = texNameCacheHead;
    texNameCacheEntry **link = &texNameCacheHead;
    while (entry != 0) {
        if (strCompareIgnoreCase(entry->name, name) == 0) {
            break;
        }
        link = &entry->next;
        entry = entry->next;
    }
    if (entry == 0) {
        return 0;
    }
    *link = entry->next;
    OSFreeToHeap(mainFontAndTextureHeap, entry);
    return 1;
}

s32 texReleaseMldTextures(texMldHeader *mld, s32 forceRelease)
{
    texMldTextureEntry *item;
    texList list;
    s32 i, result;
    u32 *count;
    if (mld == 0) {
        return -1;
    }
    count = (u32 *)(mld->textureDirectoryOffset + (u32)mld);
    item = (texMldTextureEntry *)(count + 1);
    list.count = 1;
    result = 1;
    for (i = 0; (u32)i < *count; item++, i++) {
        register const s8 *name = item->name;
        texNameCacheEntry *cached = texFindCachedNameInline(name);
        if (cached != 0) {
            texReference *entry;
            texListEntry *record = &cached->texture;
            list.entries = record;
            entry = record->textureOrValue;
            if (entry->storage != 0) {
                BOOL release = 0;
                if (forceRelease == 0) {
                    if (entry->referenceCount > 1) {
                        entry->referenceCount--;
                        entry->storage->referenceCount--;
                    } else {
                        release = 1;
                    }
                } else {
                    entry->referenceCount = 1;
                    entry->storage->referenceCount = 1;
                    release = 1;
                }
                if (release != 0) {
                    if (texUnlinkCachedNameInline(item->name) == 1) {
                        texNameCacheCount--;
                    }
                    /* [V] The reference uses this pointer after cache unlink/free. */
                    if (fn_802978F4(&list) == -1) {
                        result = -1;
                    } else {
                        texListEntry *record = list.entries;
                        record->nameOrDescriptor = 0;
                        record->attributes = 0;
                        record->textureOrValue = 0;
                    }
                }
            }
        }
    }
    return result;
}

/* NON_MATCHING: texListRelease - Basename-copy registers still differ after a timed permuter search and three local-variable probes; all release branches were reviewed. */
s32 texListRelease(texList *textures, s32 forceRelease)
{
    texList list;
    s8 name[33];
    u32 i;
    s32 result;
    if (textures == 0 || textures->count == 0 || textures->entries == 0 || textures->entries->textureOrValue == 0) {
        return -1;
    }
    list.count = 1;
    result = 1;
    for (i = 0; i < textures->count; i++) {
        texReference *entry;
        const s8 *src;
        list.entries = &textures->entries[i];
        src = textures->entries[i].nameOrDescriptor;
        if (src != 0) {
            s32 n = 0;
            s8 *dest = name;
            BOOL release;
            while (*src != '.' && *src != 0 && n < 32) {
                *dest = *src;
                dest++;
                n++;
                src++;
            }
            name[n] = 0;
            strToLowerInPlace(name);
            entry = list.entries->textureOrValue;
            if (entry == 0 || entry->storage == 0) {
                continue;
            }
            release = 0;
            if (forceRelease == 0) {
                if (entry->referenceCount > 1) {
                    entry->referenceCount--;
                    entry->storage->referenceCount--;
                } else {
                    if (texUnlinkCachedNameInline(name) == 1) {
                        texNameCacheCount--;
                    }
                    release = 1;
                }
            } else if (texUnlinkCachedNameInline(name) == 1) {
                entry->referenceCount = 1;
                entry->storage->referenceCount = 1;
                texNameCacheCount--;
                release = 1;
            }
            if (release != 0) {
                if (fn_802978F4(&list) == -1) {
                    result = -1;
                } else {
                    list.entries->nameOrDescriptor = 0;
                    list.entries->attributes = 0;
                    list.entries->textureOrValue = 0;
                }
            }
        }
    }
    return result;
}

/* NON_MATCHING: texLoadTexList - Cache lookup branches and loader registers differ after inline-helper, lifetime and ID-update probes; the shared fio call omits its unused original r5 argument. */
s32 texLoadTexList(texList *textures)
{
    texListEntry *item;
    struct {
        char path[32];
        texListEntry texture;
    } cacheEntryCopy;
    u32 i;
    s32 result;
    if (textures == 0 || textures->count == 0) {
        return -1;
    }
    item = textures->entries;
    result = 1;
    for (i = 0; i < textures->count; item++, i++) {
        texNameCacheEntry *cached = texFindCachedNameInline(item->nameOrDescriptor);
        if (cached != 0) {
            texReference *entry;
            item->attributes = cached->texture.attributes;
            item->textureOrValue = cached->texture.textureOrValue;
            entry = item->textureOrValue;
            entry->referenceCount++;
            entry->storage->referenceCount++;
        } else {
            texNameCacheEntry *scan = texNameCacheHead;
            if (scan != 0) {
                while (scan != 0) {
                    if (item->textureOrValue == scan->texture.textureOrValue &&
                        item->attributes == scan->texture.attributes &&
                        strCompareIgnoreCase(item->nameOrDescriptor, scan->texture.nameOrDescriptor) == 0) {
                        break;
                    }
                    scan = scan->next;
                }
            }
            if (scan == 0) {
                char *extension;
                akFioFile *file;
                u32 id, size;
                void *data, *gvr;
                const void *name;
                s32 status;
                fioSplitPath(item->nameOrDescriptor, 0, cacheEntryCopy.path);
                strToLowerInPlace((s8 *)cacheEntryCopy.path);
                extension = strstr(cacheEntryCopy.path, texGvrExtension);
                if (extension == 0) {
                    extension = cacheEntryCopy.path;
                    while (*extension != 0) {
                        extension++;
                    }
                    strcpy(extension, texGvrExtension);
                }
                if (strstr(cacheEntryCopy.path, texRootTextureBasename) != 0) {
                    strcpy(cacheEntryCopy.path, texRootTexturePath);
                }
                file = fioOpen(cacheEntryCopy.path);
                if (item->attributes != 0) {
                    id = (u32)item->textureOrValue;
                } else {
                    id = texNextTextureId++;
                }
                *extension = 0;
                size = file->alignedOutputSize;
                name = item->nameOrDescriptor;
                data = fn_801E1C7C(size);
                /* [V] The original also sets r5 to size; fio ignores it. */
                akFioReadToBuffer(file, data);
                if (strncmp(data, texGcixMagic, 4) == 0) {
                    if (strncmp((char *)data + 16, texGvrtMagic, 4) == 0) {
                        gvr = (char *)data + 16;
                    } else {
                        gvr = (char *)data + 12;
                    }
                } else {
                    gvr = data;
                }
                status = texRegisterGvrTexture(item, id, gvr);
                memFree(data);
                if (status == -1) {
                    result = -1;
                }
                item->nameOrDescriptor = (void *)name;
                memCopy(&cacheEntryCopy.texture, item, 12);
                cached = OSAllocFromHeapClear(mainFontAndTextureHeap, 0x34);
                cached->next = texNameCacheHead;
                texNameCacheHead = cached;
                /* [V] Only the first 0x2C bytes are copied; mldLoadCount is not reset. */
                memCopy(cached, &cacheEntryCopy, 0x2C);
                strToLowerInPlace(texNameCacheHead->name);
                texNameCacheCount++;
                fioClose(file);
            }
        }
    }
    return result;
}

/* NON_MATCHING: texLoadMldTexture - Lookup placement, pointer-sum scheduling and registers differ after header-reuse, indexed-helper and expression probes; saved-word returns are preserved. */
u32 texLoadMldTexture(s32 textureIndex, texMldHeader *mld)
{
    u32 *header = (u32 *)((u8 *)mld + mld->textureDirectoryOffset);
    s32 count = *header;
    texMldTextureEntry *items = (texMldTextureEntry *)(header + 1);
    texNameCacheEntry *cached;
    s32 i;
    u32 offset;
    u8 *data;
    u32 textureByteLength;
    if (count <= textureIndex) {
        return 0;
    }
    cached = texFindCachedNameInline(items[textureIndex].name);
    if (cached != 0) {
        texReference *entry;
        cached->mldLoadCount++;
        entry = cached->texture.textureOrValue;
        entry->referenceCount++;
        entry->storage->referenceCount++;
        return (u32)items[textureIndex].texture.textureOrValue;
    }
    data = (u8 *)&items[count];
    while (*(s8 *)data == 0) {
        data++;
    }
    offset = 0;
    for (i = 0; i < textureIndex; i++) {
        offset += (u32)items[i].texture.textureOrValue;
    }
    data += offset;
    textureByteLength = (u32)items[i].texture.textureOrValue;
    if (strncmp((char *)data, texGcixMagic, 4) == 0) {
        if (strncmp((char *)data + 16, texGvrtMagic, 4) == 0) {
            data += 16;
        } else {
            data += 12;
        }
    }
    if (texRegisterGvrTexture(&items[i].texture, texNextTextureId, data) == -1) {
        return 0;
    }
    texNextTextureId++;
    cached = OSAllocFromHeapClear(mainFontAndTextureHeap, 0x34);
    cached->next = texNameCacheHead;
    texNameCacheHead = cached;
    memCopy(cached, &items[i], 0x2C);
    strToLowerInPlace(texNameCacheHead->name);
    texNameCacheCount++;
    /* [V] The original increments the allocator-provided mldLoadCount word. */
    cached->mldLoadCount++;
    items[i].texture.textureOrValue = (texReference *)textureByteLength;
    /* [V] r3 still contains the textureByteLength size/handle word on this return path. */
    return textureByteLength;
}

s32 texRegisterGvrTexture(texListEntry *texture, u32 textureId, void *gvrData)
{
    texStorageRecord temporary;
    texList list;
    u8 *gvr = gvrData;
    s8 *data;
    s8 *header;
    u32 headerBacktrack;
    BOOL found;
    s32 result;
    fn_80297DB4(&temporary, gvr + 16, *(u32 *)(gvr + 8),
                *(u16 *)(gvr + 12), *(u16 *)(gvr + 14));
    fn_80297DA4(texture, &temporary, textureId, 0x40800000);
    data = *(s8 **)texture->nameOrDescriptor;
    headerBacktrack = 0;
    found = 0;
    do {
        header = data - headerBacktrack;
        if (header[0] == 'G' && header[1] == 'V' &&
            header[2] == 'R' && header[3] == 'T') {
            found = 1;
        } else {
            headerBacktrack += 16;
        }
    } while (found == 0 && headerBacktrack <= 32);
    if (found != 0) {
        *(u8 **)texture->nameOrDescriptor -= headerBacktrack + 16;
    }
    list.entries = texture;
    list.count = 1;
    result = njLoadTexture(&list);
    if (result == -1) {
        fn_80297B5C(textureId);
        texture->textureOrValue = 0;
    }
    return result;
}

u32 texAllocTextureId(void)
{
    return texNextTextureId++;
}

texReference *texFindTextureById(u32 textureId)
{
    s32 i;
    texReference *entry;
    if (textureId == 0xFFFFFFFF) {
        return 0;
    }
    entry = lbl_803475EC;
    for (i = 0; i < 1024; entry++, i++) {
        if (entry->storage != 0 && entry->storage->idOrPixels == textureId) {
            texLastFoundSlot = i;
            return entry;
        }
    }
    return 0;
}

void texResetTexturesAndCache(void)
{
    u32 entry;
    texNameCacheEntry *next;
    fn_802979B8();
    entry = (u32)texNameCacheHead;
    if (entry != 0) {
        for (; entry != 0; entry = (u32)next) {
            next = ((texNameCacheEntry *)entry)->next;
            OSFreeToHeap(mainFontAndTextureHeap, (void *)entry);
        }
        texNameCacheHead = 0;
    }
    texNameCacheCount = 0;
    texNextTextureId = 0x10000;
}

void texFreeNameCache(void)
{
    texNameCacheEntry *next;
    u32 entry = (u32)texNameCacheHead;
    if (entry != 0) {
        for (; entry != 0; entry = (u32)next) {
            next = ((texNameCacheEntry *)entry)->next;
            OSFreeToHeap(mainFontAndTextureHeap, (void *)entry);
        }
        texNameCacheCount = 0;
        texNameCacheHead = 0;
    }
}

/* NON_MATCHING: texReleaseSceneTextures - Table-scan and cache-cleanup registers differ after integer-pointer, declaration-order and loop-form probes; reserved-ID retention is unchanged. */
void texReleaseSceneTextures(void)
{
    texReference *entry;
    texNameCacheEntry *cached;
    texNameCacheEntry *next;
    s32 last;
    s32 i;
    entry = lbl_803475EC;
    last = -1;
    for (i = 0; i < 1024; i++, entry++) {
        if (entry->storage != 0) {
            u32 id = entry->storage->idOrPixels;
            if (id < 0xFFFFFFF0 && id != 99998) {
                if (fn_80298700(entry) == 1) {
                    texClearTextureReference(entry);
                }
            } else {
                last = i;
            }
        }
    }
    lbl_80347EC4 = last + 1;
    cached = texNameCacheHead;
    if (cached != 0) {
        for (; cached != 0; cached = next) {
            next = cached->next;
            OSFreeToHeap(mainFontAndTextureHeap, cached);
        }
        texNameCacheHead = 0;
    }
    texNextTextureId = 0x10000;
    texNameCacheCount = 0;
}

#pragma dont_inline on
void texResetTextureStorage(void)
{
    fn_802979B8();
}

void texClearTextureReference(texReference *reference)
{
    texStorageRecord *data = reference->storage;
    if (data != 0) {
        data->idOrPixels = -1;
        data->format = 0;
        data->unk8 = 0;
        data->unkC = 0;
        data->width = 0;
        data->height = 0;
        data->byteSize = 0;
        data->storageFlags = 0;
        data->pixels = 0;
        data->referenceCount = 0;
    }
    reference->key = -1;
    reference->unk0 = 0;
    reference->unk4 = 0;
    reference->storage = 0;
    reference->unk14 = 0;
    reference->referenceCount = 0;
}
#pragma dont_inline off

__declspec(section ".sdata2") const f32 texCaptureAlphaScale = 255.0f;
__declspec(section ".sdata2") const f32 texCaptureQuadZero = 0.0f;
__declspec(section ".sdata2") const f32 texCaptureQuadHeight = 480.0f;
__declspec(section ".sdata2") const f32 texCaptureVMax = 0.9375f;
__declspec(section ".sdata2") const f32 texCaptureQuadWidth = 640.0f;
__declspec(section ".sdata2") const f32 texCaptureUMax = 0.625f;
__declspec(section ".sdata2") const char texGvrExtension[5] = ".gvr";
__declspec(section ".sdata2") const char texGcixMagic[5] = "GCIX";
__declspec(section ".sdata2") const char texGvrtMagic[5] = "GVRT";
