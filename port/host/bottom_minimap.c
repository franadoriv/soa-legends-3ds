/* A field's minimap on the 3DS's bottom screen (on the PC only into SOAL_BOTTOM_DUMP's pictures, with
 * SOAL_BOTTOM_MINIMAP=1). The game's kmap (src/game/field/minimap.c) draws a square of 128x128 of the console's pixels
 * at the top screen's bottom right: texture 0 of its list (the frame: a translucent square with corners), texture 1
 * (the paths found so far: kmap writes the cells the party has seen into it, upload_map), the party's arrow (texture 2,
 * a sprite turned with the party), a marker the scripts may set and the dots of kmodel's trail. With the bottom screen
 * showing it the game draws none of that and tells this file what it would have drawn (port_minimap_shown,
 * port_minimap_dot; port_minimap_held while a dialogue or an event hides it, so that the bottom screen keeps it). Only
 * what the game would show goes there: texture 1 holds the cells found, nothing more.
 * The game thread copies the pictures when they change (`staged`, under a sequence count); the bottom screen's worker
 * (screens_3ds.c) takes them and draws the square on the parchment, scaled 7/4. */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "bottom_map.h"
#include "gfx.h"

enum {
    SIDE = 128,                 /* the console's pixels across the game's square */
    SHOWN = 224,                /* the bottom screen's pixels across it */
    LEFT = (320 - SHOWN) / 2,   /* its place on the bottom screen */
    TOP = (240 - SHOWN) / 2,
    MOST = 128,                 /* the largest map texture taken, a side */
    ARROW = 32,                 /* the largest arrow texture taken, a side */
    COLUMN = 240,
};
#define SCALE ((float)SHOWN / SIDE)

typedef struct {
    uint32_t version;
    uint32_t width[3], height[3];
    int16_t tile[8];            /* the arrow's sprite: width, height, pivot x, y, u0, v0, u1, v1 (of 255) */
    uint32_t layer[2][MOST * MOST];
    uint32_t arrow[ARROW * ARROW];
} Pictures;

static uint32_t word(uint32_t address)
{
    const uint8_t *p = port_ram(address, 4);
    return p ? be32(p) : 0;
}

/* Its own switch, apart from the chart in flight's (bottom_map.c port_bottom_enabled): SOAL_BOTTOM_MINIMAP, the debug
 * menu's "Bottom map (field)". */
static int minimap_on = -1;

int port_minimap_enabled(void)
{
    if (minimap_on < 0) {
#ifdef __3DS__
        minimap_on = port_setting_number("SOAL_BOTTOM_MINIMAP", 1) != 0;
#else
        minimap_on = port_setting_number("SOAL_BOTTOM_MINIMAP", 0) != 0;
#endif
    }
    return minimap_on;
}

void port_minimap_enable(int on) { minimap_on = on != 0; }

int port_minimap_below(void)
{
    return port_minimap_enabled() && port_bottom_lit();
}

/* -- the game thread -------------------------------------------------------------------------------- */

static Pictures staged;
static uint32_t staged_count; /* odd while staged is written */
static uint32_t worker_version; /* the version the worker last took */

/* What the pictures were made from: the textures and the cells found. */
typedef struct {
    uint32_t pixels[3], format[3], width[3], height[3], cells[9];
} Source;
static Source source;

static struct {
    int ok;
    uint32_t frame, left, top;
    float arrow_x, arrow_y, marker_x, marker_y;
    uint32_t arrow_angle;
} report;

static struct {
    uint32_t frame, count;
    float x[4], y[4];
    uint32_t colour[4];
} dots;

static int decode(uint32_t address, uint32_t format, uint32_t width, uint32_t height, uint32_t *out)
{
    GfxTexture t;
    const uint8_t *bytes = port_ram(address, gfx_texture_bytes(width, height, format));
    if (!bytes) return 0;
    memset(&t, 0, sizeof t);
    t.address = address, t.width = width, t.height = height, t.format = format, t.pixels = out;
    gfx_decode_texture(&t, bytes);
    return 1;
}

