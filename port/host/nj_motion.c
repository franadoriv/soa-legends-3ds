/* Ninja's motion of a node in host code (SOAL_NJ_MOTION, default 1): fn_802954EC of extern/ninja/src/ninja/ninja.c,
 * which the motion walkers (fn_80295738) call for every node of an animated object before its model is drawn.
 *
 * The node's position, angles and scale come from its motion's keys as fn_802951D4 reads them: the key readers
 * fn_80293EA8 and fn_80293DC0 with the linear interpolators fn_802946D0 (floats) and fn_80294360 (angles), and their
 * key search fn_802939C4, are done here; other readers and interpolators (splines, quaternions, 16-bit angles, the
 * motion's flag keys) are Ninja's own, called as it calls them. Then the current matrix is moved by them at once
 * (mtx_native.c port_mtx_node) instead of by njTranslateEx, njRotateEx and njScaleEx one after the other, unless the
 * rotation is a quaternion. The arithmetic is Ninja's, operation for operation, and so are its side effects on the
 * motion state (the channel count, the next record, the flag key) and on lbl_80347F70.
 *
 * As guest code a node took about 400 instructions in the key readers and interpolators, and as many again in the three
 * matrix steps, each reading and writing the matrix in the console's byte order. */
#include <stdint.h>
#include <string.h>

#include "port_host.h"

extern uint8_t lbl_80347E64[]; /* NjMotState *: the motion played */
extern uint8_t lbl_80347E68[]; /* fn_80294360: angles' differences as words (else halfwords) */
extern uint8_t lbl_80347E78[]; /* the motion has flag keys */
extern uint8_t lbl_80347E7C[]; /* u16: the flag key read */
extern uint8_t lbl_80347EB4[]; /* f32 *: Ninja's current matrix */
extern uint8_t lbl_80347F70[]; /* the matrix state fn_8029C8A0 looks at */

int32_t fn_80293EA8(void *out);
int32_t fn_80293DC0(void *out);
int32_t fn_802951C4(void *out);
int32_t fn_802951CC(void *out);
int32_t fn_80293C68(void *out);
void fn_802946D0(void *table, int32_t count, void *out, float t);
void fn_80294360(void *table, int32_t count, void *out, float t);
void fn_802929C0(void *quaternion);
void port_mtx_translate(void *matrix, float x, float y, float z);
void port_mtx_scale_by(void *matrix, float x, float y, float z);
void port_mtx_node(void *matrix, const float *t, const int32_t *angles, int order, const float *s);

typedef int32_t (*Reader)(void *out);
typedef void (*Interpolator)(void *table, int32_t count, void *out, float t);

/* NjMotState's fields */
enum { MS_MDATA = 0x00, MS_SIZE = 0x04, MS_STRIDE = 0x08, MS_KEYS = 0x0C, MS_NKEYS = 0x10, MS_FRAME = 0x14,
       MS_COUNT = 0x1C, MS_INTERP_POS = 0x24, MS_INTERP_ROT = 0x28, MS_GET_POS = 0x34, MS_GET_ROT = 0x38,
       MS_GET_SCALE = 0x3C, MS_GET_QUAT = 0x40, MS_GET_ROT16 = 0x44 };
/* NjObj's */
enum { OBJ_FLAGS = 0x00, OBJ_POS = 0x08, OBJ_ROT = 0x14, OBJ_SCALE = 0x20, OBJ_RADIUS = 0x34 };

static uint8_t *pointer(uint32_t address)
{
    return (uint8_t *)(uintptr_t)address;
}

static uint32_t address_of(int32_t (*f)(void *))
{
    return (uint32_t)(uintptr_t)f;
}

static float get_float(const uint8_t *p)
{
    uint32_t w = be32(p);
    float f;
    memcpy(&f, &w, 4);
    return f;
}

/* Nj03UnsignedFrame (nj-03_ninja.inc): the EABI's conversion, negatives to 0, past 2^32 (and unordered) to all ones */
static uint32_t unsigned_frame(float value)
{
    if (value < 0.0f) return 0;
    if (!(value < 4294967296.0f)) return 0xFFFFFFFFu;
    return (uint32_t)value;
}

/* fn_802939C4: the last key of `count` rows of `stride` bytes whose frame (a word) is at most t, the next (or the first),
 * and how far between them t is */
