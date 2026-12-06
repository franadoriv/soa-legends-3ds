/* PowerPC instructions the game used through inline assembly (tools/build/mwfilter.py) or through the
 * original compiler's intrinsics. Host code: every argument and result is passed by value, except the
 * addresses, which are read and written as big-endian memory. */
#include <math.h>

#include "port_host.h"

int __abs(int value) { return value < 0 ? -value : value; }
double __fabs(double value) { return fabs(value); }

/* Fused multiply-add family: one rounding, as the instructions do. On a 3DS, whose VFPv2 has no fused
 * instruction and whose C library computes fmaf in some 60 instructions, the single-precision ones are
 * done in double precision: the product is exact there, and the sum is rounded twice (to double, then to
 * float), which differs from one rounding only when the double lands exactly halfway between two floats. The
 * ARM probe (tools/profile, a Linux program for the same CPU) does the same, to count what the console runs. */
double __fmadd(double a, double b, double c) { return fma(a, b, c); }
double __fnmsub(double a, double b, double c) { return -fma(a, b, -c); }
#if defined(__3DS__) || defined(__arm__)
float __fmadds(float a, float b, float c) { return (float)((double)a * b + c); }
float __fmsubs(float a, float b, float c) { return (float)((double)a * b - c); }
float __fnmsubs(float a, float b, float c) { return (float)-((double)a * b - c); }
#else
float __fmadds(float a, float b, float c) { return fmaf(a, b, c); }
float __fmsubs(float a, float b, float c) { return fmaf(a, b, -c); }
float __fnmsubs(float a, float b, float c) { return -fmaf(a, b, -c); }
#endif

/* frsqrte is an estimate from a lookup table on the console. [I] The exact value is used here, so
 * results can differ in the low bits; docs/port.md lists it among the known differences. */
double __frsqrte(double value) { return 1.0 / sqrt(value); }

/* rlwinm: rotate left, then keep bits begin..end (bit 0 is the most significant). */
uint32_t __rlwinm(uint32_t value, int shift, int begin, int end)
{
    uint32_t rotated = shift ? value << shift | value >> (32 - shift) : value;
    uint32_t from = 0xFFFFFFFFu >> begin, to = 0xFFFFFFFFu << (31 - end);
    return rotated & (begin <= end ? from & to : from | to);
}

/* rlwimi: rotate left, then insert bits begin..end of the result into target. */
uint32_t __rlwimi(uint32_t target, uint32_t value, int shift, int begin, int end)
{
    uint32_t rotated = shift ? value << shift | value >> (32 - shift) : value;
    uint32_t from = 0xFFFFFFFFu >> begin, to = 0xFFFFFFFFu << (31 - end);
    uint32_t mask = begin <= end ? from & to : from | to;
    return (target & ~mask) | (rotated & mask);
}

/* cntlzw: number of leading zero bits, 32 for zero. */
int __cntlzw(uint32_t value)
{
    return value ? __builtin_clz(value) : 32;
}

/* stwbrx: store a word byte-reversed, that is little-endian. */
void __stwbrx(uint32_t value, void *base, int offset)
{
    uint8_t *p = (uint8_t *)base + offset;
    p[0] = (uint8_t)value;
    p[1] = (uint8_t)(value >> 8);
    p[2] = (uint8_t)(value >> 16);
    p[3] = (uint8_t)(value >> 24);
}

/* Quantization registers GQR0-GQR7: the type a paired-single load or store converts to.
 * 0 float, 4 u8, 5 u16, 6 s8, 7 s16; the scale is zero everywhere the game sets one.
 * The defaults are what OSInitFastCast and the game's startup program into GQR2-GQR5. */
static int gqr_type[8] = {0, 0, 4, 5, 6, 7, 0, 0};

void port_set_gqr(int reg, int type)
{
    if (reg < 912 || reg > 919) port_fatal("mtspr %d is not a quantization register", reg);
    gqr_type[reg - 912] = type;
}

/* psq_l: load one value, converting it to floating point. */
double port_psq_l(const void *base, int offset, int gqr)
{
    const uint8_t *p = (const uint8_t *)base + offset;

    switch (gqr_type[gqr & 7]) {
    case 4: return p[0];
    case 5: return be16(p);
    case 6: return (int8_t)p[0];
    case 7: return (int16_t)be16(p);
    case 0: {
        union { uint32_t u; float f; } bits;
        bits.u = be32(p);
        return bits.f;
    }
    }
    port_fatal("psq_l with quantization type %d", gqr_type[gqr & 7]);
}

/* psq_st: store one value, clamped to the integer type's range and truncated toward zero. */
void port_psq_st(double value, void *base, int offset, int gqr)
{
    uint8_t *p = (uint8_t *)base + offset;
    float v = (float)value;

    switch (gqr_type[gqr & 7]) {
    case 4: p[0] = v > 255.0f ? 255 : v < 0.0f ? 0 : (uint8_t)v; return;
    case 5: put_be16(p, v > 65535.0f ? 65535 : v < 0.0f ? 0 : (uint16_t)v); return;
    case 6: p[0] = (uint8_t)(v > 127.0f ? 127 : v < -128.0f ? -128 : (int8_t)v); return;
    case 7: put_be16(p, (uint16_t)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : (int16_t)v)); return;
    case 0: {
        union { uint32_t u; float f; } bits;
        bits.f = v;
        put_be32(p, bits.u);
        return;
    }
    }
    port_fatal("psq_st with quantization type %d", gqr_type[gqr & 7]);
}

void port_unsupported_asm(void)
{
    port_fatal("reached inline assembly that has no PC translation (see build/port/log)");
}
