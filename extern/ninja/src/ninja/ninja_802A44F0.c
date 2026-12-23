/* Sega Ninja library, 0x802A44F0-0x802A4C20. Strip drawer file ending with fn_802A49F4, the owner
 * of the lone 65.0f at 0x8034D3A0. */

#include "ninja_lib.h"

/* Strip drawer files keep a single-use vertex load in source order where the rest of Ninja lets IRO
 * expression propagation forward it and drop the assignment (docs/ninja.md, "Strip drawer files").
 * `opt_propagation off` fits equally well. */
#pragma opt_dead_assignments off

#ifdef PORT_GUEST
/* fn_802A49F4's strips in host code (port/host/ninja_fast.c, SOAL_NINJA_STRIPS). */
extern int port_ninja_strips(void);
extern s16* port_ninja_strip(u32 format, u32 count, s16* p, NjPosNrm* v, u32 skip);
extern s16* port_ninja_strip_set(u32 format, u32 strips, s16* p, NjPosNrm* v, u32 skip, s32 flip);
extern u32 port_ninja_strip_result(void);
/* A model's strip chunk from its mesh (port/host/ninja_native.c); the slots a strip chunk drawn the faithful
 * way reads, made first when a model drawn natively skipped them. */
extern s32 port_nm_active(void);
extern s16* port_nm_strips(u32 format, u32 strips, s16* p, u32 skip, s32 flip);
extern u32 port_nm_strip_result(void);
extern void port_nm_make(s16* p, u32 strips, u32 skip);
/* Measuring aids (ninja_native.c, SOAL_NJ_PROBE). */
extern s32 port_nj_probe(void);
extern s32 port_gx_native_ready(void);
extern void __GXBeginState(void);
/* The strip vertex format memo (ninja_native.c, SOAL_NJ_VERTEX_MEMO): fn_802A49F4's vertex descriptor and format
 * not set again when they are set already. */
extern s32 port_nj_vertex_same(u32 fmt);
extern void port_nj_vertex_set(u32 fmt);
/* Models of one material drawn as one (port/host/ninja_fast.c, SOAL_NINJA_JOIN). */
extern s32 port_nj_join_first(s32 culls);
extern u32 port_nj_join_pending(s32 end);
extern s16* port_nj_join_strips(u32 model);
extern NjPosNrm* port_nj_join_slots(u32 model);
extern u32 port_nj_join_count(u32 model);
extern u32 port_nj_join_coarse(void);
extern u32 port_nj_join_draw(u32 format, s32 flip);
extern void port_nj_join_empty(void);
#define NJ_VERTEX_SAME(fmt) port_nj_vertex_same(fmt)
#define NJ_VERTEX_SET(fmt) port_nj_vertex_set(fmt)
#else
#define NJ_VERTEX_SAME(fmt) 0
#define NJ_VERTEX_SET(fmt)
#endif

void fn_802A44F0(s16* p, NjColVtx* v, u32 hdr, s32 side) {
    s32 len;
    s32 total;
    u32 cull = -1;
    s32 nuv;
    u32 mode;
    NjColVtx* q;
    f32 x, y, z;
    u32 c;

    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_NRM, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX1, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
    GXSetVtxAttrFmt(GX_VTXFMT4, GX_VA_TEX1, GX_TEX_ST, GX_S16, 8);
    total = 0;
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    do {
        len = *p++;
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
            q = &v[*p++];
            p += nuv + 2;
            x = q->x;
            y = q->y;
            z = q->z;
            c = q->col;
            GXPosition3f32(x, y, z);
            GXNormal3f32(x, y, z);
            GXTexCoord2s16((c >> 8) & 0xff, (c >> 16) & 0xff);
            GXTexCoord2s16(c >> 24, c & 0xff);
        } while (--len);
    } while (--hdr);
    lbl_80347EF0 += total;
}

void fn_802A46EC(s16* p, NjColVtx* v, u32 hdr, s32 side) {
    s32 len;
    s32 total;
    u32 cull = -1;
    s32 nuv;
    u32 mode;
    NjColVtx* q;
    f32 x, y, z;
    u32 c;

    fn_8029AFF0(1, 1, 1);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    total = 0;
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    do {
        len = *p++;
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
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, len);
        do {
            q = &v[*p++];
            p += nuv + 2;
            x = q->x;
            y = q->y;
            z = q->z;
            c = q->col;
            GXPosition3f32(x, y, z);
            GXNormal3f32(x, y, z);
            GXColor1u32(c);
        } while (--len);
    } while (--hdr);
    lbl_80347EF0 += total;
}

void fn_802A4884(s16* p, NJS_POINT3* v, u32 hdr, s32 side) {
    s32 len;
    s32 total;
    u32 cull = -1;
    s32 nuv;
    u32 mode;
    NJS_POINT3* q;
    f32 x, y, z;
    fn_8029B058(1, 1);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
    total = 0;
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    do {
        len = *p++;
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
        GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, len);
        do {
            q = &v[*p++];
            p += nuv + 2;
            x = q->x;
            y = q->y;
            z = q->z;
            GXPosition3f32(x, y, z);
            GXNormal3f32(x, y, z);
        } while (--len);
    } while (--hdr);
    lbl_80347EF0 += total;
}

