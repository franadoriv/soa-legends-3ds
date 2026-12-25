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
 * whose triangles have no area, each from an even place, so that every triangle has its vertices in the
 * console's order. The strips of one culling, which the caller sets: all of them, or those that `which` says
 * (port_ninja_strip_groups). Each vertex reads its texture coordinate where the console's strip would (`base`,
 * 6 bytes a vertex, from the set's first). One draw instead of one a strip: each strip was a GXSetArray,
 * GXBegin's state and a draw of its own on both threads. Returns the stream after the strips, or NULL, with
 * nothing drawn, when the draw cannot go straight to the drawing thread or is too long;
 * port_ninja_strip_result then gives the vertices drawn (a value, as guest code takes it: a word it reads
 * from memory would be the other way round). */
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

/* What the callers draw at once when the strips of positive and of negative length are culled differently (fn_802A49F4,
 * fn_802A52C4 and fn_802A2F84): the strips from `p` of one sign (STRIPS_POSITIVE or STRIPS_NEGATIVE), then those of the
 * other, when the triangles may come in any order (port_gx_any_order, GXGeometry.c); else those up to the first of the
 * other sign (STRIPS_RUN), again and again. `kind` is 0 for strips without a texture, 1 with one, 2 with a colour a vertex
 * too, `skip` the halfwords more of a vertex in the stream. The groups two bits each, the first strip's the lowest, and
 * bit 4 the last strip's sign (port/include/port_ninja_strips.h draws them).
 *
 * Both in one draw, those of the other sign turned round by starting them at an odd place, gives their triangles' vertices
 * another order than the console's, and so their depths another rounding: a second pass over the same faces, drawn another
 * way (the shine of the battles' metal enemies), failed the depth test here and there, and left dots all over them. */
enum { STRIPS_ALL, STRIPS_POSITIVE, STRIPS_NEGATIVE, STRIPS_RUN };

int port_gx_any_order(uint32_t kind);

uint32_t port_ninja_strip_groups(const uint8_t *p, uint32_t strips, uint32_t kind, uint32_t skip)
{
    const uint32_t words = (kind ? 3 : 1) + skip;
    const uint32_t first = p[0] >> 7 ? STRIPS_NEGATIVE : STRIPS_POSITIVE;
    uint32_t k, seen = 0, last = 0, count = 0;

    for (k = 0; k < strips; k++) {
        int length = (int16_t)(p[0] << 8 | p[1]);
        last = length < 0 ? STRIPS_NEGATIVE : STRIPS_POSITIVE;
        seen |= last;
        if (length < 0) length = -length;
        count += (uint32_t)length + 3;
        p += 2 + 2 * (uint32_t)length * words;
    }
    last = last == STRIPS_NEGATIVE ? 16 : 0;
    if (seen != (STRIPS_POSITIVE | STRIPS_NEGATIVE)) return seen | last;
    return last | (count <= 0xFFFF && port_gx_any_order(kind) ? first | (first ^ 3) << 2 : STRIPS_RUN);
}

static inline int strip_left_out(int length, uint32_t which)
{
    return which && (length < 0) != (which == STRIPS_NEGATIVE);
}

static uint32_t strip_run_count;

/* The strips the last port_ninja_strip_set, _colour or port_ninja_strip_run went through. */
uint32_t port_ninja_strip_count(void)
{
    return strip_run_count;
}

/* The strips of a run at `p`, and in `which` their sign. */
static uint32_t strip_run_of(const uint8_t *p, uint32_t strips, uint32_t words, uint32_t *which)
{
    uint32_t k;
    *which = p[0] >> 7 ? STRIPS_NEGATIVE : STRIPS_POSITIVE;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)(p[0] << 8 | p[1]);
        if (strip_left_out(length, *which)) break;
        p += 2 + 2 * (uint32_t)(length < 0 ? -length : length) * words;
    }
    return k;
}

