#ifndef GAME_BATTLE_B_STD_H
#define GAME_BATTLE_B_STD_H

#include "game/battle/b_command.h"

/* [V] 0x1C stride, self-link at +4, cacheId at +0x18, and next-entry
 * sentinel checked in 800091E0/800093C0/80009500. [I] Partial request view. */
typedef struct bStdResourceRequest {
    s32 resourceId; void *data; u8 fileName[0x10]; s32 cacheId;
} bStdResourceRequest;

s32 bStdDispatchCommandForAction(UnkTask *, s16, s16, s16, s16, bCommandEntry *);
s32 bStdIsActorEffectCommandAllowed(u32, UnkTask *);
void bStdSetCommandCategoryFilter(s16);
s32 bStdDispatchCommandEntries(UnkTask *, bCommandEntry *, s16, s16);
s32 bStdFindActionOrCommandEntry(bCommandEntry *, s16, s16, s16, s16, s8, bCommandEntry **);
s32 bStdCountActionCommandEntries(bCommandEntry *, s16, s16, s16, s16);
s32 bStdDispatchSetupCommand(u32, bCommandEntry *);
void bStdDispatchSetupEntry(bCommandEntry *);
s32 bStdPrepareActionResourceRequests(UnkTask *, bStdResourceRequest *, s16, s16);
void bStdCollectMissingActionResources(bStdResourceRequest *, s16, s16, bCommandEntry *);
s32 bStdQueueMissingResource(bStdResourceRequest *, s32, s32);
bCommandEntry *bStdReplaceSerializedEntries(bCommandEntry *, bCommandEntry *, void *);
void bStdReloadSharedEntriesFromAram(void);
void bStdLoadEntriesFromDirectory(char *, char *, bCommandEntry **);
void bStdFreeEntries(bCommandEntry *);
void bStdSetEntryLoadContext(u32, bCommandEntry *);

#endif
