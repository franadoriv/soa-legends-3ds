/* Drawing for the naval battles' screens: naval_canvas.h. */
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>

#include "naval_canvas.h"
#include "naval_ships.h"
#include "port_host.h"

extern unsigned port_font_row(unsigned code, int row); /* font_port.c */
extern const uint8_t naval_art[]; /* made by tools/build/build.py from port/3ds/naval */

/* -- pictures ------------------------------------------------------------------------------------------- */

#define PICTURES_MOST 128

static uint32_t le32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static int le16(const uint8_t *p) { return p[0] | p[1] << 8; }

const NavalPicture *naval_picture(const char *name)
{
    static NavalPicture pictures[PICTURES_MOST];
    static int count = -1;
    int i;

    if (count < 0) { /* "NART", their number, then for each a name of 20 bytes, w, h, channels and where it is */
        count = (int)le32(naval_art + 4);
        if (count > PICTURES_MOST) port_fatal("naval: %d pictures, room for %d", count, PICTURES_MOST);
        for (i = 0; i < count; i++) {
            const uint8_t *e = naval_art + 8 + 32 * i;
            pictures[i].name = (const char *)e;
            pictures[i].w = (int16_t)le16(e + 20);
            pictures[i].h = (int16_t)le16(e + 22);
            pictures[i].channels = e[24];
            pictures[i].pixels = naval_art + le32(e + 28);
        }
    }
    for (i = 0; i < count; i++)
        if (!strcmp(pictures[i].name, name)) return &pictures[i];
    port_log("naval: no picture \"%s\"", name);
    return NULL;
}

/* What the screens need from files, the ships' portraits (1.6 MB) and the game's big letters: a fifth of a second of reading
 * on the 3DS, so made there by a thread of its own while the menu comes in. Until then there are no portraits, and the
 * port's own letters stand for the big ones. */
static int reading; /* 0 not begun, 1 being read, 2 read */
static NavalPicture portraits[NAVAL_SHIPS][2];

static void read_letters(void);

static void read_portraits(void)
{
#ifdef __3DS__
    const char *path = port_setting("SOAL_NAVAL_PORTRAITS", "romfs:/naval/ships.bin");
#else
    const char *path = port_setting("SOAL_NAVAL_PORTRAITS", "build/naval/ships.bin");
#endif
    FILE *f = fopen(path, "rb");
    uint8_t *data = NULL;
    size_t size = 0, start = 8 + 16 * NAVAL_SHIPS;
    int i, k;

    if (f && fseek(f, 0, SEEK_END) == 0) {
        long end = ftell(f);
        rewind(f);
        if (end > (long)start && end < 0x400000 && (data = malloc((size_t)end)) != NULL) size = fread(data, 1, (size_t)end, f);
    }
    if (f) fclose(f);
    if (size <= start || memcmp(data, "NSHP", 4) || le16(data + 4) != 1 || le16(data + 6) != NAVAL_SHIPS) {
        port_log("naval: no ships' portraits in %s", path);
        free(data);
        return;
    }
    for (i = 0; i < NAVAL_SHIPS; i++) {
        const uint8_t *e = data + 8 + 16 * i;
        for (k = 0; k < 2; k++) { /* the large one, then the small one */
            NavalPicture *p = &portraits[i][k ^ 1];
            uint32_t at = le32(e + 8 + 4 * k), bytes;
            p->w = (int16_t)le16(e + 4 * k), p->h = (int16_t)le16(e + 2 + 4 * k);
            p->channels = 4;
            bytes = p->w > 0 && p->h > 0 && p->w <= 400 && p->h <= 240 ? (uint32_t)(p->w * p->h * 4) : 0;
            if (bytes && at <= size && bytes <= size - at) p->pixels = data + at;
        }
    }
}

static void read_files(void)
{
    read_letters();
    read_portraits();
    __atomic_store_n(&reading, 2, __ATOMIC_RELEASE);
}

void naval_canvas_read(void)
{
    if (reading) return;
    reading = 1;
    if (!port_sys_reader(read_files)) read_files();
}

int naval_canvas_ready(void) { return __atomic_load_n(&reading, __ATOMIC_ACQUIRE) == 2; }

const NavalPicture *naval_portrait(int ship, int large)
{
    if (ship < 0 || ship >= NAVAL_SHIPS) return NULL;
    naval_canvas_read();
    return naval_canvas_ready() && portraits[ship][large != 0].pixels ? &portraits[ship][large != 0] : NULL;
}

/* -- the canvas ----------------------------------------------------------------------------------------- */

void naval_clip_none(NavalCanvas *c) { c->left = c->top = 0, c->right = c->w, c->bottom = c->h; }

