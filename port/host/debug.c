/* Optional debugging aids of the port: nothing here runs unless a setting asks for it, and no game
 * source is changed for it. Host code (docs/port.md, "The scene selector").
 *
 * SOAL_SCENE_SELECT=1 opens the scene selector that the game still carries. The field mode's update
 * (src/game/field/map_scene.c, mapUpdateFieldMode) starts in state 0, and in state 1 looks at one word:
 * when it is 1 a scene was chosen before the field began (a new game, a loaded save, a warp) and
 * that scene is loaded; when it is 0 the game goes to state 2, where the controller picks a scene
 * number (0 to 599) and a part (a to z) and START loads it (mapUpdateSceneSelector, an inferred
 * name). Every way into the field sets the word to 1, so the selector never shows. With the setting,
 * the word is cleared between state 0 and state 1, which is all it takes.
 *
 * The selector draws the scene's name when its table has one. The line with the number goes to a
 * debug text function whose body the release build left empty, so the number is shown here instead:
 * in the window's title and in the log.
 *
 * SOAL_SCENE=me201a starts the game in that scene. At boot the game enters the field for the attract
 * demo's scene (me299a); in state 1 of that first entry the scene it chose is replaced by this one, as
 * mapParseWarpName would write it. Only the first entry: later scene changes are the game's own. A new
 * game is set up then as the title's New Game does it (titleInitNewGame: the script's saved variables
 * cleared, partyInitNewGameState), and Vyse put in the party (partyInsertCharacter(0)), which the opening
 * scene's script does in a real new game: without anyone in the party the menu (X) read widget tasks that
 * were never made, and the port crashed. Nothing else of the story is set up (items, flags, other members).
 * Whether the scene is the sky map (lbl_80347464) is set again for the new scene: state 0 had set it for
 * the attract demo's, and the sky map's flight display faulted without its pictures loaded.
 * Until the scene runs (state 8 of
 * the field mode, where its script is updated) the port goes as fast as it can, drawing nothing and
 * playing no sound (port_fast): the logos take no time, and the scene starts about a second after the
 * window opens. SOAL_FAST=RETRACE goes on so until that retrace (default 0), past a cutscene that SOAL_EVENT started,
 * say; SOAL_EVENT, SOAL_PLACE and SOAL_PAD act meanwhile. */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "port_host.h"
#include "gfx.h"
#include "bottom_map.h"
#include "naval_battle.h"
#include "port_battle_test.h"

/* Words of the game's memory in this build (GEAE8P), by the symbols that name them. */
#define MAIN_MODE 0x803475CCu    /* lbl_803475CC: the main loop's mode; 6 is the field (main.c) */
#define FIELD_STATE 0x80311AECu  /* lbl_80311AD4[6]: the state of mode 6 */
#define SCENE_CHOSEN 0x803475D4u /* lbl_803475D4 */
#define FIELD_CLOSING 0x803475D8u /* lbl_803475D8: 1 sends the field mode to its last state */
#define SCENE_PREVIOUS 0x80311AC0u /* lbl_80311AC0.previous */
#define SCENE_NUMBER 0x80311AC4u /* lbl_80311AC0.number */
#define SCENE_PART 0x80311AC8u   /* lbl_80311AC0.part, a letter */

int port_fast;
static int scene_waited; /* SOAL_SCENE's scene does not run yet */

/* The game's own new-game setup (src/game/graphics/presentation.c, src/game/system/party_inventory.c). */
void scptClearSavedVariables(void);
void partyInitNewGameState(void);
int partyInsertCharacter(int index);
void shipInitLevelAndEquipmentFromDefinition(int id);
int mapIsSkyTravelScene(void);
void mapRequestSkyMapWarpAtPosition(float x, float y, float z);
#define SKY_TRAVEL 0x80347464u /* lbl_80347464: the scene is the sky map (mapInitFieldMode, state 0) */

static uint32_t word(uint32_t address) { return be32(port_ram(address, 4)); }

static void scene_select(void)
{
    static long shown = -1;
    uint32_t state;
    long now;
    char note[48];

    if (word(MAIN_MODE) != 6) {
        if (shown >= 0) port_live_title(NULL);
        shown = -1;
        return;
    }
    state = word(FIELD_STATE);
    if (state == 1 && word(SCENE_CHOSEN) == 1 && word(FIELD_CLOSING) != 1) {
        put_be32(port_ram(SCENE_CHOSEN, 4), 0);
        port_log("retrace %u: the scene selector opens (SOAL_SCENE_SELECT)", port_frame);
    }
    if (state != 2) {
        if (shown >= 0) {
            port_log("retrace %u: the scene selector closes with scene %ld%c", port_frame, shown >> 8, (int)(shown & 0xFF));
            port_live_title(NULL);
        }
        shown = -1;
        return;
    }
    now = (long)((word(SCENE_NUMBER) & 0xFFFF) << 8 | *port_ram(SCENE_PART, 1));
    if (now == shown) return;
    shown = now;
    snprintf(note, sizeof note, "scene %ld%c", now >> 8, (int)(now & 0xFF));
    port_live_title(note);
    port_log("retrace %u: scene selector at %s", port_frame, note);
}

