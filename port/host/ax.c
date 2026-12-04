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

static uint16_t u16(const uint8_t *p) {
    return (uint16_t)((uint16_t)p[0] * 256u + p[1]);
}
static uint32_t u32(const uint8_t *p) {
    return ((uint32_t)u16(p) << 16) | u16(p + 2);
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
    p[0] = (uint8_t)(v >> 8); p[1] = (uint8_t)v;
}
static void put32(uint8_t *p, uint32_t v) {
    put16(p, (uint16_t)(v >> 16)); put16(p + 2, (uint16_t)v);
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
static void add(int32_t *dst, int32_t value) {
    int32_t sum;
    /* clamp32 of the exact sum: an overflow has the sign of value */
    if (__builtin_add_overflow(*dst, value, &sum)) sum = value > 0 ? INT32_MAX : INT32_MIN;
    *dst = sum;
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
    /* The resampler's look-ahead: the next `peeked` samples decoded from c, and the cursor after
     * each. Decoding is deterministic, so they stand until c moves; not kept past a millisecond. */
    unsigned peeked;
    int32_t ahead[2];
    Cursor after[2];
} Voice;

static int32_t sx(uint16_t v) {
    return v < 0x8000u ? (int32_t)v : (int32_t)v - 65536;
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
    v->peeked = 0;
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
static int consume(AxState *st, const AxHost *h, const Voice *p, Cursor *c, int32_t *sample) {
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
     * fallback SRC below peeks on a copy; peeking never changes loop counts. */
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

/* Independent linear interpolation, also the deliberate polyphase fallback.
 * ca is the next source sample and frac is its fractional displacement.
 * Decode A/B on a copy, then consume floor(frac+ratio) samples on the real PB.
 * This avoids speculative cursor/streamLoopCnt changes, hidden per-voice
 * caches, and a discontinuity when one frame ends in the middle of a sample.
 * It has no artificial startup delay; AX's ROM filter history is not emulated. */
static int resample(AxState *st, const AxHost *h, Voice *v, int32_t *out) {
    uint32_t mode = v->src_select, ratio, frac, count;
    int32_t a, b, ignored;
    uint64_t phase;
    if (mode == 2) return consume(st, h, v, &v->c, out);
    if (mode > 2) return fail(st, AX_ERROR_UNSUPPORTED, mode, "Unknown SRC mode");
    if (!mode) st->warnings |= AX_WARN_POLYPHASE;
    ratio = v->ratio; frac = v->frac;
    /* hwSetPitch clamps below 4.0 (hardware.c). Bound work on corrupt PBs. */
    if (ratio > 0x40000u)
        return fail(st, AX_ERROR_VOICE, ratio, "SRC ratio exceeds 4.0");
    {
        /* The peek decodes on a copy of the cursor: one sample, two when frac is not zero. What it
         * decoded is kept (Voice.ahead), and the real consumption that follows takes its cursors
         * from there, as decoding the same samples again would give them. */
        unsigned need = frac ? 2 : 1, n, k;
        while (v->peeked < need) {
            Cursor peek = v->peeked ? v->after[v->peeked - 1] : v->c;
            if (consume(st, h, v, &peek, &v->ahead[v->peeked])) return st->error_code;
            v->after[v->peeked++] = peek;
        }
        a = v->ahead[0];
        b = frac ? v->ahead[1] : a;
        *out = a + (int32_t)floor_shift((int64_t)(b - a) * frac, 16);
        phase = (uint64_t)frac + ratio; count = (uint32_t)(phase >> 16);
        for (n = 0; n < count && v->c.state; ++n) {
            if (n < v->peeked) v->c = v->after[n];
            else if (consume(st, h, v, &v->c, &ignored)) return st->error_code;
        }
        /* what is left of the look-ahead, from the cursor reached */
        for (k = n; k < v->peeked; ++k) {
            v->ahead[k - n] = v->ahead[k];
            v->after[k - n] = v->after[k];
        }
        v->peeked = v->peeked > n ? v->peeked - n : 0;
    }
    v->frac = (uint16_t)phase;
    return AX_OK;
}

/* MusyX 2.0.0: L/R always mixed; bit0=A; bit1=B; bit2=surround;
 * bit3=all enabled mixer ramps; bit4=DPL2 rear path. Evidence: the initial
 * mixerCtrl assignments, delta checks and HandleDepopVoice in hw_dspctrl.c. */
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
    /* Freeze counts/data before a patch can change the UPDATE fields. */
    {
        uint16_t counts[5], offsets[32], values[32];
        for (ms = 0; ms < 5; ++ms) counts[ms] = u16(pb + UPDATE + 2 * ms);
        for (i = 0; i < patch_count; ++i) {
            offsets[i] = u16(patch + 4 * i); values[i] = u16(patch + 4 * i + 2);
            if (offsets[i] >= AX_PB_SIZE / 2)
                return fail(st, AX_ERROR_VOICE, address, "PB update offset outside PB");
        }
        for (ms = 0; ms < 5; ++ms) {
            for (i = 0; i < counts[ms]; ++i, ++patch_pos)
                put16(pb + offsets[patch_pos] * 2, values[patch_pos]);
            if (u16(pb + STATE) > 1)
                return fail(st, AX_ERROR_VOICE, address, "Invalid voice state");
            if (u16(pb + FIR))
                return fail(st, AX_ERROR_UNSUPPORTED, address, "FIR is not used by MusyX 2.0.0");
            if (u16(pb + ITD)) st->warnings |= AX_WARN_ITD;
            if (u16(pb + MIXER) & 16) st->warnings |= AX_WARN_DPL2;
            if (!u16(pb + STATE)) continue; /* no sample of this millisecond changes anything */
            {
                /* The millisecond's samples first, then each bus they go to. A voice stops only
                 * by consuming its end, so the samples made are the first `made` of the 32; a bus
                 * takes them in order, as it would sample by sample. An error stops after the
                 * samples before it are mixed, as it did sample by sample. */
                Voice v;
                int32_t samples[32];
                unsigned made = 0;
                int error = AX_OK;
                unpack(&v, pb);
                while (made < 32 && v.c.state) {
                    int32_t sample;
                    if ((error = resample(st, h, &v, &sample)) != AX_OK) break;
                    samples[made++] = q15(sample, v.ve);
                    /* adsrHandle supplies one delta per OUTPUT sample. Ramps
                     * use 16-bit modular addition, as PB halfword arithmetic. */
                    v.ve = (uint16_t)(v.ve + sx(v.ve_delta));
                }
                for (bus = 0; bus < 9 && made; ++bus) {
                    int32_t *out = &st->bus[bus][ms * 32];
                    uint16_t vol = v.vol[bus];
                    int32_t mixed = 0;
                    if (!enabled(v.mixer, bus)) continue;
                    for (i = 0; i < made; ++i) {
                        /* q15(samples[i], vol) without its clamp: every source sample is a
                         * 16-bit value, the resampler stays between two of them and the
                         * envelope is at most 0xFFFF, so |samples[i]| < 2^16 and this < 2^17. */
                        mixed = (int32_t)floor_shift((int64_t)samples[i] * vol, 15);
                        add(&out[i], mixed);
                        if (v.mixer & 8) vol = (uint16_t)(vol + sx(v.vol_delta[bus]));
                    }
                    v.vol[bus] = vol;
                    v.dpop[bus] = (uint16_t)clamp16(mixed);
                }
                if (error) return error;
                pack(pb, &v);
            }
        }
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
    for (ch = 0; ch < 3; ++ch)
        for (i = 0; i < AX_SAMPLES; ++i) {
            int32_t v = s32(p + (ch * AX_SAMPLES + i) * 4);
            add(&st->bus[ch][i], q15(v, main_vol));
            add(&st->bus[AL + ch][i], q15(v, a_vol));
            add(&st->bus[BL + ch][i], q15(v, b_vol));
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