void naval_clip(NavalCanvas *c, int x, int y, int w, int h)
{
    naval_clip_none(c);
    if (x > 0) c->left = x;
    if (y > 0) c->top = y;
    if (x + w < c->w) c->right = x + w;
    if (y + h < c->h) c->bottom = y + h;
}

void naval_canvas_rows(NavalCanvas *c, uint8_t *pixels, int w, int h)
{
    c->base = pixels, c->w = w, c->h = h, c->dx = 3, c->dy = 3 * w;
    naval_clip_none(c);
}

void naval_canvas_columns(NavalCanvas *c, uint8_t *pixels, int w, int h)
{
    c->base = pixels + 3 * (h - 1), c->w = w, c->h = h, c->dx = 3 * h, c->dy = -3;
    naval_clip_none(c);
}

static uint8_t mix(int under, int over, int alpha) /* alpha 0 to 255 */
{
    int v = under * (255 - alpha) + over * alpha + 128;
    return (uint8_t)((v + (v >> 8)) >> 8);
}

static void blend(uint8_t *p, int r, int g, int b, int alpha)
{
    if (alpha >= 255) p[0] = (uint8_t)b, p[1] = (uint8_t)g, p[2] = (uint8_t)r;
    else if (alpha > 0) p[0] = mix(p[0], b, alpha), p[1] = mix(p[1], g, alpha), p[2] = mix(p[2], r, alpha);
}

void naval_draw(NavalCanvas *c, const NavalPicture *s, int x, int y, int alpha, int how)
{
    int i, j, from_x, to_x, from_y, to_y;

    if (!s) return;
    from_x = x < c->left ? c->left - x : 0, to_x = x + s->w > c->right ? c->right - x : s->w;
    from_y = y < c->top ? c->top - y : 0, to_y = y + s->h > c->bottom ? c->bottom - y : s->h;
    for (j = from_y; j < to_y; j++) {
        uint8_t *p = c->base + (x + from_x) * c->dx + (y + j) * c->dy;
        const uint8_t *q = s->pixels + ((how & NAVAL_FLIP ? s->h - 1 - j : j) * s->w + (how & NAVAL_MIRROR ? s->w - 1 - from_x : from_x)) * s->channels;
        int step = how & NAVAL_MIRROR ? -s->channels : s->channels;
        if (s->channels == 3 && !how && alpha >= 255) { /* the sheets behind everything: copied */
            for (i = from_x; i < to_x; i++, p += c->dx, q += 3) p[0] = q[2], p[1] = q[1], p[2] = q[0];
            continue;
        }
        for (i = from_x; i < to_x; i++, p += c->dx, q += step) {
            int a = s->channels == 4 ? q[3] : 255, r = q[0], g = q[1], b = q[2];
            if (!a) continue;
            if (how & NAVAL_SILHOUETTE) r = 30, g = 24, b = 22;
            if (how & NAVAL_GREY) r = g = b = (r * 3 + g * 5 + b * 2) / 16 + 24;
            if (alpha < 255) a = a * alpha / 255;
            blend(p, r, g, b, a);
        }
    }
}

void naval_put(NavalCanvas *c, const char *name, int x, int y) { naval_draw(c, naval_picture(name), x, y, 255, 0); }

void naval_draw_within(NavalCanvas *c, const NavalPicture *s, int x, int y, int w, int h)
{
    int i, j, u, v, k, to_w, to_h;

    if (!s || w <= 0 || h <= 0) return;
    if (s->w <= w && s->h <= h) {
        naval_draw(c, s, x + (w - s->w) / 2, y + (h - s->h) / 2, 255, 0);
        return;
    }
    to_w = w, to_h = s->h * w / s->w;
    if (to_h > h) to_h = h, to_w = s->w * h / s->h;
    x += (w - to_w) / 2, y += (h - to_h) / 2;
    for (j = 0; j < to_h; j++) {
        int top = j * s->h / to_h, bottom = (j + 1) * s->h / to_h;
        if (y + j < c->top || y + j >= c->bottom) continue;
        for (i = 0; i < to_w; i++) {
            int left = i * s->w / to_w, right = (i + 1) * s->w / to_w, sum[4] = {0, 0, 0, 0}, n = 0;
            if (x + i < c->left || x + i >= c->right) continue;
            for (v = top; v < bottom || v == top; v++)
                for (u = left; u < right || u == left; u++, n++) {
                    const uint8_t *q = s->pixels + (v * s->w + u) * s->channels;
                    int a = s->channels == 4 ? q[3] : 255;
                    for (k = 0; k < 3; k++) sum[k] += q[k] * a;
                    sum[3] += a;
                }
            if (sum[3]) blend(c->base + (x + i) * c->dx + (y + j) * c->dy, sum[0] / sum[3], sum[1] / sum[3], sum[2] / sum[3], sum[3] / n);
        }
    }
}

