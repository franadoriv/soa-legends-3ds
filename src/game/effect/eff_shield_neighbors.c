#include "game/effect/eff_shield_neighbors.h"

/* [V] The repeated loops in 800AE548-800AF770 compute the first and last
 * indices of a ring. Accumulation and index arithmetic wrap at 32 bits. */
static inline s32 ring_first(s32 ring)
{
    s32 first;
    s32 i;

    if (ring == 0) {
        return 0;
    }
    first = 1;
    for (i = 1; i < ring; i++) {
        first = (s32)((u32)first + (u32)(i * 6));
    }
    return first;
}

static inline s32 ring_last(s32 ring)
{
    s32 last;
    s32 i;

    if (ring == 0) {
        return 0;
    }
    last = 0;
    for (i = 1; i <= ring; i++) {
        last = (s32)((u32)last + (u32)(i * 6));
    }
    return last;
}

/* ORIGINAL_BUG: effShieldGetNodeNeighbors - negative indices leave ring zero and divide by zero in the sector test and neighbor projections. */
/* NON_MATCHING: effShieldGetNodeNeighbors - Two forms tried; inlined ring sums use chained temporaries instead of the original accumulator register, changing allocation and scheduling. */
void effShieldGetNodeNeighbors(s32 index, s32 neighbors[6])
{
    s32 remaining;
    s32 ring;
    s32 step;
    s32 offset;
    s32 circumference;
    s32 neighbor;

    if (index == 0) {
        neighbors[0] = 1;
        neighbors[1] = 2;
        neighbors[2] = 3;
        neighbors[3] = 4;
        neighbors[4] = 5;
        neighbors[5] = 6;
        return;
    }

    remaining = index;
    ring = 0;
    step = 6;
    while (remaining > 0) {
        remaining = (s32)((u32)remaining - (u32)step);
        ring++;
        step += 6;
    }

    offset = (s32)((u32)index - (u32)ring_first(ring));
    circumference = ring * 6;
    if ((s32)((u32)offset * 6U) % circumference != 0) {
        neighbors[0] = (s32)((u32)ring_first(ring - 1) +
            (u32)((s32)((u32)offset * (u32)((ring - 1) * 6)) / circumference));
        neighbor = neighbors[0];
        neighbors[1] = neighbor == ring_last(ring - 1) ?
            ring_first(ring - 1) : (s32)((u32)neighbor + 1U);
        neighbors[2] = index == ring_last(ring) ?
            ring_first(ring) : (s32)((u32)index + 1U);
        neighbors[3] = index == ring_first(ring) ?
            ring_last(ring) : (s32)((u32)index - 1U);
        neighbors[4] = (s32)((u32)ring_first(ring + 1) +
            (u32)((s32)((u32)offset * (u32)((ring + 1) * 6)) / circumference));
        neighbor = neighbors[4];
        neighbors[5] = neighbor == ring_last(ring + 1) ?
            ring_first(ring + 1) : (s32)((u32)neighbor + 1U);
    } else {
        neighbors[0] = (s32)((u32)ring_first(ring - 1) +
            (u32)((s32)((u32)offset * (u32)((ring - 1) * 6)) / circumference));
        neighbors[1] = index == ring_last(ring) ?
            ring_first(ring) : (s32)((u32)index + 1U);
        neighbors[2] = index == ring_first(ring) ?
            ring_last(ring) : (s32)((u32)index - 1U);
        neighbors[3] = (s32)((u32)ring_first(ring + 1) +
            (u32)((s32)((u32)offset * (u32)((ring + 1) * 6)) / circumference));
        neighbor = neighbors[3];
        neighbors[4] = neighbor == ring_last(ring + 1) ?
            ring_first(ring + 1) : (s32)((u32)neighbor + 1U);
        neighbor = neighbors[3];
        neighbors[5] = neighbor == ring_first(ring + 1) ?
            ring_last(ring + 1) : (s32)((u32)neighbor - 1U);
    }
}
