/* A match shown by the game's own ship battle: naval_battle.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "naval_battle.h"
#include "naval_link.h"
#include "naval_menu.h"
#include "naval_session.h"

static struct {
    int scene;     /* port_naval_scene */
    int leaving;   /* frames since the battle's scene began to darken */
    int practice;
    int pilot;     /* SOAL_NAVAL_PILOT: a planner of that skill gives this captain's orders; -1 none */
    uint32_t luck;
} b = {0, 0, 0, -1, 1};

static int mine(void) { return naval_session_side(); }
static int side(int own) { return own ? mine() : mine() ^ 1; }

uint32_t port_naval_now(void)
{
    /* Practice keeps the game's time, so that the same input gives the same match; two consoles keep the real one. */
    return b.practice ? (uint32_t)((uint64_t)port_frame * 1001 / 60) : (uint32_t)(uint64_t)(port_sys_seconds() * 1000.0);
}

int port_naval_scene(void) { return b.scene; }

int port_naval_on(void)
{
    NavalStage stage = naval_session_stage();
    return b.scene && stage >= NAVAL_STAGE_PLANNING;
}

void port_naval_open_table(void) { naval_session_open_table(); }

int port_naval_turn_ready(void)
{
    return naval_session_stage() >= NAVAL_STAGE_SHOWING;
}

void port_naval_turn_shown(void) { naval_session_shown(); }

void naval_battle_prepare(int practice) { b.practice = practice; }

void port_naval_sail(void)
{
    b.scene = 1;
    b.leaving = 0;
}

int port_naval_ended(int phase, int acts)
{
    const NavalMatch *match = naval_session_match();
    const NavalTurn *turn = naval_session_turn();
    NavalStage stage = naval_session_stage();

    naval_table_seen(phase, acts);
    if (stage == NAVAL_STAGE_BROKEN) return 3;
    if (stage != NAVAL_STAGE_OVER) {
        if (stage != NAVAL_STAGE_SHOWING || !match->end) return 0;
        if (match->end != NAVAL_SUNK) { /* the last turn there is: all of it is seen */
            if (phase < turn->phases - 1 || acts < 2) return 0;
        } else if (phase < turn->phases - 1 || (acts < 2 && (!acts || turn->act[phase][turn->wind[phase].first ^ 1].done))) return 0;
    }
    if (match->end == NAVAL_DRAW || !match->end) return 3;
    return match->winner == mine() ? 1 : 2;
}

int port_naval_leaving(void) { return ++b.leaving; }

void port_naval_left(void)
{
    if (naval_session_stage() == NAVAL_STAGE_SHOWING) naval_session_shown();
    b.scene = b.leaving = 0;
    port_log("naval: the battle is left at retrace %u, stage %d", port_frame, naval_session_stage());
}

static const NavalClass *class_of(int own)
{
    int id = naval_session_match()->side[side(own)].ship.id;
    return &naval_classes[id < NAVAL_SHIPS ? id : 0];
}

int port_naval_arena(void) { return naval_arena(naval_session_match()->seed[0], class_of(1)->great); }

int port_naval_ship(int own, int what)
{
    const NavalSide *ship = &naval_session_match()->side[side(own)];

    if (naval_session_stage() == NAVAL_STAGE_SHOWING) ship = &naval_session_before()->side[side(own)];
    switch (what) {
    case NAVAL_ASK_HULL_MOST: return ship->ship.hull;
    case NAVAL_ASK_HULL: return ship->hull;
    case NAVAL_ASK_SPIRIT_MOST: return ship->ship.spirit_most;
    case NAVAL_ASK_SPIRIT: return ship->spirit;
    case NAVAL_ASK_SPIRIT_GAIN: return ship->ship.spirit_gain;
    case NAVAL_ASK_DEFENCE: return ship->ship.defence;
    case NAVAL_ASK_DODGE: return ship->ship.dodge;
    case NAVAL_ASK_DEFINITION: return class_of(own)->definition;
    case NAVAL_ASK_SCENE: return atoi(class_of(own)->scene);
    case NAVAL_ASK_RIVAL_THERE: return class_of(own)->rival_there;
    default: return 0;
    }
}

int port_naval_weapon(int own, int weapon, int what)
{
    const NavalWeapon *w;

    if (weapon < 0 || weapon >= NAVAL_WEAPONS) return what == NAVAL_ASK_KIND ? -1 : 0;
    w = &naval_session_match()->side[side(own)].ship.weapon[weapon];
    switch (what) {
    case NAVAL_ASK_KIND: return w->kind == NAVAL_NO_WEAPON ? -1 : w->kind;
    case NAVAL_ASK_COST: return w->cost;
    case NAVAL_ASK_ACCURACY: return w->accuracy == 255 ? -1 : w->accuracy;
    case NAVAL_ASK_SLOT: return w->slot;
    case NAVAL_ASK_POWER: return w->power;
    default: return 0;
    }
}