/* The place in a picture of `size` for the pixel `i` of `want`, its first `a` and last `b` pixels kept. */
static int place(int i, int want, int size, int a, int b)
{
    if (i < a) return i;
    if (i >= want - b) return size - (want - i);
    if (want - a - b <= 0) return a;
    return a + (i - a) * (size - a - b) / (want - a - b);
}

void naval_stretch(NavalCanvas *c, const char *name, int x, int y, int w, int h, int l, int t, int r, int b, int alpha)
{
    const NavalPicture *s = naval_picture(name);
    int16_t column[400];
    int i, j;

    if (!s || w <= 0 || w > 400) return;
    for (i = 0; i < w; i++) column[i] = (int16_t)(place(i, w, s->w, l, r) * s->channels);
    for (j = 0; j < h; j++) {
        const uint8_t *row = s->pixels + place(j, h, s->h, t, b) * s->w * s->channels;
        uint8_t *p = c->base + x * c->dx + (y + j) * c->dy;
        if (y + j < c->top || y + j >= c->bottom) continue;
        for (i = 0; i < w; i++, p += c->dx) {
            const uint8_t *q = row + column[i];
            int a = s->channels == 4 ? q[3] : 255;
            if (x + i >= c->left && x + i < c->right && a) blend(p, q[0], q[1], q[2], alpha < 255 ? a * alpha / 255 : a);
        }
    }
}

void naval_fill(NavalCanvas *c, int x, int y, int w, int h, uint32_t rgb, int alpha)
{
    int i, j, right = x + w > c->right ? c->right : x + w, bottom = y + h > c->bottom ? c->bottom : y + h;

    if (x < c->left) x = c->left;
    if (y < c->top) y = c->top;
    for (j = y; j < bottom; j++) {
        uint8_t *p = c->base + x * c->dx + j * c->dy;
        for (i = x; i < right; i++, p += c->dx) blend(p, rgb >> 16 & 255, rgb >> 8 & 255, rgb & 255, alpha);
    }
}

void naval_outline(NavalCanvas *c, int x, int y, int w, int h, uint32_t rgb)
{
    naval_fill(c, x, y, w, 1, rgb, 255);
    naval_fill(c, x, y + h - 1, w, 1, rgb, 255);
    naval_fill(c, x, y + 1, 1, h - 2, rgb, 255);
    naval_fill(c, x + w - 1, y + 1, 1, h - 2, rgb, 255);
}

/* -- letters -------------------------------------------------------------------------------------------- */

/* The game's font: cells of 24x24 texels of I4, two letters each, from the space on. FontData.US has them to 0x7F (its
 * first group's first 48); FontData.EU, a language pack's, to 0xFF. */
#define CELLS 112
static uint8_t cells[CELLS][288];
static int cells_there; /* how many */

static void read_letters(void)
{
    char path[512];
    uint8_t *data = malloc(0x14000);
    FILE *f;
    size_t size = 0;
    unsigned i, j, count = 0;

    if (port_text_single_byte() && port_language_root()) snprintf(path, sizeof path, "%s/FontData.EU", port_language_root());
    else snprintf(path, sizeof path, "%s/FontData.US", port_setting("SOAL_DISC", "build/disc-extract/files")), count = 48;
    f = fopen(path, "rb");
    if (f && data) size = fread(data, 1, 0x14000, f);
    if (f) fclose(f);
    if (size > 64 && !memcmp(data, "AFNT", 4) && be32(data + 8) < size - 8) {
        const uint8_t *group = data + be32(data + 8);
        uint32_t list = be32(group);
        if (!count) count = be32(group + 4) < CELLS ? be32(group + 4) : CELLS;
        if (be32(group + 4) >= count && list < size - 8 * count) cells_there = (int)count;
        for (i = 0; i < count && cells_there; i++) {
            const uint8_t *record = data + list + 8 * i;
            uint32_t at = be32(record + 4), bytes = be16(record + 2), n = 0;
            if (at > size || bytes > size - at) { cells_there = 0; break; }
            if (!be16(record)) memcpy(cells[i], data + at, bytes < 288 ? bytes : 288);
            else for (j = 0; j + 1 < bytes && n < 288; j += 2) {
                unsigned many = data[at + j + 1];
                if (many > 288 - n) many = 288 - n;
                memset(cells[i] + n, data[at + j], many), n += many;
            }
        }
    }
    if (!cells_there) port_log("naval: no big letters in %s", path);
    free(data);
}

static const uint8_t *big_cell(unsigned code)
{
    naval_canvas_read();
    return naval_canvas_ready() && code >= 0x20 && (int)((code - 0x20) >> 1) < cells_there ? cells[(code - 0x20) >> 1] : NULL;
}