static int stage(const Source *s)
{
    int ok = 1;
    unsigned i;
    __atomic_store_n(&staged_count, staged_count + 1, __ATOMIC_RELAXED);
    __atomic_thread_fence(__ATOMIC_SEQ_CST);
    for (i = 0; i < 3; i++) staged.width[i] = s->width[i], staged.height[i] = s->height[i];
    ok &= decode(s->pixels[0], s->format[0], s->width[0], s->height[0], staged.layer[0]);
    ok &= decode(s->pixels[1], s->format[1], s->width[1], s->height[1], staged.layer[1]);
    ok &= decode(s->pixels[2], s->format[2], s->width[2], s->height[2], staged.arrow);
    for (i = 0; i < 8; i++) staged.tile[i] = (int16_t)be16(port_ram(0x802E3B88 + 2 * i, 2)); /* mapMinimapPlayerArrowTile */
    staged.version++;
    __atomic_store_n(&staged_count, staged_count + 1, __ATOMIC_RELEASE);
    return ok;
}

/* A texture of kmap's list: its pixels, format and size from Ninja's records. */
static int texture_of(uint32_t entries, unsigned i, Source *s, uint32_t most)
{
    uint32_t texaddr = word(entries + 12 * i + 8), storage = texaddr ? word(texaddr + 0xC) : 0;
    if (!storage) return 0;
    s->format[i] = word(storage + 4), s->width[i] = word(storage + 0x10), s->height[i] = word(storage + 0x14);
    s->pixels[i] = word(storage + 0x20);
    return s->width[i] >= 4 && s->width[i] <= most && s->height[i] >= 4 && s->height[i] <= most && s->pixels[i] &&
           s->format[i] <= 0xE && s->format[i] != 7 && (s->format[i] < 8 || s->format[i] == 0xE);
}

void port_minimap_shown(const uint8_t *work, float arrow_x, float arrow_y, int32_t arrow_angle, float marker_x,
                        float marker_y)
{
    uint32_t resource = be32(work + 0x1C8), params = word(resource + 0x10), list = word(resource + 0x20);
    uint32_t entries = word(list), bit, i;
    Source now;
    static unsigned refused;
    report.ok = 0;
    if (!params || word(params) < 16 || !entries || word(list + 4) < 3) {
        if (refused++ < 4) port_log("bottom minimap: not shown at retrace %u: parameters %u, textures %u", port_frame, word(params), word(list + 4));
        return;
    }
    memset(&now, 0, sizeof now);
    if (!texture_of(entries, 0, &now, MOST) || !texture_of(entries, 1, &now, MOST) ||
        !texture_of(entries, 2, &now, ARROW)) {
        if (refused++ < 4)
            port_log("bottom minimap: not shown at retrace %u: textures of formats %u, %u, %u, %ux%u, %ux%u, %ux%u",
                     port_frame, now.format[0], now.format[1], now.format[2], now.width[0], now.height[0], now.width[1],
                     now.height[1], now.width[2], now.height[2]);
        return;
    }
    bit = word(params + 4 + 4 * 15);
    for (i = 0; i < 9; i++) now.cells[i] = word(0x80310B3C + 4 * ((bit >> 5) + i));
    if (memcmp(&now, &source, sizeof now)) {
        if (!stage(&now)) return;
        source = now;
    }
    report.left = word(params + 4 + 4 * 10), report.top = word(params + 4 + 4 * 11);
    report.arrow_x = arrow_x - (float)(int32_t)report.left, report.arrow_y = arrow_y - (float)(int32_t)report.top;
    report.marker_x = marker_x - (float)(int32_t)report.left, report.marker_y = marker_y - (float)(int32_t)report.top;
    report.arrow_angle = (uint32_t)arrow_angle & 0xFFFF;
    report.frame = port_frame, report.ok = 1;
}

void port_minimap_held(void)
{
    if (report.ok) report.frame = port_frame;
}

void port_minimap_dot(float x, float y, uint32_t colour)
{
    if (dots.frame != port_frame) dots.frame = port_frame, dots.count = 0;
    if (dots.count == 4) return;
    dots.x[dots.count] = x, dots.y[dots.count] = y, dots.colour[dots.count] = colour;
    dots.count++;
}