/* "me201a", "ME201A" or "me201a.sct": number and part, as the game reads a scene name. */
static int parse_scene(const char *name, long *number, int *part)
{
    char *end;

    if (tolower((unsigned char)name[0]) != 'm' || tolower((unsigned char)name[1]) != 'e') return 0;
    *number = strtol(name + 2, &end, 10);
    *part = tolower((unsigned char)name[5]);
    return end == name + 5 && *number >= 0 && *number <= 599 && *part >= 'a' && *part <= 'z';
}

static void start_scene(const char *name)
{
    static int done;
    static long fast_until = -1;
    long number;
    int part;

    if (fast_until < 0) fast_until = port_setting_number("SOAL_FAST", 0);

    if (done == 1 && word(MAIN_MODE) == 6 && word(FIELD_STATE) == 8) {
        done = 2;
        scene_waited = 0;
        port_log("retrace %u: the scene runs%s", port_frame, (long)port_frame < fast_until ? "" : "; real time from here");
    }
    if (done == 2 && port_fast && (long)port_frame >= fast_until) {
        port_fast = 0;
        if (fast_until) port_log("retrace %u: real time from here (SOAL_FAST)", port_frame);
    }
    if (done == 0 && port_frame > 6000) { /* the field never came: stop hurrying */
        done = 2;
        scene_waited = port_fast = 0;
    }
    if (done || word(MAIN_MODE) != 6 || word(FIELD_STATE) != 1 || word(SCENE_CHOSEN) != 1) return;
    done = 1;
    if (!strcmp(name, "naval")) { /* a match's (SOAL_NAVAL): once its ships and its sky are known */
        while (!port_naval_on()) port_naval_frame(), usleep(5000);
        number = port_naval_arena();
        part = 'a';
    } else if (!parse_scene(name, &number, &part)) {
        done = 2;
        scene_waited = port_fast = 0;
        port_log("SOAL_SCENE=%s is not a scene name (me, three digits, a letter): the game's own scene", name);
        return;
    }
    put_be32(port_ram(SCENE_PREVIOUS, 4), (uint32_t)number);
    put_be32(port_ram(SCENE_NUMBER, 4), (uint32_t)number);
    *port_ram(SCENE_PART, 1) = (uint8_t)part;
    put_be32(port_ram(SKY_TRAVEL, 4), (uint32_t)mapIsSkyTravelScene()); /* state 0 set it for the game's scene */
    scptClearSavedVariables();
    partyInitNewGameState();
    partyInsertCharacter(0);
    { /* SOAL_PARTY=N[N...]: more of the characters by their digit (1 Aika, 2 Fina, 3 Drachma, 4 Enrique, 5 Gilder) */
        const char *more = port_setting("SOAL_PARTY", "");
        int most = 3;
        for (; *more && most > 0; more++) {
            if (*more > '0' && *more < '6') partyInsertCharacter(*more - '0'), most--;
        }
    }
    { /* SOAL_SHIP=N: the party's ship with its own guns, by its place in the ships' table; none without it */
        long ship = port_setting_number("SOAL_SHIP", -1);
        if (ship >= 0) shipInitLevelAndEquipmentFromDefinition((int)ship);
    }
    port_game_begun(1); /* a game played: the bottom screen lit */
    port_log("retrace %u: starting in scene me%03ld%c instead (SOAL_SCENE), a new game with Vyse in the party", port_frame, number, part);
}


/* SOAL_BATTLE=ENEMY[:STAGE]@RETRACE: from the field at that retrace, a battle against one enemy: the number of its
 * file battle/ecinitNNN.dat, or 128 more than that of an ebinitNNN.dat (the story's); the stage battle/sNNN.sml (10).
 * With SOAL_BATTLE_ORDERS the enemy makes each of the moves that its rules hold in turn, one a round, and the party the
 * orders of the list, one a round, over what was chosen in the menu (A still has to go through it): SLOT:KIND:ACTION
 * with SLOT 0 to 3, KIND 1 a spell (ACTION 0 to 35), 2 a special move (36 to 61), 3 an attack, 4 guard, 8 the whole
 * party's or the crew's; the others of the party, and all when the list is through, guard. "guard" alone: no order. */
static long battle_enemy = -1, battle_round = -1;
static int order_slot, order_kind, order_action;

int port_battle_enemy(void) { return (int)battle_enemy; }

