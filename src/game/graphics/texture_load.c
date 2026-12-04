#include "game/graphics/texture_load.h"

typedef texLoadList texLoadListView;
typedef texLoadSource texLoadSourceView;

typedef struct texLoadSize {
    u32 format;
    u16 width;
    u16 height;
} texLoadSize;

typedef struct texLoadMemorySlot {
    u32 textureId;
    u8 unk4[0x14];
    s32 byteSize;
    u32 storageFlags;
    void *pixels;
    u8 unk24[0x24];
} texLoadMemorySlot;

typedef struct texLoadReferenceSlot {
    u32 unk0;
    u32 unk4;
    u32 paletteKey;
    texLoadMemorySlot *storage;
    u32 referenceCount;
    u32 unk14;
} texLoadReferenceSlot;

typedef struct texLoadErrorStatus {
    s32 textureIndex;
    s32 textureId;
    s32 errorCode;
    s32 unkC;
    s32 unk10;
    u8 unk14[0xC];
} texLoadErrorStatus;

typedef struct texDvdFileInfo {
    u8 unk0[0x30];
    u32 unk30;
    u32 length;
    void *unk38;
    u32 unk3C;
} texDvdFileInfo;

extern texLoadErrorStatus lbl_803457F8;
extern texDvdFileInfo lbl_80316980;
extern u8 lbl_803169C0[0x820];
extern s32 lbl_803478A0;
extern void *lbl_803478A4;
extern s32 lbl_803478A8;
extern s32 lbl_803478AC;
extern s32 lbl_803478B0;
extern s32 lbl_803478B4;
extern s32 lbl_803478B8;
extern s32 lbl_803478BC;
extern s32 lbl_803478C0;
extern s32 lbl_803478C4;
extern u8 *lbl_803478C8;
extern s32 lbl_803478CC;
extern s32 lbl_803478D0;
extern s32 lbl_803478D4;
extern u8 *lbl_803478D8;
extern texDvdFileInfo *lbl_803478DC;
extern s32 lbl_80347EC4;
extern texLoadReferenceSlot *lbl_80347ED4;

extern void fn_80298E48(void);
extern s32 fn_80297558(texLoadListView *, u32, u32 *, u32 *);
extern s32 fn_80298CAC(u32, u32, u32, s32 *);
extern s32 fn_80298210(texLoadReferenceSlot **, texLoadMemorySlot **);
extern void fn_80298C78(texLoadListView *, u32, s32);
extern s32 fn_80298A04(texLoadListView *, u32, u32, u32, texLoadSize *, s32 *);
extern void *fn_80298798(texLoadSize *, u32 *, void *);
extern s32 fn_80298BF8(s32, void *);
extern void fn_80298BCC(s32);
extern void fn_80298034(char *, void *, const char *);
extern char *strcpy(char *, const char *);
extern char *strcat(char *, const char *);
extern void *fn_802AC710(void *, const void *, u32);
extern void DCFlushRange(void *, u32);
extern s32 DVDReadAsyncPrio(texDvdFileInfo *, void *, s32, s32, void *, s32);
extern s32 DVDGetCommandBlockStatus(texDvdFileInfo *);
extern s32 DVDGetTransferredSize(texDvdFileInfo *);
extern s32 DVDOpen(char *, texDvdFileInfo *);
extern s32 DVDClose(texDvdFileInfo *);

char texFilePathPrefix[128] = "";
s32 (*texEntryLoaders[4])(texLoadListView *, u32) = {
    texLoadGvrFileFromDvd, texLoadGcixMemoryEntry, texAllocateTextureEntry, texReserveTextureEntry
};
s32 dvdReadBlockGroupConfig[2] = {1, 0};
const char texGvrFileExtension[5] = ".GVR";
const char texPvrFileExtension[5] = ".PVR";

/* [V] Calls between these public entry points remain calls in the reference. */
#pragma dont_inline on

void texGetFileLoadBuffer(void **buffer, s32 *capacity)
{
    *capacity = lbl_803478A0;
    *buffer = lbl_803478A4;
}

s32 njLoadTexture(texLoadListView *textureList)
{
    u32 textureIndex;
    u32 loadMethod;

    if (textureList->count == 0) {
        lbl_803457F8.errorCode = 1;
        return -1;
    }
    for (textureIndex = 0; textureIndex < textureList->count; textureIndex++) {
        switch (textureList->entries[textureIndex].attributes & 0x5C000000) {
        case 0: loadMethod = 0; break;
        case 0x40000000: loadMethod = 1; break;
        case 0x08000000: loadMethod = 2; break;
        case 0x04000000: loadMethod = 3; break;
        default: loadMethod = 2; break;
        }
        if (texEntryLoaders[loadMethod](textureList, textureIndex) < 0) {
            lbl_803457F8.textureIndex = textureIndex;
            return -1;
        }
    }
    return 1;
}

