/* Coverage additions reviewed against the GEAE8P instruction streams. */
extern u32 lbl_80347F90;
extern u32 lbl_80347F98;
extern s32 lbl_80347FA4;

/* Shape keys are raw eight-byte rows: a frame followed by a vector-array pointer. */
typedef struct {
    u32 frame;
    NJS_POINT3* data;
} NjShapeKey;

/* Keep the fmuls rounding before each fmadds on hosts without contraction. */
#ifdef __MWERKS__
#define NJ06_MADD(a, b, c) ((a) * (b) + (c))
#else
extern float fmaf(float, float, float);
#define NJ06_MADD(a, b, c) fmaf((a), (b), (c))
#endif

/* NON_MATCHING: fn_802A7680 - Stock compiler folds the vertex-buffer and environment-state pointer copies in the chunk walk. */
/* ORIGINAL_BUG: fn_802A7680 - A non-null vertex list beginning with the end marker stores the unassigned local flags. */
s32 fn_802A7680(NjModel* m) {
    u32* v;
    s16* p;
    u32* base;
    u32 hdr;
    u32 w;
    u32 flags;

    if ((_nj_control_3d_flag_ & 0x100) && m->r > 0.0f) {
        if (fn_80288C68(m)) return -1;
    }
    v = m->vlist;
    base = (u32*)lbl_80347EFC;
    if (v != 0) {
        while (((hdr = *v) & 0xff) != 0xff) { /* vertex stream: type and word count */
            w = v[1]; /* vertex stream: count and destination word offset */
            v += 2;
            lbl_80346620.n = w >> 16;
            lbl_80346620.data = v;
            lbl_80347EF4 += w >> 16;
            lbl_80346620.dst = base + (w & 0xffff);
            v += (s32)(hdr >> 16) - 1; /* vertex stream: remaining payload words */
            flags = hdr & 0x7fff;
        }
        lbl_80347F90 = flags;
    }
    p = m->plist;
    if (p != 0) {
        fn_8029CA58();
        switch (lbl_80346A50) {
        case 1:
            lbl_80347E20 = 0;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            break;
        case 2:
            lbl_80347E20 = 1;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            break;
        case 3:
            lbl_80347E20 = 2;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            break;
        case 4:
            lbl_80347E20 = 3;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            lbl_80347E20 = 4;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            break;
        case 5:
            lbl_80347E20 = 3;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            break;
        case 6:
            lbl_80347E20 = 4;
            fn_802A7894(p, lbl_80347F90, lbl_80346620.data);
            break;
        }
    }
    return 0;
}

/* NON_MATCHING: fn_802A7FA0 - Stock compiler folds the vertex-buffer and environment-state pointer copies in the chunk walk. */
/* ORIGINAL_BUG: fn_802A7FA0 - A non-null vertex list beginning with the end marker stores the unassigned local flags. */
s32 fn_802A7FA0(NjModel* m) {
    u32* v;
    s16* p;
    u32* base;
    u32 hdr;
    u32 w;
    u32 flags;

    if ((_nj_control_3d_flag_ & 0x100) && m->r > 0.0f) {
        if (fn_80288C68(m)) return -1;
    }
    v = m->vlist;
    base = (u32*)lbl_80347EFC;
    if (v != 0) {
        while (((hdr = *v) & 0xff) != 0xff) { /* vertex stream: type and word count */
            w = v[1]; /* vertex stream: count and destination word offset */
            v += 2;
            lbl_80347EF4 += w >> 16;
            lbl_80346658.data = v;
            lbl_80346658.n = w >> 16;
            lbl_80346658.dst = base + (w & 0xffff);
            v += (s32)(hdr >> 16) - 1; /* vertex stream: remaining payload words */
            flags = hdr & 0x7fff;
        }
        lbl_80347F98 = flags;
    }
    p = m->plist;
    if (p != 0) {
        fn_8029CA58();
        switch (lbl_80346A50) {
        case 1:
            lbl_80347E20 = 0;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            break;
        case 2:
            lbl_80347E20 = 1;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            break;
        case 3:
            lbl_80347E20 = 2;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            break;
        case 4:
            lbl_80347E20 = 3;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            lbl_80347E20 = 4;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            break;
        case 5:
            lbl_80347E20 = 3;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            break;
        case 6:
            lbl_80347E20 = 4;
            fn_802A81B4(p, lbl_80347F98, lbl_80346658.data);
            break;
        }
    }
    return 0;
}