static const char *battle_orders(void)
{
    static const char *orders;
    if (!orders) orders = port_setting("SOAL_BATTLE_ORDERS", "");
    return *orders ? orders : NULL;
}

int port_battle_enemy_turn(int slot)
{
    static int turns[12];
    return battle_enemy >= 0 && battle_orders() && slot >= 0 && slot < 12 ? turns[slot]++ : -1;
}

void port_battle_enemy_move(int slot, int move, int moves, int action)
{
    port_log("retrace %u: the enemy in slot %d makes its move %d of %d, action %d", port_frame, slot, move % moves + 1, moves,
             action);
}

int port_battle_orders_on(void) { return battle_enemy >= 0 && battle_orders() != NULL; }

int port_battle_order(int slot)
{
    const char *at = battle_orders();
    long i;

    if (battle_enemy < 0 || !at) return 0;
    if (slot == 0) {
        battle_round++;
        order_slot = -1;
        for (i = 0; at && i < battle_round; i++) at = strchr(at, ','), at = at ? at + 1 : NULL;
        if (at && sscanf(at, "%d:%d:%d", &order_slot, &order_kind, &order_action) != 3) order_slot = -1;
        if (order_slot >= 0) {
            port_log("retrace %u: the round's order: slot %d, kind %d, action %d", port_frame, order_slot, order_kind, order_action);
        }
    }
    return 1;
}

int port_battle_order_part(int which)
{
    if (which == PORT_ORDER_TARGET) return order_slot;
    return which == PORT_ORDER_KIND ? order_kind : order_action;
}

static void start_battle(void)
{
    static long enemy = -1, stage = 10, at = -1;

    if (at == -1) {
        const char *text = port_setting("SOAL_BATTLE", "");
        at = -2;
        if (*text && (sscanf(text, "%ld:%ld@%ld", &enemy, &stage, &at) == 3 || sscanf(text, "%ld@%ld", &enemy, &at) == 2)) {
            if (at < 0) at = -2;
        }
    }
    if (at < 0 || (long)port_frame < at || word(MAIN_MODE) != 6) return;
    at = -2;
    battle_enemy = enemy;
    put_be32(port_ram(0x803473D0u, 4), 1);               /* an event's battle: */
    put_be32(port_ram(0x803473CCu, 4), 4);               /* any of its formations, its enemy then this one */
    put_be32(port_ram(0x803473C8u, 4), (uint32_t)stage);
    put_be32(port_ram(0x803473D8u, 4), 2);               /* the kind of the change to it */
    put_be32(port_ram(0x803473D4u, 4), 1);
    port_log("retrace %u: a battle against enemy %ld on stage %ld (SOAL_BATTLE)", port_frame, enemy, stage);
}

/* SOAL_TRACE=rand logs the state of the C library's random numbers (port/guest/msl_rand.c, the word
 * `next` of the executable's .sdata) at every retrace where it changed since the last one: two runs that
 * should be the same part where their lines first differ. */
#define RAND_STATE 0x803469A8u

static void trace_rand(void)
{
    static uint32_t last = 0xFFFFFFFFu;
    uint32_t state = be32(port_ram(RAND_STATE, 4));
    if (state != last) port_log("rand %u: %08X", port_frame, state);
    last = state;
}

/* SOAL_TRACE=mld logs the list of model files the field knows (model/mld_group.c: the records from
 * lbl_80347460, mldGroupRecord in mld_group.h) at every retrace where it changed: each name with its group
 * (0 until the file is loaded and set up) and its load handle. */
#define MLD_RECORDS 0x80347460u

static void trace_mld(void)
{
    static char last[2048];
    char now[2048];
    size_t used = 0;
    uint32_t record = word(MLD_RECORDS);
    int guard = 0;

    now[0] = 0;
    while (record && guard++ < 64 && used < sizeof now - 80) {
        const uint8_t *at = port_ram(record, 0x34);
        char name[0x21];
        if (!at) break;
        memcpy(name, at + 12, 0x20);
        name[0x20] = 0;
        used += (size_t)snprintf(now + used, sizeof now - used, " %s(group %08X file %08X)", name, be32(at + 4), be32(at + 8));
        record = be32(at + 0x30);
    }
    if (strcmp(now, last) == 0) return;
    memcpy(last, now, sizeof last);
    port_log("mld %u:%s", port_frame, now);
}

/* SOAL_TRACE=commands logs the field script's commands still running (script/scpt_runtime.c: the
 * records of lbl_8030CEA0, scptRuntimeCommandRecord in scpt_runtime.h) at every retrace where they
 * changed: the main thread's cursor, then each record's opcode, whether the script goes on past it (c1)
 * or waits for it (c0), and the word of the script it came from. */
#define SCRIPT_STATE 0x8030CEA0u

