/* MusyX's high-quality reverb (extern/musyx/src/musyx/runtime/StdReverb/reverb.c, ReverbHICallback) in host code
 * (SOAL_REVERB_NATIVE, default 1). The same arithmetic in the same order, on the same structures in the console's
 * memory: the work's fields keep the console's byte order (reverb.c's own code makes and changes them), but the
 * delay lines' and pre-delay lines' samples are read and written only here (reverb.c allocates them filled with
 * zeros and never reads them), so they are kept in this program's byte order. As guest code it took ~60,000
 * instructions a buffer: each sample went through six delay-line calls and every field was byte-swapped.
 *
 * A channel whose input is silent and whose state is all zeros gives silence and keeps its zeros: then only its
 * positions move on. The state is known to be zeros once every line has been written zeros for a whole turn (and
 * the input was silent as long as the pre-delay holds). The signs of zeros are not kept then, which no output
 * shows (no sum or product with a zero gives another number for either sign).
 *
 * SOAL_REVERB_CHECK=1, a measuring aid: every buffer is given a test signal (noise, then long silences), run by the
 * guest's code and then, from the same state (its lines turned to this program's byte order and back), here; the
 * samples, the work and the lines are compared, zeros' signs apart, and the differences logged. The lines stay in
 * the console's byte order between buffers, as the guest keeps them. The sound is the test signal's. */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

/* _SND_REVHI_DELAYLINE and _SND_REVHI_WORK (musyx.h), offsets in bytes. */
enum {
    LINE_IN = 0, LINE_OUT = 4, LINE_LENGTH = 8, LINE_INPUTS = 12, LINE_LAST = 16, LINE_SIZE = 20,
    WORK_AP = 0, WORK_C = 9 * LINE_SIZE, WORK_ALLPASS = 18 * LINE_SIZE, WORK_COMB = WORK_ALLPASS + 4,
    WORK_LP = WORK_COMB + 36, WORK_LEVEL = WORK_LP + 12, WORK_DAMPING = WORK_LEVEL + 4,
    WORK_PREDELAY_TIME = WORK_DAMPING + 4, WORK_CROSSTALK = WORK_PREDELAY_TIME + 4,
    WORK_PREDELAY_LINE = WORK_CROSSTALK + 4, WORK_PREDELAY_PTR = WORK_PREDELAY_LINE + 12, WORK_SIZE = WORK_PREDELAY_PTR + 12
};

#define SAMPLES 160
#define INLINE static inline __attribute__((always_inline))

typedef struct Line {
    uint8_t *at;
    float *inputs;
    int32_t in, out, length;
    float last;
} Line;

INLINE float be_float(const void *p)
{
    uint32_t bits = be32(p);
    float f;
    memcpy(&f, &bits, 4);
    return f;
}

INLINE void put_be_float(void *p, float f)
{
    uint32_t bits;
    memcpy(&bits, &f, 4);
    put_be32(p, bits);
}

INLINE uint32_t bits_of(float f)
{
    uint32_t bits;
    memcpy(&bits, &f, 4);
    return bits;
}

INLINE int32_t be_s32(const uint8_t *p) { return (int32_t)be32(p); }

static int line_load(Line *l, uint8_t *at)
{
    l->at = at;
    l->in = be_s32(at + LINE_IN);
    l->out = be_s32(at + LINE_OUT);
    l->length = be_s32(at + LINE_LENGTH);
    l->inputs = (float *)(void *)port_ram(be32(at + LINE_INPUTS), (uint32_t)l->length);
    l->last = be_float(at + LINE_LAST);
    return l->inputs != NULL && l->length > 0 && !(l->length & 3) && l->in >= 0 && l->in < l->length &&
           l->out >= 0 && l->out < l->length;
}

static void line_store(const Line *l)
{
    put_be32(l->at + LINE_IN, (uint32_t)l->in);
    put_be32(l->at + LINE_OUT, (uint32_t)l->out);
    put_be_float(l->at + LINE_LAST, l->last);
}

/* DLwriteSample: the bits written, sign apart, when `track`. */
INLINE uint32_t line_write(Line *l, float sample, const int track)
{
    l->inputs[l->in / (int32_t)sizeof(float)] = sample;
    l->in += sizeof(float);
    if (l->in >= l->length) l->in = 0;
    return track ? bits_of(sample) << 1 : 0;
}

/* DLreadSample */
INLINE float line_read(Line *l)
{
    float sample = l->inputs[l->out / (int32_t)sizeof(float)];
    l->out += sizeof(float);
    if (l->out >= l->length) l->out = 0;
    l->last = sample;
    return sample;
}

typedef struct Channel {
    Line comb[3], pass[3];
    float coef[3], all, damping, lp, damp_wet, damp_dry;
    float *pre, *pre_line, *pre_end, *pre_start;
    uint32_t pre_guest;
    int32_t pre_time;
} Channel;

