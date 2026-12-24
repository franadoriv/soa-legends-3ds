/* What the port shows of its own on the console's screens:
 * - the bottom screen: the flight chart, a field's minimap or parchment (port_bottom_picture, made by build.py from
 *   build/art/bottom.png or port/3ds/bottom.png), its backlight off while no game is played (the splash screens, the
 *   title, the attract demo: port_bottom_lit). A run that ends by itself (SOAL_FRAMES) shows its text there instead
 *   (port_3ds_text_screen), lit.
 * - over the game's picture on the top screen: the frames shown a second, in its top left corner (port_3ds_fps, the
 *   menu or SOAL_FPS=1), and the menu (menu_3ds.c), a panel over the last picture darkened while the game
 *   waits.
 * The top screen's buffers hold BGR8 pixels column by column from the left, each column of 240 from the bottom up (the
 * format gfx_pica.c's display transfers write). What is drawn here the CPU writes into those buffers: the frames a
 * second after a frame's transfer and before its buffer is shown (gfx_pica.c queue_finished, on the GSP's thread), the
 * menu while the drawing thread and the GPU have nothing to do. The letters are libctru's 8x8 console font. In the top
 * screen's 800-pixel mode (gfx_pica.c) its buffer has 800 columns, each half as wide: everything is drawn in the
 * 400-pixel mode's places, each pixel two columns across (`across`). */
#include <3ds.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "bottom_map.h"
#include "menu_3ds.h"

#define TICKS_PER_SECOND 268111856ull
#define COLUMN 240                 /* pixels in a column of a screen's buffer */
#define TOP_BYTES (400 * COLUMN * 3) /* in the 400-pixel mode; twice that in the 800-pixel one */

static int across = 1; /* the buffer's columns to a pixel drawn: 2 in the 800-pixel mode */

int port_3ds_fps = -1; /* the frames a second shown: 1, 0, or -1 before SOAL_FPS is read */

typedef struct Colour {
    uint8_t r, g, b;
} Colour;

/* -- the bottom screen ------------------------------------------------------------------------------- */

static int text_screen;
static Thread chart_thread;
static Handle chart_handle, chart_event;
static int stopping, joined;

/* Producer and consumer each own a slot. Exchange with the spare to publish
 * or take the newest snapshot without waiting for the other thread. */
enum { PENDING = 4 };
static struct {
    BottomMap state;
    int show;
    uint8_t *canvas; /* a picture the game's thread made whole (port_3ds_bottom_canvas), shown when `drawn` */
    int drawn;
} slots[3];
static unsigned spare = 2;
static unsigned back = 1; /* the producer's */
static int wanted = -1;
#define DRAWN 0x200 /* `wanted` of a picture made by the game's thread */

int port_3ds_bottom_stopping(void)
{
    return __atomic_load_n(&stopping, __ATOMIC_ACQUIRE);
}

/* Each back buffer can be several updates behind. Remember damage even
 * across skipped presentations. A bit covers eight contiguous BGR pixels. */
typedef struct {
    uint8_t *buffer;
    const uint8_t *picture;
    BottomDamage pending;
} BottomBuffer;
static BottomBuffer buffers[2];

static void remember_damage(void)
{
    const BottomDamage *d = port_bottom_damage();
    for (int x = 0; x < 320; x++) {
        uint32_t mask = d->columns[x];
        if (!mask) continue;
        buffers[0].pending.columns[x] |= mask;
        buffers[1].pending.columns[x] |= mask;
    }
}

