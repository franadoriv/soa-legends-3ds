/* NON_MATCHING: fn_8029F0F8 - Stock compiler allocates the FIFO address copies and strip-loop registers differently. */
void fn_8029F0F8(s16* p, u32* data, s32 hdr, s32 side) {
    s32 nuv;
    u32 mode;
    NjColVtx* vertices;
    s32 len;
    s16 idx;
    u32 c;
    u32 total;
    u32 cull = -1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
    GXSetArray(GX_VA_POS, data, 0x10);
    vertices = (NjColVtx*)data;
    do {
        len = *p++; /* strip stream: signed vertex count and winding */
        if (len < 0) {
            len = -len;
            mode = lbl_80300898[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        } else {
            mode = lbl_803008C0[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        }
        total += len;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT4, len);
        do {
            idx = *p++; /* strip stream: signed vertex index */
            p += nuv; /* strip stream: UV words and per-vertex data */
            GXPosition1x16(idx);
            c = vertices[idx].col;
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while ((len = (s32)((u32)len - 1)) != 0);
    } while ((hdr = (s32)((u32)hdr - 1)) != 0);
    lbl_80347EF0 += total;
}

/* NON_MATCHING: fn_8029F680 - Stock compiler allocates the FIFO address copies and strip-loop registers differently. */
void fn_8029F680(s16* p, u32* data, s32 hdr, s32 side) {
    s32 nuv;
    u32 mode;
    NjPosNrmCol* vertices;
    s32 len;
    s16 idx;
    u32 c;
    u32 total;
    u32 cull = -1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
    GXSetArray(GX_VA_POS, data, 0x1c);
    GXSetArray(GX_VA_NRM, &((NjPosNrmCol*)data)->nrm, 0x1c);
    vertices = (NjPosNrmCol*)data;
    do {
        len = *p++; /* strip stream: signed vertex count and winding */
        if (len < 0) {
            len = -len;
            mode = lbl_80300898[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        } else {
            mode = lbl_803008C0[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        }
        total += len;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT4, len);
        do {
            idx = *p++; /* strip stream: signed vertex index */
            p += nuv; /* strip stream: UV words and per-vertex data */
            GXPosition1x16(idx);
            GXNormal1x16(idx);
            c = vertices[idx].col;
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while ((len = (s32)((u32)len - 1)) != 0);
    } while ((hdr = (s32)((u32)hdr - 1)) != 0);
    lbl_80347EF0 += total;
}

/* NON_MATCHING: fn_8029FE0C - Stock compiler allocates the FIFO address copies and strip-loop registers differently. */
void fn_8029FE0C(s16* p, u32* data, s32 hdr, s32 side) {
    s32 nuv;
    u32 mode;
    NjColVtx* vertices;
    s32 len;
    s16 idx;
    u32 c;
    u32 total;
    u32 cull = -1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
    GXSetArray(GX_VA_POS, data, 0x10);
    GXSetArray(GX_VA_NRM, data, 0x10);
    vertices = (NjColVtx*)data;
    do {
        len = *p++; /* strip stream: signed vertex count and winding */
        if (len < 0) {
            len = -len;
            mode = lbl_80300898[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        } else {
            mode = lbl_803008C0[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        }
        total += len;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT4, len);
        do {
            idx = *p++; /* strip stream: signed vertex index */
            p += nuv + 2; /* strip stream: UV words and per-vertex data */
            GXPosition1x16(idx);
            GXNormal1x16(idx);
            c = vertices[idx].col;
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while ((len = (s32)((u32)len - 1)) != 0);
    } while ((hdr = (s32)((u32)hdr - 1)) != 0);
    lbl_80347EF0 += total;
}

/* NON_MATCHING: fn_802A02E8 - Stock compiler allocates the FIFO address copies and strip-loop registers differently. */
void fn_802A02E8(s16* p, u32* data, s32 hdr, s32 side) {
    s32 nuv;
    u32 mode;
    NjPosNrmCol* vertices;
    s32 len;
    s16 idx;
    u32 c;
    u32 total;
    u32 cull = -1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
    GXSetArray(GX_VA_POS, data, 0x1c);
    GXSetArray(GX_VA_NRM, &((NjPosNrmCol*)data)->nrm, 0x1c);
    vertices = (NjPosNrmCol*)data;
    do {
        len = *p++; /* strip stream: signed vertex count and winding */
        if (len < 0) {
            len = -len;
            mode = lbl_80300898[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        } else {
            mode = lbl_803008C0[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        }
        total += len;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT4, len);
        do {
            idx = *p++; /* strip stream: signed vertex index */
            p += nuv + 2; /* strip stream: UV words and per-vertex data */
            GXPosition1x16(idx);
            GXNormal1x16(idx);
            c = vertices[idx].col;
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while ((len = (s32)((u32)len - 1)) != 0);
    } while ((hdr = (s32)((u32)hdr - 1)) != 0);
    lbl_80347EF0 += total;
}

/* NON_MATCHING: fn_802A07C0 - Stock compiler allocates the FIFO address copies and strip-loop registers differently. */
void fn_802A07C0(s16* p, u32* data, s32 hdr, s32 side) {
    s32 nuv;
    u32 mode;
    NjColVtx* vertices;
    s32 len;
    s16 idx;
    u32 c;
    u32 total;
    u32 cull = -1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
    GXSetArray(GX_VA_POS, data, 0x10);
    GXSetArray(GX_VA_NRM, data, 0x10);
    vertices = (NjColVtx*)data;
    do {
        len = *p++; /* strip stream: signed vertex count and winding */
        if (len < 0) {
            len = -len;
            mode = lbl_80300898[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        } else {
            mode = lbl_803008C0[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        }
        total += len;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT4, len);
        do {
            idx = *p++; /* strip stream: signed vertex index */
            p += nuv; /* strip stream: UV words and per-vertex data */
            GXPosition1x16(idx);
            GXNormal1x16(idx);
            c = vertices[idx].col;
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while ((len = (s32)((u32)len - 1)) != 0);
    } while ((hdr = (s32)((u32)hdr - 1)) != 0);
    lbl_80347EF0 += total;
}

/* NON_MATCHING: fn_802A0DE8 - Stock compiler allocates the FIFO address copies and strip-loop registers differently. */
void fn_802A0DE8(s16* p, u32* data, s32 hdr, s32 side) {
    s32 nuv;
    u32 mode;
    NjPosNrmCol* vertices;
    s32 len;
    s16 idx;
    u32 c;
    u32 total;
    u32 cull = -1;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_INDEX16);
    GXSetVtxDesc(GX_VA_NRM, GX_INDEX16);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
    GXSetArray(GX_VA_POS, data, 0x1c);
    GXSetArray(GX_VA_NRM, &((NjPosNrmCol*)data)->nrm, 0x1c);
    vertices = (NjPosNrmCol*)data;
    do {
        len = *p++; /* strip stream: signed vertex count and winding */
        if (len < 0) {
            len = -len;
            mode = lbl_80300898[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        } else {
            mode = lbl_803008C0[side][lbl_80347E20];
            if (cull != mode) {
                cull = mode;
                GXSetCullMode(mode);
            }
        }
        total += len;
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT4, len);
        do {
            idx = *p++; /* strip stream: signed vertex index */
            p += nuv; /* strip stream: UV words and per-vertex data */
            GXPosition1x16(idx);
            GXNormal1x16(idx);
            c = vertices[idx].col;
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while ((len = (s32)((u32)len - 1)) != 0);
    } while ((hdr = (s32)((u32)hdr - 1)) != 0);
    lbl_80347EF0 += total;
}
