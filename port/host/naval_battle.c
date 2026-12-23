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
        } else if (phase < turn->phases - 1 || (acts < 2 && (!acts || turn->act[phase][turn->first[phase] ^ 1].done))) return 0;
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
    case NAVAL_ASK_SPECIAL: return class_of(own)->gun[NAVAL_GREAT].power > 0;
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
    case NAVAL_ASK_NUMBER:
        if (weapon < NAVAL_MOUNTS) return naval_piece_number(&naval_pieces[w->piece], naval_session_match()->side[side(own)].ship.id);
        return class_of(own)->definition < NAVAL_RIVAL ? 430 + (class_of(own)->definition >= 2) : -1;
    default: return 0;
    }
}

int port_naval_thing(int own, int thing, int what)
{
    const NavalShip *ship = &naval_session_match()->side[side(own)].ship;
    const NavalPiece *piece;

    if (thing < 0 || thing >= NAVAL_THINGS) return 0;
    piece = &naval_pieces[ship->thing[thing].piece];
    return what == NAVAL_ASK_SORT ? piece->sort : naval_piece_number(piece, ship->id);
}

int port_naval_officer(int phase)
{
    return phase >= 0 && phase < NAVAL_PHASES ? naval_session_match()->side[mine()].ship.officer[phase].who : 0;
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
    return !turn || phase < 0 || phase >= NAVAL_PHASES || turn->first[phase] == mine();
}

int port_naval_state(int phase, int acts, int own, int state)
{
    const NavalTurn *turn = shown_turn();
    const NavalMatch *match = turn ? naval_session_before() : naval_session_match();

    if (state < 0 || state >= NAVAL_STATES) return 0;
    while (turn && (acts > 0 || phase > 0)) { /* the last act done by then says how both ships stood */
        const NavalAct *act;
        if (!acts) { phase--, acts = 2; continue; }
        act = phase < turn->phases ? &turn->act[phase][turn->first[phase] ^ (acts == 2)] : NULL;
        if (act && act->done) return act->state[side(own)][state];
        acts--;
    }
    return match->side[side(own)].state[state];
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
    case NAVAL_ACT_WHAT: return act->what;
    case NAVAL_ACT_FAILED: return act->failed;
    case NAVAL_ACT_LAUNCHED: return act->launched;
    case NAVAL_ACT_SHOTS: return act->shots;
    case NAVAL_ACT_SPIRIT: return act->spirit;
    case NAVAL_ACT_MENDED: return act->mended;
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
 * SOAL_NAVAL_FITS=MINE[,THEIRS]: a fit of the harbour (0 to 2) or its pieces' numbers joined by "." (theirs in practice
 * only); SOAL_NAVAL_ORDERS=PHASE,PHASE,PHASE,PHASE[;the next turn's...][|the rival's, in practice] the orders, each
 * KIND.WHAT[.PHASE]: a turn without any is the planner's.
 * With SOAL_SCENE, whose start it waits for. */
static void log_turn(void)
{
    static const char *const kinds[] = {"focus", "guard", "fire", "use"};
    static const char *const results[] = {"miss", "hit", "critical", "stopped"};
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
                     own ? "mine" : "theirs", turn->first[phase] == side(own) ? " first" : "",
                     act->done ? kinds[act->kind] : "sunk", act->what, act->spirit, act->launched > NAVAL_PHASES ? " torpedo away for the next turn" : act->launched ? " torpedo away" : "", shots);
        }
    }
    naval_match_digest(match, digest);
    port_log("naval: after turn %d the hulls are %d and %d; end %d winner %d; state %02x%02x%02x%02x", naval_session_before()->turn,
             (int)match->side[mine()].hull, (int)match->side[mine() ^ 1].hull, match->end, match->winner, digest[0], digest[1],
             digest[2], digest[3]);
}

/* A fit of SOAL_NAVAL_FITS, `which` the first or the second. */
static void test_fit(int which, int ship, NavalFit *fit)
{
    const char *text = port_setting("SOAL_NAVAL_FITS", "");
    int i;

    if (which) text = strchr(text, ',') ? strchr(text, ',') + 1 : "";
    naval_harbour_fit(ship, atoi(text), fit);
    if (!strchr(text, '.') || (strchr(text, ',') && strchr(text, ',') < strchr(text, '.'))) return;
    memset(fit, 0, sizeof *fit);
    for (i = 0; i < NAVAL_FIT_PLACES && *text && *text != ','; i++) {
        fit->place[i] = (uint8_t)atoi(text);
        text += strspn(text, "0123456789");
        text += *text == '.';
    }
    naval_fit_mend(ship, fit);
}

static int test_orders_of(int rival, NavalOrders *orders)
{
    const char *text = port_setting("SOAL_NAVAL_ORDERS", ""), *theirs = strchr(text, '|');
    int turn = naval_session_match()->turn, phase;

    memset(orders, 0, sizeof *orders);
    if (rival) text = theirs ? theirs + 1 : NULL;
    for (; turn > 1 && text; turn--) {
        text = strchr(text, ';') ? strchr(text, ';') + 1 : NULL;
        if (text && !rival && theirs && text > theirs) text = NULL;
    }
    if (!text || !*text || *text == ';' || *text == '|') return 0;
    for (phase = 0; phase < NAVAL_PHASES; phase++) {
        int kind = 0, what = 0, until = 0;
        sscanf(text, "%d.%d.%d", &kind, &what, &until);
        orders->phase[phase] = (NavalOrder){(uint8_t)kind, (uint8_t)what, (uint8_t)until};
        text += strcspn(text, ",;|");
        if (*text == ',') text++;
    }
    return 1;
}

static int test_orders(NavalOrders *orders) { return test_orders_of(0, orders); }
static int test_rival(NavalOrders *orders) { return test_orders_of(1, orders); }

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
        naval_session_test_rival = test_rival;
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
        if (b.practice) naval_session_start("Captain", "Harbour captain", 2, port_naval_now());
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
        naval_session_start(port_setting("SOAL_NAVAL_NAME", "Captain"), NULL, 2, port_naval_now());
    }
    stage = naval_session_stage();
    if ((int)stage != last_stage) port_log("naval: stage %d at retrace %u", stage, port_frame);
    last_stage = (int)stage;
    if (stage == NAVAL_STAGE_DOCK && !naval_session_am_ready()) {
        NavalFit fit;
        test_fit(0, ships[0], &fit);
        naval_session_choose(ships[0], &fit);
        if (b.practice) {
            test_fit(1, ships[1], &fit);
            naval_session_practice_rival(ships[1], &fit);
        }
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
        if (!test_orders(&orders)) {
            double began = port_sys_seconds();
            naval_plan(naval_session_match(), mine(), b.pilot, &b.luck, &orders);
            port_log("naval: the planner of skill %d took %.1f ms", b.pilot, (port_sys_seconds() - began) * 1e3);
        }
        naval_session_order(&orders);
    }
    if (naval_session_stage() == NAVAL_STAGE_SHOWING) {
        if (logged != naval_session_before()->turn) logged = naval_session_before()->turn, log_turn();
    } else if (naval_session_stage() != NAVAL_STAGE_OVER) logged = 0;
}
