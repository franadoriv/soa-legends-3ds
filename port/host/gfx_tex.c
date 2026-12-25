/* Textures: decoding the console's texture formats from game memory, and encoding frame buffer
 * copies back into it. Host code; see gfx.h.
 *
 * A texture is identified by its address, size and format (and palette); the decoded copy is kept
 * and reused while a sum of the source bytes stays the same, since the game may rewrite a texture in
 * place. The formats are those of GXTexture.c (GXGetTexBufferSize gives the tile sizes). */
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gfx.h"

#define CACHE_SIZE 1024

static GfxTexture cache[CACHE_SIZE];
static int cache_count;

/* Set by a drawing back end that keeps its own copy of every texture (the 3DS's gfx_pica.c): the decoded
 * pixels are then made only when it asks for them (gfx_texture_pixels) and dropped when it has copied
 * them (gfx_texture_done), instead of being kept beside its copy. The software rasterizer reads
 * t->pixels directly and needs them kept (0, the default). */
int gfx_texture_transient;
GfxTextureCounts gfx_texture_counts;

/* The clock of the cache's uses, for the least recently used choices: it advances with each draw. Not
 * gfx.draws itself, which starts again at every frame (gfx_fifo.c): with it, the entries the first draws of
 * a frame used looked the oldest of all, and a full cache gave them up for every new texture while entries
 * of scenes long gone stayed (in the attract demo's night scene five textures were made again every frame,
 * 55 ms a retrace of uploads). */
static uint32_t use_clock, use_draws = UINT32_MAX;

static uint32_t use_now(void)
{
    if (gfx.draws != use_draws) use_draws = gfx.draws, use_clock++;
    return use_clock;
}

/* When memory runs short (a 3DS has far less than a PC): the decoded copy that went longest unused, not
 * one the draw being prepared uses, is freed and its slot left empty (all zero; it matches no texture,
 * whose sizes are never 0) for the next new one. 0 when there is none to give up. */
static int give_up_oldest(const GfxTexture *keep)
{
    int i, oldest = -1;

    for (i = 0; i < cache_count; i++) {
        const GfxTexture *t = &cache[i];
        if (t == keep || !t->pixels || t->used == use_now()) continue;
        if (oldest < 0 || t->used < cache[oldest].used) oldest = i;
    }
    if (oldest < 0) return 0;
    free(cache[oldest].pixels);
    memset(&cache[oldest], 0, sizeof cache[oldest]);
    return 1;
}

/* Tile width and height, and bytes per tile, by format. */
static void tile_of(unsigned format, unsigned *tw, unsigned *th, unsigned *bytes)
{
    switch (format) {
    case 0x0: /* I4 */
    case 0x8: /* CI4 */
        *tw = 8, *th = 8, *bytes = 32;
        break;
    case 0x1: /* I8 */
    case 0x2: /* IA4 */
    case 0x9: /* CI8 */
        *tw = 8, *th = 4, *bytes = 32;
        break;
    case 0x6: /* RGBA8 */
        *tw = 4, *th = 4, *bytes = 64;
        break;
    case 0xE: /* CMPR */
        *tw = 8, *th = 8, *bytes = 32;
        break;
    default: /* IA8, RGB565, RGB5A3, CI14X2 */
        *tw = 4, *th = 4, *bytes = 32;
        break;
    }
}

static uint32_t source_size(unsigned width, unsigned height, unsigned format)
{
    unsigned tw, th, bytes;

    tile_of(format, &tw, &th, &bytes);
    return ((width + tw - 1) / tw) * ((height + th - 1) / th) * bytes;
}

/* A Fletcher-style sum: a running total of the words and a total of those totals, so that a change of
 * any one word, or words that trade places, changes it. The game invalidates the texture cache every
 * frame, so every texture a frame uses is summed once a frame (about 400 in the attract demo's 3D
 * scene): this costs two additions a word, where a rotate, xor and multiply did before. */
static uint32_t sum_of(const uint8_t *bytes, uint32_t count, uint32_t sum)
{
    uint32_t a = sum, b = ~sum, i;

    for (i = 0; i + 16 <= count; i += 16) {
        uint32_t w[4];
        memcpy(w, bytes + i, 16);
        a += w[0], b += a;
        a += w[1], b += a;
        a += w[2], b += a;
        a += w[3], b += a;
    }
    for (; i < count; i++) a += bytes[i], b += a;
    return a ^ (b << 16 | b >> 16);
}

/* A quick look for a change: 64 words spread over the source, and its last. */
static uint32_t sample_of(const uint8_t *bytes, uint32_t count)
{
    uint32_t a = 0, b = 0, step = (count / 64) & ~3u, k, w;

    for (k = 0; k < 64; k++) {
        memcpy(&w, bytes + k * step, 4);
        a += w, b += a;
    }
    memcpy(&w, bytes + count - 4, 4);
    a += w, b += a;
    return a ^ (b << 16 | b >> 16);
}

