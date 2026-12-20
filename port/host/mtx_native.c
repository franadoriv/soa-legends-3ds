/* The SDK's 3x4 matrix routines (extern/sdk/dolphin/mtx) and Ninja's matrix stack steps in host code.
 *
 * Compiled by becc, a routine reads the matrices in big-endian memory an element at a time and again after
 * each store, which might write over its inputs: C_MTXConcat took 335 instructions on the console's ARM11,
 * half of them byte swaps and moves between the integer and floating-point registers, and it ran for every
 * bone of every animated model several times a frame. Here each element is read and written once.
 *
 * The arithmetic is the SDK's C, in its order, so the results are the guest routines' bit for bit; the
 * sine and cosine are the C library's, the same fdlibm as the guest's (extern/sdk/runtime) on a 3DS.
 * Ninja's steps (port_mtx_rotate and the two after it) multiply the current matrix by a rotation, a
 * translation or a scale in place, as Ninja did with a matrix it built and C_MTXConcat: only the columns
 * that change are computed, and the terms of the full product they leave out are exact zeros. */
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "port_host.h"

typedef float Matrix[12]; /* row by row, as Mtx */

static inline float get(const void *p, int i)
{
    uint32_t word;
    float value;
    memcpy(&word, (const uint8_t *)p + 4 * i, 4);
    word = __builtin_bswap32(word);
    memcpy(&value, &word, 4);
    return value;
}

static inline void put(void *p, int i, float value)
{
    uint32_t word;
    memcpy(&word, &value, 4);
    word = __builtin_bswap32(word);
    memcpy((uint8_t *)p + 4 * i, &word, 4);
}

static inline void load(Matrix m, const void *p)
{
    int i;
    for (i = 0; i < 12; i++) m[i] = get(p, i);
}

static inline void save(void *p, const Matrix m)
{
    int i;
    for (i = 0; i < 12; i++) put(p, i, m[i]);
}

static const Matrix identity = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};

void port_mtx_identity(void *m)
{
    save(m, identity);
}

/* A matrix copied as it is (the console's byte order both sides): its twelve words read before any is written, as
 * memmove would (a call of memmove cost more than the copy: njPushMatrixEx makes some 2,200 a game frame). */
typedef uint32_t __attribute__((may_alias)) MatrixWord;
void port_mtx_copy(const void *src, void *dst)
{
    const MatrixWord *s = (const MatrixWord *)src;
    MatrixWord *d = (MatrixWord *)dst;
    uint32_t a0 = s[0], a1 = s[1], a2 = s[2], a3 = s[3], a4 = s[4], a5 = s[5];
    uint32_t a6 = s[6], a7 = s[7], a8 = s[8], a9 = s[9], a10 = s[10], a11 = s[11];
    d[0] = a0, d[1] = a1, d[2] = a2, d[3] = a3, d[4] = a4, d[5] = a5;
    d[6] = a6, d[7] = a7, d[8] = a8, d[9] = a9, d[10] = a10, d[11] = a11;
}

static inline void concat(const Matrix a, const Matrix b, Matrix m)
{
    int r;
    for (r = 0; r < 12; r += 4) {
        m[r + 0] = a[r] * b[0] + a[r + 1] * b[4] + a[r + 2] * b[8];
        m[r + 1] = a[r] * b[1] + a[r + 1] * b[5] + a[r + 2] * b[9];
        m[r + 2] = a[r] * b[2] + a[r + 1] * b[6] + a[r + 2] * b[10];
        m[r + 3] = a[r] * b[3] + a[r + 1] * b[7] + a[r + 2] * b[11] + a[r + 3];
    }
}

void port_mtx_concat(const void *a, const void *b, void *ab)
{
    Matrix ma, mb, m;
    load(ma, a);
    load(mb, b);
    concat(ma, mb, m);
    save(ab, m);
}

void port_mtx_concat_array(const void *a, const void *src, void *dst, uint32_t count)
{
    Matrix ma, mb, m;
    uint32_t i;
    load(ma, a);
    for (i = 0; i < count; i++) {
        load(mb, (const uint8_t *)src + i * sizeof(Matrix));
        concat(ma, mb, m);
        save((uint8_t *)dst + i * sizeof(Matrix), m);
    }
}

