/* The two screens of "Naval Battles" handed to the game and to the bottom screen (naval_menu.h makes them): what the
 * game's title calls, and what the bottom screen shows from the option to the end of a match. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "bottom_map.h"
#include "naval_battle.h"
#include "naval_menu.h"
#include "naval_session.h"
#include "naval_ships.h"
#include "port_host.h"

#define PAD_STATE 0x80311A60u /* lbl_80311A60[0]: where the first controller's state is */

static char ship_names[NAVAL_SHIPS][17], weapon_names[NAVAL_SHIPS][NAVAL_WEAPONS][17];
static struct {
    int menu;      /* its screens are shown */
    int table;     /* the captain's table is */
    uint32_t held; /* the pad's buttons at the last step */
    uint8_t *top;  /* the top screen's picture */
    uint32_t stamp;
    int due;       /* the bottom picture is to be drawn */
} n;

int port_naval_offered(void) { return port_setting_number("SOAL_NAVAL_MENU", 1) != 0; }

int port_naval_returns(void)
{
    NavalStage stage = naval_session_stage();
    return port_naval_offered() && (stage == NAVAL_STAGE_OVER || stage == NAVAL_STAGE_BROKEN);
}

int port_naval_class(int ship, int what)
{
    return ship >= 0 && ship < NAVAL_SHIPS && what == NAVAL_ASK_DEFINITION ? naval_classes[ship].definition : 0;
}

int port_naval_class_slot(int ship, int weapon)
{
    const NavalWeapon *w = ship >= 0 && ship < NAVAL_SHIPS && weapon >= 0 && weapon < NAVAL_WEAPONS ? &naval_classes[ship].fair.weapon[weapon] : NULL;
    return w && w->kind != NAVAL_NO_WEAPON ? w->slot : -1;
}

void port_naval_name(int ship, int weapon, const char *name)
{
    if (ship < 0 || ship >= NAVAL_SHIPS || weapon >= NAVAL_WEAPONS) return;
    snprintf(weapon < 0 ? ship_names[ship] : weapon_names[ship][weapon], 17, "%.16s", name);
}

const char *naval_ship_name(int ship) { return ship >= 0 && ship < NAVAL_SHIPS ? ship_names[ship] : ""; }

const char *naval_weapon_name(int ship, int weapon)
{
    return ship >= 0 && ship < NAVAL_SHIPS && weapon >= 0 && weapon < NAVAL_WEAPONS ? weapon_names[ship][weapon] : "";
}

/* -- what the captain does ------------------------------------------------------------------------------ */

/* SOAL_TOUCH=FIRST-LAST:X,Y;... for tests, as the flight chart's (bottom_map.c). */
static int scripted_stylus(NavalInput *in)
{
    static const char *next;
    static unsigned first, last;
    static int x, y;

    if (!next) next = port_setting("SOAL_TOUCH", "");
    while (port_frame > last && *next) {
        int used = 0;
        if (sscanf(next, " %u-%u:%d,%d%n", &first, &last, &x, &y, &used) != 4) { next = ""; break; }
        next += used;
        while (*next == ';' || *next == ' ') next++;
    }
    if (!last || port_frame < first || port_frame > last) return 0;
    in->down = 1, in->x = x, in->y = y;
    return 1;
}

static void read_input(NavalInput *in)
{
    const uint8_t *at = port_ram(PAD_STATE, 4), *state = at ? port_ram(be32(at), 4) : NULL;
    uint32_t held = state ? be32(state) & 0x1FFF : 0;

    memset(in, 0, sizeof *in);
    in->held = held;
    in->pressed = held & ~n.held;
    n.held = held;
    if (!scripted_stylus(in)) port_live_touch(&in->down, &in->x, &in->y);
}

/* -- the menu ------------------------------------------------------------------------------------------- */

void port_naval_menu_open(void)
{
    if (!n.top) n.top = malloc(400 * 240 * 3);
    if (!n.top) port_fatal("naval: no memory for the menu");
    n.menu = 1;
    n.table = 0;
    n.held = ~0u; /* what is held from before opens nothing */
    naval_canvas_read();
    n.due = 1;
    naval_menu_open();
    port_game_begun(1); /* the bottom screen lit */
}

int port_naval_menu_step(void)
{
    NavalInput in;
    NavalMenuNext next;

#ifndef __3DS__
    {   /* SOAL_NAVAL_PACE=1, for tests without a window: the menus at the display's pace, since the other captain and the
         * relay keep the clock's time */
        static int pace = -1;
        if (pace < 0) pace = port_setting_number("SOAL_NAVAL_PACE", 0) != 0;
        if (pace) usleep(30000);
    }
#endif
    read_input(&in);
    next = naval_menu_step(&in, port_naval_now());
    if (next == NAVAL_MENU_SAILS) return NAVAL_NEXT_BATTLE;
    return next == NAVAL_MENU_LEAVES ? NAVAL_NEXT_TITLE : NAVAL_NEXT_STAYS;
}

