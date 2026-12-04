/* UNIT_STATUS: Matching */
#include "game/model/mld_loader.h"
#include "game/memory.h"

/* [V] The eight format identifiers and numeric fields match the private
 * 0x60-byte reference table; these are format tags, not asset contents. */
mldResourceTagInfo mldResourceTagTable[8] = {
    {0x4E4A434D, 0, 0, 0}, {0x4E4A424D, 0, 1, 0},
    {0x4E4A544C, 0, 2, 0}, {0x4E4D444D, 0, 3, 0},
    {0x474F424A, 0, 4, 0}, {0x674F424A, 0, 5, 0},
    {0x47524E44, 0, 6, 0}, {0x67524E44, 0, 7, 0}
};

/* [V] Private diagnostics, including their original array extents/padding. */
__declspec(section ".rodata") const char mldInvalidLoadHandleMessage[] = "MLD FAST HANDLE ERROR";
__declspec(section ".rodata") const char mldNoFreeLoadHandleMessage[] = "MLD FAST HANDLE IS EMPTY";
__declspec(section ".rodata") const char mldLoadWorkAllocationErrorMessage[] = "mldTaskLoadMldDataAll Malloc Error";
__declspec(section ".rodata") const u8 gap_04_802C4517_rodata = 0;

/* [V] Register use and relevant callees inspected in the reference assembly.
 * [I] Pointer types and void returns describe only the uses in this unit. */
void mldRelocateChunkPointers(void *);
void *fioTakeLoadedData(fioLoadHandle *);
void *akFioLoadFile(const char *);
s32 texLoadMldTexture(s32, mldContainer *);
void GXInvalidateTexAll(void);
void *memRealloc(void *, u32);
BOOL aramIsCachedFileReady(const char *);
void *aramLoadEntry(const char *);
void mldInitLoadedGroup(mldContainer *, const char *, u16);
void texReleaseMldTextures(mldContainer *, s32);
void taskRequestDestroy(UnkTask *);
UnkTask *taskCreateAfterParent(UnkTask *, UnkTaskCallback);
void debugPrintf(const char *, ...);
u32 strlen(const char *);
char *strcpy(char *, const char *);

static inline s16 mldFindResourceTypeByTag(u32 tag)
{
    s32 count = 8;
    mldResourceTagInfo *entry = mldResourceTagTable;

    do {
        if (tag == entry->tag) {
            return entry->type;
        }
        entry++;
    } while (--count > 0);
    return -1;
}

u32 mldGetResourceIndex(mldResourceHeader *resource)
{
    if (mldFindResourceTypeByTag(resource->tagOrModelChunk) < 0) {
        return resource->sizeOrIndex;
    }
    return resource->sizeOrIndex;
}

u32 mldGetModelChunk(mldResourceHeader *resource)
{
    s16 type = mldFindResourceTypeByTag(resource->tagOrModelChunk);

    if (type < 0) {
        return *(s32 *)resource;
    }
    return 0;
}

s16 mldRelocateResource(mldResourceHeader *resource)
{
    s16 type = mldFindResourceTypeByTag(resource->tagOrModelChunk);
    mldResourceHeader *textureResource;

    if (type >= 0) {
        switch (type) {
        case 7:
            break;
        case 4:
            mldRelocateGobjTree((mldRelocatableObjectNode *)(resource + 1));
            if (resource->textureListOrObjectTree != 0) {
                resource->textureListOrObjectTree = (u32)((u8 *)resource->textureListOrObjectTree + (u32)&resource->textureListOrObjectTree);
                mldRelocateChunkObjectTree((mldRelocatableObjectNode *)resource->textureListOrObjectTree);
            }
            *(u8 *)resource = 0x67;
            break;
        case 6:
            mldRelocateGrndTables((mldGrndData *)(resource + 1));
            if (resource->textureListOrObjectTree != 0) {
                resource->textureListOrObjectTree = (u32)((u8 *)resource->textureListOrObjectTree + (u32)&resource->textureListOrObjectTree);
                mldRelocateChunkObjectTree((mldRelocatableObjectNode *)resource->textureListOrObjectTree);
            }
            *(u8 *)resource = 0x67;
            break;
        }
    } else if ((resource->sizeOrIndex & 0x80000000) == 0) {
        resource->sizeOrIndex = -1;
        resource->tagOrModelChunk += (u32)resource;
        if (resource->textureListOrObjectTree != 0) {
            textureResource = (mldResourceHeader *)(resource->textureListOrObjectTree + (u32)resource);
            mldRelocateChunkPointers(textureResource);
            resource->textureListOrObjectTree = textureResource->textureListOrObjectTree;
            resource->unkC = textureResource->unkC;
        }
        mldRelocateChunkPointers((void *)resource->tagOrModelChunk);
    }
    return type;
}

