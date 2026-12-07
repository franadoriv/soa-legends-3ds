#include "ax.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>

/* Offsets are bytes, transcribed from musyx/voice.h for MUSY_VERSION 2.0.0.
 * Never overlay a native C struct on the console's big-endian PB. */
enum {
    NEXT = 0x00, SRC_SELECT = 0x08, COEF_SELECT = 0x0a,
    MIXER = 0x0c, STATE = 0x0e, LOOP_TYPE = 0x10, MIX = 0x12,
    ITD = 0x36, UPDATE = 0x44, DPOP = 0x52, VE = 0x64, FIR = 0x68,
    ADDR = 0x6e, ADPCM = 0x7e, SRC = 0xa6, LOOP = 0xb4, LOOP_COUNT = 0xba
};
enum { L, R, S, AL, AR, AS, BL, BR, BS };
/* Bus order versus PBMIX and PBDPOP order (voice.h). */
static const unsigned mix_offset[9] = {0,4,28,8,12,32,16,20,24};
static const unsigned dpop_offset[9] = {0,6,12,2,8,14,4,10,16};

/* The console's big-endian halfwords and words, at any address. On a little-endian host (every one this port is built
 * for) a load and a byte swap: the compilers did not make that of the bytes put together by hand (four byte loads a
 * word on the ARM). */
static uint16_t u16(const uint8_t *p) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint16_t v;
    memcpy(&v, p, sizeof v);
    return __builtin_bswap16(v);
#else
    return (uint16_t)((uint16_t)p[0] * 256u + p[1]);
#endif
}
static uint32_t u32(const uint8_t *p) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    uint32_t v;
    memcpy(&v, p, sizeof v);
    return __builtin_bswap32(v);
#else
    return ((uint32_t)u16(p) << 16) | u16(p + 2);
#endif
}
static int32_t s16(const uint8_t *p) {
    uint32_t v = u16(p);
    return v < 0x8000u ? (int32_t)v : (int32_t)v - 65536;
}
static int32_t s32(const uint8_t *p) {
    uint32_t v = u32(p);
    return v <= INT32_MAX ? (int32_t)v : -1 - (int32_t)(UINT32_MAX - v);
}
static void put16(uint8_t *p, uint16_t v) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    v = __builtin_bswap16(v);
    memcpy(p, &v, sizeof v);
#else
    p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v;
#endif
}
static void put32(uint8_t *p, uint32_t v) {
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__
    v = __builtin_bswap32(v);
    memcpy(p, &v, sizeof v);
#else
    put16(p, (uint16_t)(v >> 16)); put16(p + 2, (uint16_t)v);
#endif
}
/* Rounds toward minus infinity. C99 leaves right shifting a negative value to the compiler; the
 * compilers of this port (clang, gcc) shift arithmetically, and so does every target they build it
 * for, which is that. On a 32-bit ARM the division this was written with cost a call a sample. */
static int64_t floor_shift(int64_t v, unsigned bits) {
    return v >> bits;
}
static int32_t clamp16(int64_t v) {
    return v > 32767 ? 32767 : v < -32768 ? -32768 : (int32_t)v;
}
static int32_t clamp32(int64_t v) {
    return v > INT32_MAX ? INT32_MAX : v < INT32_MIN ? INT32_MIN : (int32_t)v;
}
static int32_t q15(int32_t sample, uint16_t volume) {
    return clamp32(floor_shift((int64_t)sample * volume, 15));
}
/* clamp32 of the exact sum: QADD on an ARM with the DSP instructions (the 3DS's ARM11), else by hand (an overflow has
 * the sign of b). */
static inline int32_t sat_add(int32_t a, int32_t b) {
#if defined(__arm__) && defined(__ARM_FEATURE_DSP)
    return __builtin_arm_qadd(a, b);
#else
    int32_t sum;
    if (__builtin_add_overflow(a, b, &sum)) sum = b > 0 ? INT32_MAX : INT32_MIN;
    return sum;
#endif
}
static void add(int32_t *dst, int32_t value) {
    *dst = sat_add(*dst, value);
}
static int fail(AxState *st, int code, uint32_t address, const char *why) {
    st->error_code = code; st->error_address = address;
    (void)snprintf(st->message, sizeof(st->message), "%s at 0x%08lx",
                   why, (unsigned long)address);
    return code;
}
static uint8_t *ram(AxState *st, const AxHost *h, uint32_t a, uint32_t n) {
    uint8_t *p;
    if (!n || (uint64_t)a + n > UINT64_C(0x100000000)) {
        fail(st, AX_ERROR_RAM, a, "RAM range wraps or is empty"); return NULL;
    }
    p = h->ram(h->user, a, n);
    if (!p) fail(st, AX_ERROR_RAM, a, "RAM range is unmapped");
    return p;
}
static int aram_byte(AxState *st, const AxHost *h, uint64_t a, uint8_t *v) {
    if (!h->aram || a >= h->aram_size) {
        return fail(st, AX_ERROR_ARAM, (uint32_t)a, "Sample exceeds ARAM");
    }
    *v = h->aram[(uint32_t)a]; return AX_OK;
}

/* A voice's PB, read into native integers at the start of each millisecond (after that
 * millisecond's updates) and written back at its end: the 32 samples between work on these.
 * Halfwords keep the PB's raw 16 bits; sx() reads one as signed, as s16() does. */
typedef struct Cursor {          /* what decoding a sample changes */
    uint16_t state, ps, hist1, hist2, last[4], loop_count;
    uint32_t current;
} Cursor;
typedef struct Voice {
    Cursor c;
    uint16_t mixer, src_select, loop_flag, format, loop_type, frac, ve, ve_delta;
    uint16_t loop_ps, loop_hist1, loop_hist2;
    uint16_t coef[16], vol[9], vol_delta[9], dpop[9];
    uint32_t loop_addr, end, ratio;
} Voice;

