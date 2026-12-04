/* Coverage additions checked against the GEAE8P instruction streams. */
#include <stdarg.h>
#include <stdio.h>

/* Proposed shared layouts: point/direction line, Bezier count descriptor, and
 * the existing read-only blend-mode aggregate (no initializer is duplicated). */
typedef struct {
    NJS_POINT3 origin;
    NJS_VECTOR direction;
} NjLine;

typedef struct {
    s32 w0;
    const s32* count;
} NjBezierInfo;

typedef struct {
    s32 mode[12];
} NjBlendModes;

extern const NjBlendModes lbl_802DAD48;
extern NjTexBody lbl_80345690;
extern u16 lbl_80347E40, lbl_80347E3E, lbl_80347E3C;
extern u16 lbl_80347E3A, lbl_80347E38;
extern f32 lbl_80347F28;
s32 fn_802915C8(s32 n, s32 k);

/* MWCC emits fctiwz for this cast. The other-host form retains its saturated
 * overflow and NaN integer words, including before a halfword narrowing. */
static inline s32 Nj03Fctiwz(f32 value) {
#ifdef __MWERKS__
    return (s32)value;
#else
    if (!(value >= -2147483648.0f)) return (s32)0x80000000U;
    if (value >= 2147483648.0f) return 0x7fffffff;
    return (s32)value;
#endif
}

/* The EABI __cvt_fp2unsigned routine clamps negative inputs to zero and
 * inputs >= 2^32 (including unordered comparisons) to UINT_MAX. */
static inline u32 Nj03UnsignedFrame(f32 value) {
#ifdef __MWERKS__
    return (u32)value;
#else
    if (value < 0.0f) return 0;
    if (!(value < 4294967296.0f)) return 0xffffffffU;
    return (u32)value;
#endif
}

/* Each expression below denotes one fused single-precision operation. */
#ifdef __MWERKS__
#define NJ03_MADD(a, b, c) ((a) * (b) + (c))
#define NJ03_MSUB(a, b, c) ((a) * (b) - (c))
#define NJ03_NMSUB(a, b, c) (-((a) * (b) - (c)))
#else
extern f32 fmaf(f32, f32, f32);
#define NJ03_MADD(a, b, c) fmaf((a), (b), (c))
#define NJ03_MSUB(a, b, c) fmaf((a), (b), -(c))
#define NJ03_NMSUB(a, b, c) (-fmaf((a), (b), -(c)))
#endif

