#ifndef GAME_BATTLE_B_MLD_ENTRY_H
#define GAME_BATTLE_B_MLD_ENTRY_H

#include "game/model/mld_model_roots.h"

typedef struct bMldIdLoadEntry {
    s32 resourceId;
    void *data;
    u32 sizeBytes, unkC;
} bMldIdLoadEntry;

typedef struct bMldNamedLoadEntry {
    char fileName[0x18];
    u32 sizeBytes;
    void *data;
} bMldNamedLoadEntry;

/* [V] The allocation/clear is 0x44 bytes and the original flag word is at 0x3C.
 * [I] The committed resource type remains the common prefix; 0x40 is uninterpreted. */
typedef struct bMldResourceRecord {
    mldResource base;
    u32 flags;
    u32 unk40;
} bMldResourceRecord;

extern mldResource *lbl_803473A0;

void bLoadMldEntryIfAbsent(void *, s32);

#endif