static inline __attribute__((always_inline)) const uint8_t *
strip_set(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v, uint32_t skip, uint32_t which,
          const unsigned words)
{
    const uint32_t size = 4 * words + 2; /* a vertex of the draw */
    uint32_t step = 2 * (3 + skip), count = 0, vertices = 0, k, base, number = 0;
    const uint8_t *q = p, *last_record = NULL, *last_uv = NULL;
    uint8_t array[12] = {0x08, 0xA4, 0, 0, 0, 0, 0x08, 0xB4, 0, 0, 0, 6};
    uint8_t *out, *refs;

    if (!strips) return NULL;
    if (which == STRIPS_RUN) strips = strip_run_of(p, strips, step / 2, &which);
    for (k = 0; k < strips; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]);
        int out_of = strip_left_out(length, which);
        if (length < 0) length = -length;
        q += 2 + (uint32_t)length * step;
        if (out_of) continue;
        if (count) count += 2 + (count & 1); /* the join, then the strip from an even place */
        count += (uint32_t)length;
        vertices += (uint32_t)length;
    }
    strip_run_count = strips;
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
            int out_of = strip_left_out(length, which);
            if (length < 0) length = -length;
            if (out_of) {
                q = record + (uint32_t)length * step;
                continue;
            }
            if (number) {
                out = strip_vertex_indexed(out, last_record, last_uv, v, p + 4, words), number++;
                out = strip_vertex_indexed(out, record, uv, v, p + 4, words), number++;
                if (number & 1) out = strip_vertex_indexed(out, record, uv, v, p + 4, words), number++;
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
        strip_set_result = vertices;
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
        int out_of = strip_left_out(length, which);
        if (length < 0) length = -length;
        if (out_of) {
            q = record + (uint32_t)length * step;
            continue;
        }
        if (number) {
            out = strip_vertex(out, &refs, last_record, last_uv, v, number++, words);
            out = strip_vertex(out, &refs, record, uv, v, number++, words);
            if (number & 1) out = strip_vertex(out, &refs, record, uv, v, number++, words);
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
    strip_set_result = vertices;
    return q;
}

const uint8_t *port_ninja_strip_set(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v,
                                    uint32_t skip, uint32_t which)
{
    return strip_set(format, strips, p, v, skip, which, 6);
}

/* fn_802A2F84's untextured strips when they are not drawn from a mesh: a slot is the position and the normal (24 bytes),
 * and so is the draw's vertex (the vertex descriptor and format fn_802A2F84 sets, nothing by index); a vertex of the
 * stream is its slot's number and `skip` halfwords. The strips from `p` that `which` says, whose culling the caller has
 * set, as one draw, joined as strip_set joins them; straight into the ring, into a display list being recorded or into
 * the pipe (port_gx_draw_open picks the way). It was two guest GX calls a vertex. Returns the stream after them,
 * port_ninja_strip_count the strips gone through and port_ninja_strip_result the vertices drawn; NULL, with nothing drawn,
 * for a draw too long. */

static inline __attribute__((always_inline)) uint8_t *plain_vertex(uint8_t *out, const uint8_t *record, const uint8_t *v)
{
    const unaligned_word *q = (const unaligned_word *)(v + (int16_t)(record[0] << 8 | record[1]) * 24);
    unaligned_word *to = (unaligned_word *)out;
    to[0] = q[0], to[1] = q[1], to[2] = q[2], to[3] = q[3], to[4] = q[4], to[5] = q[5];
    return out + 24;
}

const uint8_t *port_ninja_strip_run(uint32_t format, uint32_t strips, const uint8_t *p, const uint8_t *v, uint32_t skip,
                                    uint32_t which)
{
    const uint32_t step = 2 * (1 + skip);
    uint32_t count = 0, vertices = 0, k, n, number = 0;
    const uint8_t *q = p, *last = NULL;
    uint8_t *out;

    if (!strips) return NULL;
    n = which == STRIPS_RUN ? strip_run_of(p, strips, step / 2, &which) : strips;
    for (k = 0; k < n; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]);
        int out_of = strip_left_out(length, which);
        if (length < 0) length = -length;
        if (!length) return NULL;
        q += 2 + (uint32_t)length * step;
        if (out_of) continue;
        if (count) count += 2 + (count & 1); /* the join, then the strip from an even place */
        count += (uint32_t)length;
        vertices += (uint32_t)length;
    }
    if (count > 0xFFFF) return NULL;

    __GXBeginState();
    out = port_gx_draw_open(0x98 | format, count, count * 24);
    q = p;
    for (k = 0; k < n; k++) {
        int length = (int16_t)(q[0] << 8 | q[1]), i;
        const uint8_t *record = q + 2;
        int out_of = strip_left_out(length, which);
        if (length < 0) length = -length;
        if (out_of) {
            q = record + (uint32_t)length * step;
            continue;
        }
        if (number) { /* last, first (, first): the strip from an even place */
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
                                           uint32_t skip, uint32_t which)
{
    return strip_set(format, strips, p, v, skip, which, 7);
}

/* -- models drawn as one (SOAL_NINJA_JOIN, on by default on a 3DS only) ---------------------------------
 *
 * The change to a battle (src/game/battle/battle_transition.c) breaks a copy of the screen into up to 1,536 pieces, each
 * a model of its own of three or four vertices: ten thousand instructions a piece on the game's thread, nearly all of
 * them GX calls that set again what the piece before had set, and a draw a piece on the drawing thread. A game frame took
 * over a tenth of a second on a New 3DS, and the sound, delivered between draws, ran dry in every one. The pieces differ
 * only in their matrix and vertices. So between port_nj_join_begin and the flush at the end, fn_80287C14 asks
 * port_nj_join for each model: the first goes through Ninja's code, which sets its texture, material and lights, but its
 * strips are kept here instead of drawn (fn_802A49F4); the models after it whose lists say the same up to the strips are
 * only transformed and kept; the flush (fn_802A49F4's file, port_nj_join_flush) draws them all as one strip, in their
 * order, joined as strip_set joins a chunk's strips. A model that is not so is drawn as always, after those kept.
 *
 * With `screen` the models show a copy of the whole screen, which on a picture wider than the console's holds the wider
 * picture: they are stretched across about the middle column, and their texture coordinates with them, so that the copy
 * shows at its own scale from edge to edge. */
enum { JOIN_SLOTS = 1024, JOIN_VERTICES = 2048, JOIN_STRIPS = 512, JOIN_MODELS = 512, JOIN_HEAD = 64 };
enum { JOIN_NONE, JOIN_FIRST, JOIN_SET }; /* the GX state of the models kept: unknown, being set by the first, set */
enum { JOIN_ALONE, JOIN_KEPT, JOIN_FLUSH, JOIN_START }; /* port_nj_join's answers */

static int joining, join_state, join_allowed = -1;
static uint32_t join_slots, join_vertices, join_strips, join_models;
static uint32_t join_head_bytes, join_type, join_unit;
static float join_wide;
static uint8_t join_head[JOIN_HEAD];
static uint8_t join_slot[JOIN_SLOTS * 24] __attribute__((aligned(32))); /* positions and normals, as Ninja's slots */
static struct { uint16_t slot; int16_t s, t; } join_vertex[JOIN_VERTICES];
static int16_t join_strip[JOIN_STRIPS]; /* their lengths, negative as in the lists */
static struct { const uint8_t *strips; uint32_t slot, first, count; } join_model[JOIN_MODELS];
static struct { uint32_t since, models, draws, alone; } join_counts;

int port_hud_shift(int percent); /* gfx_fifo.c: what the picture shows more on each side, in the console's pixels */

static inline uint32_t half(const uint8_t *p) { return (uint32_t)(p[0] << 8 | p[1]); }

void port_nj_join_begin(int screen)
{
    if (join_allowed < 0) {
        join_allowed = port_setting_number("SOAL_NINJA_JOIN", FAST_DEFAULT) != 0 && port_ninja_strips();
        if (join_allowed) port_log("Ninja's models of one material drawn as one in the change to a battle (SOAL_NINJA_JOIN)");
    }
    joining = join_allowed;
    join_state = JOIN_NONE;
    join_slots = join_vertices = join_strips = join_models = 0;
    join_wide = screen ? 1.0f + (float)port_hud_shift(100) / 320.0f : 1.0f;
}

/* The bytes of a poly list before its strips' size when it is colours, blends and one texture without a palette, then a
 * textured strip chunk: what sets the model's GX state. 0 for any other. */
static uint32_t join_head_of(const uint8_t *p)
{
    uint32_t at = 0;
    while (at < JOIN_HEAD - 8) {
        uint32_t c = half(p + at), kind = c & 0xFF;
        if (kind == 0 || kind == 1) {
            at += 2;
        } else if (kind < 8) {
            return 0;
        } else if (kind < 0x10) {
            at += 4;
            if (half(p + at) & 0x18) return 0;
        } else if (kind < 0x40) {
            at += 4 + 2 * half(p + at + 2);
        } else {
            return kind == 0x41 || kind == 0x42 ? at + 2 : 0;
        }
    }
    return 0;
}

/* fn_80287C14's model, `matrix` Ninja's: JOIN_KEPT, nothing left to do; JOIN_START, kept too, but the caller goes on as
 * always so that its GX state is set (fn_802A49F4 asks port_nj_join_first and draws nothing); JOIN_FLUSH, draw those kept
 * and ask again; JOIN_ALONE, draw it as always. `passes` is lbl_80346A50: 4 walks a list twice. */
int port_nj_join(const uint8_t *vlist, const uint8_t *plist, const uint8_t *matrix, uint32_t passes)
{
    uint32_t word, count, first, head, strips, vertices = 0, i, k, end;
    const uint8_t *p, *v;
    float m[12];
    int same;

    if (!joining) return JOIN_ALONE;
    port_sound_poll();
    if (passes == 4 || !vlist || !plist || !port_gx_native_ready_now()) goto alone;
    word = load_word(vlist);
    count = load_word(vlist + 4);
    first = count & 0xFFFF;
    count >>= 16;
    if ((word & 0xFF) != 0x29 || !count || count > JOIN_SLOTS || (load_word(vlist + 4 + 4 * (word >> 16)) & 0xFF) != 0xFF)
        goto alone;
    same = join_state == JOIN_SET && (word & 0xFFFF) == join_type && !memcmp(plist, join_head, join_head_bytes);
    head = same ? join_head_bytes : join_head_of(plist);
    if (!head) goto alone;
    strips = half(plist + head + 2);
    if (!strips || strips > JOIN_STRIPS) goto alone; /* or with halfwords of its own a vertex (the two high bits) */
    p = plist + head + 4;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)half(p);
        if (length < 0) length = -length;
        p += 2;
        vertices += (uint32_t)length;
        if (!length || vertices > JOIN_VERTICES) goto alone;
        for (i = 0; i < (uint32_t)length; i++, p += 6) {
            if (half(p) - first >= count) goto alone;
        }
    }
    for (p = plist + head + 2 + 2 * half(plist + head), end = 0; half(p) == 0 && end < 8; end++) p += 2;
    if (half(p) != 0xFF) goto alone;
    if (join_models && !same) {
        join_state = JOIN_NONE;
        return JOIN_FLUSH;
    }
    if (join_slots + count > JOIN_SLOTS || join_vertices + vertices > JOIN_VERTICES || join_strips + strips > JOIN_STRIPS ||
        join_models == JOIN_MODELS)
        return JOIN_FLUSH;

    if (!same) {
        memcpy(join_head, plist, head);
        join_head_bytes = head;
        join_type = word & 0xFFFF;
        join_unit = (half(plist + head - 2) & 0xFF) == 0x41 ? 4 : 1; /* a coordinate's unit in 1/1024 */
        join_state = JOIN_FIRST;
    }
    join_model[join_models].strips = plist + head + 4;
    join_model[join_models].slot = join_slots;
    join_model[join_models].first = first;
    join_model[join_models++].count = strips;
    p = plist + head + 4;
    for (k = 0; k < strips; k++) {
        int length = (int16_t)half(p);
        join_strip[join_strips++] = (int16_t)length;
        if (length < 0) length = -length;
        p += 2;
        for (i = 0; i < (uint32_t)length; i++, p += 6) {
            int s = (int16_t)half(p + 2) * (int)join_unit;
            if (join_wide != 1.0f) {
                float wide = 320.0f + ((float)s - 320.0f) * join_wide;
                s = (int)(wide < 0.0f ? wide - 0.5f : wide + 0.5f);
            }
            join_vertex[join_vertices].slot = (uint16_t)(join_slots + half(p) - first);
            join_vertex[join_vertices].s = (int16_t)s;
            join_vertex[join_vertices++].t = (int16_t)((int16_t)half(p + 4) * (int)join_unit);
        }
    }
    load_matrix(m, matrix);
    v = vlist + 8;
    for (i = 0; i < count; i++, v += 24) { /* port_ninja_pairs' arithmetic */
        uint8_t *d = join_slot + 24 * join_slots++;
        float x = load_float(v), y = load_float(v + 4), z = load_float(v + 8);
        float nx = load_float(v + 12), ny = load_float(v + 16), nz = load_float(v + 20);
        float px = position(m, x, y, z);
        store_float(d, join_wide != 1.0f ? px * join_wide : px);
        store_float(d + 4, position(m + 4, x, y, z));
        store_float(d + 8, position(m + 8, x, y, z));
        store_float(d + 12, normal(m, nx, ny, nz));
        store_float(d + 16, normal(m + 4, nx, ny, nz));
        store_float(d + 20, normal(m + 8, nx, ny, nz));
    }
    join_counts.models++;
    return same ? JOIN_KEPT : JOIN_START;

