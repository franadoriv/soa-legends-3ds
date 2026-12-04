#ifndef GAME_BATTLE_B_STD_ENTRY_LOADER_H
#define GAME_BATTLE_B_STD_ENTRY_LOADER_H

#include "types.h"

/* [V] Signed16 selectors, four-word copies and sixteen-byte stride checked
 * throughout80035918-80036520. [I] Partial serialized/runtime record views. */
typedef union bStdPayload { void *pointer; u32 offset; } bStdPayload;
typedef struct bStdEntry {
    s16 commandId, category; u32 loadContext, payloadSize; bStdPayload payload;
} bStdEntry;
typedef struct bStdFileHeader { u32 unk0, unk4, unk8, bodyReadSize; } bStdFileHeader;
typedef struct bStdPreloadContextView {
    u8 unk0[0x100]; bStdEntry *pendingStdFile; u8 unk104[4];
    bStdEntry *cachedEntries[12]; s32 cachedResourceIds[12];
} bStdPreloadContextView;
typedef char bStdEntrySizeCheck[sizeof(bStdEntry) == 16 ? 1 : -1];

void bStdReleaseEntryPayloads(bStdEntry *);
bStdEntry *bStdAppendSerializedEntries(bStdEntry *, bStdEntry *);
bStdEntry *bStdUnpackFileEntries(bStdEntry *);
void bStdLoadPreloadedEntries(char *, bStdEntry **);
void bStdLoadFileEntries(char *, bStdEntry **, u32);
s32 bStdAllocEffectCommandPayload(bStdEntry *);
s32 bStdAllocEntryPayload(bStdEntry *);
s16 bStdCountEntriesIncludingTerminator(bStdEntry *);
void fn_8003651C(void);

#endif