static int32_t sx(uint16_t v) {
    return (int16_t)v; /* the port's compilers convert modulo 2^16 */
}
static void unpack(Voice *v, const uint8_t *pb) {
    unsigned i;
    v->c.state = u16(pb + STATE); v->c.ps = u16(pb + ADPCM + 34);
    v->c.hist1 = u16(pb + ADPCM + 36); v->c.hist2 = u16(pb + ADPCM + 38);
    for (i = 0; i < 4; ++i) v->c.last[i] = u16(pb + SRC + 6 + 2 * i);
    v->c.loop_count = u16(pb + LOOP_COUNT); v->c.current = u32(pb + ADDR + 12);
    v->mixer = u16(pb + MIXER); v->src_select = u16(pb + SRC_SELECT);
    v->loop_flag = u16(pb + ADDR); v->format = u16(pb + ADDR + 2);
    v->loop_type = u16(pb + LOOP_TYPE); v->frac = u16(pb + SRC + 4);
    v->ve = u16(pb + VE); v->ve_delta = u16(pb + VE + 2);
    v->loop_ps = u16(pb + LOOP); v->loop_hist1 = u16(pb + LOOP + 2); v->loop_hist2 = u16(pb + LOOP + 4);
    for (i = 0; i < 16; ++i) v->coef[i] = u16(pb + ADPCM + 2 * i);
    for (i = 0; i < 9; ++i) {
        v->vol[i] = u16(pb + MIX + mix_offset[i]);
        v->vol_delta[i] = u16(pb + MIX + mix_offset[i] + 2);
        v->dpop[i] = u16(pb + DPOP + dpop_offset[i]);
    }
    v->loop_addr = u32(pb + ADDR + 4); v->end = u32(pb + ADDR + 8); v->ratio = u32(pb + SRC);
}
/* Back into the PB: every field the samples can change. */
static void pack(uint8_t *pb, const Voice *v) {
    unsigned i;
    put16(pb + STATE, v->c.state); put16(pb + ADPCM + 34, v->c.ps);
    put16(pb + ADPCM + 36, v->c.hist1); put16(pb + ADPCM + 38, v->c.hist2);
    for (i = 0; i < 4; ++i) put16(pb + SRC + 6 + 2 * i, v->c.last[i]);
    put16(pb + LOOP_COUNT, v->c.loop_count); put32(pb + ADDR + 12, v->c.current);
    put16(pb + SRC + 4, v->frac); put16(pb + VE, v->ve);
    for (i = 0; i < 9; ++i) {
        put16(pb + MIX + mix_offset[i], v->vol[i]);
        put16(pb + DPOP + dpop_offset[i], v->dpop[i]);
    }
}

/* Decode and consume ONE source sample, updating a voice's cursor.
 * DSP-ADPCM: 8-byte frames, one predictor/scale byte and fourteen signed
 * nibbles. Histories and coefficients are Q11; round then saturate to s16.
 * Address units and loop contexts follow salBuildCommandList's format switch.
 * Inclusive ends are AX behaviour; MusyX 2.0.0 passes length rather than
 * length-1 for one-shots (later versions fix this on the CPU side). */
__attribute__((noinline)) static int consume(AxState *st, const AxHost *h, const Voice *p, Cursor *c,
                                             int32_t *sample) {
    uint32_t a, end, next, format;
    uint8_t b;
    int32_t v = 0;
    *sample = 0;
    if (!c->state) return AX_OK;
    a = c->current; end = p->end;
    /* The common case, as the general one below takes it: ADPCM inside a frame, neither its header
     * nor the end, the next sample not a header either, the byte in audio RAM. */
    if (p->format == 0 && (a & 15u) >= 2 && (a & 15u) != 15u && a < end && c->ps < 0x80u &&
        h->aram && a / 2u < h->aram_size) {
        uint32_t ps = c->ps, pred = ps >> 4;
        int32_t nibble;
        int64_t sum;
        b = h->aram[a / 2u];
        nibble = (a & 1) ? b & 15 : b >> 4;
        if (nibble >= 8) nibble -= 16;
        sum = (int64_t)(nibble * (1 << (ps & 15))) * 2048 + 1024;
        sum += (int64_t)sx(p->coef[pred * 2]) * sx(c->hist1);
        sum += (int64_t)sx(p->coef[pred * 2 + 1]) * sx(c->hist2);
        v = clamp16(floor_shift(sum, 11));
        c->hist2 = c->hist1;
        c->hist1 = (uint16_t)v;
        c->last[0] = c->last[1]; c->last[1] = c->last[2]; c->last[2] = c->last[3];
        c->last[3] = (uint16_t)v;
        c->current = a + 1; *sample = v; return AX_OK;
    }
    format = p->format;
    if (a > end) return fail(st, AX_ERROR_VOICE, a, "Current sample address exceeds end");
    if (format == 0) {
        uint32_t ps, pred;
        int32_t nibble, c1, c2;
        int64_t sum;
        if ((a & 15u) < 2) {
            if ((a & 15u) != 0 || a > UINT32_MAX - 2 || a + 2 > end)
                return fail(st, AX_ERROR_VOICE, a, "Invalid ADPCM header address");
            if (aram_byte(st, h, a / 2u, &b)) return st->error_code;
            c->ps = b; a += 2;
        }
        ps = c->ps; pred = ps >> 4;
        if (pred >= 8 || ps > 255)
            return fail(st, AX_ERROR_VOICE, a, "Invalid ADPCM predictor");
        if (aram_byte(st, h, a / 2u, &b)) return st->error_code;
        nibble = (a & 1) ? b & 15 : b >> 4;
        if (nibble >= 8) nibble -= 16;
        c1 = sx(p->coef[pred * 2]);
        c2 = sx(p->coef[pred * 2 + 1]);
        sum = (int64_t)nibble * ((int64_t)1 << (ps & 15)) * 2048;
        sum += (int64_t)c1 * sx(c->hist1);
        sum += (int64_t)c2 * sx(c->hist2);
        v = clamp16(floor_shift(sum + 1024, 11));
        c->hist2 = c->hist1;
        c->hist1 = (uint16_t)v;
    } else if (format == 0x0a) {
        uint8_t lo;
        if (aram_byte(st, h, (uint64_t)a * 2, &b) ||
            aram_byte(st, h, (uint64_t)a * 2 + 1, &lo)) return st->error_code;
        v = (int32_t)b * 256 + lo;
        if (v >= 32768) v -= 65536;
    } else if (format == 0x19) {
        if (aram_byte(st, h, a, &b)) return st->error_code;
        v = (b < 128 ? (int32_t)b : (int32_t)b - 256) * 256;
    } else return fail(st, AX_ERROR_UNSUPPORTED, format, "Unknown sample format");

    /* Retain the last four actually consumed samples, oldest first. The
     * resampler decodes ahead on copies; that never changes loop counts. */
    c->last[0] = c->last[1]; c->last[1] = c->last[2]; c->last[2] = c->last[3];
    c->last[3] = (uint16_t)v;
    if (a == end) {
        next = p->loop_addr;
        if (p->loop_flag) {
            if (format == 0) {
                c->ps = p->loop_ps;
                if (!p->loop_type) {
                    c->hist1 = p->loop_hist1;
                    c->hist2 = p->loop_hist2;
                }
            }
            if (p->loop_type)
                c->loop_count = (uint16_t)(c->loop_count + 1u);
        } else {
            /* AX one-shot termination: stop and point at the CPU's zero
             * buffer. Do not access that buffer or increment the loop count. */
            c->state = 0;
        }
    } else {
        if (a == UINT32_MAX) return fail(st, AX_ERROR_VOICE, a, "Sample address wraps");
        next = a + 1;
        if (format == 0 && !(next & 15u)) {
            if (next > UINT32_MAX - 2 || next + 2 > end)
                return fail(st, AX_ERROR_VOICE, next, "ADPCM end points inside header");
            if (aram_byte(st, h, next / 2u, &b)) return st->error_code;
            c->ps = b; next += 2;
        }
    }
    c->current = next; *sample = v; return AX_OK;
}

