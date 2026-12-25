/* Ninja's material and blend setups as register writes (docs/native-models.md, "Plan of 2026-12-06"): what
 * fn_80287610's strip material (the texture coordinate generation, fn_8029D8B0, fn_8029AA14 or fn_80299BD8,
 * fn_802A7D74) and set_blend leave in the GX registers, computed here from the same inputs as a list of writes
 * (port_gx_state.h), each register's bits made as the GX library's setter makes them. Nothing draws with them yet.
 *
 * SOAL_NJ_STATE_CHECK=1 compares them with what the faithful calls wrote, at every strip material and blend chunk
 * (the material memo skips materials: SOAL_NJ_MATERIAL_MEMO=0 checks them all): the GX library's shadow and the
 * registers are kept before the calls; after them the writes are merged into the kept shadow as port_gx_apply would,
 * and the result compared with the shadow and the registers the calls left. A register the writes set to another
 * value, or one the calls changed and the writes leave alone, is a difference; genMode and the coordinate scales are
 * compared in the shadow only (the faithful calls write them at the next GXBegin). Logged: the first differences in
 * full, then counts by register. */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "port_gx_state.h"
#include "ninja_native.h"

/* Ninja's globals: the loaded program's data, big-endian. */
extern uint8_t lbl_803457A8[]; /* render state (NjGxState): blend type 0x22, blend op 0x28, mode 0x2A */
extern uint8_t lbl_80344DE0[]; /* the first renderer's light table (NjLightTbl): channels 0x30C, ambient 0x33C */
extern uint8_t lbl_80346A38[], lbl_80347F54[], lbl_80347F58[], lbl_80346A3C[], lbl_80347F5C[], lbl_80347F50[];
extern uint8_t lbl_80346A44[], lbl_80347F5D[], lbl_80347F60[], lbl_80346A48[], lbl_80347F64[], lbl_80346A40[];
extern uint8_t _nj_control_3d_flag_[], lbl_80347EE0[];
extern uint8_t lbl_80346A20[], lbl_80346A24[], lbl_80346A28[], lbl_80346A2C[], lbl_80347F3C[]; /* palettes */

static const uint8_t *guest(uint32_t address)
{
    return (const uint8_t *)(uintptr_t)address;
}

/* SET_REG_FIELD (the value not masked) and __SET_REG_FIELD (masked, rlwimi) of GXPriv.h. */
#define FIELD(reg, size, shift, val) \
    ((reg) = ((uint32_t)(reg) & ~(((1u << (size)) - 1) << (shift))) | ((uint32_t)(val) << (shift)))
#define MASKED(reg, size, shift, val) \
    ((reg) = ((uint32_t)(reg) & ~(((1u << (size)) - 1) << (shift))) | (((uint32_t)(val) & ((1u << (size)) - 1)) << (shift)))

static PortGxWrite *put(PortGxWrite *w, unsigned kind, unsigned reg, uint32_t value, uint32_t mask)
{
    w->kind = (unsigned char)kind;
    w->unused = 0;
    w->reg = (unsigned short)reg;
    w->value = value;
    w->mask = mask;
    return w + 1;
}

/* GXSetChanCtrl's register. */
static uint32_t chan_ctrl(unsigned enable, unsigned amb_src, unsigned mat_src, uint32_t light_mask, uint32_t diff_fn,
                          uint32_t attn_fn)
{
    uint32_t reg = 0;
    FIELD(reg, 1, 1, enable & 0xFF);
    FIELD(reg, 1, 0, mat_src);
    FIELD(reg, 1, 6, amb_src);
    FIELD(reg, 2, 7, attn_fn == 0 ? 0 : diff_fn);
    FIELD(reg, 1, 9, attn_fn != 2);
    FIELD(reg, 1, 10, attn_fn != 0);
    FIELD(reg, 4, 2, light_mask & 0xF);
    FIELD(reg, 4, 11, (light_mask >> 4) & 0xF);
    return reg;
}

/* GXSetTevColorOp's and GXSetTevAlphaOp's fields (bits 16 to 23). */
static uint32_t tev_op(uint32_t reg, unsigned op, unsigned bias, unsigned scale, unsigned clamp, unsigned out)
{
    MASKED(reg, 1, 18, op & 1);
    if (op <= 1) {
        MASKED(reg, 2, 20, scale);
        MASKED(reg, 2, 16, bias);
    } else {
        MASKED(reg, 2, 20, (op >> 1) & 3);
        MASKED(reg, 2, 16, 3);
    }
    MASKED(reg, 1, 19, clamp & 0xFF);
    MASKED(reg, 2, 22, out);
    return reg;
}

/* A stage's colour combiner (GXSetTevColorIn and GXSetTevColorOp: every field) and alpha combiner (GXSetTevAlphaIn
 * and GXSetTevAlphaOp: all but the swap fields). */
static PortGxWrite *tev_color(PortGxWrite *w, unsigned stage, unsigned a, unsigned b, unsigned c, unsigned d,
                              unsigned op, unsigned bias, unsigned scale, unsigned clamp, unsigned out)
{
    uint32_t reg = 0;
    MASKED(reg, 4, 12, a);
    MASKED(reg, 4, 8, b);
    MASKED(reg, 4, 4, c);
    MASKED(reg, 4, 0, d);
    return put(w, PORT_GX_TEVC, stage, tev_op(reg, op, bias, scale, clamp, out), 0xFFFFFF);
}

static PortGxWrite *tev_alpha(PortGxWrite *w, unsigned stage, unsigned a, unsigned b, unsigned c, unsigned d,
                              unsigned op, unsigned bias, unsigned scale, unsigned clamp, unsigned out)
{
    uint32_t reg = 0;
    MASKED(reg, 3, 13, a);
    MASKED(reg, 3, 10, b);
    MASKED(reg, 3, 7, c);
    MASKED(reg, 3, 4, d);
    return put(w, PORT_GX_TEVA, stage, tev_op(reg, op, bias, scale, clamp, out), 0xFFFFF0);
}

/* GXSetTevOrder of `count` stages from stage 0 (coordinates, maps, colours of each): the order registers' halves,
 * one write a register, and each stage's map and whether it reads a coordinate. */
static PortGxWrite *tev_orders(PortGxWrite *w, unsigned count, const unsigned *coord, const unsigned *map,
                               const unsigned *color)
{
    static const unsigned c2r[] = {0, 1, 0, 1, 0, 1, 7, 5, 6};
    uint32_t value = 0, mask = 0, half;
    unsigned i, tmap, tcoord;

    for (i = 0; i < count; i++) {
        tmap = map[i] & ~0x100u;
        tmap = tmap >= 8 ? 0 : tmap;
        tcoord = coord[i] >= 8 ? 0 : coord[i];
        half = tmap | tcoord << 3 | (unsigned)(map[i] != 0xFF && !(map[i] & 0x100)) << 6 |
               (color[i] == 0xFF ? 7 : c2r[color[i]]) << 7;
        value |= half << (i & 1 ? 12 : 0);
        mask |= 0x3FFu << (i & 1 ? 12 : 0);
        w = put(w, PORT_GX_STAGE, i, map[i], coord[i] < 8);
        if ((i & 1) || i + 1 == count) {
            w = put(w, PORT_GX_TREF, i / 2, value, mask);
            value = mask = 0;
        }
    }
    return w;
}

/* GXSetZCompLoc and GXSetAlphaCompare from Ninja's two sets of settings: with alpha (fn_8029CE6C sets them) or
 * without (fn_8029CEA4). */
static PortGxWrite *alpha_compare(PortGxWrite *w, int alpha)
{
    uint32_t reg = 0xF3000000u, comp0, op, comp1, ref0, ref1, before_tex;

    if (alpha) {
        comp0 = be32(lbl_80346A38), ref0 = lbl_80347F54[0], op = be32(lbl_80347F58), comp1 = be32(lbl_80346A3C);
        ref1 = lbl_80347F5C[0], before_tex = be32(lbl_80347F50) & 0xFF;
    } else {
        comp0 = be32(lbl_80346A44), ref0 = lbl_80347F5D[0], op = be32(lbl_80347F60), comp1 = be32(lbl_80346A48);
        ref1 = lbl_80347F64[0], before_tex = be32(lbl_80346A40) & 0xFF;
    }
    w = put(w, PORT_GX_PECTRL, 0, before_tex << 6, 0x40);
    FIELD(reg, 8, 0, ref0);
    FIELD(reg, 8, 8, ref1);
    FIELD(reg, 3, 16, comp0);
    FIELD(reg, 3, 19, comp1);
    FIELD(reg, 2, 22, op);
    return put(w, PORT_GX_BP, reg >> 24, reg & 0xFFFFFF, 0);
}

/* fn_80287610's material of a strip chunk (kinds 0x41 and 0x42 of a model of type 0x29): `tex` and `alpha` from the
 * chunk's flags, `ambient` its flag 4 (the ambient colour black), `colors` the chunk's ambient colour (red, green,
 * blue in bits 24 to 31, 16 to 23, 8 to 15) and diffuse alpha (bits 0 to 7). The lights fn_802A7D74 loads when the
 * light table changed are not part of it. */
unsigned port_nj_material_writes(PortGxWrite *start, int tex, int alpha, int ambient, uint32_t colors)
{
    static const unsigned tex_coord[] = {0}, tex_map[] = {0}, tex_color[] = {4};
    static const unsigned flat_coord[] = {0, 0xFF, 0xFF, 0xFF, 0xFF}, flat_map[] = {0, 0xFF, 0xFF, 0xFF, 0xFF},
                          flat_color[] = {4, 4, 4, 0xFF, 0xFF};
    const uint8_t *table = lbl_80344DE0;
    PortGxWrite *w = start;
    unsigned stages = tex ? 1 : 5, i;
    uint32_t r, g, b;

    if (be16(lbl_803457A8 + 0x2A) == 1) alpha = 0;
    /* GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, GX_FALSE, 0x7D), GXSetNumTexGens(1) */
    w = put(w, PORT_GX_XF, 0x40, 5 << 7, 0);
    w = put(w, PORT_GX_XF, 0x50, 0x7D - 64, 0);
    w = put(w, PORT_GX_MATIDXA, 0, 0x3Cu << 6, 0x3Fu << 6);
    w = put(w, PORT_GX_XF, 0x3F, 1, 0);
    /* fn_8029D8B0: one channel; colour 0 and alpha 0 from the light table, colour 1 and alpha 1 off */
    w = put(w, PORT_GX_XF, 0x09, 1, 0);
    w = put(w, PORT_GX_XF, 0x0E, chan_ctrl(1, 0, 0, be32(table + 0x30C), be32(table + 0x310), be32(table + 0x314)), 0);
    w = put(w, PORT_GX_XF, 0x10, chan_ctrl(0, 0, 0, be32(table + 0x318), be32(table + 0x31C), be32(table + 0x320)), 0);
    w = put(w, PORT_GX_XF, 0x0F, chan_ctrl(0, 0, 0, 0, 0, 2), 0);
    w = put(w, PORT_GX_XF, 0x11, chan_ctrl(0, 0, 0, 0, 0, 2), 0);
    /* the counts: texture coordinates 1, channels 1, stages */
    w = put(w, PORT_GX_GENMODE, 0, 1 | 1 << 4 | (stages - 1) << 10, 0xF | 7 << 4 | 0xF << 10);
    if (tex) {
        /* fn_8029AA14: texture colour times the channel's, doubled; the alpha the texture's times the channel's, or
         * the stage's constant */
        w = tev_orders(w, 1, tex_coord, tex_map, tex_color);
        w = tev_color(w, 0, 15, 8, 10, 15, 0, 0, 1, 1, 0);
        if (alpha) {
            w = tev_alpha(w, 0, 7, 4, 5, 7, 0, 0, 0, 1, 0);
        } else {
            w = tev_alpha(w, 0, 6, 7, 7, 7, 0, 0, 0, 1, 0);
        }
    } else {
        /* fn_80299BD8: five stages */
        w = tev_orders(w, 5, flat_coord, flat_map, flat_color);
        w = tev_color(w, 0, 15, 8, 10, 15, 0, 0, 1, 1, 0);
        w = tev_color(w, 1, 10, 15, 15, 15, 0, 0, 1, 0, 1);
        w = tev_color(w, 2, 10, 15, 15, 15, 0, 0, 1, 1, 2);
        w = tev_color(w, 3, 4, 15, 15, 2, 1, 0, 0, 1, 1);
        w = tev_color(w, 4, 2, 15, 15, 0, 0, 0, 0, 1, 0);
        if (alpha) {
            w = tev_alpha(w, 0, 7, 4, 5, 7, 0, 0, 0, 1, 0);
        } else {
            w = tev_alpha(w, 0, 6, 7, 7, 7, 0, 0, 0, 1, 0);
        }
        for (i = 1; i < 5; i++) w = tev_alpha(w, i, 7, 7, 7, 0, 0, 0, 0, 1, 0);
    }
    w = alpha_compare(w, alpha);
    /* fn_802A7D74(ambient | 2, ...): the material colour white with the chunk's alpha; the ambient colour black, or the
     * chunk's scaled by the light table's */
    w = put(w, PORT_GX_MAT, 0, 0xFFFFFF00u | (colors & 0xFF), 0);
    if (ambient) {
        w = put(w, PORT_GX_AMB, 0, 0x000000FFu, 0);
    } else {
        r = ((colors >> 24) * table[0x33C] >> 8) & 0xFF;
        g = ((colors >> 16 & 0xFF) * table[0x33D] >> 8) & 0xFF;
        b = ((colors >> 8 & 0xFF) * table[0x33E] >> 8) & 0xFF;
        w = put(w, PORT_GX_AMB, 0, r << 24 | g << 16 | b << 8 | 0xFF, 0);
    }
    return (unsigned)(w - start);
}

/* fn_80287F00's material of a textured strip chunk of a model of type 0x2A without the environment map (fn_80287C14's
 * models): the texture coordinate generation, fn_8029DA24(kind, 0x2A, mode) and fn_8029AE38(alpha). The colour and
 * alpha are the vertices' (the channel's material from the vertex, lighting off); `mode` 0 one channel and no light
 * mask, 1 two channels, 2 one. */
/* fn_80289390's material of a textured strip chunk of type 0x29 and mode 2 (Ninja's third drawer): GXSetTexCoordGen2
 * and GXSetNumTexGens(1), fn_8029DA24(kind, 0x29, 2), fn_8029AE38(alpha), and the colours fn_802A1B54(0x1002, ...) sets
 * (its lights apart): the material colour white with the diffuse alpha `dif_alpha`, the ambient colour of channel 0 the
 * environment's (lbl_80300760: its colour scaled by its ambient factor), channel 1's black. Channel 1's controls are
 * left as they were (fn_8029DA24 writes them only for mode 1). */
extern uint8_t lbl_80300760[];

static uint8_t third_ambient(unsigned i)
{
    uint32_t kw = be32(lbl_80300760 + 0x10), cw = be32(lbl_80300760 + 0x18 + 4 * i);
    float k, c, x;
    memcpy(&k, &kw, 4);
    memcpy(&c, &cw, 4);
    x = 255.0f * c * k;
    if (x > 255.0f) x = 255.0f;
    return (uint8_t)x; /* as fn_802A1B54 converts it */
}