/* fn_802A49F4's vertex descriptor and format: position and normal as they are, the coordinate by index. */
static inline void StripFormat(GXVtxFmt fmt) {
    if (!NJ_VERTEX_SAME(fmt)) {
        fn_8029B1E0(GX_DIRECT, GX_DIRECT, GX_INDEX16);
        if (fmt == GX_VTXFMT2) {
            GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT2, GX_VA_TEX0, GX_TEX_ST, GX_S16, 8);
        } else {
            GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_NRM, GX_NRM_XYZ, GX_F32, 0);
            GXSetVtxAttrFmt(GX_VTXFMT3, GX_VA_TEX0, GX_TEX_ST, GX_S16, 10);
        }
        NJ_VERTEX_SET(fmt);
    }
}

#ifdef PORT_GUEST
/* The culling of a chunk's strips lets them be one draw: the same for both signs of length, or each a face's. */
static inline s32 JoinCulls(s32 side) {
    u32 front = lbl_803008C0[side][lbl_80347E20], back = lbl_80300898[side][lbl_80347E20];
    return front == back || ((front ^ back) == 3 && front != 0 && back != 0);
}
#endif

void fn_802A49F4(s16* p, NjPosNrm* v, s32 hdr, s32 side, f32 scale) {
    u32 mode;
    s32 nuv;
    s32 len;
    s32 total;
    GXVtxFmt fmt;
    u32 cull = -1;
    NjPosNrm* q;
    u16 i;
    f32 x, y, z;
    f32 nx, ny, nz;

#ifdef PORT_GUEST
    if (port_nj_probe() == 12 && !port_gx_native_ready()) return;
#endif
    fmt = scale == 65.0f ? GX_VTXFMT2 : GX_VTXFMT3;
#ifdef PORT_GUEST
    if (port_nj_join_first(port_ninja_strips() && JoinCulls(side))) return; /* kept, to be drawn with others */
#endif
    StripFormat(fmt);
    nuv = (hdr >> 14) & 3;
    hdr &= 0x3fff;
    total = 0;
#ifdef PORT_GUEST
    /* The whole set as one strip (port/host/ninja_fast.c): the culling of the strips of positive length,
     * the others turned round, then the culling the last strip left. */
    if (port_ninja_strips()) {
        u32 front = lbl_803008C0[side][lbl_80347E20], back = lbl_80300898[side][lbl_80347E20];
        s32 flip = front != back;
        u32 drawn;
        s16* end;
        if (!flip || ((front ^ back) == 3 && front != 0 && back != 0)) {
            GXSetCullMode(front);
            if (port_nj_probe() == 13 && port_gx_native_ready()) {
                __GXBeginState();
                return;
            }
            end = NULL;
            if (port_nm_active()) {
                end = port_nm_strips(fmt, hdr, p, nuv, flip);
                if (end) drawn = port_nm_strip_result();
            }
            if (!end) {
                port_nm_make(p, hdr, nuv);
                end = port_ninja_strip_set(fmt, hdr, p, v, nuv, flip);
                if (end) drawn = port_ninja_strip_result();
            }
            if (end) {
                if ((drawn >> 31) && flip) GXSetCullMode(back);
                lbl_80347EF0 += drawn & 0x7FFFFFFF;
                return;
            }
            cull = front;
        }
    }
    port_nm_make(p, hdr, nuv);
#endif
    do {
        len = *p++;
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
#ifdef PORT_GUEST
        if (port_ninja_strips()) { /* the same GXSetArray, GXBegin and vertices */
            p = port_ninja_strip(fmt, len, p, v, nuv);
            continue;
        }
#endif
        GXSetArray(GX_VA_TEX0, p + 1, 6);
        GXBegin(GX_TRIANGLESTRIP, fmt, len);
        i = 0;
        do {
            q = &v[*p++];
            p += nuv + 2;
            x = q->pos.x;
            y = q->pos.y;
            z = q->pos.z;
            nx = q->nrm.x;
            ny = q->nrm.y;
            nz = q->nrm.z;
            GXPosition3f32(x, y, z);
            GXNormal3f32(nx, ny, nz);
            GXTexCoord1x16(i);
            i++;
        } while (--len);
    } while (--hdr);
    lbl_80347EF0 += total;
}

#ifdef PORT_GUEST
/* The models port_nj_join kept, drawn with the state the first of them set (fn_80287C14, side 0): one draw, or one by
 * one when the draw cannot go straight to the drawing thread. */
void port_nj_join_flush(s32 end) {
    u32 count = port_nj_join_pending(end);
    u32 front, back, drawn, i;

    if (!count) return;
    front = lbl_803008C0[0][lbl_80347E20];
    back = lbl_80300898[0][lbl_80347E20];
    fn_8029C8A0();
    StripFormat(GX_VTXFMT3);
    GXSetCullMode(front);
    drawn = port_nj_join_draw(GX_VTXFMT3, front != back);
    if (drawn) {
        if ((drawn >> 31) && front != back) GXSetCullMode(back);
        lbl_80347EF0 += drawn & 0x7FFFFFFF;
    } else {
        for (i = 0; i < count; i++) {
            fn_802A49F4(port_nj_join_strips(i), port_nj_join_slots(i), port_nj_join_count(i), 0,
                        port_nj_join_coarse() ? 65.0f : 66.0f);
        }
    }
    port_nj_join_empty();
}
#endif
