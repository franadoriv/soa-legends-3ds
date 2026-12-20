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
#include "ninja_native.h"

/* A slot written for real loses the mark of a model drawn natively (ninja_native.c). */
extern int port_nm_marks;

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
    if (port_nm_marks) port_nm_written(d, count * stride);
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
    if (port_nm_marks) port_nm_written(d, count * 16);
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
        if (port_nm_marks) { /* an addition reads the slot first */
            if ((flag & 0xFF00u) != 0) port_nm_read(d, 24);
            port_nm_written(d, 24);
        }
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

/* fn_802A49F4's strips (port/guest's caller in extern/ninja), whole in host code: SOAL_NINJA_STRIPS=1, on
 * by default on a 3DS only. Each vertex was three to four calls into the pipe for each of its seven stores
 * (some 4,000 cycles a strip on a New 3DS, most of the game thread's time in a field); here a strip is a
 * copy per vertex into the draw (port_gx_draw_open). The bytes are the guest loop's: the position and the
 * normal as the vertex holds them, then the texture coordinate's index, the vertex's number in the strip. */
int port_ninja_strips(void)
{
    static int strips = -1;
    if (strips < 0) {
        strips = port_setting_number("SOAL_NINJA_STRIPS", FAST_DEFAULT) != 0;
        if (strips) port_log("Ninja's strips written to the pipe whole by host code (SOAL_NINJA_STRIPS)");
    }
    return strips;
}

/* A word at any address (the draw's bytes are packed): one load or store on the console's ARM11. */
typedef uint32_t __attribute__((aligned(1), may_alias)) unaligned_word;

/* GXBegin's state, without its command (extern/sdk/dolphin/gx/GXGeometry.c, the game's code). */
void __GXBeginState(void);
void port_gx_vertex_kept(void);

/* drawTriStripsFixedNormal sets the UV array and culling for each strip. Keep the same draw boundaries
 * and indices (including the array's six-byte stride when there are extra halfwords). Copy the words
 * in guest order. The normal is common to the strip, not the one stored in the vertex. */
const uint8_t *port_fixed_strip(const uint8_t *p, const uint8_t *vertices, const uint8_t *normal,
                                uint32_t count, uint32_t skip)
{
    static int enabled = -1;
    const unaligned_word *n = (const unaligned_word *)normal;
    uint8_t *out;
    uint32_t i;

    if (enabled < 0) enabled = port_setting_number("SOAL_FIXED_STRIPS", FAST_DEFAULT) != 0;
    if (!enabled || !count) return NULL;
    port_sound_poll();
    /* Only culling and the UV array change between these strips. Mark the descriptor as current so
     * GXBegin skips its hardware flush strip (eight coincident vertices, lit on the CPU on the 3DS). */
    port_gx_vertex_kept();
    __GXBeginState();
    out = port_gx_draw_open(0x9F, count, count * 30);
    for (i = 0; i < count; i++, p += 2 * (3 + skip), out += 30) {
        const unaligned_word *v = (const unaligned_word *)(vertices + (int16_t)(p[0] << 8 | p[1]) * 28);
        unaligned_word *to = (unaligned_word *)out;
        to[0] = v[0], to[1] = v[1], to[2] = v[2];
        to[3] = n[0], to[4] = n[1], to[5] = n[2];
        to[6] = v[6];
        out[28] = (uint8_t)(i >> 8);
        out[29] = (uint8_t)i;
    }
    port_gx_draw_close();
    return p;
}

/* One strip of `count` vertices in `format` (a triangle strip): GXSetArray(GX_VA_TEX0, p + 2 bytes, 6),
 * GXBegin, the vertices. A vertex of the stream `p` is its index into `v` (24 bytes each: the position, then
 * the normal), the two halfwords the texture coordinate array gives, and `skip` more; returns the stream
 * after the strip. */
