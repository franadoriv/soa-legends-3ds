#ifndef GAME_GRAPHICS_TEXTURE_LOAD_H
#define GAME_GRAPHICS_TEXTURE_LOAD_H

#include "types.h"

/* [V] Member widths and record strides checked against the complete reference.
 * [I] These are partial views, not recovered historical type names. */
typedef struct texLoadSource {
    union {
        void *pointer;
        u32 tag;
    } dataOrTag;
    u32 format;
    u32 unk8;
    u32 unkC;
    u32 width;
    u32 height;
} texLoadSource;

typedef struct texLoadEntry {
    texLoadSource *source;
    u32 attributes;
    u32 textureOrId;
} texLoadEntry;

typedef struct texLoadList {
    texLoadEntry *entries;
    u32 count;
} texLoadList;

void texGetFileLoadBuffer(void **, s32 *);
s32 njLoadTexture(texLoadList *);
s32 texReserveTextureEntry(texLoadList *, u32);
s32 texAllocateTextureEntry(texLoadList *, u32);
s32 texLoadGcixMemoryEntry(texLoadList *, u32);
s32 texLoadGvrFileFromDvd(texLoadList *, u32);
s32 dvdReadBufferedAsync(void *, s32);
void dvdUpdateReadState(void);
s32 dvdFileReadBlockGroupAsync(s32);
s32 dvdReadBufferedSync(void *, s32);
s32 dvdCloseCurrentFile(void);
s32 dvdStreamOpenFile(char *);
s32 dvdGetAlignedFileSize(s32 *);

#endif
