/* Additional Ninja coverage; layouts and chunk cases checked against ninja.s. */

/* Proposed additions to ninja_lib.h: these routines consume vertex chunk data. */
void fn_802A5A58(s32 n, NJS_VECTOR* dst, NJS_VECTOR* src);
void fn_802A5AD0(s32 n, NJS_VECTOR* dst, NJS_VECTOR* src);
void fn_802A5B48(s32 n, NJS_VECTOR* dst, NJS_VECTOR* src);
void fn_802A5EF8(s32 n, NJS_POINT3* dst, NJS_POINT3* src);
void fn_80286EE8(void);
void fn_8028B498(void);

/* NON_MATCHING: fn_80286EE8 - Stock compiler folds the channel-mask pointer into the table base and reverses the walker/base register copies. */
void fn_80286EE8(void) {
    NjLightTbl* t = &lbl_80344DE0;
    s32 i;
    t->chan[0].mask = 0;
    t->chan[1].mask = 0;
    for (i = 0; i < 8; i++) {
        if (t->light[i].type == 1) {
            PSMTXMultVec(lbl_80347EB4, &t->light[i].pos, &t->light[i].vpos);
            switch (t->light[i].kind) {
            case 0:
            case 3:
                t->chan[0].mask |= t->light[i].mask;
                t->chan[1].mask |= t->light[i].mask;
                break;
            }
        }
    }
    if (t->chan[0].mask != 0) {
        lbl_80344DE0.chan[0].diff_fn = 2;
        lbl_80344DE0.chan[0].attn_fn = 1;
        lbl_80344DE0.chan[1].diff_fn = 2;
        lbl_80344DE0.chan[1].attn_fn = 1;
    }
    lbl_80344DE0.light[0].w00 = 1;
    lbl_80344DE0.dirty = 1;
}