/* The sum of the palette an indexed texture reads: 16 entries for CI4, 256 for CI8, up to 16384 otherwise. */
static uint32_t palette_sum(unsigned format, unsigned tlut_offset, uint32_t sum)
{
    uint32_t entries = format == 8 ? 16 : format == 9 ? 256 : 16384, start = (tlut_offset << 9) % GFX_TLUT_BYTES;

    if (start + entries * 2 > GFX_TLUT_BYTES) entries = (GFX_TLUT_BYTES - start) / 2;
    return sum_of(gfx.tlut + start, entries * 2, sum);
}

void gfx_texture_tile(unsigned format, unsigned *tw, unsigned *th, unsigned *bytes)
{
    tile_of(format, tw, th, bytes);
}

uint32_t gfx_texture_bytes(unsigned width, unsigned height, unsigned format)
{
    return source_size(width, height, format);
}

/* SOAL_TEX_FULL: a texture compared with its source again (each frame: the game invalidates them all at
 * a frame's start) is summed whole one time in this many, and otherwise only sampled, with its palette
 * whole. A change the samples miss (a few texels written by the CPU) shows that many comparisons late at
 * worst. 16 on a 3DS, where summing some 400 textures a frame took about a fifth of the drawing thread;
 * 1 (always whole) elsewhere. */
#ifdef __3DS__
#define FULL_DEFAULT 16
#define TEXTURES_DEFAULT "romfs:/textures"
#else
#define FULL_DEFAULT 1
#define TEXTURES_DEFAULT ""
#endif

/* Pictures of the port's own for some of the game's textures (SOAL_TEXTURES=FOLDER; on a 3DS the RomFS's textures/ by
 * default, which run.py fills through tools/3ds/texture.py --pack). Two kinds of file, F the format in hexadecimal, WxH
 * the texture's size, SUM the sum_of of the game's bytes:
 * - F-WxH-SUM.bin, a whole texture in the game's own encoding (made from the game's own picture: kept in build/art,
 *   never in the repository). Not for CMPR or the formats with a palette.
 * - F-WxH-SUM+X+Y+LWxLH.rgba, a layer: LW x LH texels of RGBA8 (alpha not mixed into the colour) laid over the texture
 *   with their top left corner at (X, Y). Only for RGB565, RGB5A3 and RGBA8. The layers' pictures are the port's own
 *   (port/3ds/textures/list.txt): no part of the game's picture is needed. F-WxH-SUM+X+Y+LWxLH=.rgba: the same, but the
 *   layer takes its rectangle's place whole (lay_over). With "en", "fr", "es" or "de" before ".rgba": only while the
 *   game's text is in that language ("en" for the American text too).
 * When the cache meets a texture of that format and size whose bytes sum to SUM, the pictures are written over it in the
 * game's memory: every way of drawing it then sees them, and the cache takes it for a texture whose contents changed. */
typedef struct Replacement {
    uint32_t sum, size;                 /* the game's texture: the sum of its bytes, their count */
    unsigned width, height, format, used;
    unsigned x, y, layer_width, layer_height; /* a layer: put over the texture at (x, y); 0 x 0: the whole texture */
    int whole;                          /* a layer that replaces its rectangle, transparent texels too */
    uint8_t *bytes;                     /* the whole texture in its encoding, or the layer's RGBA8 (alpha not mixed in) */
} Replacement;
static Replacement *replacements;
static int replacement_count = -1;

static uint32_t rgb565(unsigned v);
static uint32_t rgb5a3(unsigned v);

/* The rest of a layer's name, after its size: "[=][LANGUAGE].rgba", the language the running one. */
static int for_this_language(const char *rest)
{
    static const char *const codes[4] = {"en", "fr", "es", "de"};
    int language = port_language();

    if (*rest == '=') rest++;
    return !strcmp(rest, ".rgba") || (!strncmp(rest, codes[language > 0 ? language : 0], 2) && !strcmp(rest + 2, ".rgba"));
}

