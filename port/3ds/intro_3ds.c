/* The "3D" of the opening's title (SOAL_INTRO_3DS, default 1). After the narration the opening's title comes in: its
 * letters fly together, it turns into a white glow with rays of light behind it, and settles into its colours. A
 * quarter of a second after that, the port's "3D" (port/3ds/textures/title-3d.png, the letters the title screen shows
 * under the logo) comes in the same way, with a punch: the screen flashes white, the letters appear as a white glow
 * grown large with cyan rays of light behind them, shrink into place under the ribbon's tail and settle into their own
 * colours; in stereo they come out of the screen and settle as far out as the logo stands. They fade with the title, over the
 * flag that comes up behind it. A sound of their own comes with them (port_intro_sound_add, below): the opening has
 * none for its title apart from its music, which carries it.
 *
 * The opening's title is known by its texture (512x512 RGB5A3, its bytes' sum C0DF7C8D: gfx_pica.c find_units); the
 * time is the game's, in retraces from the first frame drawn with it (the glow's start). Everything here the CPU draws
 * into the top screen's buffers after the frame's display transfers and before the frame is shown (gfx_pica.c
 * queue_finished, as the frames a second of screens_3ds.c), in BGR8, column by column from the left, each column from
 * the bottom up. Positions are the console's pixels (640x480); its picture is the top screen's columns 40 to 360. */
#ifndef INTRO_TEST
#include <3ds.h>
#include "port_host.h"
#endif

#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define COLUMN 240
#define SCREEN 400
#define TOP_BYTES (SCREEN * COLUMN * 3 * across)

/* The buffer's columns to a pixel of the screen: 2 in the top screen's 800-pixel mode (gfx_pica.c), whose columns are
 * half as wide; each is drawn at its own place. */
static int across = 1;

extern const uint8_t port_intro_letters[]; /* build_arm.py: title-3d.png, RGBA8 rows from the top, alpha not mixed in */
extern const int port_intro_letters_width, port_intro_letters_height;

/* Where and when, in the console's pixels and in retraces from the title's glow. */
#define CENTRE_X 548.5f /* under the ribbon's tail, beside the trademark: list.txt's layer's middle */
#define CENTRE_Y 334.0f
#define SIZE 1.0f        /* the letters' size: the console's pixels to a texel of the picture */
#define LEAVE 290        /* the title fades over the flag (x86 frames: about 2542 to 2566 of the opening, its glow at 2250) */
#define LEAVING 26

#define PAD 8            /* the glow's margin round the letters, in texels of the half picture */
#define SHIFT_MOST 24    /* the rays' map reaches this far past the screen's sides (stereo) */

typedef struct Picture {
    int width, height;
    uint8_t *rgba; /* colour mixed with alpha */
} Picture;

static Picture full, half_size; /* the letters as they are, and halved (each texel the mean of four) */
static uint8_t *glow;           /* the half picture's alpha blurred, PAD round it: (w + 2 PAD) x (h + 2 PAD) */
static int glow_width, glow_height;
static uint8_t ray[256];        /* the rays by angle (256 to a turn) */
static uint8_t *ray_angle, *ray_reach; /* by pixel of the map, (SCREEN + 2 SHIFT_MOST) x COLUMN */
/* Made a part a frame from the title's first frame on (about 30 ms of work in all, which in one piece took the sound out
 * for as long): 0 nothing yet, 1 to MAP_PARTS the pictures and that many parts of the map, then ready. */
#define MAP_PARTS 8
#define MAP_WIDTH (SCREEN + 2 * SHIFT_MOST)
static int made_parts = -1, ready;

int port_intro_at = 110; /* retraces from the title's glow to the letters' coming (SOAL_INTRO_3DS_AT) */