static int update_bottom(uint8_t *buffer, const uint8_t *picture, int whole)
{
    BottomBuffer *b = buffers;
    if (b->buffer && b->buffer != buffer) b++;
    if (whole || b->buffer != buffer || b->picture != picture) {
        /* First use, or a change between parchment and chart. */
        memcpy(buffer, picture, sizeof port_bottom_picture);
        GSPGPU_FlushDataCache(buffer, sizeof port_bottom_picture);
        b->buffer = buffer;
        b->picture = picture;
        memset(&b->pending, 0, sizeof b->pending);
        return 1;
    }
    /* The display is column-major, bottom up. Copy only runs of dirty
     * pixels. Batch consecutive columns into one cache service call. */
    int first = -1, end = 0;
    for (int x = 0; x <= 320; x++) {
        unsigned bits = x < 320 ? b->pending.columns[x] : 0;
        if (!bits) {
            if (first >= 0) GSPGPU_FlushDataCache(buffer + first, end - first);
            first = -1;
            continue;
        }
        b->pending.columns[x] = 0;
        do {
            int bottom = 32 - __builtin_clz(bits);
            int top = bottom - __builtin_clz(~(bits << (32 - bottom)));
            int start = (x * COLUMN + COLUMN - bottom * 8) * 3;
            int size = (bottom - top) * 8 * 3;
            memcpy(buffer + start, picture + start, size);
            if (first < 0) first = start;
            end = start + size;
            bits &= (1u << top) - 1;
        } while (bits);
    }
    return end != 0;
}

/* The bottom screen's backlight. The program wants it off while no game is played; the HOME Menu and any text shown
 * on the bottom screen get it on. The system lights both screens after sleep, so the wish is put again on waking and
 * on coming back from HOME. Nothing is asked of the LCD service once the system closes the program: HOME already has
 * it lit (it was lit when HOME was pressed), and a call then could keep the program from ending (the console stuck on
 * "Closing"). The service's session is opened for each call and closed after it: HOME Menu uses the same service, and
 * a session the program kept open the whole run is the likeliest way the program could stand in its way. */
static int light_wanted = 1, light_now = 1;
static aptHookCookie apt_cookie;
int port_3ds_away; /* HOME, sleep or the close has the console: the GPU is not the program's (gfx_pica.c) */

static void light_put(int on)
{
    Result result;
    if (gspLcdInit() != 0) return;
    result = (on ? GSPLCD_PowerOnBacklight : GSPLCD_PowerOffBacklight)(GSPLCD_SCREEN_BOTTOM);
    gspLcdExit();
    if (result == 0) __atomic_store_n(&light_now, on, __ATOMIC_RELEASE);
}

/* libctru calls it from aptMainLoop, on the game thread. */
static void apt_hook(APT_HookType hook, void *unused)
{
    static const char *const names[] = {"suspended (HOME)", "restored", "asleep", "awake", "closed by the system"};
    (void)unused;
    if ((unsigned)hook < sizeof names / sizeof names[0]) port_log("retrace %u: the program %s", port_frame, names[hook]);
    if (hook == APTHOOK_ONSUSPEND || hook == APTHOOK_ONSLEEP || hook == APTHOOK_ONEXIT)
        __atomic_store_n(&port_3ds_away, 1, __ATOMIC_RELEASE);
    if (hook == APTHOOK_ONSUSPEND) {
        if (!__atomic_load_n(&light_now, __ATOMIC_ACQUIRE)) light_put(1);
    } else if (hook == APTHOOK_ONRESTORE || hook == APTHOOK_ONWAKEUP) {
        __atomic_store_n(&port_3ds_away, 0, __ATOMIC_RELEASE);
        /* the system lit it: light_now no longer says what the screen shows */
        light_put(__atomic_load_n(&light_wanted, __ATOMIC_ACQUIRE));
    }
}

void port_3ds_bottom_light(int on)
{
    on = on || text_screen;
    __atomic_store_n(&light_wanted, on, __ATOMIC_RELEASE);
    if (on != __atomic_load_n(&light_now, __ATOMIC_ACQUIRE)) light_put(on);
}

/* The program ends by itself (not closed by the system): the bottom screen lit for what comes next. */
void port_3ds_bottom_light_end(void)
{
    __atomic_store_n(&light_wanted, 1, __ATOMIC_RELEASE);
    if (!__atomic_load_n(&light_now, __ATOMIC_ACQUIRE)) light_put(1);
}