alone:
    if (join_models) {
        join_state = JOIN_NONE;
        return JOIN_FLUSH;
    }
    join_state = JOIN_NONE;
    join_counts.alone++;
    return JOIN_ALONE;
}

/* fn_802A49F4, before its strips: 1 when they are those of the model port_nj_join answered JOIN_START for, kept already.
 * `culls`: they can be joined (one culling, or a flip of both faces); else that model is drawn as always. */
int port_nj_join_first(int culls)
{
    if (join_state != JOIN_FIRST) return 0;
    if (culls) {
        join_state = JOIN_SET;
        return 1;
    }
    join_state = JOIN_NONE;
    join_slots = join_vertices = join_strips = join_models = 0;
    return 0;
}

/* After that model's lists: its strips were not met (a pass that leaves them out draws nothing), so it is not kept. */
void port_nj_join_started(void)
{
    port_nj_join_first(0);
}

/* The models kept, for the flush: their number (0, nothing to do; `end` also stops the joining), and each model's strips,
 * slots and count for a draw one by one. */
uint32_t port_nj_join_pending(int end)
{
    if (end) joining = 0;
    return join_models;
}

const uint8_t *port_nj_join_strips(uint32_t model) { return join_model[model].strips; }
uint32_t port_nj_join_count(uint32_t model) { return join_model[model].count; }
uint32_t port_nj_join_coarse(void) { return join_unit == 4; }

