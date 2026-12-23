/* The screens of "Naval Battles" from the title's option to the battle, and after it (docs/naval-battles.md, "Flow"),
 * and the captain's table while a battle runs. Host code: what the pad and the stylus say comes in, two pictures go
 * out. */
#ifndef NAVAL_MENU_H
#define NAVAL_MENU_H

#include "naval_ui.h"
#include "naval_rules.h"

typedef enum NavalMenuNext { NAVAL_MENU_STAYS, NAVAL_MENU_LEAVES /* to the title */, NAVAL_MENU_SAILS /* to the battle */ } NavalMenuNext;

void naval_menu_open(void); /* from the title, or after a match: the session says which */
NavalMenuNext naval_menu_step(const NavalInput *in, uint32_t now_ms);
int naval_menu_song(void);    /* the music for the screen shown: port_naval_song */
int naval_menu_changed(void); /* since this was last asked: 1 both pictures are to be drawn again, 2 only the top one, 0 none */
void naval_menu_top(NavalCanvas *c);
void naval_menu_bottom(NavalCanvas *c);
int naval_menu_sound(void); /* the sound to be played, once: naval_ui.h's */

/* The captain's table (naval_table.c), on the bottom screen while a match's battle is shown. */
void naval_table_open(void);
void naval_table_step(const NavalInput *in);
int naval_table_changed(void);
void naval_table_draw(NavalCanvas *c);
int naval_table_sound(void);
/* How far the turn shown has come: the phases, and the acts of the one now, that have been seen whole. */
void naval_table_seen(int phase, int acts);

/* naval_battle.c */
const char *naval_ship_name(int ship);
const char *naval_weapon_name(int ship, int weapon); /* `weapon`: NavalShip's */
void naval_battle_prepare(int practice);             /* before the session starts */
void naval_battle_ship(int id, int free_battle, NavalShip *ship);

/* naval_screen.c, once a retrace: a match's battle is shown (else the menus, or nothing); `piloted`: a planner gives the
 * orders, for tests. */
void naval_screen_frame(int battle, int piloted);

/* The quick phrases, shared by the dock and the table. */
const char *naval_phrase(int phrase);

/* A captain's name when the saved game or the settings give none: the console's owner (3DS), else "Captain". */
void port_sys_owner(char *name, unsigned size);

#endif