/* NON_MATCHING: fn_8028F408 - Typed capsule math retains fused operations and all endpoint tests; stock compiler allocation and scheduling differ. */
/* ORIGINAL_BUG: fn_8028F408 - A zero-length capsule axis is used as a divisor without a guard. */
s32 fn_8028F408(const NjCapsule* a, const NjCapsule* b) {
    f32 uy = a->p1.y - a->p0.y;
    f32 ux = a->p1.x - a->p0.x;
    f32 uz = a->p1.z - a->p0.z;
    f32 vy = b->p1.y - b->p0.y;
    f32 vx = b->p1.x - b->p0.x;
    f32 vz = b->p1.z - b->p0.z;
    f32 dy = b->p0.y - a->p0.y;
    f32 dx = b->p0.x - a->p0.x;
    f32 dz = b->p0.z - a->p0.z;
    f32 aa = NJ03_MADD(uz, uz, NJ03_MADD(ux, ux, uy * uy));
    f32 ab = NJ03_MADD(uz, vz, NJ03_MADD(ux, vx, uy * vy));
    f32 bb = NJ03_MADD(vz, vz, NJ03_MADD(vx, vx, vy * vy));
    f32 ad = NJ03_MADD(uz, dz, NJ03_MADD(ux, dx, uy * dy));
    f32 bd = NJ03_MADD(vz, dz, NJ03_MADD(vx, dx, vy * dy));
    f32 det = NJ03_MSUB(aa, bb, ab * ab);
    f32 radius = a->r + b->r;
    f32 radius2 = radius * radius;
    f32 s, t, x, y, z;

    if (det > 0.0000001f) {
        s = NJ03_MSUB(bb, ad, ab * bd) / det;
        t = NJ03_MSUB(ab, ad, aa * bd) / det;
        if (s >= 0.0f && s <= 1.0f && t >= 0.0f && t <= 1.0f) {
            y = dy + NJ03_MSUB(t, vy, s * uy);
            x = dx + NJ03_MSUB(t, vx, s * ux);
            z = dz + NJ03_MSUB(t, vz, s * uz);
            return NJ03_MADD(z, z, NJ03_MADD(x, x, y * y)) <= radius2;
        }
    } else {
        s = ab / aa;
        t = ad / aa;
        if ((s >= 0.0f && t >= -s && t <= 1.0f) ||
            (s < 0.0f && t >= 0.0f && t <= 1.0f + s)) {
            y = NJ03_NMSUB(t, uy, dy);
            x = NJ03_NMSUB(t, ux, dx);
            z = NJ03_NMSUB(t, uz, dz);
            return NJ03_MADD(z, z, NJ03_MADD(x, x, y * y)) <= radius2;
        }
    }

    t = -bd / bb;
    if (t < 0.0f) t = 0.0f;
    else if (t > 1.0f) t = 1.0f;
    y = NJ03_MADD(t, vy, dy);
    x = NJ03_MADD(t, vx, dx);
    z = NJ03_MADD(t, vz, dz);
    if (NJ03_MADD(z, z, NJ03_MADD(x, x, y * y)) <= radius2) return 1;

    y = a->p1.y - b->p0.y;
    x = a->p1.x - b->p0.x;
    z = a->p1.z - b->p0.z;
    t = NJ03_MADD(z, vz, NJ03_MADD(x, vx, y * vy)) / bb;
    if (t < 0.0f) t = 0.0f;
    else if (t > 1.0f) t = 1.0f;
    y = NJ03_NMSUB(t, vy, y);
    x = NJ03_NMSUB(t, vx, x);
    z = NJ03_NMSUB(t, vz, z);
    if (NJ03_MADD(z, z, NJ03_MADD(x, x, y * y)) <= radius2) return 1;

    t = ad / aa;
    if (t < 0.0f) t = 0.0f;
    else if (t > 1.0f) t = 1.0f;
    y = NJ03_MSUB(t, uy, dy);
    x = NJ03_MSUB(t, ux, dx);
    z = NJ03_MSUB(t, uz, dz);
    if (NJ03_MADD(z, z, NJ03_MADD(x, x, y * y)) <= radius2) return 1;

    y = b->p1.y - a->p0.y;
    x = b->p1.x - a->p0.x;
    z = b->p1.z - a->p0.z;
    t = NJ03_MADD(z, uz, NJ03_MADD(x, ux, y * uy)) / aa;
    if (t < 0.0f) t = 0.0f;
    else if (t > 1.0f) t = 1.0f;
    y = NJ03_NMSUB(t, uy, y);
    x = NJ03_NMSUB(t, ux, x);
    z = NJ03_NMSUB(t, uz, z);
    return NJ03_MADD(z, z, NJ03_MADD(x, x, y * y)) <= radius2;
}