const uint8_t *port_ninja_strip(uint32_t format, uint32_t count, const uint8_t *p, const uint8_t *v, uint32_t skip)
{
    uint32_t base = (uint32_t)(uintptr_t)(p + 2) & ~0xC0000000u, i, step = 2 * (3 + skip);
    uint8_t array[12] = {0x08, 0xA4, (uint8_t)(base >> 24), (uint8_t)(base >> 16), (uint8_t)(base >> 8), (uint8_t)base,
                         0x08, 0xB4, 0, 0, 0, 6};
    const uint8_t *uv = p + 2; /* the texture coordinate array: `base`, 6 bytes a vertex */
    uint8_t *out, *refs;

    port_gx_write(array, sizeof array);
    __GXBeginState();
    out = port_gx_draw_open(0x98 | format, count, count * 26);
    refs = port_gx_draw_references(24, 4, 4, base, 6);

    for (i = 0; i < count; i++) {
        const unaligned_word *q = (const unaligned_word *)(v + (int16_t)(p[0] << 8 | p[1]) * 24);
        unaligned_word *to = (unaligned_word *)out;
        to[0] = q[0], to[1] = q[1], to[2] = q[2], to[3] = q[3], to[4] = q[4], to[5] = q[5];
        out[24] = (uint8_t)(i >> 8);
        out[25] = (uint8_t)i;
        out += 26;
        if (refs) { /* what the vertex's texture coordinate index (i) reads */
            *(unaligned_word *)refs = *(const unaligned_word *)uv;
            refs += 4;
            uv += 6;
        }
        p += step;
    }
    port_gx_draw_close();
    return p;
}

/* A vertex of a strip set: where its position and normal are (`record` names the slot), what its texture
 * coordinate's index reads (`uv`), and its number in the draw. A slot is `words` words: the position and the normal
 * (6), and the colour (7: fn_802A52C4's). */
static inline __attribute__((always_inline)) uint8_t *
strip_vertex(uint8_t *out, uint8_t **refs, const uint8_t *record, const uint8_t *uv, const uint8_t *v, uint32_t number,
             const unsigned words)
{
    const unaligned_word *q = (const unaligned_word *)(v + (int16_t)(record[0] << 8 | record[1]) * 4 * words);
    unaligned_word *to = (unaligned_word *)out;
    to[0] = q[0], to[1] = q[1], to[2] = q[2], to[3] = q[3], to[4] = q[4], to[5] = q[5];
    if (words == 7) to[6] = q[6];
    out[4 * words] = (uint8_t)(number >> 8);
    out[4 * words + 1] = (uint8_t)number;
    *(unaligned_word *)*refs = *(const unaligned_word *)uv;
    *refs += 4;
    return out + 4 * words + 2;
}

/* fn_802A49F4's whole set of `strips` strips (each a length, negative for one drawn with the other face
 * culled, then its vertices) as one strip: the strips joined by their last and first vertices repeated,
 * whose triangles have no area. With `flip`, the culling of a strip of negative length is the other face's,
 * so it starts at an odd place, where the console turns a strip's triangles the other way round; without,
 * both kinds are culled alike. Each vertex reads its texture coordinate where the console's strip would
 * (`base`, 6 bytes a vertex, from the strip's first). One draw instead of one a strip: each strip was a
 * GXSetArray, GXBegin's state and a draw of its own on both threads. The caller sets the culling of a
 * strip of positive length. Returns the stream after the set, or NULL, with nothing drawn, when the draw
 * cannot go straight to the drawing thread or is too long; then port_ninja_strip_result gives the vertices
 * of the strips, and 1 << 31 if the last strip's length was negative (a value, as guest code takes it: a
 * word it reads from memory would be the other way round). */
static uint32_t strip_set_result;

uint32_t port_ninja_strip_result(void)
{
    return strip_set_result;
}

/* A vertex of a strip set that names its texture coordinate by index (the array's stride 2 bytes from the
 * set's first coordinate, so that each vertex's index names exactly the halfwords the console's strip reads):
 * for a set that is not drawn straight (a display list being recorded), whose indices are read when the
 * list is called. */
static inline __attribute__((always_inline)) uint8_t *
strip_vertex_indexed(uint8_t *out, const uint8_t *record, const uint8_t *uv, const uint8_t *v, const uint8_t *first_uv,
                     const unsigned words)
{
    const unaligned_word *q = (const unaligned_word *)(v + (int16_t)(record[0] << 8 | record[1]) * 4 * words);
    unaligned_word *to = (unaligned_word *)out;
    uint32_t index = (uint32_t)(uv - first_uv) >> 1;
    to[0] = q[0], to[1] = q[1], to[2] = q[2], to[3] = q[3], to[4] = q[4], to[5] = q[5];
    if (words == 7) to[6] = q[6];
    out[4 * words] = (uint8_t)(index >> 8);
    out[4 * words + 1] = (uint8_t)index;
    return out + 4 * words + 2;
}

