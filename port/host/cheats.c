/* The cheats (port_cheats.h): which are on, from SOAL_CHEATS and the menu (port/3ds/menu_3ds.c, which keeps them in
 * choices.txt). SOAL_CHEATS is a list separated by commas: health, magic, spirit, damage, rewards=2 (or 5, or 10).
 * None by default, and then the game's code goes its own way. In a naval match none acts, whatever is on.
 *
 * SOAL_GIFTS gives gifts by script, a testing aid: "RETRACE:NAME[*TIMES],..." with heal, gold, level, spells, berries,
 * items, gear and rank. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "port_host.h"
#include "bottom_map.h"
#include "port_cheats.h"
#include "naval_battle.h"

static const char *const names[PORT_CHEATS] = {"health", "magic", "spirit", "damage"};
static const char *const gifts[PORT_GIFTS] = {"heal", "gold", "level", "spells", "berries", "items", "gear", "rank"};
static const int multiples[] = {1, 2, 5, 10};
enum { MULTIPLES = sizeof multiples / sizeof multiples[0] };

static int chosen[PORT_CHEATS], rewards; /* rewards: into `multiples` */
static int started;

static void start(void)
{
    const char *text = port_setting("SOAL_CHEATS", "");
    int i;

    started = 1;
    while (*text) {
        size_t length = strcspn(text, ",");
        for (i = 0; i < PORT_CHEATS; i++) {
            if (length == strlen(names[i]) && !strncmp(text, names[i], length)) chosen[i] = 1;
        }
        if (!strncmp(text, "rewards=", 8)) {
            for (i = 0; i < MULTIPLES; i++) {
                if (atoi(text + 8) == multiples[i]) rewards = i;
            }
        }
        text += length;
        if (*text) text++;
    }
    if (port_cheats_count()) port_log("cheats on: %s (SOAL_CHEATS)", port_cheats_kept());
}

int port_cheat_chosen(int which)
{
    if (!started) start();
    return chosen[which];
}

int port_cheat_rewards_chosen(void)
{
    if (!started) start();
    return multiples[rewards];
}

int port_cheats_count(void)
{
    int count = port_cheat_rewards_chosen() != 1, i;
    for (i = 0; i < PORT_CHEATS; i++) count += chosen[i];
    return count;
}

int port_cheat(int which) { return port_cheat_chosen(which) && !port_naval_scene(); }
int port_cheat_rewards(void) { return port_naval_scene() ? 1 : port_cheat_rewards_chosen(); }

void port_cheat_choose(int which, int on)
{
    if (!started) start();
    chosen[which] = on != 0;
    port_log("retrace %u: the cheat %s %s", port_frame, names[which], on ? "on" : "off");
}

void port_cheat_choose_rewards(int step)
{
    if (!started) start();
    rewards = (rewards + MULTIPLES + step) % MULTIPLES;
    port_log("retrace %u: the battles' rewards %d times", port_frame, multiples[rewards]);
}

const char *port_cheats_kept(void)
{
    static char text[64];
    int i;

    text[0] = '\0';
    for (i = 0; i < PORT_CHEATS; i++) {
        if (!chosen[i]) continue;
        if (text[0]) strcat(text, ",");
        strcat(text, names[i]);
    }
    if (rewards) snprintf(text + strlen(text), sizeof text - strlen(text), "%srewards=%d", text[0] ? "," : "", multiples[rewards]);
    return text;
}

int port_gifts_ready(void) { return port_bottom_lit() && !port_naval_scene() && portGiftsReady(); }
int port_gift_shown(int gift) { return port_bottom_lit() ? portGiftShown(gift) : -1; }
const char *port_gift_rank(void) { return port_bottom_lit() ? portGiftRank() : ""; }

int port_gift(int gift)
{
    if (!port_gifts_ready()) {
        port_log("retrace %u: the gift %s not given: not in the field, or a menu of the game is open", port_frame, gifts[gift]);
        return 0;
    }
    portGift(gift);
    port_log("retrace %u: the gift %s given; it shows %d", port_frame, gifts[gift], port_gift_shown(gift));
    return 1;
}

void port_cheats_frame(void)
{
    static const char *list;
    static uint32_t last; /* the pad is not read at every retrace */
    const char *at;

    if (!list) list = port_setting("SOAL_GIFTS", "");
    for (at = list; *at;) {
        char *end;
        unsigned long when = strtoul(at, &end, 10);
        size_t length;
        int i, times = 1;
        if (*end != ':') break; /* malformed: ignore the rest */
        at = end + 1;
        length = strcspn(at, "*,");
        if (at[length] == '*') times = atoi(at + length + 1);
        for (i = 0; when > last && when <= port_frame && i < PORT_GIFTS; i++) {
            if (length != strlen(gifts[i]) || strncmp(at, gifts[i], length)) continue;
            while (times-- > 0) port_gift(i);
        }
        at += strcspn(at, ",");
        if (*at) at++;
    }
    last = port_frame;
}
