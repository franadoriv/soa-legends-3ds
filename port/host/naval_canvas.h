/* Drawing for the naval battles' screens (docs/naval-battles.md, "Look"): pictures of the port's own
 * (port/3ds/naval/, made part of the program by tools/build/build.py), plates that stretch, and the game's two letters.
 * Host code; every screen is drawn into a picture of B, G, R bytes. */
#ifndef NAVAL_CANVAS_H
#define NAVAL_CANVAS_H

#include <stdint.h>

typedef struct NavalPicture {
    const char *name;
    int16_t w, h;
    uint8_t channels; /* 3: R G B; 4: R G B A, the alpha not multiplied in */
    const uint8_t *pixels;
} NavalPicture;

typedef struct NavalCanvas {
    uint8_t *base; /* the pixel (0, 0) */
    int w, h;
    int dx, dy;    /* bytes to the next pixel right and down */
    int left, top, right, bottom; /* what may be drawn on */
} NavalCanvas;

/* A picture of rows from the top (the top screen's), and one as the 3DS's screens hold it: columns from the left, each
 * from the bottom up (the bottom screen's). */
void naval_canvas_rows(NavalCanvas *c, uint8_t *pixels, int w, int h);
void naval_canvas_columns(NavalCanvas *c, uint8_t *pixels, int w, int h);
void naval_clip(NavalCanvas *c, int x, int y, int w, int h);
void naval_clip_none(NavalCanvas *c);

const NavalPicture *naval_picture(const char *name); /* NULL when there is none */

enum { NAVAL_MIRROR = 1, NAVAL_SILHOUETTE = 2, NAVAL_GREY = 4, NAVAL_FLIP = 8 };
void naval_draw(NavalCanvas *c, const NavalPicture *picture, int x, int y, int alpha, int how);
void naval_put(NavalCanvas *c, const char *name, int x, int y);
/* The picture made smaller to fit in w x h, in its middle. */
void naval_draw_within(NavalCanvas *c, const NavalPicture *picture, int x, int y, int w, int h);
/* The picture stretched over w x h, but for its edges of l, t, r and b pixels. */
void naval_stretch(NavalCanvas *c, const char *name, int x, int y, int w, int h, int l, int t, int r, int b, int alpha);
void naval_fill(NavalCanvas *c, int x, int y, int w, int h, uint32_t rgb, int alpha);
void naval_outline(NavalCanvas *c, int x, int y, int w, int h, uint32_t rgb);

/* The small letters are 6x12 (the port's own, font_port.c), the big ones 12x24 (the game's, from the disc). */
enum { NAVAL_SMALL = 0, NAVAL_BIG = 1, NAVAL_CENTRE = 2, NAVAL_RIGHT = 4, NAVAL_SHADOW = 8 };
int naval_text_width(const char *text, int how);
void naval_text(NavalCanvas *c, int x, int y, const char *text, uint32_t rgb, int how);
void naval_number(NavalCanvas *c, int x, int y, int value, uint32_t rgb, int how);
/* Text broken at its spaces into lines of at most w pixels; the height it took. */
int naval_paragraph_lines(int w, const char *text); /* how many, in small letters */
int naval_paragraph(NavalCanvas *c, int x, int y, int w, const char *text, uint32_t rgb, int how);

/* The files these need, begun to be read (the first drawing does it too), and whether they are. */
void naval_canvas_read(void);
int naval_canvas_ready(void);

/* The ships' portraits (tools/naval/portraits.py, from the player's disc): the class's, large or small; NULL without
 * the file or until it is read. */
const NavalPicture *naval_portrait(int ship, int large);

/* A picture of w x h (multiples of 4) as the game draws it: R5G6B5 in a texture 512 wide, from its column 4 on. */
void naval_to_texture(const uint8_t *rows, int w, int h, uint8_t *texture, uint32_t stamp);

#endif