s32 texReserveTextureEntry(texLoadListView *textureList, u32 textureIndex)
{
    u32 overrideTextureId;
    u32 paletteKey;
    s32 referenceIndex;
    texLoadReferenceSlot *reference;
    texLoadMemorySlot *storage;
    u32 textureId;
    s32 result;

    fn_80298E48();
    result = fn_80297558(textureList, textureIndex, &overrideTextureId, &paletteKey);
    if (result != 0) return result;
    textureId = textureList->entries[textureIndex].textureOrId;
    if (overrideTextureId != 0xFFFFFFFF) textureId = overrideTextureId;
    switch (fn_80298CAC(textureId, paletteKey, 0, &referenceIndex)) {
    case -1:
        return -1;
    case 0:
        referenceIndex = fn_80298210(&reference, &storage);
        if (referenceIndex < 0) return -1;
        reference->storage = storage;
        if (textureId != 0xFFFFFFFF) reference->storage->textureId = textureId;
        lbl_80347EC4++;
        fn_80298C78(textureList, textureIndex, referenceIndex);
        break;
    }
    return 1;
}

s32 texAllocateTextureEntry(texLoadListView *textureList, u32 textureIndex)
{
    texLoadSize descriptor;
    u32 overrideTextureId;
    u32 paletteKey;
    s32 referenceIndex;
    u32 textureId;
    texLoadSourceView *textureSource;
    s32 result;

    fn_80298E48();
    result = fn_80297558(textureList, textureIndex, &overrideTextureId, &paletteKey);
    if (result != 0) return result;
    textureSource = textureList->entries[textureIndex].source;
    descriptor.width = textureSource->width;
    descriptor.height = textureSource->height;
    descriptor.format = textureSource->format;
    textureId = textureList->entries[textureIndex].textureOrId;
    if (overrideTextureId != 0xFFFFFFFF) textureId = overrideTextureId;
    if (fn_80298A04(textureList, textureIndex, textureId, paletteKey, &descriptor, &referenceIndex) >= 0) {
        lbl_803457F8.errorCode = 6;
        return 1;
    }
    textureList->entries[textureIndex].attributes &= ~0x200000;
    textureList->entries[textureIndex].textureOrId = 0;
    return -1;
}

s32 texLoadGcixMemoryEntry(texLoadListView *textureList, u32 textureIndex)
{
    texLoadSize descriptor;
    u32 textureId;
    u32 overrideTextureId;
    u32 paletteKey;
    s32 referenceIndex;
    void *data;
    u32 tag;
    s32 result;

    fn_80298E48();
    result = fn_80297558(textureList, textureIndex, &overrideTextureId, &paletteKey);
    if (result != 0) return result;
    data = fn_80298798(&descriptor, &textureId, textureList->entries[textureIndex].source);
    if (data == 0) {
        data = fn_80298798(&descriptor, &textureId, textureList->entries[textureIndex].source->dataOrTag.pointer);
        if (data == 0) {
            texLoadSourceView *textureSource = textureList->entries[textureIndex].source;
            descriptor.width = textureSource->width;
            descriptor.height = textureSource->height;
            descriptor.format = textureSource->format;
            data = textureSource->dataOrTag.pointer;
            /* [V] The original compares the incoming r27 on this path.
             * This local remains uninitialized to reproduce that existing bug;
             * all 336 compiled bytes, including the r27 use, match exactly. */
        } else {
            tag = *(u32 *)textureList->entries[textureIndex].source->dataOrTag.pointer;
        }
    } else {
        tag = textureList->entries[textureIndex].source->dataOrTag.tag;
    }
    if (tag == 0x47434958) {
        if (overrideTextureId != 0xFFFFFFFF) textureId = overrideTextureId;
        result = fn_80298A04(textureList, textureIndex, textureId, paletteKey, &descriptor, &referenceIndex);
        if (result != 0) return result;
        if (fn_80298BF8(referenceIndex, data) < 0) {
            fn_80298BCC(referenceIndex);
            return -1;
        }
    } else {
        return -1;
    }
    return 1;
}

