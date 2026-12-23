#ifndef BOTTOM_MAP_H
#define BOTTOM_MAP_H

#include <stdint.h>

/* Positions between paints keep area and hover transitions on the game clock. */
typedef struct {
    uint32_t tick;
    float x, z;
    int cursor_x, cursor_y;
} BottomStep;

/* One sample of controlled flight. Only the game's thread reads game memory. */
typedef struct {
    uint32_t mode, variant, places, cells[6];
    float x, z;
    uint32_t heading, altitude, hud, tick;
    int cursor_x, cursor_y; /* zero follows the ship */
    unsigned skipped;
    BottomStep path[6];
    /* A field's minimap instead (bottom_minimap.c; variant BOTTOM_MINIMAP): the pictures the game thread staged, and
     * the arrow, the marker and the trail's dots in the map's pixels (0 to 128 from its top left). */
    uint32_t minimap;            /* the staged pictures' version, 0 for the flight chart */
    float arrow_x, arrow_y, marker_x, marker_y;
    uint32_t arrow_angle, marker_colour, dots;
    float dot_x[4], dot_y[4];
    uint32_t dot_colour[4];
} BottomMap;
#define BOTTOM_MINIMAP 0x100u /* BottomMap.variant of a field's minimap */

extern const uint8_t port_bottom_picture[320 * 240 * 3];
void port_bottom_touch(int x, int y);
int port_altitude_margin(void);
void port_bottom_frame(void);
int port_bottom_enabled(void);
int port_bottom_on_sky(void);
void port_bottom_enable(int on);
/* bottom_minimap.c: the field's minimap below, a switch of its own (SOAL_BOTTOM_MINIMAP) */
int port_minimap_enabled(void);
void port_minimap_enable(int on);
/* The bottom screen is lit only while a game is played: from a new game or a loaded save (title.c) until the title
 * comes back. port_bottom_lit says whether it should be lit now. */
void port_game_begun(int begun);
int port_bottom_lit(void);
/* One bit per eight vertical pixels, starting at the top of each column. */
typedef struct { uint32_t columns[320]; } BottomDamage;
const BottomDamage *port_bottom_damage(void);
const uint8_t *port_bottom_compose(const BottomMap *flight);
/* bottom_minimap.c: a field's minimap (the game thread's sample, the worker's picture and its damage) */
int port_minimap_sample(BottomMap *s);
int port_minimap_due(const BottomMap *now, const BottomMap *last);
const uint8_t *port_minimap_compose(const BottomMap *s, BottomDamage *damage);
/* naval_screen.c: the naval battles' own picture in the bottom screen's place. 0 none, 1 as it was, 2 to be drawn: into
 * 320x240 in the 3DS's order, as below. */
int port_naval_bottom(void);
void port_naval_bottom_draw(uint8_t *columns);
#ifndef __3DS__
/* The bottom screen's picture now, for a window (live_sdl.c): 320x240 in the 3DS's order, columns from left to right,
 * each from the bottom up, B G R; NULL while the screen is dark. Changed in place. */
const uint8_t *port_bottom_shown(void);
#endif
#ifdef __3DS__
int port_sky_frame(void);
void port_bottom_suspend(void);
void port_3ds_bottom_start(void);
int port_3ds_bottom_stopping(void);
void port_3ds_bottom_join(void);
void port_3ds_bottom_stop(void);
void port_3ds_bottom_timer(void);
void port_3ds_end_without_cleanup(void) __attribute__((noreturn));
int port_dvd_idle_step(void (*step)(void));
int port_dvd_idle_busy(void);
void port_3ds_bottom_submit(const BottomMap *flight);
/* A picture made by the game's thread: where to draw it whole (NULL: no memory), then to be shown. */
uint8_t *port_3ds_bottom_canvas(void);
void port_3ds_bottom_submit_canvas(void);
void port_3ds_bottom_light(int on); /* the bottom screen's backlight, as port_bottom_lit says (screens_3ds.c) */
void port_3ds_bottom_light_end(void); /* lit again for what comes after the program */
const uint8_t *port_3ds_bottom_front(void); /* the bottom screen's buffer last shown (remote_3ds.c's shots) */
unsigned port_3ds_split_bucket(const char *name);
#endif

#endif