/* The pictures, the glow, the rays and room for the map; 0 when there is no memory. */
static int make_pictures(void)
{
    int x, y, k, w = port_intro_letters_width, h = port_intro_letters_height, pass;
    uint8_t *blurred;

    full.width = w, full.height = h;
    full.rgba = malloc((size_t)w * h * 4);
    half_size.width = (w + 1) / 2, half_size.height = (h + 1) / 2;
    half_size.rgba = calloc((size_t)half_size.width * half_size.height, 4);
    glow_width = half_size.width + 2 * PAD, glow_height = half_size.height + 2 * PAD;
    glow = calloc((size_t)glow_width * glow_height, 1);
    blurred = calloc((size_t)glow_width * glow_height, 1);
    if (!full.rgba || !half_size.rgba || !glow || !blurred) return 0;
    for (k = 0; k < w * h; k++) {
        const uint8_t *s = port_intro_letters + 4 * k;
        uint8_t *d = full.rgba + 4 * k;
        d[0] = (uint8_t)((s[0] * s[3] + 127) / 255), d[1] = (uint8_t)((s[1] * s[3] + 127) / 255);
        d[2] = (uint8_t)((s[2] * s[3] + 127) / 255), d[3] = s[3];
    }
    for (y = 0; y < half_size.height; y++) {
        for (x = 0; x < half_size.width; x++) {
            int sum[4] = {0, 0, 0, 0}, i, j;
            for (j = 0; j < 2; j++) {
                for (i = 0; i < 2; i++) {
                    int sx = 2 * x + i < w ? 2 * x + i : w - 1, sy = 2 * y + j < h ? 2 * y + j : h - 1;
                    for (k = 0; k < 4; k++) sum[k] += full.rgba[((size_t)sy * w + sx) * 4 + k];
                }
            }
            for (k = 0; k < 4; k++) half_size.rgba[((size_t)y * half_size.width + x) * 4 + k] = (uint8_t)((sum[k] + 2) / 4);
        }
    }
    for (y = 0; y < half_size.height; y++) {
        for (x = 0; x < half_size.width; x++) {
            glow[(size_t)(y + PAD) * glow_width + x + PAD] = half_size.rgba[((size_t)y * half_size.width + x) * 4 + 3];
        }
    }
    /* a box blur of radius 2 each way, then the core made solid: the letters' shape in light, its edges soft */
    for (pass = 0; pass < 2; pass++) {
        int sideways = pass & 1;
        for (y = 0; y < glow_height; y++) {
            for (x = 0; x < glow_width; x++) {
                int sum = 0, n = 0, d;
                for (d = -2; d <= 2; d++) {
                    int u = sideways ? x + d : x, v = sideways ? y : y + d;
                    if (u < 0 || v < 0 || u >= glow_width || v >= glow_height) continue;
                    sum += glow[(size_t)v * glow_width + u], n++;
                }
                blurred[(size_t)y * glow_width + x] = (uint8_t)(sum / 5);
            }
        }
        memcpy(glow, blurred, (size_t)glow_width * glow_height);
    }
    for (k = 0; k < glow_width * glow_height; k++) {
        int v = glow[k] * 3 / 2;
        glow[k] = (uint8_t)(v > 255 ? 255 : v);
    }
    free(blurred);
    /* the rays: narrow and wide streaks at angles of a fixed draw */
    {
        uint32_t seed = 0x3D5u;
        float level[256] = {0};
        for (k = 0; k < 30; k++) {
            float centre, width, strength;
            int a;
            seed = seed * 1103515245u + 12345u, centre = (float)(seed >> 8 & 0xFFFF) / 65536.0f * 256.0f;
            seed = seed * 1103515245u + 12345u, width = 0.6f + (float)(seed >> 8 & 0xFF) / 255.0f * (k & 3 ? 2.0f : 5.0f);
            seed = seed * 1103515245u + 12345u, strength = 0.35f + (float)(seed >> 8 & 0xFF) / 255.0f * 0.65f;
            for (a = 0; a < 256; a++) {
                float d = fabsf((float)a - centre);
                if (d > 128.0f) d = 256.0f - d;
                if (d < width) level[a] += strength * (1.0f - d / width);
            }
        }
        for (k = 0; k < 256; k++) ray[k] = (uint8_t)(level[k] > 1.0f ? 255 : level[k] * 255.0f);
    }
    ray_angle = malloc((size_t)MAP_WIDTH * COLUMN);
    ray_reach = malloc((size_t)MAP_WIDTH * COLUMN);
    return ray_angle && ray_reach;
}

