/* Collision helpers missing from the imported Ninja reconstruction. */
typedef struct {
    NJS_POINT3 center;
    f32 r;
} NjSphere;

typedef struct {
    s32 index[6][4];
} NjBoxFaceTable;

typedef struct {
    s32 index[5];
} NjBoxEdgeTable;

/* Layout checked against the three table-copy sites in each collision test. */
typedef struct {
    NjBoxFaceTable faces; /* 0x00: corner indices for each face */
    NjBoxFaceTable adj;   /* 0x60: neighbouring face at each edge */
    NjBoxEdgeTable idx;   /* 0xc0: closed edge walk */
} NjBoxCollisionTables;

extern const NjBoxFaceTable lbl_802DAB28;
extern const NjBoxCollisionTables lbl_802DAB88;
extern const NjBoxCollisionTables lbl_802DAC60;

s32 fn_8028DAE4(const NJS_POINT3* qa, const NJS_POINT3* qb);
s32 fn_8028DD5C(NJS_POINT3* v, NjCapsule* c);
s32 fn_8028ED64(NJS_POINT3* v, NjSphere* s);

/* The SDK inline returns x when !(x > 0), including negative and unordered x.
 * Keep that source behavior when the port uses a host math library. */
#ifdef __MWERKS__
#define Nj02Sqrt sqrtf
#else
static inline f32 Nj02Sqrt(f32 x) {
    if (x > 0.0f) {
        /* The SDK's Newton refinement of rsqrt(+infinity) evaluates 0*infinity. */
        if (isinf(x)) return x - x;
        return sqrtf(x);
    }
    return x;
}
#endif

static inline f32 Nj02Dot3(const NJS_POINT3* a, const NJS_POINT3* b) {
    return a->x * b->x + a->y * b->y + a->z * b->z;
}

static inline f32 Nj02Dist3(const NJS_POINT3* a, const NJS_POINT3* b) {
    f32 x, y, z;
    x = (a->x - b->x) * (a->x - b->x);
    y = (a->y - b->y) * (a->y - b->y);
    z = (a->z - b->z) * (a->z - b->z);
    return Nj02Sqrt(x + y + z);
}

/* NON_MATCHING: fn_8028DAE4 - External table copy and face-address hoisting differ with stock GC/1.3.2. */
s32 fn_8028DAE4(const NJS_POINT3* qa, const NJS_POINT3* qb) {
    NJS_POINT3 lo, hi, blo, bhi;
    NJS_POINT3 a[4], b[4];
    s32 i, j, k;
    s32 flags = 0;

    /* The existing bounds helper only reads its input; its declaration lacks const. */
    fn_80290428((NJS_POINT3*)qa, &lo, &hi);
    fn_80290428((NJS_POINT3*)qb, &blo, &bhi);
    if (fn_8028BBCC(&lo, &hi, &blo, &bhi)) {
        NjBoxFaceTable faces = lbl_802DAB28;
        for (i = 0; i < 6; i++) {
            for (k = 0; k < 4; k++) {
                a[k].x = qa[faces.index[i][k]].x;
                a[k].y = qa[faces.index[i][k]].y;
                a[k].z = qa[faces.index[i][k]].z;
            }
            for (j = 0; j < 6; j++) {
                for (k = 0; k < 4; k++) {
                    b[k].x = qb[faces.index[j][k]].x;
                    b[k].y = qb[faces.index[j][k]].y;
                    b[k].z = qb[faces.index[j][k]].z;
                }
                if (fn_8028BE90(a, b)) return 1;
                flags |= fn_8028BC64(a, b);
                if (flags == 7) return 1;
            }
        }
        return 0;
    }
    return 0;
}

