/* Vertices: decoding the game's vertex formats, the transform unit (matrices, lighting, texture
 * coordinate generation) and primitive assembly. Host code; see gfx.h.
 *
 * Layouts: the vertex descriptor and formats are assembled in GXAttr.c (GXSetVtxDesc,
 * GXSetVtxAttrFmt), the channel controls and lights in GXLight.c, the texture coordinate generators in
 * GXAttr.c (GXSetTexCoordGen2), projection and matrices in GXTransform.c. */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"
#include "ninja_native.h"

enum { DIRECT = GFX_VTX_DIRECT, INDEX8 = GFX_VTX_INDEX8, INDEX16 = GFX_VTX_INDEX16 };
typedef GfxLayout Layout;

typedef struct Raw {
    float pos[3], nrm[3], tex[8][2];
    float col[2][4];
    uint8_t has_col[2];
    uint8_t matrix[9];
} Raw;

static const uint8_t number_size[8] = {1, 1, 2, 2, 4, 1, 1, 1};
static const uint8_t color_size[8] = {2, 3, 4, 2, 3, 4, 4, 4};

static unsigned reference_size(unsigned how, unsigned direct)
{
    return how == DIRECT ? direct : how == INDEX8 ? 1 : how == INDEX16 ? 2 : 0;
}

/* A vertex's layout from the descriptor (lo, hi) and the format's three words. */
static void make_layout(Layout *out, uint32_t lo, uint32_t hi, uint32_t a, uint32_t b, uint32_t c)
{
    unsigned i, size = 0;

    memset(out, 0, sizeof *out);
    for (i = 0; i < 9; i++) {
        out->matrix[i] = lo >> i & 1;
        size += out->matrix[i];
    }
    out->pos = lo >> 9 & 3;
    out->nrm = lo >> 11 & 3;
    out->col[0] = lo >> 13 & 3;
    out->col[1] = lo >> 15 & 3;
    for (i = 0; i < 8; i++) out->tex[i] = hi >> (2 * i) & 3;

    out->pos_count = (a & 1) ? 3 : 2;
    out->pos_type = a >> 1 & 7;
    out->pos_shift = a >> 4 & 31;
    out->nrm_count = (a >> 9 & 1) ? 9 : 3;
    out->nrm_type = a >> 10 & 7;
    out->nrm_index3 = a >> 31 & 1;
    out->col_type[0] = a >> 14 & 7;
    out->col_type[1] = a >> 18 & 7;
    out->tex_count[0] = (a >> 21 & 1) ? 2 : 1;
    out->tex_type[0] = a >> 22 & 7;
    out->tex_shift[0] = a >> 25 & 31;
    for (i = 1; i < 4; i++) {
        unsigned at = 9 * (i - 1);
        out->tex_count[i] = (b >> at & 1) ? 2 : 1;
        out->tex_type[i] = b >> (at + 1) & 7;
        out->tex_shift[i] = b >> (at + 4) & 31;
    }
    out->tex_count[4] = (b >> 27 & 1) ? 2 : 1;
    out->tex_type[4] = b >> 28 & 7;
    out->tex_shift[4] = c & 31;
    for (i = 5; i < 8; i++) {
        unsigned at = 5 + 9 * (i - 5);
        out->tex_count[i] = (c >> at & 1) ? 2 : 1;
        out->tex_type[i] = c >> (at + 1) & 7;
        out->tex_shift[i] = c >> (at + 4) & 31;
    }

    size += reference_size(out->pos, out->pos_count * number_size[out->pos_type]);
    if (out->nrm == DIRECT) size += out->nrm_count * number_size[out->nrm_type];
    else if (out->nrm) size += (out->nrm_count == 9 && out->nrm_index3 ? 3 : 1) * (out->nrm == INDEX8 ? 1 : 2);
    for (i = 0; i < 2; i++) size += reference_size(out->col[i], color_size[out->col_type[i]]);
    for (i = 0; i < 8; i++) size += reference_size(out->tex[i], out->tex_count[i] * number_size[out->tex_type[i]]);
    out->size = size;
    out->pos_scale = 1.0f / (float)(1u << out->pos_shift);
    out->nrm_scale = 1.0f / (float)(1u << (out->nrm_type == 1 ? 6 : out->nrm_type == 3 ? 14 : 0));
    for (i = 0; i < 8; i++) out->tex_scale[i] = 1.0f / (float)(1u << out->tex_shift[i]);
}

/* The layout of a vertex in `format`, kept per format and worked out again only when the descriptor or
 * the format changed: asked for every primitive, it cost about 315 instructions a time. */
static const Layout *layout_of(unsigned format)
{
    static Layout layouts[8];
    static uint32_t keys[8][5], known;
    uint32_t lo = gfx.vcd_lo, hi = gfx.vcd_hi;
    uint32_t a = gfx.vat_a[format], b = gfx.vat_b[format], c = gfx.vat_c[format];
    uint32_t *key = keys[format];

    if (!(known >> format & 1 && key[0] == lo && key[1] == hi && key[2] == a && key[3] == b && key[4] == c)) {
        known |= 1u << format;
        key[0] = lo, key[1] = hi, key[2] = a, key[3] = b, key[4] = c;
        make_layout(&layouts[format], lo, hi, a, b, c);
    }
    return &layouts[format];
}

unsigned gfx_vertex_size(unsigned format)
{
    return layout_of(format)->size;
}

/* A fixed-point number is scaled by 1 / 2^shift (`scale`, from the layout). */
static float number(const uint8_t *p, unsigned type, float scale)
{
    switch (type) {
    case 0: return (float)p[0] * scale;
    case 1: return (float)(int8_t)p[0] * scale;
    case 2: return (float)be16(p) * scale;
    case 3: return (float)(int16_t)be16(p) * scale;
    default: return gfx_float(be32(p));
    }
}

static void color(const uint8_t *p, unsigned type, float out[4])
{
    unsigned r, g, b, a = 255, v;

    switch (type) {
    case 0: /* RGB565 */
        v = be16(p);
        r = v >> 11 & 31, g = v >> 5 & 63, b = v & 31;
        r = r << 3 | r >> 2, g = g << 2 | g >> 4, b = b << 3 | b >> 2;
        break;
    case 1: /* RGB8 */
    case 2: /* RGBX8 */
        r = p[0], g = p[1], b = p[2];
        break;
    case 3: /* RGBA4 */
        v = be16(p);
        r = (v >> 12 & 15) * 17, g = (v >> 8 & 15) * 17, b = (v >> 4 & 15) * 17, a = (v & 15) * 17;
        break;
    case 4: /* RGBA6 */
        v = (unsigned)p[0] << 16 | (unsigned)p[1] << 8 | p[2];
        r = v >> 18 & 63, g = v >> 12 & 63, b = v >> 6 & 63, a = v & 63;
        r = r << 2 | r >> 4, g = g << 2 | g >> 4, b = b << 2 | b >> 4, a = a << 2 | a >> 4;
        break;
    default: /* RGBA8 */
        r = p[0], g = p[1], b = p[2], a = p[3];
        break;
    }
    out[0] = (float)r, out[1] = (float)g, out[2] = (float)b, out[3] = (float)a;
}

/* The data a draw reads by index can be collected when the draw arrives and handed back when it is
 * drawn, for a frame that is drawn late (gfx_fifo.c, "frames that are not drawn"): the game computes
 * some arrays anew for every model. `references` is that data, one piece per indexed attribute of
 * every vertex, in the order decode() asks for them. */
static uint8_t *references;
static uint32_t reference_count, reference_room;
static const uint8_t *given;
static enum { FROM_MEMORY, COLLECT, GIVEN } reference_mode;

/* Where the data of one attribute of this vertex is: in the stream, or in the attribute's array. */
static const uint8_t *locate(const uint8_t **stream, unsigned how, unsigned direct, unsigned array, unsigned bytes)
{
    static const uint8_t zero[64];
    const uint8_t *p = *stream, *source;
    unsigned index;

    if (how == DIRECT) {
        *stream += direct;
        return p;
    }
    if (how == INDEX8) {
        index = p[0];
        *stream += 1;
    } else {
        index = be16(p);
        *stream += 2;
    }
    if (reference_mode == GIVEN) {
        given += bytes;
        return given - bytes;
    }
    source = gfx_ram(gfx.array_base[array] + index * gfx.array_stride[array], bytes);
    if (reference_mode == COLLECT) {
        if (reference_count + bytes > reference_room) {
            reference_room = (reference_count + bytes) * 2 + 0x1000;
            references = realloc(references, reference_room);
            if (!references) port_fatal("GX: no memory for a draw's indexed data");
        }
        memcpy(references + reference_count, source ? source : zero, bytes);
        reference_count += bytes;
    }
    return source;
}

static const uint8_t *decode(const uint8_t *p, const Layout *layout, Raw *raw)
{
    static const uint8_t zero[64];
    const uint8_t *at;
    unsigned i, k, size;

    /* The default matrix indices (GXSetCurrentMtx and the texture matrices of the generators). */
    raw->matrix[0] = gfx.matrix_index_a & 63;
    for (i = 0; i < 4; i++) raw->matrix[1 + i] = gfx.matrix_index_a >> (6 + 6 * i) & 63;
    for (i = 0; i < 4; i++) raw->matrix[5 + i] = gfx.matrix_index_b >> (6 * i) & 63;
    for (i = 0; i < 9; i++) {
        if (layout->matrix[i]) raw->matrix[i] = *p++ & 63;
    }
    if (layout->pos) {
        size = number_size[layout->pos_type];
        at = locate(&p, layout->pos, layout->pos_count * size, 0, layout->pos_count * size);
        if (!at) at = zero;
        for (k = 0; k < layout->pos_count; k++) raw->pos[k] = number(at + k * size, layout->pos_type, layout->pos_scale);
        if (layout->pos_count == 2) raw->pos[2] = 0.0f;
    } else {
        raw->pos[0] = raw->pos[1] = raw->pos[2] = 0.0f;
    }
    if (layout->nrm) {
        size = number_size[layout->nrm_type];
        at = locate(&p, layout->nrm, layout->nrm_count * size, 1, 3 * size);
        if (layout->nrm != DIRECT && layout->nrm_count == 9 && layout->nrm_index3) {
            p += 2 * (layout->nrm == INDEX8 ? 1 : 2); /* the binormal's and tangent's own indices */
        }
        if (!at) at = zero;
        for (k = 0; k < 3; k++) raw->nrm[k] = number(at + k * size, layout->nrm_type, layout->nrm_scale);
    } else {
        raw->nrm[0] = raw->nrm[1] = raw->nrm[2] = 0.0f;
    }
    for (i = 0; i < 2; i++) {
        raw->col[i][0] = raw->col[i][1] = raw->col[i][2] = raw->col[i][3] = 255.0f;
        raw->has_col[i] = 0;
        if (!layout->col[i]) continue;
        size = color_size[layout->col_type[i]];
        at = locate(&p, layout->col[i], size, 2 + i, size);
        if (at) color(at, layout->col_type[i], raw->col[i]);
        raw->has_col[i] = 1;
    }
    for (i = 0; i < 8; i++) {
        raw->tex[i][0] = raw->tex[i][1] = 0.0f;
        if (!layout->tex[i]) continue;
        size = number_size[layout->tex_type[i]];
        at = locate(&p, layout->tex[i], layout->tex_count[i] * size, 4 + i, layout->tex_count[i] * size);
        if (!at) at = zero;
        for (k = 0; k < layout->tex_count[i]; k++) {
            raw->tex[i][k] = number(at + k * size, layout->tex_type[i], layout->tex_scale[i]);
        }
    }
    return p;
}

static float dot3(const float a[3], const float b[3])
{
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}

static void unpack_color(uint32_t value, float out[4])
{
    out[0] = (float)(value >> 24), out[1] = (float)(value >> 16 & 0xFF);
    out[2] = (float)(value >> 8 & 0xFF), out[3] = (float)(value & 0xFF);
}

/* What the lighting reads from the transform unit, unpacked once a draw (the registers and the lights
 * cannot change inside one): the same numbers the per-vertex code made before, so the same results. */
typedef struct Light {
    float color[4], position[3], direction[3], a[3], k[3];
} Light;

static struct {
    unsigned channels, generators;
    float material[2][4], ambient[2][4];
    Light light[8];
    int normal; /* a lit channel has lights: the vertex's normal is needed */
} lit;

/* Per vertex, the direction and distance to each light, worked out when a channel first needs them and
 * shared by the colour and the alpha control. */
typedef struct Toward {
    float to_light[3], distance2, distance;
} Toward;

static unsigned light_mask(uint32_t control)
{
    return (control >> 2 & 0xF) | (control >> 11 & 0xF) << 4;
}

static void prepare_lighting(void)
{
    unsigned i, light, mask = 0, k;

    lit.channels = gfx.xf_register[0x09] & 3;
    lit.generators = gfx.xf_register[0x3F] & 15;
    lit.normal = 0;
    for (i = 0; i < 2 && i < lit.channels; i++) {
        uint32_t color_control = gfx.xf_register[0x0E + i], alpha_control = gfx.xf_register[0x10 + i];
        unpack_color(gfx.xf_register[0x0C + i], lit.material[i]);
        unpack_color(gfx.xf_register[0x0A + i], lit.ambient[i]);
        if (color_control & 2) mask |= light_mask(color_control);
        if (alpha_control & 2) mask |= light_mask(alpha_control);
    }
    lit.normal = mask != 0;
    for (light = 0; light < 8; light++) {
        const uint32_t *words = &gfx.xf_memory[0x600 + 16 * light];
        Light *l = &lit.light[light];
        if (!(mask >> light & 1)) continue;
        unpack_color(words[3], l->color);
        for (k = 0; k < 3; k++) {
            l->position[k] = gfx_float(words[10 + k]);
            l->direction[k] = gfx_float(words[13 + k]);
            l->a[k] = gfx_float(words[4 + k]);
            l->k[k] = gfx_float(words[7 + k]);
        }
    }
}