static uint8_t *bottom_front; /* the buffer last shown */
const uint8_t *port_3ds_bottom_front(void) { return __atomic_load_n(&bottom_front, __ATOMIC_ACQUIRE); }

static void present_bottom(const uint8_t *picture, int whole)
{
    u16 columns, rows;
    /* The previous front buffer cannot be written until the swap has taken effect. */
    for (int i = 0; gspIsPresentPending(GFX_BOTTOM); i++) {
        if (i == 200 || port_3ds_bottom_stopping()) return; /* do not hold up shutdown if the display stopped */
        svcSleepThread(500000);
    }
    u8 *buffer = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &columns, &rows);
    if (buffer && columns == COLUMN && rows == 320 && update_bottom(buffer, picture, whole)) {
        gfxScreenSwapBuffers(GFX_BOTTOM, false);
        __atomic_store_n(&bottom_front, buffer, __ATOMIC_RELEASE);
    }
}

void port_3ds_bottom_show(void)
{
    memset(buffers, 0, sizeof buffers);
    text_screen = 0;
    gfxSetScreenFormat(GFX_BOTTOM, GSP_BGR8_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM, true);
    present_bottom(port_bottom_picture, 0);
    gspWaitForVBlank();
    port_3ds_bottom_light(port_bottom_lit());
}

static void chart_main(void *unused)
{
    unsigned front = 0;
    (void)unused;
    port_3ds_bottom_timer();
    while (!port_3ds_bottom_stopping()) {
        /* The timeout also covers a producer stopped before signalling. */
        svcWaitSynchronization(chart_event, 50000000);
        if (port_3ds_bottom_stopping()) break;
        if (!(__atomic_load_n(&spare, __ATOMIC_ACQUIRE) & PENDING)) continue;
        front = __atomic_exchange_n(&spare, front, __ATOMIC_ACQ_REL) & ~PENDING;
        port_time_push(PORT_TIME_BOTTOM_WORK);
        if (slots[front].drawn) {
            if (!port_3ds_bottom_stopping() && __atomic_load_n(&wanted, __ATOMIC_ACQUIRE) == DRAWN) present_bottom(slots[front].canvas, 1);
            port_time_pop();
            continue;
        }
        const BottomMap *state = slots[front].show ? &slots[front].state : NULL;
        const uint8_t *picture = state ? port_bottom_compose(state) : port_bottom_picture;
        if (picture != port_bottom_picture) remember_damage();
        int variant = state ? (int)state->variant : -1;
        if (!port_3ds_bottom_stopping() && variant == __atomic_load_n(&wanted, __ATOMIC_ACQUIRE))
            present_bottom(picture, 0);
        port_time_pop();
    }
}

/* Before the remote server starts. No assets are loaded until free flight. */
void port_3ds_bottom_start(void)
{
    aptHook(&apt_cookie, apt_hook, NULL);
    if (!svcCreateEvent(&chart_event, RESET_ONESHOT)) {
        chart_thread = threadCreate(chart_main, NULL, 0x8000, 0x3F, 2, false);
        if (chart_thread) {
            chart_handle = threadGetHandle(chart_thread);
            return;
        }
        svcCloseHandle(chart_event);
    }
    port_log("bottom map: could not start the drawing worker");
    port_bottom_enable(0);
    port_minimap_enable(0);
}

void port_3ds_bottom_submit(const BottomMap *flight)
{
    if (!chart_thread || text_screen || port_3ds_bottom_stopping()) return;
    slots[back].drawn = 0;
    slots[back].show = flight != NULL;
    if (flight) slots[back].state = *flight;
    __atomic_store_n(&wanted, flight ? (int)flight->variant : -1, __ATOMIC_RELEASE);
    back = __atomic_exchange_n(&spare, back | PENDING, __ATOMIC_ACQ_REL) & ~PENDING;
    svcSignalEvent(chart_event);
}

uint8_t *port_3ds_bottom_canvas(void)
{
    if (!chart_thread || text_screen || port_3ds_bottom_stopping()) return NULL;
    if (!slots[back].canvas) slots[back].canvas = malloc(sizeof port_bottom_picture);
    return slots[back].canvas;
}

