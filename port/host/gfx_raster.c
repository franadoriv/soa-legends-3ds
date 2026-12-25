/* The rasterizer: clipping, triangle filling, the texture environment, fog, the depth test and
 * blending into the embedded frame buffer. Host code; see gfx.h.
 *
 * Register layouts: GXTev.c (the combiner stages, their order, konstant and swap selection, the alpha
 * compare), GXPixel.c (depth mode, blend mode, fog, pixel format), GXTexture.c (texture maps and the
 * coordinate scale), GXTransform.c (viewport, scissor), GXGeometry.c (cull mode, line and point size). */
#include <math.h>
#include <string.h>

#include "gfx.h"

typedef GfxStage Stage;
typedef GfxBinding Binding;
#define state gfx_state

GfxState gfx_state;

/* What became of the current draw's triangles and pixels, for the "draw" trace. */
static struct {
    unsigned triangles, culled, covered, depth_failed, alpha_failed, written;
} tally;

/* A measuring aid (SOAL_PIXEL_CENSUS=1): the pixels of two kinds of draws, those gfx_draw.c tags (gfx_raster_tag)
 * and the rest, after culling: covered, failing the depth or the alpha test, written. Logged every 600 retraces. */
int gfx_raster_tag;
static int census_on = -1;
static uint32_t census_since;
static struct {
    unsigned draws, triangles, covered, depth_failed, alpha_failed, written;
} census[2];

void gfx_raster_census(void)
{
    int k;
    if (census_on < 0) census_on = port_setting_number("SOAL_PIXEL_CENSUS", 0) != 0, census_since = port_frame;
    if (!census_on) return;
    census[gfx_raster_tag & 1].draws++;
    if (port_frame - census_since < 600) return;
    for (k = 1; k >= 0; k--) {
        port_log("Pixel census, retraces %u-%u, %s: %u draws, %u triangles drawn; pixels covered %u, depth failed %u, "
                 "alpha failed %u, written %u", census_since, port_frame, k ? "tagged" : "others", census[k].draws,
                 census[k].triangles, census[k].covered, census[k].depth_failed, census[k].alpha_failed,
                 census[k].written);
    }
    memset(census, 0, sizeof census);
    census_since = port_frame;
}

/* A vertex on the screen. Colours and texture coordinates are divided by w, so that they can be
 * interpolated linearly across the screen and divided back (perspective correction). */
typedef struct Screen {
    float x, y, z, iw;
    float color[2][4];
    float tex[8][3];
} Screen;

/* -- prepared state --------------------------------------------------------------------------------- */

/* A stage's colour and alpha combiners (0xC0 + 2i, 0xC1 + 2i), its order (the stage's 12 bits of 0x28 + i/2, moved
 * down) and the konstant selection word (0xF6 + i/2); the swap tables from the registers. */
void gfx_decode_stage(GfxStage *stage, unsigned i, uint32_t color, uint32_t alpha, uint32_t order, uint32_t select)
{
    unsigned ras_table = alpha & 3, tex_table = alpha >> 2 & 3;

    stage->color_in[3] = color & 15, stage->color_in[2] = color >> 4 & 15;
    stage->color_in[1] = color >> 8 & 15, stage->color_in[0] = color >> 12 & 15;
    stage->color_bias = color >> 16 & 3, stage->color_op = color >> 18 & 1;
    stage->color_clamp = color >> 19 & 1, stage->color_scale = color >> 20 & 3;
    stage->color_dest = color >> 22 & 3;
    stage->alpha_in[3] = alpha >> 4 & 7, stage->alpha_in[2] = alpha >> 7 & 7;
    stage->alpha_in[1] = alpha >> 10 & 7, stage->alpha_in[0] = alpha >> 13 & 7;
    stage->alpha_bias = alpha >> 16 & 3, stage->alpha_op = alpha >> 18 & 1;
    stage->alpha_clamp = alpha >> 19 & 1, stage->alpha_scale = alpha >> 20 & 3;
    stage->alpha_dest = alpha >> 22 & 3;
    stage->tex_map = order & 7, stage->tex_coord = order >> 3 & 7;
    stage->tex_enable = order >> 6 & 1, stage->ras_channel = order >> 7 & 7;
    stage->konst_color = (i & 1 ? select >> 14 : select >> 4) & 31;
    stage->konst_alpha = (i & 1 ? select >> 19 : select >> 9) & 31;
    /* GXSetTevSwapModeTable: table t keeps red and green in 0xF6+2t, blue and alpha in 0xF7+2t. */
    stage->ras_swap[0] = gfx.bp[0xF6 + 2 * ras_table] & 3, stage->ras_swap[1] = gfx.bp[0xF6 + 2 * ras_table] >> 2 & 3;
    stage->ras_swap[2] = gfx.bp[0xF7 + 2 * ras_table] & 3, stage->ras_swap[3] = gfx.bp[0xF7 + 2 * ras_table] >> 2 & 3;
    stage->tex_swap[0] = gfx.bp[0xF6 + 2 * tex_table] & 3, stage->tex_swap[1] = gfx.bp[0xF6 + 2 * tex_table] >> 2 & 3;
    stage->tex_swap[2] = gfx.bp[0xF7 + 2 * tex_table] & 3, stage->tex_swap[3] = gfx.bp[0xF7 + 2 * tex_table] >> 2 & 3;
}

/* A texture map's mode (0x80), image (0x88), address (0x94) and palette (0x98) registers. */
void gfx_decode_binding(GfxBinding *binding, uint32_t mode0, uint32_t image, uint32_t address, uint32_t palette)
{
    binding->texture = gfx_texture(address << 5, (image & 0x3FF) + 1, (image >> 10 & 0x3FF) + 1, image >> 20 & 15,
                                   palette & 0x3FF, palette >> 10 & 3);
    binding->wrap_s = mode0 & 3, binding->wrap_t = mode0 >> 2 & 3;
    binding->linear = mode0 >> 4 & 1;
}

