/* The screens of "Naval Battles": naval_menu.h. What is chosen is on the bottom screen, by touch or by buttons; the top
 * screen says what it is about. */
#include <stdio.h>
#include <string.h>

#include "naval_battle.h"
#include "naval_link.h"
#include "naval_menu.h"
#include "naval_prepare.h"
#include "naval_saves.h"
#include "naval_session.h"
#include "port_host.h"

typedef enum Screen {
    WHO,      /* the saved game to sail with, or none */
    WAY,      /* how to meet */
    ROLE,     /* open or join */
    HOSTING,  /* the code to say; waiting */
    ENTERING, /* the code to join with (or, for a direct host, the other captain's) */
    JOINING,  /* on the way */
    NEAR,     /* local: the captains near */
    DOCK, PREPARE, RESULT, TROUBLE
} Screen;

typedef enum Panel { NO_PANEL, PHRASES, ASKING } Panel; /* over the screen */
typedef enum Question { ASK_REVEAL, ASK_LEAVE } Question;

enum { /* the things' ids; the lists' go from their first */
    ID_BACK = 1, ID_GO, ID_ERASE, ID_OTHER, ID_READY, ID_SAY, ID_SHIPS, ID_SKILL, ID_PREVIOUS, ID_NEXT, ID_AGAIN, ID_DOCK, ID_ROOM,
    ID_YES, ID_NO, ID_UP, ID_DOWN, ID_PREPARE, ID_LIST = 100, ID_KEY = 200, ID_PHRASE = 300
};

static const char ALPHABET[] = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";
static const char *const stones[6] = {"stone-0", "stone-1", "stone-2", "stone-3", "stone-4", "stone-5"};
static const char *const small_stones[6] = {"stone-0-small", "stone-1-small", "stone-2-small", "stone-3-small", "stone-4-small", "stone-5-small"};
static const char *const stone_names[6] = {NAVAL_SAYS("Red"), NAVAL_SAYS("Green"), NAVAL_SAYS("Blue"), NAVAL_SAYS("Yellow"), NAVAL_SAYS("Purple"), NAVAL_SAYS("Silver")};

#define PRACTICE 3 /* after the three ways */
#define MOTION 20u /* frames from one step of what moves to the next */

static struct {
    Screen screen;
    Panel panel;
    Question question;
    NavalUi ui;
    NavalSave saves[NAVAL_SAVES];
    int saves_count, first; /* of the list shown */
    int save;               /* the one sailed with; -1 a guest */
    int way;                /* NavalWay, or PRACTICE */
    int other;              /* ENTERING the other captain's code while hosting */
    char code[NAVAL_DIRECT_CODE + 1];
    int code_bad;
    NavalNear near[NAVAL_NEAR_MOST];
    int near_count;
    int reveal;             /* this captain has asked to see every ship */
    int skill;
    int heard;              /* the phrase shown, -1 none */
    uint32_t heard_at;
    int said;
    uint32_t said_at;
    NavalProblem problem;
    NavalTrouble trouble;
    uint32_t now, frames;
    int moves;      /* the top screen shown has something that moves (MOTION frames a step) */
    int changed;
    int wanted;         /* the focus a screen opened with, while its button cannot be chosen yet */
    int last_seconds;
    char note[4][40];       /* words made for the things of a step */
    char title[NAVAL_SAVES][24], detail[NAVAL_SAVES][28];
} m;

/* -- the captain ---------------------------------------------------------------------------------------- */

static uint32_t guest_ships(void)
{
    uint32_t ships = 0;
    int i;
    for (i = 0; i < NAVAL_SHIPS; i++)
        if (naval_classes[i].guest) ships |= 1u << i;
    return ships;
}

static uint32_t known_ships(void)
{
    if (m.reveal) return (1u << NAVAL_SHIPS) - 1;
    return guest_ships() | (m.save >= 0 ? m.saves[m.save].ships : 0);
}

static int knows(int ship) { return ship >= 0 && (known_ships() >> ship & 1); }

/* The pieces this captain may put on a ship. */
static const NavalKnown *known_pieces(void)
{
    static NavalKnown known;
    size_t i;

    naval_known_common(&known);
    for (i = 0; i < sizeof known.bits; i++) known.bits[i] |= m.reveal ? 0xFF : m.save >= 0 ? m.saves[m.save].pieces.bits[i] : 0;
    return &known;
}

/* The ship, with what it was last prepared with. */
static void take_ship(int ship)
{
    NavalFit fit;
    naval_prepared(ship, known_pieces(), &fit);
    naval_session_choose(ship, &fit);
}

/* The ships the dock offers: the known ones, or all when the host's rules allow them and this captain has asked to see
 * them. A ship not known stands as a shadow without a name. */
static int may_take(int ship) { return knows(ship); }

/* The captain is whoever holds the console, by the name in its settings, whichever saved game the ship comes from. */
static const char *captain_name(void)
{
    static char name[NAVAL_NAME];
    const char *set = port_setting("SOAL_NAVAL_NAME", "");

    if (name[0]) return name;
    if (set[0]) snprintf(name, sizeof name, "%.*s", (int)sizeof name - 1, set);
    else port_sys_owner(name, sizeof name);
    if (!name[0]) snprintf(name, sizeof name, "%.*s", (int)sizeof name - 1, naval_word("Captain"));
    return name;
}

static const char *ship_name(int ship)
{
    return ship < 0 ? "" : knows(ship) ? naval_ship_name(ship) : naval_word("Unknown ship");
}

const char *naval_phrase(int phrase)
{
    static const char *const phrases[NAVAL_PHRASES] = {
        NAVAL_SAYS("Good luck!"), NAVAL_SAYS("Well shot!"), NAVAL_SAYS("That hurt!"), NAVAL_SAYS("Hurry up!"), NAVAL_SAYS("One moment..."), NAVAL_SAYS("Well played!"), NAVAL_SAYS("Once more?"), NAVAL_SAYS("Thank you!")
    };
    return phrase >= 0 && phrase < NAVAL_PHRASES ? naval_word(phrases[phrase]) : "";
}

/* -- going from one screen to another ------------------------------------------------------------------- */

static void go(Screen screen, int focus)
{
    m.screen = screen;
    m.panel = NO_PANEL;
    m.ui.focus = focus;
    m.ui.touched = -1;
    m.changed = 1;
    m.wanted = focus;
}

static void begin_match(int practice)
{
    naval_battle_prepare(practice);
    naval_session_start(captain_name(), practice ? naval_word("Harbour captain") : NULL, m.skill, port_naval_now());
}

static int first_ship(void)
{
    int ship;
    /* A captain's own ship first, the latest of them. */
    for (ship = 1; ship >= 0; ship--)
        if (m.save >= 0 && may_take(ship) && !(guest_ships() >> ship & 1)) return ship;
    for (ship = 0; ship < NAVAL_SHIPS && !may_take(ship); ship++) {}
    return ship < NAVAL_SHIPS ? ship : 2;
}

static void trouble(NavalTrouble what)
{
    m.trouble = what;
    m.problem = naval_link_problem();
    go(TROUBLE, ID_BACK);
}

/* The harbour's address comes with the build (make-cia's --server) or from the player's choices.txt; without one its
 * rooms are shut. */
static void open_link(void)
{
    naval_link_services(port_setting("SOAL_NAVAL_RELAY", NULL), port_setting("SOAL_NAVAL_STUN", NULL));
}

