/* Kernels for measuring the ARM11's cycles per instruction. This file is compiled once, by clang, into
 * kernels.o, and that object is linked unchanged into two programs: a Linux one, whose instructions QEMU
 * counts (cpi_linux.c), and a 3DS one, which times the same code on the console (cpi_3ds.c). The kernels
 * call nothing outside this file and make their data with their own generator, so both programs run the
 * same machine code on the same data, and instructions counted on one divide cycles timed on the other.
 *
 * Each kernel stands for a kind of work the port measurement found heavy (docs/port.md, "On a 32-bit
 * ARM11"); none is a copy of the game's code, and none uses the game's data. */
#include "cpi.h"

typedef uint8_t u8;
typedef int16_t s16;
typedef int32_t s32;
typedef uint32_t u32;

#define NOINLINE __attribute__((noinline))

static u32 next(u32 *state) {
    *state = *state * 1664525u + 1013904223u;
    return *state;
}

static float unit(u32 *state) { /* in [-1, 1), never subnormal */
    return (float)(s32)(next(state) >> 8) * (1.0f / 8388608.0f) - 1.0f;
}

static u32 float_bits(float f) {
    u32 w;
    __builtin_memcpy(&w, &f, 4);
    return w;
}

static void rotation(float *m, float angle_cos, float angle_sin) { /* 3x4, about y */
    float r[12] = {angle_cos, 0, angle_sin, 1.0f, 0, 1, 0, 2.0f, -angle_sin, 0, angle_cos, 3.0f};
    __builtin_memcpy(m, r, sizeof r);
}

/* --- Vertices as the port transforms them: every float read and written big-endian through a call that
 * copies and byte-swaps it, and every multiply-add a call in double precision. */

NOINLINE static float load_be(const u8 *p) {
    u32 w;
    float f;
    __builtin_memcpy(&w, p, 4);
    w = __builtin_bswap32(w);
    __builtin_memcpy(&f, &w, 4);
    return f;
}

NOINLINE static void store_be(u8 *p, float f) {
    u32 w = __builtin_bswap32(float_bits(f));
    __builtin_memcpy(p, &w, 4);
}

NOINLINE static float madd(float a, float b, float c) {
    return (float)((double)a * (double)b + (double)c);
}

static void be_vertex_setup(void *data, u32 size) {
    u8 *p = data;
    u32 state = 1, i, n = (size - 48) / 24;
    float m[12];
    rotation(m, 0.8f, 0.6f);
    for (i = 0; i < 12; i++)
        store_be(p + 4 * i, m[i]);
    for (i = 0; i < 3 * n; i++)
        store_be(p + 48 + 4 * i, unit(&state));
}

static u32 be_vertex_run(void *data, u32 size, u32 iterations) {
    u8 *p = data, *in = p + 48;
    u32 n = (size - 48) / 24, i, k, sum = 0;
    u8 *out = in + 12 * n;
    for (k = 0; k < iterations; k++) {
        for (i = 0; i < n; i++) {
            const u8 *v = in + 12 * i;
            float x = load_be(v), y = load_be(v + 4), z = load_be(v + 8);
            int row;
            for (row = 0; row < 3; row++) {
                const u8 *r = p + 16 * row;
                float t = madd(load_be(r), x, load_be(r + 12));
                t = madd(load_be(r + 4), y, t);
                t = madd(load_be(r + 8), z, t);
                store_be(out + 12 * i + 4 * row, t);
            }
        }
        sum += float_bits(load_be(out));
    }
    return sum;
}

/* --- The same transform as a native build would do it on the VFP. */

static void vertex_setup(void *data, u32 size) {
    float *f = data;
    u32 state = 2, i, n = (size - 48) / 24;
    rotation(f, 0.8f, 0.6f);
    for (i = 0; i < 3 * n; i++)
        f[12 + i] = unit(&state);
}

static u32 vertex_run(void *data, u32 size, u32 iterations) {
    const float *m = data, *in = m + 12;
    u32 n = (size - 48) / 24, i, k, sum = 0;
    float *out = (float *)in + 3 * n;
    for (k = 0; k < iterations; k++) {
        for (i = 0; i < n; i++) {
            float x = in[3 * i], y = in[3 * i + 1], z = in[3 * i + 2];
            out[3 * i] = m[0] * x + m[1] * y + m[2] * z + m[3];
            out[3 * i + 1] = m[4] * x + m[5] * y + m[6] * z + m[7];
            out[3 * i + 2] = m[8] * x + m[9] * y + m[10] * z + m[11];
        }
        sum += float_bits(out[0]);
    }
    return sum;
}

/* --- 3x4 matrix products, as the game's C_MTXConcat makes them by the thousand each frame. */

NOINLINE static void concat(const float *a, const float *b, float *ab) {
    float t[12];
    int i;
    for (i = 0; i < 3; i++) {
        const float *r = a + 4 * i;
        t[4 * i] = r[0] * b[0] + r[1] * b[4] + r[2] * b[8];
        t[4 * i + 1] = r[0] * b[1] + r[1] * b[5] + r[2] * b[9];
        t[4 * i + 2] = r[0] * b[2] + r[1] * b[6] + r[2] * b[10];
        t[4 * i + 3] = r[0] * b[3] + r[1] * b[7] + r[2] * b[11] + r[3];
    }
    __builtin_memcpy(ab, t, sizeof t);
}

