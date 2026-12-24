/* The chart in flight. No guest calls, DVD requests, texture cache entries or GX commands.
 * The game thread takes a snapshot. On the 3DS a worker owns the atlas and the two pictures. */
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "bottom_map.h"
#include "gfx.h"

/* Immutable DOL tables copied before the first hand-off. */
static uint8_t offsets[3][29][8], positions[3][29][8], masks[21], badges[16], names[16];
static uint8_t compass_uv[5][20], compass_quad[5][52], label_width[29], labels[29][20];
static int enabled = -1;
#ifndef __3DS__
static const char *dump;
static unsigned every;
static const uint8_t *shown = port_bottom_picture; /* the picture last made */
#endif

/* The chart in flight (SOAL_BOTTOM_MAP, the debug menu's "Bottom map (sky)"); the field's minimap has a switch of its
 * own (bottom_minimap.c port_minimap_enabled). */
int port_bottom_enabled(void)
{
    if (enabled < 0) {
#ifdef __3DS__
        enabled = port_setting_number("SOAL_BOTTOM_MAP", 1) != 0;
#else
        dump = port_setting("SOAL_BOTTOM_DUMP", NULL);
        long interval = port_setting_number("SOAL_BOTTOM_EVERY", 60);
        every = interval > 0 ? interval : 60;
        enabled = port_setting_number("SOAL_BOTTOM_MAP", dump != NULL) != 0;
#endif
    }
    return enabled;
}

void port_bottom_enable(int on) { enabled = on; }

/* At the splash screens, the title and in the attract demo the bottom screen has nothing to show: it stays dark (on
 * the 3DS its backlight off) until a new game begins or a save is loaded (title.c), and goes dark again when the
 * title comes back. SOAL_BOTTOM_EARLY=1 lights it from the start, as before. */
static int game_begun;

void port_game_begun(int begun)
{
    if ((begun != 0) != game_begun) port_log("retrace %u: %s", port_frame, begun ? "a game begins: the bottom screen lit" : "no game played: the bottom screen dark");
    game_begun = begun != 0;
}

int port_bottom_lit(void)
{
    static int early = -1;
    if (early < 0) early = port_setting_number("SOAL_BOTTOM_EARLY", 0) != 0;
    return game_begun || early;
}