/* A texture mode's level of detail (0x80 and 0x84, GXInitTexObjLOD): the minifying filter in the hardware's numbers
 * (bit 2 linear within a level, bits 0-1 none, nearest or blended between levels), the bias in 32nds (bits 9-16), the
 * smallest and largest level in sixteenths. Only the PICA's mipmaps read them: the software rasterizer samples the
 * first level. */
void gfx_decode_lod(GfxBinding *binding, uint32_t mode0, uint32_t mode1)
{
    unsigned filter = mode0 >> 5 & 7;
    binding->min_linear = filter >> 2 & 1;
    binding->mip = (filter & 3) == 3 ? 0 : filter & 3;
    binding->lod_bias = (int8_t)(mode0 >> 9 & 0xFF);
    binding->min_lod = mode1 & 0xFF, binding->max_lod = mode1 >> 8 & 0xFF;
}

/* The blend mode register (0x41). */
void gfx_decode_blend(GfxState *to, uint32_t mode)
{
    to->blend = mode & 1, to->subtract = mode >> 11 & 1;
    to->color_write = mode >> 3 & 1, to->alpha_write = mode >> 4 & 1;
    to->dest_factor = mode >> 5 & 7, to->source_factor = mode >> 8 & 7;
    /* GXPixel.c, GXSetBlendMode: GX_BM_LOGIC sets bit 1 and leaves blending off; the operation is in
     * bits 12-15. Subtraction and blending come first when their bits are set as well. */
    to->logic = !to->blend && !to->subtract && (mode >> 1 & 1) ? (int)(mode >> 12 & 15) : -1;
}

/* The alpha compare register (0xF3). */
void gfx_decode_compare(GfxState *to, uint32_t compare)
{
    to->reference0 = compare & 0xFF, to->reference1 = compare >> 8 & 0xFF;
    to->compare0 = compare >> 16 & 7, to->compare1 = compare >> 19 & 7;
    to->compare_logic = compare >> 22 & 3;
}

void gfx_prepare_state(void)
{
    uint32_t mode = gfx.bp[0x00];
    unsigned i, k;

    state.stage_count = (mode >> 10 & 15) + 1;
    state.cull = mode >> 14 & 3;
    state.coords_used = 0;
    for (i = 0; i < 8; i++) state.map[i].texture = NULL;
    for (i = 0; i < state.stage_count; i++) {
        Stage *stage = &state.stage[i];
        gfx_decode_stage(stage, i, gfx.bp[0xC0 + 2 * i], gfx.bp[0xC1 + 2 * i], gfx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0),
                         gfx.bp[0xF6 + i / 2]);
        if (stage->tex_enable) {
            unsigned map = stage->tex_map, base = map < 4 ? map : 0x20 + map - 4;
            Binding *binding = &state.map[map];
            state.coords_used |= 1u << stage->tex_coord;
            if (!binding->texture) {
                gfx_decode_binding(binding, gfx.bp[0x80 + base], gfx.bp[0x88 + base], gfx.bp[0x94 + base], gfx.bp[0x98 + base]);
                gfx_decode_lod(binding, gfx.bp[0x80 + base], gfx.bp[0x84 + base]);
            }
        }
    }
    for (i = 0; i < 8; i++) {
        for (k = 0; k < 2; k++) state.coord_scale[i][k] = (float)((gfx.bp[0x30 + 2 * i + k] & 0xFFFF) + 1);
    }

    /* GXSetScissor stores the box with the same 342 the viewport adds; GXSetScissorBoxOffset halves
     * its offset. */
    state.offset_x = (int)(gfx.bp[0x59] & 0x3FF) * 2;
    state.offset_y = (int)(gfx.bp[0x59] >> 10 & 0x3FF) * 2;
    state.top = (int)(gfx.bp[0x20] & 0x7FF) - state.offset_y;
    state.left = (int)(gfx.bp[0x20] >> 12 & 0x7FF) - state.offset_x;
    state.bottom = (int)(gfx.bp[0x21] & 0x7FF) - state.offset_y + 1;
    state.right = (int)(gfx.bp[0x21] >> 12 & 0x7FF) - state.offset_x + 1;
    if (state.left < 0) state.left = 0;
    if (state.top < 0) state.top = 0;
    if (state.right > EFB_WIDTH) state.right = EFB_WIDTH;
    if (state.bottom > EFB_HEIGHT) state.bottom = EFB_HEIGHT;

    state.depth_test = gfx.bp[0x40] & 1, state.depth_function = gfx.bp[0x40] >> 1 & 7;
    state.depth_write = gfx.bp[0x40] >> 4 & 1;
    state.depth_early = gfx.bp[0x43] >> 6 & 1;
    state.frame_has_alpha = (gfx.bp[0x43] & 7) == 1;
    gfx_decode_blend(&state, gfx.bp[0x41]);
    state.dest_alpha = gfx.bp[0x42] & 0xFF, state.dest_alpha_on = gfx.bp[0x42] >> 8 & 1;
    gfx_decode_compare(&state, gfx.bp[0xF3]);

    /* GXSetFog: a and c are floats cut to sign, 8 exponent and 11 mantissa bits. */
    state.fog_type = gfx.bp[0xF1] >> 21 & 7;
    state.fog_orthographic = gfx.bp[0xF1] >> 20 & 1;
    state.fog_a = gfx_float((gfx.bp[0xEE] >> 19 & 1) << 31 | (gfx.bp[0xEE] >> 11 & 0xFF) << 23 | (gfx.bp[0xEE] & 0x7FF) << 12);
    state.fog_c = gfx_float((gfx.bp[0xF1] >> 19 & 1) << 31 | (gfx.bp[0xF1] >> 11 & 0xFF) << 23 | (gfx.bp[0xF1] & 0x7FF) << 12);
    state.fog_magnitude = gfx.bp[0xEF] & 0xFFFFFF;
    state.fog_shift = gfx.bp[0xF0] & 31;
    state.fog_color[0] = gfx.bp[0xF2] >> 16 & 0xFF, state.fog_color[1] = gfx.bp[0xF2] >> 8 & 0xFF;
    state.fog_color[2] = gfx.bp[0xF2] & 0xFF;

    state.epoch = gfx.texture_epoch;
    gfx.state_changed = 0;
}

