/* The SDK's paired-single matrix and vector routines, in C. Big-endian world (tools/build/becc.py).
 *
 * The originals are hand-written assembly (extern/sdk/dolphin/mtx); the port's source filter removes
 * them. Where the SDK ships a C twin (C_MTX...), the PS name forwards to it; the vector routines have
 * none in this SDK revision and are written out. [I] Results can differ from the console's in the
 * last bits: the assembly rounds through fused multiply-adds and reciprocal estimates. */
#include <dolphin/mtx.h>
#include <math.h>

void PSMTXIdentity(Mtx m) { C_MTXIdentity(m); }
void PSMTXCopy(const Mtx src, Mtx dst) { C_MTXCopy(src, dst); }
void PSMTXConcat(const Mtx a, const Mtx b, Mtx ab) { C_MTXConcat(a, b, ab); }
void PSMTXConcatArray(const Mtx a, const Mtx *src, Mtx *dst, u32 count) { C_MTXConcatArray(a, src, dst, count); }
void PSMTXTranspose(const Mtx src, Mtx transposed) { C_MTXTranspose(src, transposed); }
u32 PSMTXInverse(const Mtx src, Mtx inverse) { return C_MTXInverse(src, inverse); }
u32 PSMTXInvXpose(const Mtx src, Mtx result) { return C_MTXInvXpose(src, result); }
void PSMTXQuat(Mtx m, const Quaternion *q) { C_MTXQuat(m, q); }
void PSMTXReflect(Mtx m, const Vec *p, const Vec *n) { C_MTXReflect(m, p, n); }
void PSMTXTrans(Mtx m, f32 x, f32 y, f32 z) { C_MTXTrans(m, x, y, z); }
void PSMTXTransApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { C_MTXTransApply(src, dst, x, y, z); }
void PSMTXScale(Mtx m, f32 x, f32 y, f32 z) { C_MTXScale(m, x, y, z); }
void PSMTXScaleApply(const Mtx src, Mtx dst, f32 x, f32 y, f32 z) { C_MTXScaleApply(src, dst, x, y, z); }
void PSMTXRotRad(Mtx m, char axis, f32 radians) { C_MTXRotRad(m, axis, radians); }
void PSMTXRotTrig(Mtx m, char axis, f32 sine, f32 cosine) { C_MTXRotTrig(m, axis, sine, cosine); }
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
void PSMTXMultVec(const Mtx m, const Vec *src, Vec *dst)
{
    f32 x = src->x, y = src->y, z = src->z;
    dst->x = m[0][0] * x + m[0][1] * y + m[0][2] * z + m[0][3];
    dst->y = m[1][0] * x + m[1][1] * y + m[1][2] * z + m[1][3];
    dst->z = m[2][0] * x + m[2][1] * y + m[2][2] * z + m[2][3];
}

void PSMTXMultVecArray(const Mtx m, const Vec *src, Vec *dst, u32 count)
{
    u32 i;
    for (i = 0; i < count; i++) PSMTXMultVec(m, &src[i], &dst[i]);
}

void PSMTXMultVecSR(const Mtx m, const Vec *src, Vec *dst)
{
    f32 x = src->x, y = src->y, z = src->z;
    dst->x = m[0][0] * x + m[0][1] * y + m[0][2] * z;
    dst->y = m[1][0] * x + m[1][1] * y + m[1][2] * z;
    dst->z = m[2][0] * x + m[2][1] * y + m[2][2] * z;
}

void PSMTXMultVecArraySR(const Mtx m, const Vec *src, Vec *dst, u32 count)
{
    u32 i;
    for (i = 0; i < count; i++) PSMTXMultVecSR(m, &src[i], &dst[i]);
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