static float real32(const uint8_t *p)
{
    uint32_t bits = be32(p);
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static int later_hud(unsigned variant)
{
    return variant == 6 || (variant >= 8 && variant != 12);
}

static uint32_t word(uint32_t address) { return be32(GUEST_PTR(address)); }

static int sky_map(void)
{
    return word(0x80347464) == 1 && word(0x80311AC4) == 99;
}

#ifdef __3DS__
/* The drawing thread samples this once per target clear, even with the chart off. */
static int sky_frame;
int port_sky_frame(void) { return __atomic_load_n(&sky_frame, __ATOMIC_RELAXED); }
#endif

int port_altitude_margin(void)
{
#ifdef __3DS__
    /* The 640x480 HUD is shown at half size, even on a wider picture. */
    if (sky_map()) return 18;
#endif
    return 0;
}

int port_bottom_on_sky(void)
{
    return port_bottom_enabled() && sky_map();
}

/* GEAE8P: mapUpdateFieldMode leaves state 8 on the very frame it requests a battle.
 * mapIsSkyTravelScene also covers ship dungeons. Only area 99 streams the
 * world grid (fld_scenery.c). fldShip state 3 and the input gates
 * in fldShipUpdateControlledTask exclude scripted movement, interactions and menus. */
static int sample(BottomMap *s)
{
    const uint8_t *ship, *task, *status = GUEST_PTR(0x80310A1C), *flags = GUEST_PTR(0x80310B3C);
    unsigned i;
    if (!port_bottom_on_sky() || word(0x803475CC) != 6 || word(0x80311AEC) != 8 ||
        word(0x803475D8) || word(0x80347444) || word(0x803473EC) || !word(0x803473E8))
        return 0;
    uint32_t actor = word(0x80347450), owner = word(0x80347454);
    if (!actor || !owner) return 0;
    task = port_ram(owner, 0x28);
    ship = port_ram(actor, 0x4C);
    if (!ship || !task || task[0x19] != 3 || be32(task + 0x24) != actor) return 0;
    s->skipped = 0;
    s->x = real32(ship + 0x38);
    s->z = real32(ship + 0x40);
    s->heading = be32(ship + 0x48);
    float count = 1 + ((150 + real32(ship + 0x3C)) - 0.1f) / 30;
    s->altitude = count >= 10 ? 10 : count > 0 ? (unsigned)count : 0;
    /* The ship advances on odd retraces. Step the animation with it,
     * otherwise every other submission repaints just the glow. */
    s->tick = (port_frame + 1) / 2;
    s->mode = status[0x30] <= 2 ? status[0x30] : 0;
    s->variant = status[6];
    if (s->variant > 16 || !(fabsf(s->x) <= 8400 && fabsf(s->z) <= 7200)) return 0;
    /* worldMapInit prefers the matching HUD but can borrow another ship's. */
    unsigned first = later_hud(s->variant) ? 2 : 0;
    for (i = 0; i < 4; i++)
        if (word(0x80347090 + 4 * (first ^ i))) break;
    s->hud = i == 4 ? 4 : (first ^ i);

    /* worldMapUpdateMarkerVisibility and worldMapInit: places at bit 0x500,
     * the 168 chart cells from bit 0x520, starting at the bottom right. */
    s->places = be32(flags + 0x500 / 8) & 0x1FFFFFFF;
    s->places &= s->variant >= 15 ? ~0x18u : ~(1u << 26);
    if (be32(flags + 0x30) & 0x08000000) s->places &= ~(1u << 5);
    for (i = 0; i < 6; i++) s->cells[i] = be32(flags + 0x520 / 8 + i * 4);
    s->cells[5] &= 255;
    static int tables;
    if (!tables) {
        memcpy(offsets, GUEST_PTR(0x802E3EF0), sizeof offsets); /* worldMapMarkerOffsets */
        memcpy(positions, GUEST_PTR(0x802E41A8), sizeof positions);
        for (i = 0; i < 29; i++) {
            const uint8_t *label = GUEST_PTR(0x802B207C + 8 * i);
            label_width[i] = be16(label);
            const uint8_t *text = port_ram(be32(label + 4), sizeof labels[i]);
            if (!text) return 0;
            memcpy(labels[i], text, sizeof labels[i]);
        }
        for (i = 0; i < 5; i++) {
            const uint8_t *image = GUEST_PTR(0x802E725C + 80 * i);
            const uint8_t *part = port_ram(be32(image + 4), 52);
            if (!part) return 0;
            const uint8_t *uv = port_ram(be32(image) + 20 * be32(part), 20);
            if (!uv) return 0;
            memcpy(compass_quad[i], part, 52);
            memcpy(compass_uv[i], uv, 20);
        }
        for (i = 0; i < 21; i++) masks[i] = be16(port_ram(0x802B1E2C + 2 * i, 2));
        for (i = 0; i < 16; i++) {
            badges[i] = be16(port_ram(0x802B1E58 + 2 * i, 2));
            names[i] = be16(port_ram(0x802B1E7C + 2 * i, 2));
        }
        tables = 1;
    }
    return 1;
}

#ifndef __3DS__
static void dump_picture(const uint8_t *picture)
{
    char path[1024];
    static uint8_t rgb[240][320][3];
    for (int x = 0; x < 320; x++)
        for (int y = 239; y >= 0; y--, picture += 3)
            for (int k = 0; k < 3; k++) rgb[y][x][k] = picture[2 - k];
    snprintf(path, sizeof path, "%s/bottom-%06u.png", dump, port_frame);
    port_sys_make_folder_for(path);
    if (!port_write_png(path, &rgb[0][0][0], 320, 240)) port_log("cannot write %s", path);
}
#endif

static int visible, touch_x, touch_y;
static uint32_t last_touch;

void port_bottom_touch(int x, int y)
{
    touch_x = x < 18 ? 36 : x > 242 ? 484 : 2 * x;
    touch_y = y < 26 ? 52 : y > 218 ? 436 : 2 * y;
    last_touch = port_frame;
}

#ifndef __3DS__
/* Ordered, inclusive intervals in bottom-screen pixels. Independent of PAD. */
static void scripted_touch(void)
{
    static const char *next;
    static unsigned first, last;
    static int active;
    static int x, y;
    if (!next) next = port_setting("SOAL_TOUCH", "");
    while (*next && (!active || port_frame > last)) {
        int n = 0;
        if (sscanf(next, "%u-%u:%d,%d%n", &first, &last, &x, &y, &n) != 4 || !n) {
            next = "";
            last = 0;
            break;
        }
        active = 1;
        next += n;
        if (*next == ';') next++;
        if (port_frame <= last) break;
    }
    if (port_frame >= first && port_frame <= last && last) port_bottom_touch(x, y);
}
#endif
#ifdef __3DS__
void port_bottom_suspend(void)
{
    if (visible) port_3ds_bottom_submit(NULL);
    visible = touch_x = 0;
}
#endif

/* At 60 retraces/s the ship moves at 30 Hz. Track translations and
 * dragging at 15 Hz, turns (both rotating sprites) at 10 Hz, and just
 * the pulse at 5 Hz. Do not delay scene changes or stylus pickup/return. */
static int due(const BottomMap *now, const BottomMap *last)
{
    if (now->variant != last->variant || now->hud != last->hud || now->mode != last->mode ||
        !!now->cursor_x != !!last->cursor_x || now->places != last->places ||
        memcmp(now->cells, last->cells, sizeof now->cells)) return 1;
    unsigned interval = 2;
    if (!now->cursor_x) {
        if (now->heading != last->heading) interval = 3;
        else if (now->x == last->x && now->z == last->z && now->altitude == last->altitude)
            interval = 6;
    }
    return now->tick - last->tick >= interval;
}

/* Retain just the positions, without painting skipped ticks. A pen change
 * on the second retrace of a tick can start a fade with zero elapsed time. */
static int schedule(BottomMap *now, BottomMap *last, int capture)
{
    if (!memcmp(now, last, offsetof(BottomMap, skipped))) return 0;
    if (!capture && !due(now, last)) {
        unsigned n = last->skipped;
        if (n && last->path[n-1].tick == now->tick &&
            last->path[n-1].cursor_x == now->cursor_x && last->path[n-1].cursor_y == now->cursor_y)
            return 0;
        if (n < sizeof last->path / sizeof last->path[0]) {
            last->path[n] = (BottomStep){now->tick, now->x, now->z, now->cursor_x, now->cursor_y};
            last->skipped++;
            return 0;
        }
    }
    now->skipped = last->skipped;
    memcpy(now->path, last->path, now->skipped * sizeof *now->path);
    return 1;
}

void port_bottom_frame(void)
{
    static BottomMap last;
    BottomMap now;
    memset(&now, 0, sizeof now);
#ifdef __3DS__
    port_time_push(PORT_TIME_BOTTOM_HOOK);
#else
    (void)port_bottom_enabled(); /* reads SOAL_BOTTOM_DUMP before a game begins too */
#endif
#ifdef __3DS__
    /* the sky map's field and the ship battles (scenes from 500 on), which the game runs as fields (game mode 6); the sky
     * map's own battles (mode 7) keep its flag and area 99, and are drawn as any battle */
    __atomic_store_n(&sky_frame, word(0x803475CC) == 6 && (sky_map() || word(0x80311AC4) >= 500), __ATOMIC_RELAXED);
#endif
    int lit = port_bottom_lit();
    static int naval;
    int ours = port_naval_bottom();
    if (ours) { /* the naval battles' menus and order table */
        naval = 1;
#ifdef __3DS__
        if (ours == 2) {
            uint8_t *canvas = port_3ds_bottom_canvas();
            if (canvas) port_naval_bottom_draw(canvas), port_3ds_bottom_submit_canvas();
        }
        port_3ds_bottom_light(lit);
        port_time_pop();
#else
        static uint8_t canvas[320 * 240 * 3];
        if (ours == 2) port_naval_bottom_draw(canvas);
        shown = canvas;
        if (dump && !(port_frame % every)) dump_picture(shown);
#endif
        return;
    }
    int show = lit && sample(&now);
    /* else a field's minimap (bottom_minimap.c) */
    int field = lit && !show && port_minimap_sample(&now);
#ifndef __3DS__
    if (show) scripted_touch();
#endif
    if (!show || port_frame - last_touch >= 120) touch_x = 0;
    now.cursor_x = touch_x;
    now.cursor_y = touch_x ? touch_y : 0;
    int capture = 0;
#ifndef __3DS__
    capture = dump && !(port_frame % every);
#endif
    int changed = field ? !visible || last.variant != BOTTOM_MINIMAP || port_minimap_due(&now, &last)
                        : show != visible || (show && schedule(&now, &last, capture));
    if (naval) naval = 0, changed = 1; /* back from the naval battles' picture */
    show |= field;
    if (changed) {
        visible = show;
        if (show) {
            last = now;
            last.skipped = 0;
        }
    }
#ifdef __3DS__
    if (changed) port_3ds_bottom_submit(show ? &now : NULL);
    port_3ds_bottom_light(lit);
    port_time_pop();
#else
    if (changed) shown = show ? port_bottom_compose(&now) : port_bottom_picture;
    if (capture) dump_picture(shown);
#endif
}

#ifndef __3DS__
const uint8_t *port_bottom_shown(void) { return port_bottom_lit() ? shown : NULL; }
#endif

/* akFIO's 4 KiB history is the previous output, initially zero. Bound both
 * streams: a short read or a bad match must leave the parchment intact. */
static int unpack(const uint8_t *p, size_t size, uint8_t *out, unsigned length)
{
    const uint8_t *end = p + size;
    unsigned written = 0, flags = 0;
    if (size < 16 || memcmp(p, "AKLZ", 4) || be32(p + 12) != length) return 0;
    p += 16;
    while (written < length) {
        flags >>= 1;
        if (flags < 256) {
            if (p == end) return 0;
            flags = 0xFF00 | *p++;
        }
        if (p == end) return 0;
        if (flags & 1) out[written++] = *p++;
        else {
            if (end - p < 2) return 0;
            unsigned start = p[0] + ((p[1] & 0xF0) << 4), count = (p[1] & 15) + 3;
            unsigned back = ((written + 0xFEE - start - 1) & 4095) + 1;
            if (count > length - written) return 0;
            p += 2;
            while (count--) {
                out[written] = written >= back ? out[written - back] : 0;
                written++;
            }
        }
    }
    return 1;
}

/* Only the idle reader accesses this file on a threaded 3DS. Keep every
 * operand of its current step alive even if the map worker has to leave
 * during a stalled file service call. Never lend the reader a stack pointer. */
static struct {
    char path[512];
    FILE *file;
    long size;
    uint8_t data[16384];
    size_t bytes;
} asset;

static void open_asset(void)
{
    asset.file = fopen(asset.path, "rb");
    asset.size = 0;
    if (!asset.file) return;
    setvbuf(asset.file, NULL, _IONBF, 0);
    if (!fseek(asset.file, 0, SEEK_END)) {
        asset.size = ftell(asset.file);
        if (fseek(asset.file, 0, SEEK_SET)) asset.size = 0;
    }
}

static void read_chunk(void)
{
    asset.bytes = fread(asset.data, 1, asset.bytes, asset.file);
}

static void close_asset(void)
{
    fclose(asset.file);
    asset.file = NULL;
}

#ifndef __3DS__
static int port_dvd_idle_step(void (*step)(void))
{
    step();
    return 1;
}
#endif

static int read_asset(const char *name, uint8_t *out, unsigned length)
{
    const char *root = port_setting("SOAL_DISC", "build/disc-extract/files");
    int field = strcmp(name, "FontData.US") != 0;
    int ok = 0;
#ifdef __3DS__
    if (port_dvd_idle_busy()) return 0;
    if (asset.file && !port_dvd_idle_step(close_asset)) return 0; /* earlier timeout */
    if (field && !strncmp(root, "sdmc:/", 6)) {
        snprintf(asset.path, sizeof asset.path, "%s-split/field/%02u/%s", root, port_3ds_split_bucket(name), name);
        if (!port_dvd_idle_step(open_asset)) return 0;
    }
#endif
    if (!asset.file) {
        snprintf(asset.path, sizeof asset.path, field ? "%s/field/%s" : "%s/%s", root, name);
        if (!port_dvd_idle_step(open_asset)) return 0;
        if (!asset.file) {
            port_log("bottom map: cannot open %s", asset.path);
            return 0;
        }
    }
    if (asset.size > 0 && asset.size <= (long)length) {
        size_t size = asset.size, left = size;
        uint8_t *data = size == length ? out : malloc(size);
        while (data && left) {
            size_t chunk = left > sizeof asset.data ? sizeof asset.data : left;
            asset.bytes = chunk;
            if (!port_dvd_idle_step(read_chunk)) {
                if (data != out) free(data);
                return 0;
            }
            if (asset.bytes != chunk) break;
            memcpy(data + (size - left), asset.data, chunk);
            left -= chunk;
        }
        ok = !left && (data == out || unpack(data, size, out, length));
        if (data != out) free(data);
    }
    if (!ok) port_log("bottom map: cannot read %s (%ld bytes)", asset.path, asset.size);
    return port_dvd_idle_step(close_asset) && ok;
}

enum { MODEL_SIZE = 0x4AC20, ARCHIVE_SIZE = 0x9BB4, FONT_SIZE = 0x13020, ATLAS_SIZE = 0x100020 };
typedef struct {
    const uint32_t *texels;
    int width, height;
} Texture;

typedef struct {
    Texture texture;
    int x, y, w, h;
    float u, v, du, dv;
    uint32_t color;
} Quad;

typedef struct {
    int x, y, count;
    Quad *quad;
} Image;

/* The two pictures are native 320x240 BGR. To blend translucent edges
 * exactly, retain the four coverage samples only in tiles near a sprite.
 * A cache miss rebuilds one 32x32 tile from the disc layers. */
typedef struct { int left, top, right, bottom; } Rect;
typedef struct { uint32_t c[4]; } Pixel;
typedef struct {
    Pixel paper[32][32], ink[32][32];
    uint32_t marks[32];
    int x, y;
    unsigned age;
} Tile;

typedef struct {
    Image background, stone[2], map[116], compass[5];
    Quad quads[560];
    unsigned used;
    uint8_t areas[3][24][28], corners[12][14][4], font[48][288];
    uint32_t texels[0x74000], noise[68 * 68];
    uint32_t tinted[6144];
    uint8_t base[320 * 240 * 3], frame[320 * 240 * 3];
    Tile tiles[32], *near[8][10];
    unsigned clock;
    uint32_t old[8][10][32];
    uint16_t dirty[8], active[8], erase[8];
    Rect damage_box[8][10];
    BottomDamage damage;
} Chart;

static Chart *chart;

static BottomDamage minimap_damage;
static const BottomDamage *damage_now = &minimap_damage; /* of the last picture composed */

const BottomDamage *port_bottom_damage(void) { return damage_now; }

static void changed(int x, int top, int bottom)
{
    /* One bit per eight rows, independently for each physical column. */
    chart->damage.columns[x] |= ((1u << ((bottom + 7) / 8)) - 1) & ~((1u << (top / 8)) - 1);
}

/* Read the direct colour GCIX/GVRT records in model directory order. */
static int textures(const uint8_t *model, unsigned size, Texture *tex, unsigned count, unsigned wanted,
                    unsigned *used)
{
    unsigned dir = be32(model + 16);
    if (dir > size - 4 - 44 * count || be32(model + dir) != count) return 0;
    /* The HUD stores its textures out of order. Resolve the model's
     * texture list by name, as texLoadTexList does. */
    unsigned record = be32(model + 8);
    if (record > size - 48 || be32(model + record + 44) != count) return 0;
    unsigned list = be32(model + record + 40);
    if (list > size - 12 * count) return 0;
    unsigned pos = (dir + 4 + 44 * count + 31) & ~31u;
    for (unsigned i = 0; i < count; i++) {
        unsigned bytes = be32(model + dir + 44 * (i + 1));
        if (pos > size || bytes < 32 || bytes > size - pos) return 0;
        const uint8_t *p = model + pos;
        pos += bytes;
        unsigned slot;
        for (slot = 0; slot < count; slot++) {
            unsigned name = be32(model + list + 12 * slot);
            if (name > size - 8) return 0;
            if (!memcmp(model + name, model + dir + 4 + i * 44, 8)) break;
        }
        if (slot == count) return 0;
        if (!(wanted & (1u << slot))) continue;
        GfxTexture t = {.format = p[27], .width = be16(p + 28), .height = be16(p + 30)};
        if (memcmp(p, "GCIX", 4) || memcmp(p + 16, "GVRT", 4) ||
            (t.format != 5 && t.format != 14) || !t.width || !t.height ||
            t.width > 256 || t.height > 256 ||
            gfx_texture_bytes(t.width, t.height, t.format) > bytes - 32) return 0;
        t.pixels = chart->texels + *used;
        *used += t.width * t.height;
        if (*used > sizeof chart->texels / sizeof *chart->texels) return 0;
        gfx_decode_texture(&t, p + 32);
        tex[slot] = (Texture){t.pixels, t.width, t.height};
    }
    return 1;
}

/* The background samples only the noise beside the menu capture. Keep the
 * enclosing RGB5A3 tiles, starting at (712,376), instead of a 2 MiB atlas. */
static int noise(const uint8_t *p)
{
    if (memcmp(p, "GCIX", 4) || memcmp(p + 16, "GVRT", 4) || p[27] != 5 ||
        be16(p + 28) != 1024 || be16(p + 30) != 512) return 0;
    GfxTexture t = {.format = 5, .width = 68, .height = 4};
    for (int y = 0; y < 68; y += 4) {
        t.pixels = chart->noise + 68 * y;
        gfx_decode_texture(&t, p + 32 + ((376 + y) * 1024 + 712 * 4) * 2);
    }
    return 1;
}

/* FontData.US, ASCII group. Each 24x24 I4 glyph contains two letters. */
static int font(const uint8_t *data)
{
    if (memcmp(data, "AFNT", 4) || be32(data + 8) > FONT_SIZE - 8) return 0;
    const uint8_t *group = data + be32(data + 8);
    if (be32(group + 4) < 48 || be32(group) > FONT_SIZE - 8 * 48) return 0;
    for (int i = 0; i < 48; i++) {
        const uint8_t *record = data + be32(group) + 8 * i;
        unsigned at = be32(record + 4), size = be16(record + 2), n = 0;
        if (at > FONT_SIZE || size > FONT_SIZE - at) return 0;
        if (!be16(record)) {
            if (size != 288) return 0;
            memcpy(chart->font[i], data + at, size);
        } else {
            for (unsigned j = 0; j + 1 < size; j += 2) {
                unsigned count = data[at + j + 1];
                if (count > 288 - n) return 0;
                memset(chart->font[i] + n, data[at + j], count);
                n += count;
            }
            if (n != 288) return 0;
        }
    }
    return 1;
}

/* The background, chart, reveal mask and multiply pass use float UVs.
 * The tile path goes through makeTiles and spriteDrawTile (s16, then /255).
 * A negative extent flips the tile. */
static int quad(Quad *q, const uint8_t *part, const uint8_t *uv, Texture t, int tiled, int backdrop)
{
    float coord[4], xy[4];
    if (!t.texels) return 0;
    for (int i = 0; i < 4; i++) {
        float f = real32(uv + 4 + i * 4);
        xy[i] = real32(part + 4 + i * 4);
        if (!(f >= 0 && f <= 1 && fabsf(xy[i]) <= 1024)) return 0;
        if (tiled) f = f < 1 ? (int)(f * 256) / 255.0f : 1;
        if (backdrop) coord[i] = i & 1 ? f * 512 - 376 : f * 1024 - 712;
        else coord[i] = f * (i & 1 ? t.height : t.width);
    }
    q->texture = t;
    q->color = be32(part + 20);
    q->x = xy[0]; q->y = xy[1];
    q->w = (int)(xy[2] - xy[0]); q->h = (int)(xy[3] - xy[1]);
    if (!q->w || !q->h) return 0;
    q->u = coord[0]; q->v = coord[1];
    q->du = (coord[2] - coord[0]) / q->w;
    q->dv = (coord[3] - coord[1]) / q->h;
    return 1;
}

static int sprites(const uint8_t *archive, int entry, Image *images, unsigned count,
                   const Texture *tex, unsigned textures)
{
    unsigned start = be32(archive + 28 + entry * 32), size = be32(archive + 32 + entry * 32);
    unsigned table = 4 + count * 4;
    if (start > ARCHIVE_SIZE || size > ARCHIVE_SIZE - start || size < table + 28) return 0;
    const uint8_t *a = archive + start;
    if (be32(a) != count) return 0;
    for (unsigned i = 0; i < count; i++) {
        unsigned offset = be32(a + 4 + i * 4);
        if (offset > size - table - 28) return 0;
        const uint8_t *image = a + table + offset;
        unsigned q = be32(image + 4), n = be32(image + 8);
        float x = real32(image + 20), y = real32(image + 24);
        if (!(fabsf(x) <= 1024 && fabsf(y) <= 1024) || q > size || n > (size - q) / 52 ||
            chart->used + n > sizeof chart->quads / sizeof *chart->quads) return 0;
        images[i] = (Image){x, y, n, chart->quads + chart->used};
        int tiled = entry == 1 || (entry == 2 && i != 0 && i != 34 && !(i >= 3 && i <= 15) && i < 108);
        for (unsigned j = 0; j < n; j++, q += 52) {
            unsigned uv = be32(a + q);
            if (uv > (size - table - 20) / 20) return 0;
            const uint8_t *rect = a + table + uv * 20;
            unsigned index = be32(rect);
            if (index >= textures || !quad(&chart->quads[chart->used++], a + q, rect, tex[index],
                                          tiled, entry == 0)) return 0;
        }
    }
    return 1;
}

static unsigned scale(unsigned n) { return n + (n >> 7); }

static inline uint32_t modulate(uint32_t c, unsigned tint)
{
    unsigned r = ((c & 255) * scale(tint >> 16 & 255) + 128) >> 8;
    unsigned g = ((c >> 8 & 255) * scale(tint >> 8 & 255) + 128) >> 8;
    unsigned b = ((c >> 16 & 255) * scale(tint & 255) + 128) >> 8;
    return r | g << 8 | b << 16;
}

/* Tint the small animated sprites once. Only the alpha changes in flight. */
static void prepare_ink(Image *im, unsigned *used)
{
    if (im->count != 1) return;
    Quad *q = im->quad;
    Texture t = q->texture;
    int x = (int)q->u, y = (int)q->v;
    int w = (int)(q->u + q->w * q->du) + 1 - x;
    int h = (int)(q->v + q->h * q->dv) + 1 - y;
    if (w <= 0 || h <= 0 || *used + w*h > sizeof chart->tinted / sizeof *chart->tinted ||
        x+w > t.width || y+h > t.height) return;
    uint32_t *out = chart->tinted + *used;
    for (int j = 0; j < h; j++)
        for (int i = 0; i < w; i++) {
            uint32_t c = t.texels[(j+y)*t.width + i+x];
            out[j*w+i] = (c & 0xFF000000) | modulate(c, q->color);
        }
    *used += w*h;
    q->color |= 0xFFFFFF;
    q->texture = (Texture){out, w, h};
    q->u -= x;
    q->v -= y;
}

static int load_chart(unsigned variant, unsigned hud)
{
    char file[32];
    Texture map[20] = {0}, stone[7] = {0}, dial[6] = {0};
    unsigned used = 0;
    if (!chart) chart = calloc(1, sizeof *chart);
    if (!chart) return 0;
    chart->used = 0;
    Texture tile = {chart->noise, 68, 68};
    uint8_t *data = malloc(ATLAS_SIZE);
    /* The disc skips 13. Use the same chart and ship icon as 9. */
    snprintf(file, sizeof file, "sekai2%02u.mld", variant == 13 ? 9 : variant);
    int ok = data && read_asset("ts000110.gvr", data, ATLAS_SIZE) && noise(data) &&
             read_asset(file, data, MODEL_SIZE) && textures(data, MODEL_SIZE, map, 20, 0xFFFFF, &used) &&
             read_asset("sprite00.mld", data, 0x4A420) && textures(data, 0x4A420, stone, 7, 5, &used) &&
             read_asset("hrs_wmap.mll", data, ARCHIVE_SIZE) &&
             sprites(data, 0, &chart->background, 1, &tile, 1) &&
             sprites(data, 1, chart->stone, 2, stone, 7) && sprites(data, 2, chart->map, 116, map, 20) &&
             /* the disc's own case: the data title's RomFS compares names with it (the SD card's FAT does not) */
             read_asset("wmaparea.BIN", &chart->areas[0][0][0], sizeof chart->areas) &&
             read_asset("FontData.US", data, FONT_SIZE) && font(data);
    if (ok && hud < 4) {
        unsigned size = hud == 1 ? 0x105A0 : 0x8520;
        snprintf(file, sizeof file, "sora0%u.mld", hud == 3 ? 2 : hud);
        ok = read_asset(file, data, size) && textures(data, size, dial, hud == 1 ? 6 : 5, 14, &used);
        for (int i = 0; ok && i < 5; i++) {
            unsigned index = be32(compass_uv[i]);
            Quad *q = &chart->quads[chart->used++];
            ok = index < 6 && quad(q, compass_quad[i], compass_uv[i], dial[index], 1, 0);
            chart->compass[i] = (Image){0, 0, 1, q};
        }
    }
    free(data);
    if (ok) {
        unsigned n = 0;
        prepare_ink(chart->map + 37, &n);
        prepare_ink(chart->map + 52, &n);
        if (hud < 4) prepare_ink(chart->compass + 2, &n);
    }
    return ok;
}

static int revealed(const BottomMap *s, int x, int y)
{
    if ((unsigned)x >= 14 || (unsigned)y >= 12) return 0;
    int bit = 167 - (14 * y + x);
    return (s->cells[bit / 32] >> (bit % 32)) & 1;
}

/* worldMapBuildRevealQuadrants, looking outwards from a hidden cell.
 * Express each corner in its own axes. A revealed diagonal contributes
 * both edges only when neither adjoining cell is revealed. */
static void quadrants(const BottomMap *s, int x, int y, uint8_t out[4])
{
    int flags[4];
    for (int i = 0; i < 4; i++) {
        int u = x + (i & 1 ? 1 : -1), v = y + (i & 2 ? 1 : -1);
        int h = revealed(s, u, y), vertical = revealed(s, x, v), d = revealed(s, u, v);
        flags[i] = h * 2 + vertical;
        if (!flags[i] && d) flags[i] = 3;
    }
    for (int i = 0; i < 4; i++) {
        int a = flags[i ^ 1], b = flags[i ^ 2], kind;
        if (flags[i] == 0) kind = 1;
        else if (flags[i] == 1) kind = 3;
        else if (flags[i] == 2) kind = 4;
        else if ((a & 1) && (b & 2) && (a == 1 || b == 2 || flags[i ^ 3] == 3)) kind = 2;
        else if (a == 1) kind = 3;
        else if (b == 2) kind = 4;
        else kind = 5;
        out[i] = masks[i * 5 + kind];
    }
}

static int min_i(int a, int b) { return a < b ? a : b; }
static int max_i(int a, int b) { return a > b ? a : b; }

static Rect clip(int l, int t, int r, int b)
{
    return (Rect){max_i(0, l & ~1), max_i(0, t & ~1), min_i(640, (r + 1) & ~1), min_i(480, (b + 1) & ~1)};
}

/* GX's 8-bit texture modulation and source-alpha blending. The tooltip uses the same blend. */
static uint32_t over(uint32_t d, uint32_t c, unsigned a)
{
    unsigned f = scale(a), g = 256 - f;
    return ((((c & 0xFF00FF) * f + (d & 0xFF00FF) * g) >> 8) & 0xFF00FF) |
           ((((c & 0xFF00) * f + (d & 0xFF00) * g) >> 8) & 0xFF00);
}

/* A static draw targets a single tile. Animated draws visit only covered
 * half-size pixels, initializing each from the underlay just once. */
static Tile *background;
static Tile *detail(int x, int y);

static uint32_t *sample_at(int x, int y)
{
    unsigned i = (x >> 1) & 31, j = (y >> 1) & 31;
    unsigned sub = (y & 1) * 2 + (x & 1);
    if (background) return &background->paper[j][i].c[sub];
    Tile *t = chart->near[y >> 6][x >> 6];
    if (!t) t = detail(x >> 6, y >> 6);
    if (!(t->marks[j] & (1u << i))) {
        t->marks[j] |= 1u << i;
        t->ink[j][i] = t->paper[j][i];
        chart->active[y >> 6] |= 1u << (x >> 6);
    }
    return &t->ink[j][i].c[sub];
}

/* Shade a scanline a tile at a time. Keep its coverage mask in a
 * register. A run of four source samples needs one underlay fetch. */
static void shade(int x, int end, int y, const uint32_t *src, unsigned tint)
{
    const unsigned alpha = scale(tint >> 24);
    if (background) {
        /* A fixed tile needs neither coverage tracking nor an ink copy. */
        Pixel *row = background->paper[(y >> 1) & 31];
        for (; x < end; x++) {
            uint32_t c = *src++;
            unsigned a = ((c >> 24) * alpha + 128) >> 8;
            if (!a) continue;
            if ((tint & 0xFFFFFF) != 0xFFFFFF) c = modulate(c, tint);
            uint32_t *p = &row[(x >> 1) & 31].c[(y&1)*2 + (x&1)];
            *p = a == 255 ? c : over(*p, c, a);
        }
        return;
    }
    while (x < end && !(*src >> 24)) x++, src++;
    while (x < end && !(src[end-x-1] >> 24)) end--;
    while (x < end) {
        int i = x >> 6, j = y >> 6, row = (y >> 1) & 31;
        int stop = min_i(end, (i+1)*64);
        Tile *t = chart->near[j][i];
        if (!t) t = detail(i, j);
        Pixel *paper = t->paper[row], *dst = t->ink[row];
        unsigned mask = t->marks[row];
        for (; x < stop; x++) {
            uint32_t c = *src++;
            unsigned a = ((c >> 24) * alpha + 128) >> 8;
            if (!a) continue;
            int k = (x >> 1) & 31;
            if (!(mask & (1u << k))) {
                mask |= 1u << k;
                dst[k] = paper[k];
            }
            if ((tint & 0xFFFFFF) != 0xFFFFFF) c = modulate(c, tint);
            uint32_t *p = &dst[k].c[(y & 1)*2 + (x & 1)];
            *p = a == 255 ? c : over(*p, c, a);
        }
        if (mask) {
            t->marks[row] = mask;
            chart->active[j] |= 1u << i;
        }
    }
}

static int wrap(int i, int n) { return i >= n ? 0 : i < 0 ? n - 1 : i; }

/* Match the 1/16-pixel vertex grid used by the rasterizer. Invert the two
 * edge vectors once, then sample the tile at pixel centres. */
static void rotated(Rect box, const Quad *q, int x, float y, unsigned angle, unsigned tint, int glow)
{
    const Texture *t = &q->texture;
    float a = angle * (6.28318530718f / 65536), sn = sinf(a), cs = cosf(a);
    int px = q->w / 2, py = glow ? q->h : q->h / 2;
    float vx[4], vy[4];
    float l = 640, r = 0, top = 480, b = 0;
    for (int i = 0; i < 4; i++) {
        int dx = (i & 1 ? q->w : 0) - px, dy = (i & 2 ? q->h : 0) - py;
        vx[i] = roundf((x + px + dx * cs - dy * sn) * 16) / 16;
        vy[i] = roundf((y + py + dy * cs + dx * sn) * 16) / 16;
        if (vx[i] < l) l = vx[i];
        if (vx[i] > r) r = vx[i];
        if (vy[i] < top) top = vy[i];
        if (vy[i] > b) b = vy[i];
    }
    float ux = vx[1] - vx[0], uy = vy[1] - vy[0], wx = vx[2] - vx[0], wy = vy[2] - vy[0];
    float det = ux * wy - uy * wx;
    if (det <= 0) return;
    float du = q->du * q->w / det, dv = q->dv * q->h / det;
    /* Vertices are in sixteenths. The two cross products are exact
     * multiples of 1/256. Step them with integers across the scanline.
     * All rotating tiles have positive UV steps smaller than one per
     * unit of cross product. Use the float path at texel boundaries. */
    int left = max_i(box.left, (int)l), right = min_i(box.right, (int)r + 1);
    int dh = (int)(wy * 256), dvx = (int)(-uy * 256);
    unsigned limit = (unsigned)(det * 256);
    uint32_t line[640];
    uint32_t u0 = q->u * 65536, v0 = q->v * 65536;
    uint32_t su = du * 4294967296.0f, sv = dv * 4294967296.0f;
    for (int j = max_i(box.top, (int)top); j < min_i(box.bottom, (int)b + 1); j++) {
        float dy = j + 0.5f - vy[0], dx = left + 0.5f - vx[0];
        int h = (int)((dx * wy - dy * wx) * 256), v = (int)((dy * ux - dx * uy) * 256);
        int first = right, end = left;
        for (int k = left; k < right; k++, h += dh, v += dvx) {
            if ((unsigned)h >= limit || (unsigned)v >= limit) {
                if (first < end) break;
                continue;
            }
            unsigned fu = u0 + ((uint64_t)(unsigned)h * su >> 24);
            unsigned fv = v0 + ((uint64_t)(unsigned)v * sv >> 24);
            int u = fu >> 16, row = fv >> 16;
            if ((uint16_t)(fu + 4) < 8) u = (int)(q->u + h * (du / 256));
            if ((uint16_t)(fv + 4) < 8) row = (int)(q->v + v * (dv / 256));
            uint32_t c = t->texels[wrap(row, t->height) * t->width + wrap(u, t->width)];
            if (k < first) first = k;
            end = k+1;
            line[k] = c;
        }
        if (first < end) shade(first, end, j, line+first, tint);
    }
}

static void draw(Rect box, const Image *image, int x, float y, float alpha, unsigned angle)
{
    for (int i = 0; i < image->count; i++) {
        const Quad *q = image->quad + i;
        const Texture *t = &q->texture;
        int x0 = x + q->x, x1 = x0 + q->w;
        float y0 = y + q->y, y1 = y0 + q->h;
        unsigned tint = (q->color & 0xFFFFFF) | ((unsigned)((q->color >> 24) * alpha) << 24);
        if (angle && angle != 65535) {
            if (x0 + q->w + q->h >= box.left && x0 - q->h < box.right &&
                y0 + q->h + q->w >= box.top && y0 - q->w < box.bottom)
                rotated(box, q, x0, y0, angle, tint, image == &chart->map[52]);
            continue;
        }
        int l = max_i(box.left, min_i(x0, x1)), r = min_i(box.right, max_i(x0, x1));
        int top = max_i(box.top, (int)ceilf((y0 < y1 ? y0 : y1) - 0.5f));
        int end = min_i(box.bottom, (int)ceilf((y1 > y0 ? y1 : y0) - 0.5f));
        if (l >= r || top >= end) continue;
        uint16_t columns[640];
        uint32_t line[640];
        for (int k = l; k < r; k++)
            columns[k] = wrap((int)(q->u + (k + 0.5f - x0) * q->du), t->width);
        for (int j = top; j < end; j++) {
            int row = wrap((int)(q->v + (j + 0.5f - y0) * q->dv), t->height);
            const uint32_t *src = t->texels + row * t->width;
            if (q->du == 1 && columns[l] + r-l <= t->width)
                shade(l, r, j, src+columns[l], tint);
            else {
                for (int k = l; k < r; k++) line[k] = src[columns[k]];
                shade(l, r, j, line+l, tint);
            }
        }
    }
}

static void fixed(Rect box, const Image *image, float alpha)
{
    draw(box, image, image->x, image->y, alpha, 0);
}

static inline void resolve(uint8_t *out, const Pixel *p)
{
    const uint32_t rb = 0xFF00FF, g = 0xFF00;
    uint32_t pair = (p->c[0] & rb) + (p->c[1] & rb) + (p->c[2] & rb) + (p->c[3] & rb) + 0x20002;
    uint32_t green = (p->c[0] & g) + (p->c[1] & g) + (p->c[2] & g) + (p->c[3] & g) + 0x200;
    out[0] = pair >> 18;
    out[1] = green >> 10;
    out[2] = pair >> 2;
}

static int address(int x, int y) { return (x * 240 + 239 - y) * 3; }

typedef struct {
    int x, y, cx, cy, edge, arrow_x, arrow_y, area, previous, offset;
    int hover, tag, tag_x, tag_y, tag_w, text_x, tag_right;
    unsigned tick, area_start;
    float fade, opacity;
} View;

static int pin(const BottomMap *s, int i, int *x, int *y)
{
    if (!(s->places & (1u << i))) return 0;
    const uint8_t *p = offsets[s->mode][i];
    *x = 36 + (int)real32(p);
    *y = 52 + (int)real32(p + 4);
    return *x >= 36 && *y >= 52;
}

static View project(const BottomMap *s, const View *last, int reset)
{
    static const int scale[3] = {18,28,37}, ox[3] = {228,292,260}, oy[3] = {372,308,308};
    View v = {0};
    int mode = s->mode;
    float z = s->z;
    if (mode == 2 && z < -4800 && z > -7200) z = 7200 + (7200 + z);
    v.x = (ox[mode] - (s->x / scale[mode] - 16)) - 8;
    v.y = (oy[mode] - (z / scale[mode] - 16)) - 16;
    if (mode == 2) {
        v.x = min_i(484, max_i(36, v.x));
        v.y = min_i(436, max_i(52, v.y));
    }
    v.edge = (v.x < 36 ? 1 : v.x > 484 ? 2 : 0) | (v.y < 52 ? 4 : v.y > 436 ? 8 : 0);
    v.arrow_x = v.x < 36 ? 28 : v.x > 484 ? 476 : v.x;
    v.arrow_y = v.y < 52 ? 44 : v.y > 436 ? 428 : v.y;
    v.cx = s->cursor_x ? s->cursor_x : v.edge ? 272 : v.x;
    v.cy = s->cursor_x ? s->cursor_y : v.edge ? 228 : v.y;
    v.offset = later_hud(s->variant) ? 8 : 0;
    int col = min_i(27, (v.cx - 36) / 16), row = (v.cy - 53) / 16;
    v.area = revealed(s, col / 2, row / 2) ? chart->areas[mode][row][col] : 12;
    if (s->variant < 14 && v.area == 7) v.area = 0;
    if (s->variant >= 14 && v.area == 11) v.area = 7;
    v.tick = s->tick;
    if (!reset) {
        v.previous = v.area != last->area ? last->area : last->previous;
        v.area_start = v.area != last->area ? v.tick : last->area_start;
        if (v.tick - v.area_start < 10) v.fade = 1 - (v.tick - v.area_start) * 0.1f;
    }
    v.hover = -1;
    for (int i = 0; i < 29; i++) {
        int x, y;
        if (pin(s, i, &x, &y) && abs(x - v.cx) < 16 && abs(y - 8 - v.cy) < 16) {
            v.hover = i;
            break;
        }
    }
    float step = (v.tick - last->tick) / 6.0f;
    v.opacity = reset ? 0 : v.hover < 0 ? fmaxf(0, last->opacity - step) : fminf(1, last->opacity + step);
    v.tag = v.hover >= 0 ? v.hover : v.opacity > 0 ? last->tag : -1;
    if (v.tag >= 0) {
        int n = label_width[v.tag], x, y;
        if (pin(s, v.tag, &x, &y)) {
            v.tag_w = 128 + max_i(0, n - 5) * 24;
            v.tag_x = x > 256 ? x - 48 - v.tag_w : x + 48;
            v.tag_y = y > 128 ? y - 60 : y + 32;
            v.text_x = v.tag_x + max_i(0, 5 - n) * 12 + 2;
            /* Some labels extend a few pixels beyond the white backing. */
            int length = 0;
            while (length < (int)sizeof labels[0] && labels[v.tag][length]) length++;
            v.tag_right = max_i(v.tag_x + v.tag_w, v.text_x + length * 12);
        } else v.tag = -1;
    }
    return v;
}

static void tooltip(Rect box, const View *v)
{
    unsigned a = 255 * 0.7f * v->opacity;
    int x = v->tag_x, y = v->tag_y;
    for (int j = max_i(y, box.top); j < min_i(y + 28, box.bottom); j++)
        for (int k = max_i(x, box.left); k < min_i(x + v->tag_w, box.right); k++)
        {
            uint32_t *dst = sample_at(k, j);
            *dst = over(*dst, 0xFFFFFF, a);
        }
    x = v->text_x;
    y += 2;
    for (unsigned i = 0; i < sizeof labels[0] && labels[v->tag][i]; i++, x += 12) {
        unsigned code = labels[v->tag][i] - 32;
        if (!code || code >= 96) continue;
        const uint8_t *glyph = chart->font[code >> 1];
        for (int j = max_i(y, box.top); j < min_i(y + 24, box.bottom); j++)
            for (int k = max_i(x, box.left); k < min_i(x + 12, box.right); k++) {
                int u = k - x + (code & 1) * 12, row = j - y;
                int at = (row / 8 * 3 + u / 8) * 32 + (row % 8) * 4 + (u % 8) / 2;
                unsigned ink = (glyph[at] >> (u & 1 ? 0 : 4) & 15) * 17;
                uint32_t *dst = sample_at(k, j);
                *dst = over(*dst, 0x000810, ink * v->opacity);
            }
    }
}

static void needle(Rect box, const BottomMap *s, int d)
{
    unsigned angle = (65535 - (int32_t)s->heading % 65535) & 65535;
    draw(box, chart->compass + 2, 548+d, 346+d, 1, angle);
    draw(box, chart->compass + 3, 543+d, 340+d, 1, angle);
    draw(box, chart->compass + 4, 547+d, 379+d, 1, 0);
}

/* Replay worldMapDraw in a clipped region when a static layer changes.
 * The 16x16 mask quadrants start one pixel below the 448x384 chart. */
static void scene(Rect box, const BottomMap *s, const View *v)
{
    Image *m = chart->map;
    for (int j = box.top / 64 * 64; j < box.bottom; j += 64)
        for (int i = box.left / 64 * 64; i < box.right; i += 64)
            draw(box, &chart->background, i, j, 1, 0);
    fixed(box, m, 1);
    for (int row = 0; row < 12; row++)
        for (int col = 0; col < 14; col++) {
            int x = 36 + col * 32, y = 53 + row * 32;
            if (x >= box.right || y >= box.bottom || x + 32 <= box.left || y + 32 <= box.top) continue;
            for (int k = 0; k < 4; k++) {
                int id = chart->corners[row][col][k];
                if (id) draw(box, m + id, x + (k & 1) * 16, y + (k >> 1) * 16, 1, 0);
            }
        }
    fixed(box, chart->stone, 1);
    fixed(box, m + 1, 1);
    fixed(box, m + 2, 1);
    fixed(box, m + 16, 1);
    fixed(box, m + 17, 1);
    if (v->area < 16) {
        fixed(box, m + badges[v->area], 1);
        if (v->fade && v->previous < 16) fixed(box, m + badges[v->previous], v->fade);
        if (v->area != 15) fixed(box, m + names[v->area], 1);
    }
    /* Overlay 34 has zero vertex alpha. GX rejects it before blending. */
    fixed(box, chart->stone + 1, 1);
    for (int i = 0; i < 29; i++) {
        int x, y;
        if (!pin(s, i, &x, &y)) continue;
        const uint8_t *p = positions[s->mode][i];
        draw(box, m + 68 + i, real32(p), real32(p + 4), 1, 0);
    }
    for (int i = 0; i < 29; i++) {
        int x, y;
        if (pin(s, i, &x, &y)) draw(box, m + 39, x, y - 16, 1, 0);
    }
    for (unsigned i = 0; i < s->altitude; i++) fixed(box, m + 42 + i, 1);
    if (v->edge) {
        static const unsigned angles[11] = {0,2,6,0,4,3,5,0,0,1,7};
        draw(box, m + 67, 513, 287, 1, 0);
        fixed(box, m + 40, 1);
        draw(box, m + 35, v->arrow_x, v->arrow_y, 1, 8192 * angles[v->edge]);
    }
    if (s->hud < 4 && box.right > 490 && box.bottom > 324) {
        int d = v->offset;
        draw(box, chart->compass, 500+d, 332+d, 1, 0);
        draw(box, chart->compass + 1, 492+d, 324+d, 1, 0);
    }
    if (v->tag >= 0) tooltip(box, v);
}

/* The game's ping-pong tweens hold each endpoint for an extra step. */
static unsigned tween(unsigned tick, unsigned frames)
{
    unsigned n = tick % (2 * frames + 2);
    return n <= frames ? n : 2 * frames + 1 - n;
}

static void pointer(Rect box, const BottomMap *s, const View *v)
{
    int x, y;
    if (v->tag < 0 || !pin(s, v->tag, &x, &y)) return;
    int end = x > 256 ? x - 48 : x + 48;
    x += 4;
    unsigned alpha = 255 * 0.7f * v->opacity;
    for (int i = max_i(box.left, min_i(x, end)); i < min_i(box.right, max_i(x, end)); i++) {
        float t = (i + 0.5f - x) / (end - x);
        float top = y + t * (v->tag_y - y);
        int l = max_i(box.top, (int)ceilf(top - 0.5f));
        int r = min_i(box.bottom, (int)ceilf(top + 28 * t - 0.5f));
        for (int j = l; j < r; j++) {
            uint32_t *dst = sample_at(i, j);
            *dst = over(*dst, 0xFFFFFF, alpha);
        }
    }
}

static void marker(const BottomMap *s, const View *v, Rect box)
{
    int x = v->x, y = v->y;
    Image *m = chart->map;
    if (!v->edge) {
        unsigned angle = 65535 - s->heading % 65535;
        float phase = tween(v->tick, 30) / 30.0f;
        float bob = y - 18 + 4 * phase;
        draw(box, m + 52, x-28, bob-32, 1 - phase * 0.25f, angle);
        draw(box, m + 67, x-16, bob, 1, 0);
    }
    x = v->cx;
    y = v->cy;
    pointer(box, s, v);
    draw(box, m + 38, x-35, y-29, 1, 0);
    draw(box, m + 37, x-20, y-20, 1 - tween(v->tick, 45) / 90.0f, 0);
}

/* The reduced background survives evictions. Keep coverage only around the
 * moving sprites. At most 3x3 tiles each for the ship and needle and 2x2
 * each for the lens and pointer can be in use at once. */
static const BottomMap *flight;
static View view;

static Tile *detail(int x, int y)
{
    Tile *t = chart->near[y][x];
    Rect box = t ? chart->damage_box[y][x] : clip(x*64, y*64, x*64+64, y*64+64);
    if (!t) {
        for (int i = 0; i < 32; i++) {
            Tile *p = chart->tiles + i;
            if (chart->active[p->y] & (1u << p->x)) continue;
            if (!t || p->age < t->age) t = p;
        }
        if (t->age) chart->near[t->y][t->x] = NULL;
        chart->near[y][x] = t;
        t->x = x;
        t->y = y;
    }
    t->age = ++chart->clock;
    background = t;
    scene(box, flight, &view);
    background = NULL;
    return t;
}

static void invalidate(Rect box)
{
    if (box.left >= box.right || box.top >= box.bottom) return;
    unsigned bits = ((1u << ((box.right + 63) / 64)) - 1) & ~((1u << (box.left / 64)) - 1);
    for (int y = box.top / 64; y * 64 < box.bottom; y++) {
        for (int x = box.left / 64; x * 64 < box.right; x++) {
            Rect r = {max_i(box.left, x*64), max_i(box.top, y*64),
                      min_i(box.right, x*64+64), min_i(box.bottom, y*64+64)};
            Rect *d = &chart->damage_box[y][x];
            if (chart->dirty[y] & (1u << x)) {
                r.left = min_i(r.left, d->left);
                r.top = min_i(r.top, d->top);
                r.right = max_i(r.right, d->right);
                r.bottom = max_i(r.bottom, d->bottom);
            }
            *d = r;
        }
        chart->dirty[y] |= bits;
    }
}

static void invalidate_pin(const BottomMap *s, int i)
{
    int x, y;
    if (!pin(s, i, &x, &y)) return;
    invalidate(clip(x, y-16, x+16, y));
    const uint8_t *p = positions[s->mode][i];
    x = real32(p);
    y = real32(p+4);
    Image *image = chart->map + 68 + i;
    for (int k = 0; k < image->count; k++) {
        Quad *q = image->quad + k;
        invalidate(clip(x+q->x, y+q->y, x+q->x+q->w, y+q->y+q->h));
    }
}

static void update_paper(const BottomMap *s, const BottomMap *last, const View *old, int reload)
{
    const View *v = &view;
    if (reload) invalidate(clip(0,0,640,480));
    if (reload || memcmp(last->cells, s->cells, sizeof s->cells)) {
        for (int j = 0; j < 12; j++)
            for (int i = 0; i < 14; i++) {
                uint8_t ids[4] = {0};
                if (!revealed(s, i, j)) quadrants(s, i, j, ids);
                if (!memcmp(ids, chart->corners[j][i], 4)) continue;
                memcpy(chart->corners[j][i], ids, 4);
                invalidate(clip(36+i*32,53+j*32,68+i*32,85+j*32));
            }
    }
    unsigned pins = s->mode != last->mode ? s->places | last->places : s->places ^ last->places;
    for (; pins; pins &= pins - 1) {
        int i = __builtin_ctz(pins);
        invalidate_pin(last, i);
        invalidate_pin(s, i);
    }
    if (v->edge != old->edge || v->arrow_x != old->arrow_x || v->arrow_y != old->arrow_y) {
        if (v->edge) invalidate(clip(v->arrow_x-4,v->arrow_y-4,v->arrow_x+20,v->arrow_y+20));
        if (old->edge) invalidate(clip(old->arrow_x-4,old->arrow_y-4,old->arrow_x+20,old->arrow_y+20));
        if ((v->edge == 0) != (old->edge == 0)) invalidate(clip(496,280,545,319));
    }
    if (v->area != old->area) invalidate(clip(490,150,620,260));
    else if (v->fade != old->fade || (v->fade && v->previous != old->previous))
        invalidate(clip(523,158,587,222));
    if (s->altitude != last->altitude) invalidate(clip(550,275,608,328));
    if (v->tag != old->tag || v->opacity != old->opacity || s->mode != last->mode) {
        if (old->tag >= 0) invalidate(clip(old->tag_x,old->tag_y,old->tag_right,old->tag_y+28));
        if (v->tag >= 0) invalidate(clip(v->tag_x,v->tag_y,v->tag_right,v->tag_y+28));
    }
    for (int j = 0; j < 8; j++) {
        for (unsigned bits = chart->dirty[j]; bits; bits &= bits - 1) {
            int i = __builtin_ctz(bits);
            Tile *t = detail(i, j);
            Rect box = chart->damage_box[j][i];
            for (int col = box.left/2; col < box.right/2; col++) {
                for (int row = box.top/2; row < box.bottom/2; row++) {
                    int a = address(col, row);
                    resolve(chart->base+a, &t->paper[row&31][col&31]);
                    memcpy(chart->frame+a, chart->base+a, 3);
                }
                changed(col, box.top/2, box.bottom/2);
            }
        }
    }
}

/* Resolve the union of the previous and current coverage. An uncovered
 * pixel is just three bytes from the reduced background, even after a warp. */
static void finish_ink(int dial)
{
    for (int j = 0; j < 8; j++) {
        unsigned keep = !dial && j >= 5 ? 0x380 : 0;
        unsigned bits = chart->active[j] | (chart->erase[j] & ~keep);
        for (; bits; bits &= bits-1) {
            int i = __builtin_ctz(bits);
            Tile *t = chart->near[j][i];
            if (t) t->age = ++chart->clock;
            for (int y = 0; y < 32; y++) {
                unsigned mask = t ? t->marks[y] : 0;
                unsigned todo = mask | chart->old[j][i][y];
                if (!todo) continue;
                chart->old[j][i][y] = mask;
                if (t) t->marks[y] = 0;
                for (; todo; todo &= todo-1) {
                    int x = __builtin_ctz(todo);
                    int col = i*32+x, row = j*32+y, a = address(col, row);
                    if (mask & (1u << x)) resolve(chart->frame+a, &t->ink[y][x]);
                    else memcpy(chart->frame+a, chart->base+a, 3);
                    changed(col, row, row+1);
                }
            }
        }
        chart->erase[j] = chart->active[j] | (chart->erase[j] & keep);
        chart->active[j] = chart->dirty[j] = 0;
    }
}

static int near_dial(const View *v)
{
    return (v->cx >= 380 && v->cy >= 240) || (v->x >= 380 && v->y >= 240) ||
           (v->tag >= 0 && v->tag_right >= 380 && v->tag_y >= 200);
}

const uint8_t *port_bottom_compose(const BottomMap *s)
{
    if (s->variant == BOTTOM_MINIMAP) {
        damage_now = &minimap_damage;
        return port_minimap_compose(s, &minimap_damage);
    }
    static BottomMap last;
    static View previous;
    static int ready, failures;
    static unsigned failed_at;
    enum { TRIES = 5, RETRY_TICKS = 150 }; /* a tick is two retraces: 5 seconds */
    int changed = !chart || last.variant != s->variant || last.hud != s->hud;
    if (changed) failures = 0;
    /* A chart that could not be loaded (a read held up past its time while the game loads, say) is tried again
     * a while later, a few times, instead of leaving the parchment for the rest of the flight. */
    int reload = changed || (!ready && failures < TRIES && s->tick - failed_at >= RETRY_TICKS);
    if (reload) {
        ready = load_chart(s->variant, s->hud);
#ifdef __3DS__
        if (port_3ds_bottom_stopping()) return port_bottom_picture;
#endif
        if (!ready) {
            failures++;
            failed_at = s->tick;
            port_log("bottom map: cannot load chart %u (try %d of %d)", s->variant, failures, TRIES);
        }
    }
    if (!ready) {
        last = *s;
        return port_bottom_picture;
    }
    flight = s;
    int reset = reload || last.mode != s->mode || s->tick - last.tick > 10;
    View step = previous;
    if (!reset && s->skipped) {
        BottomMap pos = *s;
        for (unsigned i = 0; i < s->skipped; i++) {
            const BottomStep *p = &s->path[i];
            pos.tick = p->tick;
            pos.x = p->x;
            pos.z = p->z;
            pos.cursor_x = p->cursor_x;
            pos.cursor_y = p->cursor_y;
            step = project(&pos, &step, 0);
        }
    }
    view = project(s, &step, reset);
    memset(&chart->damage, 0, sizeof chart->damage);
    damage_now = &chart->damage;
    update_paper(s, &last, &previous, reload);
    int dial = reload || s->heading != last.heading || near_dial(&view) || near_dial(&previous) ||
               ((chart->dirty[5] | chart->dirty[6] | chart->dirty[7]) & 0x380);
    Rect screen = {0,0,640,480};
    if (dial && s->hud < 4) needle(screen, s, view.offset);
    marker(s, &view, screen);
    finish_ink(dial);
    last = *s;
    previous = view;
    return chart->frame;
}