/* -- per pixel -------------------------------------------------------------------------------------- */

static inline int wrap(int i, int n, int mode)
{
    if (mode == 1) { /* repeat */
        i %= n;
        return i < 0 ? i + n : i;
    }
    if (mode == 2) { /* mirror */
        i %= 2 * n;
        if (i < 0) i += 2 * n;
        return i < n ? i : 2 * n - 1 - i;
    }
    return i < 0 ? 0 : i >= n ? n - 1 : i;
}

static uint32_t sample(const Binding *binding, float u, float v)
{
    const GfxTexture *t = binding->texture;
    int w = (int)t->width, h = (int)t->height;

    if (!binding->linear) {
        int x = wrap((int)floorf(u), w, binding->wrap_s), y = wrap((int)floorf(v), h, binding->wrap_t);
        return t->pixels[y * w + x];
    } else {
        float fu = u - 0.5f, fv = v - 0.5f;
        int x0 = (int)floorf(fu), y0 = (int)floorf(fv);
        unsigned ax = (unsigned)((fu - (float)x0) * 256.0f), ay = (unsigned)((fv - (float)y0) * 256.0f);
        int xa = wrap(x0, w, binding->wrap_s), xb = wrap(x0 + 1, w, binding->wrap_s);
        int ya = wrap(y0, h, binding->wrap_t), yb = wrap(y0 + 1, h, binding->wrap_t);
        uint32_t p00 = t->pixels[ya * w + xa], p10 = t->pixels[ya * w + xb];
        uint32_t p01 = t->pixels[yb * w + xa], p11 = t->pixels[yb * w + xb], out = 0;
        int k;
        for (k = 0; k < 32; k += 8) {
            unsigned top = (p00 >> k & 0xFF) * (256 - ax) + (p10 >> k & 0xFF) * ax;
            unsigned bottom = (p01 >> k & 0xFF) * (256 - ax) + (p11 >> k & 0xFF) * ax;
            out |= ((top * (256 - ay) + bottom * ay + 0x8000) >> 16) << k;
        }
        return out;
    }
}

static inline int compare(int function, int a, int b)
{
    switch (function) {
    case 0: return 0;
    case 1: return a < b;
    case 2: return a == b;
    case 3: return a <= b;
    case 4: return a > b;
    case 5: return a != b;
    case 6: return a >= b;
    default: return 1;
    }
}

static inline int clamp255(int v)
{
    return v < 0 ? 0 : v > 255 ? 255 : v;
}

/* The konstant selection of a stage: fractions of one, or a konstant register or one of its channels. */
static void konstant(unsigned color_select, unsigned alpha_select, int out[4])
{
    static const int fraction[8] = {255, 223, 191, 159, 128, 96, 64, 32};
    int k;

    if (color_select < 8) {
        out[0] = out[1] = out[2] = fraction[color_select];
    } else if (color_select < 12) {
        out[0] = out[1] = out[2] = 0;
    } else if (color_select < 16) {
        for (k = 0; k < 3; k++) out[k] = gfx.tev_konst[color_select - 12][k];
    } else {
        out[0] = out[1] = out[2] = gfx.tev_konst[color_select & 3][(color_select - 16) >> 2];
    }
    if (alpha_select < 8) out[3] = fraction[alpha_select];
    else if (alpha_select < 16) out[3] = 0;
    else out[3] = gfx.tev_konst[alpha_select & 3][(alpha_select - 16) >> 2];
}

/* One combiner: d + ((1 - c) * a + c * b), with bias, add or subtract, scale and clamp; or, with
 * the bias field at 3, a comparison of a and b that adds c to d. */
static int combine(int a, int b, int c, int d, unsigned bias, unsigned op, unsigned scale, unsigned clamp)
{
    static const int bias_value[3] = {0, 128, -128};
    int blend, result;

    a &= 0xFF, b &= 0xFF, c &= 0xFF;
    c += c >> 7;
    blend = a * (256 - c) + b * c;
    result = (d + bias_value[bias]) * 256 + (op ? -blend : blend);
    if (scale == 1) result *= 2;
    else if (scale == 2) result *= 4;
    else if (scale == 3) result /= 2;
    result = (result + 128) >> 8;
    if (clamp) return clamp255(result);
    return result < -1024 ? -1024 : result > 1023 ? 1023 : result;
}

typedef struct Pixel {
    float color[2][4];
    float tex[8][3];
} Pixel;