unsigned port_nj_third_material_writes(PortGxWrite *start, int alpha, unsigned dif_alpha)
{
    static const unsigned tex_coord[] = {0}, tex_map[] = {0}, tex_color[] = {4};
    PortGxWrite *w = start;

    if (be16(lbl_803457A8 + 0x2A) == 1) alpha = 0;
    w = put(w, PORT_GX_XF, 0x40, 5 << 7, 0);
    w = put(w, PORT_GX_XF, 0x50, 0x7D - 64, 0);
    w = put(w, PORT_GX_MATIDXA, 0, 0x3Cu << 6, 0x3Fu << 6);
    w = put(w, PORT_GX_XF, 0x3F, 1, 0);
    w = put(w, PORT_GX_XF, 0x09, 1, 0);
    w = put(w, PORT_GX_XF, 0x0E, chan_ctrl(1, 0, 0, 1, 2, 2), 0);
    w = put(w, PORT_GX_XF, 0x10, chan_ctrl(0, 0, 0, 1, 2, 0), 0);
    w = put(w, PORT_GX_GENMODE, 0, 1 | 1 << 4, 0xF | 7 << 4 | 0xF << 10);
    w = tev_orders(w, 1, tex_coord, tex_map, tex_color);
    w = tev_color(w, 0, 15, 8, 10, 15, 0, 0, 0, 1, 0);
    if (alpha) {
        w = tev_alpha(w, 0, 7, 4, 5, 7, 0, 0, 0, 1, 0);
    } else {
        w = tev_alpha(w, 0, 6, 7, 7, 7, 0, 0, 0, 1, 0);
    }
    w = alpha_compare(w, alpha);
    w = put(w, PORT_GX_MAT, 0, 0xFFFFFF00u | (dif_alpha & 0xFF), 0);
    w = put(w, PORT_GX_AMB, 1, 0x000000FFu, 0); /* before channel 0's: the state takes the last ambient written */
    w = put(w, PORT_GX_AMB, 0, (uint32_t)third_ambient(0) << 24 | (uint32_t)third_ambient(1) << 16 |
                                   (uint32_t)third_ambient(2) << 8 | 0xFF, 0);
    return (unsigned)(w - start);
}

unsigned port_nj_tree_material_writes(PortGxWrite *start, int mode, int alpha)
{
    static const unsigned tex_coord[] = {0}, tex_map[] = {0}, tex_color[] = {4};
    PortGxWrite *w = start;
    uint32_t mask = mode != 0, chans = mode == 1 ? 2 : 1;

    if (be16(lbl_803457A8 + 0x2A) == 1) alpha = 0;
    /* GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, 0x3C, GX_FALSE, 0x7D), GXSetNumTexGens(1) */
    w = put(w, PORT_GX_XF, 0x40, 5 << 7, 0);
    w = put(w, PORT_GX_XF, 0x50, 0x7D - 64, 0);
    w = put(w, PORT_GX_MATIDXA, 0, 0x3Cu << 6, 0x3Fu << 6);
    w = put(w, PORT_GX_XF, 0x3F, 1, 0);
    /* fn_8029DA24 */
    w = put(w, PORT_GX_XF, 0x09, chans, 0);
    w = put(w, PORT_GX_XF, 0x0E, chan_ctrl(0, 0, 1, mask, 2, 2), 0);
    w = put(w, PORT_GX_XF, 0x10, chan_ctrl(0, 0, 1, mask, 2, 2), 0);
    w = put(w, PORT_GX_XF, 0x0F, chan_ctrl(0, 0, 0, 0, 0, 2), 0);
    w = put(w, PORT_GX_XF, 0x11, chan_ctrl(0, 0, 0, mask, 0, 2), 0);
    /* the counts: texture coordinates 1, channels, stages 1 */
    w = put(w, PORT_GX_GENMODE, 0, 1 | chans << 4, 0xF | 7 << 4 | 0xF << 10);
    /* fn_8029AE38: texture colour times the channel's; the alpha the texture's times the channel's, or the channel's */
    w = tev_orders(w, 1, tex_coord, tex_map, tex_color);
    w = tev_color(w, 0, 15, 8, 10, 15, 0, 0, 0, 1, 0);
    if (alpha) {
        w = tev_alpha(w, 0, 7, 4, 5, 7, 0, 0, 0, 1, 0);
    } else {
        w = tev_alpha(w, 0, 6, 7, 7, 7, 0, 0, 0, 1, 0);
    }
    w = alpha_compare(w, alpha);
    return (unsigned)(w - start);
}

/* set_blend (ninja_blend.h) for a chunk's attributes `mode`, as fn_8029D010 and fn_8029D698 call it: GXSetBlendMode
 * with Ninja's blend type and logic operation and the chunk's factors (or those of lbl_80347EE0). It also stores the
 * factors in lbl_803457A8, which is left to the caller. */
unsigned port_nj_blend_writes(PortGxWrite *start, uint32_t mode)
{
    uint32_t type = be16(lbl_803457A8 + 0x22), op = be16(lbl_803457A8 + 0x28), reg = 0;

    if (be32(_nj_control_3d_flag_) & 0x8000) mode = be32(lbl_80347EE0);
    MASKED(reg, 1, 11, type == 3);
    MASKED(reg, 1, 0, type);
    MASKED(reg, 1, 1, type == 2);
    MASKED(reg, 4, 12, op);
    MASKED(reg, 3, 8, (mode >> 11) & 7);
    MASKED(reg, 3, 5, (mode >> 8) & 7);
    put(start, PORT_GX_CMODE0, 0, reg, 1 << 11 | 1 | 2 | 0xF << 12 | 7 << 8 | 7 << 5);
    return 1;
}

/* fn_8029D0F4's texture object for a texture chunk (`attr` the chunk's word, `index` the next: the texture list's
 * entry and the filter), from Ninja's state as fn_8029D0F4 leaves it (the filter it stores, the LOD settings the game's
 * callback stores there): no side effect. 1 when fn_8029D0F4 also loads the palette (GXLoadTlut). */
static int nj_texture(PortGxTexture *t, uint32_t attr, uint32_t index)
{
    /* the filters (minification, magnification) by the index's filter bits: mipmapped colour-indexed, mipmapped,
     * not mipmapped */
    static const uint8_t filters[3][4][2] = {
        {{2, 0}, {3, 1}, {2, 1}, {3, 1}}, {{2, 0}, {3, 1}, {4, 1}, {5, 1}}, {{0, 0}, {1, 1}, {0, 0}, {0, 0}}};
    const uint8_t *state = lbl_803457A8;
    const uint8_t *list = guest(be32(state + 0x44));
    const uint8_t *ref = guest(be32(guest(be32(list)) + (index & 0x1FFF) * 12 + 8));
    const uint8_t *body = guest(be32(ref + 0x0C)) + 4; /* NjTexMem's body */
    const uint8_t *filter;
    uint32_t flags = be32(body + 0x18), data = be32(body + 0x1C), key = be32(ref + 0x08), bits;
    int load = 0;

    memset(t, 0, sizeof *t);
    t->format = body[3];
    t->width = be16(body + 0x0E);
    t->height = be16(body + 0x12);
    t->wrap_s = attr & 0x2000 ? 0 : attr & 0x8000 ? 2 : 1; /* clamp, mirror, repeat */
    t->wrap_t = attr & 0x1000 ? 0 : attr & 0x4000 ? 2 : 1;
    t->mipmap = (uint8_t)(flags >> 31);
    t->image = guest(data);
    if (flags & 0x40000000) { /* its palette before it */
        t->ci = 1;
        t->tlut = be32(t->format == 9 ? lbl_80346A20 : lbl_80347F3C);
        t->image = guest(data + (t->format == 9 ? 0x200 : 0x20));
        load = be32(lbl_80346A2C) != 0;
    } else if (flags & 0x8000) { /* a palette of the shared ones */
        t->ci = 1;
        t->tlut = t->format == 9 ? be32(lbl_80346A28) + (key >> 4) : be32(lbl_80346A24) + key;
    }
    if (t->mipmap) {
        switch (be32(body + 0x0C)) {
        case 8: t->max_lod = 3.0f; break;
        case 16: t->max_lod = 4.0f; break;
        case 32: t->max_lod = 5.0f; break;
        case 64: t->max_lod = 6.0f; break;
        case 128: t->max_lod = 7.0f; break;
        case 256: t->max_lod = 8.0f; break;
        case 512: t->max_lod = 9.0f; break;
        case 1024: t->max_lod = 10.0f; break;
        default: break; /* not set in the game */
        }
    }
    filter = filters[t->mipmap ? (flags & 0x40000000 ? 0 : 1) : 2][(index >> 14) & 3]; /* its bits 15, 14 */
    t->min_filter = filter[0];
    t->mag_filter = filter[1];
    bits = be32(state + 0x14);
    memcpy(&t->lod_bias, &bits, 4);
    t->bias_clamp = state[0x07];
    t->edge_lod = state[0x09];
    t->max_aniso = (uint8_t)be16(state + 0x0A);
    return load;
}

/* -- the check (SOAL_NJ_STATE_CHECK) ----------------------------------------------------------------------------- */

enum { CHECK_MATERIAL = 1, CHECK_BLEND, CHECK_TEXTURE, CHECK_TREE, CHECK_KINDS };
static const char *const check_name[CHECK_KINDS] = {"", "material", "blend", "texture", "tree material"};
static int checking = -1;
static void *before_shadow;
static unsigned int before_bp[256], before_xf[0x80], now_bp[256], now_xf[0x80];
static uint32_t checks[CHECK_KINDS], differing[CHECK_KINDS], recorded[CHECK_KINDS], palettes, details;
static int before_live;
static uint32_t bad_bp[256], bad_xf[0x80], missed_bp[256], missed_xf[0x80], bad_shadow[16];

static void check_summary(void)
{
    char line[1024];
    int at, i;

    port_log("Ninja state check: materials %u (%u differ; %u recorded into lists: shadow only), blends %u (%u differ;"
             " %u recorded)", checks[CHECK_MATERIAL], differing[CHECK_MATERIAL], recorded[CHECK_MATERIAL],
             checks[CHECK_BLEND], differing[CHECK_BLEND], recorded[CHECK_BLEND]);
    port_log("Ninja state check: textures %u (%u differ; %u recorded; %u with a palette load); fn_80287C14's materials %u"
             " (%u differ; %u recorded)", checks[CHECK_TEXTURE], differing[CHECK_TEXTURE], recorded[CHECK_TEXTURE], palettes,
             checks[CHECK_TREE], differing[CHECK_TREE], recorded[CHECK_TREE]);
    at = snprintf(line, sizeof line, "  registers that differ:");
    for (i = 0; i < 256 && at < (int)sizeof line - 40; i++) {
        if (bad_bp[i]) at += snprintf(line + at, sizeof line - at, " bp%02X %u", i, bad_bp[i]);
        if (missed_bp[i]) at += snprintf(line + at, sizeof line - at, " bp%02X missed %u", i, missed_bp[i]);
    }
    for (i = 0; i < 0x80 && at < (int)sizeof line - 40; i++) {
        if (bad_xf[i]) at += snprintf(line + at, sizeof line - at, " xf%04X %u", 0x1000 + i, bad_xf[i]);
        if (missed_xf[i]) at += snprintf(line + at, sizeof line - at, " xf%04X missed %u", 0x1000 + i, missed_xf[i]);
    }
    for (i = 0; i < 16 && at < (int)sizeof line - 40; i++) {
        if (bad_shadow[i]) at += snprintf(line + at, sizeof line - at, " shadow-%d %u", i, bad_shadow[i]);
    }
    port_log("%s", line);
}

/* Before the GX calls a check follows: 1 if checking. */
int port_nj_state_before(void)
{
    if (checking < 0) {
        checking = port_setting_number("SOAL_NJ_STATE_CHECK", 0) != 0;
        if (checking) {
            before_shadow = malloc(port_gx_shadow_bytes());
            if (!before_shadow) port_fatal("no memory for the Ninja state check");
            atexit(check_summary);
            port_log("Ninja state check: on (SOAL_NJ_STATE_CHECK)");
        }
    }
    if (!checking) return 0;
    port_gx_shadow_save(before_shadow);
    before_live = port_gx_register_file(before_bp, before_xf);
    return 1;
}

/* After them: `what` 1 a strip material (`a`: 1 textured, 2 alpha, 4 ambient black; `b` the colours), 2 a blend (`a`
 * the chunk's attributes), 3 a texture (`a` the chunk's word, `b` the next), 4 fn_80287F00's material of type 0x2A (`a`
 * the mode, and 4 for alpha). */
void port_nj_state_after(int what, uint32_t a, uint32_t b)
{
    PortGxWrite writes[64];
    PortGxRegister out[2 * 64 + 40];
    uint32_t final_bp[256], final_xf[0x80];
    uint8_t wrote_bp[256], wrote_xf[0x80];
    unsigned count, n, i, shadow, differ = 0;
    char line[1024];
    int at, live, load = 0;
    PortGxTexture texture;

    if (checking <= 0 || what <= 0 || what >= CHECK_KINDS) return;
    if (what == CHECK_MATERIAL) {
        count = port_nj_material_writes(writes, a & 1, a & 2, a & 4, b);
    } else if (what == CHECK_BLEND) {
        count = port_nj_blend_writes(writes, a);
    } else if (what == CHECK_TREE) {
        count = port_nj_tree_material_writes(writes, (int)(a & 3), (int)(a >> 2 & 1));
    } else {
        load = nj_texture(&texture, a, b);
        palettes += load;
        count = port_gx_texture_writes(writes, &texture);
    }
    n = port_gx_simulate(writes, count, before_shadow, out, &shadow);
    live = port_gx_register_file(now_bp, now_xf) && before_live;
    memset(wrote_bp, 0, sizeof wrote_bp);
    memset(wrote_xf, 0, sizeof wrote_xf);
    for (i = 0; i < n; i++) {
        if (out[i].unit == 0x61) {
            wrote_bp[out[i].value >> 24] = 1;
            final_bp[out[i].value >> 24] = out[i].value & 0xFFFFFF;
        } else if (out[i].unit == 0x10 && out[i].address >= 0x1000 && out[i].address < 0x1080) {
            wrote_xf[out[i].address - 0x1000] = 1;
            final_xf[out[i].address - 0x1000] = out[i].value;
        }
    }
    at = snprintf(line, sizeof line, "Ninja state check: %s %08X %08X differs:", check_name[what], a, b);
    if (!live) recorded[what]++;
    for (i = 0; i < 256 && live; i++) {
        if (i == 0 || (i >= 0x30 && i < 0x40)) continue; /* genMode, the coordinate scales: written at GXBegin */
        if (load && (i == 0x0F || i == 0x64 || i == 0x65)) continue; /* the palette's load */
        if (wrote_bp[i] ? final_bp[i] != (now_bp[i] & 0xFFFFFF) : now_bp[i] != before_bp[i]) {
            differ++;
            if (wrote_bp[i]) bad_bp[i]++; else missed_bp[i]++;
            if (at < (int)sizeof line - 60) {
                at += snprintf(line + at, sizeof line - at, " bp%02X %06X/%06X (was %06X)", i,
                               wrote_bp[i] ? final_bp[i] : 0xFFFFFFu, now_bp[i] & 0xFFFFFF, before_bp[i] & 0xFFFFFF);
            }
        }
    }
    for (i = 0; i < 0x80 && live; i++) {
        if (wrote_xf[i] ? final_xf[i] != now_xf[i] : now_xf[i] != before_xf[i]) {
            differ++;
            if (wrote_xf[i]) bad_xf[i]++; else missed_xf[i]++;
            if (at < (int)sizeof line - 60) {
                at += snprintf(line + at, sizeof line - at, " xf%04X %08X/%08X (was %08X)", 0x1000 + i,
                               wrote_xf[i] ? final_xf[i] : 0xFFFFFFFFu, now_xf[i], before_xf[i]);
            }
        }
    }
    for (i = 0; i < 16; i++) {
        if (shadow & 1u << i) {
            differ++;
            bad_shadow[i]++;
            if (at < (int)sizeof line - 30) at += snprintf(line + at, sizeof line - at, " shadow-%u", i);
        }
    }
    checks[what]++;
    if (differ) {
        differing[what]++;
        if (details < 40 && (live || details < 10)) {
            details++;
            port_log("%s", line);
        }
    }
    if ((checks[CHECK_MATERIAL] + checks[CHECK_BLEND] + checks[CHECK_TEXTURE] + checks[CHECK_TREE]) % 200000 == 0) {
        check_summary();
    }
}

