/* Ninja's vertex transforms (port/guest/ninja_asm.c) in host code, for a system where the faithful ones
 * cost too much: on a New 3DS they took some 1,500 ARM instructions a vertex (docs/port.md, "Live on a
 * New 3DS"), most of it each load and store swapped one byte at a time, each fused multiply-add done in
 * software and each store's check of a subnormal. Here a word is swapped at once and the multiply-adds are
 * a product and a sum, each rounded: the results can differ from the console's in the last bit, which
 * moves a vertex by far less than a pixel. The order of the loads and stores is the guest routines',
 * so a transform in place reads what they read.
 *
 * SOAL_NINJA_FAST=1 asks for it; it is on by default on a 3DS only. The faithful build stays faithful. */
#include <stdint.h>
#include <string.h>

#include "port_host.h"

#ifdef __3DS__
#define FAST_DEFAULT 1
#else
#define FAST_DEFAULT 0
#endif

int port_ninja_fast(void)
{
    static int fast = -1;
    if (fast < 0) {
        fast = port_setting_number("SOAL_NINJA_FAST", FAST_DEFAULT) != 0;
        if (fast) port_log("Ninja's vertex transforms in host code, rounded as products and sums (SOAL_NINJA_FAST)");
    }
    return fast;
}

static inline uint32_t load_word(const uint8_t *p)
{
    uint32_t word;
    memcpy(&word, p, 4);
    return __builtin_bswap32(word);
}

static inline float load_float(const uint8_t *p)
{
    uint32_t word = load_word(p);
    float value;
    memcpy(&value, &word, 4);
    return value;
}

static inline void store_word(uint8_t *p, uint32_t word)
{
    word = __builtin_bswap32(word);
    memcpy(p, &word, 4);
}

/* psq_st with GQR0: a subnormal is stored as a zero of its sign (ninja_store_ps_float). */
static inline void store_float(uint8_t *p, float value)
{
    uint32_t word;
    memcpy(&word, &value, 4);
    if ((word & 0x7F800000u) == 0) word &= 0x80000000u;
    store_word(p, word);
}

static void load_matrix(float m[12], const uint8_t *matrix)
{
    int i;
    for (i = 0; i < 12; i++) m[i] = load_float(matrix + 4 * i);
}

static inline float position(const float *m, float x, float y, float z)
{
    return (m[0] * x + m[2] * z) + (m[1] * y + m[3]);
}

static inline float normal(const float *m, float x, float y, float z)
{
    return (m[0] * x + m[1] * y) + m[2] * z;
}

/* fn_802A21C4, fn_802A5B48, fn_802A5D20: position and normal, 24 bytes, or 28 with a word copied. */
void port_ninja_pairs(uint32_t count, uint8_t *d, const uint8_t *s, uint32_t stride, const uint8_t *matrix)
{
    float m[12];
    load_matrix(m, matrix);
    do { /* a count of 0 is 2^32, as the console's loop counter */
        float x = load_float(s), y = load_float(s + 4), z = load_float(s + 8);
        float px = position(m, x, y, z);
        float nx = load_float(s + 12), ny = load_float(s + 16);
        float py = position(m + 4, x, y, z), pz = position(m + 8, x, y, z);
        float nz;
        store_float(d, px);
        store_float(d + 4, py);
        store_float(d + 8, pz);
        nz = load_float(s + 20);
        store_float(d + 12, normal(m, nx, ny, nz));
        store_float(d + 16, normal(m + 4, nx, ny, nz));
        if (stride == 28) store_word(d + 24, load_word(s + 24));
        store_float(d + 20, normal(m + 8, nx, ny, nz));
        d += stride;
        s += stride;
    } while (--count != 0);
}

/* fn_802A5A58, fn_802A5AD0: position and a word, 16 bytes. */
void port_ninja_words(uint32_t count, uint8_t *d, const uint8_t *s, const uint8_t *matrix)
{
    float m[12];
    load_matrix(m, matrix);
    do {
        float x = load_float(s), y = load_float(s + 4), z = load_float(s + 8);
        float px = position(m, x, y, z), py = position(m + 4, x, y, z), pz = position(m + 8, x, y, z);
        store_float(d, px);
        store_float(d + 4, py);
        store_float(d + 8, pz);
        store_word(d + 12, load_word(s + 12));
        d += 16;
        s += 16;
    } while (--count != 0);
}

/* fn_802A5F2C: weighted 28-byte records into the 24-byte slots their tags name, stored or added (flag
 * bits 8 to 15). As the guest routine: the added normal is the transformed normal times the weight plus
 * itself, not the old one. */
void port_ninja_weighted(uint32_t count, uint8_t *dst, const uint8_t *s, uint32_t flag, const uint8_t *matrix,
                         float scale)
{
    float m[12];
    load_matrix(m, matrix);
    do {
        float x = load_float(s), y = load_float(s + 4), z = load_float(s + 8);
        float px = position(m, x, y, z);
        float nx = load_float(s + 12), ny = load_float(s + 16);
        float py = position(m + 4, x, y, z), pz = position(m + 8, x, y, z);
        float nz = load_float(s + 20);
        uint32_t tag = load_word(s + 24);
        float weight = (float)(tag >> 16) * scale;
        float dx = normal(m, nx, ny, nz), dy = normal(m + 4, nx, ny, nz), dz = normal(m + 8, nx, ny, nz);
        uint8_t *d = dst + (tag & 0xFFFFu) * 24u;
        s += 28;
        if ((flag & 0xFF00u) == 0) {
            store_float(d, weight * px);
            store_float(d + 4, weight * py);
            store_float(d + 8, weight * pz);
            store_float(d + 12, weight * dx);
            store_float(d + 16, weight * dy);
            store_float(d + 20, weight * dz);
        } else {
            float outx = px * weight + load_float(d);
            float outy = py * weight + load_float(d + 4);
            float outz = pz * weight + load_float(d + 8);
            store_float(d, outx);
            store_float(d + 4, outy);
            store_float(d + 8, outz);
            store_float(d + 12, dx * weight + dx);
            store_float(d + 16, dy * weight + dy);
            store_float(d + 20, dz * weight + dz);
        }
    } while (--count != 0);
}