uint32_t port_mtx_inverse(const void *src, void *inv)
{
    Matrix s, m;
    float det;

    load(s, src);
    det = s[0] * s[5] * s[10] + s[1] * s[6] * s[8] + s[2] * s[4] * s[9] - s[8] * s[5] * s[2] -
          s[4] * s[1] * s[10] - s[0] * s[9] * s[6];
    if (det == 0.0f) return 0;
    det = 1.0f / det;
    m[0] = (s[5] * s[10] - s[9] * s[6]) * det;
    m[1] = -(s[1] * s[10] - s[9] * s[2]) * det;
    m[2] = (s[1] * s[6] - s[5] * s[2]) * det;
    m[4] = -(s[4] * s[10] - s[8] * s[6]) * det;
    m[5] = (s[0] * s[10] - s[8] * s[2]) * det;
    m[6] = -(s[0] * s[6] - s[4] * s[2]) * det;
    m[8] = (s[4] * s[9] - s[8] * s[5]) * det;
    m[9] = -(s[0] * s[9] - s[8] * s[1]) * det;
    m[10] = (s[0] * s[5] - s[4] * s[1]) * det;
    m[3] = -m[0] * s[3] - m[1] * s[7] - m[2] * s[11];
    m[7] = -m[4] * s[3] - m[5] * s[7] - m[6] * s[11];
    m[11] = -m[8] * s[3] - m[9] * s[7] - m[10] * s[11];
    save(inv, m);
    return 1;
}

/* The axis as the SDK takes it: 'x', 'y' or 'z' in either case; another leaves the matrix as it was. */
static int axis_of(int axis)
{
    switch (axis & 0xFF) {
    case 'x': case 'X': return 0;
    case 'y': case 'Y': return 1;
    case 'z': case 'Z': return 2;
    default: return -1;
    }
}

void port_mtx_rot_trig(void *m, int axis, float s, float c)
{
    Matrix t;
    switch (axis_of(axis)) {
    case 0:
        memcpy(t, identity, sizeof t);
        t[5] = c, t[6] = -s, t[9] = s, t[10] = c;
        break;
    case 1:
        memcpy(t, identity, sizeof t);
        t[0] = c, t[2] = s, t[8] = -s, t[10] = c;
        break;
    case 2:
        memcpy(t, identity, sizeof t);
        t[0] = c, t[1] = -s, t[4] = s, t[5] = c;
        break;
    default:
        return;
    }
    save(m, t);
}

/* sinf and cosf of the console's library: the double routines, rounded. */
static inline float sine(float x)
{
    return (float)sin((double)x);
}

static inline float cosine(float x)
{
    return (float)cos((double)x);
}

/* Both of an angle, remembered by its bits: the same values as computed again, for a few instructions instead of the
 * two range reductions (Ninja turns its models' joints by the same angles frame after frame). */
typedef struct Trig {
    uint32_t key;
    float s, c;
} Trig;

static Trig trig_memo[256];

static inline void sine_cosine(float x, float *s, float *c)
{
    uint32_t bits;
    Trig *t;
    memcpy(&bits, &x, 4);
    t = &trig_memo[(bits * 2654435761u) >> 24];
    if (t->key != bits || (t->s == 0.0f && t->c == 0.0f)) { /* both 0: never filled in */
        t->key = bits;
        t->s = sine(x);
        t->c = cosine(x);
    }
    *s = t->s, *c = t->c;
}

void port_mtx_rot_rad(void *m, int axis, float radians)
{
    float s, c;
    sine_cosine(radians, &s, &c);
    port_mtx_rot_trig(m, axis, s, c);
}

void port_mtx_trans(void *m, float x, float y, float z)
{
    Matrix t;
    memcpy(t, identity, sizeof t);
    t[3] = x, t[7] = y, t[11] = z;
    save(m, t);
}

