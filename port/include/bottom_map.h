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
} BottomMap;

extern const uint8_t port_bottom_picture[320 * 240 * 3];
void port_bottom_touch(int x, int y);
int port_altitude_margin(void);
void port_bottom_frame(void);
int port_bottom_enabled(void);
int port_bottom_on_sky(void);
void port_bottom_enable(int on);
/* One bit per eight vertical pixels, starting at the top of each column. */
typedef struct { uint32_t columns[320]; } BottomDamage;
const BottomDamage *port_bottom_damage(void);
const uint8_t *port_bottom_compose(const BottomMap *flight);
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
unsigned port_3ds_split_bucket(const char *name);
#endif

#endif