static void trace_commands(void)
{
    static char last[4096];
    char now[4096];
    size_t used;
    uint32_t bytecode = word(SCRIPT_STATE), records = word(SCRIPT_STATE + 0x10), i;

    if (!records) return;
    used = (size_t)snprintf(now, sizeof now, " main at %d;", (int)(word(SCRIPT_STATE + 4) - bytecode) / 4);
    for (i = 0; i < 0x180 && used < sizeof now - 40; i++) {
        const uint8_t *r = port_ram(records + i * 0x34, 0x34);
        if (!r || !be32(r)) continue;
        uint32_t work = be32(r + 0x30);
        const uint8_t *status = work ? port_ram(work, 4) : NULL;
        used += (size_t)snprintf(now + used, sizeof now - used, " %u c%u @%d", be32(r + 0x18), be32(r + 4),
                                 (int)(be32(r + 0x1C) - bytecode) / 4);
        /* a request to an actor: accepted or not, and the status of its work (2: done) */
        if (be32(r + 8) || status) {
            used += (size_t)snprintf(now + used, sizeof now - used, "[accepted %u, status %d, actor %u]", be32(r + 8),
                                     status ? (int)be32(status) : -1, be32(r + 0x24));
        }
    }
    if (strcmp(now, last) == 0) return;
    memcpy(last, now, sizeof last);
    port_log("commands %u:%s", port_frame, now);
}

/* SOAL_WATCH=PLACE[,PLACE...] logs the 32-bit word at each place (hexadecimal, the console's memory) at every retrace
 * where it changed since the last one, and at the first. A place is an address, or ADDRESS+OFFSET[+OFFSET...]: the word
 * that far into what the pointer there points at, 0 while it points at nothing. */
#define WATCHED 24
#define WATCH_STEPS 3

typedef struct Watched {
    uint32_t address, step[WATCH_STEPS], last;
    int steps;
    char name[32];
} Watched;

static uint32_t watched_word(const Watched *w)
{
    uint32_t at = w->address;
    int i;

    for (i = 0; i < w->steps; i++) {
        at = word(at);
        if (!at || !port_ram(at + w->step[i], 4)) return 0;
        at += w->step[i];
    }
    return word(at);
}

static void watch(const char *list)
{
    static Watched watched[WATCHED];
    static int count = -1;
    int i;

    if (count < 0) {
        count = 0;
        while (*list && count < WATCHED) {
            Watched *w = &watched[count];
            size_t length = strcspn(list, ",");
            char *end;
            snprintf(w->name, sizeof w->name, "%.*s", (int)length, list);
            w->address = (uint32_t)strtoul(w->name, &end, 16) & ~3u;
            while (*end == '+' && w->steps < WATCH_STEPS) w->step[w->steps++] = (uint32_t)strtoul(end + 1, &end, 16) & ~3u;
            if (port_ram(w->address, 4)) {
                w->last = watched_word(w);
                port_log("watch %u: %s = %08X", port_frame, w->name, w->last);
                count++;
            }
            list += length + (list[length] == ',');
        }
        return;
    }
    for (i = 0; i < count; i++) {
        uint32_t now = watched_word(&watched[i]);
        if (now != watched[i].last) port_log("watch %u: %s = %08X (was %08X)", port_frame, watched[i].name, now, watched[i].last);
        watched[i].last = now;
    }
}

/* SOAL_SKY_WARP=X,Y,Z[@RETRACE] takes the party to the sky map at that place, as the scene scripts' command
 * does when the ship leaves a port (scptCmdSkyMapWarp, opcode 238: mapRequestSkyMapWarpAtPosition, the
 * warp to me099a.sct with the place to preload the map's cells around): once, at the first retrace from
 * RETRACE on (default 0) where the field's scene runs (state 8), after SOAL_SCENE's scene if one is given.
 * The places are in the scripts: Pirate Isle's dock 1543,12,-815 (me002a), for one. */
static void sky_warp(const char *place)
{
    static int done;
    float x, y, z;
    long at = 0;
    const char *at_text;

    if (done || word(MAIN_MODE) != 6 || word(FIELD_STATE) != 8 || scene_waited) return;
    at_text = strchr(place, '@');
    if (at_text) at = strtol(at_text + 1, NULL, 10);
    if ((long)port_frame < at) return;
    done = 1;
    if (sscanf(place, "%f,%f,%f", &x, &y, &z) != 3) {
        port_log("SOAL_SKY_WARP=%s is not X,Y,Z[@RETRACE]", place);
        return;
    }
    mapRequestSkyMapWarpAtPosition(x, y, z);
    port_log("retrace %u: to the sky map at %.0f, %.0f, %.0f (SOAL_SKY_WARP)", port_frame, x, y, z);
}