/* consume() with its common case inline: ADPCM inside a frame, as consume's own first branch. The sum is below 2^32
 * in size, so its shift fits 32 bits before the clamp. */
__attribute__((always_inline)) static inline int decode(AxState *st, const AxHost *h, const Voice *p, Cursor *c,
                                                        int32_t *sample) {
    uint32_t a = c->current;
    if (c->state && p->format == 0 && (a & 15u) >= 2 && (a & 15u) != 15u && a < p->end && c->ps < 0x80u &&
        h->aram && a / 2u < h->aram_size) {
        uint32_t ps = c->ps, pred = ps >> 4;
        uint8_t b = h->aram[a / 2u];
        int32_t nibble = (a & 1) ? b & 15 : b >> 4, v;
        int64_t sum;
        if (nibble >= 8) nibble -= 16;
        sum = (int64_t)(nibble * (1 << (ps & 15))) * 2048 + 1024;
        sum += (int64_t)sx(p->coef[pred * 2]) * sx(c->hist1);
        sum += (int64_t)sx(p->coef[pred * 2 + 1]) * sx(c->hist2);
        v = (int32_t)floor_shift(sum, 11);
        v = v > 32767 ? 32767 : v < -32768 ? -32768 : v;
        c->hist2 = c->hist1;
        c->hist1 = (uint16_t)v;
        c->last[0] = c->last[1]; c->last[1] = c->last[2]; c->last[2] = c->last[3];
        c->last[3] = (uint16_t)v;
        c->current = a + 1; *sample = v; return AX_OK;
    }
    return consume(st, h, p, c, sample);
}

/* One ADPCM sample in 32 bits (voice_samples, when the coefficients allow it): the nibble, sign-extended, times
 * 2^(scale + 11), with the rounding and the history; *h2 takes the history h1 it replaces. */
__attribute__((always_inline)) static inline int32_t adpcm32(int32_t nibble, uint32_t shift, int32_t c1, int32_t c2,
                                                             int32_t h1, int32_t *h2) {
    int32_t value = ((int32_t)((uint32_t)nibble << shift) + 1024 + c1 * h1 + c2 * *h2) >> 11;
    *h2 = h1;
    return value > 32767 ? 32767 : value < -32768 ? -32768 : value;
}

/* A run of n ADPCM samples inside one frame, from nibble address a (voice_samples, when the coefficients allow 32
 * bits): two nibbles a byte, the high one first; hist is the two last samples, the newer first. A function of its own:
 * inside voice_samples the compiler ran out of registers and moved them about in the loop. */
__attribute__((noinline)) static void adpcm_run32(int32_t *restrict out, const uint8_t *restrict aram, uint32_t a,
                                                  uint32_t n, uint32_t shift, int32_t c1, int32_t c2,
                                                  int32_t *restrict hist) {
    const uint8_t *at = aram + a / 2u;
    int32_t h1 = hist[0], h2 = hist[1];
    uint32_t i = 0;
    if (a & 1) out[i++] = h1 = adpcm32((int32_t)((uint32_t)*at++ << 28) >> 28, shift, c1, c2, h1, &h2);
    for (; i + 2 <= n; i += 2) {
        uint32_t b = *at++;
        out[i] = h1 = adpcm32((int32_t)(b << 24) >> 28, shift, c1, c2, h1, &h2);
        out[i + 1] = h1 = adpcm32((int32_t)(b << 28) >> 28, shift, c1, c2, h1, &h2);
    }
    if (i < n) out[i] = h1 = adpcm32((int32_t)((uint32_t)*at << 24) >> 28, shift, c1, c2, h1, &h2);
    hist[0] = h1;
    hist[1] = h2;
}

/* voice_run's output samples when every read is covered: output j is src[u] + (src[u + 1] - src[u]) f >> 16
 * with u and f the high and low halves of phase + j ratio, times the envelope (ve, stepping by delta in 16 bits),
 * doubled. src[u + 1] is read whatever f is: times 0 when f is 0 (the caller makes the entry after the last
 * decoded one 0). */
__attribute__((noinline)) static void interpolate(int32_t *restrict samples, const int32_t *restrict src,
                                                  uint32_t phase, uint32_t ratio, uint32_t ve, int32_t delta,
                                                  unsigned count) {
    unsigned i;
    for (i = 0; i < count; ++i) {
        const int32_t *at = src + (phase >> 16);
        int32_t a = at[0], b = at[1], out;
        out = a + (int32_t)floor_shift((int64_t)(b - a) * (int32_t)(phase & 0xFFFFu), 16);
        samples[i] = ((out * (int32_t)ve) >> 15) * 2;
        ve = (uint16_t)(ve + (uint32_t)delta);
        phase += ratio;
    }
}

/* A millisecond's samples of a voice (at most 32, fewer when it stops), each scaled by its envelope as it goes and
 * doubled (mix_bus's scale_doubled); *error set when a sample cannot be made (the samples before it stand). With
 * `samples` NULL (a voice no bus hears) the voice moves on the same way and nothing is stored.
 * Independent linear interpolation, also the deliberate polyphase fallback: output sample j is the source sample at
 * the consumption point u_j and the next, weighted by f_j, the next's fractional displacement (u_j and f_j the high and
 * low 16 bits of frac + j ratio); the next is read only when f_j is not 0. Decoding is deterministic, so the source
 * samples the millisecond reads and consumes are decoded first, in order on the voice's cursor, then interpolated: the
 * same decodes in the same order as made one output sample at a time, decoding each source sample just before it is
 * first read or consumed. Nothing is decoded that the consumption would not reach or the interpolation read, so no
 * speculative cursor or loop count change shows, and a frame that ends in the middle of a sample has no
 * discontinuity. Once the cursor stops (a one-shot's end consumed), the output stops at the first sample whose u_j is
 * past it, and samples read beyond it are 0. A decoding error at source sample k leaves the output samples whose reads
 * and consumption need only samples before k. No artificial startup delay; AX's ROM filter history is not emulated.
 *
 * `count` is 32, a millisecond, or 160, a whole block of five (voice_block): then all 160 or nothing, the voice left
 * as it was when one cannot be made (it stops, or a sample fails), for the caller to go a millisecond at a time.
 * `src` holds count samples at most 4 each, and the look-ahead. */
