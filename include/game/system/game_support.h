#ifndef GAME_SYSTEM_GAME_SUPPORT_H
#define GAME_SYSTEM_GAME_SUPPORT_H

#include "types.h"

/* [V] Heap wrappers forward r3 as the second low-level API argument,
 * with the shared handle in r3. Checked against both call instructions.
 * [I] Pointer/size types and the unused free return describe caller use. */
void memFreeFromCurrentHeap(void *block);
void *memAllocClearFromCurrentHeap(u32 size);
s32 sndUpdatePanTableStub(void);
BOOL sbIsValidEnemyShipDefinitionId(s32 definitionId);

#endif
