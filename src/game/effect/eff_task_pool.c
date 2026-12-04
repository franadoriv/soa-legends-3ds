/* UNIT_STATUS: Matching */
#include "game/effect/eff_task_pool.h"

extern char lbl_802B0F0C[];
extern void debugPrintf(const char *, ...);

/* [V] The pool header is two words; the entry pointers follow it in the same
 * allocation (size count*4+8, first word set to header+8). */
/* ORIGINAL_BUG: effAllocTaskPool - a count of zero or less skips the allocation and returns the never-assigned pool pointer (r31 residue). */
EffectPool *effAllocTaskPool(s32 count)
{
    EffectPool *pool;
    if (count > 0) {
        pool = memCallocField(1, count * 4 + 8);
        if (pool == 0) debugPrintf(lbl_802B0F0C);
        pool->tasks = (EffectTask **)(pool + 1);
    }
    return pool;
}
