/* Vertices: decoding the game's vertex formats, the transform unit (matrices, lighting, texture
 * coordinate generation) and primitive assembly. Host code; see gfx.h.
 *
 * Layouts: the vertex descriptor and formats are assembled in GXAttr.c (GXSetVtxDesc,
 * GXSetVtxAttrFmt), the channel controls and lights in GXLight.c, the texture coordinate generators in
 * GXAttr.c (GXSetTexCoordGen2), projection and matrices in GXTransform.c. */
#include <math.h>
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
    if (gfx_pica_spans && gfx.gl) gfx_gl_span(0); /* a model, not a flat draw across the picture */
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

#ifdef __3DS__
/* Whether a draw is flat (an orthographic projection) and spans the console's whole width, pixel 0 to 640: a background,
 * a fade or a bar, which gfx_pica.c stretches across a picture wider than the console's (gfx_gl_span). Only small draws
 * with every attribute in the stream are looked at (decode then reads nothing else). */
static int spans_width(unsigned primitive, const Layout *layout, unsigned count, const uint8_t *data)
{
    const uint32_t *p = &gfx.xf_register[0x20], *viewport = &gfx.xf_register[0x1A];
    float sx, ox, low = 1.0e30f, high = -1.0e30f;
    unsigned i;
    Raw raw;

    if (!(p[6] & 1) || count < 3 || count > 8 || primitive > 4 || layout->pos != DIRECT) return 0;
    if (layout->nrm > DIRECT || layout->col[0] > DIRECT || layout->col[1] > DIRECT) return 0;
    for (i = 0; i < 8; i++) {
        if (layout->tex[i] > DIRECT) return 0;
    }
    sx = gfx_float(viewport[0]);
    ox = gfx_float(viewport[3]) - (float)((gfx.bp[0x59] & 0x3FF) * 2); /* less the scissor box offset */
    for (i = 0; i < count; i++) {
        const uint32_t *m;
        float x;
        data = decode(data, layout, &raw);
        m = &gfx.xf_memory[raw.matrix[0] * 4];
        x = gfx_float(m[0]) * raw.pos[0] + gfx_float(m[1]) * raw.pos[1] + gfx_float(m[2]) * raw.pos[2] + gfx_float(m[3]);
        x = sx * (gfx_float(p[0]) * x + gfx_float(p[1])) + ox;
        if (x < low) low = x;
        if (x > high) high = x;
    }
    return low <= 1.0f && high >= 639.0f;
}
#endif

/* GXGeometry.c, GXBegin: the primitive is the opcode's bits 3-5. */
void gfx_draw(unsigned primitive, unsigned format, unsigned count, const uint8_t *data)
{
    if (gfx_native_swapped) gfx_native_restore();
    draw_layout(primitive, format, layout_of(format), count, data);
}

/* gfx_draw with the layout given (`format` only names it in traces). */
static void draw_layout(unsigned primitive, unsigned format, const Layout *layout, unsigned count,
                        const uint8_t *data)
{
    GfxVertex ring[4], *r[4] = {&ring[0], &ring[1], &ring[2], &ring[3]}, *spare;
    Raw raw;
    unsigned i, gpu;

    gfx.draws++;
    if (gfx.skip_drawing) return;
    { /* A measuring aid (SOAL_NJ_PROBE=14, ninja_native.c): the drawing thread draws nothing. */
        static int probe = -1;
        if (probe < 0) probe = port_setting_number("SOAL_NJ_PROBE", 0) == 14;
        if (probe) return;
    }
#ifdef __3DS__
    if (gfx_pica_spans && gfx.gl) gfx_gl_span(spans_width(primitive, layout, count, data));
    gpu = gfx.gl && !port_trace("vertex") ? gfx_gl_gpu_draw(primitive) : 0;
    if (gpu && gfx_pica_draw && !gfx_check_vertex && !port_trace("draw") && !port_trace("caller") &&
        gfx_pica_draw(primitive, count, layout, data, given)) {
        given = NULL;
        return;
    }
    prepare_lighting();
#else
    /* SOAL_PIXEL_CENSUS (gfx_raster.c): the draws of position, normal and colour direct with a coordinate by index
     * (Ninja's fn_802A52C4 and the strip sets made from it) counted apart. */
    gfx_raster_tag = layout->pos == 1 && layout->nrm == 1 && layout->col[0] == 1 && layout->tex[0] == 3;
    gfx_raster_census();
    prepare_lighting();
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
#ifdef __3DS__
        if (gfx.gl) gfx.state_changed |= dirty;
#endif
    }
    if (port_trace("caller")) port_sys_backtrace(); /* who sent it: tools/build/callers.py names the addresses */
    for (i = 0; i < count; i++) {
        GfxVertex *v;
        data = decode(data, layout, &raw);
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
}