void port_3ds_bottom_submit_canvas(void)
{
    slots[back].drawn = 1;
    __atomic_store_n(&wanted, DRAWN, __ATOMIC_RELEASE);
    back = __atomic_exchange_n(&spare, back | PENDING, __ATOMIC_ACQ_REL) & ~PENDING;
    svcSignalEvent(chart_event);
}

/* Also called by the remote thread if the game is stuck. Join by the saved
 * kernel handle: libctru sets its finished flag before svcExitThread and
 * threadJoin can already return success in that interval. Only the normal
 * path releases resources. A timeout must never enter heap teardown. */
void port_3ds_bottom_join(void)
{
    if (!chart_handle || __atomic_load_n(&joined, __ATOMIC_ACQUIRE)) return;
    __atomic_store_n(&stopping, 1, __ATOMIC_RELEASE);
    if (svcWaitSynchronization(chart_handle, 2000000000LL) != 0 &&
        !__atomic_load_n(&joined, __ATOMIC_ACQUIRE))
        port_3ds_end_without_cleanup();
    /* A cancelled SD transfer might already be in the file service. */
    for (int i = 0; port_dvd_idle_busy(); i++) {
        if (i == 500) port_3ds_end_without_cleanup();
        svcSleepThread(1000000);
    }
    __atomic_store_n(&joined, 1, __ATOMIC_RELEASE);
}

void port_3ds_bottom_stop(void)
{
    if (!chart_thread) return;
    port_time_push(PORT_TIME_BOTTOM_WAIT);
    port_3ds_bottom_join();
    port_time_pop();
    threadFree(chart_thread);
    svcCloseHandle(chart_event);
    chart_thread = NULL;
}

/* The text console on the bottom screen in the picture's place, from then on (printf writes there). */
void port_3ds_text_screen(void)
{
    if (text_screen) return;
    text_screen = 1;
    port_3ds_bottom_light_end();
    __atomic_store_n(&bottom_front, NULL, __ATOMIC_RELEASE);
    gfxSetDoubleBuffering(GFX_BOTTOM, false);
    consoleInit(GFX_BOTTOM, NULL);
}

/* -- drawing into a top screen buffer ---------------------------------------------------------------- */

static void put(u8 *buffer, int x, int y, Colour c)
{
    int k;
    if ((unsigned)x >= 400 || (unsigned)y >= COLUMN) return;
    for (k = 0; k < across; k++) {
        u8 *p = buffer + ((size_t)(x * across + k) * COLUMN + (COLUMN - 1 - (unsigned)y)) * 3;
        p[0] = c.b, p[1] = c.g, p[2] = c.r;
    }
}

static void fill(u8 *buffer, int left, int top, int width, int height, Colour c)
{
    int x, y;
    for (x = left; x < left + width; x++) {
        for (y = top; y < top + height; y++) put(buffer, x, y, c);
    }
}

/* The rectangle's pixels mixed with c, `part` of 256 of c. */
static void shade(u8 *buffer, int left, int top, int width, int height, Colour c, unsigned part)
{
    int x, y;
    for (x = (left < 0 ? 0 : left) * across; x < (left + width < 400 ? left + width : 400) * across; x++) {
        for (y = top < 0 ? 0 : top; y < top + height && y < COLUMN; y++) {
            u8 *p = buffer + ((size_t)x * COLUMN + (COLUMN - 1 - (unsigned)y)) * 3;
            p[0] = (u8)((p[0] * (256 - part) + c.b * part) >> 8);
            p[1] = (u8)((p[1] * (256 - part) + c.g * part) >> 8);
            p[2] = (u8)((p[2] * (256 - part) + c.r * part) >> 8);
        }
    }
}