/* NON_MATCHING: fn_8028F9B0 - Typed line/plane locals and cross-product normalization change stack layout and floating register scheduling. */
/* ORIGINAL_BUG: fn_8028F9B0 - Degenerate directions can produce zero normalization lengths or a zero final projected determinant; neither division is guarded. */
f32 fn_8028F9B0(const NjLine* a, const NjLine* b, NJS_POINT3* outA, NJS_POINT3* outB) {
    NjLine planeA, planeB, intersection;
    NJS_POINT3 point, nearest;
    f32 x, y, z, len, inv, nx, ny, nz, det, t, distance;

    if (fn_8029076C((f32*)a, (f32*)b)) {
        if (outA) {
            outA->x = a->origin.x;
            outA->y = a->origin.y;
            outA->z = a->origin.z;
        }
        point.x = a->origin.x;
        point.y = a->origin.y;
        point.z = a->origin.z;
        return fn_8028FEA4(&point.x, (f32*)b, (f32*)outB);
    }
    y = NJ03_MSUB(a->direction.z, b->direction.x, a->direction.x * b->direction.z);
    x = NJ03_MSUB(a->direction.y, b->direction.z, a->direction.z * b->direction.y);
    z = NJ03_MSUB(a->direction.x, b->direction.y, a->direction.y * b->direction.x);
    planeA.origin = a->origin;
    planeA.direction.x = x;
    planeA.direction.y = y;
    planeA.direction.z = z;
    len = vlen(&planeA.direction.x);
    inv = 1.0f / len;
    planeA.direction.x *= inv;
    planeA.direction.y *= inv;
    planeA.direction.z *= inv;

    x = NJ03_MSUB(planeA.direction.y, b->direction.z, planeA.direction.z * b->direction.y);
    y = NJ03_MSUB(planeA.direction.z, b->direction.x, planeA.direction.x * b->direction.z);
    z = NJ03_MSUB(planeA.direction.x, b->direction.y, planeA.direction.y * b->direction.x);
    planeB.origin = b->origin;
    planeB.direction.x = x;
    planeB.direction.y = y;
    planeB.direction.z = z;
    len = vlen(&planeB.direction.x);
    inv = 1.0f / len;
    planeB.direction.x *= inv;
    planeB.direction.y *= inv;
    planeB.direction.z *= inv;
    fn_80290180((f32*)&planeA, (f32*)&planeB, (f32*)&intersection);

    nx = -intersection.direction.x;
    ny = -intersection.direction.y;
    det = NJ03_MSUB(a->direction.x, ny, a->direction.y * nx);
    /* ble takes the unordered path too: only an ordered > uses this plane. */
    if ((f32)fabs(det) > 0.025f) {
        t = NJ03_MSUB(ny, intersection.origin.x - a->origin.x,
                     nx * (intersection.origin.y - a->origin.y)) / det;
    } else {
        nz = -intersection.direction.z;
        det = NJ03_MSUB(a->direction.y, nz, a->direction.z * ny);
        if ((f32)fabs(det) > 0.025f) {
            t = NJ03_MSUB(nz, intersection.origin.y - a->origin.y,
                         ny * (intersection.origin.z - a->origin.z)) / det;
        } else {
            det = NJ03_MSUB(a->direction.x, nz, a->direction.z * nx);
            t = NJ03_MSUB(nz, intersection.origin.x - a->origin.x,
                         nx * (intersection.origin.z - a->origin.z)) / det;
        }
    }
    point.x = NJ03_MADD(a->direction.x, t, a->origin.x);
    point.y = NJ03_MADD(a->direction.y, t, a->origin.y);
    point.z = NJ03_MADD(a->direction.z, t, a->origin.z);
    fn_8028FEA4(&point.x, (f32*)b, &nearest.x);
    distance = fn_80290008(&point.x, &nearest.x);
    if (outA && outB) {
        njMemCopy(outA, &point, 3);
        njMemCopy(outB, &nearest, 3);
    }
    return distance;
}

