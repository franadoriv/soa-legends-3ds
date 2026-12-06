/* Additional Ninja coverage. Declarations proposed for ninja_lib.h. */
extern GXColor lbl_80346A58;
extern GXColor lbl_80346A64;
extern GXColor lbl_80346A68;
extern GXColor lbl_80346A6C;
extern GXColor lbl_80347FDC;
extern u32 _nj_control_3d_flag_;
extern s32 lbl_80347FD8;
extern NJS_POINT3* lbl_80347FEC;
void fn_80296F28(void);
void fn_802AA2F0(NJS_POINT3COL* pc, s32 n, u32 attr);
void fn_802AB460(f32 r, f32 g, f32 b);
void fn_802AB8FC(void);
void fn_802ABB9C(void);
void fn_802AC5E8(s16* p, NJS_POINT3* vertices, s32 n);

/* A signed conversion is fctiwz under MWCC. Spell out its masked-invalid
 * saturation/NaN results for portable compilers before narrowing to u8/u16. */
static inline s32 nj07TruncateWord(f32 value) {
#ifdef __MWERKS__
    return (s32)value;
#else
    if (!(value >= -2147483648.0f)) return (-2147483647 - 1);
    if (value >= 2147483648.0f) return 2147483647;
    return (s32)value;
#endif
}

/* NON_MATCHING: fn_802AA2F0 - Stock MWCC coalesces the original's separate FIFO address copies and allocates the line-loop pointers differently. */
void fn_802AA2F0(NJS_POINT3COL* pc, s32 n, u32 attr) {
    NJS_POINT3* p = pc->p;
    u32* c = pc->col;
    NJS_POINT3* first;
    NJS_POINT3* second;
    u32* firstColor;
    u32* secondColor;
    NJS_TEX* t;
    s32 alpha = 0;
    s32 i;

    if (attr & 0x40) alpha = 1;
    fn_8029CB1C();
    GXSetLineWidth(7, GX_TO_ZERO);
    if (attr & 0x80000000) {
        t = pc->tex;
        fn_8029B248(0, alpha);
        if (attr & 2) {
            GXBegin(GX_LINESTRIP, GX_VTXFMT0, n);
            for (i = n; i > 0; --i) {
                PVTXT(p, c, t);
                ++p;
                ++c;
                ++t;
            }
        } else if (attr & 1) {
            first = p;
            firstColor = c;
            ++p;
            ++c;
            second = p;
            secondColor = c;
            GXBegin(GX_LINES, GX_VTXFMT0, ((u32)n - 1) * 4);
            /* The first endpoint and both UV entries stay fixed in this path. */
            for (i = (s32)((u32)n - 2); i > 0; --i) {
                PVTXT(first, firstColor, t);
                PVTXT(p, c, t + 1);
                PVTXT(p, c, t + 1);
                ++p;
                ++c;
                PVTXT(p, c, t + 1);
            }
            PVTXT(first, firstColor, t);
            PVTXT(p, c, t + 1);
            PVTXT(p, c, t + 1);
            PVTXT(second, secondColor, t + 1);
        } else {
            i = n >> 1;
            GXBegin(GX_LINES, GX_VTXFMT0, n);
            for (; i > 0; --i) {
                PVTXT(p, c, t);
                PVTXT(p + 1, c + 1, t + 1);
                p += 2;
                c += 2;
                t += 2;
            }
        }
    } else {
        fn_8029B248(4, alpha);
        if (attr & 2) {
            GXBegin(GX_LINESTRIP, GX_VTXFMT0, n);
            for (i = n; i > 0; --i) {
                PVTX(p, c);
                ++p;
                ++c;
            }
        } else if (attr & 1) {
            first = p;
            firstColor = c;
            ++p;
            ++c;
            second = p;
            secondColor = c;
            GXBegin(GX_LINES, GX_VTXFMT0, ((u32)n - 1) * 4);
            for (i = (s32)((u32)n - 2); i > 0; --i) {
                PVTX(first, firstColor);
                PVTX(p, c);
                PVTX(p, c);
                ++p;
                ++c;
                PVTX(p, c);
            }
            PVTX(first, firstColor);
            PVTX(p, c);
            PVTX(p, c);
            PVTX(second, secondColor);
        } else {
            i = n >> 1;
            GXBegin(GX_LINES, GX_VTXFMT0, n);
            for (; i > 0; --i) {
                PVTX(p, c);
                PVTX(p + 1, c + 1);
                p += 2;
                c += 2;
            }
        }
    }
}