/* NON_MATCHING: fn_802A8D64 - Stock compiler folds the buffer and NGGD argument copies and schedules the descriptor stores differently. */
void fn_802A8D64(void* buffer, s32 size, s32 pass) {
    NgDlHdr* h;
    NgGd* gd;
    NgDl* dl;
    u8* p;
    u32 pad;

    lbl_80347F6C = 2;
    lbl_80347F70 = 5;
    lbl_803457A8.w48 = -1;
    lbl_80347FA0 = buffer;
    lbl_80347FA4 = size;
    lbl_80346A50 = pass;
    if (buffer != 0 && size != 0) {
        h = buffer;
        lbl_80347FB0 = h;
        h->magic = 0x4e47444c;
        h->off[0] = 0xffffffff;
        h->off[1] = 0xffffffff;
        gd = (NgGd*)(h + 1);
        dl = &gd->dl;
        p = (u8*)(dl + 1);
        pad = (u32)p & 31;
        lbl_80347FA8 = gd;
        gd->magic = 0x4e474744;
        gd->w4 = 0;
        lbl_80347FAC = dl;
        fn_802AC730(p, 0, pad);
        p += pad;
        lbl_80347FAC->data = p;
        /* Retain the original length arithmetic relative to the NGGD block. */
        GXBeginDisplayList(p, (u32)size - ((u8*)buffer - (u8*)gd) - (p - (u8*)gd));
        lbl_803457A8.w48 = -1;
        lbl_80347FB4 = 0;
    }
}

/* NON_MATCHING: fn_802A8E50 - Stock compiler folds the NGGD argument copy and schedules descriptor and saved-register operations differently. */
void fn_802A8E50(void* buffer, s32 size, s32 pass) {
    NgDlHdr* h;
    NgGd* gd;
    NgDl* dl;
    u8* p;
    u32 pad;

    lbl_80347F6C = 2;
    lbl_80347F70 = 5;
    lbl_803457A8.w48 = -1;
    lbl_80347FA0 = buffer;
    lbl_80347FA4 = size;
    lbl_80346A50 = pass;
    if (buffer != 0 && size != 0) {
        DCInvalidateRange(buffer, size);
        h = buffer;
        lbl_80347FB0 = h;
        h->magic = 0x4e47444c;
        h->off[0] = 0xffffffff;
        h->off[1] = 0xffffffff;
        gd = (NgGd*)(h + 1);
        dl = &gd->dl;
        p = (u8*)(dl + 1);
        pad = (u32)p & 31;
        lbl_80347FA8 = gd;
        gd->magic = 0x4e474744;
        gd->w4 = 0;
        lbl_80347FAC = dl;
        fn_802AC730(p, 0, pad);
        p += pad;
        lbl_80347FAC->data = p;
        /* Retain the original length arithmetic relative to the NGGD block. */
        GXBeginDisplayList(p, (u32)size - ((u8*)buffer - (u8*)gd) - (p - (u8*)gd));
        lbl_803457A8.w48 = -1;
        lbl_80347FB4 = 0;
    }
}

#ifdef PORT_GUEST
/* The port draws models from meshes made once: the shape just made in the buffer is told, as the game's other writers do. */
extern void DCStoreRange(void*, u32);
#define NJ06_SHAPE_MADE(end) DCStoreRange((void*)lbl_80347FB8, (u32)(end) + 4 - (u32)lbl_80347FB8)
#endif