static void load_replacements(void)
{
    const char *folder = port_setting("SOAL_TEXTURES", TEXTURES_DEFAULT);
    DIR *dir;
    struct dirent *entry;
    char path[600];

    replacement_count = 0;
    if (!folder || !*folder || !(dir = opendir(folder))) return;
    while ((entry = readdir(dir)) != NULL) {
        unsigned format, width, height, sum, x = 0, y = 0, layer_width = 0, layer_height = 0;
        uint32_t bytes;
        int end = 0;
        Replacement *grown, *r;
        FILE *file;
        if (sscanf(entry->d_name, "%x-%ux%u-%8x.bin%n", &format, &width, &height, &sum, &end) == 4 &&
            !entry->d_name[end]) {
            if (format >= 8) continue;
        } else if (sscanf(entry->d_name, "%x-%ux%u-%8x+%u+%u+%ux%u%n", &format, &width, &height, &sum, &x, &y,
                          &layer_width, &layer_height, &end) == 8 &&
                   for_this_language(entry->d_name + end)) {
            /* a layer: only for the colour formats, inside the texture */
            if ((format != 4 && format != 5 && format != 6) || !layer_width || !layer_height || x >= width ||
                y >= height || layer_width > width - x || layer_height > height - y)
                continue;
        } else {
            continue;
        }
        if (!width || !height || width > 1024 || height > 1024) continue;
        grown = realloc(replacements, (size_t)(replacement_count + 1) * sizeof *replacements);
        if (!grown) break;
        replacements = grown;
        r = &replacements[replacement_count];
        memset(r, 0, sizeof *r);
        r->sum = sum, r->width = width, r->height = height, r->format = format;
        r->x = x, r->y = y, r->layer_width = layer_width, r->layer_height = layer_height;
        r->whole = layer_width && entry->d_name[end] == '=';
        r->size = source_size(width, height, format);
        bytes = layer_width ? (uint32_t)layer_width * layer_height * 4 : r->size;
        r->bytes = malloc(bytes);
        snprintf(path, sizeof path, "%s/%s", folder, entry->d_name);
        file = r->bytes ? fopen(path, "rb") : NULL;
        if (file) {
            if (fread(r->bytes, 1, bytes, file) == bytes && fgetc(file) == EOF) replacement_count++;
            else port_log("textures: %s is not %u bytes: left out", path, (unsigned)bytes);
            fclose(file);
        }
        if (&replacements[replacement_count] == r) free(r->bytes);
    }
    closedir(dir);
    port_log("textures: %d pictures of the port's own in %s", replacement_count, folder);
}

/* A layer put over a texture of a colour format in the game's memory: each texel under it decoded, the layer's texel
 * laid over it by its alpha, and encoded again (RGB5A3 as tools/3ds/texture.py does: opaque from alpha 0xE0). A layer
 * whose name ends in "=.rgba" takes the place of its rectangle whole instead: each texel the layer's colour and alpha,
 * transparent ones too, so nothing of the game's picture under it is left. */
static void lay_over(uint8_t *source, const Replacement *r)
{
    unsigned tiles_across = (r->width + 3) / 4, lx, ly;

    for (ly = 0; ly < r->layer_height; ly++) {
        for (lx = 0; lx < r->layer_width; lx++) {
            const uint8_t *top = r->bytes + ((size_t)ly * r->layer_width + lx) * 4;
            unsigned x = r->x + lx, y = r->y + ly, i = (y % 4) * 4 + x % 4, tile = (y / 4) * tiles_across + x / 4;
            unsigned ta = top[3], under, da, oa, c[3], k;
            uint8_t *at = source + (size_t)tile * (r->format == 6 ? 64 : 32) + 2 * i;
            uint32_t was;
            if (!ta && !r->whole) continue;
            if (r->whole) {
                was = 0; /* nothing under it */
            } else if (r->format == 6) {
                was = GFX_RGBA(at[1], at[32], at[33], at[0]);
            } else {
                unsigned v = (unsigned)at[0] << 8 | at[1];
                was = r->format == 4 ? rgb565(v) : rgb5a3(v);
            }
            da = was >> 24;
            under = 255 - ta;
            oa = ta + (da * under + 127) / 255;
            for (k = 0; k < 3; k++) {
                unsigned d = was >> (8 * k) & 0xFF;
                c[k] = oa ? (top[k] * ta * 255 + d * da * under + oa * 255 / 2) / (oa * 255) : 0;
                if (c[k] > 255) c[k] = 255;
            }
            if (r->format == 6) {
                at[0] = (uint8_t)oa, at[1] = (uint8_t)c[0], at[32] = (uint8_t)c[1], at[33] = (uint8_t)c[2];
            } else {
                unsigned v;
                if (r->format == 4) v = (c[0] >> 3) << 11 | (c[1] >> 2) << 5 | c[2] >> 3;
                else if (oa >= 0xE0) v = 0x8000 | (c[0] >> 3) << 10 | (c[1] >> 3) << 5 | c[2] >> 3;
                else v = (oa >> 5) << 12 | (c[0] >> 4) << 8 | (c[1] >> 4) << 4 | c[2] >> 4;
                at[0] = (uint8_t)(v >> 8), at[1] = (uint8_t)v;
            }
        }
    }
}

/* With a language of the European disc (SOAL_LANG, lang.c): the sum of the American disc's texture whose place the
 * language's texture with these bytes takes (the pack's LANGUAGE/aliases.txt, tools/3ds/lang_pack.py), so that the
 * port's pictures for the American one (the title's "3D", the sides of the results) are found for it too; else the
 * sum itself. */
