#include "game/system/mem_tracked.h"
#include "game/system/mem_string.h"

/* [V] The reference reloads this selector after each store, including inside
 * the inline retry path; volatile preserves those accesses. Ownership is external. */
extern volatile s32 __OSCurrHeap;
extern s32 mainNinjaAndFallbackHeap;
extern u32 lbl_80347550;
extern void *OSResizeHeapBlock(s32, void *, u32);
extern void OSFreeToHeap(s32, void *);
extern void *OSAllocFromHeapClear(s32, u32);
extern void fn_802AC694(void *, const void *, u32);
extern char *strncpy(char *, const char *, u32);
extern void debugPrintf(const char *, ...);

/* [V] Owned diagnostic and tag contents checked against the assigned pools.
 * MWCC/linker alignment supplies the original inter-symbol and trailing padding. */
const char memReallocError[] = "memory reallocate error -1";
const char memFreeError[] = "memFree Error";
const char memFreeStaticSegmentError[] = "memFreeStatic Segment Error 0x%08X";
const char memFreeFieldSegmentError[] = "memFreeField Segment Error 0x%08X";
const char memFreeSegmentError[] = "memFree Segment Error 0x%08X";
const char idmemInvalidIdError[] = "IDmem Search error:0xffffffff";
const char idmemSizeChangeError[] = "IDmem change size:%d %c %d";

memAllocationHeader *memAllocationLists[4] = {0, 0, 0, 0};

/* [V] MWCC emits tentative small-data definitions in reverse order. */
u32 memStaticAllocationCounter;
u32 memAllocatedBytes;
u32 lbl_803476F8;
u32 lbl_803476F4;
void *memLastFreePointer;
s32 memAllocationHeapTagged;
s32 memUseFallbackHeap;
s32 lbl_803476E4;
u32 memAllocationBalance;

const char memAllocatedTag[] = "M_AMEM";
const char memReallocFreedTag[] = "R_AMEM";
const char memTagSeparator[] = "_AMEM";
const char memFreedTag[] = "D_AMEM";

static inline memAllocationHeader *memAllocWithHeapFallback(u32 total)
{
    memAllocationHeader *result = OSAllocFromHeapClear(__OSCurrHeap, total);
    if (result != 0) {
        return result;
    }
    if (memUseFallbackHeap == 1) {
        memUseFallbackHeap = 0;
        result = OSAllocFromHeapClear(__OSCurrHeap, total);
        memUseFallbackHeap = 1;
    } else {
        s32 heap = __OSCurrHeap;
        memUseFallbackHeap = 1;
        __OSCurrHeap = mainNinjaAndFallbackHeap;
        result = OSAllocFromHeapClear(__OSCurrHeap, total);
        if (memAllocationHeapTagged != 1) {
            result->usesFallbackHeap = 0;
            if (memUseFallbackHeap == 1) {
                result->usesFallbackHeap = 1;
                __OSCurrHeap = heap;
            }
        }
        memUseFallbackHeap = 0;
        memAllocationHeapTagged = 1;
    }
    return result;
}

/* NON_MATCHING: memReallocTrackedBlock - Nonvolatile register allocation remains different after a bounded permuter search and retry-block probes; all branches, calls and size-word conversions reviewed. */
void *memReallocTrackedBlock(memAllocationHeader **head, void *data, u32 size, s32 unusedMode)
{
    u32 rounded;
    s32 heap;
    memAllocationHeader *old;
    memAllocationHeader *record;
    s32 total;
    s32 savedHeap;
    s32 moved;

    if (data == 0) {
        return 0;
    }
    old = (memAllocationHeader *)((u8 *)data - 0x20);
    rounded = (size + 0x1F) & ~0x1F;
    if (rounded == old->sizeBytes) {
        return data;
    }
    memAllocatedBytes += rounded - old->sizeBytes;
    heap = __OSCurrHeap;
    if (old->usesFallbackHeap == 1) {
        __OSCurrHeap = mainNinjaAndFallbackHeap;
    }
    total = rounded + 0x20;
    record = OSResizeHeapBlock(__OSCurrHeap, old, total);
    if (record != 0) {
        __OSCurrHeap = heap;
        moved = 0;
    } else {
        __OSCurrHeap = heap;
        savedHeap = __OSCurrHeap;
        if (memUseFallbackHeap == 1) {
            __OSCurrHeap = mainNinjaAndFallbackHeap;
        }
        moved = 1;
        record = memAllocWithHeapFallback(total);
        strncpy((char *)record + 0x1D, memAllocatedTag, 3);
        if (memAllocationHeapTagged == 1) {
            memAllocationHeapTagged = 0;
        } else {
            record->usesFallbackHeap = 0;
            if (memUseFallbackHeap == 1) {
                record->usesFallbackHeap = 1;
                __OSCurrHeap = savedHeap;
            }
        }
    }
    if (old->prev != 0) {
        old->prev->next = record;
    } else {
        *head = record;
    }
    if (old->next != 0) {
        old->next->prev = record;
    }
    record->prev = old->prev;
    record->next = old->next;
    record->payload = (u8 *)record + 0x20;
    record->sizeBytes = rounded;
    record->category = old->category;
    if (moved == 0) {
        return record->payload;
    }
    size = old->sizeBytes;
    if (record->sizeBytes < size) {
        size = record->sizeBytes;
    }
    fn_802AC694(record->payload, old->payload, (size + 0x1F) >> 5);
    heap = __OSCurrHeap;
    if (old->usesFallbackHeap == 1) {
        __OSCurrHeap = mainNinjaAndFallbackHeap;
    }
    strncpy(old->tag, memReallocFreedTag, 2);
    OSFreeToHeap(__OSCurrHeap, old);
    __OSCurrHeap = heap;
    return record->payload;
}