/* Run the texture environment. Returns 0 when the alpha compare rejects the pixel. */
static int environment(const Pixel *pixel, int out[4])
{
    int reg[4][4], i, k;
    const Stage *stage = state.stage;

    memcpy(reg, gfx.tev_register, sizeof reg);
    for (i = 0; i < (int)state.stage_count; i++, stage++) {
        int tex[4] = {255, 255, 255, 255}, ras[4] = {0, 0, 0, 0}, konst[4], color[4][3], alpha[4], raw[4];
        int result[4];

        if (stage->tex_enable && state.map[stage->tex_map].texture) {
            const float *coord = pixel->tex[stage->tex_coord];
            float q = coord[2] != 0.0f ? coord[2] : 1.0f;
            uint32_t texel = sample(&state.map[stage->tex_map], coord[0] / q * state.coord_scale[stage->tex_coord][0],
                                    coord[1] / q * state.coord_scale[stage->tex_coord][1]);
            for (k = 0; k < 4; k++) raw[k] = (int)(texel >> (8 * k) & 0xFF);
            for (k = 0; k < 4; k++) tex[k] = raw[stage->tex_swap[k]];
        }
        if (stage->ras_channel < 2) {
            for (k = 0; k < 4; k++) raw[k] = clamp255((int)(pixel->color[stage->ras_channel][k] + 0.5f));
            for (k = 0; k < 4; k++) ras[k] = raw[stage->ras_swap[k]];
        }
        konstant(stage->konst_color, stage->konst_alpha, konst);

        for (k = 0; k < 4; k++) { /* the four inputs of the colour combiner */
            unsigned in = stage->color_in[k];
            int *c = color[k];
            switch (in) {
            case 0: case 2: case 4: case 6: memcpy(c, reg[in >> 1], 3 * sizeof(int)); break;
            case 1: case 3: case 5: case 7: c[0] = c[1] = c[2] = reg[in >> 1][3]; break;
            case 8: memcpy(c, tex, 3 * sizeof(int)); break;
            case 9: c[0] = c[1] = c[2] = tex[3]; break;
            case 10: memcpy(c, ras, 3 * sizeof(int)); break;
            case 11: c[0] = c[1] = c[2] = ras[3]; break;
            case 12: c[0] = c[1] = c[2] = 255; break;
            case 13: c[0] = c[1] = c[2] = 128; break;
            case 14: memcpy(c, konst, 3 * sizeof(int)); break;
            default: c[0] = c[1] = c[2] = 0; break;
            }
            in = stage->alpha_in[k];
            alpha[k] = in < 4 ? reg[in][3] : in == 4 ? tex[3] : in == 5 ? ras[3] : in == 6 ? konst[3] : 0;
        }

        if (stage->color_bias != 3) {
            for (k = 0; k < 3; k++) {
                result[k] = combine(color[0][k], color[1][k], color[2][k], color[3][k], stage->color_bias,
                                    stage->color_op, stage->color_scale, stage->color_clamp);
            }
        } else { /* compare a and b: the scale field picks what is compared, the op field how */
            int same = stage->color_op, pass[3];
            unsigned a = 0, b = 0;
            for (k = 0; k < 3; k++) color[0][k] &= 0xFF, color[1][k] &= 0xFF;
            for (k = 0; k < 3 && k <= (int)stage->color_scale; k++) {
                a |= (unsigned)color[0][k] << (8 * k), b |= (unsigned)color[1][k] << (8 * k);
            }
            for (k = 0; k < 3; k++) {
                if (stage->color_scale == 3) pass[k] = same ? color[0][k] == color[1][k] : color[0][k] > color[1][k];
                else pass[k] = same ? a == b : a > b;
                result[k] = color[3][k] + (pass[k] ? color[2][k] & 0xFF : 0);
                result[k] = stage->color_clamp ? clamp255(result[k]) : result[k];
            }
        }
        if (stage->alpha_bias != 3) {
            result[3] = combine(alpha[0], alpha[1], alpha[2], alpha[3], stage->alpha_bias, stage->alpha_op,
                                stage->alpha_scale, stage->alpha_clamp);
        } else {
            int same = stage->alpha_op, pass;
            if (stage->alpha_scale == 3) {
                pass = same ? (alpha[0] & 0xFF) == (alpha[1] & 0xFF) : (alpha[0] & 0xFF) > (alpha[1] & 0xFF);
            } else { /* the colour inputs' red, green-red or blue-green-red */
                unsigned a = 0, b = 0;
                for (k = 0; k <= (int)stage->alpha_scale; k++) {
                    a |= (unsigned)(color[0][k] & 0xFF) << (8 * k), b |= (unsigned)(color[1][k] & 0xFF) << (8 * k);
                }
                pass = same ? a == b : a > b;
            }
            result[3] = alpha[3] + (pass ? alpha[2] & 0xFF : 0);
            result[3] = stage->alpha_clamp ? clamp255(result[3]) : result[3];
        }
        for (k = 0; k < 3; k++) reg[stage->color_dest][k] = result[k];
        reg[stage->alpha_dest][3] = result[3];
    }
    stage--;
    for (k = 0; k < 3; k++) out[k] = reg[stage->color_dest][k] & 0xFF;
    out[3] = reg[stage->alpha_dest][3] & 0xFF;

    {
        int a = compare(state.compare0, out[3], state.reference0), b = compare(state.compare1, out[3], state.reference1);
        switch (state.compare_logic) {
        case 0: return a && b;
        case 1: return a || b;
        case 2: return a != b;
        default: return a == b;
        }
    }
}

static void fog(int color[4], uint32_t depth)
{
    float e, amount;
    int k, mix;

    if (state.fog_orthographic) {
        e = state.fog_a * (float)depth / 16777216.0f;
    } else { /* GXSetFog: a / (b - z), with b as a 24-bit magnitude and a shift */
        float denominator = (float)state.fog_magnitude - (float)(depth >> state.fog_shift);
        e = denominator != 0.0f ? state.fog_a * 16777216.0f / denominator : 1.0e9f;
    }
    amount = e - state.fog_c;
    amount = amount < 0.0f ? 0.0f : amount > 1.0f ? 1.0f : amount;
    switch (state.fog_type) {
    case 4: amount = 1.0f - powf(2.0f, -8.0f * amount); break;
    case 5: amount = 1.0f - powf(2.0f, -8.0f * amount * amount); break;
    case 6: amount = powf(2.0f, -8.0f * (1.0f - amount)); break;
    case 7: amount = powf(2.0f, -8.0f * (1.0f - amount) * (1.0f - amount)); break;
    default: break;
    }
    mix = (int)(amount * 256.0f);
    for (k = 0; k < 3; k++) color[k] = (color[k] * (256 - mix) + state.fog_color[k] * mix) >> 8;
}