__attribute__((always_inline)) static inline unsigned voice_run(AxState *st, const AxHost *h, Voice *v,
                                                                int32_t *samples, int *error, unsigned count,
                                                                int32_t *src) {
    uint32_t mode = v->src_select, ratio = v->ratio, frac = v->frac, phase, last;
    unsigned made = 0, used, total, k, stop = UINT_MAX, good = UINT_MAX;
    Cursor c, kept;

    *error = AX_OK;
    if (mode == 2) {
        while (made < 32 && v->c.state) {
            int32_t sample;
            if ((*error = decode(st, h, v, &v->c, &sample)) != AX_OK) break;
            if (samples) samples[made] = q15(sample, v->ve) * 2;
            ++made;
            v->ve = (uint16_t)(v->ve + sx(v->ve_delta));
        }
        return made;
    }
    if (mode > 2) { *error = fail(st, AX_ERROR_UNSUPPORTED, mode, "Unknown SRC mode"); return 0; }
    if (!mode) st->warnings |= AX_WARN_POLYPHASE;
    if (ratio > 0x40000u) { *error = fail(st, AX_ERROR_VOICE, ratio, "SRC ratio exceeds 4.0"); return 0; }
    used = (frac + count * ratio) >> 16; /* consumed by the samples */
    last = frac + (count - 1u) * ratio;
    total = (last >> 16) + ((last & 0xFFFFu) ? 2u : 1u); /* read by the last */
    if (total < used) total = used;
    c = v->c;
    kept = c;
    for (k = 0; k < total;) {
        uint32_t a = c.current, n, full = 16u - (a & 15u);
        int header = 0;
        if (k == used) kept = c; /* the cursor where the consumption ends; what follows is read only */
        if (!c.state) break;
        /* A run of decode()'s common case: the frame's nibbles from a on, before the end, in audio RAM, not past
         * `used` (kept is taken there) nor `total`; through the frame's last nibble and the next frame's header
         * when that header lies before the end and in audio RAM, as consume() reads it, else up to the nibble
         * before the last (consume() takes that one). */
        n = full;
        if (n > total - k) n = total - k;
        if (k < used && n > used - k) n = used - k;
        if (n == full) {
            header = a < v->end && v->end - a >= full + 2u && h->aram && (a + full) / 2u < h->aram_size;
            if (!header) n = full - 1u;
        }
        if (v->format == 0 && (a & 15u) >= 2 && n && a < v->end && n <= v->end - a && c.ps < 0x80u &&
            h->aram && (a + n - 1u) / 2u < h->aram_size) {
            const uint8_t *aram = h->aram;
            uint32_t pred = c.ps >> 4, i = 0;
            int32_t c1 = sx(v->coef[pred * 2]), c2 = sx(v->coef[pred * 2 + 1]), scale = 1 << (c.ps & 15u);
            int32_t h1 = sx(c.hist1), h2 = sx(c.hist2), *out = &src[k];
            if ((c1 < 0 ? -c1 : c1) + (c2 < 0 ? -c2 : c2) <= 0x4000) {
                /* The same sum in 32 bits: |nibble scale 2048| <= 2^29 and |c1 h1 + c2 h2| <= 2^14 2^15. */
                int32_t hist[2];
                hist[0] = h1, hist[1] = h2;
                adpcm_run32(out, aram, a, n, (c.ps & 15u) + 11u, c1, c2, hist);
                h1 = hist[0], h2 = hist[1];
                a += n;
                i = n;
            }
            for (; i < n; ++i, ++a) {
                uint8_t b = aram[a / 2u];
                int32_t nibble = (a & 1) ? b & 15 : b >> 4, value;
                int64_t sum;
                if (nibble >= 8) nibble -= 16;
                sum = (int64_t)(nibble * scale) * 2048 + 1024 + (int64_t)c1 * h1 + (int64_t)c2 * h2;
                value = (int32_t)floor_shift(sum, 11);
                value = value > 32767 ? 32767 : value < -32768 ? -32768 : value;
                h2 = h1;
                h1 = value;
                out[i] = value;
            }
            c.hist1 = (uint16_t)h1;
            c.hist2 = (uint16_t)h2;
            for (i = 0; i < 4; ++i) { /* the last four consumed, oldest first */
                unsigned back = 4u - i; /* how many before the run's end */
                c.last[i] = back <= n ? (uint16_t)out[n - back] : c.last[i + n];
            }
            if (header) { /* a is the next frame's header */
                c.ps = aram[a / 2u];
                a += 2;
            }
            c.current = a;
            k += n;
            continue;
        }
        if ((*error = decode(st, h, v, &c, &src[k])) != AX_OK) break;
        ++k;
    }
    if (*error) {
        good = k;
    } else {
        if (k < total || !c.state) stop = k; /* the cursor after `stop` samples has stopped and stays */
        for (; k < total; ++k) src[k] = 0;
        if (used >= total || stop <= used) kept = c;
    }
    phase = frac;
    if (stop == UINT_MAX && good == UINT_MAX) { /* all made: `total` covers every read */
        uint32_t ve = v->ve;
        int32_t delta = sx(v->ve_delta);
        if (samples) { /* else nothing hears them: only the envelope and the phase move on */
            src[total] = 0;
            interpolate(samples, src, phase, ratio, ve, delta, count);
        }
        v->ve = (uint16_t)(ve + count * (uint32_t)delta);
        v->c = kept;
        v->frac = (uint16_t)(phase + count * ratio);
        return count;
    }
    if (count != 32) return 0; /* a whole block: nothing of the voice has changed */
    for (made = 0; made < 32; ++made) {
        uint32_t u = phase >> 16, f = phase & 0xFFFFu, next = phase + ratio;
        int32_t a, b, out;
        if (u >= stop) break;
        if (u + (f ? 2u : 1u) > good || (next >> 16) > good) break;
        a = src[u];
        b = f ? src[u + 1] : a;
        out = a + (int32_t)floor_shift((int64_t)(b - a) * (int32_t)f, 16);
        if (samples) samples[made] = ((out * (int32_t)v->ve) >> 15) * 2; /* q15: |out| <= 2^15, the envelope below 2^16 */
        v->ve = (uint16_t)(v->ve + sx(v->ve_delta));
        phase = next;
    }
    v->c = kept;
    v->frac = (uint16_t)phase;
    return made;
}

static unsigned voice_samples(AxState *st, const AxHost *h, Voice *v, int32_t *samples, int *error) {
    int32_t src[136];
    return voice_run(st, h, v, samples, error, 32, src);
}

/* A block's 160 samples of a voice at once: 1 when all were made, as five calls of voice_samples would have (the
 * same source samples decoded in the same order, each output sample at the same place between two of them, the
 * envelope a step a sample); 0, the voice untouched, when the voice stops or fails within the block, or does not
 * resample. */