s32 texLoadGvrFileFromDvd(texLoadListView *textureList, u32 textureIndex)
{
    char path[256];
    char name[256];
    texLoadSize descriptor;
    s32 fileSize;
    u32 textureId;
    u32 overrideTextureId;
    u32 paletteKey;
    s32 referenceIndex;
    void *buffer;
    s32 capacity;
    s32 result;
    texLoadMemorySlot *storage;

    fn_80298E48();
    result = fn_80297558(textureList, textureIndex, &overrideTextureId, &paletteKey);
    if (result != 0) return result;
    fn_80298034(name, textureList->entries[textureIndex].source, texGvrFileExtension);
    strcpy(path, texFilePathPrefix);
    strcat(path, name);
    if (dvdStreamOpenFile(path) < 0) {
        fn_80298034(name, textureList->entries[textureIndex].source, texPvrFileExtension);
        strcpy(path, texFilePathPrefix);
        strcat(path, name);
        if (dvdStreamOpenFile(path) < 0) {
            lbl_803457F8.errorCode = 2;
            return -1;
        }
    }
    dvdGetAlignedFileSize(&fileSize);
    texGetFileLoadBuffer(&buffer, &capacity);
    if (capacity < fileSize) {
        dvdCloseCurrentFile();
        return -1;
    }
    if (dvdReadBufferedSync(buffer, 32) < 0) {
        dvdCloseCurrentFile();
        lbl_803457F8.errorCode = 5;
        return -1;
    }
    if (fn_80298798(&descriptor, &textureId, buffer) == 0) return -1;
    if (*(u32 *)buffer == 0x47434958) {
        if (overrideTextureId != 0xFFFFFFFF) textureId = overrideTextureId;
        result = fn_80298A04(textureList, textureIndex, textureId, paletteKey, &descriptor, &referenceIndex);
        if (result != 0) return result;
        storage = lbl_80347ED4[referenceIndex].storage;
        if (dvdReadBufferedSync(storage->pixels, storage->byteSize) < 0) {
            dvdCloseCurrentFile();
            fn_80298BCC(referenceIndex);
            textureList->entries[textureIndex].attributes &= ~0x200000;
            textureList->entries[textureIndex].textureOrId = 0;
            lbl_803457F8.errorCode = 8;
            return -1;
        }
        dvdCloseCurrentFile();
    } else {
        return -1;
    }
    return 1;
}

/* NON_MATCHING: dvdReadBufferedAsync - Cache-end, block-limit and direct-read length registers still differ after a timed permuter run and three source-shape trials. */
s32 dvdReadBufferedAsync(void *destination, s32 length)
{
    s32 block;
    s32 directReadMinimum;
    s32 available;
    struct {
        s32 requested;
        s32 end;
    } read;
    s32 cached;
    s32 position;

    if (length == 0) return 1;
    dvdUpdateReadState();
    switch (lbl_803478B8) {
    case 2: return 0;
    case 3:
        lbl_803478C4 = length;
        lbl_803478C8 = destination;
        lbl_803478B8 = 1;
        /* Fall through. */
    case 1:
        while (lbl_803478B8 != 3) {
            position = lbl_803478C0;
            read.requested = lbl_803478C4;
            if (lbl_803478A8 < (s32)((u32)position + read.requested)) {
                lbl_803478C4 = (u32)lbl_803478A8 - position;
            }
            block = position;
            block = block >> 11;
            directReadMinimum = 0x81F;
            lbl_803478BC = block;
            lbl_803478B0 = position & 2047;
            if (block > lbl_803478AC) {
                lbl_803457F8.errorCode = 5;
                return -1;
            }
            read.end = (u32)lbl_803478D0 + lbl_803478D4;
            read.end = (u32)read.end - 1;
            if (lbl_803478D4 < 0) cached = -1;
            else if (lbl_803478D4 <= block && block <= read.end) cached = 1;
            else cached = -1;
            if (cached > 0) {
                available = (u32)lbl_803478CC - lbl_803478B0;
                if (lbl_803478C4 <= available) {
                    fn_802AC710(lbl_803478C8, lbl_803478D8 + lbl_803478B0, lbl_803478C4);
                    DCFlushRange(lbl_803478C8, lbl_803478C4);
                    lbl_803478C0 = (u32)lbl_803478C0 + lbl_803478C4;
                    lbl_803478C8 = 0;
                    lbl_803478C4 = 0;
                    lbl_803478B8 = 3;
                    lbl_803478BC = lbl_803478C0 >> 11;
                    lbl_803478B0 = lbl_803478C0 & 2047;
                    if (lbl_803478B0 == 0 && lbl_803478BC < lbl_803478AC) {
                        dvdFileReadBlockGroupAsync(lbl_803478BC);
                        lbl_803478B8 = 0;
                    }
                    return 1;
                }
                fn_802AC710(lbl_803478C8, lbl_803478D8 + lbl_803478B0, available);
                DCFlushRange(lbl_803478C8, available);
                lbl_803478C0 = (u32)lbl_803478C0 + available;
                lbl_803478C4 = (u32)lbl_803478C4 - available;
                lbl_803478C8 += available;
            } else {
                if (lbl_803478C4 >= directReadMinimum && ((u32)lbl_803478C8 & 31) == 0) {
                    if (block >= lbl_803478AC || block < 0) return -1;
                    lbl_803478BC = block;
                    if (!DVDReadAsyncPrio(lbl_803478DC, lbl_803478C8,
                                          lbl_803478C4 & ~2047, (u32)block << 11, 0, 2)) {
                        lbl_803457F8.errorCode = 5;
                        return -1;
                    }
                    lbl_803478B8 = 2;
                    lbl_803478B4 = 1;
                } else {
                    return dvdFileReadBlockGroupAsync(block);
                }
                return 0;
            }
        }
        break;
    case 0: return 0;
    case 4:
        lbl_803457F8.errorCode = 5;
        return -1;
    }

    return 1;
}