/* NON_MATCHING: fn_80290A60 - SDK FIFO inlines coalesce address copies that the original retains per vertex component; portable fctiwz forms preserve narrowing. */
/* ORIGINAL_BUG: fn_80290A60 - vsprintf has no bound and can write past the 128-byte local text buffer. */
void fn_80290A60(s32 position, const char* format, ...) {
    va_list args;
    char text[128];
    char* p;
    s16 count;
    u32 i, x;
    s16 y;
    f32 u0, v0, u1, v1, x0, y0, x1, y1, depth, size;
    u32 color;

    va_start(args, format);
    vsprintf(text, format, args);
    va_end(args);
    lbl_80347E40 = lbl_803457A8.f18;
    lbl_80347E3E = lbl_803457A8.blendType;
    lbl_80347E3C = lbl_803457A8.blendSrc;
    lbl_80347E3A = lbl_803457A8.blendDst;
    lbl_80347E38 = lbl_803457A8.blendOp;
    fn_80296ED4(0);
    fn_80296C58(1, 4, 5, 5);
    lbl_803457A8.h1a = 0;
    fn_8029CB74();
    fn_8029B248(0, 1);
    lbl_803457A8.w48 = -1;
    fn_8029976C(&lbl_80345690, 0);
    x = Nj03Fctiwz((f32)(s16)((u32)position >> 16) * lbl_80347E44);
    y = Nj03Fctiwz((f32)(s16)position * lbl_80347E44);
    count = strlen(text);
    p = text;
    for (i = 0; (s16)i < count; i++, p++) {
        u0 = 0.0625f * ((s8)*p & 15);
        v0 = 0.0625f * (s16)(((u32)(s8)*p >> 4) & 15);
        u1 = 0.0625f + u0;
        v1 = 0.0625f + v0;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 4);
        x0 = (s16)x;
        y0 = y;
        depth = lbl_80347F28;
        GXPosition3f32(x0, y0, depth);
        color = lbl_80347E48;
        GXColor1u32(color);
        GXTexCoord2f32(u0, v0);
        size = lbl_80347E44;
        y1 = y0 + size;
        GXPosition3f32(x0, y1, depth);
        GXColor1u32(color);
        GXTexCoord2f32(u0, v1);
        x1 = x0 + size;
        x += (u32)Nj03Fctiwz(size);
        GXPosition3f32(x1, y0, depth);
        GXColor1u32(color);
        GXTexCoord2f32(u1, v0);
        GXPosition3f32(x1, y1, depth);
        GXColor1u32(color);
        GXTexCoord2f32(u1, v1);
    }
    fn_80296C58(lbl_80347E3E, lbl_80347E3C, lbl_80347E3A, lbl_80347E38);
    fn_80296ED4(lbl_80347E40);
}

/* NON_MATCHING: fn_80291458 - Bezier pow result rounding and sequential fused updates are retained; stock compiler schedules saved float registers differently. */
#pragma optimization_level 1
#pragma opt_common_subs on
void fn_80291458(const NJS_POINT3* p, NJS_POINT3* out, const NjBezierInfo* info, f32 t) {
    s32 n = (s32)((u32)*info->count - 1);
    s32 coefficient;
    u32 i;
    f32 u = 1.0f - t;
    f32 power, weight;
    f64 result;
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    for (i = 0; (s32)i <= n; i++, p++) {
        coefficient = fn_802915C8(n, (s32)i);
        result = pow(t, (f32)(s32)i);
        power = result;
        result = pow(u, (f32)(s32)((u32)n - i));
        weight = (f32)result * ((f32)coefficient * power);
        out->x = NJ03_MADD(weight, p->x, out->x);
        out->y = NJ03_MADD(weight, p->y, out->y);
        out->z = NJ03_MADD(weight, p->z, out->z);
    }
}
#pragma opt_common_subs reset
#pragma optimization_level reset

/* NON_MATCHING: fn_802915C8 - Unsigned products preserve mullw wrap before signed division; loop-unroll setup scheduling differs with the stock compiler. */
/* ORIGINAL_BUG: fn_802915C8 - The wrapped factorial denominator becomes zero for k >= 34 and is still used by signed division. */
s32 fn_802915C8(s32 n, s32 k) {
    u32 denominator = 1;
    u32 numerator = 1;
    while (k != 0) {
        denominator *= (u32)k;
        numerator *= (u32)n - (u32)k + 1;
        k = (s32)((u32)k - 1);
    }
    return (s32)numerator / (s32)denominator;
}

static inline u32 Nj03Search16(void* table, u32 stride, u32 count, u16 key) {
    u32 lo = 0;
    u32 hi = count;
    u32 mid;
    while (hi - lo > 1) {
        mid = (lo + hi) >> 1;
        /* Raw key table: unsigned 16-bit frame at byte offset zero. */
        if (key >= *(u16*)((u8*)table + mid * stride)) lo = mid;
        else hi = mid;
    }
    return lo;
}