/* One channel control (colour or alpha) applied to components first..last-1 of `out`. */
static void light_channel(uint32_t control, const float material[4], const float ambient[4],
                          const float view[3], const float normal[3], Toward toward[8], unsigned *known,
                          float out[4], int first, int last)
{
    float sum[4];
    unsigned mask = light_mask(control), light;
    unsigned diffuse_function = control >> 7 & 3;
    int attenuate = (int)(control >> 9 & 1), spot = (int)(control >> 10 & 1), k;

    if (!(control & 2)) { /* lighting off: the material colour */
        for (k = first; k < last; k++) out[k] = material[k];
        return;
    }
    for (k = first; k < last; k++) sum[k] = ambient[k];
    for (light = 0; light < 8; light++) {
        const Light *l = &lit.light[light];
        Toward *t = &toward[light];
        float attenuation = 1.0f, diffuse = 1.0f;

        if (!(mask >> light & 1)) continue;
        if (!(*known >> light & 1)) {
            *known |= 1u << light;
            for (k = 0; k < 3; k++) t->to_light[k] = l->position[k] - view[k];
            t->distance2 = dot3(t->to_light, t->to_light);
            t->distance = sqrtf(t->distance2);
            if (t->distance > 0.0f) {
                for (k = 0; k < 3; k++) t->to_light[k] /= t->distance;
            }
        }
        if (attenuate) {
            float cosine, numerator, denominator;
            if (spot) { /* angle to the light's axis, and distance */
                cosine = dot3(t->to_light, l->direction);
                if (cosine < 0.0f) cosine = 0.0f;
                numerator = l->a[0] + l->a[1] * cosine + l->a[2] * cosine * cosine;
                denominator = l->k[0] + l->k[1] * t->distance + l->k[2] * t->distance2;
            } else { /* specular: the half angle is stored where the direction is */
                cosine = dot3(normal, t->to_light) >= 0.0f ? dot3(normal, l->direction) : 0.0f;
                if (cosine < 0.0f) cosine = 0.0f;
                numerator = l->a[0] + l->a[1] * cosine + l->a[2] * cosine * cosine;
                denominator = l->k[0] + l->k[1] * cosine + l->k[2] * cosine * cosine;
            }
            if (numerator < 0.0f) numerator = 0.0f;
            attenuation = denominator != 0.0f ? numerator / denominator : 0.0f;
        }
        if (diffuse_function) {
            diffuse = dot3(normal, t->to_light);
            if (diffuse_function == 2 && diffuse < 0.0f) diffuse = 0.0f;
        }
        for (k = first; k < last; k++) sum[k] += attenuation * diffuse * l->color[k];
    }
    for (k = first; k < last; k++) {
        float value = sum[k] < 0.0f ? 0.0f : sum[k] > 255.0f ? 255.0f : sum[k];
        out[k] = material[k] * value / 255.0f;
    }
}

/* The texture coordinates of the generators in `wanted` (a bit each), from the vertex and, for those
 * made from a lit colour, out->color. */
static void generate(const Raw *raw, GfxVertex *out, unsigned generators, unsigned wanted)
{
    float length;
    unsigned i, k;

    for (i = 0; i < generators; i++) {
        if (!(wanted >> i & 1)) continue;
        uint32_t info = gfx.xf_register[0x40 + i];
        unsigned type = info >> 4 & 7, row = info >> 7 & 31;
        float *tex = out->tex[i], in[3] = {0.0f, 0.0f, 1.0f};

        if (type == 2 || type == 3) { /* from a lit colour: red and green */
            tex[0] = out->color[type - 2][0] / 255.0f;
            tex[1] = out->color[type - 2][1] / 255.0f;
            tex[2] = 1.0f;
        } else {
            const uint32_t *m = &gfx.xf_memory[raw->matrix[1 + i] * 4];
            if (row == 0) memcpy(in, raw->pos, sizeof in);
            else if (row == 1) memcpy(in, raw->nrm, sizeof in);
            else if (row >= 5 && row <= 12) in[0] = raw->tex[row - 5][0], in[1] = raw->tex[row - 5][1];
            if (!(info >> 2 & 1)) in[2] = 1.0f; /* input form (s, t, 1, 1) */
            for (k = 0; k < 3; k++) {
                tex[k] = gfx_float(m[4 * k]) * in[0] + gfx_float(m[4 * k + 1]) * in[1] +
                         gfx_float(m[4 * k + 2]) * in[2] + gfx_float(m[4 * k + 3]);
            }
            if (!(info >> 1 & 1)) tex[2] = 1.0f; /* two rows: s and t only */
        }
        if (gfx.xf_register[0x12] & 1) { /* the second (post-transform) matrix */
            uint32_t post = gfx.xf_register[0x50 + i];
            const uint32_t *m = &gfx.xf_memory[0x500 + (post & 63) * 4];
            float t[3];
            memcpy(t, tex, sizeof t);
            if (post >> 8 & 1) {
                length = sqrtf(dot3(t, t));
                if (length > 0.0f) t[0] /= length, t[1] /= length, t[2] /= length;
            }
            for (k = 0; k < 3; k++) {
                tex[k] = gfx_float(m[4 * k]) * t[0] + gfx_float(m[4 * k + 1]) * t[1] +
                         gfx_float(m[4 * k + 2]) * t[2] + gfx_float(m[4 * k + 3]);
            }
        }
    }
}

#ifndef __3DS__
#ifndef __3DS__
int gfx_pica_depth; /* gfx.h */

/* A row of a matrix with a position, as the PICA's shader makes it. */
static float row24(const float m[4], const float at[3])
{
    float sum = gfx_float24(gfx_float24(m[0]) * gfx_float24(at[0]));
    sum = gfx_float24(sum + gfx_float24(gfx_float24(m[1]) * gfx_float24(at[1])));
    sum = gfx_float24(sum + gfx_float24(gfx_float24(m[2]) * gfx_float24(at[2])));
    return gfx_float24(sum + gfx_float24(m[3]));
}
#endif

/* SOAL_WIDE_VIEW=1, a testing aid of the PC's: the 3DS's picture of 400 pixels (gfx_pica.c picture_begin) squeezed into
 * the console's 640, to see what the game draws at the sides that its own picture does not show. Models get the wider
 * view; flat draws go where gfx_pica.c puts them (wide_place): stretched, wider, with bands at their sides, or within
 * the console's 4:3 (columns 64 to 576 here). */
static float wide_view = 1.0f; /* this draw's: 0.8 squeezed */
static float wide_shift;       /* and what it moves by: an anchored widget (gfx.h gfx_anchor), GFX_SPAN_FILL's */
static float wide_rows = 1.0f; /* and its height, about the middle row (GfxSpan.fill_rows) */
int gfx_wide_clip;             /* gfx.h */
float gfx_pica_span_reach = 320.0f; /* gfx.h: 400 with SOAL_WIDE_VIEW */
int gfx_pica_span_more(void) { return 1; }
static int wide_copy = -1;      /* this draw's: the coordinate that reads a copy of the squeezed frame, -1 none */
static float wide_scale, wide_move; /* that coordinate's s: times this, plus this */
/* Where the last copies of the frame went (Ninja's shadows make two in a round, at four places), how many texels they cover, and some of
 * their words: a place holds a copy until the game writes something else there. */
#define WIDE_SAMPLES 64
#define WIDE_COPIES 16
static struct WideCopy {
    uint32_t address, bytes, sample[WIDE_SAMPLES];
    unsigned across, down;
} wide_copied[WIDE_COPIES];

static void wide_sample(const struct WideCopy *copy, uint32_t sample[WIDE_SAMPLES])
{
    const uint8_t *at = gfx_ram(copy->address, copy->bytes);
    unsigned i;
    for (i = 0; i < WIDE_SAMPLES; i++) sample[i] = at ? be32(at + (copy->bytes / WIDE_SAMPLES * i & ~3u)) : 0;
}

void gfx_wide_copy(uint32_t address, unsigned bytes, unsigned across, unsigned down) /* gfx_tex.c, after each */
{
    static unsigned next;
    unsigned i;

    for (i = 0; i < WIDE_COPIES; i++) if (wide_copied[i].address == (address & 0x1FFFFFFF)) break;
    if (i == WIDE_COPIES) i = next++ % WIDE_COPIES;
    wide_copied[i].address = address & 0x1FFFFFFF, wide_copied[i].bytes = bytes;
    wide_copied[i].across = across, wide_copied[i].down = down;
    wide_sample(&wide_copied[i], wide_copied[i].sample);
}

static int gfx_gl_copy_texels(uint32_t address, unsigned *across, unsigned *down)
{
    uint32_t now[WIDE_SAMPLES];
    unsigned i;

    address &= 0x1FFFFFFF;
    for (i = 0; address && i < WIDE_COPIES; i++) {
        if (wide_copied[i].address != address) continue;
        wide_sample(&wide_copied[i], now);
        if (memcmp(now, wide_copied[i].sample, sizeof now)) return 0;
        *across = wide_copied[i].across, *down = wide_copied[i].down;
        return 1;
    }
    return 0;
}

int gfx_span_copy_at(uint32_t address)
{
    unsigned across, down;
    return gfx_gl_copy_texels(address, &across, &down);
}
#endif

static void transform(const Raw *raw, GfxVertex *out)
{
    const uint32_t *matrix = &gfx.xf_memory[raw->matrix[0] * 4];
    const uint32_t *normal_matrix = &gfx.xf_memory[0x400 + 3 * (raw->matrix[0] & 31)];
    const uint32_t *projection = &gfx.xf_register[0x20];
    float view[3], normal[3] = {0.0f, 0.0f, 0.0f}, length;
    unsigned channels = lit.channels, generators = lit.generators, i, k, known = 0;
    Toward toward[8];

    for (k = 0; k < 3; k++) {
        view[k] = gfx_float(matrix[4 * k]) * raw->pos[0] + gfx_float(matrix[4 * k + 1]) * raw->pos[1] +
                  gfx_float(matrix[4 * k + 2]) * raw->pos[2] + gfx_float(matrix[4 * k + 3]);
    }
#ifndef __3DS__
    for (k = 0; gfx_pica_depth && !(projection[6] & 1) && k < 3; k++) {
        float row[4] = {gfx_float(matrix[4 * k]), gfx_float(matrix[4 * k + 1]), gfx_float(matrix[4 * k + 2]),
                        gfx_float(matrix[4 * k + 3])};
        view[k] = row24(row, raw->pos);
    }
#endif
    if (lit.normal) { /* only lighting reads it */
        for (k = 0; k < 3; k++) {
            normal[k] = gfx_float(normal_matrix[3 * k]) * raw->nrm[0] +
                        gfx_float(normal_matrix[3 * k + 1]) * raw->nrm[1] +
                        gfx_float(normal_matrix[3 * k + 2]) * raw->nrm[2];
        }
        length = sqrtf(dot3(normal, normal));
        if (length > 0.0f) {
            for (k = 0; k < 3; k++) normal[k] /= length;
        }
    }
    /* GXSetProjection: six numbers and the type (0 perspective, 1 orthographic). */
    if (projection[6] & 1) {
        out->x = gfx_float(projection[0]) * view[0] + gfx_float(projection[1]);
        out->y = gfx_float(projection[2]) * view[1] + gfx_float(projection[3]);
        out->z = gfx_float(projection[4]) * view[2] + gfx_float(projection[5]);
        out->w = 1.0f;
    } else {
        out->x = gfx_float(projection[0]) * view[0] + gfx_float(projection[1]) * view[2];
        out->y = gfx_float(projection[2]) * view[1] + gfx_float(projection[3]) * view[2];
        out->z = gfx_float(projection[4]) * view[2] + gfx_float(projection[5]);
        out->w = -view[2];
    }
#ifndef __3DS__
    out->x = out->x * wide_view + wide_shift;
    out->y *= wide_rows;
#endif

    for (i = 0; i < 2; i++) {
        float material[4], ambient[4];
        if (i >= channels) { /* no lit channel: the vertex colour passes through */
            memcpy(out->color[i], raw->col[i], sizeof out->color[i]);
            continue;
        }
        memcpy(material, lit.material[i], sizeof material);
        memcpy(ambient, lit.ambient[i], sizeof ambient);
        if (gfx.xf_register[0x0E + i] & 1) memcpy(material, raw->col[i], 3 * sizeof(float));
        if (gfx.xf_register[0x0E + i] & 0x40) memcpy(ambient, raw->col[i], 3 * sizeof(float));
        if (gfx.xf_register[0x10 + i] & 1) material[3] = raw->col[i][3];
        if (gfx.xf_register[0x10 + i] & 0x40) ambient[3] = raw->col[i][3];
        light_channel(gfx.xf_register[0x0E + i], material, ambient, view, normal, toward, &known, out->color[i], 0, 3);
        light_channel(gfx.xf_register[0x10 + i], material, ambient, view, normal, toward, &known, out->color[i], 3, 4);
    }

    out->untransformed = 0;
    generate(raw, out, generators, ~0u);
#ifndef __3DS__
    if (wide_copy >= 0) out->tex[wide_copy][0] = wide_scale * out->tex[wide_copy][0] + wide_move * out->tex[wide_copy][2];
#endif
}

/* The vertex for a back end that transforms and lights it on the graphics card (gfx.h): `gpu` is what
 * gfx_gl_gpu_draw answered, the texture coordinates it reads in its low bits. */
static void untransformed(const Raw *raw, GfxVertex *out, unsigned gpu)
{
    out->x = raw->pos[0], out->y = raw->pos[1], out->z = raw->pos[2], out->w = 1.0f;
    memcpy(out->color, raw->col, sizeof out->color);
    memcpy(out->normal, raw->nrm, sizeof out->normal);
    out->matrix = raw->matrix[0];
    out->untransformed = 1;
    generate(raw, out, lit.generators, gpu & 0xFF);
}

void (*gfx_check_vertex)(const GfxVertex *untransformed, const GfxVertex *transformed);

static void vertex(const Raw *raw, GfxVertex *out, unsigned gpu)
{
    if (gpu) {
        untransformed(raw, out, gpu);
        if (gfx_check_vertex) {
            GfxVertex cpu;
            transform(raw, &cpu);
            gfx_check_vertex(out, &cpu);
        }
    } else {
        transform(raw, out);
    }
}