#ifdef PORT_GUEST
/* The shadow of a round counted in the 3DS's stencil (fn_802AB608): the colour fn_802ABB9C and fn_802AB8FC
 * give where the count went below their threshold (the volumes entered more often than left), with their
 * blending, drawn where the stencil is past 0x80. The frame's red was never touched: nothing to put back. */
static void nj07StencilShadow(void) {
    GXColor c = lbl_80347FDC;
    f32 w;

    if (lbl_80346A5C) {
        c.r = 0xff - c.r;
        c.g = 0xff - c.g;
        c.b = 0xff - c.b;
    }
    if (port_nj_shadow(NJ_STENCIL_SHADOW)) {
        FlatColor(c);
        GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
        if (lbl_80346A5C) {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCCLR, GX_LO_CLEAR);
        } else {
            GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
        }
        GXSetCullMode(GX_CULL_NONE);
        GXBegin(GX_QUADS, GX_VTXFMT0, 4);
        P3(0.0f, 0.0f, 0.0f);
        P3(w = lbl_80345878[10], 0.0f, 0.0f);
        P3(w, lbl_80345878[11], 0.0f);
        P3(0.0f, lbl_80345878[11], 0.0f);
    }
    port_nj_shadow(NJ_STENCIL_OFF);
}
#endif

/* NON_MATCHING: fn_802AB460 - Color conversion scheduling and cached GX-state register allocation differ with stock MWCC. */
void fn_802AB460(f32 r, f32 g, f32 b) {
    lbl_80347FDC.a = 0xff;
    lbl_80347FDC.r = nj07TruncateWord(255.0f * r);
    lbl_80347FDC.g = nj07TruncateWord(255.0f * g);
    lbl_80347FDC.b = nj07TruncateWord(255.0f * b);
#ifdef PORT_GUEST
    if (port_nj_shadow_round()) {
        nj07StencilShadow();
        GXSetCopyClear(lbl_80347F00, 0xffffff);
        GXSetBlendMode(lbl_803457A8.blendType, lbl_803457A8.blendSrc,
                       lbl_803457A8.blendDst, lbl_803457A8.blendOp);
        GXSetZMode((u8)lbl_803457A8.h00, lbl_803457A8.h02, (u8)lbl_803457A8.h04);
        fn_80296F28();
        return;
    }
#endif
    GXSetTexCopySrc(0, 0, nj07TruncateWord(lbl_80345878[10]), nj07TruncateWord(lbl_80345878[11]));
    GXSetTexCopyDst(nj07TruncateWord(lbl_80345878[10]), nj07TruncateWord(lbl_80345878[11]), GX_CTF_R8, GX_FALSE);
    if (lbl_80347FE0 == 1) {
        GXCopyTex(lbl_80347FE4, GX_FALSE);
    } else {
        GXCopyTex(lbl_80347FE4, GX_TRUE);
    }
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ZERO, GX_LO_CLEAR);
    GXPixModeSync();
    GXTexModeSync();
    GXInvalidateTexAll();
    GXLoadTexObj(&lbl_803466D8, GX_TEXMAP3);
    if (lbl_80347FE0 == 1) {
        fn_802ABB9C();
    } else {
        fn_802AB8FC();
    }
    GXSetCopyClear(lbl_80347F00, 0xffffff);
    GXSetBlendMode(lbl_803457A8.blendType, lbl_803457A8.blendSrc,
                   lbl_803457A8.blendDst, lbl_803457A8.blendOp);
    GXSetZMode((u8)lbl_803457A8.h00, lbl_803457A8.h02, (u8)lbl_803457A8.h04);
    fn_80296F28();
}

/* Use the SDK's volatile write-gather union, as P3 in this unit does. */
#define NJ07_T2(u, v) (__GXWGFifo.f32 = (u), __GXWGFifo.f32 = (v))

static inline void nj07TexturedScreenQuad(void) {
    f32 extent;
    P3(0.0f, 0.0f, 0.0f);
    NJ07_T2(0.0f, 0.0f);
    P3(extent = lbl_80345878[10], 0.0f, 0.0f);
    NJ07_T2(1.0f, 0.0f);
    P3(extent, lbl_80345878[11], 0.0f);
    NJ07_T2(1.0f, 1.0f);
    P3(0.0f, extent = lbl_80345878[11], 0.0f);
    NJ07_T2(0.0f, 1.0f);
}

