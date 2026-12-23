/* What the OpenGL renderer (gfx_gl.c) and the window that shows its frames (live.c on Windows, live_sdl.c on Linux)
 * ask of each other. The 3DS has neither: port/3ds/gfx_pica.c and live_3ds.c. */
#ifndef LIVE_GL_H
#define LIVE_GL_H

#include <stdint.h>

/* live_sdl.c has a window here: Linux on a PC, where the headers of SDL2 and OpenGL are. The program is not linked with
 * either library: they are loaded when a window is asked for. Without the headers the port is the headless one. */
#if defined(__linux__) && (defined(__i386__) || defined(__x86_64__)) && !defined(__3DS__)
#if __has_include(<SDL2/SDL.h>) && __has_include(<GL/glcorearb.h>)
#define PORT_LIVE_SDL 1
#endif
#endif

typedef struct LiveBox {
    int x, y, width, height; /* from the window's top left corner */
} LiveBox;

/* Where the two screens are in the window; a bottom screen of no width is not shown. */
typedef struct LiveLayout {
    int width, height; /* the window */
    LiveBox top, bottom;
} LiveLayout;

/* live.c, live_sdl.c */
int port_live_gl_start(void);  /* makes the window's context the thread's own; 0 when it cannot */
void port_live_gl_stop(void);  /* the renderer cannot draw after all: the window shows the software picture */
void *port_live_gl_function(const char *name);
void port_live_gl_swap(void);
void port_live_layout(LiveLayout *layout);
/* The bottom screen's picture (320x240, R G B A, the top row first) and its number, which changes with it. */
const uint8_t *port_live_bottom(unsigned *version);

/* gfx_gl.c: the last frame presented and the bottom screen to the window again, when the game presents none. With
 * `pixels`, what the window shows is also written there (R G B A, the window's width and height, the top row first). */
void gfx_gl_show(uint8_t *pixels);

#endif
