#ifndef GAME_MODEL_MLD_MODEL_ROOTS_H
#define GAME_MODEL_MLD_MODEL_ROOTS_H

#include "game/model/mld_record_access.h"

struct mldRecordTextureList {
    void *entries;
    u32 count;
};

struct mldRecordModelBlock {
    char *modelData;
    u8 unk4[4];
    mldRecordTextureList textures;
};

typedef struct mldResource mldResource;

struct mldResource {
    u32 unk0;
    s16 referenceCount;
    u8 unk6[2];
    mldRecordDirectory *modelData;
    u8 fileNameBytes[0x20];
    void *nodeTemplate;
    void *stdEntries;
    mldResource *previous;
    mldResource *next;
};

void bResolveModelChunkRoots(mldResource *);

#endif