/* NON_MATCHING: fn_80287D98 - Stock compiler allocates the chunk header, count and environment-state base differently. */
/* ORIGINAL_BUG: fn_80287D98 - An immediate vertex-list terminator returns flags without assigning it. */
s32 fn_80287D98(u32* v, void* base) {
    u32 w;
    u32 h;
    u32 cnt;
    u32 size;
    u32 flags;
    u32 idx;
    NjEnvState* env = &lbl_80300794;

    while (((w = *v) & 0xff) != 0xff) {
        h = v[1]; /* vertex chunk: high half = count, low half = destination index */
        v += 2;
        cnt = h >> 16;
        env->n = cnt;
        env->data = v;
        lbl_80347EF4 += cnt;
        lbl_80347EF8 += cnt;
        size = w >> 16; /* chunk size in u32 words, excluding the first header word */
        idx = h & 0xffff;
        flags = w & 0x7fff;
        switch (w & 0xff) { /* vertex format in the low header byte */
        case 0x29:
            env->dst = (NjPosNrm*)base + idx;
            fn_802A21C4(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x2a:
            env->dst = (NjPosNrmCol*)base + idx;
            fn_802A5D20(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x2c:
            env->dst = (NjPosNrm*)base + idx;
            fn_802A5F2C(cnt, env->dst, v, flags);
            flags = 0x29;
            break;
        case 0x2b:
            env->dst = (NjPosNrmCol*)base + idx;
            fn_802A5B48(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x22:
            env->dst = (NJS_POINT3*)base + idx;
            fn_802A5EF8(cnt, env->dst, (NJS_POINT3*)v);
            break;
        case 0x24:
            env->dst = (NjColVtx*)base + idx;
            fn_802A5AD0(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x23:
            env->dst = (NjColVtx*)base + idx;
            fn_802A5A58(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        }
        v += (s32)size - 1;
    }
    return flags;
}

/* NON_MATCHING: fn_80289228 - Stock compiler allocates the chunk header, count and environment-state base differently. */
/* ORIGINAL_BUG: fn_80289228 - An immediate vertex-list terminator returns flags without assigning it. */
s32 fn_80289228(u32* v, void* base) {
    u32 w;
    u32 h;
    u32 cnt;
    u32 size;
    u32 flags;
    u32 idx;
    NjEnvState* env = &lbl_80300760;

    while (((w = *v) & 0xff) != 0xff) {
        h = v[1]; /* vertex chunk: high half = count, low half = destination index */
        v += 2;
        cnt = h >> 16;
        env->n = cnt;
        env->data = v;
        lbl_80347EF4 += cnt;
        lbl_80347EF8 += cnt;
        size = w >> 16; /* chunk size in u32 words, excluding the first header word */
        idx = h & 0xffff;
        flags = w & 0x7fff;
        switch (w & 0xff) { /* vertex format in the low header byte */
        case 0x29:
            env->dst = (NjPosNrm*)base + idx;
            fn_802A21C4(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x2a:
            env->dst = (NjPosNrmCol*)base + idx;
            fn_802A5D20(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x2c:
            env->dst = (NjPosNrm*)base + idx;
            fn_802A5F2C(cnt, env->dst, v, flags);
            flags = 0x29;
            break;
        case 0x2b:
            env->dst = (NjPosNrmCol*)base + idx;
            fn_802A5B48(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x22:
            env->dst = (NJS_POINT3*)base + idx;
            fn_802A5EF8(cnt, env->dst, (NJS_POINT3*)v);
            break;
        case 0x24:
            env->dst = (NjColVtx*)base + idx;
            fn_802A5AD0(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        case 0x23:
            env->dst = (NjColVtx*)base + idx;
            fn_802A5A58(cnt, env->dst, (NJS_VECTOR*)v);
            break;
        }
        v += (s32)size - 1;
    }
    return flags;
}

/* NON_MATCHING: fn_8028B498 - Stock compiler folds the channel-mask pointer into the table base and reverses the walker/base register copies. */
void fn_8028B498(void) {
    NjLightTbl* t = &lbl_80345350;
    s32 i;
    t->chan[0].mask = 0;
    t->chan[1].mask = 0;
    for (i = 0; i < 8; i++) {
        if (t->light[i].type == 1) {
            PSMTXMultVec(lbl_80347EB4, &t->light[i].pos, &t->light[i].vpos);
            switch (t->light[i].kind) {
            case 0:
            case 3:
                t->chan[0].mask |= t->light[i].mask;
                t->chan[1].mask |= t->light[i].mask;
                break;
            }
        }
    }
    if (t->chan[0].mask != 0) {
        lbl_80345350.chan[0].diff_fn = 2;
        lbl_80345350.chan[0].attn_fn = 1;
        lbl_80345350.chan[1].diff_fn = 2;
        lbl_80345350.chan[1].attn_fn = 1;
    }
    lbl_80345350.light[0].w00 = 1;
    lbl_80345350.dirty = 1;
}

#pragma optimization_level 1
/* NON_MATCHING: fn_8028BAEC - Stock compiler schedules the target components differently even with branch-local temporaries. */
void fn_8028BAEC(NJ_KEY* c) {
    NJS_POINT3 target;
    if (c->mode == 2) {
        f32 z, y, x;
        x = c->p1[0];
        y = c->p1[1];
        z = c->p1[2];
        target.x = x;
        target.y = y;
        target.z = z;
    } else {
        f32 z, y, x;
        x = c->p0[0] + c->p1[0];
        y = c->p0[1] + c->p1[1];
        z = c->p0[2] + c->p1[2];
        target.x = x;
        target.y = y;
        target.z = z;
    }
    fn_8028B880(c, &target, &lbl_802DAB18);
    fn_8028BA48(c->a);
    fn_802992F8(c->b);
}
#pragma optimization_level reset

/* The three edge-pair tests use separate locals, as in the reference draft.
 * Keep the products rounded before summing squared distances; slope/intercept
 * products contract to fmadds/fnmsubs. sqrtf is the SDK refinement inline. */
/* NON_MATCHING: fn_8028BE90 - Stock compiler assigns different FPRs and spill slots to the three projection tests. */
s32 fn_8028BE90(NJS_POINT3* qa, NJS_POINT3* qb) {
    NJS_POINT2 a[4];
    NJS_POINT2 b[4];
    s32 k;
    s32 hxy, hxz, hyz, cxy, cxz, cyz;
    s32 ret;

    hxy = 0;
    hxz = 0;
    hyz = 0;
    {
        f32 a0x, b0x, a0y, sx, a1x, a1y, sy, b0y, b1x, b1y, la, ma, d2, xa, ca, px, d1, py, mb, cb, xb;
        s32 vb, i, o1, va, j, o2, par;

        a0x = qa[3].x;
        a0y = qa[3].y;
        for (i = 0; i < 4; i++) {
            a1x = qa[i].x;
            a1y = qa[i].y;
            if (a0x < a1x - 0.025f || a0x > 0.025f + a1x) {
                va = 0;
                ma = (a1y - a0y) / (a1x - a0x);
                ca = a0y - ma * a0x;
            } else {
                xa = a0x;
                va = 1;
            }
            sx = (a0x - a1x) * (a0x - a1x);
            sy = (a0y - a1y) * (a0y - a1y);
            la = sx + sy;
            b0x = qb[3].x;
            b0y = qb[3].y;
            for (j = 0; j < 4; j++) {
                b1x = qb[j].x;
                b1y = qb[j].y;
                par = 0;
                if (b0x < b1x - 0.025f || b0x > 0.025f + b1x) {
                    vb = 0;
                    mb = (b1y - b0y) / (b1x - b0x);
                    cb = b0y - mb * b0x;
                } else {
                    xb = b0x;
                    vb = 1;
                }
                if (va == 0 && vb == 0) {
                    if (ma < mb - 0.025f || ma > 0.025f + mb) {
                        px = (cb - ca) / (ma - mb);
                        py = ma * px + ca;
                    } else {
                        par = 1;
                    }
                } else if (vb == 0) {
                    px = xa;
                    py = mb * px + cb;
                } else if (va == 0) {
                    px = xb;
                    py = ma * xb + ca;
                } else {
                    par = 1;
                }
                if (par == 0) {
                    o1 = 0;
                    o2 = 0;
                    sx = (a0x - px) * (a0x - px);
                    sy = (a0y - py) * (a0y - py);
                    d1 = sqrtf(sx + sy);
                    sx = (a1x - px) * (a1x - px);
                    sy = (a1y - py) * (a1y - py);
                    d2 = sqrtf(sx + sy);
                    if (0.025f + sqrtf(la) >= d1 + d2 - 0.025f) {
                        o1 = 1;
                    }
                    sx = (b0x - px) * (b0x - px);
                    sy = (b0y - py) * (b0y - py);
                    d1 = sqrtf(sx + sy);
                    sx = (b1x - px) * (b1x - px);
                    sy = (b1y - py) * (b1y - py);
                    d2 = sqrtf(sx + sy);
                    sx = (b0x - b1x) * (b0x - b1x);
                    sy = (b0y - b1y) * (b0y - b1y);
                    if (0.025f + sqrtf(sx + sy) >= d1 + d2 - 0.025f) {
                        o2 = 1;
                    }
                    if (o1 && o2) {
                        hxy = 1;
                        break;
                    }
                }
                b0x = b1x;
                b0y = b1y;
            }
            if (hxy) break;
            a0x = a1x;
            a0y = a1y;
        }
    }
    {
        f32 a0x, b0x, a0y, sx, a1x, a1y, sy, b0y, b1x, b1y, la, ma, d2, xa, ca, px, d1, py, mb, cb, xb;
        s32 vb, i, o1, va, j, o2, par;

        a0x = qa[3].x;
        a0y = qa[3].z;
        for (i = 0; i < 4; i++) {
            a1x = qa[i].x;
            a1y = qa[i].z;
            if (a0x < a1x - 0.025f || a0x > 0.025f + a1x) {
                va = 0;
                ma = (a1y - a0y) / (a1x - a0x);
                ca = a0y - ma * a0x;
            } else {
                xa = a0x;
                va = 1;
            }
            sx = (a0x - a1x) * (a0x - a1x);
            sy = (a0y - a1y) * (a0y - a1y);
            la = sx + sy;
            b0x = qb[3].x;
            b0y = qb[3].z;
            for (j = 0; j < 4; j++) {
                b1x = qb[j].x;
                b1y = qb[j].z;
                par = 0;
                if (b0x < b1x - 0.025f || b0x > 0.025f + b1x) {
                    vb = 0;
                    mb = (b1y - b0y) / (b1x - b0x);
                    cb = b0y - mb * b0x;
                } else {
                    xb = b0x;
                    vb = 1;
                }
                if (va == 0 && vb == 0) {
                    if (ma < mb - 0.025f || ma > 0.025f + mb) {
                        px = (cb - ca) / (ma - mb);
                        py = ma * px + ca;
                    } else {
                        par = 1;
                    }
                } else if (vb == 0) {
                    px = xa;
                    py = mb * px + cb;
                } else if (va == 0) {
                    px = xb;
                    py = ma * xb + ca;
                } else {
                    par = 1;
                }
                if (par == 0) {
                    o1 = 0;
                    o2 = 0;
                    sx = (a0x - px) * (a0x - px);
                    sy = (a0y - py) * (a0y - py);
                    d1 = sqrtf(sx + sy);
                    sx = (a1x - px) * (a1x - px);
                    sy = (a1y - py) * (a1y - py);
                    d2 = sqrtf(sx + sy);
                    if (0.025f + sqrtf(la) >= d1 + d2 - 0.025f) {
                        o1 = 1;
                    }
                    sx = (b0x - px) * (b0x - px);
                    sy = (b0y - py) * (b0y - py);
                    d1 = sqrtf(sx + sy);
                    sx = (b1x - px) * (b1x - px);
                    sy = (b1y - py) * (b1y - py);
                    d2 = sqrtf(sx + sy);
                    sx = (b0x - b1x) * (b0x - b1x);
                    sy = (b0y - b1y) * (b0y - b1y);
                    if (0.025f + sqrtf(sx + sy) >= d1 + d2 - 0.025f) {
                        o2 = 1;
                    }
                    if (o1 && o2) {
                        hxz = 1;
                        break;
                    }
                }
                b0x = b1x;
                b0y = b1y;
            }
            if (hxz) break;
            a0x = a1x;
            a0y = a1y;
        }
    }
    {
        f32 a0x, b0x, a0y, sx, a1x, a1y, sy, b0y, b1x, b1y, la, ma, d2, xa, ca, px, d1, py, mb, cb, xb;
        s32 vb, i, o1, va, j, o2, par;

        a0x = qa[3].y;
        a0y = qa[3].z;
        for (i = 0; i < 4; i++) {
            a1x = qa[i].y;
            a1y = qa[i].z;
            if (a0x < a1x - 0.025f || a0x > 0.025f + a1x) {
                va = 0;
                ma = (a1y - a0y) / (a1x - a0x);
                ca = a0y - ma * a0x;
            } else {
                xa = a0x;
                va = 1;
            }
            sx = (a0x - a1x) * (a0x - a1x);
            sy = (a0y - a1y) * (a0y - a1y);
            la = sx + sy;
            b0x = qb[3].y;
            b0y = qb[3].z;
            for (j = 0; j < 4; j++) {
                b1x = qb[j].y;
                b1y = qb[j].z;
                par = 0;
                if (b0x < b1x - 0.025f || b0x > 0.025f + b1x) {
                    vb = 0;
                    mb = (b1y - b0y) / (b1x - b0x);
                    cb = b0y - mb * b0x;
                } else {
                    xb = b0x;
                    vb = 1;
                }
                if (va == 0 && vb == 0) {
                    if (ma < mb - 0.025f || ma > 0.025f + mb) {
                        px = (cb - ca) / (ma - mb);
                        py = ma * px + ca;
                    } else {
                        par = 1;
                    }
                } else if (vb == 0) {
                    px = xa;
                    py = mb * px + cb;
                } else if (va == 0) {
                    px = xb;
                    py = ma * xb + ca;
                } else {
                    par = 1;
                }
                if (par == 0) {
                    o1 = 0;
                    o2 = 0;
                    sx = (a0x - px) * (a0x - px);
                    sy = (a0y - py) * (a0y - py);
                    d1 = sqrtf(sx + sy);
                    sx = (a1x - px) * (a1x - px);
                    sy = (a1y - py) * (a1y - py);
                    d2 = sqrtf(sx + sy);
                    if (0.025f + sqrtf(la) >= d1 + d2 - 0.025f) {
                        o1 = 1;
                    }
                    sx = (b0x - px) * (b0x - px);
                    sy = (b0y - py) * (b0y - py);
                    d1 = sqrtf(sx + sy);
                    sx = (b1x - px) * (b1x - px);
                    sy = (b1y - py) * (b1y - py);
                    d2 = sqrtf(sx + sy);
                    sx = (b0x - b1x) * (b0x - b1x);
                    sy = (b0y - b1y) * (b0y - b1y);
                    if (0.025f + sqrtf(sx + sy) >= d1 + d2 - 0.025f) {
                        o2 = 1;
                    }
                    if (o1 && o2) {
                        hyz = 1;
                        break;
                    }
                }
                b0x = b1x;
                b0y = b1y;
            }
            if (hyz) break;
            a0x = a1x;
            a0y = a1y;
        }
    }
    for (k = 0; k < 4; k++) {
        a[k].x = qa[k].x;
        a[k].y = qa[k].y;
        b[k].x = qb[k].x;
        b[k].y = qb[k].y;
    }
    cxy = fn_8028CF20(a, b);
    for (k = 0; k < 4; k++) {
        a[k].x = qa[k].x;
        a[k].y = qa[k].z;
        b[k].x = qb[k].x;
        b[k].y = qb[k].z;
    }
    cxz = fn_8028CF20(a, b);
    for (k = 0; k < 4; k++) {
        a[k].x = qa[k].y;
        a[k].y = qa[k].z;
        b[k].x = qb[k].y;
        b[k].y = qb[k].z;
    }
    cyz = fn_8028CF20(a, b);
    ret = 0;
    if ((hxy || cxy) && (hxz || cxz) && (hyz || cyz)) {
        ret = 1;
    }
    return ret;
}
