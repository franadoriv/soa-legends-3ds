/* Random bytes for the promises of a match (naval_session.c) and the link's own (naval_link.c): the system's. */
#include <stdint.h>
#include <stdio.h>
#ifdef __3DS__
#include <3ds.h>
#endif

int naval_random(void *out, unsigned size);

/* 1 when the system gave them all. */
int naval_random(void *out, unsigned size)
{
#ifdef __3DS__
    static int open = -1;
    if (open < 0) open = R_SUCCEEDED(psInit());
    return open && R_SUCCEEDED(PS_GenerateRandomBytes(out, size));
#else
    FILE *file = fopen("/dev/urandom", "rb");
    int whole;
    if (!file) return 0;
    whole = fread(out, 1, size, file) == size;
    fclose(file);
    return whole;
#endif
}