/* decode() without the decoding: asks for a vertex's attributes in the same order. */
static const uint8_t *walk(const uint8_t *p, const Layout *layout)
{
    unsigned i, size;

    for (i = 0; i < 9; i++) p += layout->matrix[i];
    if (layout->pos) {
        size = layout->pos_count * number_size[layout->pos_type];
        locate(&p, layout->pos, size, 0, size);
    }
    if (layout->nrm) {
        size = number_size[layout->nrm_type];
        locate(&p, layout->nrm, layout->nrm_count * size, 1, 3 * size);
        if (layout->nrm != DIRECT && layout->nrm_count == 9 && layout->nrm_index3) {
            p += 2 * (layout->nrm == INDEX8 ? 1 : 2);
        }
    }
    for (i = 0; i < 2; i++) {
        if (!layout->col[i]) continue;
        size = color_size[layout->col_type[i]];
        locate(&p, layout->col[i], size, 2 + i, size);
    }
    for (i = 0; i < 8; i++) {
        if (!layout->tex[i]) continue;
        size = layout->tex_count[i] * number_size[layout->tex_type[i]];
        locate(&p, layout->tex[i], size, 4 + i, size);
    }
    return p;
}

/* The data that the draw at `data` reads by index, and its size; NULL for a draw that reads none. */
const uint8_t *gfx_draw_references(unsigned format, unsigned count, const uint8_t *data, uint32_t *size)
{
    const Layout *layout;
    unsigned i;

    *size = 0;
    if (!((gfx.vcd_lo >> 9 & 0xAA) || (gfx.vcd_hi & 0xAAAA))) return NULL; /* no attribute is an index */
    layout = layout_of(format);
    reference_count = 0;
    reference_mode = COLLECT;
    for (i = 0; i < count; i++) data = walk(data, layout);
    reference_mode = FROM_MEMORY;
    *size = reference_count;
    return references;
}

/* The next draw reads its indexed data from `data`, as gfx_draw_references collected it. */
void gfx_draw_with(const uint8_t *data)
{
    given = data;
}

/* -- for a thread that frames the stream ahead of the one that draws it (gfx_fifo.c) ------------------ */

/* The same as layout_of, gfx_vertex_size and gfx_draw_references, from that thread's own copy of the
 * command processor's registers (`cp`) and into its own buffer: nothing here touches what the drawing
 * thread uses. */
/* What the framing thread collects from a vertex: where each index is in it, the index's size, the array
 * and the bytes read there, in walk()'s order (what locate() reads with an index: a normal's three values
 * even when the vertex has nine, as the binormal and tangent indices are skipped). Worked out once per
 * layout, so that a draw's vertices are not walked attribute by attribute. */
typedef struct Plan {
    unsigned entries, bytes; /* bytes: what one vertex reads by index */
    struct { uint8_t at, wide, array, bytes; } entry[12];
} Plan;

static void plan_add(Plan *plan, unsigned *at, unsigned how, unsigned direct, unsigned array, unsigned bytes)
{
    if (how == DIRECT) {
        *at += direct;
        return;
    }
    plan->entry[plan->entries].at = (uint8_t)*at;
    plan->entry[plan->entries].wide = how == INDEX16;
    plan->entry[plan->entries].array = (uint8_t)array;
    plan->entry[plan->entries].bytes = (uint8_t)bytes;
    plan->entries++;
    plan->bytes += bytes;
    *at += how == INDEX16 ? 2 : 1;
}

static void make_plan(Plan *plan, const Layout *layout)
{
    unsigned at = 0, i, size;

    plan->entries = plan->bytes = 0;
    for (i = 0; i < 9; i++) at += layout->matrix[i];
    if (layout->pos) {
        size = layout->pos_count * number_size[layout->pos_type];
        plan_add(plan, &at, layout->pos, size, 0, size);
    }
    if (layout->nrm) {
        size = number_size[layout->nrm_type];
        plan_add(plan, &at, layout->nrm, layout->nrm_count * size, 1, 3 * size);
        if (layout->nrm != DIRECT && layout->nrm_count == 9 && layout->nrm_index3) at += 2 * (layout->nrm == INDEX8 ? 1 : 2);
    }
    for (i = 0; i < 2; i++) {
        if (!layout->col[i]) continue;
        size = color_size[layout->col_type[i]];
        plan_add(plan, &at, layout->col[i], size, 2 + i, size);
    }
    for (i = 0; i < 8; i++) {
        if (!layout->tex[i]) continue;
        size = layout->tex_count[i] * number_size[layout->tex_type[i]];
        plan_add(plan, &at, layout->tex[i], size, 4 + i, size);
    }
}

static Plan frame_plans[8];

static const Layout *frame_layout(const GfxCp *cp, unsigned format)
{
    static Layout layouts[8];
    static uint32_t keys[8][5], known;
    uint32_t *key = keys[format];
    uint32_t lo = cp->vcd_lo, hi = cp->vcd_hi, a = cp->vat_a[format], b = cp->vat_b[format], c = cp->vat_c[format];

    if (!(known >> format & 1 && key[0] == lo && key[1] == hi && key[2] == a && key[3] == b && key[4] == c)) {
        known |= 1u << format;
        key[0] = lo, key[1] = hi, key[2] = a, key[3] = b, key[4] = c;
        make_layout(&layouts[format], lo, hi, a, b, c);
        make_plan(&frame_plans[format], &layouts[format]);
    }
    return &layouts[format];
}

unsigned gfx_frame_vertex_size(const GfxCp *cp, unsigned format)
{
    return frame_layout(cp, format)->size;
}

unsigned gfx_frame_reference_size(const GfxCp *cp, unsigned format)
{
    frame_layout(cp, format);
    return frame_plans[format].bytes;
}

void gfx_frame_collect(const GfxCp *cp, unsigned format, unsigned count, const uint8_t *data, uint8_t *out)
{
    static const uint8_t zero[64];
    const Plan *plan = &frame_plans[format];
    unsigned stride = frame_layout(cp, format)->size, i, e;

    for (i = 0; i < count; i++, data += stride) {
        for (e = 0; e < plan->entries; e++) {
            const uint8_t *p = data + plan->entry[e].at, *source;
            unsigned index = plan->entry[e].wide ? (unsigned)p[0] << 8 | p[1] : p[0];
            unsigned array = plan->entry[e].array, bytes = plan->entry[e].bytes;

            source = gfx_ram(cp->array_base[array] + index * cp->array_stride[array], bytes);
            if (!source) source = zero;
            switch (bytes) { /* the common sizes as moves of their own */
            case 4: memcpy(out, source, 4); break;
            case 8: memcpy(out, source, 8); break;
            case 12: memcpy(out, source, 12); break;
            default: memcpy(out, source, bytes); break;
            }
            out += bytes;
        }
    }
}

int gfx_frame_one_reference(const GfxCp *cp, unsigned format, unsigned at, unsigned array, unsigned bytes)
{
    const Plan *plan = &frame_plans[format];

    frame_layout(cp, format);
    return plan->entries == 1 && plan->entry[0].at == at && plan->entry[0].wide && plan->entry[0].array == array &&
           plan->entry[0].bytes == bytes;
}

const uint8_t *gfx_frame_references(const GfxCp *cp, unsigned format, unsigned count, const uint8_t *data,
                                    uint32_t *size)
{
    static uint8_t *frame_data;
    static uint32_t frame_room;
    uint32_t need;

    *size = 0;
    if (!((cp->vcd_lo >> 9 & 0xAA) || (cp->vcd_hi & 0xAAAA))) return NULL;
    need = count * gfx_frame_reference_size(cp, format);
    if (need > frame_room) {
        frame_room = need * 2 + 0x1000;
        frame_data = realloc(frame_data, frame_room);
        if (!frame_data) port_fatal("GX: no memory for a draw's indexed data");
    }
    gfx_frame_collect(cp, format, count, data, frame_data);
    *size = need;
    return frame_data;
}

#ifdef __3DS__
int (*gfx_pica_native)(const NmBatch *batch, const float *matrices, unsigned bones, unsigned flags);
int (*gfx_pica_native_state)(const NmBatch *batch, const float *matrices, unsigned bones, unsigned flags,
                             const NmState *state);
#endif

/* A float stored as Ninja's transforms store it (ninja_fast.c): a subnormal as a zero of its sign. */
static void put_slot_float(uint8_t *p, float value)
{
    uint32_t word;
    memcpy(&word, &value, 4);
    if ((word & 0x7F800000u) == 0) word &= 0x80000000u;
    put_be32(p, word);
}

static void draw_layout(unsigned primitive, unsigned format, const Layout *layout, unsigned count, const uint8_t *data);

/* The vertices native_on_cpu writes, whatever the registers hold (the game thread does not set the descriptor and
 * formats for an NM_DRAW): position and normal as direct floats, then in formats 2 and 3 the texture coordinate by
 * a 16-bit index, as S16 with 8 or 10 fraction bits, as fn_802A49F4 sets them; in format 0 (NM_UNTEXTURED) nothing
 * more, as fn_802A2F84 sets it. A batch with colours (fn_80287C14's) has the colour after the normal, direct RGBA8,
 * as fn_802A52C4 sets it. */
static const Layout *native_layout(unsigned format, int colour)
{
    static Layout layouts[5];
    static int made;
    if (!made) {
        unsigned f;
        make_layout(&layouts[0], 1u << 9 | 1u << 11, 0, 1u | 4u << 1 | 4u << 10, 0, 0);
        for (f = 1; f < 5; f++) {
            uint32_t a = 1u | 4u << 1 | 4u << 10 | 1u << 21 | 3u << 22 | (f & 1 ? 8u : 10u) << 25;
            if (f >= 3) a |= 1u << 13 | 5u << 14;
            make_layout(&layouts[f], 1u << 9 | 1u << 11 | (f >= 3 ? 1u << 13 : 0), 3u, a, 0, 0);
        }
        made = 1;
    }
    return &layouts[format == 0 ? 0 : (format == 3 ? 2 : 1) + (colour ? 2 : 0)];
}

/* A batch of Ninja's (ninja_native.h) as the triangles the faithful way would have sent: the vertices
 * after their bones with the arithmetic of Ninja's transforms in host code (nm_vertex_after), position and
 * normal as floats, then the texture coordinate's index, whose data is given (none in format 0, untextured). */
static void native_on_cpu(const NmBatch *batch, const float *m, unsigned flags, unsigned format)
{
    static uint8_t *data, *refs;
    static uint32_t room;
    const uint8_t *colours = format ? batch->colours : NULL;
    uint32_t count = batch->index_count, i, size = format ? (colours ? 30 : 26) : 24;
    uint8_t *out, *ref;

    if (!count) return;
    if (count > room) {
        room = count * 2;
        data = realloc(data, room * 30);
        refs = realloc(refs, room * 4);
        if (!data || !refs) port_fatal("GX: no memory for a batch of Ninja's");
    }
    out = data, ref = refs;
    for (i = 0; i < count; i++) {
        unsigned corner = i % 3, t = i / 3;
        const NmVertex *v;
        float p[3], n[3];
        if ((flags & NM_FLIP) && batch->negative[t] && corner) corner = 3 - corner;
        v = &batch->vertices[batch->indices[3 * t + corner]];
        nm_vertex_after(batch, v, m, p, n);
#ifndef __3DS__
        if (gfx_pica_depth && !v->terms) { /* one bone: its matrix in the shader's palette */
            unsigned k;
            for (k = 0; k < 3; k++) p[k] = row24(m + 12 * v->bone + 4 * k, v->position);
        }
#endif
        if (colours) memcpy(out + 24, colours + 4 * (uint32_t)(v - batch->vertices), 4);
        put_slot_float(out, p[0]);
        put_slot_float(out + 4, p[1]);
        put_slot_float(out + 8, p[2]);
        put_slot_float(out + 12, n[0]);
        put_slot_float(out + 16, n[1]);
        put_slot_float(out + 20, n[2]);
        if (format) {
            out[size - 2] = (uint8_t)(i >> 8), out[size - 1] = (uint8_t)i;
            put_be16(ref, (uint16_t)v->uv[0]), put_be16(ref + 2, (uint16_t)v->uv[1]);
            ref += 4;
        }
        out += size;
    }
    for (i = 0; i < count; i += 65535 - 65535 % 3) {
        uint32_t part = count - i < 65535 - 65535 % 3 ? count - i : 65535 - 65535 % 3;
        if (format) gfx_draw_with(refs + 4 * i);
        draw_layout(2, format, native_layout(format, colours != NULL), part, data + size * i);
        given = NULL;
    }
}

/* ninja_native.h: NM_STATE and the draws made with it. The state goes into the registers it stands for (the GX
 * library's values for fn_80287610's material, map 0's texture, the blend, the culling) while such draws are made,
 * and the registers' own values come back before anything else uses them: every way of drawing then takes it as it
 * takes the registers. */
static NmState native_state;
int gfx_native_swapped;
uint8_t gfx_native_bp[256], gfx_native_xf[0x80];
static const uint8_t native_bp_list[] = {0x00, 0x28, 0x30, 0x31, 0x41, 0x43, 0x80, 0x84, 0x88, 0x94, 0x98, 0xC0, 0xC1, 0xF3};
static const uint8_t native_xf_list[] = {0x09, 0x0A, 0x0C, 0x0E, 0x0F, 0x10, 0x11, 0x18, 0x3F, 0x40, 0x50};
static uint32_t native_saved_bp[sizeof native_bp_list], native_saved_xf[sizeof native_xf_list], native_saved_index;

void gfx_native_state(const uint8_t *command)
{
    if (gfx_native_swapped) gfx_native_restore();
    memcpy(&native_state, command, sizeof native_state);
    if (!gfx_native_bp[0x00]) {
        unsigned i;
        for (i = 0; i < sizeof native_bp_list; i++) gfx_native_bp[native_bp_list[i]] = 1;
        for (i = 0; i < sizeof native_xf_list; i++) gfx_native_xf[native_xf_list[i]] = 1;
    }
}