static const NavalTurn *shown_turn(void)
{
    /* After a surrender, or once the last turn is over, there is nothing more to show. */
    return naval_session_stage() == NAVAL_STAGE_SHOWING ? naval_session_turn() : NULL;
}

int port_naval_phases(void)
{
    const NavalTurn *turn = shown_turn();
    return turn ? turn->phases : 0;
}

int port_naval_first(int phase)
{
    const NavalTurn *turn = shown_turn();
    return !turn || phase < 0 || phase >= NAVAL_PHASES || turn->wind[phase].first == mine();
}

int port_naval_act(int phase, int own, int what)
{
    const NavalTurn *turn = shown_turn();
    const NavalAct *act;
    int before, i;

    if (!turn || phase < 0 || phase >= turn->phases) return 0;
    act = &turn->act[phase][side(own)];
    switch (what) {
    case NAVAL_ACT_DONE: return act->done;
    case NAVAL_ACT_KIND: return act->kind;
    case NAVAL_ACT_WEAPON: return act->weapon;
    case NAVAL_ACT_LAUNCHED: return act->launched;
    case NAVAL_ACT_SHOTS: return act->shots;
    case NAVAL_ACT_SPIRIT: return act->spirit;
    case NAVAL_ACT_REPAIRED: return act->repaired;
    case NAVAL_ACT_MY_HULL: return act->hull[mine()];
    case NAVAL_ACT_THEIR_HULL: return act->hull[mine() ^ 1];
    case NAVAL_ACT_SPIRIT_BEFORE:
        before = naval_session_before()->side[side(own)].spirit;
        for (i = 0; i < phase; i++) before += turn->act[i][side(own)].spirit;
        return before;
    default: return 0;
    }
}

int port_naval_shot(int phase, int own, int index, int what)
{
    const NavalTurn *turn = shown_turn();
    const NavalShot *shot;

    if (!turn || phase < 0 || phase >= turn->phases || index < 0 || index >= turn->act[phase][side(own)].shots) return 0;
    shot = &turn->act[phase][side(own)].shot[index];
    switch (what) {
    case NAVAL_SHOT_WEAPON: return shot->weapon;
    case NAVAL_SHOT_RESULT: return shot->result;
    case NAVAL_SHOT_DAMAGE: return shot->damage;
    case NAVAL_SHOT_FROM: return shot->from;
    default: return 0;
    }
}

/* -- testing: a match without the menus ----------------------------------------------------------------- */

/* SOAL_NAVAL=practice, or host or a code to join over SOAL_NAVAL_WAY=room|direct|local; SOAL_NAVAL_SHIPS=MINE[,THEIRS];
 * SOAL_NAVAL_PILOT=SKILL gives this captain's orders; SOAL_NAVAL_SEED=N the same luck every time (practice);
 * SOAL_NAVAL_HULL=PERCENT of the hulls (the same on both consoles). With SOAL_SCENE, whose start it waits for. */
static void log_turn(void)
{
    static const char *const kinds[] = {"focus", "guard", "repair", "fire"};
    static const char *const results[] = {"miss", "hit", "critical"};
    const NavalTurn *turn = naval_session_turn();
    const NavalMatch *match = naval_session_match();
    uint8_t digest[32];
    int phase, own, i;

    for (phase = 0; phase < turn->phases; phase++) {
        for (own = 1; own >= 0; own--) {
            const NavalAct *act = &turn->act[phase][side(own)];
            char shots[160];
            size_t used = 0;
            shots[0] = 0;
            for (i = 0; i < act->shots; i++)
                used += (size_t)snprintf(shots + used, sizeof shots - used, " %d:%s:%d", act->shot[i].weapon,
                                         results[act->shot[i].result], (int)act->shot[i].damage);
            port_log("naval: turn %d phase %d %s%s: %s %d spirit %d%s%s", naval_session_before()->turn, phase + 1,
                     own ? "mine" : "theirs", turn->wind[phase].first == side(own) ? " first" : "",
                     act->done ? kinds[act->kind] : "sunk", act->weapon, act->spirit, act->launched > NAVAL_PHASES ? " torpedo away for the next turn" : act->launched ? " torpedo away" : "", shots);
        }
    }
    naval_match_digest(match, digest);
    port_log("naval: after turn %d the hulls are %d and %d; end %d winner %d; state %02x%02x%02x%02x", naval_session_before()->turn,
             (int)match->side[mine()].hull, (int)match->side[mine() ^ 1].hull, match->end, match->winner, digest[0], digest[1],
             digest[2], digest[3]);
}

void naval_battle_ship(int id, int free_battle, NavalShip *ship)
{
    (void)free_battle; /* the game's own figures: not read yet */
    naval_fair_ship(id, ship);
    ship->hull = ship->hull * (int)port_setting_number("SOAL_NAVAL_HULL", 100) / 100; /* testing: a short match */
}