void naval_menu_open(void)
{
    NavalStage stage = naval_session_stage();

    open_link();
    m.now = port_naval_now();
    m.heard = m.said = -1;
    m.frames = 0;
    if (stage == NAVAL_STAGE_OVER) go(RESULT, ID_AGAIN);
    else if (stage == NAVAL_STAGE_BROKEN) trouble(naval_session_trouble());
    else {
        int before = m.save;
        m.saves_count = naval_saves_read(m.saves, NAVAL_SAVES);
        m.reveal = 0;
        m.skill = m.skill ? m.skill : 1;
        m.save = before >= 0 && before < m.saves_count ? before : m.saves_count ? 0 : -1;
        m.first = 0;
        go(WHO, m.save < 0 ? ID_LIST + m.saves_count : ID_LIST + m.save);
        port_log("naval: the menu opens with %d saved games", m.saves_count);
    }
}

/* The way there is when nothing was chosen, or the one chosen is shut. */
static int way_open(int way) { return way == NAVAL_WAY_ROOM && !naval_link_has_relay() ? NAVAL_WAY_DIRECT : way; }

static void host(void)
{
    open_link();
    naval_link_host((NavalWay)m.way, captain_name(), m.now);
    go(HOSTING, ID_BACK);
}

static void enter_code(int other)
{
    m.other = other;
    m.code[0] = 0;
    m.code_bad = 0;
    go(ENTERING, ID_KEY);
}

/* -- each screen's things ------------------------------------------------------------------------------- */

#define LIST_SHOWN 4

static void back_plate(const char *text) { naval_ui_add(&m.ui, ID_BACK, NAVAL_PLATE, 6, 200, 108, 34, naval_word(text)); }

static int code_length(void) { return m.way == NAVAL_WAY_DIRECT ? NAVAL_DIRECT_CODE : NAVAL_ROOM_STONES; }

static const char *skill_name(void)
{
    static const char *const names[] = {NAVAL_SAYS("Rival: calm"), NAVAL_SAYS("Rival: able"), NAVAL_SAYS("Rival: fierce")};
    return naval_word(names[(m.skill > 3 ? 3 : m.skill < 1 ? 1 : m.skill) - 1]);
}

static void things(void)
{
    NavalUi *ui = &m.ui;
    NavalItem *t;
    int i;

    naval_ui_clear(ui);
    if (m.panel == PHRASES) {
        for (i = 0; i < NAVAL_PHRASES; i++)
            naval_ui_add(ui, ID_PHRASE + i, NAVAL_PLATE, 8 + (i & 1) * 154, 26 + (i >> 1) * 42, 150, 38, naval_phrase(i));
        naval_ui_alike(ui, 0);
        back_plate(NAVAL_SAYS("Back"));
        return;
    }
    if (m.panel == ASKING) {
        naval_ui_add(ui, ID_NO, NAVAL_PLATE, 24, 164, 130, 40, naval_word("No"));
        naval_ui_add(ui, ID_YES, NAVAL_PLATE, 166, 164, 130, 40, naval_word("Yes"));
        return;
    }
    switch (m.screen) {
    case WHO:
        for (i = 0; i < LIST_SHOWN && m.first + i <= m.saves_count; i++) {
            int n = m.first + i;
            t = naval_ui_add(ui, ID_LIST + n, NAVAL_PLATE, 8, 10 + 46 * i, m.saves_count >= LIST_SHOWN ? 264 : 304, 42, NULL);
            if (n < m.saves_count) t->text = m.title[n], t->note = m.detail[n];
            else t->text = naval_word("No saved game"), t->note = naval_word("guest");
        }
        if (m.saves_count >= LIST_SHOWN) {
            t = naval_ui_add(ui, ID_UP, NAVAL_SQUARE, 278, 10, 36, 88, "^"), t->off = m.first == 0;
            t = naval_ui_add(ui, ID_DOWN, NAVAL_SQUARE, 278, 102, 36, 88, "v"), t->off = m.first + LIST_SHOWN > m.saves_count;
        }
        back_plate(NAVAL_SAYS("Title"));
        break;
    case WAY: {
        static const struct { int way; const char *name, *icon; } ways[4] = {
            {NAVAL_WAY_ROOM, NAVAL_SAYS("Harbour room"), "way-room-small"}, {NAVAL_WAY_DIRECT, NAVAL_SAYS("Direct course"), "way-direct-small"},
            {NAVAL_WAY_LOCAL, NAVAL_SAYS("Side by side"), "way-local-small"}, {PRACTICE, NAVAL_SAYS("Practice"), "way-practice-small"}
        };
        for (i = 0; i < 4; i++) {
            t = naval_ui_add(ui, ID_LIST + ways[i].way, NAVAL_PLATE, 8, 8 + 47 * i, 304, 45, naval_word(ways[i].name));
            t->icon = ways[i].icon;
            if (way_open(ways[i].way) != ways[i].way) t->shut = 1, t->note = naval_word("closed");
        }
        back_plate(NAVAL_SAYS("Back"));
        break;
    }
    case ROLE: {
        static const char *const names[3][2] = {
            {NAVAL_SAYS("Open a room"), NAVAL_SAYS("Enter a room")}, {NAVAL_SAYS("Give my code"), NAVAL_SAYS("Enter a code")}, {NAVAL_SAYS("Wait here"), NAVAL_SAYS("Look around")}
        };
        naval_ui_add(ui, ID_LIST, NAVAL_PLATE, 8, 24, 304, 64, naval_word(names[m.way][0]));
        naval_ui_add(ui, ID_LIST + 1, NAVAL_PLATE, 8, 104, 304, 64, naval_word(names[m.way][1]));
        back_plate(NAVAL_SAYS("Back"));
        break;
    }
    case HOSTING:
        back_plate(NAVAL_SAYS("Cancel"));
        if (m.way == NAVAL_WAY_DIRECT) {
            t = naval_ui_add(ui, ID_OTHER, NAVAL_PLATE, 118, 200, 196, 34, naval_word("Their code..."));
            t->off = naval_link_state() != NAVAL_LINK_WAITING;
        }
        break;
    case ENTERING:
        if (m.way == NAVAL_WAY_DIRECT) {
            static char letters[32][2];
            for (i = 0; i < 32; i++) {
                letters[i][0] = ALPHABET[i];
                t = naval_ui_add(ui, ID_KEY + i, NAVAL_SQUARE, 6 + (i & 7) * 39, 48 + (i >> 3) * 37, 36, 35, letters[i]);
                t->off = (int)strlen(m.code) >= code_length();
            }
        } else for (i = 0; i < 6; i++) {
            t = naval_ui_add(ui, ID_KEY + i, NAVAL_SQUARE, 34 + (i % 3) * 86, 56 + (i / 3) * 68, 80, 62, NULL);
            t->icon = stones[i];
            t->off = (int)strlen(m.code) >= code_length();
        }
        i = ui->count;
        back_plate(NAVAL_SAYS("Back"));
        t = naval_ui_add(ui, ID_ERASE, NAVAL_PLATE, 117, 200, 98, 34, naval_word("Erase")), t->off = !m.code[0];
        t = naval_ui_add(ui, ID_GO, NAVAL_PLATE, 218, 200, 96, 34, naval_word("Sail!")), t->off = (int)strlen(m.code) < code_length();
        naval_ui_alike(ui, i);
        break;
    case JOINING:
        back_plate(NAVAL_SAYS("Cancel"));
        break;
    case NEAR:
        for (i = 0; i < m.near_count && i < LIST_SHOWN; i++)
            naval_ui_add(ui, ID_LIST + i, NAVAL_PLATE, 8, 10 + 46 * i, 304, 42, m.near[i].name);
        back_plate(NAVAL_SAYS("Back"));
        break;
    case DOCK: {
        int ready = naval_session_am_ready(), alone = m.way == PRACTICE; /* nobody to talk to: more room for the rest */
        t = naval_ui_add(ui, ID_PREVIOUS, NAVAL_SQUARE, 6, 8, 38, 38, NULL), t->icon = "left", t->off = ready;
        t = naval_ui_add(ui, ID_NEXT, NAVAL_SQUARE, 276, 8, 38, 38, NULL), t->icon = "right", t->off = ready;
        t = naval_ui_add(ui, ID_PREPARE, NAVAL_PLATE, 6, 158, alone ? 152 : 108, 36, naval_word("Prepare")), t->icon = "load-small", t->off = ready;
        t->note = naval_prepared_name(naval_session_my_ship());
        if (alone) naval_ui_add(ui, ID_SKILL, NAVAL_PLATE, 162, 158, 152, 36, skill_name())->off = ready;
        else {
            NavalRules rules = naval_session_rules();
            t = naval_ui_add(ui, ID_SHIPS, NAVAL_PLATE, 116, 158, 108, 36, naval_word(rules.all_ships ? "Every ship" : "Ships we met"));
            t->off = ready || (!naval_session_is_host() && (!rules.all_ships || m.reveal));
            naval_ui_add(ui, ID_SAY, NAVAL_PLATE, 226, 158, 88, 36, naval_word("Say..."))->icon = "sign-speak";
        }
        naval_ui_add(ui, ID_BACK, NAVAL_PLATE, 6, 198, 110, 38, naval_word("Leave"));
        t = naval_ui_add(ui, ID_READY, NAVAL_PLATE, 120, 198, 194, 38, naval_word(ready ? "Not yet..." : "Ready!"));
        t->off = !may_take(naval_session_my_ship());
        break;
    }
    case PREPARE: break; /* naval_prepare.c's */
    case RESULT: {
        int broken = naval_session_stage() == NAVAL_STAGE_BROKEN;
        t = naval_ui_add(ui, ID_AGAIN, NAVAL_PLATE, 40, 24, 240, 46, naval_word("Once more")), t->off = broken;
        t = naval_ui_add(ui, ID_DOCK, NAVAL_PLATE, 40, 76, 240, 46, naval_word("Another ship")), t->off = broken;
        t = naval_ui_add(ui, ID_SAY, NAVAL_PLATE, 40, 128, 240, 46, naval_word("Say...")), t->off = broken || m.way == PRACTICE;
        t->icon = "sign-speak";
        back_plate(NAVAL_SAYS("Leave"));
        break;
    }
    case TROUBLE:
        naval_ui_add(ui, ID_BACK, NAVAL_PLATE, 40, 128, 240, 46, naval_word("Back to harbour"));
        if (m.problem == NAVAL_PROBLEM_NOT_REACHED && m.trouble == NAVAL_TROUBLE_NONE && m.way == NAVAL_WAY_DIRECT &&
            naval_link_has_relay()) {
            t = naval_ui_add(ui, ID_ROOM, NAVAL_PLATE, 40, 76, 240, 46, naval_word("Harbour room"));
            t->icon = "way-room-small";
        }
        break;
    }
}