/* kmap runs once a game frame (two retraces); in the field (game mode 6) only. */
int port_minimap_sample(BottomMap *s)
{
    unsigned i;
    if (!port_minimap_below() || !report.ok || port_frame - report.frame > 6 || word(0x803475CC) != 6) return 0;
    memset(s, 0, sizeof *s);
    s->variant = BOTTOM_MINIMAP;
    s->tick = (port_frame + 1) / 2;
    s->minimap = staged.version;
    s->arrow_x = report.arrow_x, s->arrow_y = report.arrow_y, s->arrow_angle = report.arrow_angle;
    s->marker_x = report.marker_x, s->marker_y = report.marker_y, s->marker_colour = word(0x80346DB4);
    if (port_frame - dots.frame <= 3) {
        for (i = 0; i < dots.count; i++) {
            s->dot_x[i] = dots.x[i] - (float)(int32_t)report.left, s->dot_y[i] = dots.y[i] - (float)(int32_t)report.top;
            s->dot_colour[i] = dots.colour[i];
        }
        s->dots = dots.count;
    }
    return 1;
}

int port_minimap_due(const BottomMap *now, const BottomMap *last)
{
    unsigned i;
    if (now->minimap != last->minimap || __atomic_load_n(&worker_version, __ATOMIC_ACQUIRE) != now->minimap)
        return 1;
    if (now->arrow_x != last->arrow_x || now->arrow_y != last->arrow_y || now->arrow_angle != last->arrow_angle ||
        now->marker_x != last->marker_x || now->marker_y != last->marker_y || now->marker_colour != last->marker_colour ||
        now->dots != last->dots)
        return 1;
    for (i = 0; i < now->dots; i++)
        if (now->dot_x[i] != last->dot_x[i] || now->dot_y[i] != last->dot_y[i] || now->dot_colour[i] != last->dot_colour[i])
            return 1;
    return 0;
}

/* -- the worker ------------------------------------------------------------------------------------- */

static Pictures taken;
static uint8_t frame[320 * COLUMN * 3]; /* BGR, column by column from the left, each from the bottom up */
/* The parchment under the square with the two layers, in the frame's order: column by column, each from the bottom up,
 * so that a column of the square is one run of the frame's bytes. */
static uint8_t square[SHOWN * SHOWN * 3];
static int framed;

/* What the last picture drew over the square (the dots, the arrow, the marker), in the square's pixels: drawn over
 * again from the square, and only there, at the next. */
typedef struct {
    int x0, y0, x1, y1; /* x1 and y1 past the box; empty when x0 >= x1 */
} Box;
static Box drawn[6];
static unsigned drawn_count;

static uint8_t *at(int x, int y) { return frame + ((size_t)x * COLUMN + (COLUMN - 1 - y)) * 3; }
static uint8_t *square_at(int x, int y) { return square + ((size_t)x * SHOWN + (SHOWN - 1 - y)) * 3; }

static Box clip(int x0, int y0, int x1, int y1)
{
    Box b = {x0 < 0 ? 0 : x0, y0 < 0 ? 0 : y0, x1 > SHOWN ? SHOWN : x1, y1 > SHOWN ? SHOWN : y1};
    if (b.x0 >= b.x1 || b.y0 >= b.y1) b.x0 = b.x1 = 0;
    return b;
}

static void damaged(BottomDamage *damage, Box b)
{
    int x, top = TOP + b.y0, bottom = TOP + b.y1;
    for (x = b.x0; x < b.x1; x++)
        damage->columns[LEFT + x] |= ((1u << ((bottom + 7) / 8)) - 1) & ~((1u << (top / 8)) - 1);
}

/* The square's pixels back into the frame over a box. */
static void restore(Box b, BottomDamage *damage)
{
    int x;
    for (x = b.x0; x < b.x1; x++) memcpy(at(LEFT + x, TOP + b.y1 - 1), square_at(x, b.y1 - 1), (size_t)(b.y1 - b.y0) * 3);
    damaged(damage, b);
}