void port_mtx_trans_apply(const void *src, void *dst, float x, float y, float z)
{
    Matrix m;
    load(m, src);
    m[3] = m[3] + x, m[7] = m[7] + y, m[11] = m[11] + z;
    save(dst, m);
}

void port_mtx_scale(void *m, float x, float y, float z)
{
    Matrix t = {0};
    t[0] = x, t[5] = y, t[10] = z;
    save(m, t);
}

void port_mtx_scale_apply(const void *src, void *dst, float x, float y, float z)
{
    Matrix m;
    int i;
    load(m, src);
    for (i = 0; i < 4; i++) m[i] = m[i] * x, m[4 + i] = m[4 + i] * y, m[8 + i] = m[8 + i] * z;
    save(dst, m);
}

void port_mtx_quat(void *m, const void *q)
{
    float qx = get(q, 0), qy = get(q, 1), qz = get(q, 2), qw = get(q, 3);
    float s = 2.0f / ((qx * qx) + (qy * qy) + (qz * qz) + (qw * qw));
    float xs = qx * s, ys = qy * s, zs = qz * s;
    float wx = qw * xs, wy = qw * ys, wz = qw * zs;
    float xx = qx * xs, xy = qx * ys, xz = qx * zs, yy = qy * ys, yz = qy * zs, zz = qz * zs;
    Matrix t = {1.0f - (yy + zz), xy - wz, xz + wy, 0.0f,
                xy + wz, 1.0f - (xx + zz), yz - wx, 0.0f,
                xz - wy, yz + wx, 1.0f - (xx + yy), 0.0f};
    save(m, t);
}

/* Matrix times vector (Vec: three floats); the SR forms leave the translation out. The source and the
 * destination may be the same. */
static inline void mult_vec(const Matrix m, const uint8_t *src, uint8_t *dst, int translate)
{
    float x = get(src, 0), y = get(src, 1), z = get(src, 2);
    if (translate) {
        put(dst, 0, m[0] * x + m[1] * y + m[2] * z + m[3]);
        put(dst, 1, m[4] * x + m[5] * y + m[6] * z + m[7]);
        put(dst, 2, m[8] * x + m[9] * y + m[10] * z + m[11]);
    } else {
        put(dst, 0, m[0] * x + m[1] * y + m[2] * z);
        put(dst, 1, m[4] * x + m[5] * y + m[6] * z);
        put(dst, 2, m[8] * x + m[9] * y + m[10] * z);
    }
}

void port_mtx_mult_vec(const void *matrix, const void *src, void *dst, uint32_t count, int translate)
{
    Matrix m;
    uint32_t i;
    load(m, matrix);
    for (i = 0; i < count; i++) mult_vec(m, (const uint8_t *)src + 12 * i, (uint8_t *)dst + 12 * i, translate);
}

/* Ninja's steps on its current matrix `m`: m times a rotation about an axis ('X', 'Y', 'Z'), a translation
 * or a scale. */
/* Each reads only the elements it needs and writes only those that change. */
void port_mtx_rotate(void *matrix, int axis, float radians)
{
    float s, c;
    int r, i, j, which = axis_of(axis);

    if (which < 0) return;
    sine_cosine(radians, &s, &c);
    i = which == 0 ? 1 : 0; /* the two columns the rotation mixes */
    j = which == 2 ? 1 : 2;
    for (r = 0; r < 12; r += 4) {
        float a = get(matrix, r + i), b = get(matrix, r + j);
        if (which == 1) { /* Y: column 0 is c, -s down; column 2 is s, c */
            put(matrix, r + i, a * c + b * -s);
            put(matrix, r + j, a * s + b * c);
        } else { /* X (columns 1, 2) and Z (columns 0, 1): c, s down the first; -s, c down the second */
            put(matrix, r + i, a * c + b * s);
            put(matrix, r + j, a * -s + b * c);
        }
    }
}

void port_mtx_translate(void *matrix, float x, float y, float z)
{
    int r;
    for (r = 0; r < 12; r += 4)
        put(matrix, r + 3, get(matrix, r) * x + get(matrix, r + 1) * y + get(matrix, r + 2) * z + get(matrix, r + 3));
}