/* -- what is chosen ------------------------------------------------------------------------------------- */

static void ask(Question question)
{
    m.panel = ASKING;
    m.question = question;
    m.ui.focus = ID_NO;
}

static void change_ship(int step)
{
    int ship = naval_session_my_ship(), tries;

    for (tries = 0; tries < NAVAL_SHIPS; tries++) {
        ship = (ship + step + NAVAL_SHIPS) % NAVAL_SHIPS;
        if (may_take(ship)) break;
    }
    take_ship(ship);
}

static void say(int phrase)
{
    naval_session_say(phrase);
    m.said = phrase;
    m.said_at = m.now;
}

static NavalMenuNext leave_match(void)
{
    naval_session_leave();
    go(WAY, ID_LIST + m.way);
    return NAVAL_MENU_STAYS;
}

static NavalMenuNext chosen(int id)
{
    if (id < 0) return NAVAL_MENU_STAYS;
    m.changed = 1;
    if (m.panel == PHRASES) {
        if (id >= ID_PHRASE) say(id - ID_PHRASE);
        m.panel = NO_PANEL;
        m.ui.focus = ID_SAY;
        return NAVAL_MENU_STAYS;
    }
    if (m.panel == ASKING) {
        m.panel = NO_PANEL;
        if (m.question == ASK_LEAVE) {
            m.ui.focus = ID_BACK;
            return id == ID_YES ? leave_match() : NAVAL_MENU_STAYS;
        }
        m.ui.focus = ID_SHIPS;
        if (id == ID_YES) {
            m.reveal = 1;
            if (naval_session_is_host()) {
                NavalRules rules = naval_session_rules();
                rules.all_ships = 1;
                naval_session_set_rules(rules);
            }
        }
        return NAVAL_MENU_STAYS;
    }
    switch (m.screen) {
    case WHO:
        if (id == ID_BACK) return NAVAL_MENU_LEAVES;
        if (id == ID_UP || id == ID_DOWN) {
            m.first += id == ID_UP ? -1 : 1;
            break;
        }
        m.save = id - ID_LIST < m.saves_count ? id - ID_LIST : -1;
        go(WAY, ID_LIST + way_open(m.way));
        break;
    case WAY:
        if (id == ID_BACK) {
            go(WHO, ID_LIST + (m.save < 0 ? m.saves_count : m.save));
            break;
        }
        m.way = id - ID_LIST;
        if (m.way == PRACTICE) {
            begin_match(1);
            take_ship(first_ship());
            go(DOCK, ID_READY);
        } else go(ROLE, ID_LIST);
        break;
    case ROLE:
        if (id == ID_BACK) go(WAY, ID_LIST + m.way);
        else if (id == ID_LIST) host();
        else if (m.way == NAVAL_WAY_LOCAL) {
            open_link();
            naval_link_search(m.now);
            m.near_count = 0;
            go(NEAR, ID_LIST);
        } else enter_code(0);
        break;
    case HOSTING:
        if (id == ID_BACK) naval_link_close(), go(ROLE, ID_LIST);
        else enter_code(1);
        break;
    case ENTERING: {
        int length = (int)strlen(m.code);
        if (id == ID_BACK) {
            if (m.other) go(HOSTING, ID_OTHER);
            else go(ROLE, ID_LIST + 1);
        } else if (id == ID_ERASE) {
            if (length) m.code[length - 1] = 0;
            m.code_bad = 0;
            if (length == 1) m.ui.focus = ID_KEY;
        } else if (id == ID_GO) {
            if (m.other) {
                if (naval_link_other_code(m.code, m.now)) go(HOSTING, ID_BACK);
                else m.code_bad = 1;
            } else {
                open_link();
                if (naval_link_join((NavalWay)m.way, m.code, captain_name(), m.now)) go(JOINING, ID_BACK);
                else m.code_bad = 1;
            }
            if (m.code_bad) m.ui.focus = ID_ERASE;
        } else if (id >= ID_KEY && length < code_length()) {
            m.code[length] = ALPHABET[id - ID_KEY], m.code[length + 1] = 0;
            m.code_bad = 0;
            if (length + 1 == code_length()) m.ui.focus = ID_GO;
        }
        break;
    }
    case JOINING:
        naval_link_close();
        go(ROLE, ID_LIST + 1);
        break;
    case NEAR:
        if (id == ID_BACK) naval_link_close(), go(ROLE, ID_LIST + 1);
        else if (id - ID_LIST < m.near_count && naval_link_join_near(m.near[id - ID_LIST].id, captain_name(), m.now)) go(JOINING, ID_BACK);
        break;
    case DOCK:
        if (id == ID_PREVIOUS) change_ship(-1);
        else if (id == ID_NEXT) change_ship(1);
        else if (id == ID_READY) naval_session_ready(!naval_session_am_ready());
        else if (id == ID_SAY) m.panel = PHRASES, m.ui.focus = ID_PHRASE;
        else if (id == ID_PREPARE) naval_prepare_open(naval_session_my_ship(), known_pieces()), go(PREPARE, ID_PREPARE);
        else if (id == ID_SKILL) naval_session_practice_skill(m.skill = m.skill % 3 + 1);
        else if (id == ID_SHIPS) {
            NavalRules rules = naval_session_rules();
            if (rules.all_ships && naval_session_is_host() && m.reveal) {
                rules.all_ships = 0;
                m.reveal = 0;
                naval_session_set_rules(rules);
                take_ship(may_take(naval_session_my_ship()) ? naval_session_my_ship() : first_ship()); /* the pieces shown go too */
            } else ask(ASK_REVEAL);
        } else if (id == ID_BACK) {
            if (m.way == PRACTICE) return leave_match();
            ask(ASK_LEAVE);
        }
        break;
    case PREPARE: break;
    case RESULT:
        if (id == ID_AGAIN) naval_session_again();
        else if (id == ID_DOCK) naval_session_to_dock();
        else if (id == ID_SAY) m.panel = PHRASES, m.ui.focus = ID_PHRASE;
        else return leave_match();
        break;
    case TROUBLE:
        naval_session_leave();
        naval_link_close();
        if (id == ID_ROOM) m.way = NAVAL_WAY_ROOM, go(ROLE, ID_LIST);
        else go(WAY, ID_LIST + m.way);
        break;
    }
    return NAVAL_MENU_STAYS;
}