/* NON_MATCHING: fn_802A93CC - Stock compiler assigns different saved and stream-walking registers; shape interpolation retains the original fused order. */
void fn_802A93CC(void* a, void* b, void* c, void* d, u32* src, u32** dst, f32 t) {
    f32 fracA;
    s32 *loA, *hiA;
    f32 fracB;
    s32 *loB, *hiB;
    NJS_POINT3 *a0, *b0, *a1, *b1;
    f32 invA, invB;
    s32 position;
    u32 hdr;
    u32 *in, *out, *v;
    u32 size;
    s32 count, normal, color, flags;
    s32 i;

    if (a != 0) {
        fn_802939C4(a, 8, (s32)b, t, &loA, &hiA, &fracA);
        invA = 1.0f - fracA;
        a0 = ((NjShapeKey*)loA)->data;
        a1 = ((NjShapeKey*)hiA)->data;
    }
    if (c != 0) {
        fn_802939C4(c, 8, (s32)d, t, &loB, &hiB, &fracB);
        invB = 1.0f - fracB;
        b0 = ((NjShapeKey*)loB)->data;
        b1 = ((NjShapeKey*)hiB)->data;
    }
    out = (u32*)lbl_80347FB8;
    in = src;
    *dst = out;
    for (;;) {
        hdr = in[0]; /* vertex stream: type and payload size */
        if ((hdr & 0xff) == 0xff) {
            *out = hdr;
#ifdef PORT_GUEST
            NJ06_SHAPE_MADE(out);
#endif
            break;
        }
        size = hdr >> 16;
        count = in[1] >> 16; /* vertex stream: unsigned vertex count */
        v = in;
        switch (hdr & 0xff) {
        case 0x22: position = 1; normal = 0; color = 0; flags = 0; break;
        case 0x23: position = 1; normal = 0; color = 1; flags = 0; break;
        case 0x24: position = 1; normal = 0; color = 0; flags = 1; break;
        case 0x29: position = 1; normal = 1; color = 0; flags = 0; break;
        case 0x2a: position = 1; normal = 1; color = 1; flags = 0; break;
        case 0x2b: position = 1; normal = 1; color = 0; flags = 1; break;
        case 0x2c: position = 1; normal = 1; color = 0; flags = 1; break;
        default: position = 0; normal = 0; color = 0; flags = 0; break;
        }
        out[0] = hdr;
        out[1] = in[1]; /* vertex stream: retain count and destination offset */
        v += 2;
        out += 2;
        for (i = 0; i < count; i++) {
            if (position) {
                if (a != 0) {
                    ((NJS_POINT3*)out)->x = NJ06_MADD(a0->x, invA, a1->x * fracA);
                    ((NJS_POINT3*)out)->y = NJ06_MADD(a0->y, invA, a1->y * fracA);
                    ((NJS_POINT3*)out)->z = NJ06_MADD(a0->z, invA, a1->z * fracA);
                    a0++;
                    a1++;
                } else {
                    ((NJS_POINT3*)out)->x = ((NJS_POINT3*)v)->x;
                    ((NJS_POINT3*)out)->y = ((NJS_POINT3*)v)->y;
                    ((NJS_POINT3*)out)->z = ((NJS_POINT3*)v)->z;
                }
                out += 3;
                v += 3;
            }
            if (normal) {
                if (c != 0) {
                    ((NJS_POINT3*)out)->x = NJ06_MADD(b0->x, invB, b1->x * fracB);
                    ((NJS_POINT3*)out)->y = NJ06_MADD(b0->y, invB, b1->y * fracB);
                    ((NJS_POINT3*)out)->z = NJ06_MADD(b0->z, invB, b1->z * fracB);
                    b0++;
                    b1++;
                } else {
                    ((NJS_POINT3*)out)->x = ((NJS_POINT3*)v)->x;
                    ((NJS_POINT3*)out)->y = ((NJS_POINT3*)v)->y;
                    ((NJS_POINT3*)out)->z = ((NJS_POINT3*)v)->z;
                }
                out += 3;
                v += 3;
            }
            if (color) *out++ = *v++; /* vertex stream: packed color */
            if (flags) *out++ = *v++; /* vertex stream: packed attribute word */
        }
        in += size + 1; /* vertex stream: next chunk, independently of emitted fields */
    }
}