/* NON_MATCHING: fn_802938C8 - Inlined unsigned frame search and fctiwz narrowing retain semantics; loop setup register scheduling differs. */
void fn_802938C8(void* table, s32 stride, s32 count, f32 t, s16** lo, s16** hi, f32* frac) {
    u32 l;
    s16* a;
    s16* b;
    s16 d;
    u16 fa;
    l = Nj03Search16(table, stride, count, (u16)Nj03Fctiwz(t));
    a = (s16*)((u8*)table + l * (u32)stride);
    if (l < (u32)count - 1) b = (s16*)((u8*)table + (l + 1) * (u32)stride);
    else b = table;
    *lo = a;
    *hi = b;
    /* Raw key rows: frame halfword, interpreted unsigned for the subtraction
     * from t but signed, then narrowed again, for the frame interval. */
    fa = *(u16*)a;
    d = (s16)*(u16*)b - (s16)fa;
    if (d > 0) *frac = (t - fa) / d;
    else *frac = t - fa;
}

/* NON_MATCHING: fn_802939C4 - Unsigned binary-search indices and signed wrapped interval are retained; saved registers differ from the original. */
void fn_802939C4(void* table, s32 stride, s32 count, f32 t, s32** lo, s32** hi, f32* frac) {
    u32 l = 0;
    u32 h = count;
    u32 key = Nj03UnsignedFrame(t);
    u32 mid, frame;
    s32 *a, *b;
    s32 d;
    while (h - l > 1) {
        mid = (l + h) >> 1;
        /* Raw key table: unsigned 32-bit frame at byte offset zero. */
        if (key >= *(u32*)((u8*)table + mid * (u32)stride)) l = mid;
        else h = mid;
    }
    a = (s32*)((u8*)table + l * (u32)stride);
    if (l < (u32)count - 1) b = (s32*)((u8*)table + (l + 1) * (u32)stride);
    else b = table;
    *lo = a;
    *hi = b;
    /* Raw key rows: unsigned frame and signed wrapping interval. */
    frame = *(u32*)a;
    d = (s32)(*(u32*)b - frame);
    if (d > 0) *frac = (t - (f32)frame) / d;
    else *frac = t - (f32)frame;
}

/* NON_MATCHING: fn_80293F20 - Cyclic key indexing and the original fused accumulation order are retained; unsigned conversions and index scheduling differ. */
/* ORIGINAL_BUG: fn_80293F20 - count == 0 is used as the divisor of the three cyclic key-index remainders. */
void fn_80293F20(void* table, s32 count, f32* out, f32 t) {
    f32 span[2] = {1.0f, 1.0f};
    NJS_MKEY_F *k, *k0, *k1, *k2;
    u32 i, d;
    f32 u, u2, u3, twice, b0, b1, b2, b3;
    i = fn_80293AF4(table, 16, count, Nj03UnsignedFrame(t));
    k = (NJS_MKEY_F*)table + i;
    k1 = (NJS_MKEY_F*)table + (i + 1) % (u32)count;
    d = k1->keyframe - k->keyframe;
    k0 = (NJS_MKEY_F*)table + (i + (u32)count - 1) % (u32)count;
    k2 = (NJS_MKEY_F*)table + (i + 2) % (u32)count;
    span[1] = d;
    u = (t - k->keyframe) / span[(s32)d > 0];
    u2 = u * u;
    u3 = u2 * u;
    twice = 2.0f * u2;
    b0 = 0.5f * ((-u3 + twice) - u);
    b1 = 1.0f + NJ03_MSUB(1.5f, u3, 2.5f * u2);
    b2 = NJ03_MADD(0.5f, u, NJ03_MADD(-1.5f, u3, twice));
    b3 = 0.5f * (u3 - u2);
    out[0] = NJ03_MADD(b3, k2->key[0], NJ03_MADD(b2, k1->key[0], NJ03_MADD(b0, k0->key[0], b1 * k->key[0])));
    out[1] = NJ03_MADD(b3, k2->key[1], NJ03_MADD(b2, k1->key[1], NJ03_MADD(b0, k0->key[1], b1 * k->key[1])));
    out[2] = NJ03_MADD(b3, k2->key[2], NJ03_MADD(b2, k1->key[2], NJ03_MADD(b0, k0->key[2], b1 * k->key[2])));
}

