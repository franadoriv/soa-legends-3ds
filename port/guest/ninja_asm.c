/* Portable definitions of Ninja's hand-written PowerPC routines, compiled with becc.
 * These are the only Ninja types needed here (layouts from ninja.h); avoiding ninja_lib.h
 * also avoids its SDK/FIFO declarations and its extra include-path requirements. */
#include <stdint.h>
#include <string.h>

typedef unsigned char u8;
typedef unsigned int u32;
typedef int s32;
typedef struct { float a, r, g, b; } NJS_ARGB;
typedef struct { float x, y, z; } NJS_VECTOR;

extern float *lbl_80347EB4;
extern float lbl_80347ED8;
extern float __fmadds(float a, float b, float c);
extern float __fmsubs(float a, float b, float c);
extern float __fnmsubs(float a, float b, float c);

/* The same transforms in host code, rounded as products and sums: port/host/ninja_fast.c, used when
 * port_ninja_fast() says so (SOAL_NINJA_FAST; on by default on a 3DS only). */
extern int port_ninja_fast(void);
extern void port_ninja_pairs(u32 count, void *dst, const void *src, u32 stride, const void *matrix);
extern void port_ninja_words(u32 count, void *dst, const void *src, const void *matrix);
extern void port_ninja_weighted(u32 count, void *dst, const void *src, u32 flag, const void *matrix, float scale);

#pragma STDC FP_CONTRACT OFF

/* memcpy permits unaligned and overlapping views without type-aliasing assumptions.
 * becc supplies the byte order on the scalar access to each local. */
static float ninja_load_float(const void *p)
{
    float value;
    memcpy(&value, p, sizeof(value));
    return value;
}

static u32 ninja_load_word(const void *p)
{
    u32 value;
    memcpy(&value, p, sizeof(value));
    return value;
}

static void ninja_store_word(void *p, u32 value)
{
    memcpy(p, &value, sizeof(value));
}

/* GQR0 is type 0 (float), scale 0, set by __OSPSInit in SDK os/OS.c.
 * psq_st flushes a subnormal to signed zero; stfs does not use this conversion.
 * IBM Gekko User's Manual, 2.3.4.3.5 (pp. 2-57--2-58):
 * https://doc.kodewerx.org/documents/gekko_user_manual.pdf */
static void ninja_store_ps_float(void *p, float value)
{
    u32 bits;
    memcpy(&bits, &value, sizeof(bits));
    if ((bits & 0x7f800000u) == 0)
        bits &= 0x80000000u;
    ninja_store_word(p, bits);
}

/* GQR1 = 0x08040804: load/store type 4 (u8), load/store scale +8.
 * The same manual specifies positive saturation for either sign of NaN. */
static u8 ninja_pack_color(float value)
{
    float scaled = value * 256.0f;
    if (!(scaled < 255.0f))
        return 255;
    if (scaled <= 0.0f)
        return 0;
    return (u8)scaled;
}

/* Convert float ARGB to RGBA bytes, saturating and truncating after scaling by 256.
 * GQR1 is programmed locally to u8, scale +8; preserve the alpha-first store. */
void fn_8029EE28(NJS_ARGB *src, u8 *dst)
{
    float r, g;
    dst[3] = ninja_pack_color(src->a);
    r = src->r;
    g = src->g;
    dst[0] = ninja_pack_color(r);
    dst[1] = ninja_pack_color(g);
    dst[2] = ninja_pack_color(src->b);
}

/* Convert RGBA bytes to float ARGB, dividing each channel by 256.
 * GQR1 is programmed locally to u8, scale +8; later reads may alias earlier stores. */
void fn_8029EE50(u8 *src, NJS_ARGB *dst)
{
    float r, g;
    dst->a = (float)src[3] * (1.0f / 256.0f);
    r = (float)src[0] * (1.0f / 256.0f);
    g = (float)src[1] * (1.0f / 256.0f);
    ninja_store_ps_float(&dst->r, r);
    ninja_store_ps_float(&dst->g, g);
    dst->b = (float)src[2] * (1.0f / 256.0f);
}

static void ninja_load_matrix(float *m)
{
    const float *src = lbl_80347EB4;
    unsigned int i;
    for (i = 0; i < 12; ++i)
        m[i] = ninja_load_float(src + i);
}

/* ps_mul, ps_madd, ps_sum0: (m00*x + m02*z) + (m01*y + m03),
 * with separately rounded products, two fused adds and a rounded final sum. */