static void native_changed(void)
{
    gfx.state_changed = 1;
#ifdef __3DS__
    gfx.bp_clock++;
#endif
}

void gfx_native_restore(void)
{
    unsigned i;

    gfx_native_swapped = 0;
    for (i = 0; i < sizeof native_bp_list; i++) gfx.bp[native_bp_list[i]] = native_saved_bp[i];
    for (i = 0; i < sizeof native_xf_list; i++) gfx.xf_register[native_xf_list[i]] = native_saved_xf[i];
    gfx.matrix_index_a = native_saved_index;
    native_changed();
}

/* The registers as fn_80287610's calls, set_blend, fn_8029D0F4 and GXBegin's state (the coordinate scales) leave
 * them (nm_state.c: port_nj_material_writes, port_nj_blend_writes, port_gx_texture_writes; GXGeometry.c port_su_regs). */
static void native_swap(void)
{
    const NmState *s = &native_state;
    uint32_t *bp = gfx.bp, *xf = gfx.xf_register, mode0;
    unsigned i;

    for (i = 0; i < sizeof native_bp_list; i++) native_saved_bp[i] = bp[native_bp_list[i]];
    for (i = 0; i < sizeof native_xf_list; i++) native_saved_xf[i] = xf[native_xf_list[i]];
    native_saved_index = gfx.matrix_index_a;
    gfx_native_swapped = 1;
    /* one coordinate, one channel, one stage; the culling */
    bp[0x00] = (bp[0x00] & ~(0xFu | 7u << 4 | 0xFu << 10 | 3u << 14)) | 1u | 1u << 4 | (uint32_t)(s->cull & 3) << 14;
    bp[0x28] = (bp[0x28] & ~0x3FFu) | 0x40; /* map 0, coordinate 0, colour channel 0 */
    bp[0xC0] = s->tevc & 0xFFFFFF;
    bp[0xC1] = (bp[0xC1] & 0xF) | (s->teva & 0xFFFFF0);
    bp[0xF3] = s->alpha_compare & 0xFFFFFF;
    bp[0x43] = (bp[0x43] & ~0x40u) | (uint32_t)(s->z_before & 1) << 6;
    if (s->given & NM_GIVEN_BLEND) bp[0x41] = (bp[0x41] & ~NM_CMODE0_MASK) | (s->cmode0 & NM_CMODE0_MASK);
    if (s->given & NM_GIVEN_TEXTURE) {
        bp[0x80] = s->mode0 & 0xFFFFFF;
        bp[0x84] = s->mode1 & 0xFFFFFF;
        bp[0x88] = s->image0 & 0xFFFFFF;
        bp[0x94] = s->image3 & 0xFFFFFF;
        if (s->ci) bp[0x98] = s->tlut & 0xFFFFFF;
    }
    mode0 = bp[0x80];
    bp[0x30] = (bp[0x30] & ~0x1FFFFu) | (bp[0x88] & 0x3FF) | (uint32_t)((mode0 & 3) == 1) << 16;
    bp[0x31] = (bp[0x31] & ~0x1FFFFu) | (bp[0x88] >> 10 & 0x3FF) | (uint32_t)((mode0 >> 2 & 3) == 1) << 16;
    /* the transform unit: a channel, its controls and colours; coordinate 0 from TEX0 by matrix 0x3C, post 0x7D */
    xf[0x09] = 1;
    xf[0x0A] = s->ambient;
    xf[0x0C] = s->material;
    xf[0x0E] = s->chan_color;
    xf[0x10] = s->chan_alpha;
    xf[0x0F] = xf[0x11] = 1u << 10; /* GXSetChanCtrl(colour 1 or alpha 1, off, register, register, none, GX_DF_NONE, GX_AF_NONE) */
    xf[0x18] = (xf[0x18] & ~(0x3Fu << 6)) | 0x3Cu << 6;
    xf[0x3F] = 1;
    xf[0x40] = 5u << 7;
    xf[0x50] = 0x7D - 64;
    gfx.matrix_index_a = (gfx.matrix_index_a & ~(0x3Fu << 6)) | 0x3Cu << 6;
    native_changed();
}

typedef struct GfxSpan Span;
#define COPY_SPAN_MOST 256
static float copy_points[COPY_SPAN_MOST][5]; /* copy_span: each vertex's x and y on the screen, its distance, s, t */
#ifdef __3DS__
static int copy_point(float *point, const uint32_t *m, const float pos[3], const float st[3]);
static int copy_points_span(unsigned count, unsigned coord, Span *out);
static int copy_read(float *texels);

/* A batch of Ninja's that draws a copy of the frame over the screen (copy_span): the effects' models of a rectangle. */
static int native_copy_span(const NmBatch *batch, const float *matrices, unsigned flags, Span *out)
{
    const uint32_t *m = &gfx.xf_memory[(gfx.matrix_index_a & 63) * 4];
    float scale = flags & NM_FORMAT3 ? 1.0f / 1024.0f : 1.0f / 256.0f;
    unsigned i, across, down;
    int coord = 0;

    if ((flags & NM_UNTEXTURED) || (gfx.xf_register[0x26] & 1) || batch->vertex_count < 3) return 0;
    if (flags & NM_NATIVE_STATE) {
        uint32_t image = native_state.given & NM_GIVEN_TEXTURE ? native_state.image3 : gfx.bp[0x94];
        if (!gfx_gl_copy_texels((image & 0xFFFFFF) << 5, &across, &down)) return 0;
    } else {
        coord = copy_read(NULL);
        if (coord < 0) return 0;
    }
    if (batch->vertex_count > COPY_SPAN_MOST) return 0;
    for (i = 0; i < batch->vertex_count; i++) {
        const NmVertex *v = &batch->vertices[i];
        float p[3], n[3], st[3] = {(float)v->uv[0] * scale, (float)v->uv[1] * scale, 1.0f};
        nm_vertex_after(batch, v, matrices, p, n);
        if (!(flags & NM_NATIVE_STATE)) { /* the registers' generator */
            GfxVertex made;
            Raw raw;
            unsigned k;
            memset(&raw, 0, sizeof raw);
            memset(&made, 0, sizeof made);
            raw.matrix[0] = gfx.matrix_index_a & 63;
            for (k = 0; k < 4; k++) raw.matrix[1 + k] = gfx.matrix_index_a >> (6 + 6 * k) & 63;
            for (k = 0; k < 4; k++) raw.matrix[5 + k] = gfx.matrix_index_b >> (6 * k) & 63;
            memcpy(raw.pos, p, sizeof raw.pos);
            memcpy(raw.nrm, n, sizeof raw.nrm);
            raw.tex[0][0] = st[0], raw.tex[0][1] = st[1];
            generate(&raw, &made, gfx.xf_register[0x3F] & 15, ~0u);
            memcpy(st, made.tex[coord], sizeof st);
        }
        if (!copy_point(copy_points[i], m, p, st)) return 0;
    }
    return copy_points_span(batch->vertex_count, (unsigned)coord, out);
}
#endif

/* ninja_native.h: NM_DRAW. On the PICA when it can; otherwise the CPU's way, as above. */
void gfx_native_draw(const uint8_t *command)
{
    const NmBatch *batch;
    float m[12 * NM_BONES];
    unsigned flags = command[1], bones = command[2];
    uint32_t pointer;

    memcpy(&pointer, command + 4, 4);
    batch = (const NmBatch *)(uintptr_t)pointer;
    if (bones > NM_BONES) bones = NM_BONES;
    memcpy(m, command + 8, 48 * bones);
    { /* SOAL_NJ_PROBE=14 (draw_layout): nothing drawn */
        static int probe = -1;
        if (probe < 0) probe = port_setting_number("SOAL_NJ_PROBE", 0) == 14;
        if (probe) return;
    }
#ifdef __3DS__
    if (gfx_pica_spans && gfx.gl) { /* a model, not a flat draw across the picture */
        static const GfxSpan none;
        Span span;
        gfx_gl_span(native_copy_span(batch, m, flags, &span) ? &span : &none); /* but for a copy of the frame */
    }
    /* NM_STATE's state straight onto the PICA, the registers left as they are */
    if ((flags & NM_NATIVE_STATE) && !gfx.skip_drawing && gfx.gl && gfx_pica_native_state) {
        if (gfx_native_swapped) gfx_native_restore();
        if (gfx_pica_native_state(batch, m, bones, flags, &native_state)) {
            gfx.draws++;
            return;
        }
    }
#endif
    if (flags & NM_NATIVE_STATE) {
        if (!gfx_native_swapped) native_swap();
    } else if (gfx_native_swapped) {
        gfx_native_restore();
    }
#ifdef __3DS__
    if (!gfx.skip_drawing && gfx.gl && gfx_pica_native && gfx_gl_gpu_draw(2) &&
        gfx_pica_native(batch, m, bones, flags)) {
        gfx.draws++;
        return;
    }
#endif
    if (gfx.skip_drawing) {
        gfx.draws++;
        return;
    }
    native_on_cpu(batch, m, flags, flags & NM_UNTEXTURED ? 0 : flags & NM_FORMAT3 ? 3 : 2);
}

/* Whether a draw is flat (an orthographic projection) and spans the console's whole width, pixel 0 to 640: a background,
 * a fade or a bar, which gfx_pica.c stretches across a picture wider than the console's (gfx_gl_span): 1, or 2 when it
 * reaches the wider picture's edges too (on the 3DS: gfx_pica_span_reach), a layer larger than the screen. Only small
 * draws with every attribute in the stream are looked at (decode then reads nothing else). */
/* `out` (when given) also gets, for each texture coordinate that follows the screen's axes (s with the column alone, t
 * with the row alone, q 1: a picture square to the screen), its s at the middle column, so that gfx_pica.c can show
 * more of the picture at its own scale. */
#define SPAN_MESH_MOST 1024 /* the most vertices of a flat draw looked at: a layer of haze has a few hundred */

static int spans_width(unsigned primitive, const Layout *layout, unsigned count, const uint8_t *data, Span *out)
{
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    float sx, ox, sy, oy, low = 1.0e30f, high = -1.0e30f, xs[8], ys[8], st[8][8][3];
    unsigned i, k, generators = gfx.xf_register[0x3F] & 15, lo = 0, hi = 0, top = 0, bottom = 0;
    int kind, mesh = count > 8; /* a mesh: only its extent across is found (see GfxSpan) */
    Raw raw;

    if (out) memset(out, 0, sizeof *out);
    if (!(p[6] & 1) || count < 3 || count > SPAN_MESH_MOST || primitive > 4 || layout->pos != DIRECT) return 0;
    if (layout->nrm > DIRECT || layout->col[0] > DIRECT || layout->col[1] > DIRECT) return 0;
    for (i = 0; i < 8; i++) {
        if (layout->tex[i] > DIRECT) return 0;
    }
    sx = gfx_float(viewport[0]), sy = gfx_float(viewport[1]);
    ox = gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2); /* less the scissor box offset */
    oy = gfx_float(viewport[4]) - (float)((gfx.bp[0x59] >> 10 & 0x3FF) * 2);
    for (i = 0; i < count; i++) {
        const uint32_t *m;
        float x, y;
        data = decode(data, layout, &raw);
        m = &gfx.xf_memory[raw.matrix[0] * 4];
        x = gfx_float(m[0]) * raw.pos[0] + gfx_float(m[1]) * raw.pos[1] + gfx_float(m[2]) * raw.pos[2] + gfx_float(m[3]);
        x = sx * (gfx_float(p[0]) * x + gfx_float(p[1])) + ox;
        if (x < low) low = x, lo = i;
        if (x > high) high = x, hi = i;
        if (out && !mesh) {
            GfxVertex v;
            y = gfx_float(m[4]) * raw.pos[0] + gfx_float(m[5]) * raw.pos[1] + gfx_float(m[6]) * raw.pos[2] +
                gfx_float(m[7]);
            y = sy * (gfx_float(p[2]) * y + gfx_float(p[3])) + oy;
            xs[i] = x, ys[i] = y;
            if (y < ys[top]) top = i;
            if (y > ys[bottom]) bottom = i;
            memset(&v, 0, sizeof v);
            generate(&raw, &v, generators, ~0u);
            for (k = 0; k < generators; k++) memcpy(st[i][k], v.tex[k], sizeof st[i][k]);
        }
    }
    if (out) out->x_low = low, out->x_high = high;
    if (low > 1.0f || high < 639.0f) {
        /* blended, not subtracted, all of what is there kept (its factor one), with a picture */
        if (out && generators && (gfx.bp[0x41] & 0x8E3) == 0x21)
            out->glow = (low < -1.0f && high > 1.0f) || (high > 641.0f && low < 639.0f);
        /* or one that goes on from the console's picture to the wider one's edge */
        if (out && !mesh && gfx_pica_span_reach > 321.0f && gfx_pica_span_more() &&
            ((low <= 321.0f - gfx_pica_span_reach && high > 1.0f) || (high >= 319.0f + gfx_pica_span_reach && low < 639.0f)))
            out->glow = 1;
        return 0;
    }
    kind = 1;
    if (gfx_pica_span_reach > 321.0f && low <= 320.0f - gfx_pica_span_reach + 1.0f &&
        high >= 320.0f + gfx_pica_span_reach - 1.0f)
        kind = 2;
    if (out && mesh) {
        out->kind = kind, out->square = 0, out->rect = 0, out->mesh = 1;
        return kind;
    }
    if (out) {
        /* the rows of the console's picture the draw covers, their middles */
        float first = (ys[top] > 0.0f ? ys[top] : 0.0f) + 0.5f, last = (ys[bottom] < 480.0f ? ys[bottom] : 480.0f) - 0.5f;
        unsigned corners = 0;
        float left = 0.5f, right = 639.5f; /* the columns the edges are taken at */
        out->kind = kind, out->square = 0, out->beyond = 0;
        out->y_top = ys[top], out->y_bottom = ys[bottom];
        out->row_first = first, out->row_last = last;
        if (kind == 1 && gfx_pica_span_more() && (low < -1.0f || high > 641.0f) && low >= 319.0f - gfx_pica_span_reach &&
            high <= 321.0f + gfx_pica_span_reach) {
            out->beyond = 1;
            if (low < 0.0f) left = low + 0.5f;
            if (high > 640.0f) right = high - 0.5f;
        }
        out->x_left = left, out->x_right = right;
        /* a rectangle: four vertices, each at one of its four corners (a quad, or a strip or fan of the four) */
        for (i = 0; count == 4 && primitive != 2 && i < count; i++) {
            int right = fabsf(xs[i] - high) <= 0.5f, below = fabsf(ys[i] - ys[bottom]) <= 0.5f;
            if ((right || fabsf(xs[i] - low) <= 0.5f) && (below || fabsf(ys[i] - ys[top]) <= 0.5f))
                corners |= 1u << (right + 2 * below);
        }
        out->rect = corners == 15 && high - low > 1.0f && ys[bottom] - ys[top] > 1.0f;
        if (out->rect) { /* its two triangles, as drawn, wound the same way and covering it */
            static const uint8_t pair[3][2][3] = {{{0, 1, 2}, {0, 2, 3}}, {{0, 1, 2}, {2, 1, 3}}, {{0, 1, 2}, {0, 2, 3}}};
            const uint8_t(*t)[3] = pair[primitive <= 1 ? 0 : primitive - 2];
            float area[2];
            for (i = 0; i < 2; i++) {
                unsigned a = t[i][0], b = t[i][1], c = t[i][2];
                area[i] = ((xs[b] - xs[a]) * (ys[c] - ys[a]) - (xs[c] - xs[a]) * (ys[b] - ys[a])) * 0.5f;
            }
            out->rect = area[0] * area[1] > 0.0f &&
                        fabsf(fabsf(area[0]) + fabsf(area[1]) - (high - low) * (ys[bottom] - ys[top])) <=
                            1.0e-3f * (high - low) * (ys[bottom] - ys[top]);
        }
        for (k = 0; k < generators; k++) {
            float ds = (st[hi][k][0] - st[lo][k][0]) / (xs[hi] - xs[lo]), dt = 0.0f, tol;
            int square = high > low;
            if (ys[bottom] > ys[top]) dt = (st[bottom][k][1] - st[top][k][1]) / (ys[bottom] - ys[top]);
            tol = 1.0e-3f * (fabsf(ds) * 640.0f + fabsf(dt) * 480.0f) + 1.0e-5f;
            for (i = 0; i < count && square; i++) {
                if (fabsf(st[lo][k][0] + ds * (xs[i] - xs[lo]) - st[i][k][0]) > tol ||
                    fabsf(st[top][k][1] + dt * (ys[i] - ys[top]) - st[i][k][1]) > tol || st[i][k][2] != 1.0f)
                    square = 0;
            }
            if (!square) continue;
            out->square |= 1u << k;
            out->s_middle[k] = st[lo][k][0] + ds * (320.0f - xs[lo]);
            out->s_left[k] = st[lo][k][0] + ds * (left - xs[lo]);
            out->s_right[k] = st[lo][k][0] + ds * (right - xs[lo]);
            out->t_top[k] = st[top][k][1] + dt * (first - ys[top]);
            out->t_bottom[k] = st[top][k][1] + dt * (last - ys[top]);
        }
    }
    return kind;
}