/* SOAL_EVENT=LABEL@RETRACE starts a function of the scene's script by its label (an event, a cutscene) from that
 * retrace, once the field runs (state 8): the main script's cursor is moved to it, as scptStartEventByName
 * (scpt_overlay_event.c) does for the game's own events. The labels are the script's (scptRuntimeState.labels: each
 * an offset into the bytecode and a name of 16 bytes). A testing aid, to reach a scene's cutscenes without playing up
 * to them; nothing of the story they expect is set up. Several, one after another: LABEL@RETRACE;LABEL@RETRACE... */
static void start_event(const char *events)
{
    static const char *next;
    static int begun;
    char name[17];
    const char *spec, *at_text;
    size_t whole, length;
    uint32_t labels, count, i;

    if (!begun) begun = 1, next = events;
    if (!next || word(MAIN_MODE) != 6 || word(FIELD_STATE) != 8 || scene_waited) return;
    spec = next, whole = strcspn(spec, ";"), at_text = memchr(spec, '@', whole);
    length = at_text ? (size_t)(at_text - spec) : whole;
    if (at_text && (long)port_frame < strtol(at_text + 1, NULL, 10)) return;
    next = spec[whole] ? spec + whole + 1 : NULL;
    if (length == 0 || length > 16) {
        port_log("SOAL_EVENT=%s is not LABEL[@RETRACE][;LABEL@RETRACE...]", spec);
        return;
    }
    memcpy(name, spec, length);
    name[length] = 0;
    labels = word(SCRIPT_STATE + 0x820), count = word(SCRIPT_STATE + 0x824);
    for (i = 0; i < count && i < 4096; i++) {
        const uint8_t *entry = port_ram(labels + i * 20, 20);
        if (!entry || strncmp((const char *)entry + 4, name, 16) != 0) continue;
        put_be32(port_ram(SCRIPT_STATE + 4, 4), word(SCRIPT_STATE) + (be32(entry) & ~3u));
        port_log("retrace %u: the script goes to %s, offset %u (SOAL_EVENT)", port_frame, name, be32(entry) & ~3u);
        return;
    }
    port_log("retrace %u: SOAL_EVENT: the script has no label %s (%u labels)", port_frame, name, count);
}

/* Testing aids for a scene's objects (their work: position at 0x38, angles at 0x44, the last position at 0x104; the task's
 * state at 0x19). SOAL_ACTORS=ID[,ID...] logs these objects at every retrace where one of them moved or changed its
 * state, and the player ("player", lbl_80347450) with them. SOAL_PLACE=GROUND,X,Y,Z,YAW@RETRACE[;...] puts the player on
 * that ground object at that place (YAW in degrees), as the scripts' command player_place does, once at each of those
 * retraces, where the field's scene runs. */
#define PLAYER_WORK 0x80347450u
void *mldFindTaskById(uint32_t id);
void fldPlayerRequestPlacement(uint32_t ground, float x, float y, float z, float yaw);

static float real(uint32_t address)
{
    uint32_t bits = word(address);
    float value;
    memcpy(&value, &bits, sizeof value);
    return value;
}

static void actors_log(const char *list)
{
    static char last[17][160];
    char now[160];
    int i = 0;

    if (word(MAIN_MODE) != 6 || word(FIELD_STATE) != 8 || scene_waited) return;
    for (;;) {
        char *end = NULL;
        uint32_t id = i ? (uint32_t)strtoul(list, &end, 10) : 0, work = i ? 0 : word(PLAYER_WORK);
        int state = -1;
        if (i && end == list) break;
        if (i) {
            const uint8_t *task = mldFindTaskById(id);
            list = *end == ',' ? end + 1 : end;
            if (task) work = be32(task + 0x24), state = task[0x19];
        }
        if (work && port_ram(work, 0x110)) {
            snprintf(now, sizeof now, "state %d/%d.%d at %.2f, %.2f, %.2f angles %d, %d, %d", state, (int)(word(work + 0x170) >> 16),
                     (int)(word(work + 0x170) & 0xFFFF), real(work + 0x38), real(work + 0x3C), real(work + 0x40),
                     (int)word(work + 0x44), (int)word(work + 0x48), (int)word(work + 0x4C));
        } else {
            snprintf(now, sizeof now, "none");
        }
        if (strcmp(now, last[i]) != 0) {
            if (i) port_log("actor %u: %u %s", port_frame, id, now);
            else port_log("actor %u: player %s", port_frame, now);
            strcpy(last[i], now);
        }
        if (++i > 16) break;
    }
}