/* The pictures the game thread staged, if it is not writing them now. */
static int take(void)
{
    uint32_t first = __atomic_load_n(&staged_count, __ATOMIC_ACQUIRE);
    if (first & 1) return 0;
    memcpy(&taken, &staged, sizeof taken);
    __atomic_thread_fence(__ATOMIC_ACQUIRE);
    if (__atomic_load_n(&staged_count, __ATOMIC_RELAXED) != first) return 0;
    __atomic_store_n(&worker_version, taken.version, __ATOMIC_RELEASE);
    return 1;
}

/* The texture's colour and alpha at (u, v) in texels, between the four nearest, the colour premultiplied by alpha;
 * outside: clamped (clamp) or nothing. */
static void sample(const uint32_t *pixels, int width, int height, float u, float v, int clamp, float out[4])
{
    int x0 = (int)floorf(u), y0 = (int)floorf(v), i, j;
    float fx = u - (float)x0, fy = v - (float)y0;
    out[0] = out[1] = out[2] = out[3] = 0.0f;
    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; i++) {
            int x = x0 + i, y = y0 + j;
            float weight = (i ? fx : 1.0f - fx) * (j ? fy : 1.0f - fy);
            if (clamp) {
                x = x < 0 ? 0 : x >= width ? width - 1 : x;
                y = y < 0 ? 0 : y >= height ? height - 1 : y;
            } else if (x < 0 || y < 0 || x >= width || y >= height) continue;
            if (weight <= 0.0f) continue;
            uint32_t p = pixels[y * width + x];
            float a = (float)(p >> 24) * weight;
            out[0] += (float)(p & 255) * a, out[1] += (float)(p >> 8 & 255) * a, out[2] += (float)(p >> 16 & 255) * a;
            out[3] += a;
        }
    }
    out[0] /= 255.0f, out[1] /= 255.0f, out[2] /= 255.0f, out[3] /= 255.0f;
}

/* Over a pixel (B, G, R) a premultiplied colour. */
static void over(uint8_t *bgr, const float c[4])
{
    float keep = 1.0f - c[3];
    if (c[3] <= 0.0f) return;
    bgr[0] = (uint8_t)(c[2] + bgr[0] * keep + 0.5f);
    bgr[1] = (uint8_t)(c[1] + bgr[1] * keep + 0.5f);
    bgr[2] = (uint8_t)(c[0] + bgr[2] * keep + 0.5f);
}

/* The frame's fill is a dark blue of alpha 146 (57%), over the game's scene; over the parchment that comes out grey,
 * so it is drawn opaque there (its alpha times FILL, at most 1), the soft edges kept. */
#define FILL (255.0f / 146.0f)

static void make_square(void)
{
    int x, y, k;
    for (y = 0; y < SHOWN; y++) {
        for (x = 0; x < SHOWN; x++) {
            uint8_t *p = square_at(x, y);
            memcpy(p, port_bottom_picture + ((size_t)(LEFT + x) * COLUMN + (COLUMN - 1 - (TOP + y))) * 3, 3);
            for (k = 0; k < 2; k++) {
                float c[4], w = (float)taken.width[k], h = (float)taken.height[k];
                sample(taken.layer[k], (int)taken.width[k], (int)taken.height[k], (x + 0.5f) * w / SHOWN - 0.5f,
                       (y + 0.5f) * h / SHOWN - 0.5f, 1, c);
                if (k == 0 && c[3] > 0.0f) {
                    float f = fminf(1.0f, c[3] * FILL) / c[3];
                    c[0] *= f, c[1] *= f, c[2] *= f, c[3] *= f;
                }
                over(p, c);
            }
        }
    }
}