s16 mldGetResourceType(mldResourceHeader *resource)
{
    u32 tag = resource->tagOrModelChunk;
    s32 count = 8;
    register mldResourceTagInfo *entry = mldResourceTagTable;

    do {
        if (tag == entry->tag) {
            return entry->type;
        }
        entry++;
    } while (--count > 0);
    return -1;
}

void mldRelocateGrndTables(mldGrndData *ground)
{
    mldGrndEntry *entry;
    mldGrndLink *link;
    s32 count;

    if (ground->entries != 0) {
        entry = ground->entries = (void *)((u32)ground->entries + (u32)ground);
        count = ground->entryCount;
        do {
            if (entry->unkC != 0) {
                entry->unkC = (void *)((u8 *)entry->unkC + (u32)&entry->unkC);
            }
            if (entry->unk10 != 0) {
                entry->unk10 = (void *)((u8 *)entry->unk10 + (u32)&entry->unk10);
            }
            entry++;
        } while (--count > 0);
    }
    if (ground->links != 0) {
        link = ground->links = (void *)((u8 *)ground->links + (u32)&ground->links);
        count = ground->linkCount;
        do {
            if (link->unk4 != 0) {
                link->unk4 = (void *)((u8 *)link->unk4 + (u32)&link->unk4);
            }
            link++;
        } while (--count > 0);
    }
}

void mldRelocateGobjTree(mldRelocatableObjectNode *node)
{
    mldGobjAttachment *attachment;

    if (node->gobjAttachmentOrFlags != 0) {
        attachment = node->gobjAttachmentOrFlags = (void *)((u32)node->gobjAttachmentOrFlags + (u32)node);
        if (attachment->unk10 != 0) {
            attachment->unk10 = (void *)((u8 *)attachment->unk10 + (u32)&attachment->unk10);
        }
    }
    if (node->child != 0) {
        node->child = (void *)((u8 *)node->child + (u32)&node->child);
        mldRelocateGobjTree(node->child);
    }
    if (node->sibling != 0) {
        node->sibling = (void *)((u8 *)node->sibling + (u32)&node->sibling);
        mldRelocateGobjTree(node->sibling);
    }
}

void mldRelocateChunkObjectTree(mldRelocatableObjectNode *node)
{
    mldChunkModelPointers *model;

    if (node->model != 0) {
        model = node->model = (void *)((u8 *)node->model + (u32)&node->model);
        if (model->vertexChunks != 0) {
            model->vertexChunks = (void *)((u32)model->vertexChunks + (u32)model);
        }
        if (model->polygonChunks != 0) {
            model->polygonChunks = (void *)((u8 *)model->polygonChunks + (u32)&model->polygonChunks);
        }
    }
    if (node->child != 0) {
        node->child = (void *)((u8 *)node->child + (u32)&node->child);
        mldRelocateChunkObjectTree(node->child);
    }
    if (node->sibling != 0) {
        node->sibling = (void *)((u8 *)node->sibling + (u32)&node->sibling);
        mldRelocateChunkObjectTree(node->sibling);
    }
}

#pragma dont_inline on
void mldRelocateTextureList(mldFileTextureList *textureList, void *fileBase)
{
    mldFileTextureEntry *entry;
    s32 textureIndex;

    if (textureList->entries != 0) {
        entry = (void *)((u32)textureList->entries + (u32)fileBase);
        textureList->entries = entry;
        for (textureIndex = 0; textureIndex < textureList->count; textureIndex++, entry++) {
            entry->nameOrDescriptor = (void *)((u32)entry->nameOrDescriptor + (u32)fileBase);
        }
    }
}
#pragma dont_inline off