/* What happens without the captain: the link, the other captain. */
static NavalMenuNext goes_on(void)
{
    NavalStage stage = naval_session_stage();
    NavalLinkState link = naval_link_state();
    int heard;

    if (stage == NAVAL_STAGE_NONE) {
        naval_link_poll(m.now);
        link = naval_link_state();
        if (m.screen == NEAR) {
            NavalNear near[NAVAL_NEAR_MOST];
            int count = naval_link_near(near);
            if (count != m.near_count || memcmp(near, m.near, sizeof near[0] * (size_t)count)) {
                memcpy(m.near, near, sizeof near[0] * (size_t)count);
                m.near_count = count;
                m.changed = 1;
            }
        }
        if (m.screen == HOSTING || m.screen == JOINING || m.screen == NEAR || (m.screen == ENTERING && m.other)) {
            if (link == NAVAL_LINK_LINKED) begin_match(0), stage = naval_session_stage(), go(DOCK, ID_READY);
            else if (link == NAVAL_LINK_FAILED) trouble(NAVAL_TROUBLE_NONE);
        }
        if (stage == NAVAL_STAGE_NONE) return NAVAL_MENU_STAYS;
    }
    if (stage == NAVAL_STAGE_BROKEN && m.screen != TROUBLE && m.screen != RESULT) {
        trouble(naval_session_trouble());
        return NAVAL_MENU_STAYS;
    }
    if (stage == NAVAL_STAGE_DOCK && naval_session_my_ship() < 0) take_ship(first_ship());
    if (stage == NAVAL_STAGE_DOCK && m.screen == RESULT) go(DOCK, ID_READY);
    if (stage >= NAVAL_STAGE_PLANNING && stage < NAVAL_STAGE_OVER) return NAVAL_MENU_SAILS;
    while ((heard = naval_session_heard()) >= 0) m.heard = heard, m.heard_at = m.now, m.ui.sound = NAVAL_SOUND_MOVE;
    if (m.heard >= 0 && m.now - m.heard_at > 4000) m.heard = -1;
    if (m.said >= 0 && m.now - m.said_at > 4000) m.said = -1;
    return NAVAL_MENU_STAYS;
}

/* Whether anything the pictures show has changed: a sum of what is not already marked. */
static void look_for_changes(void)
{
    static uint32_t last;
    uint32_t sum = 2166136261u;
    int all[16], i;

    all[0] = naval_session_stage(), all[1] = naval_link_state(), all[2] = naval_session_my_ship();
    all[3] = naval_session_their_ship(), all[4] = naval_session_am_ready(), all[5] = naval_session_they_ready();
    all[6] = m.ui.focus, all[7] = m.ui.touched, all[8] = m.heard, all[9] = m.said, all[10] = naval_canvas_ready();
    all[11] = naval_link_code()[0], all[12] = naval_session_rules().all_ships, all[13] = naval_link_wants_other_code();
    all[14] = naval_session_they_again(), all[15] = m.panel * 8 + m.screen;
    for (i = 0; i < 16; i++) sum = (sum ^ (uint32_t)all[i]) * 16777619u;
    if (sum != last) m.changed = 1;
    last = sum;
    if (!m.changed && m.moves && m.frames % MOTION == 0) m.changed = 2; /* nothing else has */
}

NavalMenuNext naval_menu_step(const NavalInput *in, uint32_t now_ms)
{
    NavalMenuNext next;
    int i, id;

    m.now = now_ms;
    m.frames++;
    next = goes_on();
    if (next != NAVAL_MENU_STAYS) return next;
    for (i = 0; i < m.saves_count; i++) {
        snprintf(m.title[i], sizeof m.title[i], naval_word("Saved game %d"), m.saves[i].slot + 1);
        snprintf(m.detail[i], sizeof m.detail[i], naval_word("Lv %d  %d:%02d"), m.saves[i].level, m.saves[i].hours, m.saves[i].minutes);
    }
    if (m.screen == PREPARE) {
        int done = naval_prepare_step(in);
        m.ui.sound = naval_prepare_sound();
        if (naval_prepare_changed()) m.changed = 1;
        if (done) { /* the same press is not the dock's too */
            take_ship(naval_session_my_ship());
            go(DOCK, ID_READY);
            things();
            m.changed = 1;
        }
        look_for_changes();
        return NAVAL_MENU_STAYS;
    }
    things();
    if (in->pressed || in->down) m.wanted = 0;
    if (m.wanted && m.panel == NO_PANEL) /* the dock opens before the captains have told each other their ships */
        for (i = 0; i < m.ui.count; i++)
            if (m.ui.item[i].id == m.wanted && !m.ui.item[i].off) {
                if (m.ui.focus != m.wanted) m.ui.focus = m.wanted, m.changed = 1;
                m.wanted = 0;
            }
    /* The buttons' own ways, besides the focus. */
    if (m.panel == NO_PANEL && m.screen == DOCK && in->pressed & (NAVAL_KEY_L | NAVAL_KEY_R) && !naval_session_am_ready()) {
        change_ship(in->pressed & NAVAL_KEY_L ? -1 : 1);
        m.ui.sound = NAVAL_SOUND_MOVE;
        m.changed = 1;
        things(); /* what is drawn next */
        return NAVAL_MENU_STAYS;
    }
    if (m.panel == NO_PANEL && m.screen == ENTERING && in->pressed & NAVAL_KEY_Y && m.code[0]) {
        m.ui.sound = NAVAL_SOUND_BACK;
        next = chosen(ID_ERASE);
        things();
        look_for_changes();
        return next;
    }
    if (m.screen == WHO && m.panel == NO_PANEL) { /* the list goes on past what is shown */
        int at = m.ui.focus - ID_LIST;
        if (in->pressed & NAVAL_KEY_DOWN && at == m.first + LIST_SHOWN - 1 && at < m.saves_count) {
            m.first++, m.ui.focus++, m.ui.sound = NAVAL_SOUND_MOVE, m.changed = 1;
            things();
            return NAVAL_MENU_STAYS;
        }
        if (in->pressed & NAVAL_KEY_UP && at == m.first && m.first > 0) {
            m.first--, m.ui.focus--, m.ui.sound = NAVAL_SOUND_MOVE, m.changed = 1;
            things();
            return NAVAL_MENU_STAYS;
        }
    }
    if (in->pressed & NAVAL_KEY_B) {
        m.ui.sound = NAVAL_SOUND_BACK;
        next = chosen(m.panel == ASKING ? ID_NO : ID_BACK);
    } else {
        id = naval_ui_step(&m.ui, in);
        if (id == ID_BACK || id == ID_NO || id == ID_ERASE) m.ui.sound = NAVAL_SOUND_BACK;
        next = chosen(id);
    }
    things(); /* as they are after it */
    look_for_changes();
    return next;
}

