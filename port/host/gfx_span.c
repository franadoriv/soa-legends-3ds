/* How a flat draw that spans the console's whole width goes in a picture wider than the console's 4:3 (the 3DS's top
 * screen shows 400 pixels of the game's scene, 320 of them the console's picture): what gfx_draw.c's spans_width finds
 * out about the draw (GfxSpan), and the textures it reads, decide. gfx_pica.c asks for the 3DS, gfx_draw.c for the PC's
 * SOAL_WIDE_VIEW, so that the PC shows what the 3DS will.
 *
 * Draws without a picture (no texture, or textures of at most GFX_SPAN_FLAT texels a side: fades, bars) and copies of the
 * frame are not looked at here: their callers stretch them. Of the others:
 *
 * - A pattern that repeats both ways and shows more than one repeat across the console's width is the callers' too:
 *   more of it, at its own scale. One shown once is a picture like the others: its sides often do not join (the light of
 *   Fina's Lunar Light).
 * - A picture plain at its edges (a mask, a text on one colour, a drawing with a surround) stays as it is, with bands of
 *   its edge columns beyond it (GFX_SPAN_BANDS): what it shows keeps its shape.
 * - Any other picture shown whole across the draw is an effect laid over the screen, or a picture that fills it:
 *   GFX_SPAN_FILL, drawn wider, out to the picture's edges. Most come from the effects' screen sprite (eff_Sprite2D,
 *   used by some two hundred of the game's files: fog, smoke, fire, rays of light, vignettes, the sepia of a memory),
 *   which draws from -32 to 672: 1.14 times wider fills the 400 pixels. A picture that takes the place of what is there
 *   (a drawing, a photograph) grows down the screen as much as across, so its people keep their shape, and loses 6% at
 *   the top and at the bottom.
 * - One that adds or takes away light and does nothing at its edges but for a few rows (the outline of a fighter, a
 *   star's rays) is drawn as it is, past the console's width too (GFX_SPAN_WHOLE): it is often laid over a model.
 * - A part of a larger texture (the noise over the menus' parchment, a strip of an atlas) stays 4:3. */
#include "gfx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

/* A picture of the console's width (not a copy of the frame) is "plain at its edges" when, on every row the draw shows,
 * the texels from its first column (and from its last) inward for EDGE_PIXELS of the console's pixels differ by at most
 * EDGE_LEVELS in each of red, green, blue and alpha from that column's: one colour, or colours that change only down
 * the screen (the emblem of the new game's opening: blue all round). gfx_draw.c then draws the draw itself with the
 * console's scissor, so that its depths are its own, and after it (edge_draw), beyond the console's columns, bands of
 * its edge columns out to the picture's edges. The answers are kept by texture, its decoding and the texels looked at. */
#define EDGE_PIXELS 16
#define EDGE_LEVELS 12
#define EDGE_KEPT 16

enum { BLEND_ZERO, BLEND_ONE, BLEND_OTHER, BLEND_INVERSE_OTHER, BLEND_ALPHA, BLEND_INVERSE_ALPHA }; /* GXBlendFactor */

typedef struct EdgeAnswer {
    const GfxTexture *texture;
    uint32_t version, sum;
    int left, right, top, bottom, strip, light;
    int plain; /* both edges plain */
    int busy;  /* the rows, in 256ths, where the busier edge column does something to the picture (light) */
} EdgeAnswer;

/* What a texel does to what is there: with `light`, 1 the colour added by its alpha, 2 the colour added, or taken away. */
static int texel_acts(uint32_t texel, int light)
{
    int r = (int)(texel & 0xFF), g = (int)(texel >> 8 & 0xFF), b = (int)(texel >> 16 & 0xFF), a = (int)(texel >> 24);
    int most = r > g ? r : g;
    if (b > most) most = b;
    if (light == 1) most = most * a / 255;
    return most > EDGE_LEVELS;
}

