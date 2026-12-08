/* What the port shows of its own on the console's screens:
 * - the bottom screen: one picture and nothing else (port_bottom_picture, made by build_arm.py from
 *   build/art/bottom.png or port/3ds/bottom.png). A run that ends by itself (SOAL_FRAMES) shows its text there instead
 *   (port_3ds_text_screen).
 * - over the game's picture on the top screen: the frames shown a second, in its top left corner (port_3ds_fps, the
 *   debug menu or SOAL_FPS=1), and the debug menu (live_3ds.c), a panel over the last picture darkened while the game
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

#define TICKS_PER_SECOND 268111856ull
#define COLUMN 240                 /* pixels in a column of a screen's buffer */
#define TOP_BYTES (400 * COLUMN * 3) /* in the 400-pixel mode; twice that in the 800-pixel one */

static int across = 1; /* the buffer's columns to a pixel drawn: 2 in the 800-pixel mode */

extern const uint8_t port_bottom_picture[320 * 240 * 3]; /* build_arm.py */

int port_3ds_fps = -1; /* the frames a second shown: 1, 0, or -1 before SOAL_FPS is read */

typedef struct Colour {
    uint8_t r, g, b;
} Colour;

/* -- the bottom screen ------------------------------------------------------------------------------- */

static int text_screen;

void port_3ds_bottom_show(void)
{
    u16 columns = 0, rows = 0;
    u8 *buffer;

    text_screen = 0;
    gfxSetScreenFormat(GFX_BOTTOM, GSP_BGR8_OES);
    gfxSetDoubleBuffering(GFX_BOTTOM, false);
    gfxScreenSwapBuffers(GFX_BOTTOM, false);
    gspWaitForVBlank();
    buffer = gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &columns, &rows);
    if (buffer && columns == COLUMN && rows == 320) {
        memcpy(buffer, port_bottom_picture, sizeof port_bottom_picture);
        GSPGPU_FlushDataCache(buffer, sizeof port_bottom_picture);
    }
}

/* The text console on the bottom screen in the picture's place, from then on (printf writes there). */
void port_3ds_text_screen(void)
{
    if (text_screen) return;
    text_screen = 1;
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

static const u8 *glyph(char c)
{
    const ConsoleFont *font = &consoleGetDefault()->font;
    unsigned index = (unsigned char)c;
    if (index < font->asciiOffset || index - font->asciiOffset >= font->numChars) index = '?';
    return font->gfx + (index - font->asciiOffset) * 8;
}

/* Text at (x, y), its top left corner, each of the font's pixels a square of `scale`; with `outline`, a ring of one
 * pixel in that colour round the letters first. Returns the width drawn. */
static int text(u8 *buffer, int x, int y, int scale, const char *s, Colour c, const Colour *outline)
{
    int pass, start = x;

    for (pass = outline ? 0 : 1; pass < 2; pass++) {
        const char *k;
        for (k = s, x = start; *k; k++, x += 8 * scale) {
            const u8 *g = glyph(*k);
            int row, column;
            for (row = 0; row < 8; row++) {
                for (column = 0; column < 8; column++) {
                    if (!(g[row] & 0x80 >> column)) continue;
                    if (pass) fill(buffer, x + column * scale, y + row * scale, scale, scale, c);
                    else fill(buffer, x + column * scale - 1, y + row * scale - 1, scale + 2, scale + 2, *outline);
                }
            }
        }
    }
    return 8 * scale * (int)strlen(s);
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

/* -- the debug menu ------------------------------------------------------------------------------------ */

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

/* The panel: a title, the items with their values (`selected` marked), a line of help and a note at the foot. */
void port_3ds_modal_draw(const char *title, const char *const *labels, const char *const *values, int count,
                         int selected, const char *help, const char *note)
{
    static const Colour panel = {16, 24, 44}, edge = {196, 152, 64}, gold = {244, 204, 96}, plain = {226, 226, 226},
                        dim = {150, 156, 170}, bar = {44, 74, 132}, bright = {255, 236, 120}, black = {0, 0, 0};
    const int left = 48, top = 44, width = 304, height = 152;
    int e, i, pass;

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
            text(buffer, left + (width - 16 * (int)strlen(title)) / 2, top + 10, 2, title, gold, &black);
            fill(buffer, left + 12, top + 32, width - 24, 1, edge);
            for (i = 0; i < count; i++) {
                int y = top + 42 + i * 18;
                if (i == selected) fill(buffer, left + 8, y - 4, width - 16, 16, bar);
                text(buffer, left + 16, y, 1, labels[i], i == selected ? bright : plain, NULL);
                text(buffer, left + width - 16 - 8 * (int)strlen(values[i]), y, 1, values[i],
                     i == selected ? bright : plain, NULL);
            }
            text(buffer, left + (width - 8 * (int)strlen(help)) / 2, top + height - 30, 1, help, dim, NULL);
            if (note) text(buffer, left + (width - 8 * (int)strlen(note)) / 2, top + height - 16, 1, note, dim, NULL);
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
