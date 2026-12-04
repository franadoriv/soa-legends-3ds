extern u32 lbl_80347F80;

/* NON_MATCHING: fn_802A1160 - Stock compiler folds the vertex-buffer and environment-state pointer copies in the chunk walk. */
/* ORIGINAL_BUG: fn_802A1160 - A non-null vertex list beginning with the end marker stores the unassigned local flags. */
s32 fn_802A1160(NjModel* m) {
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
            lbl_80300760.n = w >> 16;
            lbl_80300760.data = v;
            lbl_80347EF4 += w >> 16;
            lbl_80300760.dst = base + (w & 0xffff);
            v += (s32)(hdr >> 16) - 1; /* vertex chunk stream: remaining payload words */
            flags = hdr & 0x7fff;
        }
        lbl_80347F80 = flags;
    }
    p = m->plist;
    if (p != 0) {
        fn_8029CA58();
        switch (lbl_80346A50) {
        case 1:
            lbl_80347E20 = 0;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            break;
        case 2:
            lbl_80347E20 = 1;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            break;
        case 3:
            lbl_80347E20 = 2;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            break;
        case 4:
            lbl_80347E20 = 3;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            lbl_80347E20 = 4;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            break;
        case 5:
            lbl_80347E20 = 3;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            break;
        case 6:
            lbl_80347E20 = 4;
            fn_802A1374(p, lbl_80347F80, lbl_80300760.data);
            break;
        }
    }
    return 0;
}