static float ninja_position(const float *m, float x, float y, float z)
{
    float ax = m[0] * x;
    float by = m[1] * y;
    float left = __fmadds(m[2], z, ax);
    float right = __fmadds(m[3], 1.0f, by);
    return left + right;
}

/* The normal path sums the first two products before the final fused add. */
static float ninja_normal(const float *m, float x, float y, float z)
{
    float ax = m[0] * x;
    float by = m[1] * y;
    float sum = ax + by;
    return __fmadds(m[2], z, sum);
}

/* Transform position/normal records (24 bytes, or 28 with a trailing word).
 * nx/ny are read before position stores, nz afterwards; the trailing word is
 * read/copied after nx/ny stores but before the nz store. These orders matter. */
static void ninja_transform_pairs(s32 n, void *dst, void *src, unsigned int stride)
{
    float m[12];
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    u32 count = (u32)n;
    if (port_ninja_fast()) {
        port_ninja_pairs(count, dst, src, stride, lbl_80347EB4);
        return;
    }
    ninja_load_matrix(m);
    /* mtctr/bdnz has no entry check: zero means 2^32 iterations. */
    do {
        float x = ninja_load_float(s);
        float y = ninja_load_float(s + 4);
        float z = ninja_load_float(s + 8);
        float px = ninja_position(m, x, y, z);
        float nx = ninja_load_float(s + 12);
        float ny = ninja_load_float(s + 16);
        float py = ninja_position(m + 4, x, y, z);
        float pz = ninja_position(m + 8, x, y, z);
        float nz, dx, dy, dz;
        ninja_store_ps_float(d, px);
        ninja_store_ps_float(d + 4, py);
        ninja_store_ps_float(d + 8, pz);
        nz = ninja_load_float(s + 20);
        dx = ninja_normal(m, nx, ny, nz);
        dy = ninja_normal(m + 4, nx, ny, nz);
        dz = ninja_normal(m + 8, nx, ny, nz);
        ninja_store_ps_float(d + 12, dx);
        ninja_store_ps_float(d + 16, dy);
        if (stride == 28)
            ninja_store_word(d + 24, ninja_load_word(s + 24));
        ninja_store_ps_float(d + 20, dz);
        d += stride;
        s += stride;
    } while (--count != 0);
}

/* Transform n 24-byte position/normal records by the cached current matrix.
 * GQR0 is float, scale 0; n counts records, and zero wraps the loop counter. */
void fn_802A21C4(s32 n, NJS_VECTOR *dst, NJS_VECTOR *src)
{
    ninja_transform_pairs(n, dst, src, 24);
}

static void ninja_transform_words(s32 n, void *dst, void *src)
{
    float m[12];
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    u32 count = (u32)n;
    if (port_ninja_fast()) {
        port_ninja_words(count, dst, src, lbl_80347EB4);
        return;
    }
    ninja_load_matrix(m);
    do {
        float x = ninja_load_float(s);
        float y = ninja_load_float(s + 4);
        float z = ninja_load_float(s + 8);
        float px = ninja_position(m, x, y, z);
        float py = ninja_position(m + 4, x, y, z);
        float pz = ninja_position(m + 8, x, y, z);
        ninja_store_ps_float(d, px);
        ninja_store_ps_float(d + 4, py);
        ninja_store_ps_float(d + 8, pz);
        ninja_store_word(d + 12, ninja_load_word(s + 12));
        d += 16;
        s += 16;
    } while (--count != 0);
}

/* Transform n 16-byte position/word records, copying the word after XYZ stores.
 * GQR0 is float, scale 0; the unchecked 32-bit counter wraps for zero. */
void fn_802A5A58(s32 n, NJS_VECTOR *dst, NJS_VECTOR *src)
{
    ninja_transform_words(n, dst, src);
}

/* Identical to fn_802A5A58: transform XYZ and then copy the fourth word.
 * GQR0 is float, scale 0; retain the unchecked 32-bit loop counter. */
void fn_802A5AD0(s32 n, NJS_VECTOR *dst, NJS_VECTOR *src)
{
    ninja_transform_words(n, dst, src);
}

/* Transform n 28-byte position/normal/word records; copy the word before storing NZ.
 * GQR0 is float, scale 0; retain the unchecked 32-bit loop counter. */