/* The map's columns from `from` to `to`: each pixel's angle round the letters and the rays' reach there. */
static void make_map(int from, int to)
{
    float cx = 40.0f + CENTRE_X * 0.5f + SHIFT_MOST, cy = CENTRE_Y * 0.5f;
    int x, y;

    for (x = from; x < to; x++) {
        for (y = 0; y < COLUMN; y++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, r = sqrtf(dx * dx + dy * dy), reach;
            size_t at = (size_t)x * COLUMN + (size_t)y;
            ray_angle[at] = (uint8_t)((int)floorf((atan2f(dy, dx) / 6.2831853f + 1.0f) * 256.0f) & 255);
            /* from the letters' edge outwards, fading slowly towards the screen's edges */
            reach = r < 16.0f ? 0.0f : r < 40.0f ? (r - 16.0f) / 24.0f : 1.0f - (r - 40.0f) / 600.0f;
            ray_reach[at] = (uint8_t)(reach < 0.0f ? 0 : reach * 255.0f);
        }
    }
}

/* One more part of what the letters need (made_parts: -2 when there was no memory). */
static void prepare(void)
{
    if (ready || made_parts == -2) return;
    if (made_parts < 0) {
        made_parts = make_pictures() ? 0 : -2;
        return;
    }
    make_map(MAP_WIDTH * made_parts / MAP_PARTS, MAP_WIDTH * (made_parts + 1) / MAP_PARTS);
    if (++made_parts == MAP_PARTS) ready = 1;
}

static float clamp01(float v)
{
    return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v;
}

/* A premultiplied texel of a picture at (u, v) in its texels, bilinear; 0 outside. */
static void sample(const Picture *p, float u, float v, float out[4])
{
    int x0 = (int)floorf(u - 0.5f), y0 = (int)floorf(v - 0.5f), i, j, k;
    float fx = u - 0.5f - (float)x0, fy = v - 0.5f - (float)y0;

    out[0] = out[1] = out[2] = out[3] = 0.0f;
    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; i++) {
            int x = x0 + i, y = y0 + j;
            float weight = (i ? fx : 1.0f - fx) * (j ? fy : 1.0f - fy);
            const uint8_t *t;
            if (x < 0 || y < 0 || x >= p->width || y >= p->height || weight == 0.0f) continue;
            t = p->rgba + ((size_t)y * p->width + x) * 4;
            for (k = 0; k < 4; k++) out[k] += weight * (float)t[k];
        }
    }
}

static float sample_glow(float u, float v)
{
    int x0 = (int)floorf(u - 0.5f), y0 = (int)floorf(v - 0.5f), i, j;
    float fx = u - 0.5f - (float)x0, fy = v - 0.5f - (float)y0, sum = 0.0f;

    for (j = 0; j < 2; j++) {
        for (i = 0; i < 2; i++) {
            int x = x0 + i, y = y0 + j;
            if (x < 0 || y < 0 || x >= glow_width || y >= glow_height) continue;
            sum += (i ? fx : 1.0f - fx) * (j ? fy : 1.0f - fy) * (float)glow[(size_t)y * glow_width + x];
        }
    }
    return sum / 255.0f;
}

/* The moment p retraces after the letters came (p >= 0), t from the title's glow: what each part shows. */
typedef struct Moment {
    float flash;   /* the screen mixed with white */
    float rays;    /* the rays' strength */
    float glow;    /* the white glow over the letters */
    float white;   /* the letters' colour mixed with white */
    float scale;   /* their size, 1 in place */
    float shown;   /* their opacity (they leave with the title) */
    float depth;   /* stereo: the shift of each eye in eye_pixels (negative: out of the screen) */
    int turn;      /* the rays' turning, 256 to a turn */
} Moment;

static float logo_depth = -1.0f; /* the title stands out of the screen as far as the shader lets a draw: each eye -k (console, eyes 12 pixels apart at the slider top) */

