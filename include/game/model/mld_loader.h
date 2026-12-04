#ifndef GAME_MODEL_MLD_LOADER_H
#define GAME_MODEL_MLD_LOADER_H

#include "game/task.h"
#include "game/file.h"

/* [V] Offsets, signed counts and strides checked against GEAE8P's reference
 * instructions. [I] These are partial layouts, not recovered declarations.
 * Encoded pointers are relocated in place on the four-byte-pointer target. */
typedef struct mldResourceHeader {
    u32 tagOrModelChunk;
    u32 sizeOrIndex;
    u32 textureListOrObjectTree;
    u32 unkC;
} mldResourceHeader;

typedef struct mldResourceTagInfo {
    u32 tag;
    u32 unk4;
    s16 type;
    s16 unkA;
} mldResourceTagInfo;

typedef struct mldGrndEntry {
    u8 unk0[0xC];
    void *unkC;
    void *unk10;
    u8 unk14[4];
} mldGrndEntry;

typedef struct mldGrndLink {
    u32 unk0;
    void *unk4;
} mldGrndLink;

typedef struct mldGrndData {
    mldGrndEntry *entries;
    mldGrndLink *links;
    u8 unk8[0x10];
    s16 entryCount;
    s16 linkCount;
} mldGrndData;

typedef struct mldGobjAttachment {
    u8 unk0[0x10];
    void *unk10;
} mldGobjAttachment;

typedef struct mldChunkModelPointers {
    void *vertexChunks;
    void *polygonChunks;
} mldChunkModelPointers;

typedef struct mldRelocatableObjectNode {
    mldGobjAttachment *gobjAttachmentOrFlags;
    mldChunkModelPointers *model;
    u8 unk8[0x24];
    struct mldRelocatableObjectNode *child;
    struct mldRelocatableObjectNode *sibling;
} mldRelocatableObjectNode;

typedef struct mldFileTextureEntry {
    void *nameOrDescriptor;
    u8 unk4[8];
} mldFileTextureEntry;

typedef struct mldFileTextureList {
    mldFileTextureEntry *entries;
    s32 count;
} mldFileTextureList;

typedef struct mldFileResourceList {
    s32 count;
    mldResourceHeader *items[1];
} mldFileResourceList;

typedef struct mldContainerRecord {
    u8 unk0[8];
    void *unk8;
    void *unkC;
    void *unk10;
    mldFileResourceList *models;
    mldFileResourceList *secondaryResources;
    mldFileResourceList *motions;
    mldFileTextureList *textures;
    u8 unk24[0x44];
} mldContainerRecord;

typedef struct mldContainer {
    s32 recordCount;
    mldContainerRecord *records;
    u8 unk8[8];
    u32 textureDirectoryOffset;
} mldContainer;

typedef struct mldEmbeddedTextureDirectory {
    s32 count;
    u8 records[1][0x2C];
} mldEmbeddedTextureDirectory;

typedef struct mldFastLoadWork {
    fioLoadHandle *loadHandle;
    char *filename;
    mldContainer *container;
    s32 textureIndex;
    s32 releaseRequested;
    s32 complete;
    s32 registerGroup;
    u16 groupId;
    u8 unk1E[2];
} mldFastLoadWork;

extern mldResourceTagInfo mldResourceTagTable[8];
extern UnkTask *lbl_80312D00[16];
extern void *lbl_80312D40[4];
extern s32 lbl_803474DC;

u32 mldGetResourceIndex(mldResourceHeader *);
u32 mldGetModelChunk(mldResourceHeader *);
s16 mldRelocateResource(mldResourceHeader *);
s16 mldGetResourceType(mldResourceHeader *);
void mldRelocateGrndTables(mldGrndData *);
void mldRelocateGobjTree(mldRelocatableObjectNode *);
void mldRelocateChunkObjectTree(mldRelocatableObjectNode *);
void mldRelocateTextureList(mldFileTextureList *, void *);
mldContainer *mldLoadFileRetainTextureData(const char *);
void mldRelocateContainer(mldContainer *);
mldContainer *mldLoadTexturesAndRelocate(mldContainer *);
mldContainer *mldLoadAramSlot(const char *);
mldContainer *mldLoadFile(const char *);
void mldLoadDataAllTaskUpdate(UnkTask *);
mldContainer *mldTaskTakeLoadedData(UnkTask *);
s32 mldTaskIsLoadComplete(UnkTask *);
s32 mldGetLoadGate(void);
void mldTaskRequestRelease(UnkTask *);
UnkTask *mldTaskLoadMldDataAll(UnkTask *, const char *);
void mldRequestDestroyAllLoadTasks(void);
void mldClearLoadTaskTable(void);
void njSetBackColor(void *, void *, void *);

#endif
