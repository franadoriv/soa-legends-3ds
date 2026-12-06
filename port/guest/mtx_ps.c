/* The SDK's paired-single matrix and vector routines, in C. Big-endian world (tools/build/becc.py).
 *
 * The originals are hand-written assembly (extern/sdk/dolphin/mtx); the port's source filter removes
 * them. Where the SDK ships a C twin (C_MTX...), the PS name forwards to it; the vector routines have
 * none in this SDK revision and are written out. [I] Results can differ from the console's in the
 * last bits: the assembly rounds through fused multiply-adds and reciprocal estimates.
 *
 * The routines the game calls most, the C ones of the SDK included (this file's take the place of those of
 * extern/sdk/dolphin/mtx/mtx.c), are host code: port/host/mtx_native.c, the same arithmetic. */
#include <dolphin/mtx.h>
#include <math.h>

void port_mtx_identity(void *m);
void port_mtx_copy(const void *src, void *dst);
void port_mtx_concat(const void *a, const void *b, void *ab);
void port_mtx_concat_array(const void *a, const void *src, void *dst, u32 count);
u32 port_mtx_inverse(const void *src, void *inv);
void port_mtx_rot_trig(void *m, int axis, f32 s, f32 c);
void port_mtx_rot_rad(void *m, int axis, f32 radians);
void port_mtx_trans(void *m, f32 x, f32 y, f32 z);
void port_mtx_trans_apply(const void *src, void *dst, f32 x, f32 y, f32 z);
void port_mtx_scale(void *m, f32 x, f32 y, f32 z);
void port_mtx_scale_apply(const void *src, void *dst, f32 x, f32 y, f32 z);
void port_mtx_quat(void *m, const void *q);
void port_mtx_mult_vec(const void *m, const void *src, void *dst, u32 count, int translate);

void C_MTXIdentity(Mtx m) { port_mtx_identity(m); }
void C_MTXCopy(const Mtx src, Mtx dst) { port_mtx_copy(src, dst); }
void C_MTXConcat(const Mtx a, const Mtx b, Mtx ab) { port_mtx_concat(a, b, ab); }
void C_MTXConcatArray(const Mtx a, const Mtx *src, Mtx *dst, u32 count) { port_mtx_concat_array(a, src, dst, count); }
u32 C_MTXInverse(const Mtx src, Mtx inverse) { return port_mtx_inverse(src, inverse); }
void C_MTXRotTrig(Mtx m, char axis, f32 sine, f32 cosine) { port_mtx_rot_trig(m, axis, sine, cosine); }
void C_MTXRotRad(Mtx m, char axis, f32 radians) { port_mtx_rot_rad(m, axis, radians); }
void C_MTXTrans(Mtx m, f32 x, f32 y, f32 z) { port_mtx_trans(m, x, y, z); }
void C_MTXTransApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { port_mtx_trans_apply(src, dst, x, y, z); }
void C_MTXScale(Mtx m, f32 x, f32 y, f32 z) { port_mtx_scale(m, x, y, z); }
void C_MTXScaleApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { port_mtx_scale_apply(src, dst, x, y, z); }
void C_MTXQuat(Mtx m, const Quaternion *q) { port_mtx_quat(m, q); }