/* NON_MATCHING: fn_802AB8FC - Explicit green/blue byte copies recover the original color branch; screen-size loads and FIFO scheduling still differ with stock MWCC. */
void fn_802AB8FC(void) {
    GXColor c;

    fn_8029CB74();
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXLoadTexObj(&lbl_803466F8, GX_TEXMAP2);
    GXSetNumChans(0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetNumTevStages(2);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP3, GX_COLOR_NULL);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD0, GX_TEXMAP2, GX_COLOR_NULL);
    GXSetTevColor(GX_TEVREG0, lbl_80346A64);
    c = lbl_80347FDC;
    if (lbl_80346A5C) {
        c.r = 0xff - c.r;
        c.g = 0xff - c.g;
        c.b = 0xff - c.b;
    } else {
        c.g = (u8)c.g;
        c.b = (u8)c.b;
    }
    GXSetTevColor(GX_TEVREG1, c);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C0, GX_CC_TEXC, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_COMP_R8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    if (lbl_80346A5C) {
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_ZERO, GX_CC_CPREV, GX_CC_ZERO);
    } else {
        GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_TEXC, GX_CC_ZERO, GX_CC_ZERO, GX_CC_CPREV);
    }
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    nj07TexturedScreenQuad();
}

/* NON_MATCHING: fn_802ABB9C - The explicit non-inverted byte copies retain the color branch; screen-quad FIFO and color temporary scheduling still differ. */
void fn_802ABB9C(void) {
    GXColor c;
    f32 width;

    GXSetBlendMode(GX_BM_LOGIC, GX_BL_ONE, GX_BL_ONE, GX_LO_AND);
    FlatColor(lbl_80346A6C);
    GXSetCullMode(GX_CULL_NONE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    P3(0.0f, 0.0f, 0.0f);
    P3(width = lbl_80345878[10], 0.0f, 0.0f);
    P3(width, lbl_80345878[11], 0.0f);
    /* The fourth y coordinate is the width in this first, untextured pass. */
    P3(0.0f, width, 0.0f);
    fn_8029CB74();
    GXLoadTexObj(&lbl_803466F8, GX_TEXMAP2);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanCtrl(GX_COLOR1A1, GX_FALSE, GX_SRC_REG, GX_SRC_REG, 0, GX_DF_CLAMP, GX_AF_NONE);
    GXSetChanAmbColor(GX_COLOR0A0, lbl_80346A68);
    GXSetChanMatColor(GX_COLOR0A0, lbl_80346A68);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP2, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_RASC, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevSwapModeTable(GX_TEV_SWAP0, GX_CH_RED, GX_CH_GREEN, GX_CH_BLUE, GX_CH_ALPHA);
    GXSetTevSwapMode(GX_TEVSTAGE0, GX_TEV_SWAP0, GX_TEV_SWAP0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_LOGIC, GX_BL_ONE, GX_BL_ONE, GX_LO_OR);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetCullMode(GX_CULL_NONE);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    nj07TexturedScreenQuad();
    GXSetNumChans(1);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP3, GX_COLOR0A0);
    GXSetTevColor(GX_TEVREG0, lbl_80346A64);
    c = lbl_80347FDC;
    if (lbl_80346A5C) {
        c.r = 0xff - c.r;
        c.g = 0xff - c.g;
        c.b = 0xff - c.b;
    } else {
        c.g = (u8)c.g;
        c.b = (u8)c.b;
    }
    GXSetTevColor(GX_TEVREG1, c);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_C0, GX_CC_TEXC, GX_CC_C1, GX_CC_ZERO);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_COMP_R8_GT, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    if (lbl_80346A5C) {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ZERO, GX_BL_INVSRCCLR, GX_LO_CLEAR);
    } else {
        GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    }
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    nj07TexturedScreenQuad();
}