/* -- the walk (SOAL_NM_WALK, docs/native-models.md step 2) ------------------------------------------------------- */

/* fn_80287610 in host code, for a model whose poly list has only chunks done here: blend chunks, colours, textures,
 * strip chunks of kinds 0x41 and 0x42 of a model of type 0x29 (others of 0x40 and more only noted, as there). Each
 * chunk's state goes in as register writes (port_gx_apply) with Ninja's side effects on its globals; a strip chunk is
 * drawn from its mesh (port_nm_strips) when the model is native, else by Ninja's strip drawer. What cannot be done
 * here a chunk at a time is done by Ninja's own function for it: a texture with its palette's load, the lights when the light table changed, strips without a mesh. A list with display-list
 * chunks (4, 5), untextured strips of kind 0x40 or a model of type 0x2A goes the faithful way whole, as does every
 * list while a display list is recorded (the typed way is closed then). */
extern uint8_t lbl_80347EA0[], lbl_80347FB4[], lbl_80347EF0[], lbl_80347E20[], lbl_80347F78[];
extern uint8_t lbl_803008C0[], lbl_80300898[], _nj_constant_attr_and_[], _nj_constant_attr_or_[];
extern uint8_t _nj_constant_material_[]; /* NJS_ARGB */
extern uint8_t lbl_803458A8[], lbl_80347F24[]; /* the kept lists (chunk 4) and their count */
extern void fn_80287610(int16_t *p, int32_t n, void *data);
extern void fn_8029A1C8(int32_t alpha), fn_80299FC8(int32_t alpha), fn_8029CF04(void);
extern int32_t fn_8029CFF0(void);
extern void fn_802A2F84(int16_t *p, void *v, uint32_t hdr, int32_t side);
extern void fn_802A33EC(int16_t *p, void *v, uint32_t hdr, int32_t side);
extern void fn_802A35F0(int16_t *p, void *v, uint32_t hdr, int32_t side);
/* Ninja's functions (guest code, called as any C function) */
extern void fn_8029D0F4(int32_t attr, int16_t v);
extern void fn_802A7D74(uint32_t flags, int32_t unused1, uint8_t *amb, int32_t unused2, uint8_t *mat);
extern void fn_802A49F4(int16_t *p, void *v, int32_t hdr, int32_t side, float scale);
extern void fn_8029D8B0(void *table, int16_t kind, int32_t n, int32_t enable);
extern void fn_8029AA14(int32_t alpha);
extern void fn_80299BD8(int32_t alpha);
extern void GXSetTexCoordGen2(int dst, int func, int src, uint32_t mtx, uint8_t normalize, uint32_t post);
extern void GXSetNumTexGens(uint8_t count);
/* ninja_native.c, ninja_fast.c */
extern int port_nm_active(void);
extern uint32_t *port_nm_walk_note(const uint8_t *list, int third_drawer);
extern const uint8_t *port_nm_strips(uint32_t format, uint32_t strips, const uint8_t *p, uint32_t skip, int flip);
extern uint32_t port_nm_strip_result(void);
extern int port_ninja_strips(void);

static int walking = -1; /* SOAL_NM_WALK */

int port_nm_walking(void)
{
#ifdef __3DS__
    if (walking < 0) walking = port_setting_number("SOAL_NM_WALK", 1) != 0; /* off elsewhere: the PC's reference */
#else
    if (walking < 0) walking = port_setting_number("SOAL_NM_WALK", 0) != 0;
#endif
    return walking;
}
static struct {
    uint32_t since, lists, faithful, recording, textures, textures_ninja, textures_kept, palettes, materials, materials_kept, writes_kept,
        materials_ninja, lights, blends,
        colours_ninja, strips, strips_ninja, not_applied, kept, untextured, why[4], tree_lists, tree_faithful,
        tree_strips, tree_strips_ninja, hidden_lists, textures_replaced;
} walk;
static int texture_droppable(int index); /* (below) */

static __attribute__((noinline, cold)) void nat_log(void);
static uint32_t chunk_counts[4]; /* (below) */

static __attribute__((noinline, cold)) void walk_log(void)
{
    port_log("Ninja walk, retraces %u-%u: lists %u walked (%u into a display list), %u faithful; textures %u (%u by"
             " Ninja, %u kept, %u palettes loaded here), materials %u (kept %u, by Ninja %u, lights %u), blends %u (colours by Ninja %u), strips %u from"
             " meshes, %u by Ninja; writes not applied %u, blends and culling kept %u; kept lists %u; untextured"
             " strips (Ninja's calls) %u; faithful lists: textured strips of another type %u, typed way closed %u",
             walk.since, port_frame, walk.lists, walk.recording, walk.faithful, walk.textures, walk.textures_ninja,
             walk.textures_kept, walk.palettes, walk.materials, walk.materials_kept, walk.materials_ninja, walk.lights, walk.blends, walk.colours_ninja,
             walk.strips, walk.strips_ninja, walk.not_applied, walk.writes_kept, walk.kept, walk.untextured,
             walk.why[3], walk.why[0]);
    if (chunk_counts[0] || chunk_counts[1] || chunk_counts[2] || chunk_counts[3])
        port_log("Ninja walk, kept by their inputs: textures %u taken, %u made; materials %u taken, %u made", chunk_counts[0],
                 chunk_counts[1], chunk_counts[2], chunk_counts[3]);
    memset(chunk_counts, 0, sizeof chunk_counts);
    if (walk.textures_replaced) port_log("Ninja walk: textures replaced before use %u", walk.textures_replaced);
    if (walk.hidden_lists) port_log("Ninja walk: lists of models the screen shows nothing of, only their last texture and blend: %u", walk.hidden_lists);
    if (walk.tree_lists || walk.tree_faithful)
        port_log("Ninja walk, fn_80287C14's lists: %u walked, %u not walkable after the model began; strips %u from meshes,"
                 " %u by Ninja", walk.tree_lists, walk.tree_faithful, walk.tree_strips, walk.tree_strips_ninja);
    nat_log();
    memset(&walk, 0, sizeof walk);
    walk.since = port_frame;
}

/* Why list `p` of a model of type `type` has a chunk the walk does not do (above), as far as the walk goes (the
 * end, or a chunk 4 that keeps the rest): 0 none; 3 textured strips of another type than 0x29 (their texture
 * coordinates are set there too). A kept list (chunk 5) is walked or not on its own. */
static int unwalkable(const uint8_t *p, unsigned type)
{
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = c & 0xFF;
        p += 2;
        if (c == 0xFF) return 0;
        if (kind < 8) {
            if (kind == 4) return 0;
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            if ((kind == 0x41 || kind == 0x42) && type != 0x29) return 3;
            p += 2 * ((unsigned)be16(p) + 1);
        }
    }
}

/* The walk's material memo (SOAL_NM_WALK_MEMO, default 1). Most strip materials repeat the one before, and applying
 * one (the shadow merged, each register compared with the framer's, the ring) costs several times computing it. A
 * material whose writes are those applied last is not applied again when nothing wrote its registers since: no GX
 * setter of them (port_gx_material_writes) but the walk's own applies of textures, blends and culling, which write
 * other registers or other fields; the same port_gx_memo_epoch (gfx_fifo.c): with the typed way open, no display list
 * recorded or framed since; while a list is recorded, the same list and none called into it since, so the list holds
 * the writes. */
extern unsigned int port_gx_material_writes, port_gx_texture_loads;
extern uint32_t port_gx_memo_epoch(void);
static struct {
    int on, valid, sent;
    unsigned count;
    uint32_t writes, epoch;
    PortGxWrite w[64];
} memo = {-1};

/* Two lists of writes the same, word by word (memcmp of the C library took ~150 instructions a call here). */
typedef uint32_t __attribute__((may_alias)) WriteWord;
_Static_assert(sizeof(PortGxWrite) == 12, "PortGxWrite is three words");

static inline int writes_same(const PortGxWrite *a, const PortGxWrite *b, unsigned count)
{
    const WriteWord *x = (const WriteWord *)(const void *)a, *y = (const WriteWord *)(const void *)b;
    uint32_t d = 0;
    unsigned i;
    for (i = 0; i < 3 * count; i++) d |= x[i] ^ y[i];
    return d == 0;
}

int port_nj_probe(void); /* ninja_native.c */

/* The measuring aid's number, asked once (the walk asks it several times a chunk). */
static int probe_number = -1;
static inline int nj_probe(void)
{
    if (probe_number < 0) probe_number = port_nj_probe();
    return probe_number;
}

static int walk_apply(const PortGxWrite *w, unsigned count)
{
    int keep = memo.valid && memo.writes == port_gx_material_writes, applied;
    if (nj_probe() == 22) return 1; /* SOAL_NJ_PROBE=22: the walk's state not applied (a measuring aid) */
    applied = port_gx_apply(w, count);
    if (!applied) walk.not_applied++;
    memo.valid = keep;
    if (keep) memo.writes = port_gx_material_writes;
    return applied;
}

/* walk_apply that writes through the pipe when it cannot go the typed way (port_gx_apply_any): for the writes kept
 * from the GX library, which must reach it. */
static int walk_apply_any(const PortGxWrite *w, unsigned count)
{
    int keep = memo.valid && memo.writes == port_gx_material_writes, applied = port_gx_apply_any(w, count);
    if (!applied) walk.not_applied++;
    memo.valid = keep;
    if (keep) memo.writes = port_gx_material_writes;
    return applied;
}

/* A blend or cull write: not applied when it leaves the GX library's shadow as it is and no display list was
 * recorded or framed since the walk last applied one of its kind (`*epoch`), when the registers hold the shadow's
 * value (the library's setters write both). */
static void walk_apply_kept(const PortGxWrite *w, uint32_t *epoch)
{
    if (memo.on > 0 && *epoch != ~0u && *epoch == port_gx_memo_epoch() && port_gx_kept_write(w)) {
        walk.writes_kept++;
        return;
    }
    *epoch = walk_apply(w, 1) ? port_gx_memo_epoch() : ~0u;
}

static int memo_same(const PortGxWrite *w, unsigned count)
{
    if (memo.on < 0) memo.on = port_setting_number("SOAL_NM_WALK_MEMO", 1) != 0;
    return memo.on && memo.valid && memo.count == count && memo.writes == port_gx_material_writes &&
           memo.epoch == port_gx_memo_epoch() && writes_same(memo.w, w, count) && port_gx_kept(memo.sent);
}

static void memo_set(const PortGxWrite *w, unsigned count)
{
    memo.epoch = port_gx_memo_epoch();
    memo.valid = memo.on > 0 && memo.epoch != ~0u;
    if (!memo.valid) return;
    memo.count = count;
    memcpy(memo.w, w, count * sizeof *w);
    memo.writes = port_gx_material_writes;
    memo.sent = port_gx_bp_sent();
}

/* -- Ninja's strip state kept from the GX library (SOAL_NM_PICA, on on the 3DS; ninja_native.h, NM_STATE) ---------
 * With the setting on, the walk does not apply a textured strip material, the texture of map 0, a blend or the culling
 * to the GX library: it keeps their writes here (`port_gx_native_pending` says which), and a strip drawn from a mesh
 * (port_nm_strips) gets them in an NM_STATE before its NM_DRAW, sent again only when they differ from the last one the
 * drawing thread got in the same stream (the ring, or the display list being recorded). The GX library applies them
 * (port_gx_native_sync, the walk's memos as before) at the start of anything that would read or write those registers
 * or draw (GXPriv.h, GX_NATIVE_SYNC): what it then holds is what fn_80287610's calls would have left. A texture or blend
 * the walk has not set since is left to the registers (the GX library's, the same as the console's then). */
enum { NAT_TEXTURE = 1, NAT_MATERIAL = 2, NAT_BLEND = 4, NAT_CULL = 8 };
unsigned int port_gx_native_pending;
unsigned int port_nm_draw_flags; /* ninja_native.c, port_nm_strips: NM_DRAW's flags added */
extern int port_gx_setters_counted;
int port_gx_default_regions(void);
extern int port_gx_regions_default; /* GXTexture.c: port_gx_default_regions' answer */
uint32_t port_gx_native_context(void);
int port_gx_list_natives(void);
int port_gx_native_ready(void);
uint8_t *port_gx_native_open(uint32_t bytes);
void port_gx_native_close(uint32_t bytes);
void port_wg_write(const uint8_t *bytes, int count);
unsigned port_gx_tlut_registers(unsigned id, unsigned name, PortGxRegister *out, unsigned n);
static int native_on = -1;
static uint32_t blend_epoch = ~0u, cull_epoch = ~0u;

/* A material's values for the state a draw gets (nat_material_state), from its writes: the fields they set. */
enum { F_TEVC = 1, F_TEVA = 2, F_COMPARE = 4, F_Z = 8, F_CHAN_COLOR = 16, F_CHAN_ALPHA = 32, F_MATERIAL = 64, F_AMBIENT = 128 };
typedef struct NmFields {
    uint32_t present; /* F_ bits */
    uint32_t tevc, teva, alpha_compare, chan_color, chan_alpha, material, ambient;
    uint8_t z_before;
} NmFields;

static struct {
    PortGxWrite texture_buf[8], material_buf[64], blend, cull;
    const PortGxWrite *texture, *material; /* the kept writes: in the buffers above, or a memo's (below) */
    unsigned texture_n, material_n;
    const NmFields *fields; /* the kept material's values when made once (a memo's), else NULL: from its writes */
    NmFields fields_buf;
    int material_native; /* the last strip material is kept here (textured), not in the GX library */
    int material_stale;  /* `state` has not got `material`'s values yet (nat_material_state, when a state is sent) */
    int hold;            /* port_nm_strips is writing a draw with the state: GX_NATIVE_SYNC waits */
    int owner;           /* whose material `material` is: 2 fn_80289390's (nat_owner), 0 the others' */
    NmState state, sent;
    uint32_t context;    /* the stream `sent` went into, ~0u for none */
    uint32_t syncs, states, draws, gx_draws;
} nat = {.texture = nat.texture_buf, .material = nat.material_buf, .context = ~0u};

/* Whether the walk keeps its state now: the setting, the GX library as host code with its own regions, and a stream a
 * draw from a mesh can go into (the ring, or a display list only this program's framer reads). */
static __attribute__((noinline)) void nat_setting(void)
{
#ifdef __3DS__
    native_on = port_setting_number("SOAL_NM_PICA", 1) != 0 && port_gx_setters_counted;
#else
    native_on = port_setting_number("SOAL_NM_PICA", 0) != 0 && port_gx_setters_counted;
#endif
    if (native_on) port_log("Ninja's strip state kept from the GX library (SOAL_NM_PICA)");
}

