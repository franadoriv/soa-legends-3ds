#ifndef GAME_SYSTEM_MEM_STRING_H
#define GAME_SYSTEM_MEM_STRING_H

#include "types.h"

/* [V] Null is accepted; only ASCII uppercase bytes before the first zero change. */
void strToLowerInPlace(s8 *text);
/* [V] Swaps words forward in a do/while loop, using length / 4 rounded toward zero.
 * A zero quotient does not skip the loop. Both word loads precede either store. */
void memSwapWords(s32 *left, s32 *right, s32 length);
/* [V] Returns 1 for equal buffers (including length zero), otherwise 0. */
BOOL memEqual(const void *left, const void *right, u32 length);
/* [V] Copies forward, preserving overlap effects at the selected access width.
 * Equal pointer residues select byte/halfword prefixes totaling dest & 3, which
 * is subtracted from the unsigned length without a bounds check. */
void *memCopy(void *dest, const void *src, u32 length);
/* [V] Subtracts the original dest & 3, then advances to word alignment. For odd
 * addresses the prefix size differs from that subtraction; short lengths wrap. */
void *memZeroFill(void *dest, u32 length);
/* [V] Folds ASCII uppercase only; returns a signed-byte, wrapping difference. */
s32 strCompareIgnoreCase(const s8 *left, const s8 *right);

/* [V] The access/branch behavior above was checked against the complete reference
 * assembly. Copy/clear expose the final r3 value as the advanced destination;
 * [I] their original C return declarations are unknown. */

#endif
