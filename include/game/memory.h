#ifndef GAME_MEMORY_H
#define GAME_MEMORY_H

#include "types.h"

/* [V] r3/r4 passed to the common allocation core in these wrappers;
 * zero sizes become 0x20. Pointer results checked in task/file callers.
 * [I] The first parameter's category/selection semantics remain unresolved.
 * Evidence: docs/engine.md and wrapper instruction inspection, 2026-10-28. */
void *memCallocField(s32 unk0, u32 unk1);
void *fn_801E1A74(s32 unk0, u32 unk1);
void *fn_801E1C7C(u32 unk0);
/* [V] Pointer in r3, null checks and category word at pointer - 0x10.
 * Real names are present in symbols.txt; void return is [I]. */
void memFreeStatic(void *unk0);
void memFreeField(void *unk0);
void memFree(void *unk0);

#endif