static int channel_load(Channel *c, uint8_t *work, int k)
{
    float level = be_float(work + WORK_LEVEL);
    int i;

    for (i = 0; i < 3; i++) {
        if (!line_load(&c->comb[i], work + WORK_C + (3 * k + i) * LINE_SIZE)) return 0;
        if (!line_load(&c->pass[i], work + WORK_AP + (3 * k + i) * LINE_SIZE)) return 0;
        c->coef[i] = be_float(work + WORK_COMB + 4 * (3 * k + i));
    }
    c->all = be_float(work + WORK_ALLPASS);
    c->damping = be_float(work + WORK_DAMPING);
    c->lp = be_float(work + WORK_LP + 4 * k);
    c->damp_wet = level * 0.6f;
    c->damp_dry = 0.6f - c->damp_wet;
    c->pre_time = be_s32(work + WORK_PREDELAY_TIME);
    c->pre = c->pre_line = c->pre_end = c->pre_start = NULL;
    c->pre_guest = 0;
    if (c->pre_time != 0) {
        if (c->pre_time < 0) return 0;
        c->pre_line = (float *)(void *)port_ram(be32(work + WORK_PREDELAY_LINE + 4 * k), (uint32_t)c->pre_time * 4);
        c->pre_guest = be32(work + WORK_PREDELAY_PTR + 4 * k);
        c->pre = c->pre_start = (float *)(void *)port_ram(c->pre_guest, 4);
        if (!c->pre_line || !c->pre || c->pre < c->pre_line || c->pre >= c->pre_line + c->pre_time) return 0;
        c->pre_end = c->pre_line + c->pre_time;
    }
    return 1;
}

static void channel_store(const Channel *c, uint8_t *work, int k)
{
    int i;

    for (i = 0; i < 3; i++) {
        line_store(&c->comb[i]);
        line_store(&c->pass[i]);
    }
    put_be_float(work + WORK_LP + 4 * k, c->lp);
    if (c->pre) {
        put_be32(work + WORK_PREDELAY_PTR + 4 * k, c->pre_guest + (uint32_t)((uint8_t *)c->pre - (uint8_t *)c->pre_start));
    }
}

/* HandleReverb on one channel's 160 samples (`samples`, big-endian words): the bits written into the lines, signs
 * apart, when `track`. */
INLINE uint32_t channel_run(Channel *c, uint8_t *samples, const int track)
{
    Line *comb = c->comb, *pass = c->pass;
    float all = c->all, lp = c->lp, *pre = c->pre;
    uint32_t written = 0;
    int i;

    for (i = 0; i < SAMPLES; i++) {
        float sample = (float)be_s32(samples + 4 * i), delayed = sample, c0, c1, c2, sum, last, input, low, out;

        if (pre) { /* HandlePreDelay */
            delayed = *pre;
            *pre = sample;
            if (++pre >= c->pre_end) pre = c->pre_line;
        }
        written |= line_write(&comb[0], c->coef[0] * comb[0].last + delayed, track);
        written |= line_write(&comb[1], c->coef[1] * comb[1].last + delayed, track);
        written |= line_write(&comb[2], c->coef[2] * comb[2].last + delayed, track);
        c0 = line_read(&comb[0]);
        c1 = line_read(&comb[1]);
        c2 = line_read(&comb[2]);
        sum = c0 + c1 + c2;

        last = pass[0].last;
        input = all * last + sum;
        written |= line_write(&pass[0], input, track);
        low = last - all * input;
        line_read(&pass[0]);

        last = pass[1].last;
        input = all * last + low;
        written |= line_write(&pass[1], input, track);
        low = last - all * input;
        line_read(&pass[1]);

        low *= 0.3f;
        lp = c->damping * lp + low;

        last = pass[2].last;
        input = all * last + lp;
        written |= line_write(&pass[2], input, track);
        out = last - all * input;
        line_read(&pass[2]);

        put_be32(samples + 4 * i, (uint32_t)(int32_t)(c->damp_dry * sample + c->damp_wet * out));
    }
    c->lp = lp;
    c->pre = pre;
    return written;
}

/* A silent buffer through a state of zeros: the positions move on by a buffer, the rest stays. */
static void channel_skip(Channel *c)
{
    int i;

    for (i = 0; i < 6; i++) {
        Line *l = i < 3 ? &c->comb[i] : &c->pass[i - 3];
        l->in = (l->in + SAMPLES * 4) % l->length;
        l->out = (l->out + SAMPLES * 4) % l->length;
        l->last = 0.0f;
    }
    if (c->pre) c->pre = c->pre_line + (c->pre - c->pre_line + SAMPLES) % c->pre_time;
}

/* For each channel: the work it belongs to, and how many samples running its input was silent and its lines were
 * written zeros only. */