/* A copy of the frame drawn back over the screen in perspective: battle effects shake, zoom or blur the picture so
 * (Drachma's steps in his victory), as a rectangle or a model of one, square to the eye, a little larger than the
 * console's picture. The copy clears the frame, so what the draw does not cover stays black: the picture turned 4:3 for as
 * long as the effect lasted. Such a draw is given to gfx_pica.c as a flat one of the console's width that reads the
 * copy (spans_width): stretched, its coordinates scaled back, it shows the rest of the copy at the sides, the middle as
 * it was. Not when it reaches the wider picture's edges by itself, nor when it does not cover the console's (a picture
 * made smaller), nor when it is turned or bent (its s does not go with the column alone). */

/* The coordinate (0 to 7) of the first stage that reads a copy of the whole frame, -1 when none does. */
static int copy_read(float *texels)
{
    unsigned stages = (gfx.bp[0x00] >> 10 & 15) + 1, i;
    for (i = 0; i < stages; i++) {
        uint32_t order = gfx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0), base, address;
        if (!(order >> 6 & 1)) continue;
        base = (order & 7) < 4 ? (order & 7) : 0x20 + (order & 7) - 4;
        address = (gfx.bp[0x94 + base] & 0xFFFFFF) << 5;
        if (!gfx_span_copy_at(address)) continue;
        if (texels) *texels = (float)((gfx.bp[0x88 + base] & 0x3FF) + 1);
        return (int)(order >> 3 & 7);
    }
    return -1;
}

/* A vertex given in the game's coordinates (a position before the matrix `m` of the console's), its s, t and q. */
static int copy_point(float *point, const uint32_t *m, const float pos[3], const float st[3])
{
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    float view[3];
    int k;
    for (k = 0; k < 3; k++) {
        view[k] = gfx_float(m[4 * k]) * pos[0] + gfx_float(m[4 * k + 1]) * pos[1] + gfx_float(m[4 * k + 2]) * pos[2] +
                  gfx_float(m[4 * k + 3]);
    }
    if (!(view[2] < 0.0f) || st[2] != 1.0f) return 0; /* behind the eye */
    point[0] = gfx_float(viewport[0]) * (gfx_float(p[0]) * view[0] + gfx_float(p[1]) * view[2]) / -view[2] +
               gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2);
    point[1] = gfx_float(viewport[1]) * (gfx_float(p[2]) * view[1] + gfx_float(p[3]) * view[2]) / -view[2] +
               gfx_float(viewport[4]) - (float)((gfx.bp[0x59] >> 10 & 0x3FF) * 2);
    point[2] = -view[2], point[3] = st[0], point[4] = st[1];
    return 1;
}

static int copy_points_span(unsigned count, unsigned coord, Span *out)
{
    unsigned i, lo = 0, hi = 0, top = 0, bottom = 0;
    float near = copy_points[0][2], far = near, ds, dt, tol;
    float reach = 400.0f;
#ifdef __3DS__
    reach = gfx_pica_span_reach;
#endif
    for (i = 1; i < count; i++) {
        const float *v = copy_points[i];
        if (v[0] < copy_points[lo][0]) lo = i;
        if (v[0] > copy_points[hi][0]) hi = i;
        if (v[1] < copy_points[top][1]) top = i;
        if (v[1] > copy_points[bottom][1]) bottom = i;
        if (v[2] < near) near = v[2];
        if (v[2] > far) far = v[2];
    }
    if (far - near > 1.0e-3f * far) return 0;
    if (copy_points[lo][0] > 2.0f || copy_points[hi][0] < 638.0f) return 0; /* Zelos's battle draws it from 1 to 640 */
    if (copy_points[lo][0] <= 321.0f - reach && copy_points[hi][0] >= 319.0f + reach) return 0;
    if (copy_points[bottom][1] - copy_points[top][1] < 1.0f) return 0;
    ds = (copy_points[hi][3] - copy_points[lo][3]) / (copy_points[hi][0] - copy_points[lo][0]);
    dt = (copy_points[bottom][4] - copy_points[top][4]) / (copy_points[bottom][1] - copy_points[top][1]);
    tol = 4.0e-3f * (fabsf(ds) * 640.0f + fabsf(dt) * 480.0f) + 1.0e-5f; /* a model's coordinates are 1/256 or 1/1024 */
    for (i = 0; i < count; i++) {
        const float *v = copy_points[i];
        if (fabsf(copy_points[lo][3] + ds * (v[0] - copy_points[lo][0]) - v[3]) > tol ||
            fabsf(copy_points[top][4] + dt * (v[1] - copy_points[top][1]) - v[4]) > tol)
            return 0;
    }
    memset(out, 0, sizeof *out);
    out->kind = 1;
    out->square = 1u << coord;
    out->s_middle[coord] = copy_points[lo][3] + ds * (320.0f - copy_points[lo][0]);
    return 1;
}

static int copy_span(unsigned primitive, const Layout *layout, unsigned count, const uint8_t *data, Span *out)
{
    const uint8_t *references = given;
    unsigned i, generators = gfx.xf_register[0x3F] & 15;
    int coord, good = 1;
    Raw raw;

    if ((gfx.xf_register[0x26] & 1) || count < 3 || count > COPY_SPAN_MOST || primitive > 4 || !layout->pos) return 0;
    coord = copy_read(NULL);
    if (coord < 0 || (unsigned)coord >= generators) return 0;
    reference_mode = given ? GIVEN : FROM_MEMORY;
    for (i = 0; i < count && good; i++) {
        GfxVertex v;
        data = decode(data, layout, &raw);
        memset(&v, 0, sizeof v);
        generate(&raw, &v, generators, ~0u);
        good = copy_point(copy_points[i], &gfx.xf_memory[raw.matrix[0] * 4], raw.pos, v.tex[coord]);
    }
    reference_mode = FROM_MEMORY;
    given = references;
    return good && copy_points_span(count, (unsigned)coord, out);
}

/* A measuring aid (SOAL_SPAN_CENSUS=1): the flat draws across the console's whole width that read a texture larger than
 * 16 texels a side, which gfx_pica.c keeps 4:3 (so a wider picture shows what is behind them at its sides). Each texture
 * is logged once, with the retrace, its size and format, the blend, and the draw's extent in console pixels and its
 * coordinates' range; with SOAL_SPAN_DUMP=FOLDER its colours and its alpha go there as PNG files (x86 only). */
static void span_census(const Layout *layout, unsigned count, const uint8_t *data)
{
    static int on = -1;
    static uint32_t seen[2048][3], since, kinds[3];
    static unsigned seen_count, dumped;
    static const char *kind_name[3] = {"covers the wide picture", "past the console's width", "the console's width"};
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    unsigned stages = (gfx.bp[0x00] >> 10 & 15) + 1, i, k;
    float sx = gfx_float(viewport[0]), sy = gfx_float(viewport[1]);
    float ox = gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2);
    float oy = gfx_float(viewport[4]) - (float)((gfx.bp[0x59] >> 10 & 0x3FF) * 2);
    float x0 = 1e30f, x1 = -1e30f, y0 = 1e30f, y1 = -1e30f, u0 = 1e30f, u1 = -1e30f, v0 = 1e30f, v1 = -1e30f;
    const uint8_t *q = data;
    Raw raw;

    if (on < 0) on = port_setting_number("SOAL_SPAN_CENSUS", 0) != 0;
    if (!on) return;
    for (i = 0; i < count; i++) {
        const uint32_t *m;
        float x, y;
        q = decode(q, layout, &raw);
        m = &gfx.xf_memory[raw.matrix[0] * 4];
        x = gfx_float(m[0]) * raw.pos[0] + gfx_float(m[1]) * raw.pos[1] + gfx_float(m[2]) * raw.pos[2] + gfx_float(m[3]);
        y = gfx_float(m[4]) * raw.pos[0] + gfx_float(m[5]) * raw.pos[1] + gfx_float(m[6]) * raw.pos[2] + gfx_float(m[7]);
        x = sx * (gfx_float(p[0]) * x + gfx_float(p[1])) + ox;
        y = sy * (gfx_float(p[2]) * y + gfx_float(p[3])) + oy;
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
        if (y < y0) y0 = y;
        if (y > y1) y1 = y;
        if (layout->tex[0]) {
            if (raw.tex[0][0] < u0) u0 = raw.tex[0][0];
            if (raw.tex[0][0] > u1) u1 = raw.tex[0][0];
            if (raw.tex[0][1] < v0) v0 = raw.tex[0][1];
            if (raw.tex[0][1] > v1) v1 = raw.tex[0][1];
        }
    }
    if (port_frame - since >= 600) {
        if (kinds[0] + kinds[1] + kinds[2])
            port_log("span census, retraces %u-%u: draws with a picture that %s %u, %s %u, %s %u", since, port_frame,
                     kind_name[0], kinds[0], kind_name[1], kinds[1], kind_name[2], kinds[2]);
        since = port_frame, kinds[0] = kinds[1] = kinds[2] = 0;
    }
    for (i = 0; i < stages; i++) {
        uint32_t order = gfx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0), image, address, base, width, height, palette;
        unsigned kind = x0 <= -79.0f && x1 >= 719.0f ? 0 : x0 < -1.0f || x1 > 641.0f ? 1 : 2;
        /* the texels' region the draw reads, in 64ths, so that parts of one texture are told apart */
        uint32_t region = (uint32_t)(int)(u0 * 64.0f) << 24 ^ (uint32_t)(int)(u1 * 64.0f) << 16 ^
                          (uint32_t)(int)(v0 * 64.0f) << 8 ^ (uint32_t)(int)(v1 * 64.0f) ^ (uint32_t)stages << 28;
        GfxTexture *t;
        if (!(order >> 6 & 1)) continue;
        base = (order & 7) < 4 ? (order & 7) : 0x20 + (order & 7) - 4;
        image = gfx.bp[0x88 + base], address = (gfx.bp[0x94 + base] & 0xFFFFFF) << 5, palette = gfx.bp[0x98 + base];
        width = (image & 0x3FF) + 1, height = (image >> 10 & 0x3FF) + 1;
        if (width <= 16 && height <= 16) continue;
        kinds[kind]++;
        t = gfx_texture(address, width, height, image >> 20 & 15, palette & 0x3FF, palette >> 10 & 3);
        for (k = 0; k < seen_count; k++) {
            if (seen[k][0] == address && seen[k][1] == image && seen[k][2] == ((t ? t->sum : 0) ^ region)) break;
        }
        if (k < seen_count || seen_count == 2048) continue;
        seen[seen_count][0] = address, seen[seen_count][1] = image, seen[seen_count][2] = (t ? t->sum : 0) ^ region;
        seen_count++;
        port_log("span census: retrace %u, %s, stage %u of %u, texture %08X %ux%u format %u sum %08X, wrap %u/%u, "
                 "blend %06X, x %.0f to %.0f, y %.0f to %.0f, s %.3f to %.3f, t %.3f to %.3f, %u vertices",
                 port_frame, kind_name[kind], i, stages, address, width, height, image >> 20 & 15, t ? t->sum : 0,
                 gfx.bp[0x80 + base] & 3, gfx.bp[0x80 + base] >> 2 & 3, gfx.bp[0x41] & 0xFFFFFF, x0, x1, y0, y1, u0,
                 u1, v0, v1, count);