/* NON_MATCHING: fn_8028DD5C - Stock compiler propagates constant copies and allocates the collision-loop registers differently; tables remain external. */
/* ORIGINAL_BUG: fn_8028DD5C - Coincident capsule endpoints, degenerate faces/edges, or zero projection offsets divide by zero during normalization or projection. */
s32 fn_8028DD5C(NJS_POINT3* v, NjCapsule* c) {
    NJS_POINT3 lo, hi, clo, chi;
    NJS_POINT3 *p0, *p1, *p2;
    NJS_POINT3 u, q, cp, w, q0, q1, w0, w1;
    f32 x, y, z;
    f32 t, t0, t1, d, len, l, d0, d1, e, h, m;
    f32 sum0, sum1;
    s32 e0, e1, i, j, in, na, nb, nc, in0, in1, cnt0, cnt1, k0, k1;

    fn_80290428(v, &lo, &hi);
    fn_802904E8(c, &clo, &chi);
    if (fn_8028BBCC(&lo, &hi, &clo, &chi)) {
        NjBoxFaceTable faces = lbl_802DAB88.faces;
        NJS_POINT3 n[6];
        NjBoxFaceTable adj = lbl_802DAB88.adj;
        sum0 = sum1 = 0.0f;
        in0 = 1;
        in1 = 1;
        cnt0 = 0;
        cnt1 = 0;
        k0 = 0;
        k1 = 0;
        len = fn_80290008(&c->p0.x, &c->p1.x);
        u.x = c->p1.x - c->p0.x;
        u.y = c->p1.y - c->p0.y;
        u.z = c->p1.z - c->p0.z;
        l = 1.0f / Nj02Sqrt(u.x * u.x + u.y * u.y + u.z * u.z);
        u.x *= l;
        u.y *= l;
        u.z *= l;
        for (i = 0; i < 6; i++) {
            p0 = &v[faces.index[i][0]];
            p2 = &v[faces.index[i][2]];
            p1 = &v[faces.index[i][1]];
            n[i].x = -((p1->y - p0->y) * (p2->z - p0->z) - (p1->z - p0->z) * (p2->y - p0->y));
            n[i].y = -((p1->z - p0->z) * (p2->x - p0->x) - (p1->x - p0->x) * (p2->z - p0->z));
            n[i].z = -((p1->x - p0->x) * (p2->y - p0->y) - (p1->y - p0->y) * (p2->x - p0->x));
            x = n[i].x * n[i].x;
            y = n[i].y * n[i].y;
            z = n[i].z * n[i].z;
            l = 1.0f / Nj02Sqrt(x + y + z);
            n[i].x *= l;
            n[i].y *= l;
            n[i].z *= l;
        }
        for (i = 0; i < 6; i++) {
            in = 1;
            na = 0;
            nb = 0;
            nc = 0;
            d = u.x * n[i].x + u.y * n[i].y + u.z * n[i].z;
            if ((f32)fabs(d) > 0.025f) {
                p0 = &v[faces.index[i][0]];
                t = -(-Nj02Dot3(&n[i], p0) + Nj02Dot3(&c->p0, &n[i])) / d;
                q.x = u.x * t + c->p0.x;
                q.y = u.y * t + c->p0.y;
                q.z = u.z * t + c->p0.z;
                d0 = Nj02Dist3(&q, &c->p0);
                d1 = Nj02Dist3(&q, &c->p1);
                e = (f32)fabs(d0 + d1 - len);
                for (j = 0; j < 4; j++) {
                    NjBoxEdgeTable idx = lbl_802DAB88.idx;
                    e0 = idx.index[j];
                    e1 = idx.index[j + 1];
                    p0 = &v[faces.index[i][e0]];
                    p1 = &v[faces.index[i][e1]];
                    w.x = p0->x - p1->x;
                    w.y = p0->y - p1->y;
                    w.z = p0->z - p1->z;
                    t = (w.x * (q.x - p0->x) + w.y * (q.y - p0->y) + w.z * (q.z - p0->z)) /
                        (w.x * w.x + w.y * w.y + w.z * w.z);
                    cp.x = w.x * t + p0->x;
                    cp.y = w.y * t + p0->y;
                    cp.z = w.z * t + p0->z;
                    w.x = cp.x - q.x;
                    w.y = cp.y - q.y;
                    w.z = cp.z - q.z;
                    l = 1.0f / Nj02Sqrt(w.x * w.x + w.y * w.y + w.z * w.z);
                    w.x *= l;
                    w.y *= l;
                    w.z *= l;
                    x = (f32)fabs(n[adj.index[i][e0]].x - w.x);
                    y = (f32)fabs(n[adj.index[i][e0]].y - w.y);
                    z = (f32)fabs(n[adj.index[i][e0]].z - w.z);
                    if (x <= 0.025f && y <= 0.025f && z <= 0.025f &&
                        (d0 <= c->r || d1 <= c->r || e <= 0.025f)) {
                        in &= 1;
                        nc++;
                    } else {
                        in &= 0;
                        x = Nj02Dist3(&v[faces.index[i][e0]], &cp);
                        y = Nj02Dist3(&v[faces.index[i][e1]], &cp);
                        z = Nj02Dist3(&v[faces.index[i][e0]], &v[faces.index[i][e1]]);
                        m = d0 < d1 ? d0 : d1;
                        h = Nj02Sqrt(c->r * c->r - m * m);
                        if (0.025f + z >= x + y - 0.025f) {
                            if (Nj02Dist3(&q, &cp) < h) na++;
                        } else {
                            x = Nj02Dist3(&v[faces.index[i][e0]], &q);
                            y = Nj02Dist3(&v[faces.index[i][e1]], &q);
                            if (h >= x || h >= y) nb++;
                        }
                    }
                }
                if (in || na + nc == 4 || nb + nc == 4) return 1;
            }
            p0 = &v[faces.index[i][0]];
            t0 = -(-Nj02Dot3(&n[i], p0) + Nj02Dot3(&c->p0, &n[i])) / Nj02Dot3(&n[i], &n[i]);
            t1 = -(-Nj02Dot3(&n[i], p0) + Nj02Dot3(&c->p1, &n[i])) / Nj02Dot3(&n[i], &n[i]);
            q0.x = t0 * n[i].x + c->p0.x;
            q0.y = t0 * n[i].y + c->p0.y;
            q0.z = t0 * n[i].z + c->p0.z;
            q1.x = t1 * n[i].x + c->p1.x;
            q1.y = t1 * n[i].y + c->p1.y;
            q1.z = t1 * n[i].z + c->p1.z;
            w0.x = q0.x - c->p0.x;
            w0.y = q0.y - c->p0.y;
            w0.z = q0.z - c->p0.z;
            l = 1.0f / Nj02Sqrt(w0.x * w0.x + w0.y * w0.y + w0.z * w0.z);
            w0.x *= l;
            w0.y *= l;
            w0.z *= l;
            w1.x = q1.x - c->p1.x;
            w1.y = q1.y - c->p1.y;
            w1.z = q1.z - c->p1.z;
            l = 1.0f / Nj02Sqrt(w1.x * w1.x + w1.y * w1.y + w1.z * w1.z);
            w1.x *= l;
            w1.y *= l;
            w1.z *= l;
            if ((f32)fabs(n[i].x - w0.x) <= 0.025f && (f32)fabs(n[i].y - w0.y) <= 0.025f &&
                (f32)fabs(n[i].z - w0.z) <= 0.025f) {
                in0 &= 1;
                k0++;
            } else {
                in0 &= 0;
                e = Nj02Dist3(&c->p0, &q0);
                if (e <= c->r) cnt0++;
                sum0 += e;
            }
            if ((f32)fabs(n[i].x - w1.x) <= 0.025f && (f32)fabs(n[i].y - w1.y) <= 0.025f &&
                (f32)fabs(n[i].z - w1.z) <= 0.025f) {
                in1 &= 1;
                k1++;
            } else {
                in1 &= 0;
                e = Nj02Dist3(&c->p1, &q1);
                if (e <= c->r) cnt1++;
                sum1 += e;
            }
        }
        if (in0 || in1 || cnt0 + k0 == 6 || cnt1 + k1 == 6) {
            if (cnt0 == 2 && sum0 * sum0 < 2.0f * c->r * c->r) return 1;
            if (cnt1 == 2 && sum1 * sum1 < 2.0f * c->r * c->r) return 1;
            if (cnt0 < 2 || cnt1 < 2) return 1;
        }
    }
    return 0;
}