static inline int nat_ready(void)
{
    if (native_on < 0) nat_setting();
    return native_on && port_gx_regions_default && port_gx_native_way_now();
}

static void walk_apply_kept(const PortGxWrite *w, uint32_t *epoch);
static int walk_apply_any(const PortGxWrite *w, unsigned count);
static int map_kept(unsigned map, const PortGxWrite *w, unsigned n);
static void map_set(unsigned map, const PortGxWrite *w, unsigned n, int applied);
static int memo_same(const PortGxWrite *w, unsigned count);
static void memo_set(const PortGxWrite *w, unsigned count);

void port_gx_native_sync(void)
{
    unsigned pending = port_gx_native_pending;
    int sent;

    if (nat.hold || !pending) return;
    port_gx_native_pending = 0;
    nat.syncs++;
    sent = port_gx_bp_sent(); /* port_gx_bp_sent_set: no flush primitive asked for by this */
    if (pending & NAT_TEXTURE) {
        if (!map_kept(0, nat.texture, nat.texture_n)) {
            map_set(0, nat.texture, nat.texture_n, walk_apply_any(nat.texture, nat.texture_n));
        }
    }
    if (pending & NAT_MATERIAL) {
        if (memo_same(nat.material, nat.material_n)) {
            walk.materials_kept++;
        } else if (walk_apply_any(nat.material, nat.material_n)) {
            memo_set(nat.material, nat.material_n);
        } else {
            memo.valid = 0;
        }
    }
    if (pending & NAT_BLEND) walk_apply_kept(&nat.blend, &blend_epoch);
    if (pending & NAT_CULL) walk_apply_kept(&nat.cull, &cull_epoch);
    port_gx_bp_sent_set(sent);
}

/* Before a material, texture, blend or culling that goes to the GX library: what is kept of that `kind` goes there first,
 * as the call that made it would have. Else a memo that finds the new one in the registers leaves it at that, and the
 * kept one lands on top of it later (a mast lit in five stages came out in the one of the model before). */
static inline void nat_before(unsigned kind)
{
    if (port_gx_native_pending & kind) port_gx_native_sync();
}

/* Before a walk makes a strip material: one of fn_80289390's (owner 2) and one of the others' write different registers
 * (fn_80289390's leave channel 1's controls, the others' its ambient colour), so a kept material of the other kind is
 * given to the GX library first, as the calls would have left it there. */
static void nat_owner(int owner)
{
    if ((port_gx_native_pending & NAT_MATERIAL) && (nat.owner == 2) != (owner == 2)) port_gx_native_sync();
    nat.owner = owner;
}

static __attribute__((noinline, cold)) void nat_log(void)
{
    if (native_on <= 0) return;
    port_log("Ninja walk, kept from the GX library: states sent %u, strips drawn with them %u, with the registers %u;"
             " given to the GX library %u times", nat.states, nat.draws, nat.gx_draws, nat.syncs);
    nat.states = nat.draws = nat.gx_draws = nat.syncs = 0;
}

/* A material's values for the state, from its writes (the last write of each field counts). */
static void fields_of(NmFields *f, const PortGxWrite *w, unsigned n)
{
    unsigned i;

    f->present = 0;
    for (i = 0; i < n; i++) {
        const PortGxWrite *x = &w[i];
        switch (x->kind) {
        case PORT_GX_TEVC: if (x->reg == 0) f->tevc = x->value, f->present |= F_TEVC; break;
        case PORT_GX_TEVA: if (x->reg == 0) f->teva = x->value & 0xFFFFF0, f->present |= F_TEVA; break;
        case PORT_GX_BP: if (x->reg == 0xF3) f->alpha_compare = x->value, f->present |= F_COMPARE; break;
        case PORT_GX_PECTRL: f->z_before = (uint8_t)(x->value >> 6 & 1), f->present |= F_Z; break;
        case PORT_GX_XF:
            if (x->reg == 0x0E) f->chan_color = x->value, f->present |= F_CHAN_COLOR;
            else if (x->reg == 0x10) f->chan_alpha = x->value, f->present |= F_CHAN_ALPHA;
            break;
        case PORT_GX_MAT: f->material = x->value, f->present |= F_MATERIAL; break;
        case PORT_GX_AMB: f->ambient = x->value, f->present |= F_AMBIENT; break;
        default: break;
        }
    }
}

/* The kept material's values into the state a draw gets: only when one is sent, since most materials are replaced by
 * the next before any draw uses them (strips the pass skips, batches the screen shows nothing of). */
static void nat_material_state(void)
{
    NmState *s = &nat.state;
    const NmFields *f = nat.fields;
    unsigned present;

    nat.material_stale = 0;
    if (!f) {
        fields_of(&nat.fields_buf, nat.material, nat.material_n);
        f = &nat.fields_buf;
    }
    present = f->present;
    if (present & F_TEVC) s->tevc = f->tevc;
    if (present & F_TEVA) s->teva = f->teva;
    if (present & F_COMPARE) s->alpha_compare = f->alpha_compare;
    if (present & F_Z) s->z_before = f->z_before;
    if (present & F_CHAN_COLOR) s->chan_color = f->chan_color;
    if (present & F_CHAN_ALPHA) s->chan_alpha = f->chan_alpha;
    if (present & F_MATERIAL) s->material = f->material;
    if (present & F_AMBIENT) s->ambient = f->ambient;
}

_Static_assert(sizeof(NmState) % 4 == 0, "NmState is whole words");

/* The NM_STATE of the walk's state now, unless the stream holds the same last. */
static void nat_send(void)
{
    NmState s;
    uint32_t context = port_gx_native_context();
    uint8_t *to;

    if (nat.material_stale) nat_material_state();
    s = nat.state;
    s.opcode = NM_STATE;
    s.given = (uint8_t)((port_gx_native_pending & NAT_TEXTURE ? NM_GIVEN_TEXTURE : 0) |
                        (port_gx_native_pending & NAT_BLEND ? NM_GIVEN_BLEND : 0));
    if (!(s.given & NM_GIVEN_TEXTURE)) s.mode0 = s.mode1 = s.image0 = s.image3 = s.tlut = s.ci = 0;
    if (!(s.given & NM_GIVEN_BLEND)) s.cmode0 = 0;
    if (nat.context == context) {
        const WriteWord *a = (const WriteWord *)(const void *)&s, *b = (const WriteWord *)(const void *)&nat.sent;
        uint32_t d = 0;
        unsigned i;
        for (i = 0; i < sizeof s / 4; i++) d |= a[i] ^ b[i];
        if (!d) return;
    }
    if (port_gx_native_ready_now()) {
        to = port_gx_native_open(sizeof s);
        if (!to) {
            nat.context = ~0u;
            return;
        }
        memcpy(to, &s, sizeof s);
        port_gx_native_close(sizeof s);
    } else {
        port_gx_list_write((const uint8_t *)&s, sizeof s);
    }
    nat.sent = s;
    nat.context = context;
    nat.states++;
}

/* ninja_native.c's port_nm_strips, about to write a draw made with the walk's state (NM_NATIVE_STATE): not before, so
 * a batch that is not drawn (the screen shows nothing of it) sends no state either. */
void port_nm_state_send(void)
{
    nat_send();
}

/* set_blend */
static void walk_blend(uint32_t mode)
{
    PortGxWrite w[1];

    if (be32(_nj_control_3d_flag_) & 0x8000) mode = be32(lbl_80347EE0);
    put_be16(lbl_803457A8 + 0x24, (uint16_t)((mode >> 11) & 7));
    put_be16(lbl_803457A8 + 0x26, (uint16_t)((mode >> 8) & 7));

    port_nj_blend_writes(w, mode);
    walk.blends++;
    if (nat_ready()) {
        nat.blend = w[0];
        nat.state.cmode0 = w[0].value & NM_CMODE0_MASK;
        port_gx_native_pending |= NAT_BLEND;
        return;
    }
    nat_before(NAT_BLEND);
    walk_apply_kept(w, &blend_epoch);
}

/* fn_8029EE28 (port/guest/ninja_asm.c): a colour of floats (alpha, red, green, blue) to bytes (red, green, blue,
 * alpha), times 256, saturated and truncated. */
static uint8_t pack_color(float value)
{
    float scaled = value * 256.0f;
    if (!(scaled < 255.0f)) return 255;
    if (scaled <= 0.0f) return 0;
    return (uint8_t)scaled;
}

static void pack_argb(const float *argb, uint8_t *to)
{
    to[3] = pack_color(argb[0]);
    to[0] = pack_color(argb[1]);
    to[1] = pack_color(argb[2]);
    to[2] = pack_color(argb[3]);
}

/* fn_8029D698's colours under Ninja's constant material (control flags 0x10 or 0x30): the diffuse one replaced by it,
 * or added to it. Apart, so that the usual way does not pack the constant colour at every chunk (the compiler did). */
static __attribute__((noinline)) void colours_constant(unsigned flags, uint32_t control, const uint8_t *p, uint8_t **to)
{
    uint8_t *dif = to[0];
    float constant[4], sum[4];
    unsigned i, k;

    for (k = 0; k < 4; k++) {
        uint32_t bits = be32(_nj_constant_material_ + 4 * k);
        memcpy(&constant[k], &bits, 4);
    }
    for (i = 0; i < 3; i++) {
        if (flags & 1u << i) {
            int a = (int16_t)be16(p), b = (int16_t)be16(p + 2);
            p += 4;
            if (i == 0 && (control & 0x10)) {
                pack_argb(constant, dif);
                continue;
            }
            to[i][3] = (uint8_t)b;
            to[i][0] = (uint8_t)(b >> 8);
            to[i][1] = (uint8_t)a;
            to[i][2] = (uint8_t)(a >> 8);
            if (i == 0 && (control & 0x20)) { /* fn_8029EE50, the sum, fn_8029EE28 */
                sum[0] = (float)dif[3] * (1.0f / 256.0f) + constant[0];
                sum[1] = (float)dif[0] * (1.0f / 256.0f) + constant[1];
                sum[2] = (float)dif[1] * (1.0f / 256.0f) + constant[2];
                sum[3] = (float)dif[2] * (1.0f / 256.0f) + constant[3];
                pack_argb(sum, dif);
            }
        }
    }
}

/* fn_8029D698: the chunk's colours (the diffuse one under Ninja's constant material: replaced by it, or added to
 * it), then set_blend. */
static void colours_of(int c, const uint8_t *p, uint8_t *dif, uint8_t *amb, uint8_t *spc)
{
    unsigned flags = ((unsigned)c & 0xFF) - 0x10, i;
    uint32_t control = be32(_nj_control_3d_flag_);
    uint8_t *to[3] = {dif, amb, spc};

    if (control & 0x30) {
        colours_constant(flags, control, p, to);
    } else {
        for (i = 0; i < 3; i++) {
            if (flags & 1u << i) {
                int a = (int16_t)be16(p), b = (int16_t)be16(p + 2);
                p += 4;
                to[i][3] = (uint8_t)b;
                to[i][0] = (uint8_t)(b >> 8);
                to[i][1] = (uint8_t)a;
                to[i][2] = (uint8_t)(a >> 8);
            }
        }
    }
}

static void walk_colours(int c, const uint8_t *p, uint8_t *dif, uint8_t *amb, uint8_t *spc)
{
    if (nj_probe() == 24 && nat_ready()) return; /* a measuring aid: colours and blend not computed */
    colours_of(c, p, dif, amb, spc);
    walk_blend((uint32_t)c);
}

static int bench_c = -1, bench_v; /* the last texture chunk, for the bench (SOAL_NM_BENCH) */

/* The writes of textures met lately (SOAL_NM_TEXTURE_MEMO, default 1). port_gx_texture_writes is a function of the
 * texture object alone (the TMEM region is taken when the writes are applied): GXInitTexObj, GXInitTexObjLOD and the
 * rest made once a texture, not at every texture chunk. */
#define TEXTURE_MEMO 64
static struct {
    PortGxTexture t;
    PortGxWrite w[8];
    unsigned n;
} texture_memo[TEXTURE_MEMO];
static int texture_memo_on = -1;
typedef uint32_t __attribute__((may_alias)) MemoWord;

/* The texture's writes into `w`, or a memo's: where they are, and their count in `*n`. */
static const PortGxWrite *texture_writes(PortGxWrite *w, const PortGxTexture *t, unsigned *n)
{
    const MemoWord *a = (const MemoWord *)(const void *)t, *b;
    uint32_t h, d = 0, i;

    if (texture_memo_on < 0) texture_memo_on = port_setting_number("SOAL_NM_TEXTURE_MEMO", 1) != 0;
    if (!texture_memo_on) {
        *n = port_gx_texture_writes(w, t);
        return w;
    }
    h = ((uint32_t)(uintptr_t)t->image >> 5 ^ t->tlut ^ (uint32_t)t->wrap_s << 3 ^ (uint32_t)t->wrap_t << 6 ^
         (uint32_t)t->min_filter << 9) & (TEXTURE_MEMO - 1);
    b = (const MemoWord *)(const void *)&texture_memo[h].t;
    for (i = 0; i < sizeof *t / 4; i++) d |= a[i] ^ b[i]; /* nj_texture cleared the padding */
    if (!d && texture_memo[h].n) {
        *n = texture_memo[h].n;
        return texture_memo[h].w;
    }
    *n = port_gx_texture_writes(w, t);
    if (*n <= 8) {
        memcpy(&texture_memo[h].t, t, sizeof *t);
        memcpy(texture_memo[h].w, w, *n * sizeof *w);
        texture_memo[h].n = *n;
    }
    return w;
}

/* The texture each map was given last (SOAL_NM_MAP_MEMO, default 1): a texture's writes for the map it was given
 * last are not applied again when no texture was loaded by the GX library since (port_gx_texture_loads: its
 * GXLoadTexObjPreLoaded and GXLoadTlut) and the registers still hold them (port_gx_memo_epoch); the walk's other
 * writes (materials, blends, other maps) leave the map's registers alone. With each map's own TMEM region
 * (GXInit.c) the writes of a texture loaded again are the same. The shadow is as an apply leaves it, but for the
 * flush primitive's flag, cleared as a raster write clears it. */
static struct {
    PortGxWrite w[8];
    unsigned n;
    uint32_t epoch, loads;
} map_memo[8];
static int map_memo_on = -1;

int port_gx_region_by_map(void); /* GXInit.c: else a texture's TMEM registers change at every load */

static int map_kept(unsigned map, const PortGxWrite *w, unsigned n)
{
    if (map_memo_on < 0) map_memo_on = port_setting_number("SOAL_NM_MAP_MEMO", 1) != 0 && port_gx_region_by_map();
    if (!map_memo_on || map_memo[map].n != n || map_memo[map].epoch == ~0u || map_memo[map].epoch != port_gx_memo_epoch() ||
        map_memo[map].loads != port_gx_texture_loads || !writes_same(map_memo[map].w, w, n)) {
        return 0;
    }
    port_gx_raster_written();
    walk.textures_kept++;
    return 1;
}

static void map_set(unsigned map, const PortGxWrite *w, unsigned n, int applied)
{
    map_memo[map].epoch = applied && n <= 8 ? port_gx_memo_epoch() : ~0u;
    map_memo[map].n = n <= 8 ? n : 0;
    if (n <= 8) memcpy(map_memo[map].w, w, n * sizeof *w);
    map_memo[map].loads = port_gx_texture_loads;
}

