#ifndef GAME_TASK_H
#define GAME_TASK_H

#include "types.h"

/* [V] GEAE8P offsets: taskCreateAfterParentWithWork/802268E8 stores and taskUpdateAll
 * traversal; fldCreateObjectTask uses +0x24/+0x40. See docs/engine.md.
 * [I] C types describe observed accesses, not recovered source declarations.
 * This layout assumes the matching target's four-byte pointers. */
typedef struct UnkTask UnkTask;
typedef void (*UnkTaskCallback)(UnkTask *);
struct UnkTask {
    UnkTaskCallback unk0; /* [V] +0x00 callback, invoked at 802265BC. */
    UnkTask *unk4;        /* [V] +0x04 next link. */
    UnkTask *unk8;        /* [V] +0x08 parent link. */
    u8 unkC[4];          /* [I] +0x0C uninterpreted bytes. */
    u32 unk10;           /* [V] +0x10 inline work size, factory stores r5. */
    s32 unk14;           /* [V] +0x14 inherited word, signed scheduler comparison. */
    u8 unk18;            /* [V] +0x18 flags, byte stores/tests. */
    u8 unk19[2];         /* [I] +0x19 uninterpreted bytes. */
    u8 unk1B;            /* [V] +0x1B parent byte plus one. */
    u8 unk1C[4];         /* [I] +0x1C uninterpreted bytes. */
    f32 unk20;           /* [V] +0x20 ordered-work comparison key. */
    void *unk24;         /* [V] +0x24 work pointer, fldCreateObjectTask. */
    u8 unk28[0x18];      /* [I] +0x28 remaining header, not fully decoded. */
};

/* [V] Argument registers and return use checked in these functions and callers.
 * [I] void return declarations omit unused return-register contents. */
void taskInitCompactRootList(void);
void taskCreateRootList(UnkTaskCallback *unk0);
void taskUpdateAll(void);
UnkTask *taskCreateAfterParentWithWork(UnkTask *unk0, UnkTaskCallback unk1, u32 unk2);
UnkTask *taskCreateAfterCurrent(UnkTask *unk0, UnkTaskCallback unk1);

#endif