void port_mtx_scale_by(void *matrix, float x, float y, float z)
{
    int r;
    for (r = 0; r < 12; r += 4) {
        put(matrix, r, get(matrix, r) * x);
        put(matrix, r + 1, get(matrix, r + 1) * y);
        put(matrix, r + 2, get(matrix, r + 2) * z);
    }
}

/* port_mtx_rotate's step on a matrix in registers. */
static inline void turn(Matrix m, int which, float radians)
{
    float s, c;
    int r, i = which == 0 ? 1 : 0, j = which == 2 ? 1 : 2;

    sine_cosine(radians, &s, &c);
    for (r = 0; r < 12; r += 4) {
        float a = m[r + i], b = m[r + j];
        if (which == 1) {
            m[r + i] = a * c + b * -s;
            m[r + j] = a * s + b * c;
        } else {
            m[r + i] = a * c + b * s;
            m[r + j] = a * -s + b * c;
        }
    }
}

/* A node's steps at once (nj_motion.c): Ninja's njTranslateEx, njRotateEx and njScaleEx on its current matrix, read once
 * and written once. The angles are Ninja's (0x10000 a turn); `order` 0 turns about Z, Y, then X, 1 about Y, X, then Z,
 * and an angle of 0 not at all, as njRotateEx. Each element goes through the same operations as with the steps one by
 * one (port_mtx_translate, port_mtx_rotate, port_mtx_scale_by), so the result is theirs bit for bit. */
void port_mtx_node(void *matrix, const float *t, const int32_t *angles, int order, const float *s)
{
    const float rad = 9.58737801e-05f; /* Ninja's ANG_RAD */
    float x = (float)angles[0], y = (float)angles[1], z = (float)angles[2];
    Matrix m;
    int r;

    load(m, matrix);
    for (r = 0; r < 12; r += 4) m[r + 3] = m[r] * t[0] + m[r + 1] * t[1] + m[r + 2] * t[2] + m[r + 3];
    if (order == 0 && z != 0.0f) turn(m, 2, rad * z);
    if (y != 0.0f) turn(m, 1, rad * y);
    if (x != 0.0f) turn(m, 0, rad * x);
    if (order != 0 && z != 0.0f) turn(m, 2, rad * z);
    for (r = 0; r < 12; r += 4) m[r] = m[r] * s[0], m[r + 1] = m[r + 1] * s[1], m[r + 2] = m[r + 2] * s[2];
    save(matrix, m);
}

/* The queued and immediate passes of static scenery use the same model spheres and view. Test
 * them once, in the order of fn_80288DE4 and fn_80288C68, before opening a display list. No
 * persistent bounds: the field also streams new objects into the same addresses during flight. */
typedef struct SkyClip {
    float near_z, far_z, right, left, bottom, top, sx, sy;
} SkyClip;

static int sky_model_hidden(const uint8_t *model, const Matrix m, const SkyClip *c)
{
    float x = get(model, 2), y = get(model, 3), z = get(model, 4), radius = get(model, 5);
    float px, py, pz, farthest;
    if (!(radius > 0.0f)) return 0;
    pz = -(m[8] * x + m[9] * y + m[10] * z + m[11]);
    farthest = pz + radius;
    if (farthest <= c->near_z || pz - radius > c->far_z) return 1;
    px = m[0] * x + m[1] * y + m[2] * z + m[3];
    if (c->sx * (px - radius) > c->right * farthest || c->sx * (px + radius) < c->left * farthest) return 1;
    py = -(m[4] * x + m[5] * y + m[6] * z + m[7]);
    return c->sy * (py - radius) > c->bottom * farthest || c->sy * (py + radius) < c->top * farthest;
}

