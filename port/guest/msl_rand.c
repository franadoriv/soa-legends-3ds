/* The C library's random numbers as the console's library gives them (code for the game's memory).
 *
 * The host's rand has another generator, and the game calls rand in several hundred places: where
 * effects appear, how they move. With the console's generator and the console's state a run draws
 * the numbers the console draws.
 *
 * [V] From the binary: MSL_C's rand.c is linked at 0x8025ECC0 (the disassembly's
 * PowerPC_EABI_Support/MSL/MSL_C/MSL_Common/Src/rand.s): rand multiplies the state by 0x41C64E6D,
 * adds 0x3039, stores it and returns bits 16 to 30; srand stores its argument. The state is the
 * library's own variable, `next`, a word in .sdata at 0x803469A8 that the executable starts at 1; the
 * port loads that section where it belongs, so the variable is used in place. */
#define NEXT (*(unsigned int *)0x803469A8)

int rand(void)
{
    NEXT = NEXT * 1103515245u + 12345u;
    return (int)(NEXT >> 16 & 0x7FFF);
}

void srand(unsigned int seed)
{
    NEXT = seed;
}