/* The next letter of a UTF-8 text. */
static unsigned letter(const char **text)
{
    const u8 *s = (const u8 *)*text;
    unsigned c = *s++;

    if (c >= 0x80) {
        unsigned more = c >= 0xE0 ? 2 : 1;
        c &= more == 2 ? 0x0F : 0x1F;
        while (more-- && (*s & 0xC0) == 0x80) c = c << 6 | (*s++ & 0x3F);
    }
    *text = (const char *)s;
    return c;
}

int port_3ds_letters(const char *text)
{
    int count = 0;
    for (; *text; text++) count += (*text & 0xC0) != 0x80;
    return count;
}

static const u8 *glyph(unsigned index)
{
    const ConsoleFont *font = &consoleGetDefault()->font;
    if (index < font->asciiOffset || index - font->asciiOffset >= font->numChars) index = '?';
    return font->gfx + (index - font->asciiOffset) * 8;
}

/* A letter's rows, one above its cell and one below it. The library's font (code page 437) has its accented letters
 * flat and off their place, so the small ones are its plain letters under signs of this file's. */
enum { ROWS = 10 };

static void shape(unsigned c, u8 rows[ROWS])
{
    enum { GRAVE, ACUTE, ROUND, TILDE, DOTS, TAIL, SIGNS };
    static const u8 signs[SIGNS][2] = {{0x18, 0x0C}, {0x06, 0x0C}, {0x0C, 0x12}, {0x1A, 0x2C}, {0x00, 0x33}, {0x0C, 0x18}};
    static const u8 sharp[7] = {0x1C, 0x36, 0x36, 0x3C, 0x33, 0x33, 0x36};
    static const struct { u16 letter; char plain; u8 sign; } small[] = {
        {0xE0, 'a', GRAVE}, {0xE1, 'a', ACUTE}, {0xE2, 'a', ROUND}, {0xE4, 'a', DOTS},  {0xE7, 'c', TAIL},
        {0xE8, 'e', GRAVE}, {0xE9, 'e', ACUTE}, {0xEA, 'e', ROUND}, {0xEB, 'e', DOTS},  {0xED, 'i', ACUTE},
        {0xEE, 'i', ROUND}, {0xEF, 'i', DOTS},  {0xF1, 'n', TILDE}, {0xF3, 'o', ACUTE}, {0xF4, 'o', ROUND},
        {0xF6, 'o', DOTS},  {0xF9, 'u', GRAVE}, {0xFA, 'u', ACUTE}, {0xFB, 'u', ROUND}, {0xFC, 'u', DOTS}};
    static const struct { u16 letter; u8 code; } others[] = {
        {0xA1, 0xAD}, {0xBF, 0xA8}, {0xC4, 0x8E}, {0xC7, 0x80}, {0xC9, 0x90}, {0xD1, 0xA5}, {0xD6, 0x99}, {0xDC, 0x9A},
        {0x25BA, 0x10}};
    size_t i;

    memset(rows, 0, ROWS);
    if (c == 0xDF) {
        memcpy(rows + 1, sharp, sizeof sharp);
        return;
    }
    for (i = 0; i < sizeof small / sizeof small[0]; i++) {
        const u8 *sign = signs[small[i].sign];
        if (small[i].letter != c) continue;
        memcpy(rows + 1, glyph((u8)small[i].plain), 8);
        if (small[i].sign == TAIL) {
            memcpy(rows + 8, sign, 2);
        } else { /* in the place of the i's dot too */
            memcpy(rows, sign, 2);
            rows[2] = 0;
        }
        return;
    }
    for (i = 0; c >= 0x80 && i < sizeof others / sizeof others[0]; i++) {
        if (others[i].letter == c) {
            memcpy(rows + 1, glyph(others[i].code), 8);
            return;
        }
    }
    memcpy(rows + 1, glyph(c < 0x80 ? c : '?'), 8);
}

/* Text, in UTF-8, at (x, y), its top left corner, each of the font's pixels a square of `scale` and each letter `step`
 * after the one before; with `outline`, a ring of one pixel in that colour round the letters first. */