static inline int factor(int which, const int source[4], const int dest[4], int k, int source_side)
{
    switch (which) {
    case 0: return 0;
    case 1: return 255;
    case 2: return source_side ? dest[k] : source[k];             /* the other side's colour */
    case 3: return 255 - (source_side ? dest[k] : source[k]);
    case 4: return source[3];
    case 5: return 255 - source[3];
    case 6: return dest[3];
    default: return 255 - dest[3];
    }
}

/* GXLogicOp, on all the bits of a pixel. The game keeps a count per pixel in the red channel with
 * these while it draws shadow volumes: AND and OR with a constant colour clear and restore one channel
 * and leave the others alone, which no blend factor can do. */
static uint32_t logic_of(int operation, uint32_t s, uint32_t d)
{
    switch (operation) {
    case 0: return 0;
    case 1: return s & d;
    case 2: return s & ~d;
    case 3: return s;
    case 4: return ~s & d;
    case 5: return d;
    case 6: return s ^ d;
    case 7: return s | d;
    case 8: return ~(s | d);
    case 9: return ~(s ^ d);
    case 10: return ~d;
    case 11: return s | ~d;
    case 12: return ~s;
    case 13: return ~s | d;
    case 14: return ~(s & d);
    default: return 0xFFFFFFFFu;
    }
}

static void write_pixel(uint32_t *target, const int source[4])
{
    int dest[4], out[4], k;
    uint32_t old = *target, keep = 0;

    dest[0] = (int)(old & 0xFF), dest[1] = (int)(old >> 8 & 0xFF), dest[2] = (int)(old >> 16 & 0xFF);
    dest[3] = state.frame_has_alpha ? (int)(old >> 24) : 255;
    if (state.subtract) {
        for (k = 0; k < 4; k++) out[k] = clamp255(dest[k] - source[k]);
    } else if (state.blend) {
        for (k = 0; k < 4; k++) {
            int fs = factor(state.source_factor, source, dest, k, 1), fd = factor(state.dest_factor, source, dest, k, 0);
            fs += fs >> 7, fd += fd >> 7;
            out[k] = clamp255((source[k] * fs + dest[k] * fd) >> 8);
        }
    } else if (state.logic >= 0) {
        uint32_t mixed = logic_of(state.logic, GFX_RGBA(source[0], source[1], source[2], source[3]),
                                  GFX_RGBA(dest[0], dest[1], dest[2], dest[3]));
        out[0] = (int)(mixed & 0xFF), out[1] = (int)(mixed >> 8 & 0xFF), out[2] = (int)(mixed >> 16 & 0xFF);
        out[3] = (int)(mixed >> 24);
    } else {
        memcpy(out, source, sizeof out);
    }
    if (state.dest_alpha_on) out[3] = state.dest_alpha;
    if (!state.color_write) keep |= 0x00FFFFFF;
    if (!state.alpha_write) keep |= 0xFF000000;
    *target = (old & keep) | (GFX_RGBA(out[0], out[1], out[2], out[3]) & ~keep);
}

/* -- triangles -------------------------------------------------------------------------------------- */

