/* What the naval battles' screens are made of (docs/naval-battles.md, "The two screens"): things to choose on the bottom
 * screen, by touch and by buttons alike. Host code; the pictures and letters are naval_canvas.h's. */
#ifndef NAVAL_UI_H
#define NAVAL_UI_H

#include "naval_canvas.h"

/* The game's pad (pad.c). */
enum {
    NAVAL_KEY_LEFT = 1, NAVAL_KEY_RIGHT = 2, NAVAL_KEY_DOWN = 4, NAVAL_KEY_UP = 8, NAVAL_KEY_R = 0x20, NAVAL_KEY_L = 0x40,
    NAVAL_KEY_A = 0x100, NAVAL_KEY_B = 0x200, NAVAL_KEY_X = 0x400, NAVAL_KEY_Y = 0x800, NAVAL_KEY_START = 0x1000
};

typedef struct NavalInput {
    uint32_t pressed, held; /* the pad's buttons: just now, and since before */
    int down, x, y;         /* the stylus on the bottom screen */
} NavalInput;

enum { NAVAL_SOUND_NONE = -1, NAVAL_SOUND_MOVE = 0, NAVAL_SOUND_BACK = 1, NAVAL_SOUND_CHOOSE = 2 };

typedef enum NavalStyle {
    NAVAL_PLATE,  /* a gold plate: an icon, a word, a smaller note at its right */
    NAVAL_SQUARE, /* a small one: an icon or a letter */
    NAVAL_BARE    /* drawn by the screen itself */
} NavalStyle;

typedef struct NavalItem {
    int16_t id, x, y, w, h;
    uint8_t style, off, small; /* small: in small letters whatever its room */
    uint8_t shut; /* looks off and is never chosen, but the focus goes there: the other screen says why */
    const char *text, *note, *icon;
} NavalItem;

#define NAVAL_ITEMS 48
typedef struct NavalUi {
    NavalItem item[NAVAL_ITEMS];
    int count;
    int focus;   /* the id the buttons act on */
    int touched; /* the id under the stylus since it came down, -1 none */
    int was_down, repeat;
    int sound;   /* NAVAL_SOUND_: to be played */
} NavalUi;

/* A screen gives its things anew at every step, then asks which was chosen (its id, -1 none). The focus stays with its
 * id; when that has gone it goes to the first thing that can be chosen. */
void naval_ui_clear(NavalUi *ui);
NavalItem *naval_ui_add(NavalUi *ui, int id, NavalStyle style, int x, int y, int w, int h, const char *text);
void naval_ui_alike(NavalUi *ui, int from); /* the plates from this index on: large letters only if they all have the room */
int naval_ui_step(NavalUi *ui, const NavalInput *in);
int naval_ui_lit(const NavalUi *ui, int id); /* it is the one the buttons, or the stylus, are on */
void naval_ui_draw(const NavalUi *ui, NavalCanvas *c);

#define NAVAL_INK 0x1C1208
#define NAVAL_INK_SOFT 0x6A5434
#define NAVAL_CREAM 0xFFF6DC
#define NAVAL_GOLD 0xFFC838

void naval_card(NavalCanvas *c, int x, int y, int w, int h);                /* cloth with stitched edges */
void naval_heading(NavalCanvas *c, int x, int y, const char *text);         /* a cloth label with big letters */
void naval_bar(NavalCanvas *c, int x, int y, int w, int h, int part, int whole, uint32_t rgb);

/* The screens' words, in the language of the game's text (lang.c): English when it has none of them. The translations are
 * port/3ds/naval/words.txt, by the English; tools/naval/words.py makes them part of the program and says which are missing,
 * do not fit or ask for other figures. It finds the English in the sources: what is written in a call of naval_word or in
 * NAVAL_SAYS(), which marks what a table or a function hands to naval_word later. */
const char *naval_word(const char *english) __attribute__((format_arg(1)));
#define NAVAL_SAYS(english) english

#endif