/* -- the walk's textures and materials remembered by their inputs (SOAL_NM_CHUNK_MEMO, default 1) -----------------
 * With the walk's state kept from the GX library (SOAL_NM_PICA), a texture chunk's writes and the state's fields of map
 * 0, and a strip material's writes and fields, are made once for each set of inputs they are made from, and taken from
 * here after. A texture's inputs: the words of guest memory nj_texture reads (the texture's entry and memory, Ninja's
 * LOD settings the game's callback has just stored, the palettes' addresses), the chunk's wrap bits and the index's
 * filter bits. A material's: its arguments, the light table's channel controls and ambient scale, and Ninja's alpha
 * compare settings, counted by port_nj_alpha_epoch (fn_8029CE6C and fn_8029CEA4 alone write them). A palette's
 * register depends on the GX library's palette regions: made again at each use. The kept writes (nat.texture,
 * nat.material, nat.fields) may point into these tables: a slot given to other inputs is first copied out of them. */
typedef uint32_t __attribute__((may_alias)) GuestWord;
extern uint32_t port_nj_alpha_epoch; /* ninja_native.c */
#define TEXTURE_KEYS 16
#define CHUNK_TEXTURES 256
#define MATERIAL_KEYS 10
#define CHUNK_MATERIALS 64
enum { T_MODE0 = 1, T_MODE1 = 2, T_IMAGE0 = 4, T_IMAGE3 = 8 };
static struct {
    uint32_t key[TEXTURE_KEYS];
    PortGxWrite w[8];
    uint8_t n, ci, tlut_at, present; /* tlut_at: the last palette write, 0xFF for none; present: T_ bits */
    uint32_t mode0, mode1, image0, image3;
} chunk_textures[CHUNK_TEXTURES];
static struct {
    uint32_t key[MATERIAL_KEYS];
    PortGxWrite w[24];
    unsigned n;
    NmFields f;
} chunk_materials[CHUNK_MATERIALS];
static int chunk_memo_on = -1;
static uint32_t chunk_counts[4]; /* textures taken, made; materials taken, made */

static int chunk_memo(void)
{
    if (chunk_memo_on < 0) {
        chunk_memo_on = port_setting_number("SOAL_NM_CHUNK_MEMO", 1) != 0;
        if (chunk_memo_on) port_log("Ninja walk: textures and materials remembered by their inputs (SOAL_NM_CHUNK_MEMO)");
    }
    return chunk_memo_on;
}

/* The texture writes `w` kept for map 0, with the state's fields of map 0 from them (as each texture chunk did). */
static void texture_kept(const PortGxWrite *w, unsigned n, unsigned ci)
{
    NmState *s = &nat.state;
    unsigned i;

    nat.texture = w;
    nat.texture_n = n;
    s->tlut = 0;
    s->ci = ci;
    for (i = 0; i < n; i++) {
        const PortGxWrite *x = &w[i];
        if (x->kind == PORT_GX_BP) {
            switch (x->reg) {
            case 0x80: s->mode0 = x->value; break;
            case 0x84: s->mode1 = x->value; break;
            case 0x88: s->image0 = x->value; break;
            case 0x94: s->image3 = x->value; break;
            default: break;
            }
        } else if (x->kind == PORT_GX_TLUT) {
            PortGxRegister r[1];
            port_gx_tlut_registers(x->reg, x->value, r, 0);
            s->tlut = r[0].value & 0xFFFFFF;
        }
    }
    port_gx_native_pending |= NAT_TEXTURE;
}

/* walk_texture's texture object and writes for chunk word `c`, index `v`, the texture's entry `ref` and memory `mem`:
 * kept for map 0 from the table (made there first if new). 0 when they cannot be (the setting off, more than 8 writes):
 * the caller makes them. */
static int chunk_texture(uint32_t c, uint32_t v, const uint8_t *ref, const uint8_t *mem)
{
    const GuestWord *body = (const GuestWord *)(const void *)(mem + 4);
    const GuestWord *state = (const GuestWord *)(const void *)lbl_803457A8;
    uint32_t key[TEXTURE_KEYS], d = 0, i;
    NmState *s = &nat.state;
    unsigned h;

    if (!chunk_memo()) return 0;
    key[0] = (uint32_t)(uintptr_t)ref;
    key[1] = (uint32_t)(uintptr_t)mem;
    key[2] = ((const GuestWord *)(const void *)ref)[2];            /* the palette's key (ref + 8) */
    key[3] = body[0], key[4] = body[3], key[5] = body[4];         /* format; mipmap size and width; height */
    key[6] = body[6], key[7] = body[7];                           /* flags, data */
    key[8] = (c & 0xF000) | (v & 0xC000) >> 14;                   /* wrap, filter */
    key[9] = state[1], key[10] = state[2], key[11] = state[5];    /* LOD: 0x06, 0x08, 0x0A; 0x14 */
    key[12] = *(const GuestWord *)(const void *)lbl_80346A20, key[13] = *(const GuestWord *)(const void *)lbl_80346A24;
    key[14] = *(const GuestWord *)(const void *)lbl_80346A28, key[15] = *(const GuestWord *)(const void *)lbl_80347F3C;
    h = ((key[0] ^ key[1] >> 4) * 0x9E3779B1u ^ key[8] * 0x85EBCA6Bu) >> 24;
    for (i = 0; i < TEXTURE_KEYS; i++) d |= chunk_textures[h].key[i] ^ key[i];
    if (d || !chunk_textures[h].n) {
        PortGxTexture t;
        PortGxWrite w[8];
        unsigned n;
        const PortGxWrite *writes;
        uint8_t present = 0, tlut_at = 0xFF;

        nj_texture(&t, c, v);
        writes = texture_writes(w, &t, &n);
        if ((t.map & 7) != 0 || !n || n > 8) return 0;
        if (nat.texture == chunk_textures[h].w) { /* the slot's writes are kept: out of it first */
            memcpy(nat.texture_buf, chunk_textures[h].w, nat.texture_n * sizeof *nat.texture_buf);
            nat.texture = nat.texture_buf;
        }
        memcpy(chunk_textures[h].key, key, sizeof key);
        memcpy(chunk_textures[h].w, writes, n * sizeof *writes);
        chunk_textures[h].n = (uint8_t)n;
        chunk_textures[h].ci = (uint8_t)t.ci;
        for (i = 0; i < n; i++) {
            const PortGxWrite *x = &writes[i];
            if (x->kind == PORT_GX_BP) {
                switch (x->reg) {
                case 0x80: chunk_textures[h].mode0 = x->value, present |= T_MODE0; break;
                case 0x84: chunk_textures[h].mode1 = x->value, present |= T_MODE1; break;
                case 0x88: chunk_textures[h].image0 = x->value, present |= T_IMAGE0; break;
                case 0x94: chunk_textures[h].image3 = x->value, present |= T_IMAGE3; break;
                default: break;
                }
            } else if (x->kind == PORT_GX_TLUT) {
                tlut_at = (uint8_t)i;
            }
        }
        chunk_textures[h].present = present;
        chunk_textures[h].tlut_at = tlut_at;
        chunk_counts[1]++;
    } else {
        chunk_counts[0]++;
    }
    nat.texture = chunk_textures[h].w;
    nat.texture_n = chunk_textures[h].n;
    s->ci = chunk_textures[h].ci;
    if (chunk_textures[h].present & T_MODE0) s->mode0 = chunk_textures[h].mode0;
    if (chunk_textures[h].present & T_MODE1) s->mode1 = chunk_textures[h].mode1;
    if (chunk_textures[h].present & T_IMAGE0) s->image0 = chunk_textures[h].image0;
    if (chunk_textures[h].present & T_IMAGE3) s->image3 = chunk_textures[h].image3;
    s->tlut = 0;
    if (chunk_textures[h].tlut_at != 0xFF) {
        const PortGxWrite *x = &chunk_textures[h].w[chunk_textures[h].tlut_at];
        PortGxRegister r[1];
        port_gx_tlut_registers(x->reg, x->value, r, 0);
        s->tlut = r[0].value & 0xFFFFFF;
    }
    port_gx_native_pending |= NAT_TEXTURE;
    return 1;
}

/* walk_material's writes of a textured strip material (port_nj_material_writes' arguments) kept from the table, as
 * material_take would keep them (made there first if new). 0 when they cannot be: the caller makes them. */
static int chunk_material(int tex, int alpha, int ambient, uint32_t colors)
{
    const GuestWord *chan = (const GuestWord *)(const void *)(lbl_80344DE0 + 0x30C);
    uint32_t key[MATERIAL_KEYS], d = 0, i;
    unsigned h;

    if (!chunk_memo()) return 0;
    key[0] = colors;
    key[1] = (uint32_t)(tex != 0) | (uint32_t)(alpha != 0) << 1 | (uint32_t)(ambient != 0) << 2 |
             (uint32_t)(be16(lbl_803457A8 + 0x2A) == 1) << 3;
    for (i = 0; i < 6; i++) key[2 + i] = chan[i];                           /* 0x30C-0x320 */
    key[8] = *(const GuestWord *)(const void *)(lbl_80344DE0 + 0x33C);     /* the ambient scale */
    key[9] = port_nj_alpha_epoch;
    h = (colors * 0x9E3779B1u ^ key[1] * 0x85EBCA6Bu ^ key[2] ^ key[9] << 7) >> 26;
    for (i = 0; i < MATERIAL_KEYS; i++) d |= chunk_materials[h].key[i] ^ key[i];
    if (d || !chunk_materials[h].n) {
        PortGxWrite w[64];
        unsigned n = port_nj_material_writes(w, tex, alpha, ambient, colors);
        if (!n || n > 24) return 0;
        if (nat.material == chunk_materials[h].w) { /* the slot's writes are kept: out of it first */
            memcpy(nat.material_buf, chunk_materials[h].w, nat.material_n * sizeof *nat.material_buf);
            nat.material = nat.material_buf;
        }
        if (nat.fields == &chunk_materials[h].f) {
            nat.fields_buf = chunk_materials[h].f;
            nat.fields = &nat.fields_buf;
        }
        memcpy(chunk_materials[h].key, key, sizeof key);
        memcpy(chunk_materials[h].w, w, n * sizeof *w);
        chunk_materials[h].n = n;
        fields_of(&chunk_materials[h].f, chunk_materials[h].w, n);
        chunk_counts[3]++;
    } else {
        chunk_counts[2]++;
    }
    /* material_take's way for a textured one kept from the GX library */
    nat.material = chunk_materials[h].w;
    nat.material_n = chunk_materials[h].n;
    nat.fields = &chunk_materials[h].f;
    nat.material_stale = 1;
    port_gx_native_pending |= NAT_MATERIAL;
    nat.material_native = 1;
    return 1;
}

/* fn_8029D0F4 */
void port_gx_tlut_load(unsigned char *out, void *lut, unsigned fmt, unsigned entries, unsigned name); /* GXTexture.c */

/* Palette loads of the walk's textures (SOAL_NM_PALETTES, default 1): fn_8029D0F4's GXInitTlutObj and GXLoadTlut made
 * here, their register writes put where the walk's state goes (the ring, or the display list being recorded), before
 * the texture that uses the palette, as there. GXLoadTlut would first give the GX library the state the walk keeps from
 * it (GX_NATIVE_SYNC); none of it needs that: the texture kept until now is replaced by this one before anything sees
 * it, and the rest does not depend on palettes. */
static int palettes_on = -1;
static int walk_palettes(void)
{
    if (palettes_on < 0) {
        palettes_on = port_setting_number("SOAL_NM_PALETTES", 1) != 0;
        if (palettes_on) port_log("Ninja walk: palettes loaded in host code (SOAL_NM_PALETTES)");
    }
    return palettes_on;
}

static void walk_texture(int c, int v)
{
    static const uint8_t filters[3][4][2] = {
        {{2, 0}, {3, 1}, {2, 1}, {3, 1}}, {{2, 0}, {3, 1}, {4, 1}, {5, 1}}, {{0, 0}, {1, 1}, {0, 0}, {0, 0}}};
    uint8_t *state = lbl_803457A8;
    const uint8_t *list = guest(be32(state + 0x44));
    const uint8_t *ref = guest(be32(guest(be32(list)) + ((unsigned)v & 0x1FFF) * 12 + 8));
    const uint8_t *mem = guest(be32(ref + 0x0C));
    uint32_t flags = be32(mem + 4 + 0x18), filter = ((uint32_t)(uint16_t)v >> 1) & 0x6000, callback;
    unsigned wrap_s = c & 0x2000 ? 0 : c & 0x8000 ? 2 : 1, wrap_t = c & 0x1000 ? 0 : c & 0x4000 ? 2 : 1;
    const uint8_t *f;
    PortGxTexture t;
    PortGxWrite w[8];
    int way = 0;

    walk.textures++;
    if (nj_probe() == 24 && nat.texture_n && nat_ready()) { /* a measuring aid: the texture not computed */
        port_gx_native_pending |= NAT_TEXTURE;
        return;
    }
    bench_c = c, bench_v = v;
    if ((flags & 0x40000000) && be32(lbl_80346A2C)) { /* with its palette's load */
        way = walk_palettes() && chunk_memo() && nat_ready() ? port_gx_native_way_now() : 0;
        if (!way) {
            fn_8029D0F4(c, (int16_t)v);
            walk.textures_ninja++;
            return;
        }
    }
    if (be16(state + 0x18) != filter) put_be16(state + 0x18, (uint16_t)filter);
    put_be32(state + 0x48, be16(state + 0x20) != wrap_t || be16(state + 0x1E) != wrap_s ? 0xFFFFFFFFu : be32(mem));
    put_be32(state + 0x4C, be32(ref + 0x08));
    if (way) { /* fn_8029D0F4's palette load, here as there */
        const uint8_t *body = mem + 4;
        int c8 = body[3] == 9; /* GX_TF_C8 */
        uint8_t bytes[20];
        port_gx_tlut_load(bytes, (void *)guest(be32(body + 0x1C)), be32(body + 0x08), c8 ? 0x100 : 0x10,
                          be32(c8 ? lbl_80346A20 : lbl_80347F3C));
        if (way == 1) port_gx_write(bytes, sizeof bytes);
        else port_gx_list_write(bytes, sizeof bytes);
        walk.palettes++;
    }
    callback = be32(lbl_80347F78);
    if (callback) ((void (*)(int32_t))(uintptr_t)callback)((int32_t)(((uint32_t)c >> 8) & 0xF));
    f = filters[flags >> 31 ? (flags & 0x40000000 ? 0 : 1) : 2][filter >> 13];
    put_be16(state + 0x1A, f[0]);
    put_be16(state + 0x1C, f[1]);
    if (nat_ready() && chunk_texture((uint32_t)c, (uint32_t)(uint16_t)v, ref, mem)) return; /* kept (above) */
    nj_texture(&t, (uint32_t)c, (uint16_t)v);
    {
        unsigned n;
        const PortGxWrite *writes = texture_writes(w, &t, &n);
        if ((t.map & 7) == 0 && n <= 8 && nat_ready()) { /* kept from the GX library (above) */
            memcpy(nat.texture_buf, writes, n * sizeof *writes);
            texture_kept(nat.texture_buf, n, t.ci);
            return;
        }
        if ((t.map & 7) == 0) nat_before(NAT_TEXTURE);
        if (map_kept(t.map & 7, writes, n)) return;
        map_set(t.map & 7, writes, n, walk_apply(writes, n));
    }
}