static struct {
    uint32_t work, quiet;
} channels[3];
static uint32_t skipped, run;

static void reverb_channel(uint8_t *samples, uint8_t *work, uint32_t work_guest, int k)
{
    Channel c;
    uint32_t input = 0, longest = 0;
    int i;

    if (!channel_load(&c, work, k)) return;
    for (i = 0; i < SAMPLES; i++) input |= be32(samples + 4 * i);
    if (channels[k].work != work_guest) channels[k].work = work_guest, channels[k].quiet = 0;
    if (input) {
        channel_run(&c, samples, 0);
        channels[k].quiet = 0;
    } else {
        for (i = 0; i < 3; i++) {
            if ((uint32_t)c.comb[i].length / 4 > longest) longest = (uint32_t)c.comb[i].length / 4;
            if ((uint32_t)c.pass[i].length / 4 > longest) longest = (uint32_t)c.pass[i].length / 4;
        }
        if ((uint32_t)c.pre_time > longest) longest = (uint32_t)c.pre_time;
        if (channels[k].quiet >= longest && (bits_of(c.lp) << 1) == 0) {
            channel_skip(&c); /* the output is the input: zeros */
            skipped++;
        } else if (channel_run(&c, samples, 1) == 0) {
            if (channels[k].quiet < 0x40000000u) channels[k].quiet += SAMPLES;
        } else {
            channels[k].quiet = 0;
        }
    }
    run++;
    channel_store(&c, work, k);
}

/* DoCrossTalk */
static void cross_talk(uint8_t *a, uint8_t *b, float start, float end)
{
    int i;

    for (i = 0; i < SAMPLES; i++) {
        float x = (float)be_s32(a + 4 * i), y = (float)be_s32(b + 4 * i);
        put_be32(a + 4 * i, (uint32_t)(int32_t)(x * end + y * start));
        put_be32(b + 4 * i, (uint32_t)(int32_t)(x * start + y * end));
    }
}

static void reverb(uint8_t *l, uint8_t *r, uint8_t *s, uint8_t *work, uint32_t work_guest)
{
    float crosstalk = be_float(work + WORK_CROSSTALK);

    if (crosstalk != 0.0f) cross_talk(l, r, crosstalk * 0.5f, 1.0f - crosstalk * 0.5f);
    reverb_channel(l, work, work_guest, 0);
    reverb_channel(r, work, work_guest, 1);
    reverb_channel(s, work, work_guest, 2);
}

/* -- the check (SOAL_REVERB_CHECK) -- */

extern void ReverbHICallback(int32_t *left, int32_t *right, int32_t *surround, void *rev);

typedef struct Region {
    uint8_t *at;
    uint32_t size;
} Region;

/* The memory a reverb reads and writes: the three buffers, the work, its 18 lines and 3 pre-delay lines. */
static unsigned regions_of(Region *out, uint8_t *l, uint8_t *r, uint8_t *s, uint8_t *work)
{
    unsigned n = 0, i;
    int32_t pre_time = be_s32(work + WORK_PREDELAY_TIME);

    out[n++] = (Region){l, SAMPLES * 4};
    out[n++] = (Region){r, SAMPLES * 4};
    out[n++] = (Region){s, SAMPLES * 4};
    out[n++] = (Region){work, WORK_SIZE};
    for (i = 0; i < 18; i++) {
        uint8_t *line = work + i * LINE_SIZE;
        uint32_t length = be32(line + LINE_LENGTH);
        uint8_t *inputs = port_ram(be32(line + LINE_INPUTS), length);
        if (inputs) out[n++] = (Region){inputs, length};
    }
    for (i = 0; pre_time > 0 && i < 3; i++) {
        uint8_t *line = port_ram(be32(work + WORK_PREDELAY_LINE + 4 * i), (uint32_t)pre_time * 4);
        if (line) out[n++] = (Region){line, (uint32_t)pre_time * 4};
    }
    return n;
}

static uint8_t *save(const Region *regions, unsigned n)
{
    uint32_t total = 0;
    uint8_t *copy, *p;
    unsigned i;

    for (i = 0; i < n; i++) total += regions[i].size;
    p = copy = malloc(total ? total : 1);
    if (!copy) return NULL;
    for (i = 0; i < n; i++) memcpy(p, regions[i].at, regions[i].size), p += regions[i].size;
    return copy;
}

static void restore(const Region *regions, unsigned n, const uint8_t *copy)
{
    unsigned i;

    for (i = 0; i < n; i++) memcpy(regions[i].at, copy, regions[i].size), copy += regions[i].size;
}

static int checking_guest;
static struct {
    uint32_t buffers, differ, since;
} check;

