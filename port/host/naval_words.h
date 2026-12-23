/* What the naval battles' screens say of pieces, orders and states, and the picture each goes by. */
#ifndef NAVAL_WORDS_H
#define NAVAL_WORDS_H

#include "naval_gear.h"
#include "naval_ui.h"

/* naval_screen.c: the game's names, once the title has read them; "" before. */
const char *naval_ship_name(int ship);
const char *naval_great_name(int ship); /* its great cannon's */
const char *naval_piece_name(int piece, int ship);

extern const char *const naval_phase_names[NAVAL_PHASES];
const char *naval_state_name(int state);  /* in the ship that has it */
const char *naval_state_icon(int state);  /* 14x14 */
const char *naval_piece_icon(int piece);  /* 18x18, or a moon's stone of 24x24 */
const char *naval_weapon_icon(int kind, int small);
/* The picture of an order: 30x30, or 18x18. */
const char *naval_order_icon(const NavalShip *ship, int kind, int what, int small);

/* What a thing does, in at most 20 letters: "+1200 hull". `ship` carries it; `phase` is NULL or what its harm would be. */
void naval_thing_words(const NavalShip *ship, const NavalThing *thing, int32_t harm, char out[32]);
/* A piece in a line of figures (at most 44 letters), on a ship that has the rest of `fit` (NULL: nothing); and in a
 * sentence or two of the port's own. */
void naval_piece_figures(int ship, const NavalFit *with, int piece, char out[64]);
#define NAVAL_STORY 320
void naval_piece_story(int ship, int piece, char out[NAVAL_STORY]);

#endif