#define FIND_SIZE(index, data, result) \
    do { \
        memAllocationHeader *entry = memAllocationLists[index]; \
        while (entry != 0) { \
            if (entry->payload == (data)) { \
                break; \
            } \
            entry = entry->next; \
        } \
        (result) = entry == 0 ? 0 : entry->sizeBytes; \
    } while (0)

void *memRealloc(void *data, u32 size)
{
    s32 category;
    u32 found;

    FIND_SIZE(2, data, found);
    if (found != 0) {
        category = 2;
    } else {
        FIND_SIZE(0, data, found);
        if (found != 0) {
            category = 0;
        } else {
            FIND_SIZE(1, data, found);
            if (found != 0) {
                category = 1;
            } else {
                category = -1;
            }
        }
    }
    if (category == -1) {
        debugPrintf(memReallocError);
    }
    return memReallocTrackedBlock(&memAllocationLists[category], data, size, 1);
}

void *fn_801E150C(void *data, u32 size)
{
    if (data != 0) {
        return memReallocTrackedBlock(&memAllocationLists[0], data, size, 0);
    } else {
        void *result;
        if (size == 0) {
            size = 0x20;
        }
        lbl_803476E4 = 1;
        result = memAllocTrackedBlock(&memAllocationLists[0], -1, 1, size);
        *(u32 *)((u8 *)result - 0x10) = 0;
        lbl_803476E4 = 0;
        return result;
    }
}

void *fn_801E1584(void *data, u32 size)
{
    if (data != 0) {
        return memReallocTrackedBlock(&memAllocationLists[0], data, size, 1);
    } else {
        void *result;
        if (size == 0) {
            size = 0x20;
        }
        lbl_803476E4 = 1;
        result = memAllocTrackedBlock(&memAllocationLists[0], -1, 1, size);
        *(u32 *)((u8 *)result - 0x10) = 0;
        lbl_803476E4 = 0;
        return result;
    }
}

#pragma dont_inline on
void memFreeTrackedBlock(memAllocationHeader **head, void *data)
{
    memAllocationHeader *record;
    s32 heap;

    memLastFreePointer = data;
    memAllocationBalance--;
    if (data == 0) {
        return;
    }
    record = (memAllocationHeader *)((u8 *)data - 0x20);
    if (memEqual(&record->tag[1], memTagSeparator, 1) != 1) {
        debugPrintf(memFreeError);
    }
    if (record->tag[0] == 'M' || record->tag[0] == 'R') {
        if (record->prev == 0) {
            *head = record->next;
            if (record->next != 0) {
                record->next->prev = 0;
            }
        } else {
            record->prev->next = record->next;
        }
        if (record->next != 0) {
            record->next->prev = record->prev;
        }
        memAllocatedBytes -= record->sizeBytes;
        heap = __OSCurrHeap;
        if (record->usesFallbackHeap == 1) {
            __OSCurrHeap = mainNinjaAndFallbackHeap;
        }
        strncpy(record->tag, memFreedTag, 2);
        OSFreeToHeap(__OSCurrHeap, record);
        __OSCurrHeap = heap;
    }
}

#pragma dont_inline reset