static void matrix_setup(void *data, u32 size) {
    float *f = data;
    u32 i, n = size / 48;
    for (i = 0; i < n; i++)
        rotation(f + 12 * i, 0.6f, (i & 1) ? 0.8f : -0.8f);
}

static u32 matrix_run(void *data, u32 size, u32 iterations) {
    float *f = data, step[12];
    u32 n = size / 48, i, k, sum = 0;
    rotation(step, 0.8f, 0.6f);
    step[3] = step[7] = step[11] = 0.0f; /* rotations only: the values stay bounded */
    for (k = 0; k < iterations; k++) {
        for (i = 0; i < n; i++)
            concat(f + 12 * i, step, f + 12 * i);
        sum += float_bits(f[0]);
    }
    return sum;
}

/* --- A delay line of 16-bit samples, read and written with saturation, as a reverb runs. */

static void delay_setup(void *data, u32 size) {
    s16 *s = data;
    u32 state = 3, i, n = size / 2;
    for (i = 0; i < n; i++)
        s[i] = (s16)(next(&state) >> 18);
}

static u32 delay_run(void *data, u32 size, u32 iterations) {
    s16 *s = data;
    u32 n = size / 2, i, k, sum = 0, read = n / 3;
    for (k = 0; k < iterations; k++) {
        for (i = 0; i < n; i++) {
            s32 v = ((s32)s[i] * 23170 + (s32)s[read] * 16384) >> 15;
            if (v > 32767)
                v = 32767;
            else if (v < -32768)
                v = -32768;
            s[i] = (s16)v;
            if (++read == n)
                read = 0;
        }
        sum += (u32)s[0];
    }
    return sum;
}

/* --- Following pointers through a random cycle: the cost of a load that misses, by working set. */

static void chase_setup(void *data, u32 size) {
    u32 *w = data, state = 4, i, n = size / 4;
    for (i = 0; i < n; i++)
        w[i] = i;
    for (i = n - 1; i > 0; i--) { /* Sattolo: one cycle through every element */
        u32 j = (u32)(((uint64_t)next(&state) * i) >> 32), t = w[i]; /* below i, without a division */
        w[i] = w[j];
        w[j] = t;
    }
}

static u32 chase_run(void *data, u32 size, u32 iterations) {
    const u32 *w = data;
    u32 n = size / 4, i, k, at = 0;
    for (k = 0; k < iterations; k++)
        for (i = 0; i < n; i++)
            at = w[at];
    return at;
}

/* --- Reading memory in order. */

static void stream_setup(void *data, u32 size) {
    u32 *w = data, state = 5, i, n = size / 4;
    for (i = 0; i < n; i++)
        w[i] = next(&state);
}

static u32 stream_run(void *data, u32 size, u32 iterations) {
    const u32 *w = data;
    u32 n = size / 4, i, k, sum = 0;
    for (k = 0; k < iterations; k++)
        for (i = 0; i < n; i++)
            sum += w[i] ^ (sum >> 3);
    return sum;
}

/* --- Objects updated with branches, as the game's tasks update its actors. */

typedef struct {
    u32 flags;
    s32 timer;
    float x, y, z, vx, vy, vz;
} Object;

static void object_setup(void *data, u32 size) {
    Object *o = data;
    u32 state = 6, i, n = size / sizeof(Object);
    for (i = 0; i < n; i++) {
        o[i].flags = next(&state) & 3;
        o[i].timer = (s32)(next(&state) % 60);
        o[i].x = unit(&state) * 100.0f;
        o[i].y = unit(&state) * 100.0f + 100.0f;
        o[i].z = unit(&state) * 100.0f;
        o[i].vx = unit(&state);
        o[i].vy = unit(&state) * 2.0f;
        o[i].vz = unit(&state);
    }
}

static u32 object_run(void *data, u32 size, u32 iterations) {
    Object *o = data;
    u32 n = size / sizeof(Object), i, k, sum = 0;
    for (k = 0; k < iterations; k++) {
        for (i = 0; i < n; i++) {
            Object *p = o + i;
            if (p->flags & 1) {
                p->x += p->vx;
                p->y += p->vy;
                p->z += p->vz;
                p->vy -= 0.05f;
                if (p->y < 0.0f) {
                    p->y = -p->y;
                    p->vy = -p->vy * 0.5f + 0.01f;
                    p->flags ^= 2;
                }
            }
            if (--p->timer <= 0) {
                p->timer = 30 + (s32)(i & 15);
                p->flags ^= 1;
                if (p->flags & 2)
                    p->vy += 1.0f;
            }
        }
        sum += o[0].flags + (u32)o[0].timer;
    }
    return sum;
}

const ProbeKernel probe_kernels[] = {
    {"be_vertex", "a vertex as the port transforms it: big-endian floats, calls", 24, be_vertex_setup, be_vertex_run},
    {"vertex", "a vertex transformed natively on the VFP", 24, vertex_setup, vertex_run},
    {"matrix", "a 3x4 matrix product", 48, matrix_setup, matrix_run},
    {"delay", "a sample through a saturating delay line", 2, delay_setup, delay_run},
    {"chase", "a load through a pointer, random order", 4, chase_setup, chase_run},
    {"stream", "a word read in order", 4, stream_setup, stream_run},
    {"objects", "an object updated with branches", sizeof(Object), object_setup, object_run},
};
const int probe_kernel_count = sizeof probe_kernels / sizeof probe_kernels[0];