uint32_t gfx_texture_alias(uint32_t sum)
{
    static uint32_t *from, *to;
    static int count = -1;
    int low, high;

    if (count < 0) {
        char path[600];
        unsigned a, b;
        int room = 0, i;
        FILE *file;

        count = 0;
        if (!port_language_folder()) return sum;
        snprintf(path, sizeof path, "%s/aliases.txt", port_language_folder());
        if (!(file = fopen(path, "r"))) return sum;
        while (fscanf(file, "%8x %8x", &a, &b) == 2) {
            if (count == room) {
                uint32_t *f2, *t2;
                room = room ? room * 2 : 64;
                f2 = realloc(from, (size_t)room * sizeof *from);
                if (f2) from = f2;
                t2 = realloc(to, (size_t)room * sizeof *to);
                if (t2) to = t2;
                if (!f2 || !t2) break;
            }
            for (i = count; i > 0 && from[i - 1] > a; i--) from[i] = from[i - 1], to[i] = to[i - 1]; /* kept sorted */
            from[i] = a, to[i] = b, count++;
        }
        fclose(file);
        port_log("textures: %d textures of the language in the place of the American disc's (%s)", count, path);
    }
    low = 0, high = count - 1;
    while (low <= high) {
        int middle = (low + high) / 2;
        if (from[middle] == sum) return to[middle];
        if (from[middle] < sum) low = middle + 1;
        else high = middle - 1;
    }
    return sum;
}

/* Writes the port's pictures for the texture at `source` over it, if there are any: a whole texture first, then the
 * layers. 1 when it did. */
static int replace(uint8_t *source, uint32_t size, unsigned width, unsigned height, unsigned format, uint32_t sum)
{
    int k, pass, done = 0;

    if (replacement_count < 0) load_replacements();
    sum = gfx_texture_alias(sum);
    for (pass = 0; pass < 2; pass++) {
        for (k = 0; k < replacement_count; k++) {
            Replacement *r = &replacements[k];
            if (r->sum != sum || r->width != width || r->height != height || r->format != format || r->size != size ||
                !r->layer_width != !pass)
                continue;
            if (pass) lay_over(source, r);
            else memcpy(source, r->bytes, size);
            done = 1;
            if (r->used++ < 4)
                port_log("textures: %ux%u format %X (sum %08X) %s", width, height, format, (unsigned)sum,
                         pass ? "with a layer" : "replaced");
        }
    }
    return done;
}

/* Before a back end reads a texture's bytes from the game's memory again (gfx_pica.c's upload, after its copy was given
 * up for room): the game may have loaded the texture's own bytes again since the cache last summed them (most of the
 * time the cache compares only a sample, which may be the same for both), and a replaced texture must not go up with
 * the game's bytes. A full sum, only for textures of a size and format some picture of the port's own has. */
void gfx_texture_replace_again(const GfxTexture *t)
{
    uint32_t size;
    uint8_t *source;
    int k;

    if (replacement_count < 0) load_replacements();
    for (k = 0; k < replacement_count; k++) {
        const Replacement *r = &replacements[k];
        if (r->width == t->width && r->height == t->height && r->format == t->format) break;
    }
    if (k == replacement_count) return;
    size = source_size(t->width, t->height, t->format);
    source = (uint8_t *)gfx_ram(t->address, size);
    if (source) replace(source, size, t->width, t->height, t->format, sum_of(source, size, 0));
}

static uint32_t rgb565(unsigned v)
{
    unsigned r = v >> 11 & 31, g = v >> 5 & 63, b = v & 31;
    return GFX_RGBA(r << 3 | r >> 2, g << 2 | g >> 4, b << 3 | b >> 2, 255);
}

static uint32_t rgb5a3(unsigned v)
{
    if (v & 0x8000) {
        unsigned r = v >> 10 & 31, g = v >> 5 & 31, b = v & 31;
        return GFX_RGBA(r << 3 | r >> 2, g << 3 | g >> 2, b << 3 | b >> 2, 255);
    } else {
        unsigned a = v >> 12 & 7, r = v >> 8 & 15, g = v >> 4 & 15, b = v & 15;
        return GFX_RGBA(r * 17, g * 17, b * 17, a << 5 | a << 2 | a >> 1);
    }
}

static uint32_t palette(unsigned index, unsigned offset, unsigned format)
{
    const uint8_t *entry = gfx.tlut + ((offset << 9) + index * 2) % GFX_TLUT_BYTES;
    unsigned v = be16(entry);

    switch (format) {
    case 0: return GFX_RGBA(v & 0xFF, v & 0xFF, v & 0xFF, v >> 8); /* IA8: alpha, then intensity */
    case 1: return rgb565(v);
    default: return rgb5a3(v);
    }
}