static int strip_sets_recorded = -1; /* SOAL_NINJA_SETS_RECORDED */

static inline __attribute__((always_inline)) const uint8_t *
strip_set(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v, uint32_t skip, int flip,
          const unsigned words)
{
    const uint32_t size = 4 * words + 2; /* a vertex of the draw */
    uint32_t step = 2 * (3 + skip), count = 0, vertices = 0, k, base, number = 0;
    const uint8_t *q = p, *last_record = NULL, *last_uv = NULL;
    uint8_t array[12] = {0x08, 0xA4, 0, 0, 0, 0, 0x08, 0xB4, 0, 0, 0, 6};
    uint8_t *out, *refs;
    int negative = 0;

    if (!strips) return NULL;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]);
        uint32_t odd;
        negative = length < 0;
        if (negative) length = -length;
        odd = flip && negative;
        if (k == 0) {
            count = odd;
        } else {
            count += 2;
            if ((count & 1) != odd) count++;
        }
        count += (uint32_t)length;
        vertices += (uint32_t)length;
        q += 2 + (uint32_t)length * step;
    }
    if (count > 0xFFFF) return NULL;

    base = (uint32_t)(uintptr_t)(p + 4) & ~0xC0000000u;
    array[2] = (uint8_t)(base >> 24), array[3] = (uint8_t)(base >> 16), array[4] = (uint8_t)(base >> 8);
    array[5] = (uint8_t)base;
    if (strip_sets_recorded < 0) strip_sets_recorded = port_setting_number("SOAL_NINJA_SETS_RECORDED", 1) != 0;
    if (!port_gx_native_ready_now()) {
        /* Not straight to the drawing thread (a display list being recorded): the set as one draw whose
         * texture coordinates are found by index when it is executed, the stream's halfwords counted from
         * its first coordinate. */
        if (!strip_sets_recorded || (uint32_t)(q - (p + 4)) / 2 > 0xFFFF) return NULL;
        array[11] = 2;
        port_gx_write(array, sizeof array);
        __GXBeginState();
        out = port_gx_draw_open(0x98 | format, count, count * size);
        q = p;
        for (k = 0; k < strips; k++) {
            int length = (int16_t)(q[0] << 8 | q[1]), i;
            const uint8_t *record = q + 2, *uv = q + 4;
            uint32_t odd = flip && length < 0;
            if (length < 0) length = -length;
            if (k == 0) {
                if (odd) out = strip_vertex_indexed(out, record, uv, v, p + 4, words), number++;
            } else {
                out = strip_vertex_indexed(out, last_record, last_uv, v, p + 4, words), number++;
                out = strip_vertex_indexed(out, record, uv, v, p + 4, words), number++;
                if ((number & 1) != odd) out = strip_vertex_indexed(out, record, uv, v, p + 4, words), number++;
            }
            for (i = 0; i < length; i++) {
                out = strip_vertex_indexed(out, record, uv, v, p + 4, words), number++;
                last_record = record, last_uv = uv;
                record += step;
                uv += 6;
            }
            q = record;
        }
        port_gx_draw_close();
        strip_set_result = vertices | (negative ? 1u << 31 : 0);
        return q;
    }
    port_gx_write(array, sizeof array);
    __GXBeginState();
    out = port_gx_draw_open(0x98 | format, count, count * size);
    refs = port_gx_draw_references(4 * words, 4, 4, base, 6);
    if (!refs) {
        port_gx_draw_cancel();
        return NULL;
    }

    q = p;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]), i;
        const uint8_t *record = q + 2, *uv = q + 4;
        uint32_t odd = flip && length < 0;
        if (length < 0) length = -length;
        if (k == 0) {
            if (odd) out = strip_vertex(out, &refs, record, uv, v, number++, words);
        } else {
            out = strip_vertex(out, &refs, last_record, last_uv, v, number++, words);
            out = strip_vertex(out, &refs, record, uv, v, number++, words);
            if ((number & 1) != odd) out = strip_vertex(out, &refs, record, uv, v, number++, words);
        }
        for (i = 0; i < length; i++) {
            out = strip_vertex(out, &refs, record, uv, v, number++, words);
            last_record = record, last_uv = uv;
            record += step;
            uv += 6;
        }
        q = record;
    }
    port_gx_draw_close();
    strip_set_result = vertices | (negative ? 1u << 31 : 0);
    return q;
}

