#ifndef GAME_BATTLE_B_MLK_LOADER_H
#define GAME_BATTLE_B_MLK_LOADER_H

#include "game/battle/b_action_mlk_load.h"

/* [V] The block has a signed16 count and a variable tail of16-byte rows.
 * [I] The one-element tail expresses the observed target layout. */
struct bMlkEntry {
    u32 resourceId;
    void *data;
    u32 sizeBytes, unkC;
};

struct bMlkPackage {
    u32 unk0;
    s16 entryCount;
    u8 unk6[2];
    bMlkEntry entries[1];
};

typedef struct bResourceFileRequest {
    s32 fileId;
    bMlkPackage *fileData;
    char fileName[0x10];
    u32 resourceId;
} bResourceFileRequest;

typedef struct bMlkLoaderWork {
    u8 unk0[4];
    bResourceFileRequest *requests;
    void *loadRequest;
    char fileName[0x80];
    s16 requestIndex;
    u8 unk8E[6];
    UnkTask *actorTask;
    s16 actionKind, actionSubtype;
    bMlkPackage *currentPackage;
    s16 processedEntryCount;
    u8 unkA2[2];
    bMlkEntry *entryCursor;
    s8 processAllEntries;
    u8 unkA9[3];
} bMlkLoaderWork;

extern bResourceFileRequest *lbl_80347398;

void bLoadQueuedMlkTask(UnkTask *);
void bResetResourceRequests(void);

#endif