int naval_menu_changed(void)
{
    int changed = m.changed;
    m.changed = 0;
    return changed;
}

/* The story's own songs: 312 is the one of the crew's meetings ("Let's decide where to go next!"), 370 the one of setting out
 * ("Prepare for departure!", "Battlestations!"), for a match's result. */
int naval_menu_song(void) { return m.screen == RESULT ? 370 : 312; }

int naval_menu_sound(void)
{
    int sound = m.ui.sound;
    m.ui.sound = NAVAL_SOUND_NONE;
    return sound;
}

/* -- the top screen ------------------------------------------------------------------------------------- */

static void waiting(NavalCanvas *c, int x, int y, const char *text)
{
    static const char *const dots[4] = {"", ".", "..", "..."};
    char line[80];

    naval_put(c, "sign-glass", x, y - 4);
    snprintf(line, sizeof line, "%s%s", text, dots[m.frames / MOTION % 4]);
    m.moves = 1;
    naval_text(c, x + 22, y, line, NAVAL_INK, 0);
}

static void draw_stones(NavalCanvas *c, int y, const char *code, int sockets)
{
    int i, x = 200 - (6 * 56 - 12) / 2;

    for (i = 0; i < 6; i++, x += 56) {
        if ((int)strlen(code) > i) {
            int stone = (code[i] - '0') % 6;
            naval_put(c, stones[stone], x, y);
            naval_text(c, x + 22, y + 48, naval_word(stone_names[stone]), NAVAL_INK, NAVAL_CENTRE);
        } else if (sockets) naval_stretch(c, "square", x, y, 44, 44, 6, 6, 6, 6, 160);
    }
}

static void draw_letters(NavalCanvas *c, int y, const char *code, int sockets)
{
    int i, x = 200 - (12 * 26 + 2 * 14) / 2;

    for (i = 0; i < NAVAL_DIRECT_CODE; i++, x += 26 + (i % 4 == 0 && i ? 14 : 0)) {
        char letter[2] = {0, 0};
        if ((int)strlen(code) > i) letter[0] = code[i];
        if (!letter[0] && !sockets) break;
        naval_stretch(c, letter[0] ? "square-on" : "square", x, y, 24, 32, 5, 5, 5, 5, letter[0] ? 255 : 160);
        if (letter[0]) naval_text(c, x + 12, y + 4, letter, NAVAL_INK, NAVAL_BIG | NAVAL_CENTRE);
    }
}

static void draw_code(NavalCanvas *c, int y, const char *code, int sockets)
{
    if (m.way == NAVAL_WAY_DIRECT) draw_letters(c, y + 6, code, sockets);
    else draw_stones(c, y, code, sockets);
}

static void top_who(NavalCanvas *c)
{
    int at = m.ui.focus - ID_LIST, i, x, y, n = 0, pieces = 0;
    uint32_t ships = guest_ships();
    NavalKnown known;
    char line[80];

    naval_heading(c, 0, 14, naval_word("Choose a saved game"));
    if (at < 0 || at > m.saves_count) at = m.save < 0 ? m.saves_count : m.save;
    naval_card(c, 20, 54, 360, 58);
    naval_known_common(&known);
    naval_text(c, 34, 60, captain_name(), NAVAL_INK, NAVAL_BIG);
    if (at < m.saves_count) {
        const NavalSave *s = &m.saves[at];
        ships |= s->ships;
        known = s->pieces;
        snprintf(line, sizeof line, naval_word("Saved game %d"), s->slot + 1);
        naval_text(c, 366, 62, line, NAVAL_INK, NAVAL_RIGHT);
        snprintf(line, sizeof line, naval_word("Lv %d  %d:%02d"), s->level, s->hours, s->minutes);
        naval_text(c, 366, 76, line, NAVAL_INK, NAVAL_RIGHT);
        naval_text(c, 34, 92, s->place, NAVAL_INK_SOFT, 0);
        naval_text(c, 366, 92, naval_word("Your game is only read"), NAVAL_INK_SOFT, NAVAL_RIGHT);
    } else {
        naval_text(c, 366, 62, naval_word("No saved game"), NAVAL_INK, NAVAL_RIGHT);
        naval_text(c, 34, 92, naval_word("Sails with the ships anyone may borrow."), NAVAL_INK_SOFT, 0);
    }
    for (i = 0; i < NAVAL_SHIPS; i++) n += ships >> i & 1;
    naval_card(c, 20, 118, 360, 108);
    for (i = 1; i < NAVAL_PIECES; i++) pieces += naval_knows(&known, i);
    naval_text(c, 34, 124, naval_word("Ships to choose from"), NAVAL_INK, 0);
    snprintf(line, sizeof line, naval_word("%d, and %d things to put on them"), n, pieces);
    naval_text(c, 366, 124, line, NAVAL_INK, NAVAL_RIGHT);
    {   /* as large as they fit */
        int columns = 1, rows, shown = 0, w, h, k, best = 0;
        for (k = 3; k <= 11; k++) {
            int across = 340 / k * 100 / 76, down = 84 / ((n + k - 1) / k) * 100 / 48, size = across < down ? across : down;
            if (size > best) best = size, columns = k;
        }
        rows = (n + columns - 1) / columns, w = 340 / columns, h = 84 / rows;
        if (w > 90) w = 90;
        if (h > 60) h = 60;
        for (i = 0; i < NAVAL_SHIPS; i++) {
            const NavalPicture *p = naval_portrait(i, 0);
            int in_row;
            if (!(ships >> i & 1)) continue;
            in_row = n - shown / columns * columns < columns ? n - shown / columns * columns : columns;
            x = 30 + (340 - in_row * w) / 2 + shown % columns * w, y = 138 + (84 - rows * h) / 2 + shown / columns * h;
            naval_draw_within(c, p, x, y, w - 2, h - 2);
            shown++;
        }
    }
}