int port_naval_menu_picture(uint8_t *texture)
{
    NavalCanvas c;
    int changed;

    if (!naval_canvas_ready() || !(changed = naval_menu_changed())) return 0;
    naval_canvas_rows(&c, n.top, 400, 240);
    naval_menu_top(&c);
    naval_to_texture(n.top, 400, 240, texture, ++n.stamp * 2654435761u);
    if (changed == 1) n.due = 1; /* else only the top screen moves */
    return 1;
}

void port_naval_menu_close(void)
{
    free(n.top);
    n.top = NULL;
    n.menu = 0;
}

/* None until the menu's own files are read: the game looks its bank up on its own thread, which would wait for that read. */
int port_naval_song(void)
{
    return naval_canvas_ready() ? (int)port_setting_number("SOAL_NAVAL_SONG", naval_menu_song()) : 0;
}

int port_naval_sound(void) { return n.menu ? naval_menu_sound() : n.table ? naval_table_sound() : NAVAL_SOUND_NONE; }

/* -- the captains' plates over the battle -------------------------------------------------------------------- */

enum { PLATES_W = 2 * NAVAL_PLATE_WIDTH, PLATES_DOWN = 12 };
static uint8_t plates[PLATES_W * NAVAL_PLATE_HEIGHT * 3];

int port_naval_plates(void)
{
    static int down;
    NavalStage stage = naval_session_stage();
    int planning = n.table && naval_session_table_open() && (stage == NAVAL_STAGE_PLANNING || stage == NAVAL_STAGE_SEALED);

    if (planning && down < PLATES_DOWN) down++;
    if (!planning && down > 0) down--;
    if (!n.table) down = 0;
    return down;
}

static void plate(NavalCanvas *c, int x, int side, const char *name, int sealed)
{
    const NavalMatch *match = naval_session_match();
    int hull = match->side[side].hull, most = match->side[side].ship.hull;

    naval_put(c, "nameplate", x, 0);
    naval_text(c, x + 19, 9, name, side == naval_session_side() ? 0x9CF0A0 : 0xFFA088, 0);
    if (sealed) naval_put(c, "sign-check", x + NAVAL_PLATE_WIDTH - 40, 5);
    naval_bar(c, x + 10, 25, 92, 9, hull, most, hull * 4 > most ? 0x38C040 : 0xE04020);
    naval_number(c, x + NAVAL_PLATE_WIDTH - 10, 24, hull, NAVAL_CREAM, NAVAL_RIGHT);
}

int port_naval_plates_picture(uint8_t *texture)
{
    static uint32_t drawn;
    const NavalMatch *match = naval_session_match();
    int me = naval_session_side(), mine = naval_session_stage() == NAVAL_STAGE_SEALED, theirs = naval_session_they_sealed();
    uint32_t now[4], sum = 2166136261u;
    NavalCanvas c;
    int i;

    now[0] = (uint32_t)match->side[0].hull, now[1] = (uint32_t)match->side[1].hull, now[2] = (uint32_t)(mine + theirs * 2 + 4);
    now[3] = (uint32_t)(naval_session_my_ship() * 64 + naval_session_their_ship());
    for (i = 0; i < 4; i++) sum = (sum ^ now[i]) * 16777619u;
    if (!texture) drawn = 0; /* the picture is lost */
    if (!texture || sum == drawn || naval_session_stage() > NAVAL_STAGE_SEALED) return 0; /* a turn's end is seen first */
    drawn = sum;
    naval_canvas_rows(&c, plates, PLATES_W, NAVAL_PLATE_HEIGHT);
    plate(&c, 0, me, naval_session_my_name(), mine);
    plate(&c, NAVAL_PLATE_WIDTH, me ^ 1, naval_session_their_name(), theirs);
    naval_to_texture(plates, PLATES_W, NAVAL_PLATE_HEIGHT, texture, ++n.stamp * 2654435761u);
    return 1;
}

/* -- the bottom screen ---------------------------------------------------------------------------------- */

/* Once a retrace, after the session has gone on (naval_battle.c). */
void naval_screen_frame(int battle, int piloted)
{
    if (battle && !n.table) n.table = 1, n.due = 1, n.held = ~0u, naval_canvas_read(), naval_table_open();
    if (!battle) n.table = 0;
    if (n.table && !n.menu) {
        NavalInput in;
        read_input(&in);
        if (piloted) memset(&in, 0, sizeof in);
        naval_table_step(&in);
        if (naval_table_changed()) n.due = 1;
    }
}

int port_naval_bottom(void)
{
    int due = n.due;
    if (!n.menu && !n.table) return 0;
    if (!naval_canvas_ready()) return 1; /* the menu opens: its letters and portraits are being read */
    n.due = 0;
    return due ? 2 : 1;
}

void port_naval_bottom_draw(uint8_t *columns)
{
    NavalCanvas c;
    naval_canvas_columns(&c, columns, 320, 240);
    if (n.menu) naval_menu_bottom(&c);
    else naval_table_draw(&c);
}

#ifndef __3DS__
void port_sys_owner(char *name, unsigned size)
{
    if (size) name[0] = 0;
}
#endif
