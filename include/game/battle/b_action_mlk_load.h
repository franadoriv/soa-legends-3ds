#ifndef GAME_BATTLE_B_ACTION_MLK_LOAD_H
#define GAME_BATTLE_B_ACTION_MLK_LOAD_H

#include "game/task.h"

typedef struct bMlkPackage bMlkPackage;
typedef struct bMlkEntry bMlkEntry;

/* [V] Access widths and offsets checked throughout 8006BEFC-8006C124.
 * [I] Padding represents uninterpreted storage, not historical fields. */
typedef struct bActionMlkLoadWork {
    u8 unk0[8];
    void *loadRequest;
    u8 unkC[0x80];
    s16 fileIndex;
    u8 unk8E[6];
    UnkTask *actorTask;
    s16 actionKind, actionSubtype;
    bMlkPackage *currentPackage;
    s16 processedEntryCount;
    u8 unkA2[2];
    bMlkEntry *entryCursor;
} bActionMlkLoadWork;

typedef struct bMlkLoaderControlView {
    u8 unk0[0x68];
    UnkTask *loaderTask;
    u32 flags;
    u8 unk70[0x160];
} bMlkLoaderControlView;

extern bMlkLoaderControlView lbl_8030A10C;
extern const char bActionMlkNumberedPathFormat[];
extern const char bActionMlkPathFormat[];

void bLoadActionMlkSeriesTask(UnkTask *);

#endif