static void key_search(const uint8_t *table, uint32_t stride, int32_t count, float t, const uint8_t **lo,
                       const uint8_t **hi, float *frac)
{
    uint32_t l = 0, h = (uint32_t)count, key = unsigned_frame(t), mid, frame;
    const uint8_t *a, *b;
    int32_t d;

    while (h - l > 1) {
        mid = (l + h) >> 1;
        if (key >= be32(table + mid * stride)) l = mid;
        else h = mid;
    }
    a = table + l * stride;
    b = l < (uint32_t)count - 1 ? table + (l + 1) * stride : table;
    *lo = a;
    *hi = b;
    frame = be32(a);
    d = (int32_t)(be32(b) - frame);
    if (d > 0) *frac = (t - (float)frame) / (float)d;
    else *frac = t - (float)frame;
}

/* The values of a node travel here as three words in the program's byte order (floats as their bits): Ninja's own
 * readers and interpolators write them in the console's into a buffer, read once. */
static void words_of(uint32_t *w, const uint8_t *p)
{
    w[0] = be32(p), w[1] = be32(p + 4), w[2] = be32(p + 8);
}

static uint32_t bits_of(float f)
{
    uint32_t w;
    memcpy(&w, &f, 4);
    return w;
}

static float float_of(uint32_t w)
{
    float f;
    memcpy(&f, &w, 4);
    return f;
}

/* fn_802946D0: three floats */
static void lerp_floats(const uint8_t *table, int32_t count, uint32_t *out, float t)
{
    const uint8_t *lo, *hi;
    float frac;
    int i;

    key_search(table, 16, count, t, &lo, &hi, &frac);
    for (i = 1; i <= 3; i++) {
        float a = get_float(lo + 4 * i), b = get_float(hi + 4 * i);
        out[i - 1] = bits_of(a + frac * (b - a));
    }
}

/* fn_80294360: three angles, their differences as words or as halfwords */
static void lerp_angles(const uint8_t *table, int32_t count, uint32_t *out, float t)
{
    const uint8_t *lo, *hi;
    float frac;
    int i, words = be32(lbl_80347E68) != 0;

    key_search(table, 16, count, t, &lo, &hi, &frac);
    for (i = 1; i <= 3; i++) {
        int32_t a = (int32_t)be32(lo + 4 * i), d = (int32_t)(be32(hi + 4 * i) - (uint32_t)a);
        if (!words) d = (int16_t)d;
        out[i - 1] = (uint32_t)(int32_t)(frac * (float)d + (float)a);
    }
}

/* fn_80293EA8 (interpolator `at` MS_INTERP_POS) and fn_80293DC0 (MS_INTERP_ROT): the current channel's keys, if it has
 * any, into `out`; the next channel. */
static int32_t read_keys(uint8_t *state, unsigned at, uint32_t *out)
{
    uint32_t count = be32(state + MS_COUNT);
    uint32_t keys = be32(pointer(be32(state + MS_KEYS)) + 4 * count);
    if (keys) {
        int32_t n = (int32_t)be32(pointer(be32(state + MS_NKEYS)) + 4 * count);
        uint32_t interpolate = be32(state + at);
        float frame = get_float(state + MS_FRAME);
        if (at == MS_INTERP_POS && interpolate == (uint32_t)(uintptr_t)fn_802946D0) {
            lerp_floats(pointer(keys), n, out, frame);
        } else if (at == MS_INTERP_ROT && interpolate == (uint32_t)(uintptr_t)fn_80294360) {
            lerp_angles(pointer(keys), n, out, frame);
        } else {
            uint8_t values[12];
            ((Interpolator)(uintptr_t)interpolate)(pointer(keys), n, values, frame);
            words_of(out, values);
        }
        put_be32(state + MS_COUNT, count + 1);
        return 1;
    }
    put_be32(state + MS_COUNT, count + 1);
    return 0;
}

/* A reader of the motion state (getPos, getRot, getScale): those of keys here, the empty ones, else Ninja's. */
static int32_t read_with(uint8_t *state, unsigned at, uint32_t *out)
{
    uint32_t reader = be32(state + at);
    uint8_t values[12];
    if (reader == address_of(fn_80293EA8)) return read_keys(state, MS_INTERP_POS, out);
    if (reader == address_of(fn_80293DC0)) return read_keys(state, MS_INTERP_ROT, out);
    if (reader == address_of(fn_802951CC) || reader == address_of(fn_802951C4)) return 0;
    if (!((Reader)(uintptr_t)reader)(values)) return 0;
    words_of(out, values);
    return 1;
}

