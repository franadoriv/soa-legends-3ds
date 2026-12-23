/* A match of naval_session.c shown by the game's own ship battle (docs/naval-battles.md, "In the game's engine"). The
 * battle's code, compiled for the console's memory, asks for whole numbers only (port/guest/naval_battle.c); "own" is 1
 * for this console's captain and 0 for the other. */
#ifndef NAVAL_BATTLE_H
#define NAVAL_BATTLE_H

#include <stdint.h>

/* What a ship is asked for. */
enum {
    NAVAL_ASK_HULL_MOST, NAVAL_ASK_HULL, NAVAL_ASK_SPIRIT_MOST, NAVAL_ASK_SPIRIT, NAVAL_ASK_SPIRIT_GAIN,
    NAVAL_ASK_DEFENCE, NAVAL_ASK_DODGE, NAVAL_ASK_DEFINITION, /* naval_ships.h's */
    NAVAL_ASK_SCENE, NAVAL_ASK_RIVAL_THERE /* where its model is: the scene's number, and whether it is the rival there */
};
/* What a weapon is asked for. */
enum { NAVAL_ASK_KIND, NAVAL_ASK_COST, NAVAL_ASK_ACCURACY, NAVAL_ASK_SLOT, NAVAL_ASK_POWER };
/* What an act is asked for. */
enum {
    NAVAL_ACT_DONE, NAVAL_ACT_KIND, NAVAL_ACT_WEAPON, NAVAL_ACT_LAUNCHED, NAVAL_ACT_SHOTS, NAVAL_ACT_SPIRIT,
    NAVAL_ACT_REPAIRED, NAVAL_ACT_MY_HULL, NAVAL_ACT_THEIR_HULL, NAVAL_ACT_SPIRIT_BEFORE
};
enum { NAVAL_SHOT_WEAPON, NAVAL_SHOT_RESULT, NAVAL_SHOT_DAMAGE, NAVAL_SHOT_FROM };

/* -- for the game's code -------------------------------------------------------------------------------- */

int port_naval_scene(void);       /* a match's scene is wanted or running, from the title until the title again */
int port_naval_on(void);          /* the match has begun */
void port_naval_open_table(void); /* the battle waits for orders: this captain's clock starts */
int port_naval_turn_ready(void);  /* a turn is there to be shown, or the match is over */
void port_naval_turn_shown(void); /* the turn has been shown whole */
int port_naval_ended(int phase, int acts); /* with `acts` (0 to 2) of this phase seen: 0 the match goes on, 1 won, 2 lost,
                                            * 3 neither */
int port_naval_leaving(void);     /* counts the frames of a scene left without a victory: 1, 2... */
void port_naval_left(void);       /* the battle's scene has ended */
int port_naval_ship(int own, int what);
int port_naval_arena(void);       /* the number of the scene the match is fought in */
int port_naval_weapon(int own, int weapon, int what);
int port_naval_phases(void);      /* played in the turn shown */
int port_naval_first(int phase);  /* 1 this captain's ship acts first, 0 the other's */
int port_naval_act(int phase, int own, int what);
int port_naval_shot(int phase, int own, int index, int what);

/* The title's third option and what it opens (port/guest/naval/naval_screen.c): its two screens are made by
 * naval_menu.c. */
enum { NAVAL_NEXT_STAYS, NAVAL_NEXT_TITLE, NAVAL_NEXT_BATTLE };
int port_naval_offered(void);     /* the title shows the option */
int port_naval_returns(void);     /* a match has ended: the title opens its result instead of itself */
int port_naval_class(int ship, int what);        /* naval_ships.h's table: NAVAL_ASK_DEFINITION */
int port_naval_class_slot(int ship, int weapon); /* the game's number of its weapon, -1 none */
void port_naval_name(int ship, int weapon, const char *name); /* the game's names; `weapon` NavalShip's, -1 the ship's own */
void port_naval_menu_open(void);
void port_naval_sail(void);       /* the battle's scene is asked for */
int port_naval_menu_step(void);   /* once a frame of the title: NAVAL_NEXT_ */
int port_naval_menu_picture(uint8_t *texture); /* a new picture of the top screen, 512x256 texels of R5G6B5: 0 none */
void port_naval_menu_close(void);
/* The two captains' plates over the battle while they plan: name, hull, whether the orders are in. */
enum { NAVAL_PLATE_WIDTH = 152, NAVAL_PLATE_HEIGHT = 44 };
int port_naval_plates(void);                     /* once a frame: how far they have come down, 0 (none) to 12 */
int port_naval_plates_picture(uint8_t *texture); /* both, the other captain's from column 156 of a texture 512x64: 0 as it was */
int port_naval_sound(void);       /* the sound the screens ask for, once: -1 none */
int port_naval_song(void);        /* the music of the screen shown: NNN of the disc's bank m0NNN, 0 not yet */

/* -- for the rest of the program ------------------------------------------------------------------------ */

void port_naval_frame(void);      /* once a retrace, on the game's thread */
uint32_t port_naval_now(void);    /* the session's clock, in milliseconds */

#endif
