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
 * window opens. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"

/* Words of the game's memory in this build (GEAE8P), by the symbols that name them. */
#define MAIN_MODE 0x803475CCu    /* lbl_803475CC: the main loop's mode; 6 is the field (main.c) */
#define FIELD_STATE 0x80311AECu  /* lbl_80311AD4[6]: the state of mode 6 */
#define SCENE_CHOSEN 0x803475D4u /* lbl_803475D4 */
#define FIELD_CLOSING 0x803475D8u /* lbl_803475D8: 1 sends the field mode to its last state */
#define SCENE_PREVIOUS 0x80311AC0u /* lbl_80311AC0.previous */
#define SCENE_NUMBER 0x80311AC4u /* lbl_80311AC0.number */
#define SCENE_PART 0x80311AC8u   /* lbl_80311AC0.part, a letter */

int port_fast;

/* The game's own new-game setup (src/game/graphics/presentation.c, src/game/system/party_inventory.c). */
void scptClearSavedVariables(void);
void partyInitNewGameState(void);
int partyInsertCharacter(int index);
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
    long number;
    int part;

    if (done == 1 && word(MAIN_MODE) == 6 && word(FIELD_STATE) == 8) {
        done = 2;
        port_fast = 0;
        port_log("retrace %u: the scene runs; real time from here", port_frame);
    }
    if (done == 0 && port_frame > 6000) { /* the field never came: stop hurrying */
        done = 2;
        port_fast = 0;
    }
    if (done || word(MAIN_MODE) != 6 || word(FIELD_STATE) != 1 || word(SCENE_CHOSEN) != 1) return;
    done = 1;
    if (!parse_scene(name, &number, &part)) {
        done = 2;
        port_fast = 0;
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
    port_log("retrace %u: starting in scene me%03ld%c instead (SOAL_SCENE), a new game with Vyse in the party", port_frame, number, part);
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

/* SOAL_WATCH=ADDRESS[,ADDRESS...] (hexadecimal, of the console's memory) logs each 32-bit word at every
 * retrace where it changed since the last one, and at the first. */
#define WATCHED 16

static void watch(const char *list)
{
    static uint32_t address[WATCHED], last[WATCHED];
    static int count = -1;
    int i;

    if (count < 0) {
        char *end;
        count = 0;
        while (*list && count < WATCHED) {
            uint32_t at = (uint32_t)strtoul(list, &end, 16) & ~3u;
            if (end == list) break;
            if (port_ram(at, 4)) address[count++] = at;
            list = *end == ',' ? end + 1 : end;
        }
        for (i = 0; i < count; i++) {
            last[i] = word(address[i]);
            port_log("watch %u: %08X = %08X", port_frame, address[i], last[i]);
        }
        return;
    }
    for (i = 0; i < count; i++) {
        uint32_t now = word(address[i]);
        if (now != last[i]) port_log("watch %u: %08X = %08X (was %08X)", port_frame, address[i], now, last[i]);
        last[i] = now;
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

    if (done || word(MAIN_MODE) != 6 || word(FIELD_STATE) != 8 || port_fast) return;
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

/* SOAL_NO_ENCOUNTERS=1: battleUpdateFieldEncounter (battle_encounter.c) starts no random encounter, so a test can fly the
 * sky map or walk a dungeon as long as it wants. A testing aid. */
int port_no_encounters(void)
{
    static int on = -1;
    if (on < 0) on = port_setting_number("SOAL_NO_ENCOUNTERS", 0) != 0;
    return on;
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

void port_debug_frame(void)
{
    static int select = -1, rand_trace, mld_trace, command_trace;
    static long heap_every;
    static const char *scene, *watched, *warp;

    if (select < 0) rand_trace = port_trace("rand"), mld_trace = port_trace("mld"), command_trace = port_trace("commands"), watched = port_setting("SOAL_WATCH", NULL);
    if (rand_trace) trace_rand();
    if (mld_trace) trace_mld();
    if (command_trace) trace_commands();
    if (watched) watch(watched);
    if (select < 0) {
        select = port_setting_number("SOAL_SCENE_SELECT", 0) != 0;
        scene = port_setting("SOAL_SCENE", NULL);
        warp = port_setting("SOAL_SKY_WARP", NULL);
        heap_every = port_setting_number("SOAL_HEAP_LOG", 0);
        port_fast = scene != NULL;
    }
    if (scene) start_scene(scene);
    if (select) scene_select();
    if (warp) sky_warp(warp);
    if (heap_every > 0) heap_log((uint32_t)heap_every);
}