static int strip_plain(const GfxTexture *t, int edge, int inward, int top, int rows, int light, int *busy)
{
    int left = inward > 0 ? edge : edge + inward, width = (inward > 0 ? inward : -inward) + 1, x, y, c, acting = 0;
    const int at = inward > 0 ? 0 : width - 1; /* the edge column in the strip */
    uint32_t *texels;
    int plain = 1;

    if (left < 0 || top < 0) return 0;
    texels = malloc((size_t)width * (size_t)rows * sizeof *texels);
    if (!texels) return 0;
    if (!gfx_texture_region(t, (unsigned)left, (unsigned)top, (unsigned)width, (unsigned)rows, texels)) {
        free(texels);
        return 0;
    }
    for (y = 0; y < rows; y++) {
        const uint32_t *row = texels + y * width, edge_texel = row[at];
        acting += texel_acts(edge_texel, light);
        for (x = 0; plain && x < width; x++) {
            for (c = 0; c < 32; c += 8) {
                int d = (int)(row[x] >> c & 0xFF) - (int)(edge_texel >> c & 0xFF);
                if (d > EDGE_LEVELS || d < -EDGE_LEVELS) plain = 0;
            }
        }
    }
    free(texels);
    acting = acting * 256 / rows;
    if (acting > *busy) *busy = acting;
    return plain;
}

static const EdgeAnswer *edges_of(const GfxTexture *t, const GfxSpan *s, unsigned k, int light)
{
    static EdgeAnswer kept[EDGE_KEPT];
    static unsigned next;
    float w = (float)t->width, h = (float)t->height, step = (s->s_right[k] - s->s_left[k]) * w / (s->x_right - s->x_left);
    float top_t = s->t_top[k] < s->t_bottom[k] ? s->t_top[k] : s->t_bottom[k];
    float bottom_t = s->t_top[k] < s->t_bottom[k] ? s->t_bottom[k] : s->t_top[k];
    EdgeAnswer a;
    unsigned i;

    if (!(step > 0.0f || step < 0.0f)) return NULL;
    memset(&a, 0, sizeof a);
    a.texture = t, a.version = t->version, a.sum = t->sum, a.light = light;
    a.left = (int)floorf(s->s_left[k] * w), a.right = (int)floorf(s->s_right[k] * w);
    a.top = (int)floorf(top_t * h), a.bottom = (int)floorf(bottom_t * h);
    a.strip = (int)ceilf(step * EDGE_PIXELS); /* towards the other edge */
    if (a.strip == 0) a.strip = step > 0.0f ? 1 : -1;
    for (i = 0; i < EDGE_KEPT; i++) {
        const EdgeAnswer *e = &kept[i];
        if (e->texture == t && e->version == a.version && e->sum == a.sum && e->left == a.left &&
            e->right == a.right && e->top == a.top && e->bottom == a.bottom && e->strip == a.strip && e->light == light)
            return e;
    }
    a.busy = -1;
    if (a.bottom >= a.top) {
        a.plain = strip_plain(t, a.left, a.strip, a.top, a.bottom - a.top + 1, light, &a.busy);
        a.plain &= strip_plain(t, a.right, -a.strip, a.top, a.bottom - a.top + 1, light, &a.busy);
    }
    if (a.busy < 0) a.busy = 256; /* not looked at: outside the texture */
    i = next++ % EDGE_KEPT;
    kept[i] = a;
    return &kept[i];
}

static int crosses(float a, float b) /* whether a whole number lies between them: the texture's border */
{
    float low = a < b ? a : b, high = a < b ? b : a;
    return floorf(low + 2.0e-3f) != floorf(high - 2.0e-3f);
}

