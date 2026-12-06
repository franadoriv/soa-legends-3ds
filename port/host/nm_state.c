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

enum { CHECK_MATERIAL = 1, CHECK_BLEND, CHECK_TEXTURE, CHECK_KINDS };
static const char *const check_name[CHECK_KINDS] = {"", "material", "blend", "texture"};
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
    port_log("Ninja state check: textures %u (%u differ; %u recorded; %u with a palette load)", checks[CHECK_TEXTURE],
             differing[CHECK_TEXTURE], recorded[CHECK_TEXTURE], palettes);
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
 * the chunk's attributes), 3 a texture (`a` the chunk's word, `b` the next). */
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
    if ((checks[CHECK_MATERIAL] + checks[CHECK_BLEND] + checks[CHECK_TEXTURE]) % 200000 == 0) check_summary();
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
extern const uint8_t *port_nm_strips(uint32_t format, uint32_t strips, const uint8_t *p, uint32_t skip, int flip);
extern uint32_t port_nm_strip_result(void);
extern int port_ninja_strips(void);

static int walking = -1; /* SOAL_NM_WALK */

int port_nm_walking(void)
{
    if (walking < 0) walking = port_setting_number("SOAL_NM_WALK", 0) != 0;
    return walking;
}
static struct {
    uint32_t since, lists, faithful, recording, textures, textures_ninja, textures_kept, materials, materials_kept, writes_kept,
        materials_ninja, lights, blends,
        colours_ninja, strips, strips_ninja, not_applied, kept, untextured, why[4];
} walk;