static Moment moment(int p, int t)
{
    Moment m;
    float q = (float)p;

    m.flash = p < 14 ? 0.85f * (1.0f - q / 14.0f) * (1.0f - q / 14.0f) : 0.0f;
    m.rays = p < 3 ? q / 3.0f : p < 20 ? 1.0f : p < 60 ? 1.0f - (q - 20.0f) / 40.0f : 0.0f;
    m.glow = p < 12 ? 1.0f : p < 46 ? 1.0f - (q - 12.0f) / 34.0f : 0.0f;
    m.white = p < 10 ? 1.0f : p < 60 ? 1.0f - (q - 10.0f) / 50.0f : 0.0f;
    if (p < 6) m.scale = 1.0f + 0.9f * (1.0f - q / 6.0f) * (1.0f - q / 6.0f);
    else if (p < 16) m.scale = 1.0f - 0.07f * sinf(3.14159265f * (q - 6.0f) / 10.0f);
    else m.scale = 1.0f;
    m.shown = t < LEAVE ? 1.0f : clamp01(1.0f - (float)(t - LEAVE) / LEAVING);
    m.depth = p < 24 ? -1.5f + (logo_depth + 1.5f) * (1.0f - (1.0f - q / 24.0f) * (1.0f - q / 24.0f)) : logo_depth;
    m.turn = p / 3;
    return m;
}

/* One eye's buffer: the moment drawn over the picture between columns left and right; the letters' centre moved by
 * shift pixels. */
static void draw_eye(uint8_t *buffer, const Moment *m, float shift, int left, int right)
{
    int x, y, j, k;
    float cx = 40.0f + CENTRE_X * 0.5f + shift, cy = CENTRE_Y * 0.5f;
    float pixels = 0.5f * SIZE * m->scale; /* screen pixels to a texel of the full picture */
    const Picture *p = pixels < 0.75f ? &half_size : &full;
    float step = p == &half_size ? 2.0f * pixels : pixels; /* screen pixels to a texel of p */
    float reach_x = (float)glow_width * 0.5f * 2.0f * pixels, reach_y = (float)glow_height * 0.5f * 2.0f * pixels;
    int box_left = (int)floorf(cx - reach_x), box_right = (int)ceilf(cx + reach_x);
    int box_top = (int)floorf(cy - reach_y), box_bottom = (int)ceilf(cy + reach_y);
    int map_shift = (int)lrintf(shift);
    static const int cyan[3] = {110, 225, 255};

    /* Each value is made once a pixel of the 400-pixel grid and mixed into each of its `across` columns: the letters'
     * pictures hold about that grid's detail (a texel at least 0.5 of its pixels across), and the 800-pixel mode then
     * costs the CPU little more than the 400 one. Made for each column, the GSP thread held the game's so long that the
     * sound ran dry. */
    if (m->flash > 0.0f || m->rays > 0.0f) { /* the whole picture */
        int flash = (int)(m->flash * 256.0f), rays = (int)(m->rays * 0.8f * 256.0f);
        for (x = left; x < right; x++) {
            int mx = x + SHIFT_MOST - map_shift;
            const uint8_t *angle = ray_angle + (size_t)(mx < 0 ? 0 : mx >= SCREEN + 2 * SHIFT_MOST ? SCREEN + 2 * SHIFT_MOST - 1 : mx) * COLUMN;
            const uint8_t *reach = ray_reach + (angle - ray_angle);
            for (y = 0; y < COLUMN; y++) {
                int v = 0;
                if (rays) { /* n / 255 without a division (the ARM11 has none): exact for n below 65535 */
                    int n = ray[(angle[y] + m->turn) & 255] * reach[y];
                    v = ((n + 1 + (n >> 8)) >> 8) * rays >> 8;
                }
                if (!flash && !v) continue; /* the pixel stays as it is */
                for (j = 0; j < across; j++) {
                    uint8_t *c = buffer + ((size_t)(x * across + j) * COLUMN + (COLUMN - 1 - y)) * 3; /* B, G, R */
                    for (k = 0; k < 3; k++) {
                        int value = c[k];
                        value += (255 - value) * flash >> 8;
                        value += cyan[2 - k] * v >> 8;
                        c[k] = (uint8_t)(value > 255 ? 255 : value);
                    }
                }
            }
        }
    }
    if (box_left < left) box_left = left;
    if (box_right > right) box_right = right;
    if (box_top < 0) box_top = 0;
    if (box_bottom > COLUMN) box_bottom = COLUMN;
    for (x = box_left; x < box_right; x++) {
        for (y = box_top; y < box_bottom; y++) {
            float dx = (float)x + 0.5f - cx, dy = (float)y + 0.5f - cy, texel[4], light, a;
            /* the letters, mixed with white, then the glow over them */
            sample(p, dx / step + (float)p->width * 0.5f, dy / step + (float)p->height * 0.5f, texel);
            a = texel[3] / 255.0f * m->shown;
            light = m->glow > 0.0f ? clamp01(sample_glow(dx / (2.0f * pixels) + (float)glow_width * 0.5f,
                                                         dy / (2.0f * pixels) + (float)glow_height * 0.5f)) *
                                         m->glow * m->shown
                                   : 0.0f;
            if (a <= 0.0f && light <= 0.0f) continue;
            for (j = 0; j < across; j++) {
                uint8_t *c = buffer + ((size_t)(x * across + j) * COLUMN + (COLUMN - 1 - y)) * 3;
                for (k = 0; k < 3; k++) {
                    float colour = texel[2 - k] * m->shown, value = c[k];
                    colour += (a * 255.0f - colour) * m->white; /* premultiplied: white is a 255 */
                    value = value * (1.0f - a) + colour;
                    value += (255.0f - value) * light;
                    c[k] = (uint8_t)(value > 255.0f ? 255.0f : value + 0.5f);
                }
            }
        }
    }
}