/* A rectangle of the console's pixels on the square (drawSolidColorRect2D's), its colour 0xAARRGGBB. */
static Box rectangle(float left, float top, float right, float bottom, uint32_t colour)
{
    Box b = clip((int)floorf(left * SCALE), (int)floorf(top * SCALE), (int)ceilf(right * SCALE),
                 (int)ceilf(bottom * SCALE));
    int x, y;
    float a = (float)(colour >> 24) / 255.0f;
    float c[4] = {(float)(colour >> 16 & 255) * a, (float)(colour >> 8 & 255) * a, (float)(colour & 255) * a, a};
    if (a <= 0.0f) return clip(0, 0, 0, 0);
    for (x = b.x0; x < b.x1; x++)
        for (y = b.y0; y < b.y1; y++) over(at(LEFT + x, TOP + y), c);
    return b;
}

/* spriteDrawTile's arrow: the sprite's corners about its pivot, turned by the angle (y' = s x + c y,
 * x' = c x - s y), its texture from u0, v0 to u1, v1. */
static Box arrow(const BottomMap *s)
{
    float w = taken.tile[0], h = taken.tile[1], px = taken.tile[2], py = taken.tile[3];
    float u0 = taken.tile[4] / 255.0f, v0 = taken.tile[5] / 255.0f, u1 = taken.tile[6] / 255.0f;
    float v1 = taken.tile[7] / 255.0f, tw = (float)taken.width[2], th = (float)taken.height[2];
    float angle = (float)s->arrow_angle * (6.2831853f / 65536.0f), sine = sinf(angle), cosine = cosf(angle);
    float cx = s->arrow_x * SCALE, cy = s->arrow_y * SCALE;
    float reach = (sqrtf(fmaxf(px, w - px) * fmaxf(px, w - px) + fmaxf(py, h - py) * fmaxf(py, h - py)) + 1.0f) * SCALE;
    Box b = clip((int)floorf(cx - reach), (int)floorf(cy - reach), (int)ceilf(cx + reach) + 1, (int)ceilf(cy + reach) + 1);
    int x, y;
    if (w <= 0.0f || h <= 0.0f) return clip(0, 0, 0, 0);
    for (x = b.x0; x < b.x1; x++) {
        for (y = b.y0; y < b.y1; y++) {
            float dx, dy, lx, ly, c[4];
            dx = (x + 0.5f - cx) / SCALE, dy = (y + 0.5f - cy) / SCALE;
            lx = cosine * dx + sine * dy + px, ly = -sine * dx + cosine * dy + py;
            if (lx < -1.0f || ly < -1.0f || lx > w + 1.0f || ly > h + 1.0f) continue;
            sample(taken.arrow, (int)tw, (int)th, (u0 + lx / w * (u1 - u0)) * tw - 0.5f,
                   (v0 + ly / h * (v1 - v0)) * th - 0.5f, 0, c);
            over(at(LEFT + x, TOP + y), c);
        }
    }
    return b;
}

const uint8_t *port_minimap_compose(const BottomMap *s, BottomDamage *damage)
{
    unsigned i;
    int x;
    memset(damage, 0, sizeof *damage);
    if (!framed) memcpy(frame, port_bottom_picture, sizeof frame), framed = 1;
    if (taken.version != s->minimap && take()) {
        make_square();
        drawn_count = 0;
        for (x = 0; x < SHOWN; x++) memcpy(at(LEFT + x, TOP + SHOWN - 1), square_at(x, SHOWN - 1), SHOWN * 3);
        damaged(damage, clip(0, 0, SHOWN, SHOWN));
    }
    if (!taken.version) return port_bottom_picture; /* port_minimap_due asks again */
    for (i = 0; i < drawn_count; i++) restore(drawn[i], damage);
    drawn_count = 0;
    for (i = 0; i < s->dots && i < 4; i++)
        drawn[drawn_count++] =
            rectangle(s->dot_x[i] - 2.0f, s->dot_y[i] - 2.0f, s->dot_x[i] + 2.0f, s->dot_y[i] + 2.0f, s->dot_colour[i]);
    drawn[drawn_count++] = arrow(s);
    drawn[drawn_count++] =
        rectangle(s->marker_x - 2.0f, s->marker_y - 2.0f, s->marker_x + 2.0f, s->marker_y + 2.0f, s->marker_colour);
    for (i = 0; i < drawn_count; i++) damaged(damage, drawn[i]);
    return frame;
}