__attribute__((noinline)) static unsigned voice_block(AxState *st, const AxHost *h, Voice *v, int32_t *samples) {
    int32_t src[648];
    int error;
    if (v->src_select >= 2 || v->ratio > 0x40000u) return 0;
    return voice_run(st, h, v, samples, &error, 160, src) == 160;
}

/* SOAL_AX_CHECK (ax_check, a measuring aid): each millisecond of a voice also made as the mixer made it before
 * voice_samples, one output sample at a time, with the look-ahead kept on copies of the cursor, and the two compared. */
int ax_check;
unsigned long ax_checked, ax_differ;
typedef struct Lookahead {
    unsigned peeked;
    int32_t ahead[2];
    Cursor after[2];
} Lookahead;
static int resample_reference(AxState *st, const AxHost *h, Voice *v, Lookahead *l, int32_t *out) {
    uint32_t mode = v->src_select, ratio, frac, count;
    int32_t a, b, ignored;
    uint64_t phase;
    if (mode == 2) return consume(st, h, v, &v->c, out);
    if (mode > 2) return fail(st, AX_ERROR_UNSUPPORTED, mode, "Unknown SRC mode");
    if (!mode) st->warnings |= AX_WARN_POLYPHASE;
    ratio = v->ratio; frac = v->frac;
    if (ratio > 0x40000u)
        return fail(st, AX_ERROR_VOICE, ratio, "SRC ratio exceeds 4.0");
    {
        unsigned need = frac ? 2 : 1, n, k;
        while (l->peeked < need) {
            Cursor peek = l->peeked ? l->after[l->peeked - 1] : v->c;
            if (consume(st, h, v, &peek, &l->ahead[l->peeked])) return st->error_code;
            l->after[l->peeked++] = peek;
        }
        a = l->ahead[0];
        b = frac ? l->ahead[1] : a;
        *out = a + (int32_t)floor_shift((int64_t)(b - a) * frac, 16);
        phase = (uint64_t)frac + ratio; count = (uint32_t)(phase >> 16);
        for (n = 0; n < count && v->c.state; ++n) {
            if (n < l->peeked) v->c = l->after[n];
            else if (consume(st, h, v, &v->c, &ignored)) return st->error_code;
        }
        for (k = n; k < l->peeked; ++k) {
            l->ahead[k - n] = l->ahead[k];
            l->after[k - n] = l->after[k];
        }
        l->peeked = l->peeked > n ? l->peeked - n : 0;
    }
    v->frac = (uint16_t)phase;
    return AX_OK;
}
static unsigned voice_samples_reference(AxState *st, const AxHost *h, Voice *v, int32_t *samples, int *error) {
    Lookahead l;
    unsigned made = 0;
    l.peeked = 0;
    *error = AX_OK;
    while (made < 32 && v->c.state) {
        int32_t sample;
        if ((*error = resample_reference(st, h, v, &l, &sample)) != AX_OK) break;
        samples[made++] = q15(sample, v->ve);
        v->ve = (uint16_t)(v->ve + sx(v->ve_delta));
    }
    return made;
}
static int same_cursor(const Cursor *a, const Cursor *b) {
    return a->state == b->state && a->ps == b->ps && a->hist1 == b->hist1 && a->hist2 == b->hist2 &&
           a->last[0] == b->last[0] && a->last[1] == b->last[1] && a->last[2] == b->last[2] &&
           a->last[3] == b->last[3] && a->loop_count == b->loop_count && a->current == b->current;
}

static int enabled(uint16_t ctrl, unsigned bus) {
    switch (bus) {
    case L: case R: return 1;
    case S: return (ctrl & 4) != 0;
    case AL: case AR: return (ctrl & 1) != 0;
    case AS: return (ctrl & 1) && (ctrl & 0x14);
    case BL: case BR: return (ctrl & 0x12) != 0;
    default: return (ctrl & 0x12) && (ctrl & 4);
    }
}
/* (s vol) >> 15 for a doubled sample d = 2 s (voice_samples) and a volume 0 <= vol < 0x8000: floor(d vol / 2^16),
 * which SMULWB gives in one instruction on an ARM with the DSP instructions (the 3DS's ARM11). */
static inline int32_t scale_doubled(int32_t d, int32_t vol) {
#if defined(__arm__) && defined(__ARM_FEATURE_DSP)
    return __builtin_arm_smulwb(d, vol);
#else
    return (int32_t)(((int64_t)d * vol) >> 16);
#endif
}
/* A millisecond's doubled samples of a voice into a bus, at the bus's volume and its ramp; the last sample as mixed kept
 * for the depop. q15(sample, vol) without its clamp: every source sample is a 16-bit value, the resampler stays between
 * two of them and the envelope is at most 0xFFFF, so |sample| < 2^16 and the product's shift < 2^17. A volume of 0 that
 * does not ramp adds nothing; below 0x8000 (a ramp's whole way too) scale_doubled makes the product. */
static void mix_bus(int32_t *restrict out, const int32_t *restrict samples, unsigned made, Voice *v, unsigned bus) {
    uint32_t vol = v->vol[bus];
    int32_t mixed = 0;
    unsigned i;
    if ((v->mixer & 8) && v->vol_delta[bus]) {
        int32_t delta = sx(v->vol_delta[bus]), last = (int32_t)vol + delta * (int32_t)(made - 1);
        if (vol < 0x8000u && last >= 0 && last < 0x8000) { /* the ramp stays below 0x8000 */
            int32_t now = (int32_t)vol;
            for (i = 0; i < made; ++i) {
                mixed = scale_doubled(samples[i], now);
                out[i] = sat_add(out[i], mixed);
                now += delta;
            }
            vol = (uint32_t)now;
        } else {
            for (i = 0; i < made; ++i) {
                mixed = (int32_t)floor_shift((int64_t)samples[i] * (int32_t)vol, 16);
                out[i] = sat_add(out[i], mixed);
                vol = (uint16_t)(vol + delta);
            }
        }
        v->vol[bus] = (uint16_t)vol;
    } else if (vol >= 0x8000u) {
        for (i = 0; i < made; ++i) {
            mixed = (int32_t)floor_shift((int64_t)samples[i] * (int32_t)vol, 16);
            out[i] = sat_add(out[i], mixed);
        }
    } else if (vol) {
        for (i = 0; i < made; ++i) out[i] = sat_add(out[i], scale_doubled(samples[i], (int32_t)vol));
        mixed = scale_doubled(samples[made - 1], (int32_t)vol);
    }
    v->dpop[bus] = (uint16_t)clamp16(mixed);
}
/* Buses a and b (L and R, mixed for every voice) in one pass when both take scale_doubled the whole millisecond: what
 * mix_bus does for each, each sample read once. 0, nothing done, otherwise. */