/* t: retraces since the title's glow began (negative: not the opening's title). eyes: 1, or 2 with the right eye's
 * buffer; eye_pixels: the far plane's shift of each eye; width: the picture's width on the top screen. Each buffer is
 * given by `buffer_of`. Returns 1 when it drew. */
int port_intro_draw(int t, int eyes, float eye_pixels, int width, uint8_t *(*buffer_of)(int eye))
{
    Moment m;
    int e, left = (SCREEN - width) / 2, right = SCREEN - left;

    if (t < 0 || t >= LEAVE + LEAVING) return 0;
    if (!ready) { /* a part a frame while the title shows; what is still missing at once when the letters come */
        prepare();
        while (t >= port_intro_at && !ready && made_parts != -2) prepare();
        if (!ready) return 0;
    }
    if (t < port_intro_at) return 0;
    m = moment(t - port_intro_at, t);
    for (e = 0; e < eyes; e++) {
        uint8_t *buffer = buffer_of(e);
        float shift = eyes == 2 ? (e ? 1.0f : -1.0f) * m.depth * eye_pixels : 0.0f;
        if (!buffer) continue;
#ifndef INTRO_TEST
        GSPGPU_InvalidateDataCache(buffer, TOP_BYTES);
#endif
        draw_eye(buffer, &m, shift, left, right);
#ifndef INTRO_TEST
        GSPGPU_FlushDataCache(buffer, TOP_BYTES);
#endif
    }
    return 1;
}

/* The letters' sound, made as it plays (32 kHz stereo, added to the game's): a swell of rising noise up to the hit, at
 * the hit a deep falling boom with a click and a burst of bright noise, then a chime in D major (the music's chord as
 * the letters come) and twinkles of high pings scattered left and right, fading over about a second and a half. */
#define RATE 32000.0f
#define HIT 0.22f   /* seconds from the sound's start to the hit, as the letters flash */
#define SOUND_SECONDS (HIT + 1.7f)

volatile int port_intro_sound_on; /* set when the sound is to start (port_intro_sound_start), cleared at its end */
int port_intro_sound_lead = 15;   /* retraces from the sound's start to the flash (HIT and the speakers' delay) */

static float sine_table[1025];
static uint32_t sound_sample, noise_seed;
static float boom_phase, riser_low[2], riser_band[2], click_low, crash_low[2][2], chime_level;
static uint32_t chime_phase[2][6];
static struct { float at, step_amp, decay, pan; uint32_t step, phase; } twinkle[18];