/* NON_MATCHING: fn_80296680 - Both shape stream dispatches are complete; the stock compiler schedules context and key-table loads differently. */
void fn_80296680(u32* p, u32 n) {
    NjCacheCtx* c;
    NjCacheEnt* e;
    u16* a;
    s32 cnt;
    s32 fl;
    u16* b;
    s32 sz;
    u16 key;
    c = lbl_80347E88;
    e = &lbl_80347E84[c->idx];
    key = c->rec->key;
    a = (*lbl_80347E80)[e->a].keys[key];
    b = (*lbl_80347E80)[e->b].keys[key];
    switch ((u8)n) {
    case 0x22: fl = 1; break;
    case 0x23: fl = 5; break;
    case 0x24: fl = 9; break;
    case 0x29: fl = 3; break;
    case 0x2a: fl = 7; break;
    case 0x2b: fl = 0xb; break;
    case 0x2c: fl = 0xb; break;
    default: return;
    }
    /* Raw shape stream: u16 scalar count, u16 type, then typed float data. */
    cnt = *a++;
    switch ((u8)*a++) {
    case 0x22: fl |= 0x10; sz = 3; break;
    case 0x23: fl |= 0x50; sz = 4; break;
    case 0x29: fl |= 0x30; sz = 6; break;
    case 0x2a: fl |= 0x70; sz = 7; break;
    case 0x82: fl |= 0x40; sz = 1; break;
    case 0x80: fl |= 0x20; sz = 3; break;
    case 0x81: fl |= 0x60; sz = 4; break;
    default: return;
    }
    cnt /= sz;
    fn_80296424((f32*)p, (f32*)a, (f32*)(b + 2), cnt | fl << 16, e->frac);
}

/* NON_MATCHING: njColorBlendingMode - The original table is copied through its external symbol; aggregate-copy and blend-call scheduling differ. */
/* ORIGINAL_BUG: njColorBlendingMode - Modes outside 0..11 index beyond the local 12-entry mode table without a guard. */
void njColorBlendingMode(s32 target, s32 mode) {
    NjBlendModes modes = lbl_802DAD48;
    lbl_803457A8.blendType = 1;
    lbl_803457A8.blendOp = 5;
    if (mode == 0) {
        lbl_803457A8.blendSrc = 5;
        lbl_803457A8.blendDst = 4;
    } else if (mode == 1) {
        lbl_803457A8.blendDst = 5;
        lbl_803457A8.blendSrc = 4;
    } else if (target == 0) {
        lbl_803457A8.blendSrc = modes.mode[mode];
    } else {
        lbl_803457A8.blendDst = modes.mode[mode];
    }
    GXSetBlendMode(lbl_803457A8.blendType, lbl_803457A8.blendSrc,
                   lbl_803457A8.blendDst, lbl_803457A8.blendOp);
}

/* NON_MATCHING: fn_80296DC8 - Complete four-case sampler update; early constant load scheduling differs with the stock compiler. */
void fn_80296DC8(s32 mode) {
    lbl_803457A8.w48 = -1;
    switch (mode) {
    case 0:
        lbl_803457A8.h1e = 1;
        lbl_803457A8.h20 = 1;
        break;
    case 0x20000:
        lbl_803457A8.h20 = 2;
        break;
    case 0x40000:
        lbl_803457A8.h1e = 2;
        break;
    case 0x60000:
        lbl_803457A8.h1e = 2;
        lbl_803457A8.h20 = 2;
        break;
    }
}

/* NON_MATCHING: fn_80296E4C - Complete four-case sampler update; switch-bound constant addressing differs with the stock compiler. */
void fn_80296E4C(s32 mode) {
    lbl_803457A8.w48 = -1;
    switch (mode) {
    case 0:
        lbl_803457A8.h1e = 1;
        lbl_803457A8.h20 = 1;
        break;
    case 0x8000:
        lbl_803457A8.h20 = 0;
        break;
    case 0x10000:
        lbl_803457A8.h1e = 0;
        break;
    case 0x18000:
        lbl_803457A8.h1e = 0;
        lbl_803457A8.h20 = 0;
        break;
    }
}

#undef NJ03_MADD
#undef NJ03_MSUB
#undef NJ03_NMSUB