static void testing(void)
{
    static const char *how;
    static int begun, searching, last_stage = -1;
    static uint32_t first_at, tried_at;
    static int ships[2] = {0, 2};
    NavalStage stage;

    if (!how) {
        const char *list = port_setting("SOAL_NAVAL_SHIPS", "0,2");
        how = port_setting("SOAL_NAVAL", "");
        b.pilot = (int)port_setting_number("SOAL_NAVAL_PILOT", -1);
        naval_session_test_seed = (uint32_t)port_setting_number("SOAL_NAVAL_SEED", 0);
        ships[0] = atoi(list);
        if (strchr(list, ',')) ships[1] = atoi(strchr(list, ',') + 1);
    }
    if (!how[0]) {
        /* SOAL_NAVAL_TELL=1: the code the menus show, in the log (a direct one holds the console's address) */
        static char shown[32];
        const char *code = naval_link_code();
        if (code[0] && strcmp(shown, code) && port_setting_number("SOAL_NAVAL_TELL", 0)) {
            snprintf(shown, sizeof shown, "%s", code);
            port_log("naval: the room's code is %s", code);
        }
        return;
    }
    if (!begun) {
        begun = 1;
        tried_at = port_naval_now();
        if (!first_at) first_at = tried_at | 1;
        b.scene = 1;
        b.practice = !strcmp(how, "practice");
        if (!b.practice) {
            const char *way = port_setting("SOAL_NAVAL_WAY", "room");
            NavalWay by = !strcmp(way, "direct") ? NAVAL_WAY_DIRECT : !strcmp(way, "local") ? NAVAL_WAY_LOCAL : NAVAL_WAY_ROOM;
            naval_link_services(port_setting("SOAL_NAVAL_RELAY", NULL), port_setting("SOAL_NAVAL_STUN", NULL));
            if (!strcmp(how, "host")) naval_link_host(by, port_setting("SOAL_NAVAL_NAME", "Host"), port_naval_now());
            else if (by == NAVAL_WAY_LOCAL) searching = naval_link_search(port_naval_now());
            else naval_link_join(by, how, port_setting("SOAL_NAVAL_NAME", "Guest"), port_naval_now());
        }
        b.luck = port_naval_now() | 1;
        if (b.practice) naval_session_start("Captain", 1, 2, naval_battle_ship, port_naval_now());
    }
    if (!b.practice && naval_session_stage() == NAVAL_STAGE_NONE) {
        static char told[32];
        naval_link_poll(port_naval_now());
        if (searching) {
            NavalNear near[NAVAL_NEAR_MOST]; /* local: the first captain found */
            if (naval_link_near(near) > 0) searching = !naval_link_join_near(near[0].id, port_setting("SOAL_NAVAL_NAME", "Guest"), port_naval_now());
        }
        if (naval_link_code()[0] && strcmp(told, naval_link_code())) {
            snprintf(told, sizeof told, "%s", naval_link_code());
            port_log("naval: the room's code is %s", told);
        }
        if (naval_link_state() == NAVAL_LINK_FAILED) {
            /* a console just started can still be waiting for its Wi-Fi: asked again each second, for half a minute */
            if (naval_link_problem() != NAVAL_PROBLEM_NO_NETWORK || port_naval_now() - first_at > 30000)
                port_fatal("naval: no link, problem %d", naval_link_problem());
            if (port_naval_now() - tried_at >= 1000) begun = 0;
            return;
        }
        if (naval_link_state() != NAVAL_LINK_LINKED) return;
        naval_session_start(port_setting("SOAL_NAVAL_NAME", "Captain"), 0, 2, naval_battle_ship, port_naval_now());
    }
    stage = naval_session_stage();
    if ((int)stage != last_stage) port_log("naval: stage %d at retrace %u", stage, port_frame);
    last_stage = (int)stage;
    if (stage == NAVAL_STAGE_DOCK && !naval_session_am_ready()) {
        naval_session_choose(ships[0]);
        if (b.practice) naval_session_practice_rival(ships[1]);
        naval_session_ready(1);
    }
}

void port_naval_frame(void)
{
    static int logged;

    testing();
    if (naval_session_stage() == NAVAL_STAGE_NONE) {
        naval_screen_frame(0, 0);
        return;
    }
    naval_session_poll(port_naval_now());
    naval_screen_frame(b.scene && naval_session_stage() >= NAVAL_STAGE_PLANNING, b.pilot >= 0);
    if (naval_session_stage() == NAVAL_STAGE_PLANNING && b.pilot >= 0 && naval_session_table_open()) {
        NavalOrders orders;
        naval_plan(naval_session_match(), mine(), b.pilot, &b.luck, &orders);
        naval_session_order(&orders);
    }
    if (naval_session_stage() == NAVAL_STAGE_SHOWING) {
        if (logged != naval_session_before()->turn) logged = naval_session_before()->turn, log_turn();
    } else if (naval_session_stage() != NAVAL_STAGE_OVER) logged = 0;
}