static int mix_pair(int32_t *restrict out_a, int32_t *restrict out_b, const int32_t *restrict samples, unsigned made,
                    Voice *v, unsigned a, unsigned b) {
    int32_t vol_a = v->vol[a], vol_b = v->vol[b], delta_a = 0, delta_b = 0, mixed_a = 0, mixed_b = 0;
    unsigned i;
    if (v->mixer & 8) delta_a = sx(v->vol_delta[a]), delta_b = sx(v->vol_delta[b]);
    if (vol_a >= 0x8000 || vol_b >= 0x8000 || (!vol_a && !delta_a) || (!vol_b && !delta_b)) return 0;
    if (delta_a || delta_b) {
        int32_t last_a = vol_a + delta_a * (int32_t)(made - 1), last_b = vol_b + delta_b * (int32_t)(made - 1);
        if (last_a < 0 || last_a >= 0x8000 || last_b < 0 || last_b >= 0x8000) return 0;
        for (i = 0; i < made; ++i) {
            int32_t d = samples[i];
            mixed_a = scale_doubled(d, vol_a);
            mixed_b = scale_doubled(d, vol_b);
            out_a[i] = sat_add(out_a[i], mixed_a);
            out_b[i] = sat_add(out_b[i], mixed_b);
            vol_a += delta_a;
            vol_b += delta_b;
        }
        if (delta_a) v->vol[a] = (uint16_t)vol_a;
        if (delta_b) v->vol[b] = (uint16_t)vol_b;
    } else {
        for (i = 0; i < made; ++i) {
            int32_t d = samples[i];
            out_a[i] = sat_add(out_a[i], scale_doubled(d, vol_a));
            out_b[i] = sat_add(out_b[i], scale_doubled(d, vol_b));
        }
        mixed_a = scale_doubled(samples[made - 1], vol_a);
        mixed_b = scale_doubled(samples[made - 1], vol_b);
    }
    v->dpop[a] = (uint16_t)clamp16(mixed_a);
    v->dpop[b] = (uint16_t)clamp16(mixed_b);
    return 1;
}
/* The buses a voice goes to: those it adds to (a volume, or a ramp, which alone changes a volume while the voice is
 * unpacked), returned, and those it leaves as they are, in *zero; a bit a bus. */
static unsigned voice_buses(const Voice *v, unsigned *zero) {
    unsigned bus, active = 0;
    *zero = 0;
    for (bus = 0; bus < 9; ++bus) {
        if (!enabled(v->mixer, bus)) continue;
        if (v->vol[bus] || ((v->mixer & 8) && v->vol_delta[bus])) active |= 1u << bus;
        else *zero |= 1u << bus;
    }
    return active;
}

/* `made` samples of a voice, from sample `at` of the block, into each bus it goes to: L and R, and each auxiliary's,
 * in one pass when mix_pair can. */
static void voice_mix(AxState *st, Voice *v, const int32_t *samples, unsigned made, unsigned at, unsigned active,
                      unsigned zero) {
    unsigned bus, todo = active;
    for (bus = 0; zero >> bus; ++bus) {
        if (zero >> bus & 1) v->dpop[bus] = 0; /* as mix_bus leaves a bus it adds nothing to */
    }
    if ((todo & 3u) == 3u && mix_pair(&st->bus[L][at], &st->bus[R][at], samples, made, v, L, R)) todo &= ~3u;
    if ((todo >> AL & 3u) == 3u && mix_pair(&st->bus[AL][at], &st->bus[AR][at], samples, made, v, AL, AR))
        todo &= ~(3u << AL);
    if ((todo >> BL & 3u) == 3u && mix_pair(&st->bus[BL][at], &st->bus[BR][at], samples, made, v, BL, BR))
        todo &= ~(3u << BL);
    for (bus = 0; todo; ++bus, todo >>= 1) {
        if (todo & 1u) mix_bus(&st->bus[bus][at], samples, made, v, bus);
    }
}

/* MusyX 2.0.0: L/R always mixed; bit0=A; bit1=B; bit2=surround;
 * bit3=all enabled mixer ramps; bit4=DPL2 rear path. Evidence: the initial
 * mixerCtrl assignments, delta checks and HandleDepopVoice in hw_dspctrl.c. */