mldContainer *mldLoadFileRetainTextureData(const char *filename)
{
    s32 textureIndex;
    mldContainer *container = akFioLoadFile(filename);

    textureIndex = 0;
    for (;;) {
        if (texLoadMldTexture(textureIndex, container) == 0) {
            break;
        }
        textureIndex++;
    }
    mldRelocateContainer(container);
    return container;
}

void mldRelocateContainer(mldContainer *container)
{
    void *fileBase;
    mldContainerRecord *record;
    s32 recordIndex;

    if (container->records != 0) {
        fileBase = container;
        record = container->records = (void *)((u32)container->records + (u32)fileBase);
        for (recordIndex = 0; recordIndex < container->recordCount; record++, recordIndex++) {
            if (record->unk8 != 0) {
                record->unk8 = (void *)((u32)record->unk8 + (u32)fileBase);
            }
            if (record->unkC != 0) {
                record->unkC = (void *)((u32)record->unkC + (u32)fileBase);
            }
            if (record->unk10 != 0) {
                record->unk10 = (void *)((u32)record->unk10 + (u32)fileBase);
            }
            if (record->models != 0) {
                record->models = (void *)((u32)record->models + (u32)fileBase);
                {
                    s32 pointerIndex;
                    mldFileResourceList *header = record->models;
                    mldFileResourceList *pointerCursor = header;

                    for (pointerIndex = 0; pointerIndex < header->count; pointerCursor = (void *)((u8 *)pointerCursor + 4), pointerIndex++) {
                        if (pointerCursor->items[0] != 0) {
                            pointerCursor->items[0] = (void *)((u32)pointerCursor->items[0] + (u32)fileBase);
                        }
                    }
                }
                {
                    s32 resourceIndex;
                    s32 count;
                    mldResourceHeader **resource;

                    count = record->models->count;
                    resource = record->models->items;
                    for (resourceIndex = 0; resourceIndex < count; resource++, resourceIndex++) {
                        if (*resource != 0 && mldRelocateResource(*resource) >= 0) {
                            *resource = (void *)((u32)*resource + 4);
                        }
                    }
                }
            }
            if (record->secondaryResources != 0) {
                record->secondaryResources = (void *)((u32)record->secondaryResources + (u32)fileBase);
                {
                    s32 pointerIndex;
                    mldFileResourceList *header = record->secondaryResources;
                    mldFileResourceList *pointerCursor = header;

                    for (pointerIndex = 0; pointerIndex < header->count; pointerCursor = (void *)((u8 *)pointerCursor + 4), pointerIndex++) {
                        if (pointerCursor->items[0] != 0) {
                            pointerCursor->items[0] = (void *)((u32)pointerCursor->items[0] + (u32)fileBase);
                        }
                    }
                }
                {
                    mldResourceHeader **resource;
                    s32 resourceIndex;
                    s32 count;

                    count = record->secondaryResources->count;
                    resource = record->secondaryResources->items;
                    for (resourceIndex = 0; resourceIndex < count; resource++, resourceIndex++) {
                        if (*resource != 0) {
                            mldRelocateResource(*resource);
                        }
                    }
                }
            }
            if (record->motions != 0) {
                record->motions = (void *)((u32)record->motions + (u32)fileBase);
                {
                    s32 pointerIndex;
                    mldFileResourceList *header = record->motions;
                    mldFileResourceList *pointerCursor = header;

                    for (pointerIndex = 0; pointerIndex < header->count; pointerCursor = (void *)((u8 *)pointerCursor + 4), pointerIndex++) {
                        if (pointerCursor->items[0] != 0) {
                            pointerCursor->items[0] = (void *)((u32)pointerCursor->items[0] + (u32)fileBase);
                        }
                    }
                }
                {
                    mldResourceHeader **resource;
                    s32 resourceIndex;
                    s32 count;
                    mldResourceHeader *motionChunk;

                    count = record->motions->count;
                    resource = record->motions->items;
                    for (resourceIndex = 0; resourceIndex < count; resource++, resourceIndex++) {
                        motionChunk = *resource;
                        if (motionChunk != 0) {
                            mldRelocateChunkPointers(motionChunk);
                            if (motionChunk == 0) {
                                *resource = motionChunk;
                            } else {
                                *resource = (void *)((u8 *)motionChunk + 8);
                            }
                        }
                    }
                }
            }
            if (record->textures != 0) {
                record->textures = (void *)((u32)record->textures + (u32)fileBase);
                mldRelocateTextureList(record->textures, fileBase);
            }
        }
    }
}