static void picture_and_words(NavalCanvas *c, const char *picture, const char *heading, const char *const *lines, int count)
{
    int i, y = 62;

    naval_heading(c, 0, 14, naval_word(heading));
    naval_put(c, picture, 24, 64);
    naval_card(c, 168, 56, 216, 148);
    for (i = 0; i < count; i++) {
        y += naval_paragraph(c, 180, y + 6, 192, naval_word(lines[i]), i ? NAVAL_INK_SOFT : NAVAL_INK, 0) + 6;
    }
}

static void top_way(NavalCanvas *c)
{
    static const char *const words[4][4] = {
        {NAVAL_SAYS("Meet in a harbour over the internet."), NAVAL_SAYS("You say six moon stones to your friend."),
         NAVAL_SAYS("Works behind any router."), NAVAL_SAYS("Goes through a small relay.")},
        {NAVAL_SAYS("Your two consoles, over the internet, with nothing between them."), NAVAL_SAYS("You say twelve letters to your friend."),
         NAVAL_SAYS("Works in about 7 or 8 of 10 homes. If it does not, the harbour does.")},
        {NAVAL_SAYS("A captain beside you."), NAVAL_SAYS("Nothing to say or type: the captains near are listed."), NAVAL_SAYS("No internet needed.")},
        {NAVAL_SAYS("A duel against a captain of the harbour."), NAVAL_SAYS("Learn the orders and the winds alone."), NAVAL_SAYS("No other console needed.")}
    };
    static const char *const shut[2][4] = {
        {NAVAL_SAYS("This game was made without a harbour to meet in."), NAVAL_SAYS("The other ways need none."),
         NAVAL_SAYS("The project's README says how to give it one.")},
        {NAVAL_SAYS("Your two consoles, over the internet, with nothing between them."), NAVAL_SAYS("You say twelve letters to your friend."),
         NAVAL_SAYS("Works in about 7 or 8 of 10 homes.")}
    };
    static const char *const pictures[4] = {"way-room", "way-direct", "way-local", "way-practice"};
    static const char *const names[4] = {NAVAL_SAYS("Harbour room"), NAVAL_SAYS("Direct course"), NAVAL_SAYS("Side by side"), NAVAL_SAYS("Practice")};
    int at = m.ui.focus - ID_LIST;

    if (at < 0 || at > 3) at = way_open(m.way);
    if (at < 2 && !naval_link_has_relay()) picture_and_words(c, pictures[at], names[at], shut[at], 3);
    else picture_and_words(c, pictures[at], names[at], words[at], words[at][3] ? 4 : 3);
}

static void top_role(NavalCanvas *c)
{
    static const char *const words[3][2][2] = {
        {{NAVAL_SAYS("You open the room and get its six stones."), NAVAL_SAYS("Say them to your friend by phone, by message or aloud.")},
         {NAVAL_SAYS("Your friend has opened a room."), NAVAL_SAYS("Press the six stones they say to you.")}},
        {{NAVAL_SAYS("You get a code of twelve letters."), NAVAL_SAYS("Say it to your friend. Sometimes theirs is needed too.")},
         {NAVAL_SAYS("Your friend has a code."), NAVAL_SAYS("Enter its twelve letters.")}},
        {{NAVAL_SAYS("You wait for a captain near."), NAVAL_SAYS("They will see your name.")}, {NAVAL_SAYS("Look for the captains who wait near."), NAVAL_SAYS("Then choose one.")}}
    };
    static const char *const pictures[3] = {"way-room", "way-direct", "way-local"};
    static const char *const names[3] = {NAVAL_SAYS("Harbour room"), NAVAL_SAYS("Direct course"), NAVAL_SAYS("Side by side")};
    int at = m.ui.focus == ID_LIST + 1;

    picture_and_words(c, pictures[m.way], names[m.way], words[m.way][at], 2);
}

static void top_hosting(NavalCanvas *c)
{
    NavalLinkState state = naval_link_state();

    naval_heading(c, 0, 14, naval_word(m.way == NAVAL_WAY_LOCAL ? "Waiting near" : "Say this code"));
    naval_card(c, 20, 58, 360, 110);
    if (m.way == NAVAL_WAY_LOCAL) {
        naval_text(c, 200, 78, captain_name(), NAVAL_INK, NAVAL_BIG | NAVAL_CENTRE);
        naval_text(c, 200, 116, naval_word("Your friend sees this name on their list."), NAVAL_INK_SOFT, NAVAL_CENTRE);
    } else if (naval_link_code()[0]) {
        draw_code(c, 76, naval_link_code(), 0);
        if (m.way == NAVAL_WAY_DIRECT) naval_text(c, 200, 130, naval_word("There is no letter I, L, O or U."), NAVAL_INK_SOFT, NAVAL_CENTRE);
    }
    naval_card(c, 40, 184, 320, 32);
    waiting(c, 58, 194, naval_word(state == NAVAL_LINK_OPENING ? "Asking for a code" : "Waiting for a captain"));
}

static void top_entering(NavalCanvas *c)
{
    naval_heading(c, 0, 14, naval_word(m.other ? "Their code" : "Enter the code"));
    naval_card(c, 20, 58, 360, 110);
    draw_code(c, 76, m.code, 1);
    naval_card(c, 40, 184, 320, 32);
    naval_text(c, 200, 194, naval_word(m.code_bad ? "That is not a code: check it with your friend."
                                       : m.way == NAVAL_WAY_DIRECT ? "The twelve letters your friend says."
                                                                    : "The six stones, in the order they say."),
               m.code_bad ? 0xA01008 : NAVAL_INK, NAVAL_CENTRE);
}

static void top_joining(NavalCanvas *c)
{
    naval_heading(c, 0, 14, naval_word("On the way"));
    naval_card(c, 20, 58, 360, 110);
    if (naval_link_wants_other_code() && naval_link_code()[0]) {
        naval_text(c, 200, 70, naval_word("Your friend's router is shy: say this code back."), NAVAL_INK, NAVAL_CENTRE);
        draw_letters(c, 92, naval_link_code(), 0);
        naval_text(c, 200, 138, naval_word("They press \"Their code...\" and enter it."), NAVAL_INK_SOFT, NAVAL_CENTRE);
    } else if (m.way != NAVAL_WAY_LOCAL) draw_code(c, 76, m.code, 0);
    naval_card(c, 40, 184, 320, 32);
    waiting(c, 58, 194, naval_word("Looking for your friend"));
}

static void top_near(NavalCanvas *c)
{
    static const char *const words[2] = {NAVAL_SAYS("The captains who wait near are listed below."), NAVAL_SAYS("Choose the one you want to meet.")};
    picture_and_words(c, "way-local", NAVAL_SAYS("Captains near"), words, 2);
    naval_card(c, 168, 170, 216, 32);
    if (!m.near_count) waiting(c, 180, 180, naval_word("Looking around"));
    else {
        char line[48];
        snprintf(line, sizeof line, naval_word("Found: %d"), m.near_count);
        naval_text(c, 180, 180, line, NAVAL_INK, 0);
    }
}

static void bubble(NavalCanvas *c, int x, int y, const char *text, int right)
{
    int w = naval_text_width(text, 0) + 20;
    if (right) x -= w;
    naval_stretch(c, "tip", x, y, w, 26, 6, 6, 6, 6, 255);
    naval_text(c, x + 10, y + 7, text, NAVAL_INK, 0);
}