static void fill(const Screen *v0, const Screen *v1, const Screen *v2)
{
    int64_t x0 = lrintf(v0->x * 16.0f), y0 = lrintf(v0->y * 16.0f);
    int64_t x1 = lrintf(v1->x * 16.0f), y1 = lrintf(v1->y * 16.0f);
    int64_t x2 = lrintf(v2->x * 16.0f), y2 = lrintf(v2->y * 16.0f);
    int64_t area = (x1 - x0) * (y2 - y0) - (x2 - x0) * (y1 - y0);
    int64_t min_x, max_x, min_y, max_y, row[3], step_x[3], step_y[3], bias[3];
    int left, right, top, bottom, x, y, k, n;
    float inverse;

    if (area == 0) return;
    if (area < 0) { /* make it clockwise on the screen */
        const Screen *v = v1;
        int64_t t;
        v1 = v2, v2 = v;
        t = x1, x1 = x2, x2 = t;
        t = y1, y1 = y2, y2 = t;
        area = -area;
    }
    min_x = x0 < x1 ? x0 : x1, min_x = min_x < x2 ? min_x : x2;
    max_x = x0 > x1 ? x0 : x1, max_x = max_x > x2 ? max_x : x2;
    min_y = y0 < y1 ? y0 : y1, min_y = min_y < y2 ? min_y : y2;
    max_y = y0 > y1 ? y0 : y1, max_y = max_y > y2 ? max_y : y2;
    left = (int)(min_x >> 4), right = (int)(max_x >> 4) + 1, top = (int)(min_y >> 4), bottom = (int)(max_y >> 4) + 1;
    if (left < state.left) left = state.left;
    if (top < state.top) top = state.top;
    if (right > state.right) right = state.right;
#ifndef __3DS__
    if (gfx_wide_clip && left < 64) left = 64;
    if (gfx_wide_clip && right > 576) right = 576;
#endif
    if (bottom > state.bottom) bottom = state.bottom;
    if (left >= right || top >= bottom) return;

    {
        /* Edge k is opposite vertex k; its function is positive inside. A pixel on an edge belongs to
         * the triangle only if the edge is a top or a left one. */
        int64_t ax[3] = {x1, x2, x0}, ay[3] = {y1, y2, y0}, bx[3] = {x2, x0, x1}, by[3] = {y2, y0, y1};
        int64_t px = (int64_t)left * 16 + 8, py = (int64_t)top * 16 + 8;
        for (k = 0; k < 3; k++) {
            int64_t dx = bx[k] - ax[k], dy = by[k] - ay[k];
            row[k] = dx * (py - ay[k]) - dy * (px - ax[k]);
            step_x[k] = -dy * 16;
            step_y[k] = dx * 16;
            bias[k] = (dy < 0 || (dy == 0 && dx > 0)) ? 0 : -1;
        }
    }
    inverse = 1.0f / (float)area;
    gfx.triangles++;
    for (k = 0; k < (int)state.stage_count; k++) { /* for the texture dump: these were drawn with */
        if (state.stage[k].tex_enable && state.map[state.stage[k].tex_map].texture) {
            state.map[state.stage[k].tex_map].texture->drawn = gfx.copies;
        }
    }

    for (y = top; y < bottom; y++) {
        int64_t e[3] = {row[0], row[1], row[2]};
        for (x = left; x < right; x++, e[0] += step_x[0], e[1] += step_x[1], e[2] += step_x[2]) {
            float b0, b1, b2, iw, depth_value;
            uint32_t depth, *stored = &gfx.depth[y * EFB_WIDTH + x];
            Pixel pixel;
            int color[4], pass;

            if (((e[0] + bias[0]) | (e[1] + bias[1]) | (e[2] + bias[2])) < 0) continue;
            tally.covered++;
            b0 = (float)e[0] * inverse, b1 = (float)e[1] * inverse, b2 = (float)e[2] * inverse;
            depth_value = b0 * v0->z + b1 * v1->z + b2 * v2->z;
            depth = depth_value <= 0.0f ? 0 : depth_value >= 16777215.0f ? 0xFFFFFF : (uint32_t)depth_value;
            pass = !state.depth_test || compare(state.depth_function, (int)depth, (int)*stored);
            if (state.depth_early) { /* GXSetZCompLoc: depth is tested and written before texturing */
                if (!pass) {
                    tally.depth_failed++;
                    continue;
                }
                if (state.depth_test && state.depth_write) *stored = depth;
            }

            iw = 1.0f / (b0 * v0->iw + b1 * v1->iw + b2 * v2->iw);
            for (n = 0; n < 2; n++) {
                for (k = 0; k < 4; k++) {
                    pixel.color[n][k] = (b0 * v0->color[n][k] + b1 * v1->color[n][k] + b2 * v2->color[n][k]) * iw;
                }
            }
            for (n = 0; n < 8; n++) {
                if (!(state.coords_used >> n & 1)) continue;
                for (k = 0; k < 3; k++) {
                    pixel.tex[n][k] = (b0 * v0->tex[n][k] + b1 * v1->tex[n][k] + b2 * v2->tex[n][k]) * iw;
                }
            }
            if (!environment(&pixel, color)) {
                tally.alpha_failed++;
                continue;
            }
            if (!state.depth_early) {
                if (!pass) {
                    tally.depth_failed++;
                    continue;
                }
                if (state.depth_test && state.depth_write) *stored = depth;
            }
            if (state.fog_type) fog(color, depth);
            write_pixel(&gfx.color[y * EFB_WIDTH + x], color);
            tally.written++;
        }
        row[0] += step_y[0], row[1] += step_y[1], row[2] += step_y[2];
    }
}

/* Clip space to the screen (GXSetViewport: scale and offset, with 342 added to the offsets). */
static void to_screen(const GfxVertex *in, Screen *out)
{
    const uint32_t *viewport = &gfx.xf_register[0x1A];
    static float shift = -1.0f;
    float iw = 1.0f / in->w;
    int n, k;

    /* SOAL_PIXEL_SHIFT, thousandths of a pixel: geometry moved up and left, to set the picture beside
     * an emulator backend that puts the pixel's centre elsewhere (docs/port.md, "Graphics"). */
    if (shift < 0.0f) shift = (float)port_setting_number("SOAL_PIXEL_SHIFT", 0) / 1000.0f;
    out->x = gfx_float(viewport[3]) + gfx_float(viewport[0]) * in->x * iw - (float)state.offset_x - shift;
    out->y = gfx_float(viewport[4]) + gfx_float(viewport[1]) * in->y * iw - (float)state.offset_y - shift;
    out->z = gfx_float(viewport[5]) + gfx_float(viewport[2]) * in->z * iw;
#ifndef __3DS__
    if (gfx_pica_depth && !(gfx.xf_register[0x26] & 1)) { /* gfx_pica.c set_projection, set_final_projection */
        const float units = 16777216.0f, w = gfx_float24(in->w);
        float sz = gfx_float(viewport[2]) / units, oz = gfx_float(viewport[5]) / units;
        float p4 = gfx_float(gfx.xf_register[0x24]), p5 = gfx_float(gfx.xf_register[0x25]), a, b, z;
        if (gfx_pica_depth == 2) a = sz * p4 - (oz - 1.0f), b = sz * p5;
        else a = -sz * p4 + oz, b = -sz * p5;
        z = gfx_float24(gfx_float24(gfx_float24(a) * -w) + gfx_float24(b));
        z = gfx_float24(z * gfx_float24(1.0f / w)); /* Z - 1, or -Z */
        out->z = gfx_pica_depth == 2 ? units + units * z : -units * z;
    } else if (gfx_pica_depth) { /* 2D: its place comes from the CPU, z + w or, reversed, the console's z (put_in) */
        const float units = 16777216.0f;
        float sz = gfx_float(viewport[2]) / units, oz = gfx_float(viewport[5]) / units, z;
        if (gfx_pica_depth == 2) z = gfx_float24(gfx_float24(gfx_float24(sz) * gfx_float24(gfx_layer_z(in->z, sz * units, oz * units))) + gfx_float24(oz - 1.0f));
        else z = gfx_float24(gfx_float24(gfx_float24(-sz) * gfx_float24(in->z + in->w)) + gfx_float24(sz - oz));
        out->z = (gfx_pica_depth == 2 ? units + units * z : -units * z) + 0.5f; /* a step's middle: the interpolation here rounds a whole one down */
    }
#endif
    out->iw = iw;
    for (n = 0; n < 2; n++) {
        for (k = 0; k < 4; k++) out->color[n][k] = in->color[n][k] * iw;
    }
    for (n = 0; n < 8; n++) {
        for (k = 0; k < 3; k++) out->tex[n][k] = in->tex[n][k] * iw;
    }
}