double port_sys_seconds(void);
static void walk_material(int kind, unsigned n, int tex, int alpha, uint32_t ambf, uint8_t *amb, uint8_t *dif);

/* A measuring aid (SOAL_NM_BENCH=1): once, at retrace 4200, in a strip chunk's material with the typed way open, the
 * time of 10000 runs of each part of the walk, logged in nanoseconds a run. The pictures are those of the walk. */
static void walk_bench(int kind, unsigned n, int tex, int alpha, uint32_t ambf, uint8_t *amb, uint8_t *dif)
{
    static int on = -1, done;
    PortGxWrite w[64], tw[8], bw[1];
    PortGxTexture tex_object;
    unsigned count = 0, tcount = 0, i;
    uint32_t colors = (uint32_t)amb[0] << 24 | (uint32_t)amb[1] << 16 | (uint32_t)amb[2] << 8 | dif[3];
    uint32_t callback = be32(lbl_80347F78), mode = be16(lbl_803457A8 + 0x22);
    double t[10];

    if (on < 0) on = port_setting_number("SOAL_NM_BENCH", 0) != 0;
    if (!on || done || port_frame < 4200 || !port_gx_registers_ready_now() || bench_c < 0) return;
    done = 1;
    t[0] = port_sys_seconds();
    for (i = 0; i < 10000; i++) count = port_nj_material_writes(w, tex, alpha, ambf != 0, colors);
    t[1] = port_sys_seconds();
    for (i = 0; i < 10000; i++) port_gx_apply(w, count);
    t[2] = port_sys_seconds();
    for (i = 0; i < 10000; i++) {
        nj_texture(&tex_object, (uint32_t)bench_c, (uint16_t)bench_v);
        tcount = port_gx_texture_writes(tw, &tex_object);
    }
    t[3] = port_sys_seconds();
    for (i = 0; i < 10000; i++) port_gx_apply(tw, tcount);
    t[4] = port_sys_seconds();
    for (i = 0; i < 10000; i++) {
        if (callback) ((void (*)(int32_t))(uintptr_t)callback)((int32_t)(((uint32_t)bench_c >> 8) & 0xF));
    }
    t[5] = port_sys_seconds();
    for (i = 0; i < 10000; i++) port_nj_blend_writes(bw, mode);
    t[6] = port_sys_seconds();
    for (i = 0; i < 10000; i++) port_gx_apply(bw, 1);
    t[7] = port_sys_seconds();
    for (i = 0; i < 10000; i++) walk_texture(bench_c, bench_v);
    t[8] = port_sys_seconds();
    for (i = 0; i < 10000; i++) walk_material(kind, n, tex, alpha, ambf, amb, dif);
    t[9] = port_sys_seconds();
    port_log("Ninja walk bench (ns a run): material writes %.0f (%u), applied %.0f; texture writes %.0f (%u), applied "
             "%.0f; LOD callback %.0f; blend writes %.0f, applied %.0f; walk_texture %.0f, walk_material %.0f",
             (t[1] - t[0]) * 1e5, count, (t[2] - t[1]) * 1e5, (t[3] - t[2]) * 1e5, tcount, (t[4] - t[3]) * 1e5,
             (t[5] - t[4]) * 1e5, (t[6] - t[5]) * 1e5, (t[7] - t[6]) * 1e5, (t[8] - t[7]) * 1e5, (t[9] - t[8]) * 1e5);
}

static int material_take(const PortGxWrite *w, unsigned count, int tex, int native, int whole);

/* fn_80287610's material of a strip chunk */
static void walk_material(int kind, unsigned n, int tex, int alpha, uint32_t ambf, uint8_t *amb, uint8_t *dif)
{
    PortGxWrite local[64], *w = local;
    unsigned count;
    int lights = be32(lbl_80344DE0) != 0, native = tex && nat_ready();

    walk.materials++;
    nat_owner(0);
    if (nj_probe() == 24 && tex && nat.material_n && !lights && nat_ready()) { /* a measuring aid */
        nat.material_native = 1;
        port_gx_native_pending |= NAT_MATERIAL;
        return;
    }
    if (native && !lights &&
        chunk_material(tex, alpha, ambf != 0,
                       (uint32_t)amb[0] << 24 | (uint32_t)amb[1] << 16 | (uint32_t)amb[2] << 8 | dif[3])) {
        return;
    }
    /* kept from the GX library: made where they are kept, unless Ninja's calls below may give the GX library the
     * material kept until now first */
    if (native && !lights) w = nat.material_buf;
    count = port_nj_material_writes(w, tex, alpha, ambf != 0,
                                    (uint32_t)amb[0] << 24 | (uint32_t)amb[1] << 16 | (uint32_t)amb[2] << 8 | dif[3]);
    if (lights) { /* the light table changed: Ninja loads the lights (and sets the colours) */
        fn_802A7D74(ambf | 2, 0, amb, 0, dif);
        walk.lights++;
        native = tex && nat_ready();
    }
    switch (material_take(w, count, tex, native, 1)) {
    case 2: walk_bench(kind, n, tex, alpha, ambf, amb, dif); return;
    case 1: return;
    default: break;
    }
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTexGens(1);
    fn_8029D8B0(lbl_80344DE0, (int16_t)kind, (int32_t)n, 1);
    if (tex) fn_8029AA14(alpha); else fn_80299BD8(alpha);
    fn_802A7D74(ambf | 2, 0, amb, 0, dif);
}

/* A strip material's writes taken: kept from the GX library (a textured one, SOAL_NM_PICA: `native`), or kept as the
 * last applied (the memo), or applied. 2 applied now, 1 kept, 0 when they cannot be: the caller makes Ninja's calls
 * then. `whole`: the writes have every value a state takes from a material (fn_80287610's; fn_80287F00's leave the
 * channel's colours as they were, so the material before must have given the state its own first). */
static int material_take(const PortGxWrite *w, unsigned count, int tex, int native, int whole)
{
    nat.material_native = 0;
    if (tex && native) { /* kept from the GX library (above); the state's values from it when one is sent */
        if (!whole && nat.material_stale && w != nat.material_buf) nat_material_state();
        if (w != nat.material_buf) memcpy(nat.material_buf, w, count * sizeof *w);
        nat.material = nat.material_buf;
        nat.fields = NULL;
        nat.material_n = count;
        nat.material_stale = 1;
        port_gx_native_pending |= NAT_MATERIAL;
        nat.material_native = 1;
        return 1;
    }
    nat_before(NAT_MATERIAL);
    if (memo_same(w, count)) {
        walk.materials_kept++;
        return 1;
    }
    if (nj_probe() == 22 || port_gx_apply(w, count)) {
        memo_set(w, count);
        return 2;
    }
    memo.valid = 0;
    walk.materials_ninja++;
    return 0;
}

static void walk_cull(uint32_t mode)
{
    PortGxWrite w[1];
    uint32_t hardware = mode == 1 ? 2 : mode == 2 ? 1 : mode;

    put(w, PORT_GX_GENMODE, 0, hardware << 14, 3u << 14);
    if (nat_ready()) { /* kept from the GX library (above) */
        nat.cull = w[0];
        nat.state.cull = (uint8_t)hardware;
        port_gx_native_pending |= NAT_CULL;
        return;
    }
    nat_before(NAT_CULL);
    walk_apply_kept(w, &cull_epoch);
}

/* fn_802A49F4(p, data, cnt, 1, kind) */
static void walk_strips(const uint8_t *p, void *data, int cnt, int kind)
{
    uint32_t hdr = (uint32_t)cnt, skip = (hdr >> 14) & 3, pass = be32(lbl_80347E20) % 5, front, back, drawn;
    int flip;

    hdr &= 0x3FFF;
    if (port_ninja_strips() && port_nm_active()) {
        front = be32(lbl_803008C0 + 4 * (5 + pass)); /* [side 1][pass] */
        back = be32(lbl_80300898 + 4 * (5 + pass));
        flip = front != back;
        if (!flip || ((front ^ back) == 3 && front != 0 && back != 0)) {
            const uint8_t *done;
            int native;
            walk_cull(front);
            native = nat.material_native && (port_gx_native_pending & NAT_MATERIAL) && nat_ready();
            /* the state itself goes with the draw (port_nm_state_send): none for a batch that is not drawn */
            nat.hold = native;
            port_nm_draw_flags = native ? NM_NATIVE_STATE : 0;
            done = port_nm_strips(kind == 0x41 ? 2 : 3, hdr, p, skip, flip);
            nat.hold = 0;
            port_nm_draw_flags = 0;
            if (done) {
                if (native) nat.draws++;
                else nat.gx_draws++;
                drawn = port_nm_strip_result();
                if ((drawn >> 31) && flip) walk_cull(back);
                put_be32(lbl_80347EF0, be32(lbl_80347EF0) + (drawn & 0x7FFFFFFF));
                walk.strips++;
                return;
            }
        }
    }
    fn_802A49F4((int16_t *)p, data, cnt, 1, (float)kind);
    walk.strips_ninja++;
}

/* fn_80287610's untextured strips: Ninja's own calls, as there (their material is not encoded yet). */
static void walk_untextured(const uint8_t *p, void *data, int cnt, int kind, unsigned n, unsigned type, int alpha,
                            uint32_t ambf, uint8_t *amb, uint8_t *dif)
{
    int16_t *strips = (int16_t *)p;

    walk.untextured++;
    if (type == 0x2A && fn_8029CFF0()) {
        fn_802A7D74(ambf | 2, 0, amb, 0, dif);
        fn_8029D8B0(lbl_80344DE0, (int16_t)kind, 0x29, 1);
        fn_8029CF04();
        fn_80299FC8(alpha);
        fn_802A33EC(strips, data, (uint32_t)cnt, 1);
        return;
    }
    GXSetNumTexGens(0);
    fn_8029D8B0(lbl_80344DE0, (int16_t)kind, (int32_t)n, 1);
    fn_8029A1C8(alpha);
    fn_802A7D74(ambf | (type == 0x29 ? 1 : 4), 0, amb, 0, dif);
    if (type == 0x29) fn_802A2F84(strips, data, (uint32_t)cnt, 1);
    else fn_802A35F0(strips, data, (uint32_t)cnt, 1);
}

/* draw_model's fn_80287610(p, n, data): 1 when walked here, 0 for the faithful way. */
int port_nm_walk(int16_t *list, int32_t n, void *data)
{
    uint8_t dif[4] = {0xFF, 0xFF, 0xFF, 0xFF}, spc[4] = {0, 0, 0, 0}, amb[4] = {0, 0, 0, 0};
    const uint8_t *p = (const uint8_t *)list;
    unsigned type = (unsigned)n & 0xFF;
    int kept_t = 0, kept_c = 0, kept_v = 0; /* the texture chunk met last, not made yet (texture_droppable) */

    static int announced;
    if (!announced) {
        announced = 1;
        walk.since = port_frame;
        if (port_nm_walking()) port_log("Ninja's poly lists walked in host code (SOAL_NM_WALK)");
    }
    if (!walking) return 0;
    if (port_frame - walk.since >= 600) walk_log();
    if (!port_gx_registers_ready_now()) {
        if (!port_gx_recording_now()) {
            walk.faithful++;
            walk.why[0]++;
            return 0;
        }
        walk.recording++;
    }
    {
        /* the list's own answer, kept by the model's entry while its bytes are those it was converted from */
        uint32_t *note = port_nm_walk_note(p, 0);
        int why;
        if (note && (*note >> 31) && (*note >> 8 & 0xFF) == type) {
            why = (int)(*note & 0xFF);
        } else {
            why = unwalkable(p, type);
            if (note) *note = 0x80000000u | type << 8 | (unsigned)why;
        }
        if (why) {
            walk.faithful++;
            walk.why[why]++;
            return 0;
        }
    }
    walk.lists++;
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF) {
            if (kept_t) walk_texture(kept_c, kept_v);
            break;
        }
        if (kind < 8) {
            unsigned slot = 4 * (((unsigned)c >> 8) & 0xFF);
            if ((kind == 4 || kind == 5) && kept_t) {
                walk_texture(kept_c, kept_v);
                kept_t = 0;
            }
            if (kind == 1) walk_blend((uint32_t)c);
            if (kind == 4) { /* the rest of the list kept, to be walked at a chunk 5 */
                put_be32(lbl_803458A8 + slot, (uint32_t)(uintptr_t)p);
                put_be32(lbl_80347F24, be32(lbl_80347F24) + 1);
                return 1;
            }
            if (kind == 5) {
                int16_t *kept = (int16_t *)(uintptr_t)be32(lbl_803458A8 + slot);
                NmKeptSave save;
                walk.kept++;
                port_nm_kept_begin(&save, (const uint8_t *)kept, type);
                if (!port_nm_walk(kept, n, data)) fn_80287610(kept, n, data);
                port_nm_kept_end(&save);
                put_be32(lbl_80347F24, be32(lbl_80347F24) - 1);
            }
        } else if (kind < 0x10) {
            if (kept_t) { /* replaced before anything used it */
                if (texture_droppable(kept_v)) walk.textures_replaced++;
                else walk_texture(kept_c, kept_v);
            }
            kept_t = 1, kept_c = c, kept_v = (int16_t)be16(p);
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            int length = (int16_t)be16(p);
            p += 2;
            walk_colours(c, p, dif, amb, spc);
            p += 2 * length;
        } else {
            unsigned size = be16(p);
            int cnt = (int16_t)be16(p + 2), fl, tex, alpha;
            uint32_t pass = be32(lbl_80347E20), ambf;
            p += 4;
            if (be32(_nj_control_3d_flag_) & 0x800) {
                c = (int16_t)(((uint32_t)c & be32(_nj_constant_attr_and_)) | be32(_nj_constant_attr_or_));
            }
            fl = (c >> 8) & 0x2A;
            put_be32(lbl_80347EA0, (uint32_t)(fl & 0x20));
            tex = fl & 2;
            alpha = (fl & 8) != 0;
            if (alpha ? pass == 1 : pass == 2 || pass == 3 || pass == 4) {
                p += 2 * (size - 1);
                continue;
            }
            ambf = fl & 4 ? 0x300 : 0;
            if (kept_t) {
                walk_texture(kept_c, kept_v);
                kept_t = 0;
            }
            put_be32(lbl_80347FB4, 1); /* fn_802A8F40(1) */
            if ((kind == 0x41 || kind == 0x42) && type == 0x29) {
                walk_material((int)kind, (unsigned)n, tex, alpha, ambf, amb, dif);
                walk_strips(p, data, cnt, (int)kind);
            } else if (kind == 0x40 && (type == 0x29 || type == 0x2A)) {
                walk_untextured(p, data, cnt, (int)kind, (unsigned)n, type, alpha, ambf, amb, dif);
            }
            p += 2 * (size - 1);
        }
    }
    return 1;
}