/* NON_MATCHING: fn_802AC31C - Typed chunk walking retains the two rendering passes but stock MWCC assigns their cursors and sizes to different registers. */
/* ORIGINAL_BUG: fn_802AC31C - A non-null vertex list beginning with 0xff stores the unassigned local type into lbl_80347FD8. */
s32 fn_802AC31C(NjModel* m) {
    u32* v;
    s16* p;
    NJS_POINT3* vertices;
    s32 type;
    s32 vertexType;
    s16 header;
    s16 kind;
    s16 count;
    u16 size;

    lbl_80346A58.r = 0x33;
    lbl_80346A58.g = 0;
    lbl_80346A58.b = 0;
    lbl_80346A58.a = 0xff;
    if ((_nj_control_3d_flag_ & 0x100) && m->r > 0.0f && fn_80288C68(m)) return -1;
    if (m->vlist != 0) {
        v = m->vlist;
        while ((v[0] & 0xff) != 0xff) {
            u32 h = v[0]; /* vertex chunk header: type, flags, word length */
            u32 n = v[1] >> 16; /* vertex count */
            lbl_80347EF4 += n;
            type = h & 0x7fff;
            lbl_80347EF8 += n;
            v += 2;
            if ((h & 0xff) == 0x22) lbl_80347FEC = (NJS_POINT3*)v;
            v += (h >> 16) - 1;
        }
        lbl_80347FD8 = type;
    }
    GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    GXSetCullMode(GX_CULL_FRONT);
    p = m->plist;
    if (p != 0) {
        fn_8029CA58();
        vertices = lbl_80347FEC;
        vertexType = lbl_80347FD8;
        while ((header = p[0]) != 0xff) { /* polygon chunk header */
            kind = header & 0xff;
            if (kind < 0x10) {
                p += 2;
            } else if (kind < 0x38) {
                s16 len = p[1]; /* signed payload length */
                p += 2;
                p += len;
            } else {
                count = p[2]; /* signed triangle count and flags */
                size = *(u16*)(p + 1); /* unsigned chunk size */
                p += 3;
                fn_802A8F40(1);
                if (kind == 0x38) {
                    GXSetNumTexGens(0);
                    fn_8029DA24(kind, vertexType, 0);
                    fn_8029A41C(0);
                    GXSetChanMatColor(GX_COLOR0A0, lbl_80346A58);
                    fn_802AC5E8(p, vertices, count);
                }
                p += size - 1;
            }
        }
    }
    GXSetBlendMode(GX_BM_BLEND, GX_BL_ONE, GX_BL_ONE, GX_LO_CLEAR);
    GXSetCullMode(GX_CULL_BACK);
    p = m->plist;
    if (p != 0) {
        fn_8029CA58();
        vertices = lbl_80347FEC;
        vertexType = lbl_80347FD8;
        while ((header = p[0]) != 0xff) { /* polygon chunk header */
            kind = header & 0xff;
            if (kind < 0x10) {
                p += 2;
            } else if (kind < 0x38) {
                s16 len = p[1]; /* signed payload length */
                p += 2;
                p += len;
            } else {
                count = p[2]; /* signed triangle count and flags */
                size = *(u16*)(p + 1); /* unsigned chunk size */
                p += 3;
                fn_802A8F40(1);
                if (kind == 0x38) {
                    GXSetNumTexGens(0);
                    fn_8029DA24(kind, vertexType, 0);
                    fn_8029A41C(0);
                    GXSetChanMatColor(GX_COLOR0A0, lbl_80346A58);
                    fn_802AC5E8(p, vertices, count);
                }
                p += size - 1;
            }
        }
    }
    GXSetCullMode(GX_CULL_NONE);
    return 0;
}

/* NON_MATCHING: fn_802AC5E8 - The original duplicates the masked count multiplication and uses two FIFO base registers; stock MWCC shares them. */
void fn_802AC5E8(s16* p, NJS_POINT3* vertices, s32 n) {
    u32 count;
    u32 vertexCount;

    fn_8029AF68(GX_INDEX16);
    GXSetArray(GX_VA_POS, vertices, sizeof(NJS_POINT3));
    count = (u32)n & 0x3fff;
    vertexCount = count * 3;
    GXBegin(GX_TRIANGLES, GX_VTXFMT0, vertexCount);
    /* Preserve the do-while, including unsigned counter wrap for count == 0. */
    do {
        GXPosition1x16(p[0]); /* triangle index 0 */
        GXPosition1x16(p[1]); /* triangle index 1 */
        GXPosition1x16(p[2]); /* triangle index 2 */
        p += 3;
    } while (--count != 0);
    lbl_80347EF0 += vertexCount;
}

#undef NJ07_T2