const uint8_t *port_nj_join_slots(uint32_t model)
{
    return join_slot + 24 * (int32_t)(join_model[model].slot - join_model[model].first);
}

void port_nj_join_empty(void)
{
    join_slots = join_vertices = join_strips = join_models = 0;
}

static inline uint8_t *join_put(uint8_t *out, uint8_t **refs, uint32_t vertex, uint32_t number)
{
    const unaligned_word *q = (const unaligned_word *)(join_slot + 24 * join_vertex[vertex].slot);
    unaligned_word *to = (unaligned_word *)out;
    uint8_t *r = *refs;
    to[0] = q[0], to[1] = q[1], to[2] = q[2], to[3] = q[3], to[4] = q[4], to[5] = q[5];
    out[24] = (uint8_t)(number >> 8), out[25] = (uint8_t)number;
    r[0] = (uint8_t)(join_vertex[vertex].s >> 8), r[1] = (uint8_t)join_vertex[vertex].s;
    r[2] = (uint8_t)(join_vertex[vertex].t >> 8), r[3] = (uint8_t)join_vertex[vertex].t;
    *refs = r + 4;
    return out + 26;
}

/* The strips kept as one draw in `format` (position and normal as they are, the coordinate by index, S16 with 10
 * fraction bits): the culling of a strip of positive length is set. Their vertices, and 1 << 31 if the last was negative
 * (port_ninja_strip_result's); 0, with nothing drawn, when the draw cannot carry its coordinates with it. */