static const float chime_hz[6] = {1174.66f, 1479.98f, 1760.0f, 2349.32f, 3520.0f, 3242.0f}; /* D F# A D A, a bell's */
static const float chime_amp[6] = {0.10f, 0.07f, 0.08f, 0.06f, 0.04f, 0.03f};
static const float chime_decay[6] = {1.4f, 1.1f, 1.2f, 0.9f, 0.7f, 0.4f};

static float noise(void)
{
    noise_seed = noise_seed * 1664525u + 1013904223u;
    return (float)(int32_t)noise_seed * (1.0f / 2147483648.0f);
}

static float sine(uint32_t phase)
{
    uint32_t at = phase >> 22;
    float f = (float)(phase & 0x3FFFFF) * (1.0f / 4194304.0f);
    return sine_table[at] + (sine_table[at + 1] - sine_table[at]) * f;
}

static uint32_t step_of(float hz)
{
    return (uint32_t)(hz / RATE * 4294967296.0f);
}

/* Soft limit, about tanh. */
static float soft(float x)
{
    if (x > 3.0f) return 1.0f;
    if (x < -3.0f) return -1.0f;
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}

void port_intro_sound_start(void)
{
    int k;
    uint32_t seed = 0x3D5u;
    static const float twinkle_hz[6] = {2349.32f, 2637.02f, 2959.96f, 3520.0f, 3951.07f, 4698.64f};

    if (sine_table[256] == 0.0f) {
        for (k = 0; k <= 1024; k++) sine_table[k] = sinf(6.2831853f * (float)k / 1024.0f);
    }
    sound_sample = 0, noise_seed = 0x2468ACE1u, boom_phase = 0.0f, click_low = 0.0f, chime_level = 0.0f;
    memset(riser_low, 0, sizeof riser_low), memset(riser_band, 0, sizeof riser_band);
    memset(crash_low, 0, sizeof crash_low), memset(chime_phase, 0, sizeof chime_phase);
    for (k = 0; k < 18; k++) {
        float u;
        seed = seed * 1103515245u + 12345u, u = (float)(seed >> 8 & 0xFFFF) / 65536.0f;
        twinkle[k].at = HIT + 0.03f + 1.2f * u * u;
        seed = seed * 1103515245u + 12345u;
        twinkle[k].step = step_of(twinkle_hz[(seed >> 8) % 6]);
        seed = seed * 1103515245u + 12345u, u = (float)(seed >> 8 & 0xFF) / 255.0f;
        twinkle[k].step_amp = 0.05f + 0.04f * u;
        seed = seed * 1103515245u + 12345u, u = (float)(seed >> 8 & 0xFF) / 255.0f;
        twinkle[k].decay = 0.05f + 0.04f * u;
        seed = seed * 1103515245u + 12345u, u = (float)(seed >> 8 & 0xFF) / 255.0f;
        twinkle[k].pan = 0.1f + 0.8f * u;
        twinkle[k].phase = 0;
    }
    port_intro_sound_on = 1;
}

static int16_t add_to(int16_t sample, float value)
{
    float v = (float)sample + value * 32767.0f;
    return (int16_t)(v > 32767.0f ? 32767 : v < -32768.0f ? -32768 : (int)v);
}