/* draw_model's lists of a model the screen shows nothing of (ninja_native.c port_nm_model_hidden), for draw mode
 * `mode` (lbl_80346A50, which says the walks and their passes: 1 pass 0, 2 pass 1, 3 pass 2, 4 passes 3 then 4, 5 pass
 * 3, 6 pass 4): only what those walks would leave for what comes after, the strips not drawn. That is the last blend
 * (of a chunk 1 or of colours), the last texture chunk, the material and culling of the last strip a pass draws (a
 * strip's material goes to the GX library's registers when it is not textured, and the walk's state takes the rest
 * from them), the pass, lbl_80347EA0 (the last strip chunk's flag 0x20) and fn_802A8F40(1) when some strip is drawn
 * (a display list being recorded that draws nothing is dropped, its state writes with it). 1 when done so; 0, nothing
 * changed, for the whole walk: a list port_nm_walk would decline or walk faithfully, kept lists (chunks 4 and 5),
 * untextured strips (Ninja's own calls) or strips whose two sides are culled otherwise (their culling follows the
 * draw). */
void port_gx_vertex_kept(void); /* GXGeometry.c */

int port_nm_walk_hidden(int16_t *list, int32_t n, int32_t mode)
{
    static const uint8_t first[7] = {0, 0, 1, 2, 3, 3, 4}, last[7] = {0, 0, 1, 2, 4, 3, 4};
    const uint8_t *texture = NULL;
    uint8_t dif[4], amb[4], spc[4], mdif[4], mamb[4];
    uint32_t blend = 0, flag = 0, pass, front = 0;
    unsigned type = (unsigned)n & 0xFF;
    int blended = 0, strips = 0, drawn = 0, material = 0, mkind = 0, mtex = 0, malpha = 0;
    uint32_t mambf = 0;

    if (walking <= 0) return 0;
    if (mode < 1 || mode > 6) return 1; /* no walk at all */
    if (!port_gx_registers_ready_now() && !port_gx_recording_now()) return 0;
    {
        uint32_t *note = port_nm_walk_note((const uint8_t *)list, 0);
        if (!note || !(*note >> 31) || (*note >> 8 & 0xFF) != type || (*note & 0xFF)) return 0;
    }
    for (pass = first[mode]; pass <= last[mode]; pass++) {
        const uint8_t *p = (const uint8_t *)list;
        memset(dif, 0xFF, 4), memset(amb, 0, 4), memset(spc, 0, 4);
        for (;;) {
            int c = (int16_t)be16(p);
            unsigned kind = (unsigned)c & 0xFF;
            if (c == 0xFF) break;
            if (kind < 8) {
                if (kind == 1) blend = (uint32_t)c, blended = 1;
                if (kind == 4 || kind == 5) return 0;
                p += 2;
            } else if (kind < 0x10) {
                texture = p;
                p += 4;
                if (be16(p) & 0x18) p += 16;
            } else if (kind < 0x40) { /* colours, then set_blend with the chunk's word (walk_colours) */
                colours_of(c, p + 4, dif, amb, spc);
                blend = (uint32_t)c, blended = 1;
                p += 4 + 2 * (unsigned)(int16_t)be16(p + 2);
            } else {
                int fl;
                if (be32(_nj_control_3d_flag_) & 0x800) {
                    c = (int16_t)(((uint32_t)c & be32(_nj_constant_attr_and_)) | be32(_nj_constant_attr_or_));
                }
                fl = (c >> 8) & 0x2A;
                flag = (uint32_t)(fl & 0x20);
                strips = 1;
                p += 4 + 2 * (unsigned)be16(p + 2);
                if (fl & 8 ? pass == 1 : pass == 2 || pass == 3 || pass == 4) continue;
                drawn = 1;
                if (kind == 0x40 && (type == 0x29 || type == 0x2A)) return 0;
                if ((kind == 0x41 || kind == 0x42) && type == 0x29) {
                    uint32_t f = be32(lbl_803008C0 + 4 * (5 + pass)), b = be32(lbl_80300898 + 4 * (5 + pass));
                    if (f != b || !port_ninja_strips() || !port_nm_active()) return 0;
                    material = 1, mkind = (int)kind, mtex = fl & 2, malpha = (fl & 8) != 0;
                    mambf = fl & 4 ? 0x300 : 0;
                    memcpy(mdif, dif, 4), memcpy(mamb, amb, 4);
                    front = f;
                }
            }
        }
    }
    walk.hidden_lists++;
    if (blended) walk_blend(blend);
    if (texture) walk_texture((int16_t)be16(texture), (int16_t)be16(texture + 2));
    if (material) {
        walk_material(mkind, (unsigned)n, mtex, malpha, mambf, mamb, mdif);
        walk_cull(front);
        port_gx_vertex_kept(); /* as port_nm_strips does for a batch it does not draw */
    }
    put_be32(lbl_80347E20, last[mode]);
    if (strips) put_be32(lbl_80347EA0, flag);
    if (drawn) put_be32(lbl_80347FB4, 1);
    return 1;
}

/* -- fn_80287C14's poly lists (SOAL_NM_TREE, ninja_native.c port_nm_tree_model) ---------------------------------- */

extern void fn_802A52C4(int16_t *p, void *v, int32_t hdr, int32_t side, float scale);
extern void fn_8029DA24(int16_t kind, int32_t type, int32_t mode);
extern void fn_8029AE38(int32_t alpha);
void port_nm_make_tree(const uint8_t *p, uint32_t strips, uint32_t shorts);

/* A strip chunk's flags as fn_80287F00 reads them: Ninja's constant attributes applied, then the high byte (signed). */
static int tree_flags(int c)
{
    if (be32(_nj_control_3d_flag_) & 0x800) {
        c = (int16_t)(((uint32_t)c & be32(_nj_constant_attr_and_)) | be32(_nj_constant_attr_or_));
    }
    return c >> 8;
}

/* Whether fn_80287F00's list `p` has only chunks the tree walk does: blends, textures, colours, textured strip chunks
 * (0x41, 0x42) without the environment map (flag 0x40); no kept lists (chunks 4 and 5). */
static int tree_list_ok(const uint8_t *p)
{
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF) return 1;
        if (kind < 8) {
            if (kind == 4 || kind == 5) return 0;
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            if ((kind != 0x41 && kind != 0x42) || (tree_flags(c) & 0x40)) return 0;
            p += 2 * ((unsigned)be16(p) + 1);
        }
    }
}

/* port_nm_tree_model's question: the walk takes list `plist` now (the walk on, the registers ready or a display list
 * recorded, not the environment map's materials of fn_8029CFF0, only chunks it does). */
int port_nm_tree_walkable(const uint8_t *plist)
{
    if (!port_nm_walking() || fn_8029CFF0()) return 0;
    if (!port_gx_registers_ready_now() && !port_gx_recording_now()) return 0;
    return tree_list_ok(plist);
}

/* The records every strip chunk of list `p` reads made (a native model's list left to fn_80287F00). */
static void tree_list_make(const uint8_t *p)
{
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF || kind == 4) return;
        if (kind < 8) {
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            unsigned size = be16(p), count = be16(p + 2);
            if (kind <= 0x42) port_nm_make_tree(p + 4, count & 0x3FFF, (kind == 0x40 ? 1 : 3) + (count >> 14));
            p += 2 * (size + 1);
        }
    }
}

/* fn_80287F00's strip chunk's material (type 0x2A) */
static void walk_tree_material(int kind, int mode, int alpha)
{
    PortGxWrite w[32];
    unsigned count = port_nj_tree_material_writes(w, mode, alpha);

    walk.materials++;
    nat_owner(1);
    if (material_take(w, count, 1, nat_ready(), 0)) return;
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTexGens(1);
    fn_8029DA24((int16_t)kind, 0x2A, mode);
    fn_8029AE38(alpha);
}

/* fn_802A52C4(p, data, cnt, side, kind): from the mesh, else Ninja's strips after the records they read are made. 1 from
 * the mesh. */
static int walk_record_strips(const uint8_t *p, void *data, int cnt, int kind, unsigned side)
{
    uint32_t hdr = (uint32_t)cnt, skip = (hdr >> 14) & 3, pass = 5 * side + be32(lbl_80347E20) % 5, front, back, drawn;
    int flip;

    hdr &= 0x3FFF;
    if (port_ninja_strips() && port_nm_active()) {
        front = be32(lbl_803008C0 + 4 * pass); /* [side][pass] */
        back = be32(lbl_80300898 + 4 * pass);
        flip = front != back;
        if (!flip || ((front ^ back) == 3 && front != 0 && back != 0)) {
            const uint8_t *done;
            int native;
            walk_cull(front);
            native = nat.material_native && (port_gx_native_pending & NAT_MATERIAL) && nat_ready();
            /* (the state: port_nm_state_send) */
            nat.hold = native;
            port_nm_draw_flags = native ? NM_NATIVE_STATE : 0;
            done = port_nm_strips(kind == 0x41 ? 2 : 3, hdr, p, skip, flip);
            nat.hold = 0;
            port_nm_draw_flags = 0;
            if (done) {
                if (native) nat.draws++;
                else nat.gx_draws++;
                drawn = port_nm_strip_result();
                if ((drawn >> 31) && flip) walk_cull(back);
                put_be32(lbl_80347EF0, be32(lbl_80347EF0) + (drawn & 0x7FFFFFFF));
                return 1;
            }
        }
    }
    port_nm_make_tree(p, hdr, 3 + skip);
    fn_802A52C4((int16_t *)p, data, cnt, (int32_t)side, (float)kind);
    return 0;
}

/* fn_80287C14's fn_80287F00(p, n, data) for a model drawn natively (port_nm_tree_model): 1 when walked here, 0 for the
 * faithful way (then the records its strips read are made first). The chunks as fn_80287F00 does them: blends,
 * textures, colours (the ambient one not kept: fn_8029D698 gets none), and textured strips of type 0x2A, side 0. */
int port_nm_walk_tree(int16_t *list, int32_t n, void *data)
{
    uint8_t dif[4] = {0xFF, 0xFF, 0xFF, 0xFF}, spc[4] = {0, 0, 0, 0}, unused[4] = {0, 0, 0, 0};
    const uint8_t *p = (const uint8_t *)list;

    (void)n;
    if (!port_nm_active()) return 0;
    if (port_frame - walk.since >= 600) walk_log();
    if (!port_nm_tree_walkable(p)) {
        tree_list_make(p);
        walk.tree_faithful++;
        return 0;
    }
    if (!port_gx_registers_ready_now()) walk.recording++;
    walk.tree_lists++;
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF) break;
        if (kind < 8) {
            if (kind == 1) walk_blend((uint32_t)c);
        } else if (kind < 0x10) {
            walk_texture(c, (int16_t)be16(p));
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            int length = (int16_t)be16(p);
            p += 2;
            walk_colours(c, p, dif, unused, spc);
            p += 2 * length;
        } else {
            unsigned size = be16(p);
            int cnt = (int16_t)be16(p + 2), fl = tree_flags(c), alpha = (fl & 8) != 0;
            uint32_t pass = be32(lbl_80347E20);
            p += 4;
            put_be32(lbl_80347EA0, (uint32_t)(fl & 0x20));
            if (alpha ? pass == 1 : pass == 2 || pass == 3 || pass == 4) {
                p += 2 * (size - 1);
                continue;
            }
            put_be32(lbl_80347FB4, 1); /* fn_802A8F40(1) */
            walk_tree_material((int)kind, fl & 1 ? 0 : fl & 2 ? 2 : 1, alpha);
            if (walk_record_strips(p, data, cnt, (int)kind, 0)) walk.tree_strips++;
            else walk.tree_strips_ninja++;
            p += 2 * (size - 1);
        }
    }
    return 1;
}

/* -- Ninja's third drawer's poly lists (fn_802890A4's fn_80289390; SOAL_NM_THIRD_WALK, default 1, with SOAL_NM_WALK) ---
 * Walked here for a model drawn from meshes (port_nm_third_model), as fn_80287610's lists are: textures, blends and
 * colours as the walk's; a textured strip chunk of mode 2 gets its material as writes (port_nj_third_material_writes),
 * kept from the GX library (SOAL_NM_PICA) or applied, and its strips drawn as the walk's. fn_802A1B54's lights are
 * Ninja's call, made only when its inputs, the two light objects or the transform unit's lights may differ from the last
 * call's (third_lights: fn_802A1B54 writes the light objects from its inputs, fn_802A210C their place, counted).
 * Other strip chunks (untextured, mode 1) are Ninja's calls. Lists of models of type 0x2A (position, normal and colour:
 * rooms whose light is in their vertices) are port_nm_walk_third_records'. Lists of another type or with kept lists
 * (chunks 4, 5) go the faithful way whole. */
extern unsigned int port_gx_light_loads;
extern void fn_8029DA24(int16_t kind, int32_t type, int32_t mode);
extern void fn_8029A4EC(int32_t alpha), fn_8029A41C(int32_t alpha);
extern void fn_802A1B54(uint32_t flags, int32_t a, int32_t b, uint8_t *spc, uint8_t *dif);
extern unsigned int port_nj_light_writes; /* ninja_native.c: fn_802A210C's writes of the two light objects */
#define THIRD_LIGHT_KEY 8
static struct {
    int valid;
    uint32_t key[THIRD_LIGHT_KEY], light_writes, loads, epoch;
    uint32_t lists, faithful, materials, ninja, lights, lights_kept, textures_replaced, since;
    uint32_t record_lists, record_strips, record_ninja; /* of type 0x2A: lists, strip chunks from meshes, by Ninja */
} third;

static __attribute__((noinline, cold)) void third_log(void)
{
    if (third.lists || third.faithful)
        port_log("Ninja walk, fn_80289390's lists, retraces %u-%u: %u walked, %u faithful;"
                 " strip materials %u as writes, %u by Ninja; lights loaded %u, kept %u; textures replaced before use %u",
                 third.since, port_frame, third.lists, third.faithful, third.materials, third.ninja, third.lights,
                 third.lights_kept, third.textures_replaced);
    if (third.record_lists)
        port_log("Ninja walk, fn_80289390's lists of type 0x2A, retraces %u-%u: %u walked; strip chunks %u from meshes, %u by"
                 " Ninja", third.since, port_frame, third.record_lists, third.record_strips, third.record_ninja);
    third.record_lists = third.record_strips = third.record_ninja = 0;
    third.lists = third.faithful = third.materials = third.ninja = third.lights = third.lights_kept = 0;
    third.textures_replaced = 0;
    third.since = port_frame;
}

/* The walks' texture chunks (port_nm_walk's and fn_80289390's) are made when a strip this pass draws, a kept list (chunks
 * 4 and 5) or the list's end needs them (the walk keeps the last one met till then), and one another texture chunk
 * replaces before that is left out (SOAL_NM_TEXTURES_REPLACED,
 * default 1), which changes nothing: walk_texture's effects are all written again by the next one (Ninja's state fields
 * 0x18 as the last filter, 0x1A, 0x1C, 0x48, 0x4C; those of the game's LOD callback, 0x06, 0x08, 0x0A, 0x14: only with
 * texApplyLodBiasIndex; the texture kept from the GX library: only while the walk's state is kept from it), and what
 * comes between (blends, colours, the strips the pass skips) neither reads nor writes them. A texture with its palette's
 * load is made (texture memory). About one in four of these chunks in the ship's rooms: a pass draws the strips of some
 * textures only. */
