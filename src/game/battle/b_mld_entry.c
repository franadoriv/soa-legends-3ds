#include "game/battle/b_mld_entry.h"

extern s32 mldBuildFileNameFromId(s32, char *);
extern char *strcpy(char *, const char *);
extern s32 strcmp(const char *, const char *);
extern void *fn_801E1C7C(u32);
extern void *memcpy(void *, const void *, u32);
extern void *memset(void *, s32, u32);
extern mldRecordDirectory *mldLoadTexturesAndRelocate(void *);
extern s32 texLoadTexList(mldRecordTextureList *);

typedef char bMldResourcePrefixSizeCheck[(sizeof(mldResource) == 0x3C) ? 1 : -1];
typedef char bMldResourceRecordSizeCheck[(sizeof(bMldResourceRecord) == 0x44) ? 1 : -1];

static inline void get_object(mldRecordDirectory *directory, s32 recordIndex, mldRecordModelBlock **modelBlockOutput)
{
    mldRecord *records = directory->records;

    if (records->models->count != 0) {
        *modelBlockOutput = records[recordIndex].models->firstModel;
    }
}

/* ORIGINAL_BUG: bLoadMldEntryIfAbsent - low-byte modes other than 0 and 1 leave sizeOrRecordIndex, sourceData and fileName unassigned; an empty first object header also leaves the object pointer (r31) unassigned before it is tested. */
/* NON_MATCHING: bLoadMldEntryIfAbsent - Equivalent loop rotation/inverted exit branches preserve every register context; original bottom-tested layout is not emitted. */
void bLoadMldEntryIfAbsent(void *loadEntry, s32 entryKind)
{
    char fileName[0x20];
    /* [I] These pointer roles are mutually exclusive within this call. */
    union {
        mldRecordModelBlock *modelBlock;
        bMldResourceRecord *resource;
    } result;
    bMldResourceRecord *resource;
    u32 sizeOrRecordIndex;
    mldRecordDirectory *headDirectory;
    mldRecordDirectory *newDirectory;
    void *sourceData;
    u32 recordIndex;
    mldRecordModelBlock *newModelBlock;
    mldRecord *records;

    /* [V] Other low-byte modes leave the original inputs/fileName unassigned. */
    switch ((s8)entryKind) {
    case 0:
        {
            bMldIdLoadEntry *entry = loadEntry;

            sizeOrRecordIndex = entry->sizeBytes;
            sourceData = entry->data;
            mldBuildFileNameFromId(entry->resourceId, fileName);
        }
        break;
    case 1:
        {
            bMldNamedLoadEntry *entry = loadEntry;

            sizeOrRecordIndex = entry->sizeBytes;
            sourceData = entry->data;
            strcpy(fileName, entry->fileName);
        }
        break;
    }
    resource = (bMldResourceRecord *)lbl_803473A0;
    if (lbl_803473A0->modelData == 0) {
        if ((s8)entryKind != 0) {
            headDirectory = sourceData;
        } else {
            headDirectory = fn_801E1C7C(sizeOrRecordIndex);
            memcpy(headDirectory, sourceData, sizeOrRecordIndex);
        }
        resource->base.modelData = mldLoadTexturesAndRelocate(headDirectory);
        bResolveModelChunkRoots(&resource->base);
        strcpy((char *)resource->base.fileNameBytes, fileName);
        resource->base.referenceCount = sizeOrRecordIndex = 0;
        {
            headDirectory = resource->base.modelData;

            for (;; sizeOrRecordIndex++) {
                if ((recordIndex = (u16)sizeOrRecordIndex) >= headDirectory->recordCount) {
                    break;
                }
                records = headDirectory->records;

                /* [V] Empty first header retains the original prior object value. */
                get_object(headDirectory, recordIndex, &result.modelBlock);
                if (records->textures != 0 && records->textures->entries != 0) {
                    texLoadTexList(records->textures);
                }
                if (result.modelBlock != 0 && result.modelBlock->textures.entries != 0) {
                    texLoadTexList(&result.modelBlock->textures);
                }
            }
        }
        resource->flags |= 0x20000000;
    } else {
        for (;;) {
            if (resource->base.modelData != 0 && strcmp(fileName, (char *)resource->base.fileNameBytes) == 0) {
                break;
            }
            if (resource->base.next != 0) {
                resource = (bMldResourceRecord *)resource->base.next;
            } else {
                resource->base.next = fn_801E1C7C(sizeof(bMldResourceRecord));
                result.resource = (bMldResourceRecord *)resource->base.next;
                memset(result.resource, 0, sizeof(bMldResourceRecord));
                result.resource->base.previous = &resource->base;
                if ((s8)entryKind != 0) {
                    newDirectory = sourceData;
                } else {
                    newDirectory = fn_801E1C7C(sizeOrRecordIndex);
                    memcpy(newDirectory, sourceData, sizeOrRecordIndex);
                }
                result.resource->base.modelData = mldLoadTexturesAndRelocate(newDirectory);
                bResolveModelChunkRoots(&result.resource->base);
                strcpy((char *)result.resource->base.fileNameBytes, fileName);
                result.resource->base.referenceCount = sizeOrRecordIndex = 0;
                {
                    newDirectory = result.resource->base.modelData;

                    for (;; sizeOrRecordIndex++) {
                        if ((recordIndex = (u16)sizeOrRecordIndex) >= newDirectory->recordCount) {
                            break;
                        }
                        records = newDirectory->records;

                        /* [V] This separate route retains its own prior object value. */
                        get_object(newDirectory, recordIndex, &newModelBlock);
                        if (records->textures != 0 && records->textures->entries != 0) {
                            texLoadTexList(records->textures);
                        }
                        if (newModelBlock != 0 && newModelBlock->textures.entries != 0) {
                            texLoadTexList(&newModelBlock->textures);
                        }
                    }
                }
                result.resource->flags |= 0x20000000;
                break;
            }
        }
    }
}