static int process_voice(AxState *st, const AxHost *h, uint32_t address,
                         uint8_t *mem, uint32_t *next) {
    uint8_t pb[AX_PB_SIZE];
    uint8_t *patch = NULL;
    uint32_t patch_count = 0, patch_pos = 0;
    unsigned ms, i, bus;
    memcpy(pb, mem, sizeof(pb));
    for (ms = 0; ms < 5; ++ms) patch_count += u16(pb + UPDATE + 2 * ms);
    /* patchData is 0x80 bytes in salInitDspCtrl: 32 offset/value pairs. */
    if (patch_count > 32) return fail(st, AX_ERROR_VOICE, address, "Too many PB updates");
    if (patch_count) {
        patch = ram(st, h, u32(pb + UPDATE + 10), patch_count * 4);
        if (!patch) return st->error_code;
    }
    /* Freeze counts/data before a patch can change the UPDATE fields. The voice is unpacked at its first
     * millisecond that plays and packed back at the end, or before a patch: only the samples change it in
     * between (the cursor, frac, ve, the buses' volumes and depops: pack()'s fields), and the checks below
     * read fields the samples leave alone, but the state, which the cursor holds while unpacked. */
    {
        uint16_t counts[5], offsets[32], values[32];
        Voice v;
        int unpacked = 0;
        unsigned active = 0, zero = 0;
        for (ms = 0; ms < 5; ++ms) counts[ms] = u16(pb + UPDATE + 2 * ms);
        for (i = 0; i < patch_count; ++i) {
            offsets[i] = u16(patch + 4 * i); values[i] = u16(patch + 4 * i + 2);
            if (offsets[i] >= AX_PB_SIZE / 2)
                return fail(st, AX_ERROR_VOICE, address, "PB update offset outside PB");
        }
        /* A voice that plays with nothing to change it within the block: its 160 samples at once (voice_block), each
         * bus taking them in order as it would a millisecond at a time. When the voice stops or fails within the block,
         * nothing has been done and the milliseconds below do it. */
        if (!patch_count && u16(pb + STATE) == 1 && !u16(pb + FIR)) {
            int32_t block[160];
            unsigned whole;
            unpack(&v, pb);
            unpacked = 1;
            active = voice_buses(&v, &zero);
            if (ax_check) {
                Voice r = v;
                int32_t reference[160];
                int reference_error = 0;
                unsigned k, got = 0, same = 1;
                for (ms = 0; ms < 5 && !reference_error && got == ms * 32u; ++ms)
                    got += voice_samples_reference(st, h, &r, reference + 32 * ms, &reference_error);
                whole = voice_block(st, h, &v, active ? block : NULL);
                if (whole) { /* else the milliseconds below are checked one by one */
                    ax_checked += 5;
                    for (k = 0; active && k < got && k < 160; ++k) same &= block[k] == reference[k] * 2;
                    if (got != 160 || reference_error || !same || !same_cursor(&v.c, &r.c) || v.frac != r.frac ||
                        v.ve != r.ve)
                        ax_differ += 5;
                }
            } else {
                whole = voice_block(st, h, &v, active ? block : NULL);
            }
            if (whole) {
                if (u16(pb + ITD)) st->warnings |= AX_WARN_ITD;
                if (u16(pb + MIXER) & 16) st->warnings |= AX_WARN_DPL2;
                voice_mix(st, &v, block, 160, 0, active, zero);
                pack(pb, &v);
                unpacked = 0;
                goto packed;
            }
        }
        for (ms = 0; ms < 5; ++ms) {
            unsigned state;
            if (counts[ms] && unpacked) {
                pack(pb, &v);
                unpacked = 0;
            }
            for (i = 0; i < counts[ms]; ++i, ++patch_pos)
                put16(pb + offsets[patch_pos] * 2, values[patch_pos]);
            state = unpacked ? v.c.state : u16(pb + STATE);
            if (state > 1)
                return fail(st, AX_ERROR_VOICE, address, "Invalid voice state");
            if (u16(pb + FIR))
                return fail(st, AX_ERROR_UNSUPPORTED, address, "FIR is not used by MusyX 2.0.0");
            if (u16(pb + ITD)) st->warnings |= AX_WARN_ITD;
            if (u16(pb + MIXER) & 16) st->warnings |= AX_WARN_DPL2;
            if (!state) continue; /* no sample of this millisecond changes anything */
            {
                /* The millisecond's samples first, then each bus they go to (L and R, and each auxiliary's, in one
                 * pass when mix_pair can); a voice that adds to no bus makes none. A voice stops only
                 * by consuming its end, so the samples made are the first `made` of the 32; a bus
                 * takes them in order, as it would sample by sample. An error stops after the
                 * samples before it are mixed, as it did sample by sample. */
                /* adsrHandle supplies one delta per OUTPUT sample. Ramps use 16-bit modular
                 * addition, as PB halfword arithmetic (voice_samples). */
                int32_t samples[32];
                unsigned made;
                int error;
                if (!unpacked) {
                    /* The buses the voice goes to: those it adds to (a volume, or a ramp, which alone changes a
                     * volume while the voice is unpacked) and those it leaves as they are. */
                    unpack(&v, pb);
                    unpacked = 1;
                    active = voice_buses(&v, &zero);
                }
                if (ax_check) {
                    Voice r = v;
                    int32_t reference[32];
                    int reference_error;
                    unsigned reference_made = voice_samples_reference(st, h, &r, reference, &reference_error);
                    unsigned k, same = 1;
                    made = voice_samples(st, h, &v, active ? samples : NULL, &error);
                    ax_checked++;
                    for (k = 0; active && k < made && k < reference_made; ++k) same &= samples[k] == reference[k] * 2;
                    if (made != reference_made || error != reference_error || !same ||
                        (!error && (!same_cursor(&v.c, &r.c) || v.frac != r.frac || v.ve != r.ve)))
                        ax_differ++;
                } else {
                    made = voice_samples(st, h, &v, active ? samples : NULL, &error);
                }
                if (made) voice_mix(st, &v, samples, made, ms * 32, active, zero);
                if (error) return error;
            }
        }
        if (unpacked) pack(pb, &v);
    packed:;
    }
    /* Whole PB transfer also preserves pointers, counts, coefficients and
     * the CPU's fields; updates to any valid word are visible on writeback. */
    /* currHi/Lo is the DMA writeback address. MusyX sets it to this PB in
     * salInitDspCtrl. Honour it even when a test supplies a distinct target. */
    mem = ram(st, h, u32(pb + 4), AX_PB_SIZE);
    if (!mem) return st->error_code;
    *next = u32(pb + NEXT);
    memcpy(mem, pb, sizeof(pb)); return AX_OK;
}
static int process(AxState *st, const AxHost *h) {
    uint32_t a = st->pb_address, seen[256], n = 0, i;
    while (a) {
        uint8_t *p;
        if ((a & 1) || n == 256)
            return fail(st, AX_ERROR_LIMIT, a, "Unaligned PB or more than 256 voices");
        for (i = 0; i < n; ++i)
            if (seen[i] == a) return fail(st, AX_ERROR_LIST, a, "Cyclic PB list");
        seen[n++] = a;
        p = ram(st, h, a, AX_PB_SIZE);
        if (!p) return st->error_code;
        if (process_voice(st, h, a, p, &a)) return st->error_code;
        ++st->voices;
    }
    return AX_OK;
}