/* One tile of texture t from its bytes p: its n texels, row by row. */
static void decode_tile(const GfxTexture *t, const uint8_t *p, unsigned n, uint32_t tile[64])
{
    unsigned i;

    switch (t->format) {
    case 0x0: /* I4 */
        for (i = 0; i < n; i++) {
            unsigned v = (p[i / 2] >> (i & 1 ? 0 : 4) & 15) * 17;
            tile[i] = GFX_RGBA(v, v, v, v);
        }
        break;
    case 0x1: /* I8 */
        for (i = 0; i < n; i++) tile[i] = GFX_RGBA(p[i], p[i], p[i], p[i]);
        break;
    case 0x2: /* IA4: alpha in the high half */
        for (i = 0; i < n; i++) {
            unsigned v = (p[i] & 15) * 17;
            tile[i] = GFX_RGBA(v, v, v, (p[i] >> 4) * 17);
        }
        break;
    case 0x3: /* IA8: alpha first */
        for (i = 0; i < n; i++) tile[i] = GFX_RGBA(p[2 * i + 1], p[2 * i + 1], p[2 * i + 1], p[2 * i]);
        break;
    case 0x4:
        for (i = 0; i < n; i++) tile[i] = rgb565(be16(p + 2 * i));
        break;
    case 0x5:
        for (i = 0; i < n; i++) tile[i] = rgb5a3(be16(p + 2 * i));
        break;
    case 0x6: /* RGBA8: 16 alpha-red pairs, then 16 green-blue pairs */
        for (i = 0; i < n; i++) tile[i] = GFX_RGBA(p[2 * i + 1], p[32 + 2 * i], p[33 + 2 * i], p[2 * i]);
        break;
    case 0x8: /* CI4 */
        for (i = 0; i < n; i++) {
            tile[i] = palette(p[i / 2] >> (i & 1 ? 0 : 4) & 15, t->tlut_offset, t->tlut_format);
        }
        break;
    case 0x9: /* CI8 */
        for (i = 0; i < n; i++) tile[i] = palette(p[i], t->tlut_offset, t->tlut_format);
        break;
    case 0xA: /* CI14X2 */
        for (i = 0; i < n; i++) tile[i] = palette(be16(p + 2 * i) & 0x3FFF, t->tlut_offset, t->tlut_format);
        break;
    case 0xE: { /* CMPR: four 4x4 blocks of two colours and sixteen 2-bit choices */
        unsigned block;
        for (block = 0; block < 4; block++, p += 8) {
            unsigned c0 = be16(p), c1 = be16(p + 2), bx = (block & 1) * 4, by = (block >> 1) * 4, k;
            uint32_t colors[4];
            colors[0] = rgb565(c0);
            colors[1] = rgb565(c1);
            for (k = 0; k < 4; k++) {
                unsigned a = colors[0] >> (8 * k) & 0xFF, b = colors[1] >> (8 * k) & 0xFF;
                unsigned two = c0 > c1 ? (a * 5 + b * 3) >> 3 : (a + b) >> 1;
                unsigned three = c0 > c1 ? (b * 5 + a * 3) >> 3 : two;
                if (k == 0) colors[2] = colors[3] = 0;
                colors[2] |= two << (8 * k);
                colors[3] |= three << (8 * k);
            }
            if (c0 <= c1) colors[3] &= 0x00FFFFFF; /* the fourth choice is transparent */
            for (k = 0; k < 16; k++) {
                tile[(by + k / 4) * 8 + bx + (k & 3)] = colors[p[4 + k / 4] >> (6 - 2 * (k & 3)) & 3];
            }
        }
        break;
    }
    default:
        for (i = 0; i < n; i++) tile[i] = GFX_RGBA(255, 0, 255, 255);
        break;
    }
}

void gfx_decode_texture(GfxTexture *t, const uint8_t *source)
{
    unsigned tw, th, bytes, tx, ty, x, y, w = t->width, h = t->height;
    uint32_t tile[64];

    tile_of(t->format, &tw, &th, &bytes);
    for (ty = 0; ty < h; ty += th) {
        for (tx = 0; tx < w; tx += tw, source += bytes) {
            decode_tile(t, source, tw * th, tile);
            for (y = 0; y < th && ty + y < h; y++) {
                for (x = 0; x < tw && tx + x < w; x++) t->pixels[(ty + y) * w + tx + x] = tile[y * tw + x];
            }
        }
    }
}

/* The texels of columns left to left + width - 1 and rows top to top + height - 1 of texture t, row by row into out,
 * decoded from the game's memory (only the tiles over them); 0 when the region is not all in the texture or its bytes
 * are not in memory. */
int gfx_texture_region(const GfxTexture *t, unsigned left, unsigned top, unsigned width, unsigned height, uint32_t *out)
{
    unsigned tw, th, bytes, tx, ty, x, y, across;
    const uint8_t *source;
    uint32_t tile[64];

    if (!width || !height || left >= t->width || top >= t->height || width > t->width - left ||
        height > t->height - top)
        return 0;
    source = gfx_ram(t->address, source_size(t->width, t->height, t->format));
    if (!source) return 0;
    tile_of(t->format, &tw, &th, &bytes);
    across = (t->width + tw - 1) / tw;
    for (ty = top / th * th; ty < top + height; ty += th) {
        for (tx = left / tw * tw; tx < left + width; tx += tw) {
            decode_tile(t, source + ((ty / th) * across + tx / tw) * bytes, tw * th, tile);
            for (y = 0; y < th; y++) {
                if (ty + y < top || ty + y >= top + height) continue;
                for (x = 0; x < tw; x++) {
                    if (tx + x < left || tx + x >= left + width) continue;
                    out[(ty + y - top) * width + tx + x - left] = tile[y * tw + x];
                }
            }
        }
    }
    return 1;
}