uint32_t port_nj_join_draw(uint32_t format, int flip)
{
    uint32_t base = (uint32_t)(uintptr_t)(join_model[0].strips + 4) & ~0xC0000000u, count = 0, number = 0, at = 0, k;
    uint8_t array[12] = {0x08, 0xA4, (uint8_t)(base >> 24), (uint8_t)(base >> 16), (uint8_t)(base >> 8), (uint8_t)base,
                         0x08, 0xB4, 0, 0, 0, 6};
    uint8_t *out, *refs;

    for (k = 0; k < join_strips; k++) {
        uint32_t odd = flip && join_strip[k] < 0;
        if (k == 0) count = odd;
        else if (((count += 2) & 1) != odd) count++;
        count += (uint32_t)(join_strip[k] < 0 ? -join_strip[k] : join_strip[k]);
    }
    port_gx_write(array, sizeof array);
    __GXBeginState();
    out = port_gx_draw_open(0x98 | format, count, count * 26);
    refs = port_gx_draw_references(24, 4, 4, base, 6);
    if (!refs) {
        port_gx_draw_cancel();
        return 0;
    }
    for (k = 0; k < join_strips; k++) {
        uint32_t odd = flip && join_strip[k] < 0, length = (uint32_t)(join_strip[k] < 0 ? -join_strip[k] : join_strip[k]);
        if (k == 0) {
            if (odd) out = join_put(out, &refs, at, number++);
        } else {
            out = join_put(out, &refs, at - 1, number++);
            out = join_put(out, &refs, at, number++);
            if ((number & 1) != odd) out = join_put(out, &refs, at, number++);
        }
        while (length--) out = join_put(out, &refs, at++, number++);
    }
    port_gx_draw_close();
    if (!join_counts.draws++) join_counts.since = port_frame;
    if (port_frame - join_counts.since >= 600) {
        port_log("Ninja models joined, retraces %u-%u: %u models in %u draws, %u drawn alone", join_counts.since, port_frame,
                 join_counts.models, join_counts.draws, join_counts.alone);
        memset(&join_counts, 0, sizeof join_counts);
    }
    return join_vertices | (join_strip[join_strips - 1] < 0 ? 1u << 31 : 0);
}