void memFreeStatic(void *data)
{
    if (data != 0) {
        if (*(u32 *)((u8 *)data - 0x10) != 2) {
            debugPrintf(memFreeStaticSegmentError, data);
        }
        memFreeTrackedBlock(&memAllocationLists[2], data);
        memStaticAllocationCounter--;
    }
}

void memFreeField(void *data)
{
    if (data != 0) {
        if (*(u32 *)((u8 *)data - 0x10) != 0) {
            debugPrintf(memFreeFieldSegmentError, data);
        }
        memFreeTrackedBlock(&memAllocationLists[0], data);
    }
}

void memFree(void *data)
{
    if (data != 0) {
        if (*(u32 *)((u8 *)data - 0x10) != 0) {
            debugPrintf(memFreeSegmentError, data);
        }
        memFreeTrackedBlock(&memAllocationLists[0], data);
    }
}

BOOL idmemWasNewAllocation(void)
{
    return lbl_80347550 == 0;
}

#pragma push
/* [V] Both unrollers must be limited to retain the reference's single
 * eight-word block loop; loop/declaration probes also fixed its register order. */
#pragma ppc_unroll_factor_limit 1
#pragma opt_unroll_loops off
void *memAllocTrackedBlock(memAllocationHeader **head, u32 id, u32 count, u32 size)
{
    memAllocationHeader *record;
    u32 total;
    s32 heap;

    memAllocationBalance++;
    if (count != 0) {
        size *= count;
    }
    size = (size + 0x1F) & ~0x1F;
    heap = __OSCurrHeap;
    if (memUseFallbackHeap == 1) {
        __OSCurrHeap = mainNinjaAndFallbackHeap;
    }
    total = size + 0x20;
    record = memAllocWithHeapFallback(total);
    record->id = id;
    strncpy(record->tag, memAllocatedTag, 2);
    record->payload = (u8 *)record + 0x20;
    if (count != 0) {
        u32 *dest = record->payload;
        u32 blocks = size >> 5;
        u32 blockIndex;
        for (blockIndex = 0; blockIndex < blocks; blockIndex++) {
            dest[0] = 0;
            dest[1] = 0;
            dest[2] = 0;
            dest[3] = 0;
            dest[4] = 0;
            dest[5] = 0;
            dest[6] = 0;
            dest[7] = 0;
            dest += 8;
        }
    }
    if (*head != 0) {
        (*head)->prev = record;
    }
    record->prev = 0;
    record->next = *head;
    *head = record;
    record->sizeBytes = size;
    memAllocatedBytes += size;
    if (memAllocationHeapTagged == 1) {
        memAllocationHeapTagged = 0;
    } else {
        record->usesFallbackHeap = 0;
        if (memUseFallbackHeap == 1) {
            record->usesFallbackHeap = 1;
            __OSCurrHeap = heap;
        }
    }
    return record->payload;
}
#pragma pop

void *memCallocField(s32 count, u32 size)
{
    void *result;
    if (size == 0) {
        size = 0x20;
    }
    result = memAllocTrackedBlock(&memAllocationLists[0], -1, count, size);
    *(u32 *)((u8 *)result - 0x10) = 0;
    return result;
}

void *fn_801E1A74(s32 count, u32 size)
{
    void *result;
    if (size == 0) {
        size = 0x20;
    }
    lbl_803476E4 = 1;
    result = memAllocTrackedBlock(&memAllocationLists[0], -1, count, size);
    *(u32 *)((u8 *)result - 0x10) = 0;
    lbl_803476E4 = 0;
    return result;
}

static inline memAllocationHeader *idmemFindRecord(memAllocationHeader *record, u32 id)
{
    if (id == 0xFFFFFFFF) {
        debugPrintf(idmemInvalidIdError);
    }
    if (record != 0) {
        do {
            if (id == record->id) {
                return record;
            }
            record = record->next;
        } while (record != 0);
    }
    return 0;
}