static void draw_ship(NavalCanvas *c, int ship, int x, int y, int mirror, int grey)
{
    const NavalPicture *p = naval_portrait(ship, 1);
    int how = (mirror ? NAVAL_MIRROR : 0) | (grey ? NAVAL_GREY : 0) | (knows(ship) ? 0 : NAVAL_SILHOUETTE);
    int sway[8] = {0, 0, 1, 1, 2, 1, 1, 0}; /* at anchor in the wind */

    if (!p || ship < 0) return;
    naval_draw(c, p, x, y + sway[(m.frames / MOTION + (mirror ? 3u : 0u)) % 8], 255, how);
    m.moves = 1;
}

#define NAME_PLACE 148 /* beside the mark of a ready captain */

static void top_dock(NavalCanvas *c)
{
    int my = naval_session_my_ship(), their = naval_session_their_ship();
    const char *name = naval_session_their_name();
    int meeting = naval_session_stage() == NAVAL_STAGE_MEETING;

    naval_card(c, 0, 10, 188, 32);
    naval_text(c, 10, naval_text_width(captain_name(), NAVAL_BIG) <= NAME_PLACE ? 14 : 20, captain_name(), NAVAL_INK, naval_text_width(captain_name(), NAVAL_BIG) <= NAME_PLACE ? NAVAL_BIG : 0);
    naval_card(c, 212, 10, 188, 32);
    naval_text(c, 390, naval_text_width(name, NAVAL_BIG) <= NAME_PLACE ? 14 : 20, meeting ? "..." : name, NAVAL_INK,
               (naval_text_width(name, NAVAL_BIG) <= NAME_PLACE ? NAVAL_BIG : 0) | NAVAL_RIGHT);
    draw_ship(c, my, 22, 62, 0, 0);
    if (m.way == PRACTICE && their < 0) {
        naval_text(c, 302, 96, "???", NAVAL_CREAM, NAVAL_BIG | NAVAL_CENTRE | NAVAL_SHADOW);
    } else draw_ship(c, their, 226, 62, 1, 0);
    naval_text(c, 200, 98, naval_word("vs"), NAVAL_GOLD, NAVAL_BIG | NAVAL_CENTRE | NAVAL_SHADOW);
    naval_text(c, 98, 162, ship_name(my), NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
    if (m.way == PRACTICE && their < 0) naval_text(c, 302, 162, naval_word("A ship by lot"), NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
    else naval_text(c, 302, 162, their < 0 ? naval_word("Choosing...") : ship_name(their), NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
    if (naval_session_am_ready()) naval_put(c, "sign-check", 164, 16);
    if (naval_session_they_ready()) naval_put(c, "sign-check", 216, 16);
    if (m.said >= 0) bubble(c, 8, 44, naval_phrase(m.said), 0);
    if (m.heard >= 0) bubble(c, 392, 44, naval_phrase(m.heard), 1);
    naval_card(c, 74, 200, 252, 30);
    if (naval_session_away()) waiting(c, 88, 209, naval_word("The other captain is out of reach"));
    else if (meeting) waiting(c, 88, 209, naval_word("The captains greet each other"));
    else if (naval_session_am_ready() && !naval_session_they_ready() && m.way != PRACTICE) waiting(c, 88, 209, naval_word("Waiting for the other captain"));
    else naval_text(c, 200, 209, naval_word("Fair duel: every ship bears the same."), NAVAL_INK, NAVAL_CENTRE);
}

static void top_result(NavalCanvas *c)
{
    const NavalMatch *match = naval_session_match();
    int mine = naval_session_side(), won = match->end != NAVAL_DRAW && match->winner == mine, draw = match->end == NAVAL_DRAW;
    static const char *const codes[4] = {"", "-fr", "-es", "-de"}; /* the word is a picture of its own in each language */
    const NavalPicture *word;
    char line[64];
    int i;

    snprintf(line, sizeof line, "word-%s%s", draw ? "draw" : won ? "victory" : "defeat", port_language() > 0 ? codes[port_language()] : "");
    word = naval_picture(line);

    if (word) naval_draw(c, word, 200 - word->w / 2, 70 - word->h, 255, 0);
    draw_ship(c, match->side[mine].ship.id, 22, 70, 0, !won && !draw);
    draw_ship(c, match->side[mine ^ 1].ship.id, 226, 70, 1, won);
    naval_card(c, 20, 172, 360, 58);
    for (i = 0; i < 2; i++) {
        const NavalSide *side = &match->side[i ? mine ^ 1 : mine];
        int x = i ? 366 : 34, how = i ? NAVAL_RIGHT : 0;
        naval_text(c, x, 178, ship_name(side->ship.id), NAVAL_INK, how);
        snprintf(line, sizeof line, naval_word("Hull %d/%d"), (int)side->hull, (int)side->ship.hull);
        naval_text(c, x, 193, line, NAVAL_INK_SOFT, how);
        snprintf(line, sizeof line, naval_word("Damage dealt %d"), (int)side->dealt);
        naval_text(c, x, 208, line, NAVAL_INK_SOFT, how);
    }
    snprintf(line, sizeof line, naval_word("Turns %d"), match->turn > NAVAL_TURNS ? NAVAL_TURNS : match->turn);
    naval_text(c, 200, 178, line, NAVAL_INK, NAVAL_CENTRE);
    if (m.said >= 0) bubble(c, 8, 74, naval_phrase(m.said), 0);
    if (m.heard >= 0) bubble(c, 392, 74, naval_phrase(m.heard), 1);
    if (naval_session_they_again()) bubble(c, 392, 140, naval_word("wants another!"), 1);
}

static const char *what_happened(void)
{
    switch (m.trouble) {
    case NAVAL_TROUBLE_VERSION: return NAVAL_SAYS("The two games are of different versions. Both captains need the same one.");
    case NAVAL_TROUBLE_STATE: return NAVAL_SAYS("The two consoles saw different battles, so this one has no winner.");
    case NAVAL_TROUBLE_CHEAT: return NAVAL_SAYS("The other console sent orders that cannot be. The battle has no winner.");
    case NAVAL_TROUBLE_LEFT: return NAVAL_SAYS("The other captain has left.");
    default: break;
    }
    switch (m.problem) {
    case NAVAL_PROBLEM_NO_NETWORK: return NAVAL_SAYS("This console is not on a network. Check its internet settings.");
    case NAVAL_PROBLEM_NO_SERVICE: return NAVAL_SAYS("The harbour does not answer. Try again in a while, or another way to meet.");
    case NAVAL_PROBLEM_NO_ROOM: return NAVAL_SAYS("There is no room with those stones. Rooms close when their captain leaves.");
    case NAVAL_PROBLEM_FULL: return NAVAL_SAYS("That room has its captains already.");
    case NAVAL_PROBLEM_BAD_CODE: return NAVAL_SAYS("That is not a code. Check it with your friend.");
    case NAVAL_PROBLEM_NOT_REACHED:
        return m.way != NAVAL_WAY_DIRECT ? NAVAL_SAYS("The other captain could not be reached.")
             : naval_link_has_relay() ? NAVAL_SAYS("Your consoles could not hear each other: one of the routers does not let them. The harbour room works for everyone.")
                                      : NAVAL_SAYS("Your consoles could not hear each other: one of the routers does not let them. Another network may.");
    case NAVAL_PROBLEM_LEFT: return NAVAL_SAYS("The other captain has left.");
    case NAVAL_PROBLEM_LOST: return NAVAL_SAYS("The other captain has not been heard for too long.");
    case NAVAL_PROBLEM_VERSION: return NAVAL_SAYS("The two games are of different versions. Both captains need the same one.");
    default: return NAVAL_SAYS("The link was lost.");
    }
}

void naval_menu_top(NavalCanvas *c)
{
    m.moves = 0;
    naval_clip_none(c);
    naval_put(c, m.screen == DOCK || m.screen == RESULT ? "sky" : "sheet-top", 0, 0);
    switch (m.screen) {
    case WHO: top_who(c); break;
    case WAY: top_way(c); break;
    case ROLE: top_role(c); break;
    case HOSTING: top_hosting(c); break;
    case ENTERING: top_entering(c); break;
    case JOINING: top_joining(c); break;
    case NEAR: top_near(c); break;
    case DOCK: top_dock(c); break;
    case PREPARE:
        naval_prepare_top(c);
        if (m.heard >= 0) bubble(c, 392, 206, naval_phrase(m.heard), 1);
        break;
    case RESULT: top_result(c); break;
    case TROUBLE:
        naval_heading(c, 0, 14, naval_word("No battle"));
        naval_card(c, 40, 76, 320, 96);
        naval_paragraph(c, 56, 92, 288, naval_word(what_happened()), NAVAL_INK, 0);
        break;
    }
}

/* -- the bottom screen ---------------------------------------------------------------------------------- */

static void figure(NavalCanvas *c, int y, const char *name, int value, int least, int most, int shown)
{
    static const char *const names[] = {NAVAL_SAYS("Hull"), NAVAL_SAYS("Armour"), NAVAL_SAYS("Magic"), NAVAL_SAYS("Dodge"), NAVAL_SAYS("Spirit")};
    int left = 0, i;

    for (i = 0; i < 5; i++) if (naval_text_width(naval_word(names[i]), 0) > left) left = naval_text_width(naval_word(names[i]), 0);
    left += 22;
    naval_text(c, 16, y, naval_word(name), NAVAL_INK, 0);
    naval_bar(c, left, y + 1, 122 - left, 9, value - least, most - least, 0x58B848);
    naval_number(c, 156, y, shown, NAVAL_INK, NAVAL_RIGHT);
}

static void bottom_dock(NavalCanvas *c)
{
    int ship = naval_session_my_ship(), i, y = 56;
    NavalShip figures;

    naval_card(c, 48, 8, 224, 38);
    naval_text(c, 160, naval_text_width(ship_name(ship), NAVAL_BIG) < 212 ? 15 : 21, ship_name(ship), NAVAL_INK,
               (naval_text_width(ship_name(ship), NAVAL_BIG) < 212 ? NAVAL_BIG : 0) | NAVAL_CENTRE);
    naval_card(c, 6, 50, 308, 102);
    if (ship < 0) return;
    naval_fit_ship(ship, naval_session_my_fit(), &figures);
    figure(c, 57, NAVAL_SAYS("Hull"), figures.hull, 10000, 26500, figures.hull);
    figure(c, 75, NAVAL_SAYS("Armour"), figures.defence, 20, 100, figures.defence);
    figure(c, 93, NAVAL_SAYS("Magic"), figures.shield, 0, 100, figures.shield); /* the armour against it */
    figure(c, 111, NAVAL_SAYS("Dodge"), figures.dodge, 0, 34, figures.dodge);
    figure(c, 129, NAVAL_SAYS("Spirit"), figures.spirit_most, 14, 30, figures.spirit_most);
    naval_fill(c, 164, 58, 1, 86, 0x8A6C40, 255);
    for (i = 0; i < NAVAL_WEAPONS; i++) {
        const NavalWeapon *w = &figures.weapon[i];
        const char *name = i < NAVAL_MOUNTS ? naval_piece_name(w->piece, ship) : naval_great_name(ship);
        if (w->kind == NAVAL_NO_WEAPON) continue;
        naval_put(c, naval_weapon_icon(w->kind, 1), 168, y - 3);
        naval_clip(c, 188, y, 101, 14);
        naval_text(c, 188, y, name, NAVAL_INK, 0);
        naval_clip_none(c);
        naval_number(c, 308, y, w->power, NAVAL_INK_SOFT, NAVAL_RIGHT);
        y += 19;
    }
}

void naval_menu_bottom(NavalCanvas *c)
{
    if (m.screen == PREPARE && m.panel == NO_PANEL) {
        naval_prepare_bottom(c);
        return;
    }
    naval_clip_none(c);
    naval_put(c, "sheet-bottom", 0, 0);
    if (m.panel == PHRASES) naval_text(c, 160, 10, naval_word("What do you say?"), NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
    else if (m.panel == ASKING) {
        naval_card(c, 16, 40, 288, 112);
        naval_paragraph(c, 30, 52, 260, naval_word(m.question == ASK_LEAVE ? "Leave the other captain and this room?"
            : "Every ship of the whole story will be shown, with its name. That gives part of the story away.\n\nShow them?"), NAVAL_INK, 0);
    } else switch (m.screen) {
    case HOSTING: case JOINING: {
        const char *code = m.screen == HOSTING ? naval_link_code() : m.code;
        int i;
        naval_card(c, 16, 40, 288, 112);
        if (m.way == NAVAL_WAY_ROOM && code[0]) {
            for (i = 0; i < NAVAL_ROOM_STONES; i++) naval_put(c, small_stones[(code[i] - '0') % 6], 82 + 27 * i, 62);
        } else if (m.way == NAVAL_WAY_DIRECT && code[0]) {
            char parts[16];
            snprintf(parts, sizeof parts, "%.4s %.4s %.4s", code, code + 4, code + 8);
            naval_text(c, 160, 62, parts, NAVAL_INK, NAVAL_BIG | NAVAL_CENTRE);
        }
        naval_paragraph(c, 30, 104, 260, naval_word(m.screen == JOINING ? "The battle's dock opens as soon as your friend is found."
            : m.way == NAVAL_WAY_LOCAL ? "Keep the console open: your friend chooses \"Look around\"."
                                       : "Keep the console open while your friend enters it."), NAVAL_INK, NAVAL_CENTRE);
        break;
    }
    case ENTERING:
        naval_card(c, 60, 6, 200, 36);
        if (m.way == NAVAL_WAY_DIRECT) {
            char parts[16];
            snprintf(parts, sizeof parts, "%.4s %.4s %.4s", m.code, strlen(m.code) > 4 ? m.code + 4 : "", strlen(m.code) > 8 ? m.code + 8 : "");
            naval_text(c, 160, 12, parts, NAVAL_INK, NAVAL_BIG | NAVAL_CENTRE);
        } else {
            int i;
            for (i = 0; i < NAVAL_ROOM_STONES; i++) {
                if ((int)strlen(m.code) > i) naval_put(c, small_stones[(m.code[i] - '0') % 6], 80 + 27 * i, 12);
                else naval_fill(c, 86 + 27 * i, 22, 12, 3, NAVAL_INK_SOFT, 255);
            }
        }
        break;
    case NEAR:
        if (!m.near_count) {
            naval_card(c, 16, 60, 288, 60);
            naval_text(c, 160, 84, naval_word("No captain near yet."), NAVAL_INK, NAVAL_CENTRE);
        }
        break;
    case DOCK: bottom_dock(c); break;
    default: break;
    }
    naval_ui_draw(&m.ui, c);
}