/* NON_MATCHING: fn_802A9C20 - Stock compiler schedules vector temporaries and stream registers differently; both motion samples and their blend retain the original fused order. */
void fn_802A9C20(void* a, void* b, f32 t1, f32 t2, f32 t3, void* c, void* d,
                 void* e, void* f, void* g, void* h, u32* src, u32** dst) {
    f32 fracA;
    s32 *loA, *hiA;
    f32 fracB;
    s32 *loB, *hiB;
    f32 fracC;
    s32 *loC, *hiC;
    f32 fracD;
    s32 *loD, *hiD;
    NJS_POINT3 *a0, *b0, *a1, *b1, *c0, *d0, *c1, *d1;
    f32 invBlend = 1.0f - t3;
    f32 invA, invB, invC, invD;
    f32 x0, y0, z0, x1, y1, z1;
    s32 position;
    u32 hdr;
    u32 *in, *out, *v;
    u32 size;
    s32 count, normal, color, flags;
    s32 i;

    if (a != 0) {
        fn_802939C4(a, 8, (s32)b, t1, &loA, &hiA, &fracA);
        invA = 1.0f - fracA;
        a0 = ((NjShapeKey*)loA)->data;
        a1 = ((NjShapeKey*)hiA)->data;
    }
    if (c != 0) {
        fn_802939C4(c, 8, (s32)d, t1, &loB, &hiB, &fracB);
        invB = 1.0f - fracB;
        b0 = ((NjShapeKey*)loB)->data;
        b1 = ((NjShapeKey*)hiB)->data;
    }
    if (e != 0) {
        fn_802939C4(e, 8, (s32)f, t2, &loC, &hiC, &fracC);
        invC = 1.0f - fracC;
        c0 = ((NjShapeKey*)loC)->data;
        c1 = ((NjShapeKey*)hiC)->data;
    }
    if (g != 0) {
        fn_802939C4(g, 8, (s32)h, t2, &loD, &hiD, &fracD);
        invD = 1.0f - fracD;
        d0 = ((NjShapeKey*)loD)->data;
        d1 = ((NjShapeKey*)hiD)->data;
    }
    out = (u32*)lbl_80347FB8;
    in = src;
    *dst = out;
    for (;;) {
        hdr = in[0]; /* vertex stream: type and payload size */
        if ((hdr & 0xff) == 0xff) {
            *out = hdr;
#ifdef PORT_GUEST
            NJ06_SHAPE_MADE(out);
#endif
            break;
        }
        size = hdr >> 16;
        count = in[1] >> 16; /* vertex stream: unsigned vertex count */
        v = in;
        switch (hdr & 0xff) {
        case 0x22: position = 1; normal = 0; color = 0; flags = 0; break;
        case 0x23: position = 1; normal = 0; color = 1; flags = 0; break;
        case 0x24: position = 1; normal = 0; color = 0; flags = 1; break;
        case 0x29: position = 1; normal = 1; color = 0; flags = 0; break;
        case 0x2a: position = 1; normal = 1; color = 1; flags = 0; break;
        case 0x2b: position = 1; normal = 1; color = 0; flags = 1; break;
        case 0x2c: position = 1; normal = 1; color = 0; flags = 1; break;
        default: position = 0; normal = 0; color = 0; flags = 0; break;
        }
        out[0] = hdr;
        out[1] = in[1]; /* vertex stream: retain count and destination offset */
        v += 2;
        out += 2;
        for (i = 0; i < count; i++) {
            if (position) {
                if (a != 0) {
                    x0 = NJ06_MADD(a0->x, invA, a1->x * fracA);
                    y0 = NJ06_MADD(a0->y, invA, a1->y * fracA);
                    z0 = NJ06_MADD(a0->z, invA, a1->z * fracA);
                    a0++;
                    a1++;
                } else {
                    x0 = ((NJS_POINT3*)v)->x;
                    y0 = ((NJS_POINT3*)v)->y;
                    z0 = ((NJS_POINT3*)v)->z;
                }
                if (e != 0) {
                    x1 = NJ06_MADD(c0->x, invC, c1->x * fracC);
                    y1 = NJ06_MADD(c0->y, invC, c1->y * fracC);
                    z1 = NJ06_MADD(c0->z, invC, c1->z * fracC);
                    c0++;
                    c1++;
                } else {
                    x1 = ((NJS_POINT3*)v)->x;
                    y1 = ((NJS_POINT3*)v)->y;
                    z1 = ((NJS_POINT3*)v)->z;
                }
                ((NJS_POINT3*)out)->x = NJ06_MADD(x0, invBlend, x1 * t3);
                ((NJS_POINT3*)out)->y = NJ06_MADD(y0, invBlend, y1 * t3);
                ((NJS_POINT3*)out)->z = NJ06_MADD(z0, invBlend, z1 * t3);
                v += 3;
                out += 3;
            }
            if (normal) {
                if (c != 0) {
                    x0 = NJ06_MADD(b0->x, invB, b1->x * fracB);
                    y0 = NJ06_MADD(b0->y, invB, b1->y * fracB);
                    z0 = NJ06_MADD(b0->z, invB, b1->z * fracB);
                    b0++;
                    b1++;
                } else {
                    x0 = ((NJS_POINT3*)v)->x;
                    y0 = ((NJS_POINT3*)v)->y;
                    z0 = ((NJS_POINT3*)v)->z;
                }
                if (g != 0) {
                    x1 = NJ06_MADD(d0->x, invD, d1->x * fracD);
                    y1 = NJ06_MADD(d0->y, invD, d1->y * fracD);
                    z1 = NJ06_MADD(d0->z, invD, d1->z * fracD);
                    d0++;
                    d1++;
                } else {
                    x1 = ((NJS_POINT3*)v)->x;
                    y1 = ((NJS_POINT3*)v)->y;
                    z1 = ((NJS_POINT3*)v)->z;
                }
                ((NJS_POINT3*)out)->x = NJ06_MADD(x0, invBlend, x1 * t3);
                ((NJS_POINT3*)out)->y = NJ06_MADD(y0, invBlend, y1 * t3);
                ((NJS_POINT3*)out)->z = NJ06_MADD(z0, invBlend, z1 * t3);
                v += 3;
                out += 3;
            }
            if (color) *out++ = *v++; /* vertex stream: packed color */
            if (flags) *out++ = *v++; /* vertex stream: packed attribute word */
        }
        in += size + 1; /* vertex stream: next chunk, independently of emitted fields */
    }
}

#undef NJ06_MADD