/* NON_MATCHING: idmemFindOrAlloc - ID search retains register and instruction-order differences after direct-loop, inline-helper and local-order probes; reuse, size-error and new-allocation paths reviewed. */
void *idmemFindOrAlloc(u32 group, s8 letter, u32 index, u32 size)
{
    u32 id;
    memAllocationHeader **head;
    memAllocationHeader *record;
    void *result;

    if (size == 0) {
        size = 0x20;
    }
    id = (group << 21) | (((letter - 'a') & 0x1F) << 16) | (u16)index;
    group = (u16)group;
    index = (u16)index;
    head = &memAllocationLists[1];
    record = idmemFindRecord(*head, id);
    if (record != 0) {
        u32 rounded = (size + 0x1F) & ~0x1F;
        result = record->payload;
        if (rounded != record->sizeBytes) {
            debugPrintf(idmemSizeChangeError, (u16)group, letter, (u16)index);
            result = 0;
        }
        lbl_80347550 = 1;
    } else {
        lbl_80347550 = 0;
        result = memAllocTrackedBlock(head, id, 0, size);
        *(u32 *)((u8 *)result - 0x10) = 1;
    }
    return result;
}

void *memAllocStatic(u32 size)
{
    void *result;
    if (size == 0) {
        size = 0x20;
    }
    result = memAllocTrackedBlock(&memAllocationLists[2], -1, 0, size);
    *(u32 *)((u8 *)result - 0x10) = 2;
    memStaticAllocationCounter++;
    return result;
}

void *memAllocField(u32 size)
{
    void *result;
    if (size == 0) {
        size = 0x20;
    }
    result = memAllocTrackedBlock(&memAllocationLists[0], -1, 0, size);
    *(u32 *)((u8 *)result - 0x10) = 0;
    return result;
}

void *fn_801E1C7C(u32 size)
{
    void *result;
    if (size == 0) {
        size = 0x20;
    }
    lbl_803476E4 = 1;
    result = memAllocTrackedBlock(&memAllocationLists[0], -1, 0, size);
    *(u32 *)((u8 *)result - 0x10) = 0;
    lbl_803476E4 = 0;
    return result;
}

void idmemFreeAll(void)
{
    memAllocationHeader *next;
    memAllocationHeader **head = &memAllocationLists[1];
    memAllocationHeader *record = *head;
    while (record != 0) {
        next = record->next;
        memFreeTrackedBlock(head, record->payload);
        record = next;
    }
    *head = 0;
}

static inline void memClearAllocationList(memAllocationHeader **head)
{
    memAllocationHeader *record = *head;
    while (record != 0) {
        memAllocationHeader *next = record->next;
        memFreeTrackedBlock(head, record->payload);
        record = next;
    }
    *head = 0;
}

void fn_801E1D30(void)
{
    memClearAllocationList(&memAllocationLists[0]);
}

void memFreeAllField(void)
{
    memClearAllocationList(&memAllocationLists[0]);
}

static inline void memUnlinkAllocationRecord(memAllocationHeader **head, memAllocationHeader *record)
{
    if (record->prev == 0) {
        *head = record->next;
        if (record->next != 0) {
            record->next->prev = 0;
        }
    } else {
        record->prev->next = record->next;
    }
    if (record->next != 0) {
        record->next->prev = record->prev;
    }
}

/* NON_MATCHING: memSetAllocationCategory - List-head address formation and register allocation differ after direct and inline unlink probes; all source/destination and missing-pointer paths reviewed. */
void memSetAllocationCategory(u32 category, void *data)
{
    u32 sourceCategory;
    for (sourceCategory = 0; sourceCategory < 3; sourceCategory++) {
        if (category != sourceCategory) {
            memAllocationHeader *record = memAllocationLists[sourceCategory];
            while (record != 0) {
                if (record->payload == data) {
                    if (sourceCategory == 2) {
                        memStaticAllocationCounter++;
                    }
                    memUnlinkAllocationRecord(&memAllocationLists[sourceCategory], record);
                    record->category = category;
                    if (memAllocationLists[category] != 0) {
                        memAllocationLists[category]->prev = record;
                    }
                    record->prev = 0;
                    record->next = memAllocationLists[category];
                    memAllocationLists[category] = record;
                    return;
                }
                record = record->next;
            }
        }
    }
}

void memResetTracking(void)
{
    memAllocationLists[0] = 0;
    lbl_803476F8 = 0;
    memAllocationLists[1] = 0;
    memAllocationLists[2] = 0;
    lbl_803476F4 = 0;
    memAllocatedBytes = 0;
}

void memInitTracking(void)
{
    memAllocationLists[0] = 0;
    lbl_803476F8 = 0;
    memAllocationLists[1] = 0;
    memAllocationLists[2] = 0;
    lbl_803476F4 = 0;
    memAllocatedBytes = 0;
    memStaticAllocationCounter = 0;
    memUseFallbackHeap = 0;
    memAllocationHeapTagged = 0;
    lbl_803476E4 = 0;
}