#ifndef __3DS__
        {
            const char *folder = port_setting("SOAL_SPAN_DUMP", "");
            if (folder && *folder && t && t->pixels && dumped++ < 400) {
                uint8_t *rgb = malloc((size_t)width * height * 3), *alpha = malloc((size_t)width * height * 3);
                char path[512];
                uint32_t n;
                if (rgb && alpha) {
                    for (n = 0; n < width * height; n++) {
                        uint32_t c = t->pixels[n];
                        rgb[3 * n] = c & 0xFF, rgb[3 * n + 1] = c >> 8 & 0xFF, rgb[3 * n + 2] = c >> 16 & 0xFF;
                        alpha[3 * n] = alpha[3 * n + 1] = alpha[3 * n + 2] = c >> 24 & 0xFF;
                    }
                    snprintf(path, sizeof path, "%s/%06u-%08X-%ux%u-f%u-k%u.png", folder, port_frame, address, width,
                             height, image >> 20 & 15, kind);
                    port_write_png(path, rgb, (int)width, (int)height);
                    snprintf(path, sizeof path, "%s/%06u-%08X-%ux%u-f%u-k%u-alpha.png", folder, port_frame, address,
                             width, height, image >> 20 & 15, kind);
                    port_write_png(path, alpha, (int)width, (int)height);
                }
                free(rgb);
                free(alpha);
            }
        }
#endif
    }
}

/* A measuring aid (SOAL_SPAN_NEAR=1): the flat draws of 3 to 8 vertices at least 480 console pixels wide, each time their
 * extent across, its place in the frame or its kind (spans_width: 0 is not stretched) is not the one logged last for
 * that place: a full-screen draw that moves with a shaking camera changes its kind from frame to frame. */
static void span_near(unsigned primitive, const Layout *layout, unsigned count, const uint8_t *data)
{
    static struct { float x0, x1; int kind; } last[16];
    static uint32_t frame;
    static unsigned place;
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    float sx = gfx_float(viewport[0]), x0 = 1e30f, x1 = -1e30f;
    float ox = gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2);
    const uint8_t *q = data;
    unsigned i;
    int kind;
    Raw raw;

    if (!(p[6] & 1) || count < 3 || count > 8 || layout->pos != DIRECT || layout->nrm > DIRECT ||
        layout->col[0] > DIRECT || layout->col[1] > DIRECT)
        return;
    for (i = 0; i < 8; i++) {
        if (layout->tex[i] > DIRECT) return;
    }
    for (i = 0; i < count; i++) {
        const uint32_t *m;
        float x;
        q = decode(q, layout, &raw);
        m = &gfx.xf_memory[raw.matrix[0] * 4];
        x = gfx_float(m[0]) * raw.pos[0] + gfx_float(m[1]) * raw.pos[1] + gfx_float(m[2]) * raw.pos[2] + gfx_float(m[3]);
        x = sx * (gfx_float(p[0]) * x + gfx_float(p[1])) + ox;
        if (x < x0) x0 = x;
        if (x > x1) x1 = x;
    }
    if (x1 - x0 < 480.0f) return;
    if (port_frame != frame) frame = port_frame, place = 0;
    if (place == 16) return;
    kind = spans_width(primitive, layout, count, data, NULL);
    if (last[place].x0 != x0 || last[place].x1 != x1 || last[place].kind != kind) {
        last[place].x0 = x0, last[place].x1 = x1, last[place].kind = kind;
        port_log("span near: retrace %u, place %u: x %.2f to %.2f, kind %d, %u vertices, textures %u, map 0 %08X, "
                 "blend %06X, colour %g %g %g %g", port_frame, place, x0, x1, kind, count, gfx.xf_register[0x3F] & 15,
                 (gfx.bp[0x94] & 0xFFFFFF) << 5, gfx.bp[0x41] & 0xFFFFFF, raw.col[0][0], raw.col[0][1], raw.col[0][2],
                 raw.col[0][3]);
    }
    place++;
}

/* GXGeometry.c, GXBegin: the primitive is the opcode's bits 3-5. */
void gfx_draw(unsigned primitive, unsigned format, unsigned count, const uint8_t *data)
{
    if (gfx_native_swapped) gfx_native_restore();
    draw_layout(primitive, format, layout_of(format), count, data);
}

/* gfx_draw with the layout given (`format` only names it in traces). */
/* A flat draw whose pictures are plain at the console's edges (gfx_gl_span: a background of one colour, or of colours
 * that change only down the screen): within the console's columns as it is, and beyond them, out to the wider picture's
 * edges, a band on each side that holds the draw's first or last column (its texture coordinates' s there, the rest as
 * at the console's edge). The vertices are the console's clip space (transformed here), the projection orthographic. */
#define VERTEX_FLOATS (offsetof(GfxVertex, matrix) / sizeof(float))
_Static_assert(offsetof(GfxVertex, matrix) % sizeof(float) == 0, "GfxVertex's numbers come first");

static void edge_mix(GfxVertex *out, const GfxVertex *a, const GfxVertex *b, float k)
{
    float p[VERTEX_FLOATS], q[VERTEX_FLOATS];
    unsigned i;
    memcpy(p, a, sizeof p), memcpy(q, b, sizeof q);
    for (i = 0; i < VERTEX_FLOATS; i++) p[i] += (q[i] - p[i]) * k;
    *out = *a;
    memcpy(out, p, sizeof p);
}

typedef struct EdgeView {
    float sx, ox, sy, oy; /* the console's pixels = s * clip / w + o */
} EdgeView;

static float edge_x(const EdgeView *e, const GfxVertex *v) { return e->sx * v->x / v->w + e->ox; }
static float edge_y(const EdgeView *e, const GfxVertex *v) { return e->sy * v->y / v->w + e->oy; }

static float edge_area(const EdgeView *e, const GfxVertex *a, const GfxVertex *b, const GfxVertex *c)
{
    return (edge_x(e, b) - edge_x(e, a)) * (edge_y(e, c) - edge_y(e, a)) -
           (edge_x(e, c) - edge_x(e, a)) * (edge_y(e, b) - edge_y(e, a));
}

/* A triangle wound as `front` (the sign of the draw's own triangles' area). */
static void edge_triangle(const EdgeView *e, const GfxVertex *a, const GfxVertex *b, const GfxVertex *c, float front)
{
    if (edge_area(e, a, b, c) * front < 0.0f) gfx_triangle(a, c, b);
    else gfx_triangle(a, b, c);
}

/* Where triangle v crosses column `at`: the two ends of that part of the column (its least and greatest row), 0 when it
 * does not cross it along a length. A corner within 1/1000 of a pixel of the column is on it. */
static int edge_cut(const EdgeView *e, const GfxVertex *v[3], float at, GfxVertex ends[2])
{
    GfxVertex found[6];
    unsigned i, n = 0, low = 0, high = 0;
    for (i = 0; i < 3; i++) {
        const GfxVertex *a = v[i], *b = v[(i + 1) % 3];
        float da = edge_x(e, a) - at, db = edge_x(e, b) - at;
        if (fabsf(da) <= 1.0e-3f) found[n++] = *a;
        else if (fabsf(db) > 1.0e-3f && (da > 0.0f) != (db > 0.0f)) edge_mix(&found[n++], a, b, da / (da - db));
    }
    for (i = 1; i < n; i++) {
        if (edge_y(e, &found[i]) < edge_y(e, &found[low])) low = i;
        if (edge_y(e, &found[i]) > edge_y(e, &found[high])) high = i;
    }
    if (n < 2 || edge_y(e, &found[high]) - edge_y(e, &found[low]) < 1.0e-3f) return 0;
    ends[0] = found[low], ends[1] = found[high];
    return 1;
}

/* The bands beside a draw of the console's width whose pictures are plain at its edges (gfx_gl_span), drawn after the
 * draw itself (draw_layout), which goes the GPU's way with the console's 4:3 scissor. Drawn here too, from the vertices
 * made on the CPU, the draw's depths came out a little nearer than the GPU's own, and the draws after it at the same
 * depth (the covers that fade each line of the narration in, before the title) failed the depth test: the text showed
 * at once. With the bands first and the draw itself right after them, the GPU stopped for good at the end of the
 * French narration, in every run (the frame's command list sent and never finished, frame 801 or 803; its draws,
 * vertices and shader constants all sound), and drawn the other way round it did not: what in that order upsets the
 * PICA was not found. */
static void edge_draw(unsigned primitive, const GfxVertex *v, const Span *span)
{
    static const uint8_t pair[3][2][3] = {{{0, 1, 2}, {0, 2, 3}}, {{0, 1, 2}, {2, 1, 3}}, {{0, 1, 2}, {0, 2, 3}}};
    const uint8_t(*t)[3] = pair[primitive <= 1 ? 0 : primitive - 2];
    const uint32_t *viewport = &gfx.xf_register[0x1A];
    GfxVertex band[4];
    float front, low = 1.0e30f, high = -1.0e30f;
    unsigned i, k, n, side;
    EdgeView e;

    e.sx = gfx_float(viewport[0]), e.sy = gfx_float(viewport[1]);
    e.ox = gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2); /* less the scissor box offset */
    e.oy = gfx_float(viewport[4]) - (float)((gfx.bp[0x59] >> 10 & 0x3FF) * 2);
    front = edge_area(&e, &v[t[0][0]], &v[t[0][1]], &v[t[0][2]]);
    for (i = 0; i < 4; i++) {
        float x = edge_x(&e, &v[i]);
        if (x < low) low = x;
        if (x > high) high = x;
    }
#ifndef __3DS__
    low = 320.0f + (low - 320.0f) / 0.8f, high = 320.0f + (high - 320.0f) / 0.8f; /* SOAL_WIDE_VIEW's vertices */
#endif
    /* a band on each side, from the column where the draw ends within the console's (or its own end, when it goes on
     * past the console's width: span->beyond) out to the picture's edge, made of each triangle's values on that column
     * (so the colours follow the draw's own down the column) */
    for (side = 0; side < 2; side++) {
        float at = side ? (high < 640.0f || span->beyond ? high : 640.0f) : (low > 0.0f || span->beyond ? low : 0.0f);
        float far = side ? 320.0f + gfx_pica_span_reach + 2.0f : 320.0f - gfx_pica_span_reach - 2.0f;
#ifndef __3DS__
        at = 320.0f + 0.8f * (at - 320.0f), far = 320.0f + 0.8f * (far - 320.0f); /* back into the squeezed picture */
#endif
        for (i = 0; i < 2; i++) {
            const GfxVertex *corner[3] = {&v[t[i][0]], &v[t[i][1]], &v[t[i][2]]};
            if (!edge_cut(&e, corner, at, &band[1])) continue;
            band[0] = band[1], band[3] = band[2];
            band[0].x = (far - e.ox) / e.sx * band[0].w;
            band[3].x = (far - e.ox) / e.sx * band[3].w;
            for (n = 0; n < 4; n++) {
                for (k = 0; k < 8; k++) {
                    if (span->square >> k & 1) band[n].tex[k][0] = side ? span->s_right[k] : span->s_left[k];
                }
            }
            edge_triangle(&e, &band[0], &band[1], &band[2], front);
            edge_triangle(&e, &band[0], &band[2], &band[3], front);
        }
    }
}

/* The bands, after the draw itself, with the picture's scissor. */
static void edge_bands(unsigned primitive, const GfxVertex *v, const Span *span)
{
#ifdef __3DS__
    gfx_gl_span_edges(1);
    edge_draw(primitive, v, span);
    gfx_gl_span_edges(0);
#else
    gfx_wide_clip = 0;
    edge_draw(primitive, v, span);
#endif
}

#ifndef __3DS__
/* A measuring aid (SOAL_SPAN_CUT=1, with SOAL_WIDE_VIEW=1): the draws that the wider picture shows cut at the console's
 * edges: the flat ones kept within the 4:3 that reach a side of it, and those of models that cover the console's
 * picture and not the wider one. Each texture, blend and place (to 16 pixels) logged once. */
static int span_named(Span s) { return gfx_span_rule(&s); }

static int copy_outside_of(const Layout *layout, unsigned count, const uint8_t *data);