int gfx_span_rule(GfxSpan *s)
{
    unsigned stages = (gfx.bp[0x00] >> 10 & 15) + 1, i;
    uint32_t blend = gfx.bp[0x41];
    int source = (int)(blend >> 8 & 7), dest = (int)(blend >> 5 & 7), blending = (int)(blend & 1);
    int pictures = 0, plain = 1, whole = 1, pattern = 0, replaces = 0, quiet = 1, light = 0;
    float wide = s->x_high - s->x_low, left, right;

    s->fill_scale = s->fill_rows = 1.0f, s->fill_move = 0.0f;
    if (s->kind != 1 || !s->rect || (gfx.bp[0x00] >> 16 & 7)) return GFX_SPAN_AS_IT_IS; /* no indirect stages */
    if (!(blend & 0x802) && blending && dest == BLEND_ONE) light = source == BLEND_ALPHA ? 1 : source == BLEND_ONE ? 2 : 0;
    if (!(blend & 0x802) && blending && source == BLEND_ZERO && dest == BLEND_INVERSE_OTHER) light = 2;
    for (i = 0; i < stages; i++) {
        uint32_t order = gfx.bp[0x28 + i / 2] >> (i & 1 ? 12 : 0), image, mode, palette, base, w, h, k, format;
        float across, down, own_left, own_top, per_row;
        const EdgeAnswer *edges;
        int wrap_s, wrap_t, crossing;
        GfxTexture *t;
        if (!(order >> 6 & 1)) continue;
        k = order >> 3 & 7;
        if (!(s->square >> k & 1)) return GFX_SPAN_AS_IT_IS;
        base = (order & 7) < 4 ? (order & 7) : 0x20 + (order & 7) - 4;
        image = gfx.bp[0x88 + base], palette = gfx.bp[0x98 + base], mode = gfx.bp[0x80 + base];
        w = (image & 0x3FF) + 1, h = (image >> 10 & 0x3FF) + 1, format = image >> 20 & 15;
        if (w <= GFX_SPAN_FLAT && h <= GFX_SPAN_FLAT) continue;
        t = gfx_texture((gfx.bp[0x94 + base] & 0xFFFFFF) << 5, w, h, format, palette & 0x3FF, palette >> 10 & 3);
        if (!t || gfx_span_copy_at(t->address)) return GFX_SPAN_AS_IT_IS;
        pictures++;
        wrap_s = (mode & 3) != 0, wrap_t = (mode >> 2 & 3) != 0;
        /* the picture's part across the whole draw, and down it */
        across = (s->s_right[k] - s->s_left[k]) / (s->x_right - s->x_left) * wide;
        own_left = s->s_left[k] - across / wide * (s->x_left - s->x_low);
        per_row = s->row_last > s->row_first ? (s->t_bottom[k] - s->t_top[k]) / (s->row_last - s->row_first) : 0.0f;
        down = per_row * (s->y_bottom - s->y_top), own_top = s->t_top[k] - per_row * (s->row_first - s->y_top);
        if (!s->beyond && wrap_s && wrap_t && !(w & (w - 1)) && !(h & (h - 1)) && fabsf(across) * 640.0f / wide > 1.1f)
            return GFX_SPAN_AS_IT_IS; /* the callers' repeats */
        /* over its border: it repeats, scrolled (the screen sprites' fog and rain), or more than once */
        crossing = (wrap_s && crosses(own_left, own_left + across)) || (wrap_t && crosses(own_top, own_top + down));
        pattern |= crossing;
        if (fabsf(across) < 0.9f || (!crossing && (fabsf(across) > 1.1f || fabsf(down) < 0.5f))) whole = 0;
        edges = edges_of(t, s, k, light ? light : 2);
        if (!edges || !edges->plain) plain = 0;
        if (!edges || edges->busy > 32) quiet = 0;
        /* a picture without transparency (not a small one: a fog's) over what is there, not over a part of it alone */
        if ((format == 14 || format == 4) && w >= 256 && h >= 256 && (!blending || (source == BLEND_ALPHA && dest == BLEND_INVERSE_ALPHA)) &&
            s->y_top <= 1.0f && s->y_bottom >= 479.0f)
            replaces = 1;
    }
    if (!pictures) return GFX_SPAN_AS_IT_IS;
    if (plain && !pattern) return GFX_SPAN_BANDS;
    if (!whole) return GFX_SPAN_AS_IT_IS;
    if (light && quiet && !pattern) return GFX_SPAN_WHOLE;
    left = 320.0f - gfx_pica_span_reach, right = 320.0f + gfx_pica_span_reach;
    if (s->x_low < left) left = s->x_low;
    if (s->x_high > right) right = s->x_high;
    s->fill_scale = (right - left) / wide;
    s->fill_move = left + s->fill_scale * (320.0f - s->x_low) - 320.0f;
    if (replaces && !pattern) s->fill_rows = s->fill_scale;
    return GFX_SPAN_FILL;
}