static void spaced(u8 *buffer, int x, int y, int scale, int step, const char *s, Colour c, const Colour *outline)
{
    int pass, start = x;

    for (pass = outline ? 0 : 1; pass < 2; pass++) {
        const char *k;
        for (k = s, x = start; *k; x += step) {
            u8 g[ROWS];
            int row, column;
            shape(letter(&k), g);
            for (row = 0; row < ROWS; row++) {
                for (column = 0; column < 8; column++) {
                    int at = x + column * scale, down = y + (row - 1) * scale;
                    if (!(g[row] & 0x80 >> column)) continue;
                    if (pass) fill(buffer, at, down, scale, scale, c);
                    else fill(buffer, at - 1, down - 1, scale + 2, scale + 2, *outline);
                }
            }
        }
    }
}

/* The same with the letters side by side. Returns the width drawn. */
static int text(u8 *buffer, int x, int y, int scale, const char *s, Colour c, const Colour *outline)
{
    spaced(buffer, x, y, scale, 8 * scale, s, c, outline);
    return 8 * scale * port_3ds_letters(s);
}

/* -- the frames a second ----------------------------------------------------------------------------- */

static u64 rate_since;
static u32 rate_frames;
static int rate = -1;

/* After the GPU finished a frame and before its buffer is shown: `eyes` 1, or 2 with the right eye's buffer too. */
void port_3ds_overlay(int eyes)
{
    static const Colour yellow = {255, 222, 0}, black = {0, 0, 0};
    u64 now = svcGetSystemTick();
    char digits[8];
    int e;

    if (port_3ds_fps < 0) port_3ds_fps = port_setting_number("SOAL_FPS", 0) != 0;
    rate_frames++;
    if (!rate_since) {
        rate_since = now, rate_frames = 0;
    } else if (now - rate_since >= TICKS_PER_SECOND) {
        rate = (int)((rate_frames * TICKS_PER_SECOND + (now - rate_since) / 2) / (now - rate_since));
        rate_since = now, rate_frames = 0;
    }
    if (!port_3ds_fps || rate < 0) return;
    snprintf(digits, sizeof digits, "%d", rate);
    across = gfxIsWide() ? 2 : 1; /* the frame's mode (gfx_pica.c sets it before its buffer is shown) */
    for (e = 0; e < eyes; e++) {
        u8 *buffer = gfxGetFramebuffer(GFX_TOP, e ? GFX_RIGHT : GFX_LEFT, NULL, NULL);
        int width;
        if (!buffer || gfxGetScreenFormat(GFX_TOP) != GSP_BGR8_OES) return;
        width = text(buffer, 6, 5, 2, digits, yellow, &black);
        GSPGPU_FlushDataCache(buffer + 5 * across * COLUMN * 3, (u32)(width + 3) * across * COLUMN * 3);
    }
}

/* The count starts again (after the game waited for the menu). */
void port_3ds_overlay_restart(void)
{
    rate_since = 0;
}

/* -- the menu ------------------------------------------------------------------------------------------ */

static u8 *backdrop[2];
static int backdrop_eyes;

/* The game waits and the GPU has shown its last frame: the picture behind the menu, darkened, from the buffer the next
 * frame would be written to (the frame before the last one: the two look the same). */
int port_3ds_modal_begin(int eyes)
{
    int e;

    if (gfxGetScreenFormat(GFX_TOP) != GSP_BGR8_OES) return 0;
    backdrop_eyes = eyes;
    across = gfxIsWide() ? 2 : 1; /* the mode the last frame is shown in, kept while the menu is open */
    for (e = 0; e < eyes; e++) {
        u8 *buffer = gfxGetFramebuffer(GFX_TOP, e ? GFX_RIGHT : GFX_LEFT, NULL, NULL);
        size_t i;
        if (!backdrop[e]) backdrop[e] = malloc(TOP_BYTES * 2);
        if (!backdrop[e] || !buffer) return 0;
        GSPGPU_InvalidateDataCache(buffer, TOP_BYTES * across);
        for (i = 0; i < TOP_BYTES * (size_t)across; i++) backdrop[e][i] = (u8)(buffer[i] * 3 / 8);
    }
    return 1;
}