mldContainer *mldLoadTexturesAndRelocate(mldContainer *container)
{
    s32 textureIndex;

    GXInvalidateTexAll();
    textureIndex = 0;
    for (;;) {
        if (texLoadMldTexture(textureIndex, container) == 0) {
            container = memRealloc(container,
                (u32)((u8 *)container->textureDirectoryOffset + (u32)&((mldEmbeddedTextureDirectory *)(
                    *(s32 *)(container->textureDirectoryOffset + (u32)container) * 0x2C))->records));
            break;
        }
        textureIndex++;
    }
    mldRelocateContainer(container);
    return container;
}

mldContainer *mldLoadAramSlot(const char *slot)
{
    s32 textureIndexOrBuffer;
    mldContainer *container;

    if (aramIsCachedFileReady(slot)) {
        container = aramLoadEntry(slot);
        GXInvalidateTexAll();
        textureIndexOrBuffer = 0;
        for (;;) {
            if (texLoadMldTexture(textureIndexOrBuffer, container) == 0) {
                textureIndexOrBuffer = (s32)memRealloc(container,
                    (u32)((u8 *)container->textureDirectoryOffset + (u32)&((mldEmbeddedTextureDirectory *)(
                        *(s32 *)(container->textureDirectoryOffset + (u32)container) * 0x2C))->records));
                break;
            }
            textureIndexOrBuffer++;
        }
        mldRelocateContainer((void *)textureIndexOrBuffer);
        return (void *)textureIndexOrBuffer;
    }
    return 0;
}

mldContainer *mldLoadFile(const char *filename)
{
    s32 textureIndexOrBuffer;
    mldContainer *container = akFioLoadFile(filename);

    GXInvalidateTexAll();
    textureIndexOrBuffer = 0;
    for (;;) {
        if (texLoadMldTexture(textureIndexOrBuffer, container) == 0) {
            textureIndexOrBuffer = (s32)memRealloc(container,
                (u32)((u8 *)container->textureDirectoryOffset + (u32)&((mldEmbeddedTextureDirectory *)(
                    *(s32 *)(container->textureDirectoryOffset + (u32)container) * 0x2C))->records));
            break;
        }
        textureIndexOrBuffer++;
    }
    mldRelocateContainer((void *)textureIndexOrBuffer);
    return (void *)textureIndexOrBuffer;
}

void mldLoadDataAllTaskUpdate(UnkTask *task)
{
    mldFastLoadWork *work = task->unk24;
    s32 textureIndexOrSlot, textureBytesLoaded, textureBytes;

    switch (task->unk19[0]) {
    case 0:
    case 0xFE:
        work->loadHandle = fioRequestLoad(work->filename);
        task->unk19[0] = 1;
        break;
    case 1:
        if (fioIsLoadDone(work->loadHandle) == 1) {
            work->container = fioTakeLoadedData(work->loadHandle);
            work->loadHandle = 0;
            task->unk19[0] = 2;
        }
        break;
    case 2:
        textureIndexOrSlot = work->textureIndex;
        textureBytesLoaded = 0;
        while (textureBytesLoaded < 0x100000) {
            textureBytes = texLoadMldTexture(textureIndexOrSlot, work->container);
            if (textureBytes == 0) {
                work->container = memRealloc(work->container,
                    (u32)((u8 *)work->container->textureDirectoryOffset + (u32)&((mldEmbeddedTextureDirectory *)(
                        *(s32 *)(work->container->textureDirectoryOffset + (u32)work->container) * 0x2C))->records));
                mldRelocateContainer(work->container);
                lbl_803474DC = 0;
                if (work->registerGroup == 0) {
                    work->complete = 1;
                    task->unk19[0] = 4;
                } else {
                    task->unk19[0] = 3;
                }
                break;
            }
            textureBytesLoaded += textureBytes;
            textureIndexOrSlot++;
        }
        work->textureIndex = textureIndexOrSlot;
        break;
    case 3:
        mldInitLoadedGroup(work->container, work->filename, work->groupId);
        work->complete = 1;
        task->unk19[0] = 4;
        break;
    case 4:
        if (work->releaseRequested == 1) {
            task->unk19[0] = 5;
        } else if (work->container == 0) {
            task->unk19[0] = 0xFF;
        }
        break;
    case 5:
        if (work->container != 0) {
            texReleaseMldTextures(work->container, 0);
        }
        if (work->container != 0) {
            memFree(work->container);
        }
        task->unk19[0] = 0xFF;
        break;
    case 0xFF:
        for (textureIndexOrSlot = 0; textureIndexOrSlot < 16; textureIndexOrSlot++) {
            if (lbl_80312D00[textureIndexOrSlot] == task) {
                lbl_80312D00[textureIndexOrSlot] = 0;
                break;
            }
        }
        if (textureIndexOrSlot >= 16) {
            debugPrintf(mldInvalidLoadHandleMessage);
        }
        if (work->loadHandle != 0) {
            fioCloseFile(work->loadHandle);
        }
        task->unk18 |= 0x40;
        break;
    }
}