static void place_player(const char *spec)
{
    static uint32_t done;
    int i;

    if (word(MAIN_MODE) != 6 || word(FIELD_STATE) != 8 || scene_waited) return;
    for (i = 0; spec && i < 32; i++) {
        unsigned ground;
        float x, y, z, yaw;
        const char *at = strchr(spec, '@');
        if (!at) return;
        if (!(done & (1u << i)) && (long)port_frame >= strtol(at + 1, NULL, 10) &&
            sscanf(spec, "%u,%f,%f,%f,%f", &ground, &x, &y, &z, &yaw) == 5) {
            done |= 1u << i;
            fldPlayerRequestPlacement(ground, x, y, z, yaw);
            port_log("retrace %u: the player to %.1f, %.1f, %.1f on %u (SOAL_PLACE)", port_frame, x, y, z, ground);
        }
        spec = strchr(at, ';');
        if (spec) spec++;
    }
}

/* SOAL_NO_ENCOUNTERS=1: battleUpdateFieldEncounter (battle_encounter.c) starts no random encounter, so a test can fly the
 * sky map or walk a dungeon as long as it wants. A testing aid. */
int port_no_encounters(void)
{
    static int on = -1;
    if (on < 0) on = port_setting_number("SOAL_NO_ENCOUNTERS", 0) != 0;
    return on;
}

/* The random encounters' multipliers (port_host.h), one for the field (dungeons, towns) and one for the sky map, in
 * quarters from 0 to 3.0x. battleUpdateFieldEncounter (battle_encounter.c) counts the frames the party has moved since
 * the last battle and, at each, starts one with a chance that grows with the count (none in the first 30, and past 480
 * the roll is divided, so that a battle comes soon after). Scaling that chance would hardly show: 0.5x gave a battle
 * every ~17 s of walking against ~15 (rates 15 to 30, the field's usual). So a multiplier M scales the walk instead:
 * the frame is taken at the count's M times, where the game's chance there is p, and starts a battle with the chance
 * 1 - (1 - p)^M, what M of the game's frames together give. Battles then come M times as often (0.5x half, 2x twice:
 * computed over the game's curve, rates 15 and 25), and 0x never. Battles of the story are not random encounters. */
static int encounter_quarters[2] = {-1, -1};

static int encounter_read(int sky)
{
    const char *name = sky ? "SOAL_ENCOUNTERS_SKY" : "SOAL_ENCOUNTERS_FIELD", *text = port_setting(name, "1");
    double value = strtod(text, NULL);
    int quarters = (int)floor(value * 4.0 + 0.5);
    if (quarters < 0) quarters = 0;
    if (quarters > PORT_ENCOUNTER_MOST) quarters = PORT_ENCOUNTER_MOST;
    if (quarters != 4)
        port_log("random encounters %s: %s (%s=%s)", sky ? "on the sky map" : "in the field", port_encounter_shown(quarters),
                 name, text);
    return quarters;
}

int port_encounter_quarters(int sky)
{
    sky = sky != 0;
    if (encounter_quarters[sky] < 0) encounter_quarters[sky] = encounter_read(sky);
    return encounter_quarters[sky];
}

void port_encounter_set_quarters(int sky, int quarters)
{
    if (quarters < 0) quarters = 0;
    if (quarters > PORT_ENCOUNTER_MOST) quarters = PORT_ENCOUNTER_MOST;
    encounter_quarters[sky != 0] = quarters;
}

const char *port_encounter_shown(int quarters)
{
    static const char *const fractions[4] = {"0", "25", "5", "75"};
    static char text[16];
    snprintf(text, sizeof text, "%d.%sx", quarters / 4, fractions[quarters & 3]);
    return text;
}

/* battleUpdateFieldEncounter's decision at one frame: `counter` the frames moved since the last battle, `rate` the
 * encounter group's, `rate_scale` the party's (-1 none, 50 the game's own), `roll` the frame's roll before the game
 * divides it past 480 (0 to 100, in 1/65536), `game` the game's own decision. At 1.0x the game's. Each random encounter
 * started is logged. */
int32_t port_encounter_roll(int32_t sky, int32_t counter, int32_t rate, int32_t rate_scale, int32_t roll, int32_t game)
{
    int quarters = port_encounter_quarters(sky);
    int starts = game;

    if (quarters == 0) {
        starts = 0;
    } else if (quarters != 4) {
        double scale = quarters / 4.0, n = counter * scale, threshold, divisor = 1.0, chance;
        threshold = (n - 30.0) * (rate / 14400.0);
        if (rate_scale != -1) threshold *= rate_scale / 50.0;
        if (threshold < 0.0) threshold = 0.0;
        threshold *= 0.5;
        if (n >= 480.0) divisor = floor(n * 6.0 / 480.0);
        chance = threshold * divisor / 100.0;
        if (chance > 1.0) chance = 1.0;
        chance = 1.0 - pow(1.0 - chance, scale);
        starts = roll < chance * 100.0 * 65536.0;
    }
    if (starts)
        port_log("retrace %u: a random encounter %s after %d frames moved (%s)", port_frame, sky ? "on the sky map" : "in the field",
                 (int)counter, port_encounter_shown(quarters));
    return starts;
}