#define VERTEX_FLOATS (sizeof(GfxVertex) / sizeof(float))

static void between(const GfxVertex *a, const GfxVertex *b, float t, GfxVertex *out)
{
    const float *fa = (const float *)a, *fb = (const float *)b;
    float *fo = (float *)out;
    unsigned i;

    for (i = 0; i < VERTEX_FLOATS; i++) fo[i] = fa[i] + (fb[i] - fa[i]) * t;
}

/* Signed distance of a clip-space vertex to plane `plane`; inside is positive. The x and y planes
 * are a guard band well outside the screen, there to keep screen coordinates small. */
static float distance(const GfxVertex *v, int plane, float guard_x, float guard_y)
{
    switch (plane) {
    case 0: return v->w - 1.0e-5f;
    case 1: return v->z + v->w;        /* near */
    case 2: return -v->z;              /* far */
    case 3: return guard_x * v->w + v->x;
    case 4: return guard_x * v->w - v->x;
    case 5: return guard_y * v->w + v->y;
    default: return guard_y * v->w - v->y;
    }
}

static int clip(GfxVertex *polygon, int count, int first_plane, int last_plane)
{
    const uint32_t *viewport = &gfx.xf_register[0x1A];
    float guard_x = 2048.0f / (fabsf(gfx_float(viewport[0])) + 1.0f) + 2.0f;
    float guard_y = 2048.0f / (fabsf(gfx_float(viewport[1])) + 1.0f) + 2.0f;
    GfxVertex other[12];
    int plane, i;

    for (plane = first_plane; plane <= last_plane && count; plane++) {
        int out = 0;
        if (plane == 2 && (gfx.xf_register[0x05] & 1)) continue; /* clipping disabled: keep what is beyond the far plane */
        for (i = 0; i < count; i++) {
            const GfxVertex *a = &polygon[i], *b = &polygon[(i + 1) % count];
            float da = distance(a, plane, guard_x, guard_y), db = distance(b, plane, guard_x, guard_y);
            if (da >= 0.0f) other[out++] = *a;
            if ((da >= 0.0f) != (db >= 0.0f)) between(a, b, da / (da - db), &other[out++]);
        }
        memcpy(polygon, other, (size_t)out * sizeof *polygon);
        count = out;
    }
    return count;
}

static void refresh(void)
{
    if (gfx.state_changed || state.epoch != gfx.texture_epoch) gfx_prepare_state();
}

/* SOAL_TRACE=draw: what the next triangles will be drawn with. */
void gfx_trace_state(void)
{
    unsigned i;

    refresh();
    port_log("GX:   %u stage(s); blend %d subtract %d factors %d/%d; alpha compare %d(%d) %s %d(%d); depth test %d "
             "function %d write %d early %d; colour write %d alpha write %d; cull %u; fog %d; logic %d",
             state.stage_count, state.blend, state.subtract, state.source_factor, state.dest_factor, state.compare0,
             state.reference0, state.compare_logic == 0 ? "and" : state.compare_logic == 1 ? "or" : "xor/xnor",
             state.compare1, state.reference1, state.depth_test, state.depth_function, state.depth_write,
             state.depth_early, state.color_write, state.alpha_write, state.cull, state.fog_type, state.logic);
    for (i = 0; i < state.stage_count; i++) {
        const Stage *stage = &state.stage[i];
        const GfxTexture *t = stage->tex_enable ? state.map[stage->tex_map].texture : NULL;
        port_log("GX:   stage %u: colour %u %u %u %u bias %u op %u scale %u clamp %u to %u; alpha %u %u %u %u bias %u op %u "
                 "scale %u clamp %u to %u; channel %u; konstant %u/%u; texture %s map %u coordinate %u %ux%u format %X "
                 "at %08X wrap %u/%u linear %u; swaps %u%u%u%u/%u%u%u%u",
                 i, stage->color_in[0], stage->color_in[1], stage->color_in[2], stage->color_in[3], stage->color_bias,
                 stage->color_op, stage->color_scale, stage->color_clamp, stage->color_dest, stage->alpha_in[0],
                 stage->alpha_in[1], stage->alpha_in[2], stage->alpha_in[3], stage->alpha_bias, stage->alpha_op,
                 stage->alpha_scale, stage->alpha_clamp, stage->alpha_dest, stage->ras_channel, stage->konst_color,
                 stage->konst_alpha, stage->tex_enable ? "on" : "off", stage->tex_map, stage->tex_coord,
                 t ? t->width : 0, t ? t->height : 0, t ? t->format : 0, t ? t->address : 0,
                 state.map[stage->tex_map].wrap_s, state.map[stage->tex_map].wrap_t, state.map[stage->tex_map].linear,
                 stage->tex_swap[0], stage->tex_swap[1], stage->tex_swap[2], stage->tex_swap[3], stage->ras_swap[0],
                 stage->ras_swap[1], stage->ras_swap[2], stage->ras_swap[3]);
    }
    port_log("GX:   registers: previous %d %d %d %d, c0 %d %d %d %d, c1 %d %d %d %d, c2 %d %d %d %d; konstants %d %d %d %d, "
             "%d %d %d %d", gfx.tev_register[0][0], gfx.tev_register[0][1], gfx.tev_register[0][2], gfx.tev_register[0][3],
             gfx.tev_register[1][0], gfx.tev_register[1][1], gfx.tev_register[1][2], gfx.tev_register[1][3],
             gfx.tev_register[2][0], gfx.tev_register[2][1], gfx.tev_register[2][2], gfx.tev_register[2][3],
             gfx.tev_register[3][0], gfx.tev_register[3][1], gfx.tev_register[3][2], gfx.tev_register[3][3],
             gfx.tev_konst[0][0], gfx.tev_konst[0][1], gfx.tev_konst[0][2], gfx.tev_konst[0][3],
             gfx.tev_konst[1][0], gfx.tev_konst[1][1], gfx.tev_konst[1][2], gfx.tev_konst[1][3]);
}