/* Where in the cache a texture was last found, by a hash of what identifies it: every state change asks
 * for its textures again, and a search through a full cache cost about 14,000 instructions a time (the
 * attract demo's 3D scene, counted under QEMU). A hint is checked against the entry it names; one that
 * misses falls back to the search. */
#define HINT_BITS 12
static uint16_t hint[1 << HINT_BITS]; /* the entry's index + 1; 0 for none */

static unsigned hint_of(uint32_t address, unsigned width, unsigned height, unsigned format, unsigned tlut_offset,
                        unsigned tlut_format)
{
    uint32_t h = address >> 5 ^ width << 7 ^ height << 17 ^ format << 27 ^ tlut_offset << 12 ^ tlut_format << 30;
    return (h * 0x9E3779B1u) >> (32 - HINT_BITS);
}

static int is_texture(const GfxTexture *t, uint32_t address, unsigned width, unsigned height, unsigned format,
                      unsigned tlut_offset, unsigned tlut_format)
{
    return t->address == address && t->width == width && t->height == height && t->format == format &&
           t->tlut_offset == tlut_offset && t->tlut_format == tlut_format;
}

/* 1 when a cached texture lies over any byte of [address, address + bytes): a frame buffer copy there
 * may have changed it. */
int gfx_texture_overlaps(uint32_t address, uint32_t bytes)
{
    int i;

    for (i = 0; i < cache_count; i++) {
        const GfxTexture *t = &cache[i];
        if (t->width && t->address < address + bytes &&
            address < t->address + source_size(t->width, t->height, t->format)) {
            return 1;
        }
    }
    return 0;
}

GfxTexture *gfx_texture(uint32_t address, unsigned width, unsigned height, unsigned format,
                        unsigned tlut_offset, unsigned tlut_format)
{
    static long full_every = -1;
    uint32_t size = source_size(width, height, format), sum, sample;
    const uint8_t *source = gfx_ram(address, size);
    int indexed = format >= 8 && format <= 10, i, oldest = 0, created = 0;
    unsigned slot;
    GfxTexture *t;

    if (!source) return NULL;
    if (!(format >= 8 && format <= 10)) tlut_offset = tlut_format = 0;
    slot = hint_of(address, width, height, format, tlut_offset, tlut_format);
    i = hint[slot] - 1;
    if (i < 0 || i >= cache_count || !is_texture(&cache[i], address, width, height, format, tlut_offset, tlut_format)) {
        for (i = 0; i < cache_count; i++) {
            if (is_texture(&cache[i], address, width, height, format, tlut_offset, tlut_format)) break;
        }
        if (i < cache_count) hint[slot] = (uint16_t)(i + 1);
    }
    if (i < cache_count && cache[i].epoch == gfx.texture_epoch) { /* already compared with its source */
        cache[i].used = use_now();
        return &cache[i];
    }
    if (full_every < 0) {
        full_every = port_setting_number("SOAL_TEX_FULL", FULL_DEFAULT);
        if (full_every < 1) full_every = 1;
    }
    sample = size >= 1024 ? sample_of(source, size) : 0;
    if (indexed) sample = palette_sum(format, tlut_offset, sample);
    if (i < cache_count && size >= 1024 && (++cache[i].checks + (uint32_t)i) % (uint32_t)full_every != 0 &&
        cache[i].sample == sample) {
        cache[i].used = use_now();
        cache[i].epoch = gfx.texture_epoch;
        return &cache[i];
    }
    sum = sum_of(source, size, 0);
    {   /* SOAL_TEX_PROBE=ADDRESS (hex, a measuring aid): each full sum of the texture there logged */
        static long probe = -1;
        if (probe < 0) probe = strtol(port_setting("SOAL_TEX_PROBE", "0"), NULL, 16);
        if (probe && (uint32_t)probe == address) {
            uint32_t w[4];
            memcpy(w, source, 16);
            port_log("texture probe: epoch %u, %08X %ux%u format %u: sum %08X, first words %08X %08X %08X %08X",
                     (unsigned)gfx.texture_epoch, (unsigned)address, width, height, format, (unsigned)sum,
                     (unsigned)w[0], (unsigned)w[1], (unsigned)w[2], (unsigned)w[3]);
        }
    }
    if (indexed) {
        sum = palette_sum(format, tlut_offset, sum);
    } else if (replacement_count && replace((uint8_t *)source, size, width, height, format, sum)) {
        sum = sum_of(source, size, 0);
        sample = size >= 1024 ? sample_of(source, size) : 0;
    }
    if (i == cache_count) {
        created = 1;
        gfx_texture_counts.created++;
        for (i = 0; i < cache_count && cache[i].width; i++) {
        } /* a slot given up for memory */
        if (i < cache_count) {
        } else if (cache_count < CACHE_SIZE) {
            i = cache_count++;
        } else {
            for (i = 1; i < cache_count; i++) {
                if (cache[i].used < cache[oldest].used) oldest = i;
            }
            i = oldest;
            gfx_texture_counts.evicted++;
            if (cache[i].epoch + 2 > gfx.texture_epoch) gfx_texture_counts.evicted_hot++;
            free(cache[i].pixels);
        }
        hint[slot] = (uint16_t)(i + 1);
        t = &cache[i];
        memset(t, 0, sizeof *t);
        t->address = address, t->width = width, t->height = height, t->format = format;
        t->tlut_offset = tlut_offset, t->tlut_format = tlut_format;
        if (!gfx_texture_transient) {
            t->pixels = malloc((size_t)width * height * sizeof *t->pixels);
            while (!t->pixels && give_up_oldest(t)) t->pixels = malloc((size_t)width * height * sizeof *t->pixels);
            if (!t->pixels) port_fatal("out of memory for a texture of %ux%u (format %u)", width, height, format);
        }
        t->sum = ~sum;
    }
    t = &cache[i];
    if (t->sum != sum) {
        if (!created) {
            gfx_texture_counts.changed++;
            if (indexed) gfx_texture_counts.changed_indexed++;
        }
        if (gfx_texture_transient) {
            free(t->pixels); /* stale: decoded again when the back end asks */
            t->pixels = NULL;
        } else {
            gfx_decode_texture(t, source);
        }
        t->sum = sum;
        t->version++;
    }
    t->sample = sample;
    t->used = use_now();
    t->epoch = gfx.texture_epoch;
    return t;
}