static void span_cut(unsigned primitive, const Layout *layout, unsigned count, const uint8_t *data, const Span *across)
{
    static uint32_t seen[4096][3];
    static unsigned seen_count;
    static const char *const names[4] = {"kept", "bands", "wider", "whole"};
    int flat = gfx.xf_register[0x26] & 1;
    float low = across->x_low, high = across->x_high, at[5], st[3] = {0.0f, 0.0f, 1.0f}, top = 1.0e30f, bottom = -1.0e30f;
    uint32_t image = gfx.bp[0x88], address = (gfx.bp[0x94] & 0xFFFFFF) << 5, palette = gfx.bp[0x98], key[3];
    GfxTexture *t = NULL;
    unsigned i;
    Raw raw;

    if (flat) {
        if (!gfx_wide_clip || !(low < high) || high <= 0.0f || low >= 640.0f || (low > 1.0f && high < 639.0f)) return;
    } else {
        const uint8_t *references = given;
        int good = count >= 3 && primitive <= 4 && layout->pos;
        if (!across->kind && copy_read(NULL) >= 0 && !copy_outside_of(layout, count, data)) { /* a copy not stretched */
            static uint32_t last;
            if (port_frame != last) {
                const uint8_t *q = data;
                port_log("span cut: retrace %u, a copy of the frame in perspective, %u vertices:", port_frame, count);
                reference_mode = given ? GIVEN : FROM_MEMORY;
                for (i = 0; i < count && i < 12 && good; i++) {
                    GfxVertex v;
                    q = decode(q, layout, &raw);
                    memset(&v, 0, sizeof v);
                    generate(&raw, &v, gfx.xf_register[0x3F] & 15, ~0u);
                    good = copy_point(at, &gfx.xf_memory[raw.matrix[0] * 4], raw.pos, v.tex[copy_read(NULL)]);
                    port_log("span cut:   %.1f %.1f at %.3f, s %.4f t %.4f%s", at[0], at[1], at[2], at[3], at[4],
                             good ? "" : " (behind the eye, or q not 1)");
                }
                reference_mode = FROM_MEMORY;
                given = references;
                good = 1;
            }
            last = port_frame;
        }
        low = 1.0e30f, high = -1.0e30f;
        reference_mode = given ? GIVEN : FROM_MEMORY;
        for (i = 0; i < count && good; i++) {
            data = decode(data, layout, &raw);
            good = copy_point(at, &gfx.xf_memory[raw.matrix[0] * 4], raw.pos, st);
            if (at[0] < low) low = at[0];
            if (at[0] > high) high = at[0];
            if (at[1] < top) top = at[1];
            if (at[1] > bottom) bottom = at[1];
        }
        reference_mode = FROM_MEMORY;
        given = references;
        if (!good || low > 1.0f || high < 639.0f || low <= -79.0f || high >= 719.0f || bottom - top < 120.0f) return;
        if (across->kind) return; /* copy_span took it */
    }
    if (gfx.bp[0x28] >> 6 & 1)
        t = gfx_texture(address, (image & 0x3FF) + 1, (image >> 10 & 0x3FF) + 1, image >> 20 & 15, palette & 0x3FF,
                        palette >> 10 & 3);
    key[0] = t ? t->sum : 0;
    key[1] = (gfx.bp[0x41] & 0x8E3) << 1 | (uint32_t)flat;
    key[2] = (uint32_t)((int)(low + 4096.0f) >> 4) << 16 | (uint32_t)((int)(high + 4096.0f) >> 4);
    for (i = 0; i < seen_count; i++) if (!memcmp(seen[i], key, sizeof key)) return;
    if (seen_count == 4096) return;
    memcpy(seen[seen_count++], key, sizeof key);
    port_log("span cut: retrace %u, %s, %s, kind %d%s%s, texture %08X %ux%u format %u sum %08X, blend %06X, x %.0f to %.0f, "
             "%u vertices, s %.3f to %.3f, colour %06X alpha %06X", port_frame, flat ? "flat" : "model",
             names[across->kind == 1 ? span_named(*across) : 0], across->kind, across->rect ? " rect" : "",
             across->mesh ? " mesh" : "", t ? address : 0, (image & 0x3FF) + 1, (image >> 10 & 0x3FF) + 1,
             image >> 20 & 15, key[0], gfx.bp[0x41] & 0xFFFFFF, low, high, count, across->s_left[0], across->s_right[0],
             gfx.bp[0xC0] & 0xFFFFFF, gfx.bp[0xC1] & 0xFFFFFF);
}

/* SOAL_WIDE_VIEW: where the draw goes in the squeezed picture, as gfx_pica.c places it (gfx_gl_span, find_units,
 * apply_with). Gives nonzero when it gets bands (edge_bands) after it. */
static int wide_place(unsigned primitive, const Layout *layout, unsigned count, const uint8_t *data, Span *across)
{
    unsigned stages = (gfx.bp[0x00] >> 10 & 15) + 1, i;
    int stretched = 0, coord, how = GFX_SPAN_AS_IT_IS, pictures = 0, repeats = 1;
    float texels;

    if (!spans_width(primitive, layout, count, data, across)) copy_span(primitive, layout, count, data, across);
    wide_view = 0.8f, wide_shift = 0.0f, wide_rows = 1.0f;
    coord = wide_copy = copy_outside_of(layout, count, data) ? -1 : copy_read(&texels);
    for (i = 0; across->kind && i < stages; i++) {
        uint32_t order = gfx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0), base, image, mode;
        if (!(order >> 6 & 1)) continue;
        base = (order & 7) < 4 ? (order & 7) : 0x20 + (order & 7) - 4, image = gfx.bp[0x88 + base];
        mode = gfx.bp[0x80 + base];
        if ((image & 0x3FF) < GFX_SPAN_FLAT && (image >> 10 & 0x3FF) < GFX_SPAN_FLAT) continue;
        pictures++;
        if (!(mode & 3) || !(mode >> 2 & 3)) repeats = 0;
        if (coord < 0 && across->rect && (across->square >> (order >> 3 & 7) & 1)) wide_copy = (int)(order >> 3 & 7);
    }
    if (across->kind && coord >= 0) { /* a copy of the frame at its own scale */
        stretched = across->square >> coord & 1;
    } else if (across->kind) {
        stretched = !pictures || (across->mesh && repeats);
        if (!stretched) how = gfx_span_rule(across);
        /* a pattern that shows one whole repeat at least, at its own scale (gfx_span.c leaves it to the callers) */
        if (!stretched && how == GFX_SPAN_AS_IT_IS && repeats && wide_copy >= 0 && !across->beyond &&
            fabsf(across->s_right[wide_copy] - across->s_left[wide_copy]) * 640.0f / 639.0f >= 0.999f)
            stretched = 1;
        else wide_copy = -1;
    }
    if (stretched) wide_view = 1.0f;
    if (how == GFX_SPAN_FILL) {
        wide_view = 0.8f * across->fill_scale, wide_rows = across->fill_rows;
        wide_shift = 0.8f * across->fill_move / 320.0f;
    }
    if (!stretched && gfx_anchor && how != GFX_SPAN_FILL && (gfx.xf_register[0x26] & 1))
        wide_shift = (float)gfx_anchor * 0.01f * port_nm_cull_wide / 320.0f * 0.8f;
    gfx_wide_clip = (gfx.xf_register[0x26] & 1) && !stretched && !gfx_anchor && !across->glow && across->kind != 2 &&
                    (how == GFX_SPAN_AS_IT_IS || (how == GFX_SPAN_BANDS && !across->beyond));
    if (wide_copy >= 0 && coord >= 0) { /* s about the draw's middle column when stretched, then into the squeezed copy */
        float k = stretched ? 1.25f : 1.0f, middle = across->kind ? across->s_middle[coord] : 0.0f;
        wide_scale = 0.8f * k;
        wide_move = 0.8f * (1.0f - k) * middle + 0.2f * 320.0f / texels;
    } else if (wide_copy >= 0) {
        wide_scale = 1.25f, wide_move = -0.25f * across->s_middle[wide_copy];
    }
    return how == GFX_SPAN_BANDS;
}
#endif

#ifdef __3DS__
/* The sides beside a sheet of tiles (gfx_pica.c gfx_gl_sides: the parchment of the battle results and the menus, 64x64
 * tiles of one atlas). A flat tile of that texture whose left or right edge is the console's gets a band from that edge
 * out to the wider picture's, over the same rows, with the tile's own state and alpha, the picture of the sides in place
 * of the texture: its left half for the left side, its right half for the right, rows by the console's rows. */
static void sides_draw(unsigned primitive, const Layout *layout, const uint8_t *data)
{
    static const uint8_t pair[3][2][3] = {{{0, 1, 2}, {0, 2, 3}}, {{0, 1, 2}, {2, 1, 3}}, {{0, 1, 2}, {0, 2, 3}}};
    const uint8_t(*t)[3] = pair[primitive <= 1 ? 0 : primitive - 2];
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    uint32_t order = gfx.bp[0x28], image = gfx.bp[0x88], palette = gfx.bp[0x98];
    const uint8_t *q = data;
    GfxVertex v[4], band[4];
    GfxTexture *texture;
    EdgeView e;
    float low = 1.0e30f, high = -1.0e30f, front;
    unsigned i, k, n, side;
    int left, right;
    Raw raw;

    if (!(p[6] & 1) || primitive > 4 || layout->pos != DIRECT || layout->nrm > DIRECT || layout->col[0] > DIRECT ||
        layout->col[1] > DIRECT || !(order >> 6 & 1) || (order & 7) != 0)
        return;
    for (i = 0; i < 8; i++) {
        if (layout->tex[i] > DIRECT) return;
    }
    e.sx = gfx_float(viewport[0]), e.sy = gfx_float(viewport[1]);
    e.ox = gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2);
    e.oy = gfx_float(viewport[4]) - (float)((gfx.bp[0x59] >> 10 & 0x3FF) * 2);
    for (i = 0; i < 4; i++) {
        const uint32_t *m;
        float x;
        q = decode(q, layout, &raw);
        m = &gfx.xf_memory[raw.matrix[0] * 4];
        x = gfx_float(m[0]) * raw.pos[0] + gfx_float(m[1]) * raw.pos[1] + gfx_float(m[2]) * raw.pos[2] + gfx_float(m[3]);
        x = e.sx * (gfx_float(p[0]) * x + gfx_float(p[1])) + e.ox;
        if (x < low) low = x;
        if (x > high) high = x;
    }
    left = low >= -1.0f && low <= 1.0f && high < 639.0f;
    right = high >= 639.0f && high <= 641.0f && low > 1.0f;
    if (!left && !right) return;
    texture = gfx_texture((gfx.bp[0x94] & 0xFFFFFF) << 5, (image & 0x3FF) + 1, (image >> 10 & 0x3FF) + 1,
                          image >> 20 & 15, palette & 0x3FF, palette >> 10 & 3);
    if (!texture || !gfx_gl_sides(gfx_texture_alias(texture->sum))) return;
    prepare_lighting();
    reference_mode = FROM_MEMORY;
    for (i = 0; i < 4; i++) {
        data = decode(data, layout, &raw);
        vertex(&raw, &v[i], 0);
    }
    front = edge_area(&e, &v[t[0][0]], &v[t[0][1]], &v[t[0][2]]);
    gfx_gl_sides_on(1);
    for (side = 0; side < 2; side++) {
        float at = side ? high : low, far = side ? 320.0f + gfx_pica_span_reach + 2.0f : 320.0f - gfx_pica_span_reach - 2.0f;
        if (side ? !right : !left) continue;
        for (i = 0; i < 2; i++) {
            const GfxVertex *corner[3] = {&v[t[i][0]], &v[t[i][1]], &v[t[i][2]]};
            if (!edge_cut(&e, corner, at, &band[1])) continue;
            band[0] = band[1], band[3] = band[2];
            band[0].x = (far - e.ox) / e.sx * band[0].w;
            band[3].x = (far - e.ox) / e.sx * band[3].w;
            for (n = 0; n < 4; n++) {
                float x = edge_x(&e, &band[n]), y = edge_y(&e, &band[n]), u, w;
                u = side ? 0.5f + (x - 640.0f) / 160.0f : (x + 80.0f) / 160.0f;
                /* half a texel in from each half's ends (the picture is 80x240: each side 40 columns) */
                if (side) u = u < 0.5f + 0.5f / 80.0f ? 0.5f + 0.5f / 80.0f : u > 1.0f - 0.5f / 80.0f ? 1.0f - 0.5f / 80.0f : u;
                else u = u < 0.5f / 80.0f ? 0.5f / 80.0f : u > 0.5f - 0.5f / 80.0f ? 0.5f - 0.5f / 80.0f : u;
                w = y / 480.0f;
                w = w < 0.5f / 240.0f ? 0.5f / 240.0f : w > 1.0f - 0.5f / 240.0f ? 1.0f - 0.5f / 240.0f : w;
                for (k = 0; k < 8; k++) band[n].tex[k][0] = u, band[n].tex[k][1] = w, band[n].tex[k][2] = 1.0f;
                /* white: the sheet's edge tiles are its dark surround, a tile darkened by its colour (16, 8, 0);
                 * the picture has the surround's colour itself. The alpha stays the tile's. */
                for (k = 0; k < 2; k++) band[n].color[k][0] = band[n].color[k][1] = band[n].color[k][2] = 255.0f;
            }
            edge_triangle(&e, &band[0], &band[1], &band[2], front);
            edge_triangle(&e, &band[0], &band[2], &band[3], front);
        }
    }
    gfx_gl_sides_on(0);
}
#endif

static float anchor_left, anchor_right; /* the "anchor" trace's */

/* 1 when map 0 holds a copy of the frame that covers only part of the texture (gfx_gl_copy_texels) and every vertex's
 * first coordinate falls outside the copied texels: the draw reads the game's pictures beside the copy. Coordinates
 * direct only, taken as the texture's (the menus' tiles). */
static int copy_outside_of(const Layout *layout, unsigned count, const uint8_t *data)
{
    uint32_t image = gfx.bp[0x88], address = (gfx.bp[0x94] & 0xFFFFFF) << 5;
    unsigned across, down, width = (image & 0x3FF) + 1, height = (image >> 10 & 0x3FF) + 1, i;
    float s = 1.0e30f, t = 1.0e30f;
    Raw raw;

    if (given || layout->tex[0] != DIRECT || !gfx_gl_copy_texels(address, &across, &down)) return 0;
    if (across >= width && down >= height) return 0;
    for (i = 0; i < count; i++) {
        data = decode(data, layout, &raw);
        if (raw.tex[0][0] < s) s = raw.tex[0][0];
        if (raw.tex[0][1] < t) t = raw.tex[0][1];
    }
    return s * (float)width >= (float)across - 0.5f || t * (float)height >= (float)down - 0.5f;
}

#ifdef __3DS__
/* drawTriStripsFixedNormal, with the UV pairs already collected by the framer. Only the first
 * generator is active and reads UV0. Keep transform's exact lighting and projection arithmetic. */