/* KEY_ROT of ninja.c: the node's own rotation, a quaternion (2; in the console's byte order, for fn_802929C0) or angles
 * in the order its flags say */
static int32_t own_rotation(const uint8_t *obj, uint32_t flags, uint32_t *rot, uint8_t *quat)
{
    if (flags & 0x400) {
        memcpy(quat, obj + OBJ_ROT, 12);
        memcpy(quat + 12, obj + OBJ_RADIUS, 4);
        return 2;
    }
    words_of(rot, obj + OBJ_ROT);
    return (int32_t)((flags >> 5) & 1);
}

/* fn_802951D4: the node's position, rotation (the result says which kind) and scale */
static int32_t node_values(const uint8_t *obj, uint8_t *state, uint32_t *pos, uint32_t *rot, uint32_t *scale,
                           uint8_t *quat)
{
    uint32_t flags = be32(obj + OBJ_FLAGS), size, next;
    int32_t ret;

    if (flags & 0x40) {
        words_of(pos, obj + OBJ_POS);
        words_of(scale, obj + OBJ_SCALE);
        return own_rotation(obj, flags, rot, quat);
    }
    if (!read_with(state, MS_GET_POS, pos)) words_of(pos, obj + OBJ_POS);
    if (be32(state + MS_GET_ROT)) {
        if (read_with(state, MS_GET_ROT, rot)) ret = (int32_t)((flags >> 5) & 1);
        else ret = own_rotation(obj, flags, rot, quat);
    } else if (be32(state + MS_GET_ROT16)) {
        uint8_t angles[6];
        if (((Reader)(uintptr_t)be32(state + MS_GET_ROT16))(angles)) {
            int i;
            for (i = 0; i < 3; i++) rot[i] = (uint32_t)(int32_t)(int16_t)be16(angles + 2 * i);
            ret = (int32_t)((flags >> 5) & 1);
        } else {
            ret = own_rotation(obj, flags, rot, quat);
        }
    } else {
        if (((Reader)(uintptr_t)be32(state + MS_GET_QUAT))(quat)) ret = 2;
        else ret = own_rotation(obj, flags, rot, quat);
    }
    if (!read_with(state, MS_GET_SCALE, scale)) words_of(scale, obj + OBJ_SCALE);
    if (be32(lbl_80347E78) != 0 && fn_80293C68(lbl_80347E7C) == 0) {
        uint16_t key = be16(lbl_80347E7C);
        put_be16(lbl_80347E7C, (uint16_t)(flags & 8 ? key | 1 : key & ~1u));
    }
    /* fn_80293C2C: the next record */
    size = be32(state + MS_SIZE);
    next = be32(state + MS_MDATA) + be32(state + MS_STRIDE);
    put_be32(state + MS_MDATA, next);
    put_be32(state + MS_KEYS, next);
    put_be32(state + MS_NKEYS, next + size);
    put_be32(state + MS_COUNT, 0);
    return ret;
}

/* fn_802954EC's work for node `obj`: 1 when done here, 0 for Ninja's (the setting off). */
int port_nj_motion_node(void *node)
{
    static int on = -1;
    const uint8_t *obj = node;
    uint32_t pos[3], rot[3], scale[3];
    uint8_t quat[16], *matrix;
    float t[3], s[3];
    int32_t r;
    int i;

    if (on < 0) {
        on = port_setting_number("SOAL_NJ_MOTION", 1) != 0;
        if (on) port_log("Ninja's motion of a node in host code (SOAL_NJ_MOTION)");
    }
    if (!on) return 0;
    r = node_values(obj, pointer(be32(lbl_80347E64)), pos, rot, scale, quat);
    matrix = pointer(be32(lbl_80347EB4));
    for (i = 0; i < 3; i++) t[i] = float_of(pos[i]), s[i] = float_of(scale[i]);
    if (r == 0 || r == 1) {
        int32_t angles[3];
        for (i = 0; i < 3; i++) angles[i] = (int32_t)rot[i];
        port_mtx_node(matrix, t, angles, r, s);
    } else {
        port_mtx_translate(matrix, t[0], t[1], t[2]);
        fn_802929C0(quat);
        port_mtx_scale_by(matrix, s[0], s[1], s[2]);
    }
    put_be32(lbl_80347F70, 5);
    return 1;
}