extern void texApplyLodBiasIndex(int32_t index); /* the game's (actor_draw.c) */
static int textures_replaced_on = -1;
static int texture_droppable(int index)
{
    const uint8_t *list, *ref, *mem;
    uint32_t callback;

    if (textures_replaced_on < 0) textures_replaced_on = port_setting_number("SOAL_NM_TEXTURES_REPLACED", 1) != 0;
    if (!textures_replaced_on || !chunk_memo() || !nat_ready()) return 0;
    callback = be32(lbl_80347F78);
    if (callback && callback != (uint32_t)(uintptr_t)texApplyLodBiasIndex) return 0;
    list = guest(be32(lbl_803457A8 + 0x44));
    ref = guest(be32(guest(be32(list)) + ((unsigned)index & 0x1FFF) * 12 + 8));
    mem = guest(be32(ref + 0x0C));
    return !((be32(mem + 4 + 0x18) & 0x40000000) && be32(lbl_80346A2C)); /* not with a palette's load */
}

/* fn_802A1B54(0x1002, 0, 0, spc, dif): its lights (and colours, which the material's writes carry too) */
static void third_lights(uint8_t *spc, uint8_t *dif)
{
    uint32_t key[THIRD_LIGHT_KEY], d = 0, epoch = port_gx_memo_epoch();
    unsigned i;

    memcpy(&key[0], spc, 4);
    key[1] = dif[3];
    for (i = 0; i < 6; i++) memcpy(&key[2 + i], lbl_80300760 + 0x0C + 4 * i, 4); /* f0c, f10, f14, f18 */
    if (third.valid && epoch != ~0u && epoch == third.epoch && third.loads == port_gx_light_loads &&
        third.light_writes == port_nj_light_writes) {
        for (i = 0; i < THIRD_LIGHT_KEY; i++) d |= key[i] ^ third.key[i];
        if (!d) {
            third.lights_kept++;
            return;
        }
    }
    fn_802A1B54(0x1002, 0, 0, spc, dif);
    third.lights++;
    memcpy(third.key, key, sizeof key);
    third.light_writes = port_nj_light_writes;
    third.loads = port_gx_light_loads;
    third.epoch = port_gx_memo_epoch();
    third.valid = third.epoch != ~0u;
}

/* Whether fn_80289390's list can be walked here (no kept lists), and in `passes` the passes (lbl_80347E20, bit by bit)
 * in which a strip chunk of it is drawn, Ninja's constant attributes apart: an alpha one in all but pass 1, another in
 * passes 0 and 1. */
static int third_walkable(const uint8_t *p, unsigned *passes)
{
    *passes = 0;
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = c & 0xFF;
        p += 2;
        if (c == 0xFF) return 1;
        if (kind < 8) {
            if (kind == 4 || kind == 5) return 0;
        } else if (kind < 0x10) {
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            p += 2 + 2 * (int16_t)be16(p);
        } else {
            *passes |= (c >> 8) & 8 ? 0x1Du : 0x03u;
            p += 2 * ((unsigned)be16(p) + 1);
        }
    }
}

/* Its materials remembered by their inputs (with SOAL_NM_CHUNK_MEMO and SOAL_NM_PICA, as chunk_material): the alpha
 * flag, the diffuse alpha, the render mode's flag, the environment's ambient factor and colour, and Ninja's alpha
 * compare settings. */
#define THIRD_KEYS 6
#define THIRD_MATERIALS 16
static struct {
    uint32_t key[THIRD_KEYS];
    PortGxWrite w[24];
    unsigned n;
    NmFields f;
} third_materials[THIRD_MATERIALS];

static int third_material(int alpha, unsigned dif_alpha)
{
    uint32_t key[THIRD_KEYS], d = 0, i;
    unsigned h;

    if (!chunk_memo()) return 0;
    key[0] = (uint32_t)(alpha != 0) | (uint32_t)(be16(lbl_803457A8 + 0x2A) == 1) << 1 | (dif_alpha & 0xFF) << 8;
    key[1] = *(const GuestWord *)(const void *)(lbl_80300760 + 0x10); /* f10 */
    for (i = 0; i < 3; i++) key[2 + i] = *(const GuestWord *)(const void *)(lbl_80300760 + 0x18 + 4 * i); /* f18 */
    key[5] = port_nj_alpha_epoch;
    h = (key[0] * 0x9E3779B1u ^ key[1] ^ key[2] * 0x85EBCA6Bu ^ key[5] << 7) >> 28;
    for (i = 0; i < THIRD_KEYS; i++) d |= third_materials[h].key[i] ^ key[i];
    if (d || !third_materials[h].n) {
        PortGxWrite w[32];
        unsigned count = port_nj_third_material_writes(w, alpha, dif_alpha);
        if (!count || count > 24) return 0;
        if (nat.material == third_materials[h].w) { /* the slot's writes are kept: out of it first */
            memcpy(nat.material_buf, third_materials[h].w, nat.material_n * sizeof *nat.material_buf);
            nat.material = nat.material_buf;
        }
        if (nat.fields == &third_materials[h].f) {
            nat.fields_buf = third_materials[h].f;
            nat.fields = &nat.fields_buf;
        }
        memcpy(third_materials[h].key, key, sizeof key);
        memcpy(third_materials[h].w, w, count * sizeof *w);
        third_materials[h].n = count;
        fields_of(&third_materials[h].f, third_materials[h].w, count);
        chunk_counts[3]++;
    } else {
        chunk_counts[2]++;
    }
    nat.material = third_materials[h].w;
    nat.material_n = third_materials[h].n;
    nat.fields = &third_materials[h].f;
    nat.material_stale = 1;
    port_gx_native_pending |= NAT_MATERIAL;
    nat.material_native = 1;
    return 1;
}

static int third_walk_on = -1;
static int third_walking(void)
{
    if (third_walk_on < 0) {
        third_walk_on = port_nm_walking() && port_setting_number("SOAL_NM_THIRD_WALK", 1) != 0;
        third.since = port_frame;
        if (third_walk_on) port_log("Ninja's third drawer's poly lists walked in host code (SOAL_NM_THIRD_WALK)");
    }
    return third_walk_on;
}

/* port_nm_third_model's question for a model of type 0x2A: its list walked here if its entry is native (convert took it:
 * textured strips of its own records only, no kept lists), not under the environment map's materials of fn_8029CFF0. */
int port_nm_third_records(void)
{
    return third_walking() && !fn_8029CFF0() && (port_gx_registers_ready_now() || port_gx_recording_now());
}

/* fn_80289390's strip chunk's material of type 0x2A: the registers' writes are fn_80287F00's (port_nj_tree_material_writes),
 * so made once for each mode, alpha flag, render mode's flag and alpha compare settings and kept as chunk_material's are.
 * They leave the channel's colours as they were: the state gets the material's before first (as material_take, `whole`
 * 0). */
static struct {
    PortGxWrite w[24];
    unsigned n;
    uint32_t epoch;
    NmFields f;
} record_materials[8];

static void third_record_material(int kind, int mode, int alpha)
{
    unsigned at = (unsigned)(mode == 2) | (unsigned)(alpha != 0) << 1 | (unsigned)(be16(lbl_803457A8 + 0x2A) == 1) << 2;

    nat_owner(1);
    if (!chunk_memo() || !nat_ready()) {
        walk_tree_material(kind, mode, alpha);
        return;
    }
    walk.materials++;
    if (nat.material_stale && nat.fields != &record_materials[at].f) nat_material_state();
    if (!record_materials[at].n || record_materials[at].epoch != port_nj_alpha_epoch) {
        PortGxWrite w[32];
        unsigned count = port_nj_tree_material_writes(w, mode, alpha);
        if (!count || count > 24) {
            walk.materials--;
            walk_tree_material(kind, mode, alpha);
            return;
        }
        if (nat.material == record_materials[at].w) { /* the slot's writes are kept: out of it first */
            memcpy(nat.material_buf, record_materials[at].w, nat.material_n * sizeof *nat.material_buf);
            nat.material = nat.material_buf;
        }
        if (nat.fields == &record_materials[at].f) { /* the same for its values */
            if (nat.material_stale) nat_material_state();
            nat.fields = NULL;
        }
        memcpy(record_materials[at].w, w, count * sizeof *w);
        record_materials[at].n = count;
        record_materials[at].epoch = port_nj_alpha_epoch;
        fields_of(&record_materials[at].f, record_materials[at].w, count);
        chunk_counts[3]++;
    } else {
        chunk_counts[2]++;
    }
    nat.material = record_materials[at].w;
    nat.material_n = record_materials[at].n;
    nat.fields = &record_materials[at].f;
    nat.material_stale = 1;
    port_gx_native_pending |= NAT_MATERIAL;
    nat.material_native = 1;
}

/* fn_80289390(p, n, data) for a model of type 0x2A drawn natively: 1 when walked here, 0 for the faithful way (after the
 * records its strips read are made). */
static int third_records_walk(const uint8_t *p, void *data)
{
    uint8_t dif[4] = {0xFF, 0xFF, 0xFF, 0xFF}, spc[4] = {0, 0, 0, 0}, unused[4] = {0, 0, 0, 0};
    int kept = 0, kept_c = 0, kept_v = 0; /* the texture chunk met last, not made yet (texture_droppable) */

    if (!port_nm_third_records()) {
        tree_list_make(p);
        third.faithful++;
        return 0;
    }
    third.record_lists++;
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF) {
            if (kept) walk_texture(kept_c, kept_v);
            return 1;
        }
        if (kind < 8) {
            if (kind == 1) walk_blend((uint32_t)c);
        } else if (kind < 0x10) {
            if (kept) { /* replaced before anything used it */
                if (texture_droppable(kept_v)) third.textures_replaced++;
                else walk_texture(kept_c, kept_v);
            }
            kept = 1, kept_c = c, kept_v = (int16_t)be16(p);
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            int length = (int16_t)be16(p);
            p += 2;
            walk_colours(c, p, dif, unused, spc);
            p += 2 * length;
        } else {
            unsigned size = be16(p);
            int cnt = (int16_t)be16(p + 2), fl = tree_flags(c) & 0x2A, alpha = (fl & 8) != 0;
            uint32_t pass = be32(lbl_80347E20);
            p += 4;
            put_be32(lbl_80347EA0, (uint32_t)(fl & 0x20));
            if (alpha ? pass != 1 : pass != 2 && pass != 3 && pass != 4) {
                if (kept) {
                    walk_texture(kept_c, kept_v);
                    kept = 0;
                }
                put_be32(lbl_80347FB4, 1); /* fn_802A8F40(1) */
                third_record_material((int)kind, fl & 2 ? 2 : 1, alpha);
                if (walk_record_strips(p, data, cnt, (int)kind, 1)) third.record_strips++;
                else third.record_ninja++;
            }
            p += 2 * (size - 1);
        }
    }
}

int port_nm_walk_third(int16_t *list, int32_t n, void *data)
{
    uint8_t dif[4] = {0xFF, 0xFF, 0xFF, 0xFF}, spc[4] = {0, 0, 0, 0}, unused[4] = {0, 0, 0, 0};
    int kept = 0, kept_c = 0, kept_v = 0; /* the texture chunk met last, not made yet (texture_droppable) */
    const uint8_t *p = (const uint8_t *)list;
    unsigned type = (unsigned)n & 0xFF;

    if (!third_walking() || !port_nm_active()) return 0;
    if (port_frame - third.since >= 600) third_log();
    if (port_frame - walk.since >= 600) walk_log();
    if (type == 0x2A) return third_records_walk(p, data);
    if (type != 0x29 || (!port_gx_registers_ready_now() && !port_gx_recording_now())) {
        third.faithful++;
        return 0;
    }
    {
        uint32_t *note = port_nm_walk_note(p, 1);
        unsigned passes;
        int why;
        if (note && (*note >> 31) && (*note >> 8 & 0xFF) == type) {
            why = (int)(*note & 0xFF);
            passes = *note >> 16 & 0x1F;
        } else {
            why = third_walkable(p, &passes) ? 0 : 4;
            if (note) *note = 0x80000000u | passes << 16 | type << 8 | (unsigned)why;
        }
        if (why) {
            third.faithful++;
            return 0;
        }
    }
    third.lists++;
    for (;;) {
        int c = (int16_t)be16(p);
        unsigned kind = (unsigned)c & 0xFF;
        p += 2;
        if (c == 0xFF) {
            if (kept) walk_texture(kept_c, kept_v);
            break;
        }
        if (kind < 8) {
            if (kind == 1) walk_blend((uint32_t)c);
        } else if (kind < 0x10) {
            if (kept) { /* replaced before anything used it */
                if (texture_droppable(kept_v)) third.textures_replaced++;
                else walk_texture(kept_c, kept_v);
            }
            kept = 1, kept_c = c, kept_v = (int16_t)be16(p);
            p += 2;
            if (be16(p) & 0x18) p += 16;
        } else if (kind < 0x40) {
            int length = (int16_t)be16(p);
            p += 2;
            walk_colours(c, p, dif, unused, spc);
            p += 2 * length;
        } else {
            unsigned size = be16(p);
            int cnt = (int16_t)be16(p + 2), fl, alpha;
            uint32_t pass = be32(lbl_80347E20);
            p += 4;
            if (be32(_nj_control_3d_flag_) & 0x800) {
                c = (int16_t)(((uint32_t)c & be32(_nj_constant_attr_and_)) | be32(_nj_constant_attr_or_));
            }
            fl = (c >> 8) & 0x2A;
            alpha = (fl & 8) != 0;
            put_be32(lbl_80347EA0, (uint32_t)(fl & 0x20));
            if (alpha ? pass == 1 : pass == 2 || pass == 3 || pass == 4) {
                p += 2 * (size - 1);
                continue;
            }
            if (kept) {
                walk_texture(kept_c, kept_v);
                kept = 0;
            }
            put_be32(lbl_80347FB4, 1); /* fn_802A8F40(1) */
            if ((kind == 0x41 || kind == 0x42) && (fl & 2)) { /* mode 2 */
                PortGxWrite local[32], *w;
                unsigned count;
                third_lights(spc, dif);
                nat_owner(2);
                walk.materials++;
                if (nat_ready() && third_material(alpha, dif[3])) {
                    third.materials++;
                    walk_strips(p, data, cnt, (int)kind);
                    p += 2 * (size - 1);
                    continue;
                }
                w = nat_ready() ? nat.material_buf : local; /* made where it is kept (as walk_material) */
                count = port_nj_third_material_writes(w, alpha, dif[3]);
                if (material_take(w, count, 1, nat_ready(), 1)) {
                    third.materials++;
                } else {
                    third.ninja++;
                    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
                    GXSetNumTexGens(1);
                    fn_8029DA24((int16_t)kind, (int32_t)n, 2);
                    fn_8029AE38(alpha);
                    fn_802A1B54(0x1002, 0, 0, spc, dif);
                    third.valid = 0;
                }
                walk_strips(p, data, cnt, (int)kind);
            } else if (kind == 0x41 || kind == 0x42) { /* mode 1: Ninja's calls */
                third.ninja++;
                nat.material_native = 0;
                GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
                GXSetNumTexGens(1);
                fn_8029DA24((int16_t)kind, (int32_t)n, 1);
                fn_8029A4EC(alpha);
                fn_802A1B54(0x1002, 0, 0, spc, dif);
                fn_802A49F4((int16_t *)p, data, cnt, 1, (float)kind);
            } else if (kind == 0x40) { /* untextured: Ninja's calls */
                third.ninja++;
                nat.material_native = 0;
                GXSetNumTexGens(0);
                fn_8029DA24((int16_t)kind, (int32_t)n, 2);
                fn_802A1B54(0x3001, 0, 0, 0, dif);
                fn_8029A41C(alpha);
                fn_802A2F84((int16_t *)p, data, (uint32_t)cnt, 1);
            }
            p += 2 * (size - 1);
        }
    }
    return 1;
}