/* The decoded pixels, decoded now from the game's memory if they are not kept (gfx_texture_transient);
 * NULL when there is no memory for them even after giving up the other decoded copies. */
const uint32_t *gfx_texture_pixels(GfxTexture *t)
{
    if (!t->pixels) {
        const uint8_t *source = gfx_ram(t->address, source_size(t->width, t->height, t->format));
        if (!source) return NULL;
        t->pixels = malloc((size_t)t->width * t->height * sizeof *t->pixels);
        while (!t->pixels && give_up_oldest(t)) t->pixels = malloc((size_t)t->width * t->height * sizeof *t->pixels);
        if (!t->pixels) return NULL;
        gfx_decode_texture(t, source);
    }
    return t->pixels;
}

/* The back end has its copy: the decoded pixels go, if they are not kept. */
void gfx_texture_done(GfxTexture *t)
{
    if (!gfx_texture_transient) return;
    free(t->pixels);
    t->pixels = NULL;
}

/* SOAL_TRACE=textures: the decoded textures a dumped frame used, as raw R, G, B, A bytes, for
 * comparison with an independent decoder ((the decomp's port tests) texture_check.py) and to make pictures in their
 * place (tools/3ds/texture.py). The file name carries the retrace, the address, the size, the format and the sum of the
 * game's bytes (with the palette's for an indexed one). */
void gfx_dump_textures(const char *directory)
{
    char path[600];
    int i;

    for (i = 0; i < cache_count; i++) {
        const GfxTexture *t = &cache[i];
        FILE *file;
        if (t->drawn != gfx.copies) continue; /* no triangle used it since the last frame buffer copy */
        if (!t->pixels) continue; /* not kept (gfx_texture_transient) */
        snprintf(path, sizeof path, "%s/texture-%06u-%08X-%ux%u-f%X-s%08X.rgba", directory, port_frame, t->address,
                 t->width, t->height, t->format, (unsigned)t->sum);
        file = fopen(path, "wb");
        if (!file) continue;
        fwrite(t->pixels, 4, (size_t)t->width * t->height, file);
        fclose(file);
    }
}

/* -- frame buffer to texture (GXFrameBuf.c, GXSetTexCopyDst and GXCopyTex) ----------------------------- */

static unsigned luma(uint32_t pixel)
{
    /* The copy's intensity is the Y of the console's RGB to YUV conversion. */
    unsigned r = pixel & 0xFF, g = pixel >> 8 & 0xFF, b = pixel >> 16 & 0xFF;
    return (r * 66 + g * 129 + b * 25 + 128) / 256 + 16;
}

/* `row_bytes` is what GXSetTexCopyDst worked out for the destination's width: where each row of tiles
 * begins. It is more than the copied tiles take when the destination is wider than the copy: the game
 * captures the 640x480 screen into the corner of a 1024x512 texture (graphics/texture_cache.c, fn_80226D14). */