const uint8_t *port_ninja_strip_set(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v,
                                    uint32_t skip, int flip)
{
    return strip_set(format, strips, p, v, skip, flip, 6);
}

/* fn_802A2F84's untextured strips when they are not drawn from a mesh: a slot is the position and the normal (24 bytes),
 * and so is the draw's vertex (the vertex descriptor and format fn_802A2F84 sets, nothing by index); a vertex of the
 * stream is its slot's number and `skip` halfwords. The strips from `p` that are drawn with one culling (all of them,
 * or with `flip` those of the first one's sign: the caller has set its culling) as one draw, joined as strip_set joins
 * them but each strip from an even place, so that every triangle has its vertices in the faithful order (a strip
 * turned round instead, as strip_set does, changed the depths' rounding of an overlay drawn on the same faces, on x86);
 * straight into the ring, into a display list being recorded or into the pipe (port_gx_draw_open picks the way). It
 * was two guest GX calls a vertex. Returns the stream after them, port_ninja_strip_count their number and
 * port_ninja_strip_result their vertices; NULL, with nothing drawn, for a draw too long. */
static uint32_t strip_run_count;

uint32_t port_ninja_strip_count(void)
{
    return strip_run_count;
}

static inline __attribute__((always_inline)) uint8_t *plain_vertex(uint8_t *out, const uint8_t *record, const uint8_t *v)
{
    const unaligned_word *q = (const unaligned_word *)(v + (int16_t)(record[0] << 8 | record[1]) * 24);
    unaligned_word *to = (unaligned_word *)out;
    to[0] = q[0], to[1] = q[1], to[2] = q[2], to[3] = q[3], to[4] = q[4], to[5] = q[5];
    return out + 24;
}

const uint8_t *port_ninja_strip_run(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v, uint32_t skip,
                                    int flip)
{
    const uint32_t step = 2 * (1 + skip);
    uint32_t count = 0, vertices = 0, k, n, number = 0;
    const uint8_t *q = p, *last = NULL;
    uint8_t *out;
    int first_negative = 0;

    for (k = 0; k < strips; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]);
        int negative = length < 0;
        if (negative) length = -length;
        if (k == 0) first_negative = negative;
        else if (flip && negative != first_negative) break;
        if (!length) return NULL;
        if (k) count += 2 + (count & 1); /* the join, then the strip from an even place */
        count += (uint32_t)length;
        vertices += (uint32_t)length;
        q += 2 + (uint32_t)length * step;
    }
    if (!k || count > 0xFFFF) return NULL;
    n = k;

    __GXBeginState();
    out = port_gx_draw_open(0x98 | format, count, count * 24);
    q = p;
    for (k = 0; k < n; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]), i;
        const uint8_t *record = q + 2;
        if (length < 0) length = -length;
        if (k) { /* last, first (, first): the strip from an even place */
            out = plain_vertex(out, last, v);
            out = plain_vertex(out, record, v);
            number += 2;
            if (number & 1) out = plain_vertex(out, record, v), number++;
        }
        for (i = 0; i < length; i++) {
            out = plain_vertex(out, record, v), number++;
            last = record;
            record += step;
        }
        q = record;
    }
    port_gx_draw_close();
    strip_run_count = n;
    strip_set_result = vertices;
    return q;
}

/* fn_802A52C4's strips, of the same stream: a slot is the position, the normal and the colour (28 bytes), and so is
 * the draw's vertex before its texture coordinate's index (the vertex descriptor and formats fn_802A52C4 sets). */
const uint8_t *port_ninja_strip_set_colour(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v,
                                           uint32_t skip, int flip)
{
    return strip_set(format, strips, p, v, skip, flip, 7);
}