/* Called by OSAllocFromHeap (OSAlloc.c) when a heap has no room: the game may go on with the fallback heap
 * (memAllocWithHeapFallback), so a line here is not yet a fault. The first 200 are logged, the first three
 * with the calls that led there under SOAL_TRACE=heap. */
void port_heap_failed(int heap, uint32_t size)
{
    static unsigned count;
    if (count++ < 200)
        port_log("heap %d could not give %u bytes at retrace %u (current heap %d)", heap, size, port_frame,
                 (int)word(0x80346720u)); /* __OSCurrHeap */
    if (count <= 3 && port_trace("heap")) port_sys_backtrace(); /* SOAL_TRACE=heap: who asked */
}

/* SOAL_HEAP_LOG=N logs, every N retraces and at the end of each scene's load (the field mode's state 8
 * reached), the free bytes and the largest free block of each of the game's heaps (OSAlloc.c's
 * HeapArray: the file heap, Ninja's and the fallback heap, the sound groups', fonts and textures', the
 * general heap, as main.c makes them), and the least free seen so far of the general and the fallback
 * heaps, which memAllocTrackedBlock takes from (an allocation both cannot give is a null pointer the
 * game writes to). */
#define NUM_HEAPS 0x80347890u
#define HEAP_ARRAY 0x80347894u
#define HEAP_GENERAL 0x80347694u
#define HEAP_FALLBACK 0x803476A0u

static void heap_free(uint32_t heap, uint32_t *total, uint32_t *largest, uint32_t *cells)
{
    uint32_t cell = word(word(HEAP_ARRAY) + heap * 12 + 4), n = 0;
    *total = *largest = 0;
    while (cell && n < 100000 && port_ram(cell, 12)) {
        uint32_t size = word(cell + 8);
        *total += size;
        if (size > *largest) *largest = size;
        cell = word(cell + 4);
        n++;
    }
    *cells = n;
}

static void heap_log(uint32_t every)
{
    static uint32_t least_general = 0xFFFFFFFFu, least_fallback = 0xFFFFFFFFu, last_state;
    static const char *names[] = {"file", "ninja+fallback", "sound groups", "fonts+textures", "general"};
    uint32_t state = word(FIELD_STATE), heaps = word(NUM_HEAPS), general = word(HEAP_GENERAL);
    uint32_t fallback = word(HEAP_FALLBACK), i, total, largest, cells;
    int loaded = word(MAIN_MODE) == 6 && state == 8 && last_state != 8;
    char line[512];
    size_t used = 0;

    last_state = word(MAIN_MODE) == 6 ? state : 0;
    if (!word(HEAP_ARRAY) || heaps == 0 || heaps > 16 || general >= heaps) return;
    heap_free(general, &total, &largest, &cells);
    if (total < least_general) least_general = total;
    heap_free(fallback, &total, &largest, &cells);
    if (total < least_fallback) least_fallback = total;
    if (!loaded && port_frame % every) return;
    for (i = 0; i < heaps && i < 5; i++) {
        heap_free(i, &total, &largest, &cells);
        used += (size_t)snprintf(line + used, sizeof line - used, "%s%s %u KB free (largest %u KB, %u pieces)",
                                 i ? "; " : "", names[i], total >> 10, largest >> 10, cells);
        if (used >= sizeof line) break;
    }
    port_log("heaps, retrace %u%s: %s; least free: general %u KB, fallback %u KB", port_frame,
             loaded ? " (a scene loaded)" : "", line, least_general >> 10, least_fallback >> 10);
    if (port_trace("heap")) { /* the blocks each heap holds, by size: the largest 12 */
        for (i = 0; i < heaps && i < 5; i++) {
            uint32_t cell = word(word(HEAP_ARRAY) + i * 12 + 8), n = 0, sizes[12] = {0}, held = 0, k;
            while (cell && n < 100000 && port_ram(cell, 12)) {
                uint32_t size = word(cell + 8);
                held += size;
                for (k = 0; k < 12; k++)
                    if (size > sizes[k]) { memmove(sizes + k + 1, sizes + k, (11 - k) * 4); sizes[k] = size; break; }
                cell = word(cell + 4);
                n++;
            }
            used = 0;
            for (k = 0; k < 12 && sizes[k]; k++) used += (size_t)snprintf(line + used, sizeof line - used, " %u", sizes[k] >> 10);
            line[used] = 0;
            port_log("  heap %u: %u blocks, %u KB held; largest (KB):%s", i, n, held >> 10, line);
        }
    }
}


/* SOAL_MINIMAP_LOG=N (a measuring aid): every N retraces, the field's minimap the game draws (minimap.c kmap): its
 * parameters, its textures' Ninja records and the player's place. */