static void walk_log(void)
{
    port_log("Ninja walk, retraces %u-%u: lists %u walked (%u into a display list), %u faithful; textures %u (%u by"
             " Ninja, %u kept), materials %u (kept %u, by Ninja %u, lights %u), blends %u (colours by Ninja %u), strips %u from"
             " meshes, %u by Ninja; writes not applied %u, blends and culling kept %u; kept lists %u; untextured"
             " strips (Ninja's calls) %u; faithful lists: textured strips of another type %u, typed way closed %u",
             walk.since, port_frame, walk.lists, walk.recording, walk.faithful, walk.textures, walk.textures_ninja,
             walk.textures_kept, walk.materials, walk.materials_kept, walk.materials_ninja, walk.lights, walk.blends, walk.colours_ninja,
             walk.strips, walk.strips_ninja, walk.not_applied, walk.writes_kept, walk.kept, walk.untextured,
             walk.why[3], walk.why[0]);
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

static int walk_apply(const PortGxWrite *w, unsigned count)
{
    int keep = memo.valid && memo.writes == port_gx_material_writes, applied = port_gx_apply(w, count);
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

/* set_blend */
static void walk_blend(uint32_t mode)
{
    PortGxWrite w[1];

    if (be32(_nj_control_3d_flag_) & 0x8000) mode = be32(lbl_80347EE0);
    put_be16(lbl_803457A8 + 0x24, (uint16_t)((mode >> 11) & 7));
    put_be16(lbl_803457A8 + 0x26, (uint16_t)((mode >> 8) & 7));
    static uint32_t epoch = ~0u;

    port_nj_blend_writes(w, mode);
    walk_apply_kept(w, &epoch);
    walk.blends++;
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

/* fn_8029D698: the chunk's colours (the diffuse one under Ninja's constant material: replaced by it, or added to
 * it), then set_blend. */
static void walk_colours(int c, const uint8_t *p, uint8_t *dif, uint8_t *amb, uint8_t *spc)
{
    unsigned flags = ((unsigned)c & 0xFF) - 0x10, i, k;
    uint32_t control = be32(_nj_control_3d_flag_), bits;
    uint8_t *to[3] = {dif, amb, spc};
    float constant[4], sum[4];

    for (k = 0; k < 4; k++) {
        bits = be32(_nj_constant_material_ + 4 * k);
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

/* fn_8029D0F4 */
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

    walk.textures++;
    bench_c = c, bench_v = v;
    if ((flags & 0x40000000) && be32(lbl_80346A2C)) { /* with its palette's load */
        fn_8029D0F4(c, (int16_t)v);
        walk.textures_ninja++;
        return;
    }
    if (be16(state + 0x18) != filter) put_be16(state + 0x18, (uint16_t)filter);
    put_be32(state + 0x48, be16(state + 0x20) != wrap_t || be16(state + 0x1E) != wrap_s ? 0xFFFFFFFFu : be32(mem));
    put_be32(state + 0x4C, be32(ref + 0x08));
    callback = be32(lbl_80347F78);
    if (callback) ((void (*)(int32_t))(uintptr_t)callback)((int32_t)(((uint32_t)c >> 8) & 0xF));
    f = filters[flags >> 31 ? (flags & 0x40000000 ? 0 : 1) : 2][filter >> 13];
    put_be16(state + 0x1A, f[0]);
    put_be16(state + 0x1C, f[1]);
    nj_texture(&t, (uint32_t)c, (uint16_t)v);
    {
        unsigned n;
        const PortGxWrite *writes = texture_writes(w, &t, &n);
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
    if (!on || done || port_frame < 4200 || !port_gx_registers_ready() || bench_c < 0) return;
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

/* fn_80287610's material of a strip chunk */
static void walk_material(int kind, unsigned n, int tex, int alpha, uint32_t ambf, uint8_t *amb, uint8_t *dif)
{
    PortGxWrite w[64];
    unsigned count;

    walk.materials++;
    count = port_nj_material_writes(w, tex, alpha, ambf != 0,
                                    (uint32_t)amb[0] << 24 | (uint32_t)amb[1] << 16 | (uint32_t)amb[2] << 8 | dif[3]);
    if (be32(lbl_80344DE0)) { /* the light table changed: Ninja loads the lights (and sets the colours) */
        fn_802A7D74(ambf | 2, 0, amb, 0, dif);
        walk.lights++;
    }
    if (memo_same(w, count)) {
        walk.materials_kept++;
        return;
    }
    if (port_gx_apply(w, count)) {
        memo_set(w, count);
        walk_bench(kind, n, tex, alpha, ambf, amb, dif);
        return;
    }
    memo.valid = 0;
    walk.materials_ninja++;
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTexGens(1);
    fn_8029D8B0(lbl_80344DE0, (int16_t)kind, (int32_t)n, 1);
    if (tex) fn_8029AA14(alpha); else fn_80299BD8(alpha);
    fn_802A7D74(ambf | 2, 0, amb, 0, dif);
}

static void walk_cull(uint32_t mode)
{
    static uint32_t epoch = ~0u;
    PortGxWrite w[1];
    uint32_t hardware = mode == 1 ? 2 : mode == 2 ? 1 : mode;

    put(w, PORT_GX_GENMODE, 0, hardware << 14, 3u << 14);
    walk_apply_kept(w, &epoch);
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
            walk_cull(front);
            if (port_nm_strips(kind == 0x41 ? 2 : 3, hdr, p, skip, flip)) {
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

    static int announced;
    if (!announced) {
        announced = 1;
        walk.since = port_frame;
        if (port_nm_walking()) port_log("Ninja's poly lists walked in host code (SOAL_NM_WALK)");
    }
    if (!walking) return 0;
    if (port_frame - walk.since >= 600) walk_log();
    if (!port_gx_registers_ready()) {
        if (!port_gx_recording()) {
            walk.faithful++;
            walk.why[0]++;
            return 0;
        }
        walk.recording++;
    }
    {
        int why = unwalkable(p, type);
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
        if (c == 0xFF) break;
        if (kind < 8) {
            unsigned slot = 4 * (((unsigned)c >> 8) & 0xFF);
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
            walk_texture(c, (int16_t)be16(p));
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