static void letter(NavalCanvas *c, int x, int y, unsigned code, uint32_t rgb, int big)
{
    int r = rgb >> 16 & 255, g = rgb >> 8 & 255, b = rgb & 255, u, v, w = big ? 12 : 6, h = big ? 24 : 12;
    const uint8_t *cell = big ? big_cell(code) : NULL;

    if (x >= c->right || x + w <= c->left || y >= c->bottom || y + h <= c->top) return;
    for (v = 0; v < h; v++) {
        unsigned row = cell ? 0 : port_font_row(code, big ? v / 2 : v);
        if (y + v < c->top || y + v >= c->bottom) continue;
        for (u = 0; u < w; u++) {
            int ink;
            if (cell) {
                int s = u + (code & 1) * 12, at = (v / 8 * 3 + s / 8) * 32 + (v % 8) * 4 + (s % 8) / 2;
                ink = (cell[at] >> (s & 1 ? 0 : 4) & 15) * 17;
            } else ink = row >> (5 - (big ? u / 2 : u)) & 1 ? 255 : 0;
            if (ink && x + u >= c->left && x + u < c->right) blend(c->base + (x + u) * c->dx + (y + v) * c->dy, r, g, b, ink);
        }
    }
}

int naval_text_width(const char *text, int how) { return (int)strlen(text) * (how & NAVAL_BIG ? 12 : 6); }

void naval_text(NavalCanvas *c, int x, int y, const char *text, uint32_t rgb, int how)
{
    int step = how & NAVAL_BIG ? 12 : 6;

    if (how & NAVAL_CENTRE) x -= naval_text_width(text, how) / 2;
    if (how & NAVAL_RIGHT) x -= naval_text_width(text, how);
    for (; *text; text++, x += step) {
        if (*text == ' ') continue;
        if (how & NAVAL_SHADOW) letter(c, x + 1, y + 1, (uint8_t)*text, 0x100804, how & NAVAL_BIG);
        letter(c, x, y, (uint8_t)*text, rgb, how & NAVAL_BIG);
    }
}

void naval_number(NavalCanvas *c, int x, int y, int value, uint32_t rgb, int how)
{
    char text[16];
    snprintf(text, sizeof text, "%d", value);
    naval_text(c, x, y, text, rgb, how);
}

/* How many letters the first line of a text takes. A figure with its sign stays beside its word. */
static int first_line(const char *text, int most)
{
    int n = (int)strcspn(text, "\n"), cut;

    if (n <= most) return n;
    for (cut = most; cut > 0 && (text[cut] != ' ' || ((text[cut + 1] == '+' || text[cut + 1] == '-') && isdigit((uint8_t)text[cut + 2]))); cut--) {}
    return cut ? cut : most;
}

int naval_paragraph_lines(int w, const char *text)
{
    int lines;

    for (lines = 0; *text; lines++) {
        text += first_line(text, w / 6);
        if (*text == ' ' || *text == '\n') text++;
    }
    return lines;
}

int naval_paragraph(NavalCanvas *c, int x, int y, int w, const char *text, uint32_t rgb, int how)
{
    int most = w / (how & NAVAL_BIG ? 12 : 6), step = how & NAVAL_BIG ? 24 : 13, top = y;
    char line[80];

    if (most > (int)sizeof line - 1) most = (int)sizeof line - 1;
    while (*text) {
        int n = first_line(text, most);
        memcpy(line, text, (size_t)n), line[n] = 0;
        naval_text(c, how & NAVAL_CENTRE ? x + w / 2 : x, y, line, rgb, how);
        y += step;
        text += n;
        if (*text == ' ' || *text == '\n') text++;
    }
    return y - top;
}

/* -- the top screen's texture --------------------------------------------------------------------------- */

void naval_to_texture(const uint8_t *rows, int w, int h, uint8_t *texture, uint32_t stamp)
{
    static const uint8_t dither[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
    int x, y, i, j;

    for (y = 0; y < h; y += 4) {
        uint8_t *tile = texture + (y / 4) * 512 * 8;
        /* The texture's first tile of each row says which picture this is: the cache looks there for a change. */
        for (i = 0; i < 32; i += 4) memcpy(tile + i, &stamp, 4);
        tile += 32;
        for (x = 0; x < w; x += 4, tile += 32)
            for (j = 0; j < 4; j++) {
                const uint8_t *p = rows + ((y + j) * w + x) * 3;
                for (i = 0; i < 4; i++, p += 3) {
                    int d = dither[j][i], r = p[2] + (d >> 1), g = p[1] + (d >> 2), b = p[0] + (d >> 1);
                    put_be16(tile + (j * 4 + i) * 2, (uint16_t)((r > 255 ? 31 : r >> 3) << 11 | (g > 255 ? 63 : g >> 2) << 5 | (b > 255 ? 31 : b >> 3)));
                }
            }
    }
}