static int fixed_lit_strip(unsigned count, const uint8_t *p, const uint8_t *uv)
{
    static GfxVertex strip[64];
    static int enabled = -1;
    Raw raw;
    unsigned i, k;

    if (enabled < 0) enabled = port_setting_number("SOAL_PICA_LIT_STRIPS", 1) != 0;
    if (!enabled || count < 3 || count > 64 || !uv || gfx.vcd_lo != 0x2A00 || gfx.vcd_hi != 3 ||
        gfx.vat_a[7] != 0x50F77009 || lit.generators != 1 || gfx.xf_register[0x40] != 0x280 ||
        port_trace("draw") || port_trace("vertex") || port_trace("caller") || port_trace("anchor")) return 0;
    raw.matrix[0] = gfx.matrix_index_a & 63;
    raw.matrix[1] = gfx.matrix_index_a >> 6 & 63;
    for (k = 0; k < 4; k++) raw.col[1][k] = 255.0f;
    for (i = 0; i < count; i++, p += 30, uv += 4) {
        for (k = 0; k < 3; k++) {
            raw.pos[k] = gfx_float(be32(p + 4 * k));
            raw.nrm[k] = gfx_float(be32(p + 12 + 4 * k));
        }
        color(p + 24, 5, raw.col[0]);
        raw.tex[0][0] = (int16_t)be16(uv) * (1.0f / 256);
        raw.tex[0][1] = (int16_t)be16(uv + 2) * (1.0f / 256);
        transform(&raw, &strip[i]);
    }
    return gfx_pica_lit_strip(strip, count);
}
#endif

/* The four vertices of a draw that gets bands (edge_draw), made on the CPU; the draw's data is left to be read again. */
static void band_corners(const Layout *layout, unsigned count, const uint8_t *data, GfxVertex corner[4])
{
    const uint8_t *references = given;
    unsigned i;
    Raw raw;

    reference_mode = given ? GIVEN : FROM_MEMORY;
    for (i = 0; i < count && i < 4; i++) {
        data = decode(data, layout, &raw);
        vertex(&raw, &corner[i], 0);
    }
    reference_mode = FROM_MEMORY;
    given = references;
}

static void draw_layout(unsigned primitive, unsigned format, const Layout *layout, unsigned count,
                        const uint8_t *data)
{
    GfxVertex ring[4], *r[4] = {&ring[0], &ring[1], &ring[2], &ring[3]}, *spare;
    Raw raw;
    unsigned i, gpu;
    int bands = 0;
    GfxVertex all[4];
    Span span;
#ifdef __3DS__
    int copy_outside;
#endif

    gfx.draws++;
    { /* A measuring aid (SOAL_SPAN_CENSUS=1, above) */
        static int census = -1;
        if (census < 0) census = port_setting_number("SOAL_SPAN_CENSUS", 0) != 0;
        if (census && spans_width(primitive, layout, count, data, NULL)) span_census(layout, count, data);
        static int near = -1;
        if (near < 0) near = port_setting_number("SOAL_SPAN_NEAR", 0) != 0;
        if (near) span_near(primitive, layout, count, data);
#ifndef __3DS__
        static int wide = -1;
        if (wide < 0) {
            gfx_pica_depth = (int)port_setting_number("SOAL_PICA_DEPTH", 0);
            wide = port_setting_number("SOAL_WIDE_VIEW", 0) != 0;
            if (wide) port_nm_cull_wide = 80.0f, gfx_pica_span_reach = 400.0f; /* the game's code asks too (port_hud_shift) */
        }
        static int cut = -1;
        if (wide) bands = wide_place(primitive, layout, count, data, &span);
        if (cut < 0) cut = port_setting_number("SOAL_SPAN_CUT", 0) != 0;
        if (cut && wide) span_cut(primitive, layout, count, data, &span);
#endif
    }
    if (gfx.skip_drawing) return;
    { /* A measuring aid (SOAL_NJ_PROBE=14, ninja_native.c): the drawing thread draws nothing. */
        static int probe = -1;
        if (probe < 0) probe = port_setting_number("SOAL_NJ_PROBE", 0) == 14;
        if (probe) return;
    }
#ifdef __3DS__
    {   /* SOAL_PICA_ONLY=ADDRESS (hex, a measuring aid): only the draws whose map 0 is the texture there, and where
         * each goes (logged every 60 draws of it). Pictures wrong while on. */
        static long only = -1;
        static unsigned seen;
        if (only < 0) only = strtol(port_setting("SOAL_PICA_ONLY", "0"), NULL, 16);
        if (only) {
            uint32_t address = (gfx.bp[0x94] & 0xFFFFFF) << 5;
            if (address != ((uint32_t)only & 0x3FFFFFFFu)) return;
            if (seen++ % 60 == 0) {
                const uint8_t *q = data;
                const uint32_t *m = &gfx.xf_memory[(gfx.matrix_index_a & 63) * 4], *pr = &gfx.xf_register[0x1A];
                Raw raw;
                port_log("only %08lX: draw %u of %u vertices (%u seen), primitive %u, spans %d, gl %d, pica draw %d",
                         (unsigned long)address, gfx.draws, count, seen, primitive, gfx_pica_spans != NULL, gfx.gl,
                         gfx_pica_draw != NULL);
                port_log("only: matrix %g %g %g %g / %g %g %g %g / %g %g %g %g; viewport %g %g %g %g %g %g; projection %g %g "
                         "%g %g %g %g type %u; scissor %06X %06X offset %06X", gfx_float(m[0]), gfx_float(m[1]),
                         gfx_float(m[2]), gfx_float(m[3]), gfx_float(m[4]), gfx_float(m[5]), gfx_float(m[6]),
                         gfx_float(m[7]), gfx_float(m[8]), gfx_float(m[9]), gfx_float(m[10]), gfx_float(m[11]),
                         gfx_float(pr[0]), gfx_float(pr[1]), gfx_float(pr[2]), gfx_float(pr[3]), gfx_float(pr[4]),
                         gfx_float(pr[5]), gfx_float(pr[6]), gfx_float(pr[7]), gfx_float(pr[8]), gfx_float(pr[9]),
                         gfx_float(pr[10]), gfx_float(pr[11]), (unsigned)pr[12], (unsigned)gfx.bp[0x20],
                         (unsigned)gfx.bp[0x21], (unsigned)gfx.bp[0x59]);
                for (i = 0; i < count && i < 4; i++) {
                    q = decode(q, layout, &raw);
                    port_log("only: vertex %u: position %g %g %g, colour %g %g %g %g, tex %g %g", i, raw.pos[0], raw.pos[1],
                             raw.pos[2], raw.col[0][0], raw.col[0][1], raw.col[0][2], raw.col[0][3], raw.tex[0][0],
                             raw.tex[0][1]);
                }
            }
        }
    }
    copy_outside = gfx.gl && copy_outside_of(layout, count, data);
    if (copy_outside) gfx_gl_copy_outside(1);
    if (gfx_pica_spans && gfx.gl) {
        if (!spans_width(primitive, layout, count, data, &span)) copy_span(primitive, layout, count, data, &span);
        if (gfx_gl_span(&span)) { /* its pictures plain at the console's edges: bands of them beyond (edge_draw) */
            prepare_lighting();
            band_corners(layout, count, data, all);
            bands = 1; /* after the draw itself (edge_draw), which is below, within the console's columns */
            gfx_gl_span_edges(0);
        }
        if (count == 4 && !span.kind) sides_draw(primitive, layout, data);
    }
    gpu = gfx.gl && !port_trace("vertex") ? gfx_gl_gpu_draw(primitive) : 0;
    if (gpu && gfx_pica_draw && !gfx_check_vertex && !port_trace("draw") && !port_trace("caller") &&
        gfx_pica_draw(primitive, count, layout, data, given)) {
        given = NULL;
        if (copy_outside) gfx_gl_copy_outside(0);
        {   /* SOAL_PICA_ONLY (above): the PICA's state after one draw in 60 */
            static long only = -1;
            static unsigned logged;
            if (only < 0) only = strtol(port_setting("SOAL_PICA_ONLY", "0"), NULL, 16);
            if (only && logged++ % 60 == 0) gfx_gl_log_state();
        }
        if (bands) edge_bands(primitive, all, &span);
        return;
    }
    prepare_lighting();
    if (!gpu && gfx.gl && primitive == 3 && format == 7 && fixed_lit_strip(count, data, given)) {
        given = NULL;
        if (copy_outside) gfx_gl_copy_outside(0);
        return;
    }
#else
    /* SOAL_PIXEL_CENSUS (gfx_raster.c): the draws of position, normal and colour direct with a coordinate by index
     * (Ninja's fn_802A52C4 and the strip sets made from it) counted apart. */
    gfx_raster_tag = layout->pos == 1 && layout->nrm == 1 && layout->col[0] == 1 && layout->tex[0] == 3;
    gfx_raster_census();
    prepare_lighting();
    if (bands) band_corners(layout, count, data, all);
    gpu = gfx.gl && !port_trace("vertex") ? gfx_gl_gpu_draw(primitive) : 0;
#endif
    reference_mode = given ? GIVEN : FROM_MEMORY;
    if (port_trace("draw")) {
        port_log("GX: draw %u: primitive %u, format %u, %u vertices of %u bytes; descriptor %05X %04X, format %08X %08X %08X",
                 gfx.draws, primitive, format, count, layout->size, gfx.vcd_lo, gfx.vcd_hi, gfx.vat_a[format],
                 gfx.vat_b[format], gfx.vat_c[format]);
    }
    if (port_trace("vertex")) {
        const uint32_t *m = &gfx.xf_memory[(gfx.matrix_index_a & 63) * 4], *p = &gfx.xf_register[0x20];
        port_log("GX:   matrix %u: %g %g %g %g / %g %g %g %g / %g %g %g %g; projection %g %g %g %g %g %g type %u",
                 gfx.matrix_index_a & 63, gfx_float(m[0]), gfx_float(m[1]), gfx_float(m[2]), gfx_float(m[3]),
                 gfx_float(m[4]), gfx_float(m[5]), gfx_float(m[6]), gfx_float(m[7]), gfx_float(m[8]), gfx_float(m[9]),
                 gfx_float(m[10]), gfx_float(m[11]), gfx_float(p[0]), gfx_float(p[1]), gfx_float(p[2]), gfx_float(p[3]),
                 gfx_float(p[4]), gfx_float(p[5]), p[6]);
    }
    if (port_trace("draw")) {
#ifdef __3DS__
        int dirty = gfx.state_changed;
#endif
        gfx_trace_state();
        port_log("GX:   channels %u: colour %05X %05X alpha %05X %05X; texgens %u: %05X %05X %05X, post %u: %03X %03X %03X",
                 gfx.xf_register[0x09] & 3, gfx.xf_register[0x0E], gfx.xf_register[0x0F], gfx.xf_register[0x10],
                 gfx.xf_register[0x11], gfx.xf_register[0x3F] & 15, gfx.xf_register[0x40], gfx.xf_register[0x41],
                 gfx.xf_register[0x42], gfx.xf_register[0x12] & 1, gfx.xf_register[0x50], gfx.xf_register[0x51],
                 gfx.xf_register[0x52]);
#ifdef __3DS__
        if (gfx.gl) gfx.state_changed |= dirty;
#endif
    }
    if (port_trace("caller")) port_sys_backtrace(); /* who sent it: tools/build/callers.py names the addresses */
    for (i = 0; i < count; i++) {
        GfxVertex *v;
        data = decode(data, layout, &raw);
        if (gfx_anchor && port_trace("anchor")) { /* where an anchored widget's draws are, in the console's pixels */
            GfxVertex t;
            float x;
            transform(&raw, &t);
            x = 320.0f + 320.0f * t.x / (t.w != 0.0f ? t.w : 1.0f);
            if (!i || x < anchor_left) anchor_left = x;
            if (!i || x > anchor_right) anchor_right = x;
            if (i + 1 == count) {
                port_log("anchor %d: draw of %u vertices, x %.0f to %.0f%s", gfx_anchor, count, anchor_left,
                         anchor_right, gfx.xf_register[0x26] & 1 ? "" : " (perspective)");
            }
        }
        if (port_trace("vertex")) {
            GfxVertex t;
            transform(&raw, &t);
            port_log("GX:   vertex %u: matrix %u, position %g %g %g, clip %g %g %g %g, colour %g %g %g %g, tex %g %g",
                     i, raw.matrix[0], raw.pos[0], raw.pos[1], raw.pos[2], t.x, t.y, t.z, t.w, t.color[0][0],
                     t.color[0][1], t.color[0][2], t.color[0][3], t.tex[0][0], t.tex[0][1]);
        }
        switch (primitive) {
        case 0: /* quads */
        case 1:
            v = &ring[i & 3];
            vertex(&raw, v, gpu);
            if ((i & 3) == 3) {
                gfx_triangle(&ring[0], &ring[1], &ring[2]);
                gfx_triangle(&ring[0], &ring[2], &ring[3]);
            }
            break;
        case 2: /* triangles */
            v = &ring[i % 3];
            vertex(&raw, v, gpu);
            if (i % 3 == 2) gfx_triangle(&ring[0], &ring[1], &ring[2]);
            break;
        case 3: /* triangle strip: every second triangle is wound the other way */
            if (i < 3) {
                vertex(&raw, r[i], gpu);
            } else {
                spare = r[0], r[0] = r[1], r[1] = r[2], r[2] = spare;
                vertex(&raw, r[2], gpu);
            }
            if (i >= 2) {
                if (i & 1) gfx_triangle(r[1], r[0], r[2]);
                else gfx_triangle(r[0], r[1], r[2]);
            }
            break;
        case 4: /* triangle fan */
            if (i < 3) {
                vertex(&raw, r[i], gpu);
            } else {
                spare = r[1], r[1] = r[2], r[2] = spare;
                vertex(&raw, r[2], gpu);
            }
            if (i >= 2) gfx_triangle(r[0], r[1], r[2]);
            break;
        case 5: /* lines */
            vertex(&raw, &ring[i & 1], gpu);
            if (i & 1) gfx_line(&ring[0], &ring[1]);
            break;
        case 6: /* line strip */
            if (i == 0) {
                vertex(&raw, r[1], gpu);
            } else {
                spare = r[0], r[0] = r[1], r[1] = spare;
                vertex(&raw, r[1], gpu);
                gfx_line(r[0], r[1]);
            }
            break;
        default: /* points */
            vertex(&raw, &ring[0], gpu);
            gfx_point(&ring[0]);
            break;
        }
    }
    if (port_trace("draw")) gfx_trace_pixels();
    reference_mode = FROM_MEMORY;
    given = NULL;
#ifdef __3DS__
    if (copy_outside) gfx_gl_copy_outside(0);
#endif
    if (bands) edge_bands(primitive, all, &span);
}