/* The panel: a title, the rows with their values (the one selected marked), a line of help and a note at the foot. */
void port_3ds_modal_draw(const PortMenuPage *page)
{
    static const Colour panel = {16, 24, 44}, edge = {196, 152, 64}, gold = {244, 204, 96}, plain = {226, 226, 226},
                        dim = {150, 156, 170}, bar = {44, 74, 132}, bright = {255, 236, 120}, black = {0, 0, 0};
    /* At most MODAL_ROWS rows shown (8: 226 of the screen's 240 lines); more scroll with the selection, a triangle
     * above or below the rows saying that more lie there. */
    enum { MODAL_ROWS = 8 };
    static int first; /* the first row shown */
    const int count = page->count, selected = page->selected;
    const int rows = count < MODAL_ROWS ? count : MODAL_ROWS;
    const int width = 32 + 8 * PORT_MENU_LETTERS, left = (400 - width) / 2, height = 82 + 18 * rows, top = (240 - height) / 2;
    const int letters = port_3ds_letters(page->title), step = letters > 18 ? 15 : 16;
    int e, i, k, pass;

    if (selected < first) first = selected;
    if (selected >= first + rows) first = selected - rows + 1;
    if (first > count - rows) first = count - rows;
    if (first < 0) first = 0;

    /* Into both buffers of the screen, one after the other: the one not shown holds the menu too (remote.py's shot
     * reads that one). */
    for (pass = 0; pass < 2; pass++) {
        for (e = 0; e < backdrop_eyes; e++) {
            u8 *buffer = gfxGetFramebuffer(GFX_TOP, e ? GFX_RIGHT : GFX_LEFT, NULL, NULL);
            memcpy(buffer, backdrop[e], TOP_BYTES * across);
            shade(buffer, left, top, width, height, panel, 232);
            fill(buffer, left, top, width, 2, edge);
            fill(buffer, left, top + height - 2, width, 2, edge);
            fill(buffer, left, top, 2, height, edge);
            fill(buffer, left + width - 2, top, 2, height, edge);
            /* The title: closer letters for a long one, and over the middle without the font's empty columns. */
            spaced(buffer, left + (width - step * letters + step - 12) / 2 - 4, top + 10, 2, step, page->title, gold, &black);
            fill(buffer, left + 12, top + 32, width - 24, 1, edge);
            for (i = first; i < first + rows; i++) {
                int y = top + 42 + (i - first) * 18;
                Colour ink = page->dimmed >> i & 1 ? dim : i == selected ? bright : plain;
                if (i == selected) fill(buffer, left + 8, y - 4, width - 16, 16, bar);
                text(buffer, left + 16, y, 1, page->labels[i], ink, NULL);
                text(buffer, left + width - 16 - 8 * port_3ds_letters(page->values[i]), y, 1, page->values[i], ink, NULL);
            }
            for (k = 0; k < 4; k++) { /* triangles of rows 1, 3, 5, 7 pixels wide */
                int x = left + width / 2 - k;
                if (first > 0) fill(buffer, x, top + 34 + k, 2 * k + 1, 1, gold);                  /* up */
                if (first + rows < count) fill(buffer, x, top + 43 + 18 * rows - k, 2 * k + 1, 1, gold); /* down */
            }
            text(buffer, left + (width - 8 * port_3ds_letters(page->help)) / 2, top + height - 30, 1, page->help, dim, NULL);
            if (page->note)
                text(buffer, left + (width - 8 * port_3ds_letters(page->note)) / 2, top + height - 16, 1, page->note, dim, NULL);
            GSPGPU_FlushDataCache(buffer, TOP_BYTES * across);
        }
        gfxScreenSwapBuffers(GFX_TOP, backdrop_eyes == 2);
        gspWaitForVBlank();
    }
}

void port_3ds_modal_end(void)
{
    int e;
    for (e = 0; e < 2; e++) {
        free(backdrop[e]);
        backdrop[e] = NULL;
    }
    port_3ds_overlay_restart();
}
