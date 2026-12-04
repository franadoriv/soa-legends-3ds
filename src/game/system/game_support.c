/* UNIT_STATUS: Matching */
#include "game/system/game_support.h"

/* [V] Both callees multiply the first argument by 0xC to index heap
 * records; the handle is an integer, not a pointer. Only word zero of
 * the external eight-byte symbol is accessed here. */
extern s32 __OSCurrHeap;
extern void OSFreeToHeap(s32, void *);
extern void *OSAllocFromHeapClear(s32, u32);

void memFreeFromCurrentHeap(void *block)
{
    OSFreeToHeap(__OSCurrHeap, block);
}

void *memAllocClearFromCurrentHeap(u32 size)
{
    return OSAllocFromHeapClear(__OSCurrHeap, size);
}

/* [V] The entire reference body returns zero; no heap query is called. */
s32 sndUpdatePanTableStub(void)
{
    return 0;
}

BOOL sbIsValidEnemyShipDefinitionId(s32 definitionId)
{
    BOOL isValid = 0;
    if (definitionId >= 0 && definitionId < 0x2D) {
        isValid = 1;
    }
    return isValid;
}
