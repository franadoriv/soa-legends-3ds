#ifndef GAME_SYSTEM_MEM_TRACKED_H
#define GAME_SYSTEM_MEM_TRACKED_H

#include "game/memory.h"

/* [V] Offsets checked in the allocation, resize and free cores. The record
 * occupies the 0x20 bytes immediately before the returned buffer. */
typedef struct memAllocationHeader {
    void *payload;
    u32 sizeBytes;
    u32 unk8;
    u32 id;
    u32 category;
    struct memAllocationHeader *prev;
    struct memAllocationHeader *next;
    u8 unk1C;
    char tag[2];
    s8 usesFallbackHeap;
} memAllocationHeader;

void *memReallocTrackedBlock(memAllocationHeader **, void *, u32, s32);
void *memRealloc(void *, u32);
void *fn_801E150C(void *, u32);
void *fn_801E1584(void *, u32);
void memFreeTrackedBlock(memAllocationHeader **, void *);
BOOL idmemWasNewAllocation(void);
void *memAllocTrackedBlock(memAllocationHeader **, u32, u32, u32);
void *idmemFindOrAlloc(u32, s8, u32, u32);
void *memAllocStatic(u32);
void *memAllocField(u32);
void idmemFreeAll(void);
void fn_801E1D30(void);
void memFreeAllField(void);
void memSetAllocationCategory(u32, void *);
void memResetTracking(void);
void memInitTracking(void);

#endif