void dvdUpdateReadState(void)
{
    s32 transferred;

    if (lbl_803478B8 == 2) {
        switch (DVDGetCommandBlockStatus(lbl_803478DC)) {
        case 0:
            if (lbl_803478B4 == 1) {
                transferred = DVDGetTransferredSize(lbl_803478DC);
                lbl_803478C4 = (u32)lbl_803478C4 - transferred;
                lbl_803478C0 = (u32)lbl_803478C0 + transferred;
                lbl_803478C8 += transferred;
                if (lbl_803478C0 == 0) lbl_803478B8 = 3;
                else lbl_803478B8 = 1;
            } else {
                lbl_803478B8 = 1;
                lbl_803478B0 = 0;
            }
            break;
        case -1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
            lbl_803478B8 = 4;
            break;
        }
    } else if (lbl_803478B8 == 0) {
        switch (DVDGetCommandBlockStatus(lbl_803478DC)) {
        case 0:
            lbl_803478B8 = 3;
            lbl_803478B0 = 0;
            break;
        case -1:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 9:
            lbl_803478B8 = 4;
            break;
        }
    }
}

s32 dvdFileReadBlockGroupAsync(s32 block)
{
    s32 group;
    s32 start;

    if (block >= lbl_803478AC || block < 0) return -1;
    group = block / dvdReadBlockGroupConfig[0];
    start = (u32)group * dvdReadBlockGroupConfig[0];
    if (start != lbl_803478D4) {
        lbl_803478D4 = start;
        if (lbl_803478AC > (s32)((u32)start + dvdReadBlockGroupConfig[0])) {
            lbl_803478BC = block;
            lbl_803478D0 = dvdReadBlockGroupConfig[0];
            lbl_803478CC = (u32)dvdReadBlockGroupConfig[0] << 11;
            if (!DVDReadAsyncPrio(lbl_803478DC, lbl_803478D8, lbl_803478CC,
                                  (u32)start << 11, 0, 2)) {
                lbl_803457F8.errorCode = 5;
                return -1;
            }
        } else {
            lbl_803478BC = block;
            lbl_803478D0 = (u32)lbl_803478AC - start;
            lbl_803478CC = (u32)lbl_803478A8 - ((u32)start << 11);
            if (!DVDReadAsyncPrio(lbl_803478DC, lbl_803478D8, lbl_803478CC,
                                  (u32)start << 11, 0, 2)) {
                lbl_803457F8.errorCode = 5;
                return -1;
            }
        }
        lbl_803478B8 = 2;
        lbl_803478B4 = 0;
    }
    return 0;
}

s32 dvdReadBufferedSync(void *destination, s32 length)
{
    s32 result = 0;

    while (result == 0) {
        result = dvdReadBufferedAsync(destination, length);
        if (result < 0) return -1;
    }
    return 1;
}

s32 dvdCloseCurrentFile(void)
{
    return DVDClose(lbl_803478DC);
}

s32 dvdStreamOpenFile(char *path)
{
    texDvdFileInfo *file;
    s32 size;

    lbl_803478D8 = (u8 *)(((u32)lbl_803169C0 + 31) & ~31);
    file = &lbl_80316980;
    lbl_803478DC = file;
    if (!DVDOpen(path, file)) {
        lbl_803457F8.errorCode = 2;
        return -1;
    }
    size = (lbl_803478DC->length + 31) & ~31;
    lbl_803478A8 = size;
    lbl_803478AC = (s32)((u32)lbl_803478A8 + 2047) >> 11;
    lbl_803478B0 = 0;
    lbl_803478C0 = 0;
    lbl_803478BC = 0;
    lbl_803478D4 = -1;
    lbl_803478D0 = 0;
    lbl_803478CC = 0;
    if (dvdFileReadBlockGroupAsync(0) < 0) return -1;
    lbl_803478B8 = 0;
    return 0;
}

s32 dvdGetAlignedFileSize(s32 *size)
{
    *size = (lbl_803478DC->length + 31) & ~31;
    return 1;
}

#pragma dont_inline reset
