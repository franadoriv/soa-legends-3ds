extern u32 lbl_80347F88;

/* NON_MATCHING: fn_802A6184 - Stock compiler folds the vertex-buffer and environment-state pointer copies in the chunk walk. */
/* ORIGINAL_BUG: fn_802A6184 - A non-null vertex list beginning with the end marker stores the unassigned local flags. */
s32 fn_802A6184(NjModel* m) {
    u32* v;
    s16* p;
    u32* base;
    u32 hdr;
    u32 w;
    u32 flags;

    if ((_nj_control_3d_flag_ & 0x100) && m->r > 0.0f) {
        if (fn_80288C68(m)) {
            return -1;
        }
    }
    v = m->vlist;
    base = (u32*)lbl_80347EFC;
    if (v != 0) {
        while (((hdr = *v) & 0xff) != 0xff) { /* vertex chunk stream: type and word count */
            w = v[1]; /* vertex chunk stream: count and destination word offset */
            v += 2;
            lbl_80347EF4 += w >> 16;
            lbl_80300794.data = v;
            lbl_80300794.n = w >> 16;
            lbl_80300794.dst = base + (w & 0xffff);
            v += (s32)(hdr >> 16) - 1; /* vertex chunk stream: remaining payload words */
            flags = hdr & 0x7fff;
        }
        lbl_80347F88 = flags;
    }
    p = m->plist;
    if (p != 0) {
        fn_8029CA58();
        switch (lbl_80346A50) {
        case 1:
            lbl_80347E20 = 0;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            break;
        case 2:
            lbl_80347E20 = 1;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            break;
        case 3:
            lbl_80347E20 = 2;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            break;
        case 4:
            lbl_80347E20 = 3;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            lbl_80347E20 = 4;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            break;
        case 5:
            lbl_80347E20 = 3;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            break;
        case 6:
            lbl_80347E20 = 4;
            fn_802A6398(p, lbl_80347F88, lbl_80300794.data);
            break;
        }
    }
    return 1;
}

/* Keep fctiwz's integer result before the byte store, including invalid conversions.
 * The native compiler emits fctiwz for the signed cast; other hosts need its range semantics. */
static inline s32 nj05_fctiwz(f32 value) {
#if defined(__MWERKS__) && !defined(TARGET_PC)
    return (s32)value;
#else
    if (value != value || value < -2147483648.0f) {
        return (-2147483647 - 1);
    }
    if (value >= 2147483648.0f) {
        return 2147483647;
    }
    return (s32)value;
#endif
}

/* NON_MATCHING: fn_802A70B0 - Stock compiler schedules the saved 255.0f alpha copy and colour-conversion temporaries differently. */
/* ORIGINAL_BUG: fn_802A70B0 - When flags' low nibble is neither 1,2,3 nor 4, the unassigned material colour m is passed to GXSetChanMatColor. */
void fn_802A70B0(u32 flags, s32 unused, u8* amb, u8* spec, u8* mat) {
    GXColor c;
    GXColor m;
    f32 s;
    f32 al;
    f32 r, g, b;
    f32 ar, ag, ab;
    f32 k;

    switch (flags & 0xf) {
    case 1:
        m.a = mat[3];
        m.r = mat[0];
        m.g = mat[1];
        m.b = mat[2];
        break;
    case 2:
        m.a = mat[3];
        m.r = 0xff;
        m.g = 0xff;
        m.b = 0xff;
        break;
    case 3:
        return;
    case 4:
        return;
    }
    GXSetChanMatColor(GX_COLOR0A0, m);
    s = -lbl_80300794.f0c;
    r = 255.0f * lbl_80300794.f18[0] * s;
    if (r > 255.0f) r = 255.0f;
    g = 255.0f * lbl_80300794.f18[1] * s;
    if (g > 255.0f) g = 255.0f;
    b = 255.0f * lbl_80300794.f18[2] * s;
    al = 255.0f;
    if (b > 255.0f) b = 255.0f;
    c.r = nj05_fctiwz(r);
    c.g = nj05_fctiwz(g);
    c.b = nj05_fctiwz(b);
    c.a = 0xff;
    GXInitLightColor(&lbl_803465E0, c);
    switch (flags & 0xf000) {
    case 0x1000:
        r *= spec[0] * s;
        if (r > 255.0f) r = 255.0f;
        g *= spec[1] * s;
        if (g > 255.0f) g = 255.0f;
        b *= spec[2] * s;
        if (b > 255.0f) b = 255.0f;
        al *= spec[3] * s;
        if (al > 255.0f) al = 255.0f;
        c.r = nj05_fctiwz(r);
        c.g = nj05_fctiwz(g);
        c.b = nj05_fctiwz(b);
        c.a = nj05_fctiwz(al);
        GXInitLightColor(&lbl_803465A0, c);
        GXInitLightAttn(&lbl_803465A0, 0.0f, 0.0f, 1.0f, 50.0f, 0.0f, -49.0f);
        GXLoadLightObjImm(&lbl_803465A0, GX_LIGHT1);
        break;
    case 0x2000:
        GXInitLightColor(&lbl_803465A0, c);
        GXInitLightAttn(&lbl_803465A0, 0.0f, 0.0f, 1.0f, 50.0f, 0.0f, -49.0f);
        GXLoadLightObjImm(&lbl_803465A0, GX_LIGHT1);
        break;
    }
    switch (flags & 0xf00) {
    case 0x100:
        c.r = amb[0];
        c.g = amb[1];
        c.b = amb[2];
        c.a = amb[3];
        break;
    case 0x300:
        c.r = 0;
        c.g = 0;
        c.b = 0;
        c.a = 0xff;
        break;
    default:
        k = lbl_80300794.f10;
        ar = 255.0f * lbl_80300794.f18[0] * k;
        if (ar > 255.0f) ar = 255.0f;
        ag = 255.0f * lbl_80300794.f18[1] * k;
        if (ag > 255.0f) ag = 255.0f;
        ab = 255.0f * lbl_80300794.f18[2] * k;
        if (ab > 255.0f) ab = 255.0f;
        c.r = nj05_fctiwz(ar);
        c.g = nj05_fctiwz(ag);
        c.b = nj05_fctiwz(ab);
        c.a = 0xff;
        break;
    }
    GXSetChanAmbColor(GX_COLOR0A0, c);
    c.r = 0;
    c.g = 0;
    c.b = 0;
    c.a = 0xff;
    GXSetChanAmbColor(GX_COLOR1A1, c);
    GXLoadLightObjImm(&lbl_803465E0, GX_LIGHT0);
}