/* The lines' samples (regions 4 on) between the console's byte order and this program's. */
static void swap_lines(const Region *regions, unsigned n)
{
    unsigned i, j;

    for (i = 4; i < n; i++) {
        for (j = 0; j + 4 <= regions[i].size; j += 4) {
            uint32_t v;
            memcpy(&v, regions[i].at + j, 4);
            v = __builtin_bswap32(v);
            memcpy(regions[i].at + j, &v, 4);
        }
    }
}

/* Two big-endian words the same, or both zeros of either sign (the work's positions are never 0x80000000). */
static int word_same(const uint8_t *a, const uint8_t *b)
{
    uint32_t x = be32(a), y = be32(b);

    return x == y || ((x << 1) == 0 && (y << 1) == 0);
}

static void reverb_check(uint8_t *l, uint8_t *r, uint8_t *s, uint8_t *work, uint32_t work_guest)
{
    static uint32_t seed = 12345;
    Region regions[32];
    unsigned n, i, k, bad = 0;
    uint8_t *before, *guest;
    const uint8_t *g;
    /* the test signal: noise of about 16 bits for 256 buffers, then 3,840 silent ones (long enough for the tail to
     * fall to zeros, so that the silent channels are skipped) */
    int quiet = check.buffers % 4096 >= 256;

    for (k = 0; k < 3; k++) {
        uint8_t *buffer = k == 0 ? l : k == 1 ? r : s;
        for (i = 0; i < SAMPLES; i++) {
            seed = seed * 1103515245u + 12345u;
            put_be32(buffer + 4 * i, quiet ? 0 : (uint32_t)((int32_t)seed >> 14));
        }
    }
    n = regions_of(regions, l, r, s, work);
    before = save(regions, n);
    if (!before) return;
    checking_guest = 1;
    ReverbHICallback((int32_t *)(void *)l, (int32_t *)(void *)r, (int32_t *)(void *)s, work);
    checking_guest = 0;
    guest = save(regions, n);
    restore(regions, n, before);
    swap_lines(regions, n);
    reverb(l, r, s, work, work_guest);
    swap_lines(regions, n);
    if (guest) {
        for (i = 0, g = guest; i < n; g += regions[i].size, i++) {
            uint32_t at;
            if (memcmp(regions[i].at, g, regions[i].size) == 0) continue;
            for (at = 0; at + 4 <= regions[i].size; at += 4) {
                if (i < 3 ? memcmp(regions[i].at + at, g + at, 4) != 0 : !word_same(regions[i].at + at, g + at)) break;
            }
            if (at + 4 > regions[i].size) continue; /* zeros' signs only */
            if (check.differ < 8) {
                port_log("reverb check: buffer %lu, region %u (of %u, %lu bytes) differs at byte %lu: %08lX, guest %08lX",
                         (unsigned long)check.buffers, i, n, (unsigned long)regions[i].size, (unsigned long)at,
                         (unsigned long)be32(regions[i].at + at), (unsigned long)be32(g + at));
            }
            bad = 1;
        }
        free(guest);
    }
    free(before);
    check.buffers++;
    check.differ += bad;
    if (port_frame - check.since >= 600) {
        port_log("reverb check, retraces %lu-%lu: %lu buffers, %lu differ; channel buffers %lu, silent ones skipped %lu",
                 (unsigned long)check.since, (unsigned long)port_frame, (unsigned long)check.buffers,
                 (unsigned long)check.differ, (unsigned long)run, (unsigned long)skipped);
        check.since = port_frame;
    }
}

/* ReverbHICallback(left, right, surround, rev): 1 when done here, 0 for the guest's own. */
int port_reverb_hi(uint32_t left, uint32_t right, uint32_t surround, uint32_t rev)
{
    static int on = -1, checking;
    static uint32_t since;
    uint8_t *l = port_ram(left, SAMPLES * 4), *r = port_ram(right, SAMPLES * 4), *s = port_ram(surround, SAMPLES * 4);
    uint8_t *work = port_ram(rev, WORK_SIZE);

    if (on < 0) {
        on = port_setting_number("SOAL_REVERB_NATIVE", 1) != 0;
        checking = port_setting_number("SOAL_REVERB_CHECK", 0) != 0;
        if (checking) port_log("MusyX's reverb checked against the guest's (SOAL_REVERB_CHECK)");
        else if (on) port_log("MusyX's reverb in host code (SOAL_REVERB_NATIVE)");
        since = port_frame;
    }
    if (checking_guest || !l || !r || !s || !work) return 0;
    if (checking) {
        reverb_check(l, r, s, work, rev);
        return 1;
    }
    if (!on) return 0;
    reverb(l, r, s, work, rev);
    if (port_frame - since >= 600) {
        port_log("reverb, retraces %lu-%lu: %lu channel buffers, %lu silent ones skipped", (unsigned long)since,
                 (unsigned long)port_frame, (unsigned long)run, (unsigned long)skipped);
        since = port_frame, run = skipped = 0;
    }
    return 1;
}