static void minimap_log(uint32_t every)
{
    uint32_t task = word(0x80346DBC), work, resource, params, list, entries, count, i, k;
    if (port_frame % every || !task) return;
    work = word(task + 0x24);
    resource = word(work + 0x1C8);
    params = word(resource + 0x10);
    list = word(resource + 0x20);
    entries = word(list), count = word(list + 4);
    port_log("minimap at %u: task %08X work %08X object %u toggle %u params %u:", port_frame, task, work,
             be16(GUEST_PTR(work + 0x17A)), word(0x803473A4), word(params));
    for (k = 0; k < word(params) && k < 16; k++) port_log("  param %u = %d", k, (int)word(params + 4 + 4 * k));
    for (i = 0; i < count && i < 4; i++) {
        uint32_t texaddr = word(entries + 12 * i + 8), storage = texaddr ? word(texaddr + 0xC) : 0;
        port_log("  texture %u: name %08X attr %08X texaddr %08X storage %08X", i, word(entries + 12 * i),
                 word(entries + 12 * i + 4), texaddr, storage);
        if (storage)
            for (k = 0; k < 12; k++) port_log("    +%02X %08X", 4 * k, word(storage + 4 * k));
    }
    uint32_t actor = word(0x80347450);
    if (actor) {
        float x, y, z;
        uint32_t b;
        b = word(actor + 0x38), memcpy(&x, &b, 4);
        b = word(actor + 0x3C), memcpy(&y, &b, 4);
        b = word(actor + 0x40), memcpy(&z, &b, 4);
        port_log("  player %.1f %.1f %.1f yaw %08X; revealed %08X source %08X marker colour %08X set %u", x, y, z,
                 word(actor + 0x48), word(work + 0x260), word(work + 0x264), word(0x80346DB4), word(0x80346DB8));
        {
            uint32_t t1 = word(word(word(entries + 20) + 0xC) + 0x20), rv = word(work + 0x260), sc = word(work + 0x264);
            const uint8_t *a = port_ram(t1, 0x8000), *b = rv ? port_ram(rv, 0x8000) : NULL, *c = sc ? port_ram(sc, 0x8000) : NULL;
            port_log("  texture 1's pixels %s the revealed ones, %s the source", a && b && !memcmp(a, b, 0x8000) ? "equal" : "differ from",
                     a && c && !memcmp(a, c, 0x8000) ? "equal" : "differ from");
            for (unsigned layer = 0; layer < 2; layer++) {
                static uint32_t px[128 * 128], seen[8], counts[8];
                unsigned n = 0, p, q;
                GfxTexture t;
                memset(&t, 0, sizeof t);
                t.width = t.height = 128, t.format = 5, t.pixels = px;
                t.address = word(word(word(entries + 12 * layer + 8) + 0xC) + 0x20);
                if (!port_ram(t.address, 0x8000)) continue;
                gfx_decode_texture(&t, port_ram(t.address, 0x8000));
                for (p = 0; p < 128 * 128; p++) {
                    for (q = 0; q < n && seen[q] != px[p]; q++) {}
                    if (q == n && n < 8) seen[n] = px[p], counts[n++] = 0;
                    if (q < n) counts[q]++;
                }
                for (q = 0; q < n; q++) port_log("  layer %u: %08X (ABGR) x %u", layer, seen[q], counts[q]);
            }
        }
    }
}

void port_debug_frame(void)
{
    static int select = -1, rand_trace, mld_trace, command_trace;
    static long heap_every, minimap_every;
    static const char *scene, *watched, *warp, *event, *actors, *places;

    if (select < 0) rand_trace = port_trace("rand"), mld_trace = port_trace("mld"), command_trace = port_trace("commands"), watched = port_setting("SOAL_WATCH", NULL);
    if (rand_trace) trace_rand();
    if (mld_trace) trace_mld();
    if (command_trace) trace_commands();
    if (watched) watch(watched);
    if (select < 0) {
        select = port_setting_number("SOAL_SCENE_SELECT", 0) != 0;
        scene = port_setting("SOAL_SCENE", NULL);
        warp = port_setting("SOAL_SKY_WARP", NULL);
        event = port_setting("SOAL_EVENT", NULL);
        actors = port_setting("SOAL_ACTORS", NULL);
        places = port_setting("SOAL_PLACE", NULL);
        heap_every = port_setting_number("SOAL_HEAP_LOG", 0);
        minimap_every = port_setting_number("SOAL_MINIMAP_LOG", 0);
        port_fast = scene_waited = scene != NULL;
    }
    if (scene) start_scene(scene);
    if (select) scene_select();
    if (warp) sky_warp(warp);
    if (event) start_event(event);
    start_battle();
    if (places) place_player(places);
    if (actors) actors_log(actors);
    if (heap_every > 0) heap_log((uint32_t)heap_every);
    if (minimap_every > 0) minimap_log((uint32_t)minimap_every);
}