void gfx_copy_to_texture(uint32_t address, int left, int top, int width, int height, unsigned format,
                         int intensity, int half, int from_depth, unsigned row_bytes)
{
    static int reported[16];
    unsigned tw, th, bytes, tx, ty, x, y, texture_format, rows, columns;
    int step = half ? 2 : 1, w = width / step, h = height / step;
    uint8_t *base, *out;

    /* The copy formats that are also texture formats; the single-channel ones are stored as I8. */
    switch (format) {
    case 0x0: texture_format = 0x0; break; /* R4 or I4 */
    case 0x1: case 0x7: case 0x8: case 0x9: case 0xA: texture_format = 0x1; break; /* one 8-bit channel */
    case 0x2: texture_format = 0x2; break; /* IA4 */
    case 0x3: case 0xB: case 0xC: texture_format = 0x3; break; /* two 8-bit channels */
    case 0x4: texture_format = 0x4; break;
    case 0x5: texture_format = 0x5; break;
    case 0x6: texture_format = 0x6; break;
    default:
        if (!reported[format & 15]++) port_log("GX: frame buffer copy to texture format %X is not done", format);
        return;
    }
    tile_of(texture_format, &tw, &th, &bytes);
    if (w <= 0 || h <= 0) return;
    columns = ((unsigned)w + tw - 1) / tw;
    rows = ((unsigned)h + th - 1) / th;
    if (row_bytes < columns * bytes) row_bytes = columns * bytes;
    base = gfx_ram(address, (rows - 1) * row_bytes + columns * bytes);
    if (!base) return;
    for (ty = 0; ty < (unsigned)h; ty += th) {
        out = base + ty / th * row_bytes;
        for (tx = 0; tx < (unsigned)w; tx += tw, out += bytes) {
#ifdef __3DS__
            /* With the graphics card drawing (gfx.gl) nothing draws into gfx.color or gfx.depth there: every
             * pixel a copy reads is the same, and so is every tile it writes. The first is made as below,
             * the others copied from it: on the 3DS the pixel by pixel way took 21 ms a retrace in a scene
             * that copies the screen twice a frame (attract demo, 4100 to 4700). On a PC the card's frame was
             * read back into them for the copy (gfx_fifo.c). */
            if (gfx.gl && (tx || ty)) {
                memcpy(out, base, bytes);
                continue;
            }
#endif
            memset(out, 0, bytes);
            for (y = 0; y < th; y++) {
                for (x = 0; x < tw; x++) {
                    int sx = left + (int)(tx + x) * step, sy = top + (int)(ty + y) * step;
                    unsigned i = y * tw + x, r, g, b, a, v;
                    uint32_t pixel;
                    if (sx >= EFB_WIDTH) sx = EFB_WIDTH - 1;
                    if (sy >= EFB_HEIGHT) sy = EFB_HEIGHT - 1;
                    if (from_depth) { /* depth as a 24-bit colour: high byte in red */
                        uint32_t z = gfx.depth[sy * EFB_WIDTH + sx];
                        pixel = GFX_RGBA(z >> 16 & 0xFF, z >> 8 & 0xFF, z & 0xFF, 255);
                    } else {
                        pixel = gfx.color[sy * EFB_WIDTH + sx];
                    }
                    r = pixel & 0xFF, g = pixel >> 8 & 0xFF, b = pixel >> 16 & 0xFF, a = pixel >> 24;
                    v = intensity ? luma(pixel) : r;
                    switch (format) {
                    case 0x0:
                        out[i / 2] |= (uint8_t)((v >> 4) << (i & 1 ? 0 : 4));
                        break;
                    case 0x1: out[i] = (uint8_t)v; break;
                    case 0x7: out[i] = (uint8_t)a; break;
                    case 0x8: out[i] = (uint8_t)r; break;
                    case 0x9: out[i] = (uint8_t)g; break;
                    case 0xA: out[i] = (uint8_t)b; break;
                    case 0x2: out[i] = (uint8_t)((a & 0xF0) | v >> 4); break;
                    case 0x3: out[2 * i] = (uint8_t)a, out[2 * i + 1] = (uint8_t)v; break;
                    case 0xB: out[2 * i] = (uint8_t)g, out[2 * i + 1] = (uint8_t)r; break;
                    case 0xC: out[2 * i] = (uint8_t)b, out[2 * i + 1] = (uint8_t)g; break;
                    case 0x4: put_be16(out + 2 * i, (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3)); break;
                    case 0x5:
                        if (a >= 0xE0) put_be16(out + 2 * i, (uint16_t)(0x8000 | (r >> 3) << 10 | (g >> 3) << 5 | b >> 3));
                        else put_be16(out + 2 * i, (uint16_t)((a >> 5) << 12 | (r >> 4) << 8 | (g >> 4) << 4 | b >> 4));
                        break;
                    default: /* RGBA8 */
                        out[2 * i] = (uint8_t)a, out[2 * i + 1] = (uint8_t)r;
                        out[32 + 2 * i] = (uint8_t)g, out[33 + 2 * i] = (uint8_t)b;
                        break;
                    }
                }
            }
        }
    }
#ifndef __3DS__
    { /* SOAL_WIDE_VIEW (gfx_draw.c): where a copy of the whole frame is */
        extern void gfx_wide_copy(uint32_t address, unsigned bytes, unsigned across, unsigned down);
        if (w == 640) gfx_wide_copy(address, (rows - 1) * row_bytes + columns * bytes, (unsigned)w, (unsigned)h);
    }
#endif
}