/* One stereo frame of the sound added to the game's. */
void port_intro_sound_add(int16_t *left, int16_t *right)
{
    float s = (float)sound_sample / RATE, out[2] = {0.0f, 0.0f};
    int c, k;

    if (!port_intro_sound_on) return;
    if (s >= SOUND_SECONDS) {
        port_intro_sound_on = 0;
        return;
    }
    sound_sample++;
    if (s < HIT) { /* the swell: noise through a band rising from 300 Hz to 5 kHz, louder towards the hit */
        float x = s / HIT, centre = 300.0f * powf(5000.0f / 300.0f, x);
        float f = 2.0f * sine(step_of(centre * 0.5f)), amp = 0.50f * x * x * x;
        for (c = 0; c < 2; c++) {
            float high = noise() - riser_low[c] - 0.5f * riser_band[c];
            riser_band[c] += f * high;
            riser_low[c] += f * riser_band[c];
            out[c] += amp * riser_band[c];
        }
    } else {
        float t = s - HIT, attack = t < 0.003f ? t / 0.003f : 1.0f, boom, click, n;
        /* the boom: from 125 Hz down to 40, a little driven */
        boom_phase += (40.0f + 85.0f * expf(-t / 0.05f)) / RATE;
        boom_phase -= (float)(int)boom_phase;
        boom = 0.55f * soft(1.6f * sine((uint32_t)(boom_phase * 4294967296.0f))) * attack * expf(-t / 0.30f);
        /* the click: noise of 4 ms through a low pass */
        n = noise();
        click_low += 0.45f * (n - click_low);
        click = t < 0.03f ? 0.35f * click_low * expf(-t / 0.004f) : 0.0f;
        for (c = 0; c < 2; c++) {
            /* the burst: noise above about 2.5 kHz, short and loud, then a long quiet air */
            float hp = noise(), crash;
            crash_low[c][0] += 0.39f * (hp - crash_low[c][0]);
            hp -= crash_low[c][0];
            crash_low[c][1] += 0.39f * (hp - crash_low[c][1]);
            hp -= crash_low[c][1];
            crash = hp * (0.24f * expf(-t / 0.25f) + 0.05f * expf(-t / 0.9f)) * attack;
            out[c] += boom + click + crash;
        }
        /* the chime, its right side a little sharper for width, with a slow shimmer */
        chime_level = t < 0.004f ? t / 0.004f : 1.0f;
        for (k = 0; k < 6; k++) {
            float amp = chime_amp[k] * chime_level * expf(-t / chime_decay[k]) *
                        (1.0f + 0.15f * sine(step_of(6.0f + (float)k) * sound_sample));
            for (c = 0; c < 2; c++) {
                chime_phase[c][k] += step_of(chime_hz[k] * (c ? 1.0012f : 1.0f));
                out[c] += amp * sine(chime_phase[c][k]);
            }
        }
        for (k = 0; k < 18; k++) { /* the twinkles */
            float age = s - twinkle[k].at, v;
            if (age < 0.0f || age > 8.0f * twinkle[k].decay) continue;
            twinkle[k].phase += twinkle[k].step;
            v = twinkle[k].step_amp * sine(twinkle[k].phase) * expf(-age / twinkle[k].decay) *
                (age < 0.002f ? age / 0.002f : 1.0f);
            out[0] += v * 1.4f * (1.0f - twinkle[k].pan);
            out[1] += v * 1.4f * twinkle[k].pan;
        }
    }
    *left = add_to(*left, 0.7f * soft(out[0]));
    *right = add_to(*right, 0.7f * soft(out[1]));
}

#ifndef INTRO_TEST
static uint8_t *top_buffer(int eye)
{
    if (gfxGetScreenFormat(GFX_TOP) != GSP_BGR8_OES) return NULL;
    return gfxGetFramebuffer(GFX_TOP, eye ? GFX_RIGHT : GFX_LEFT, NULL, NULL);
}

/* gfx_pica.c queue_finished, before screens_3ds.c's overlay. */
void port_3ds_intro(int t, int eyes, float eye_pixels, int width)
{
    static uint32_t drawn, most;
    static uint64_t all;
    u64 start = svcGetSystemTick();
    uint32_t took;

    across = gfxIsWide() ? 2 : 1; /* the frame's mode, set before its buffer is shown */
    if (port_intro_draw(t, eyes, eye_pixels, width, top_buffer)) {
        took = (uint32_t)(svcGetSystemTick() - start);
        drawn++, all += took;
        if (took > most) most = took;
    }
    if (drawn && t + 2 >= LEAVE + LEAVING) { /* their last frame: what they cost the GSP thread, which holds the game's */
        port_log("intro: the \"3D\" drawn in %lu frames, %.2f ms a frame, %.2f at most", (unsigned long)drawn,
                 (double)all / drawn * 1000.0 / SYSCLOCK_ARM11, (double)most * 1000.0 / SYSCLOCK_ARM11);
        drawn = 0, all = 0, most = 0;
    }
}
#endif