void PSMTXIdentity(Mtx m) { port_mtx_identity(m); }
void PSMTXCopy(const Mtx src, Mtx dst) { port_mtx_copy(src, dst); }
void PSMTXConcat(const Mtx a, const Mtx b, Mtx ab) { port_mtx_concat(a, b, ab); }
void PSMTXConcatArray(const Mtx a, const Mtx *src, Mtx *dst, u32 count) { port_mtx_concat_array(a, src, dst, count); }
void PSMTXTranspose(const Mtx src, Mtx transposed) { C_MTXTranspose(src, transposed); }
u32 PSMTXInverse(const Mtx src, Mtx inverse) { return port_mtx_inverse(src, inverse); }
u32 PSMTXInvXpose(const Mtx src, Mtx result) { return C_MTXInvXpose(src, result); }
void PSMTXQuat(Mtx m, const Quaternion *q) { port_mtx_quat(m, q); }
void PSMTXReflect(Mtx m, const Vec *p, const Vec *n) { C_MTXReflect(m, p, n); }
void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z) { port_mtx_trans(m, x, y, z); }
void PSMTXTransApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { port_mtx_trans_apply(src, dst, x, y, z); }
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z) { port_mtx_scale(m, x, y, z); }
void PSMTXScaleApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { port_mtx_scale_apply(src, dst, x, y, z); }
void PSMTXRotRad(Mtx m, char axis, f32 radians) { port_mtx_rot_rad(m, axis, radians); }
void PSMTXRotTrig(Mtx m, char axis, f32 sine, f32 cosine) { port_mtx_rot_trig(m, axis, sine, cosine); }
void PSMTXRotAxisRad(Mtx m, const Vec *axis, f32 radians) { C_MTXRotAxisRad(m, axis, radians); }

void PSMTX44Copy(const Mtx44 src, Mtx44 dst)
{
    int row, column;
    if (src == dst) return;
    for (row = 0; row < 4; row++) {
        for (column = 0; column < 4; column++) dst[row][column] = src[row][column];
    }
}

/* Matrix times vector; the SR forms leave the translation column out. Source and destination may be
 * the same object. */
void PSMTXMultVec(const Mtx m, const Vec *src, Vec *dst) { port_mtx_mult_vec(m, src, dst, 1, 1); }
void PSMTXMultVecArray(const Mtx m, const Vec *src, Vec *dst, u32 count) { port_mtx_mult_vec(m, src, dst, count, 1); }
void PSMTXMultVecSR(const Mtx m, const Vec *src, Vec *dst) { port_mtx_mult_vec(m, src, dst, 1, 0); }
void PSMTXMultVecArraySR(const Mtx m, const Vec *src, Vec *dst, u32 count)
{
    port_mtx_mult_vec(m, src, dst, count, 0);
}

void PSVECAdd(const Vec *a, const Vec *b, Vec *sum)
{
    sum->x = a->x + b->x;
    sum->y = a->y + b->y;
    sum->z = a->z + b->z;
}

void PSVECSubtract(const Vec *a, const Vec *b, Vec *difference)
{
    difference->x = a->x - b->x;
    difference->y = a->y - b->y;
    difference->z = a->z - b->z;
}

void PSVECScale(const Vec *src, Vec *dst, f32 scale)
{
    dst->x = src->x * scale;
    dst->y = src->y * scale;
    dst->z = src->z * scale;
}

f32 PSVECSquareMag(const Vec *v) { return v->x * v->x + v->y * v->y + v->z * v->z; }
f32 PSVECMag(const Vec *v) { return sqrtf(PSVECSquareMag(v)); }
f32 PSVECDotProduct(const Vec *a, const Vec *b) { return a->x * b->x + a->y * b->y + a->z * b->z; }

void PSVECNormalize(const Vec *src, Vec *unit)
{
    f32 scale = 1.0f / sqrtf(PSVECSquareMag(src));
    unit->x = src->x * scale;
    unit->y = src->y * scale;
    unit->z = src->z * scale;
}

void C_VECNormalize(const Vec *src, Vec *unit) { PSVECNormalize(src, unit); }

void PSVECCrossProduct(const Vec *a, const Vec *b, Vec *cross)
{
    f32 x = a->y * b->z - a->z * b->y;
    f32 y = a->z * b->x - a->x * b->z;
    f32 z = a->x * b->y - a->y * b->x;
    cross->x = x;
    cross->y = y;
    cross->z = z;
}

f32 PSVECSquareDistance(const Vec *a, const Vec *b)
{
    Vec difference;
    PSVECSubtract(a, b, &difference);
    return PSVECSquareMag(&difference);
}

f32 PSVECDistance(const Vec *a, const Vec *b) { return sqrtf(PSVECSquareDistance(a, b)); }