mldContainer *mldTaskTakeLoadedData(UnkTask *task)
{
    s32 slotIndex;
    mldFastLoadWork *work;
    mldContainer *result;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        if (lbl_80312D00[slotIndex] == task) {
            break;
        }
    }
    if (slotIndex >= 16) {
        return 0;
    }
    work = task->unk24;
    result = 0;
    if (work->complete == 1) {
        result = work->container;
        work->container = 0;
    }
    return result;
}

s32 mldTaskIsLoadComplete(UnkTask *task)
{
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        if (lbl_80312D00[slotIndex] == task) {
            break;
        }
    }
    if (slotIndex >= 16) {
        return 0;
    }
    return ((mldFastLoadWork *)task->unk24)->complete;
}

s32 mldGetLoadGate(void)
{
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        if (lbl_80312D00[slotIndex] != 0) {
            break;
        }
    }
    if (slotIndex >= 16) {
        lbl_803474DC = 0;
    }
    return lbl_803474DC;
}

void mldTaskRequestRelease(UnkTask *task)
{
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        if (lbl_80312D00[slotIndex] == task) {
            break;
        }
    }
    if (slotIndex >= 16) {
        return;
    }
    ((mldFastLoadWork *)task->unk24)->releaseRequested = 1;
}

UnkTask *mldTaskLoadMldDataAll(UnkTask *parent, const char *filename)
{
    UnkTask *task;
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        if (lbl_80312D00[slotIndex] == 0) {
            break;
        }
    }
    if (slotIndex >= 16) {
        debugPrintf(mldNoFreeLoadHandleMessage);
    }
    task = taskCreateAfterParent(parent, mldLoadDataAllTaskUpdate);
    lbl_80312D00[slotIndex] = task;
    task->unk24 = fn_801E1A74(1, strlen(filename) + 0x29);
    if (task->unk24 == 0) {
        debugPrintf(mldLoadWorkAllocationErrorMessage);
    }
    ((mldFastLoadWork *)task->unk24)->filename = (char *)task->unk24 + 0x20;
    strcpy(((mldFastLoadWork *)task->unk24)->filename, filename);
    ((mldFastLoadWork *)task->unk24)->loadHandle = 0;
    ((mldFastLoadWork *)task->unk24)->releaseRequested = 0;
    ((mldFastLoadWork *)task->unk24)->complete = 0;
    ((mldFastLoadWork *)task->unk24)->registerGroup = 0;
    lbl_803474DC++;
    return task;
}

void mldRequestDestroyAllLoadTasks(void)
{
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        if (lbl_80312D00[slotIndex] != 0) {
            taskRequestDestroy(lbl_80312D00[slotIndex]);
        }
    }
}

void mldClearLoadTaskTable(void)
{
    s32 slotIndex;

    for (slotIndex = 0; slotIndex < 16; slotIndex++) {
        lbl_80312D00[slotIndex] = 0;
    }
}

void njSetBackColor(void *firstColor, void *secondColor, void *thirdColor)
{
    lbl_80312D40[0] = firstColor;
    lbl_80312D40[1] = secondColor;
    lbl_80312D40[2] = thirdColor;
    lbl_80312D40[3] = thirdColor;
}