void fn_802A5B48(s32 n, NJS_VECTOR *dst, NJS_VECTOR *src)
{
    ninja_transform_pairs(n, dst, src, 28);
}

/* Identical to fn_802A5B48, including the late NZ load and trailing-word copy.
 * GQR0 is float, scale 0; retain the unchecked 32-bit loop counter. */
void fn_802A5D20(s32 n, NJS_VECTOR *dst, NJS_VECTOR *src)
{
    ninja_transform_pairs(n, dst, src, 28);
}

/* Transform weighted 28-byte records into indexed 24-byte position/normal slots.
 * GQR0 is float, scale 0. flag bits 8..15 select the assembly's accumulation path. */
void fn_802A5F2C(s32 n, void *dst, void *src, u32 flag)
{
    float m[12];
    float scale = lbl_80347ED8;
    const u8 *s = (const u8 *)src;
    u32 count = (u32)n;
    if (port_ninja_fast()) {
        port_ninja_weighted(count, dst, src, flag, lbl_80347EB4, scale);
        return;
    }
    ninja_load_matrix(m);
    do {
        float x = ninja_load_float(s);
        float y = ninja_load_float(s + 4);
        float z = ninja_load_float(s + 8);
        float px = ninja_position(m, x, y, z);
        float nx = ninja_load_float(s + 12);
        float ny = ninja_load_float(s + 16);
        float py = ninja_position(m + 4, x, y, z);
        float pz = ninja_position(m + 8, x, y, z);
        float nz = ninja_load_float(s + 20);
        u32 tag = ninja_load_word(s + 24);
        /* The 0x43300000/high-half construction minus 2^52 converts this
         * unsigned 16-bit weight exactly to float before fmuls scales it. */
        float weight = (float)(tag >> 16) * scale;
        float dx = ninja_normal(m, nx, ny, nz);
        float dy = ninja_normal(m + 4, nx, ny, nz);
        float dz = ninja_normal(m + 8, nx, ny, nz);
        u8 *d = (u8 *)dst + (tag & 0xffffu) * 24u;
        s += 28;
        if ((flag & 0x0000ff00u) == 0) {
            ninja_store_ps_float(d, weight * px);
            ninja_store_ps_float(d + 4, weight * py);
            ninja_store_ps_float(d + 8, weight * pz);
            ninja_store_ps_float(d + 12, weight * dx);
            ninja_store_ps_float(d + 16, weight * dy);
            ninja_store_ps_float(d + 20, weight * dz);
        } else {
            float oldx = ninja_load_float(d);
            float oldy = ninja_load_float(d + 4);
            float oldz = ninja_load_float(d + 8);
            float outx = __fmadds(px, weight, oldx);
            float outy = __fmadds(py, weight, oldy);
            float outz = __fmadds(pz, weight, oldz);
            /* The assembly loads old normals into f23/f22 but does not use
             * them: its addends are f25/f24 (the transformed normals). */
            float outnx = __fmadds(dx, weight, dx);
            float outny = __fmadds(dy, weight, dy);
            ninja_store_ps_float(d, outx);
            ninja_store_ps_float(d + 4, outy);
            dz = __fmadds(dz, weight, dz);
            ninja_store_ps_float(d + 8, outz);
            ninja_store_ps_float(d + 12, outnx);
            ninja_store_ps_float(d + 16, outny);
            ninja_store_ps_float(d + 20, dz);
        }
        /* subic./bne also wraps at zero, rather than skipping the body. */
    } while (--count != 0);
}

/* Copy n 32-byte groups forward, zeroing the destination cache line before each read.
 * No quantization; preserve dcbz for unaligned destinations and overlapping sources. */
void fn_802AC694(void *dst, void *src, s32 n)
{
    u8 *d = (u8 *)dst;
    const u8 *s = (const u8 *)src;
    u32 count;
    if (n <= 0 || dst == src)
        return;
    count = (u32)n;
    do {
        u8 bytes[32];
        u8 *line = (u8 *)((uintptr_t)d & ~(uintptr_t)31);
        unsigned int i;
        /* Even an aligned, subsequently overwritten line must be zeroed if
         * source bytes alias it. All four lfdu loads precede all four stores. */
        for (i = 0; i < 32; ++i)
            line[i] = 0;
        for (i = 0; i < 32; ++i)
            bytes[i] = s[i];
        for (i = 0; i < 32; ++i)
            d[i] = bytes[i];
        d += 32;
        s += 32;
    } while (--count != 0);
}