/* NON_MATCHING: fn_8028ED64 - Stock compiler allocates the projection-loop registers differently and copies the external tables explicitly. */
/* ORIGINAL_BUG: fn_8028ED64 - Degenerate faces/edges or zero projection offsets divide by zero during normalization or projection. */
s32 fn_8028ED64(NJS_POINT3* v, NjSphere* s) {
    NJS_POINT3 lo, hi, slo, shi;
    NJS_POINT3 *p0, *p1, *p2;
    NJS_POINT3 q, c, w;
    f32 x, y, z, t, d, len;
    s32 e0, i, j, out, in;

    fn_80290428(v, &lo, &hi);
    fn_80290708(&s->center.x, &slo.x, &shi.x);
    if (fn_8028BBCC(&lo, &hi, &slo, &shi)) {
        NjBoxFaceTable faces = lbl_802DAC60.faces;
        NJS_POINT3 n[6];
        NjBoxFaceTable adj = lbl_802DAC60.adj;
        out = 1;
        for (i = 0; i < 6; i++) {
            p0 = &v[faces.index[i][0]];
            p2 = &v[faces.index[i][2]];
            p1 = &v[faces.index[i][1]];
            n[i].x = -((p1->y - p0->y) * (p2->z - p0->z) - (p1->z - p0->z) * (p2->y - p0->y));
            n[i].y = -((p1->z - p0->z) * (p2->x - p0->x) - (p1->x - p0->x) * (p2->z - p0->z));
            n[i].z = -((p1->x - p0->x) * (p2->y - p0->y) - (p1->y - p0->y) * (p2->x - p0->x));
            x = n[i].x * n[i].x;
            y = n[i].y * n[i].y;
            z = n[i].z * n[i].z;
            len = 1.0f / Nj02Sqrt(x + y + z);
            n[i].x *= len;
            n[i].y *= len;
            n[i].z *= len;
        }
        for (i = 0; i < 6; i++) {
            in = 1;
            p0 = &v[faces.index[i][0]];
            t = -(-Nj02Dot3(&n[i], p0) + Nj02Dot3(&s->center, &n[i])) / Nj02Dot3(&n[i], &n[i]);
            q.x = t * n[i].x + s->center.x;
            q.y = t * n[i].y + s->center.y;
            q.z = t * n[i].z + s->center.z;
            x = (q.x - s->center.x) * (q.x - s->center.x);
            y = (q.y - s->center.y) * (q.y - s->center.y);
            z = (q.z - s->center.z) * (q.z - s->center.z);
            d = Nj02Sqrt(x + y + z);
            for (j = 0; j < 4; j++) {
                NjBoxEdgeTable idx = lbl_802DAC60.idx;
                e0 = idx.index[j];
                p0 = &v[faces.index[i][e0]];
                p1 = &v[faces.index[i][idx.index[j + 1]]];
                w.x = p0->x - p1->x;
                w.y = p0->y - p1->y;
                w.z = p0->z - p1->z;
                t = (w.x * (q.x - p0->x) + w.y * (q.y - p0->y) + w.z * (q.z - p0->z)) /
                    (w.x * w.x + w.y * w.y + w.z * w.z);
                c.x = w.x * t + p0->x;
                c.y = w.y * t + p0->y;
                c.z = w.z * t + p0->z;
                w.x = c.x - q.x;
                w.y = c.y - q.y;
                w.z = c.z - q.z;
                len = 1.0f / Nj02Sqrt(w.x * w.x + w.y * w.y + w.z * w.z);
                w.x *= len;
                w.y *= len;
                w.z *= len;
                if ((f32)fabs(n[adj.index[i][e0]].x - w.x) <= 0.025f &&
                    (f32)fabs(n[adj.index[i][e0]].y - w.y) <= 0.025f &&
                    (f32)fabs(n[adj.index[i][e0]].z - w.z) <= 0.025f && s->r >= d) {
                    in &= 1;
                } else if (d <= s->r) {
                    x = (q.x - c.x) * (q.x - c.x);
                    y = (q.y - c.y) * (q.y - c.y);
                    z = (q.z - c.z) * (q.z - c.z);
                    if (x + y + z <= s->r * s->r - d * d) {
                        in &= 1;
                    } else {
                        in &= 0;
                    }
                } else {
                    in &= 0;
                }
            }
            if (in) return 1;
            w.x = q.x - s->center.x;
            w.y = q.y - s->center.y;
            w.z = q.z - s->center.z;
            len = 1.0f / Nj02Sqrt(w.x * w.x + w.y * w.y + w.z * w.z);
            w.x *= len;
            w.y *= len;
            w.z *= len;
            if ((f32)fabs(n[i].x - w.x) <= 0.025f && (f32)fabs(n[i].y - w.y) <= 0.025f &&
                (f32)fabs(n[i].z - w.z) <= 0.025f) {
                out &= 1;
            } else {
                out &= 0;
            }
        }
        if (out) return 1;
    }
    return 0;
}

#ifdef __MWERKS__
#undef Nj02Sqrt
#endif