static int setup(AxState *st, const AxHost *h, uint32_t a) {
    uint8_t *p = ram(st, h, a, AX_SPB_SIZE);
    unsigned b, i;
    if (!p) return st->error_code;
    /* DoDepopFade already computed the ramp's start and signed delta for
     * each bus. SETUP seeds all accumulators; SPB is input-only here. */
    for (b = 0; b < 9; ++b) {
        int32_t start = s32(p + b * 6), delta = s16(p + b * 6 + 4);
        if (!delta) {
            for (i = 0; i < AX_SAMPLES; ++i) st->bus[b][i] = start;
            continue;
        }
        for (i = 0; i < AX_SAMPLES; ++i)
            st->bus[b][i] = clamp32((int64_t)start + (int64_t)i * delta);
    }
    st->pb_address = 0; return AX_OK;
}
static int download(AxState *st, const AxHost *h, uint32_t a,
                     uint16_t main_vol, uint16_t a_vol, uint16_t b_vol) {
    uint8_t *p = ram(st, h, a, AX_SAMPLES * 12);
    unsigned ch, i;
    if (!p) return st->error_code;
    /* q15(v, 0) is 0, which add() leaves; q15(v, 0x8000) is v. */
    for (ch = 0; ch < 3; ++ch) {
        const uint16_t volumes[3] = {main_vol, a_vol, b_vol};
        const unsigned buses[3] = {ch, AL + ch, BL + ch};
        unsigned k;
        for (k = 0; k < 3; ++k) {
            int32_t *bus = st->bus[buses[k]];
            if (!volumes[k]) continue;
            if (volumes[k] == 0x8000) {
                for (i = 0; i < AX_SAMPLES; ++i) add(&bus[i], s32(p + (ch * AX_SAMPLES + i) * 4));
            } else {
                for (i = 0; i < AX_SAMPLES; ++i) add(&bus[i], q15(s32(p + (ch * AX_SAMPLES + i) * 4), volumes[k]));
            }
        }
    }
    return AX_OK;
}
static int upload(AxState *st, const AxHost *h, uint32_t a) {
    uint8_t *p = ram(st, h, a, AX_SAMPLES * 12);
    unsigned ch, i;
    if (!p) return st->error_code;
    for (ch = 0; ch < 3; ++ch)
        for (i = 0; i < AX_SAMPLES; ++i)
            put32(p + (ch * AX_SAMPLES + i) * 4, (uint32_t)st->bus[ch][i]);
    return AX_OK;
}
static int aux(AxState *st, const AxHost *h, uint32_t send, uint32_t ret,
                unsigned first, int rear) {
    unsigned channels = rear ? 2 : 3, ch, i;
    uint8_t *dst = ram(st, h, send, channels * AX_SAMPLES * 4);
    uint8_t *src;
    int32_t returns[3][AX_SAMPLES];
    if (!dst) return st->error_code;
    src = ram(st, h, ret, channels * AX_SAMPLES * 4);
    if (!src) return st->error_code;
    /* Snapshot first so even aliasing send/return addresses are bounded and
     * deterministic. They are different slots in the CPU's triple buffer. */
    for (ch = 0; ch < channels; ++ch)
        for (i = 0; i < AX_SAMPLES; ++i)
            returns[ch][i] = s32(src + (ch * AX_SAMPLES + i) * 4);
    for (ch = 0; ch < channels; ++ch)
        for (i = 0; i < AX_SAMPLES; ++i)
            put32(dst + (ch * AX_SAMPLES + i) * 4, (uint32_t)st->bus[first + ch][i]);
    for (i = 0; i < AX_SAMPLES; ++i) {
        if (!rear) {
            for (ch = 0; ch < channels; ++ch) add(&st->bus[ch][i], returns[ch][i]);
        } else {
            /* Approximate DPL2 matrix for delayed rear L/R. Inferred from
             * salCalcVolume using AuxBL/R as rear channels. NOT a verified
             * implementation of AX's special MIX_AUXB_LR DSP routine. */
            int32_t rl = returns[0][i], rr = returns[1][i];
            add(&st->bus[L][i], clamp32(-floor_shift((int64_t)rl * 28378 + (int64_t)rr * 16384, 15)));
            add(&st->bus[R][i], clamp32(floor_shift((int64_t)rl * 16384 + (int64_t)rr * 28378, 15)));
        }
    }
    if (rear) st->warnings |= AX_WARN_DPL2;
    return AX_OK;
}
static int opposite(AxState *st, const AxHost *h, uint32_t a) {
    uint8_t *p = ram(st, h, a, AX_SAMPLES * 4);
    unsigned i;
    if (!p) return st->error_code;
    /* AX SET_OPPOSITE_LR: previous frame's surround with opposite polarity
     * in the fronts. This starts the final master accumulator from scratch. */
    memset(st->bus, 0, sizeof(st->bus));
    for (i = 0; i < AX_SAMPLES; ++i) {
        st->bus[L][i] = s32(p + i * 4);
        st->bus[R][i] = clamp32(-(int64_t)st->bus[L][i]);
    }
    st->pb_address = 0; return AX_OK;
}
static int output(AxState *st, const AxHost *h, uint32_t surround, uint32_t out) {
    uint8_t *s = ram(st, h, surround, AX_SAMPLES * 4);
    uint8_t *p;
    unsigned i;
    if (!s) return st->error_code;
    p = ram(st, h, out, AX_SAMPLES * 4);
    if (!p) return st->error_code;
    for (i = 0; i < AX_SAMPLES; ++i) {
        /* Console/AX convention chosen here: R then L, both BE s16.
         * This is explicit so the host sink can swap to its L/R convention.
         * No 32-to-48 kHz conversion: that belongs to the host audio sink. */
        put16(p + i * 4, (uint16_t)clamp16(st->bus[R][i]));
        put16(p + i * 4 + 2, (uint16_t)clamp16(st->bus[L][i]));
        put32(s + i * 4, (uint32_t)st->bus[S][i]);
    }
    return AX_OK;
}

void ax_init(AxState *st) { if (st) memset(st, 0, sizeof(*st)); }

int ax_run(AxState *st, const AxHost *h, uint32_t address, uint32_t size) {
    uint8_t *block;
    uint32_t pos = 0, blocks = 0;
    if (!st) return AX_ERROR_ARGUMENT;
    st->error_code = AX_OK; st->error_address = 0; st->message[0] = 0;
    st->warnings = st->voices = st->commands = st->pb_address = 0;
    if (!h || !h->ram) return fail(st, AX_ERROR_ARGUMENT, address, "Missing RAM callback");
load_block:
    /* salBuildCommandList rounds transfer sizes to four bytes and MORE
     * supplies the following block's byte count in its fourth halfword. */
    if ((address & 1) || size < 2 || size > 65535 || (size & 1))
        return fail(st, AX_ERROR_LIST, address, "Invalid command block size/alignment");
    if (++blocks > 256) return fail(st, AX_ERROR_LIMIT, address, "Too many MORE blocks");
    block = ram(st, h, address, size);
    if (!block) return st->error_code;
    while (pos + 2 <= size) {
        uint32_t a = 0, b = 0;
        uint16_t cmd = u16(block + pos);
        unsigned words;
        if (++st->commands > 8192)
            return fail(st, AX_ERROR_LIMIT, address + pos, "Command budget exceeded");
        switch (cmd) {
        case 0: case 2: case 6: case 9: case 17: words = 3; break;
        case 1: words = 6; break;
        case 3: case 15: words = 1; break;
        case 4: case 5: case 14: case 16: words = 5; break;
        case 13: words = 4; break;
        default: return fail(st, AX_ERROR_LIST, address + pos, "Unknown command");
        }
        if (words * 2 > size - pos)
            return fail(st, AX_ERROR_LIST, address + pos, "Truncated command");
        if (words >= 3) a = u32(block + pos + 2);
        if (words >= 5) b = u32(block + pos + 6);
        switch (cmd) {
        case 0: setup(st, h, a); break;
        case 1: download(st, h, a, u16(block + pos + 6), u16(block + pos + 8), u16(block + pos + 10)); break;
        case 2: st->pb_address = a; break;
        case 3: process(st, h); break;
        case 4: aux(st, h, a, b, AL, 0); break;
        case 5: aux(st, h, a, b, BL, 0); break;
        case 6: upload(st, h, a); break;
        case 9: download(st, h, a, 0x8000, 0, 0); break;
        case 13:
            size = u16(block + pos + 6); address = a; pos = 0; goto load_block;
        case 14: output(st, h, a, b); break;
        case 15: ++st->frames; return AX_OK;
        case 16: aux(st, h, a, b, BL, 1); break;
        case 17: opposite(st, h, a); break;
        }
        if (st->error_code) return st->error_code;
        pos += words * 2;
    }
    return fail(st, AX_ERROR_LIST, address + pos, "Block ends without END or MORE");
}