static int sky_tree_hidden(const uint8_t *node, const Matrix parent, int room, const SkyClip *clip, int depth)
{
    const float rad = 9.58737801e-05f;
    do {
        uint32_t flags = be32(node);
        const float *m = parent;
        Matrix local;
        int push = (flags & 7) != 7;
        /* Ordinary NjObj links and Euler rotations only. Saved matrices, quaternions, special
         * traversal flags, deep trees and a full matrix stack go through Ninja itself. */
        if (flags & ~0x3fu || depth >= 8 || (push && room <= 0)) return 0;
        if (push) {
            int i;
            memcpy(local, parent, sizeof local);
            if (!(flags & 1)) {
                float x = get(node, 2), y = get(node, 3), z = get(node, 4);
                for (i = 0; i < 12; i += 4)
                    local[i + 3] = parent[i] * x + parent[i + 1] * y + parent[i + 2] * z + parent[i + 3];
            }
            if (!(flags & 2)) {
                int32_t x = be32(node + 20), y = be32(node + 24), z = be32(node + 28);
                if (!(flags & 32) && z) turn(local, 2, rad * (float)z);
                if (y) turn(local, 1, rad * (float)y);
                if (x) turn(local, 0, rad * (float)x);
                if ((flags & 32) && z) turn(local, 2, rad * (float)z);
            }
            if (!(flags & 4)) {
                for (i = 0; i < 3; i++) {
                    float s = get(node, 8 + i);
                    local[i] *= s, local[i + 4] *= s, local[i + 8] *= s;
                }
            }
            m = local;
        }
        if (!(flags & 8) && !sky_model_hidden((const uint8_t *)(uintptr_t)be32(node + 4), m, clip)) return 0;
        if (!(flags & 16) && !sky_tree_hidden((const uint8_t *)(uintptr_t)be32(node + 44), m,
                                             room - push, clip, depth + 1)) return 0;
        node = (const uint8_t *)(uintptr_t)be32(node + 48);
    } while (node);
    return 1;
}

int port_sky_hidden(const uint8_t *object, unsigned op, const void *matrix, int room,
                    const void *range, const void *planes, const void *scale)
{
    static int enabled = -1;
    extern unsigned int port_gx_native_pending;
    extern int port_gx_setters_counted;
    Matrix m;
    SkyClip c;
#ifdef __3DS__
    if (enabled < 0) enabled = port_setting_number("SOAL_SKY_CULL", 1) != 0;
#else
    if (enabled < 0) enabled = port_setting_number("SOAL_SKY_CULL", 0) != 0;
#endif
    if (!enabled || !port_gx_setters_counted || port_gx_native_pending ||
        be32(GUEST_PTR(0x80347464)) != 1 || be32(GUEST_PTR(0x80311AC4)) != 99) return 0;
    load(m, matrix);
    c.near_z = get(range, 1), c.far_z = get(range, 0);
    c.right = get(planes, 2), c.left = get(planes, 3);
    c.bottom = get(planes, 4), c.top = get(planes, 5);
    c.sx = get(scale, 0), c.sy = -get(scale, 1);
    return op == 2 ? sky_model_hidden(object, m, &c) : sky_tree_hidden(object, m, room, &c, 0);
}

/* Each walk starts with the same matrix. Exclude nodes that save or restore a matrix across
 * walks and trees that could exhaust the stack (including the polygon drawer's own push). */
static int repeated_nodes(const uint8_t *node, int room)
{
    if (room < 2) return 0;
    do {
        uint32_t flags = be32(node);
        if (flags & ~0x3fu) return 0;
        if (!(flags & 16) && !repeated_nodes((const uint8_t *)(uintptr_t)be32(node + 44), room - 1)) return 0;
        node = (const uint8_t *)(uintptr_t)be32(node + 48);
    } while (node);
    return 1;
}

int port_sky_repeatable(const uint8_t *object)
{
    extern uint8_t lbl_80347EAC[], lbl_80347EA8[];
    static int enabled = -1;
    int room;
#ifdef __3DS__
    if (enabled < 0) enabled = port_setting_number("SOAL_SKY_SCRATCH", 1) != 0;
#else
    if (enabled < 0) enabled = port_setting_number("SOAL_SKY_SCRATCH", 0) != 0;
#endif
    if (!enabled || be32(GUEST_PTR(0x80347464)) != 1) return 0;
    room = (int)be32(lbl_80347EAC) - (int)be32(lbl_80347EA8);
    return repeated_nodes(object, room < 9 ? room : 9);
}