/* The "draw" trace's last line for a draw (the software rasterizer's numbers; none on the graphics card). */
void gfx_trace_pixels(void)
{
    if (!gfx.gl) {
        port_log("GX:   %u triangles, %u culled; pixels: %u covered, %u failed the depth test, %u the alpha test, %u written",
                 tally.triangles, tally.culled, tally.covered, tally.depth_failed, tally.alpha_failed, tally.written);
    }
    memset(&tally, 0, sizeof tally);
}

void gfx_triangle(const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    GfxVertex polygon[12];
    Screen screen[12];
    float area = 0.0f;
    int count, i;

    if (gfx.gl) {
        gfx_gl_triangle(a, b, c);
        return;
    }
    refresh();
    polygon[0] = *a, polygon[1] = *b, polygon[2] = *c;
    count = clip(polygon, 3, 0, 6);
    if (port_trace("vertex")) {
        port_log("GX:   triangle: %d corners after clipping; scissor %d,%d-%d,%d; cull %u; viewport %g %g %g %g %g %g",
                 count, state.left, state.top, state.right, state.bottom, state.cull, gfx_float(gfx.xf_register[0x1A]),
                 gfx_float(gfx.xf_register[0x1B]), gfx_float(gfx.xf_register[0x1C]), gfx_float(gfx.xf_register[0x1D]),
                 gfx_float(gfx.xf_register[0x1E]), gfx_float(gfx.xf_register[0x1F]));
    }
    tally.triangles++;
    if (count < 3) return;
    for (i = 0; i < count; i++) to_screen(&polygon[i], &screen[i]);
    for (i = 1; i + 1 < count; i++) {
        area += (screen[i].x - screen[0].x) * (screen[i + 1].y - screen[0].y) -
                (screen[i + 1].x - screen[0].x) * (screen[i].y - screen[0].y);
    }
    if (state.cull == 3 || (state.cull == 1 && area < 0.0f) || (state.cull == 2 && area > 0.0f)) tally.culled++;
    /* GXSetCullMode swaps the two values on the way to the register: 1 drops back faces, 2 front
     * faces. A front face is clockwise on the screen. */
    if (state.cull == 3 || (state.cull == 1 && area < 0.0f) || (state.cull == 2 && area > 0.0f)) return;
    if (census_on > 0) {
        unsigned covered = tally.covered, depth_failed = tally.depth_failed, alpha_failed = tally.alpha_failed,
                 written = tally.written;
        for (i = 1; i + 1 < count; i++) fill(&screen[0], &screen[i], &screen[i + 1]);
        census[gfx_raster_tag & 1].triangles++;
        census[gfx_raster_tag & 1].covered += tally.covered - covered;
        census[gfx_raster_tag & 1].depth_failed += tally.depth_failed - depth_failed;
        census[gfx_raster_tag & 1].alpha_failed += tally.alpha_failed - alpha_failed;
        census[gfx_raster_tag & 1].written += tally.written - written;
        return;
    }
    for (i = 1; i + 1 < count; i++) fill(&screen[0], &screen[i], &screen[i + 1]);
}

/* A line or a point as a screen-aligned quad around its centre (GXSetLineWidth and GXSetPointSize
 * count in sixths of a pixel). */
static void quad(const Screen *a, const Screen *b, float px, float py, float qx, float qy)
{
    Screen corner[4];

    /* a - p - q, a + p - q, b + p + q, b - p + q */
    corner[0] = *a, corner[1] = *a, corner[2] = *b, corner[3] = *b;
    corner[0].x += -px - qx, corner[0].y += -py - qy;
    corner[1].x += px - qx, corner[1].y += py - qy;
    corner[2].x += px + qx, corner[2].y += py + qy;
    corner[3].x += -px + qx, corner[3].y += -py + qy;
    fill(&corner[0], &corner[1], &corner[2]);
    fill(&corner[0], &corner[2], &corner[3]);
}

void gfx_line(const GfxVertex *a, const GfxVertex *b)
{
    GfxVertex ends[12];
    Screen screen[2];
    float width, dx, dy, length;

    if (gfx.gl) {
        gfx_gl_line(a, b);
        return;
    }
    refresh();
    ends[0] = *a, ends[1] = *b;
    /* A segment as a two-cornered polygon: clipping it against one plane leaves 0 or 2 vertices. */
    if (clip(ends, 2, 0, 2) < 2) return;
    to_screen(&ends[0], &screen[0]);
    to_screen(&ends[1], &screen[1]);
    width = (float)(gfx.bp[0x22] & 0xFF) / 12.0f;
    if (width < 0.5f) width = 0.5f;
    dx = screen[1].x - screen[0].x, dy = screen[1].y - screen[0].y;
    length = sqrtf(dx * dx + dy * dy);
    if (length <= 0.0f) return;
    quad(&screen[0], &screen[1], -dy / length * width, dx / length * width, 0.0f, 0.0f);
}

void gfx_point(const GfxVertex *a)
{
    GfxVertex centre = *a;
    Screen screen;
    float size;

    if (gfx.gl) {
        gfx_gl_point(a);
        return;
    }
    refresh();
    if (clip(&centre, 1, 0, 2) < 1) return;
    to_screen(&centre, &screen);
    size = (float)(gfx.bp[0x22] >> 8 & 0xFF) / 12.0f;
    if (size < 0.5f) size = 0.5f;
    quad(&screen, &screen, size, 0.0f, 0.0f, size);
}
