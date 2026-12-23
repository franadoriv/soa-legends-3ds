/* The captain's table (docs/naval-battles.md, "The order table"): the bottom screen while a match's battle runs. While a
 * turn is planned it holds the winds of the four phases, the orders placed and the orders there are, or, looking ahead, the
 * winds of the next turn; while the turn is shown, what each ship did, as the top screen comes to it. */
#include <stdio.h>
#include <string.h>

#include "naval_menu.h"
#include "naval_session.h"

enum { CANNON, BATTERY, TORPEDO, GREAT, GUARD, FOCUS, REPAIR, KINDS }; /* the sockets, from the left */
enum { ID_CLOSE = 1, ID_SURRENDER, ID_SURE, ID_PHRASE = 100 };

static const char *const tokens[KINDS] = {"order-cannon", "order-battery", "order-torpedo", "order-great", "order-guard", "order-focus", "order-repair"};

static const char *const small_tokens[KINDS] = {"order-cannon-small", "order-battery-small", "order-torpedo-small", "order-great-small",
                                                "order-guard-small", "order-focus-small", "order-repair-small"};

/* The picture's places (port/3ds/naval/table.png). */
static const int column_x[NAVAL_PHASES] = {45, 112, 179, 246}, column_w = 65;
static const int socket_x[KINDS] = {27, 71, 115, 159, 204, 248, 292};
#define SOCKET_Y 162
#define GRID_Y 39
#define GRID_BOTTOM 135

static struct {
    NavalOrders orders;
    int filled;         /* a bit for each phase with an order placed */
    int phase, kind;    /* what the buttons act on */
    int aiming;         /* a torpedo placed in `phase` waits for the phase it hits in: `arrival`; 0 no */
    int arrival;        /* as NavalOrder.phase: from NAVAL_PHASES on, the next turn's */
    int ahead;          /* the next turn's winds are looked at */
    int warning;        /* a torpedo comes in this turn, and nothing has been pressed yet */
    int turn;           /* the orders are this turn's */
    int panel;          /* 1 the phrases, 2 "do you surrender?" */
    NavalUi ui;
    int was_down, held; /* the stylus: the socket it took, -1 none */
    int x, y;
    int refused;        /* frames in which the foot says why not */
    NavalRefusal why;
    int seen_phase, seen_acts;
    int heard, said, heard_frames, said_frames;
    int sound, changed;
    unsigned frames;
} t;

static int mine(void) { return naval_session_side(); }
static const NavalShip *my_ship(void) { return &naval_session_match()->side[mine()].ship; }

static int weapon_of(const NavalShip *ship, int kind)
{
    int i;
    for (i = 0; i < NAVAL_WEAPONS; i++)
        if (ship->weapon[i].kind == kind) return i; /* CANNON to GREAT are the weapons' kinds */
    return -1;
}

static int kind_of(const NavalShip *ship, int kind, int weapon)
{
    if (kind == NAVAL_GUARD) return GUARD;
    if (kind == NAVAL_REPAIR) return REPAIR;
    if (kind == NAVAL_FIRE && weapon < NAVAL_WEAPONS && ship->weapon[weapon].kind != NAVAL_NO_WEAPON) return ship->weapon[weapon].kind;
    return FOCUS;
}

static int make_order(int kind, int phase, NavalOrder *order)
{
    memset(order, 0, sizeof *order);
    if (kind <= GREAT) {
        int weapon = weapon_of(my_ship(), kind);
        if (weapon < 0) return 0;
        order->kind = NAVAL_FIRE, order->weapon = (uint8_t)weapon;
        if (kind == TORPEDO) order->phase = (uint8_t)(phase + 1);
    } else order->kind = kind == GUARD ? NAVAL_GUARD : kind == REPAIR ? NAVAL_REPAIR : NAVAL_FOCUS;
    return 1;
}

/* The columns are the next turn's: looked at, or a torpedo is being aimed there. */
static int looks_ahead(void) { return t.aiming ? t.arrival >= NAVAL_PHASES : t.ahead; }
static int may_look(void) { return naval_session_match()->turn < NAVAL_TURNS; }

/* How many of a side's torpedoes of the turn before hit in this phase. */
static int coming(int side, int phase)
{
    const NavalComing *torpedo = naval_session_match()->side[side].coming;
    int i, count = 0;
    for (i = 0; i < NAVAL_PHASES; i++) count += torpedo[i].weapon && torpedo[i].phase == phase;
    return count;
}

static NavalRefusal refusal(int kind, int phase)
{
    NavalOrder order;
    if (!make_order(kind, phase, &order)) return NAVAL_NOT_ARMED;
    return naval_order_refused(naval_session_match(), mine(), &t.orders, phase, &order);
}

void naval_table_open(void)
{
    memset(&t, 0, sizeof t);
    t.held = t.heard = t.said = -1;
    t.sound = NAVAL_SOUND_NONE;
    t.ui.touched = -1;
    t.changed = 1;
}

void naval_table_seen(int phase, int acts)
{
    if (phase != t.seen_phase || acts != t.seen_acts) t.changed = 1;
    t.seen_phase = phase, t.seen_acts = acts;
}

/* -- planning ------------------------------------------------------------------------------------------- */

static void refuse(NavalRefusal why)
{
    t.why = why;
    t.refused = 150;
    t.sound = NAVAL_SOUND_BACK;
}

static void next_phase(void)
{
    int i;
    for (i = 1; i < NAVAL_PHASES; i++)
        if (!(t.filled >> (t.phase + i) % NAVAL_PHASES & 1)) {
            t.phase = (t.phase + i) % NAVAL_PHASES;
            return;
        }
}

static void place(int kind, int phase)
{
    NavalOrder order;
    NavalRefusal why = refusal(kind, phase);

    t.phase = phase;
    t.kind = kind;
    t.aiming = t.ahead = 0;
    if (why != NAVAL_ALLOWED) {
        refuse(why);
        return;
    }
    make_order(kind, phase, &order);
    t.orders.phase[phase] = order;
    t.filled |= 1 << phase;
    t.refused = 0;
    t.sound = NAVAL_SOUND_CHOOSE;
    if (kind == TORPEDO && naval_reach(naval_session_match(), phase) > phase + 1) t.aiming = 1, t.arrival = phase + 1;
    else next_phase();
}

static void take_back(int phase)
{
    if (!(t.filled >> phase & 1)) return;
    memset(&t.orders.phase[phase], 0, sizeof t.orders.phase[phase]);
    t.filled &= ~(1 << phase);
    t.sound = NAVAL_SOUND_BACK;
}

static void hit_in(int phase)
{
    if (phase <= t.phase || phase > naval_reach(naval_session_match(), t.phase)) return;
    t.orders.phase[t.phase].phase = (uint8_t)phase;
    t.aiming = 0;
    t.sound = NAVAL_SOUND_CHOOSE;
    next_phase();
}

/* The other turn's columns: for the torpedo being aimed, when it can hit in both, or to look at the winds. */
static int other_turn(int act)
{
    if (t.aiming) {
        if (t.phase + 1 >= NAVAL_PHASES || naval_reach(naval_session_match(), t.phase) < NAVAL_PHASES) return 0;
        if (act) t.arrival = t.arrival < NAVAL_PHASES ? NAVAL_PHASES : t.phase + 1;
    } else {
        if (!may_look()) return 0;
        if (act) t.ahead = !t.ahead;
    }
    if (act) t.sound = NAVAL_SOUND_MOVE;
    return 1;
}

static void send_orders(void)
{
    if (!naval_session_table_open()) return;
    t.aiming = t.ahead = 0;
    naval_session_order(&t.orders);
    t.sound = NAVAL_SOUND_CHOOSE;
}

static int column_at(int x, int y)
{
    int i;
    if (y < GRID_Y || y >= GRID_BOTTOM) return -1;
    for (i = 0; i < NAVAL_PHASES; i++)
        if (x >= column_x[i] - 1 && x <= column_x[i] + column_w) return i;
    return -1;
}

static int socket_at(int x, int y)
{
    int i;
    if (y < SOCKET_Y - 23 || y > SOCKET_Y + 23) return -1;
    for (i = 0; i < KINDS; i++)
        if (x >= socket_x[i] - 22 && x < socket_x[i] + 22) return i;
    return -1;
}

static int on_button(int x, int y) { return x >= 232 && y >= 188; }
static int on_turn(int x, int y) { return x < 88 && y < GRID_Y - 6; }
static int on_menu(int x, int y) { return x < 44 && y >= GRID_Y - 6 && y < 78; }

static void plan(const NavalInput *in)
{
    int column = in->down ? column_at(in->x, in->y) : column_at(t.x, t.y);

    if (in->down && !t.was_down) {
        t.held = socket_at(in->x, in->y);
        if (t.held >= 0) {
            if (t.held != t.kind) t.sound = NAVAL_SOUND_MOVE;
            t.kind = t.held, t.refused = t.ahead = t.aiming = 0;
        } else if (on_turn(in->x, in->y)) other_turn(1);
        else if (column >= 0) {
            if (t.aiming) {
                if (looks_ahead()) hit_in(NAVAL_PHASES + column);
                else if (column > t.phase) hit_in(column);
                else t.aiming = 0, t.phase = column;
            } else if (t.ahead) t.ahead = 0, t.sound = NAVAL_SOUND_MOVE;
            else if (column == t.phase && t.filled >> column & 1) take_back(column);
            else t.phase = column, t.sound = NAVAL_SOUND_MOVE;
        } else if (on_button(in->x, in->y)) {
            if (t.aiming && other_turn(1)) return;
            send_orders();
            return;
        }
    } else if (!in->down && t.was_down && t.held >= 0) { /* dropped: on a phase, or where it was taken */
        if (column >= 0) place(t.held, column);
        else if (socket_at(t.x, t.y) == t.held) place(t.held, t.phase);
        t.held = -1;
    }
    if (in->pressed & (NAVAL_KEY_L | NAVAL_KEY_R)) other_turn(1);
    else if (t.ahead && !t.aiming && in->pressed & ~NAVAL_KEY_X) t.ahead = 0, t.sound = NAVAL_SOUND_MOVE; /* back to this turn, nothing else */
    else if (in->pressed & (NAVAL_KEY_LEFT | NAVAL_KEY_RIGHT)) {
        int step = in->pressed & NAVAL_KEY_LEFT ? -1 : 1;
        if (t.aiming) {
            int last = naval_reach(naval_session_match(), t.phase);
            t.arrival += step;
            if (t.arrival <= t.phase) t.arrival = last;
            if (t.arrival > last) t.arrival = t.phase + 1;
        } else t.phase = (t.phase + step + NAVAL_PHASES) % NAVAL_PHASES;
        t.sound = NAVAL_SOUND_MOVE;
    } else if (in->pressed & (NAVAL_KEY_UP | NAVAL_KEY_DOWN) && !t.aiming) {
        int step = in->pressed & NAVAL_KEY_UP ? -1 : 1, i;
        for (i = 0; i < KINDS; i++) {
            t.kind = (t.kind + step + KINDS) % KINDS;
            if (t.kind > GREAT || weapon_of(my_ship(), t.kind) >= 0) break;
        }
        t.refused = 0;
        t.sound = NAVAL_SOUND_MOVE;
    } else if (in->pressed & NAVAL_KEY_A) {
        if (t.aiming) hit_in(t.arrival);
        else place(t.kind, t.phase);
    } else if (in->pressed & NAVAL_KEY_B) {
        if (t.aiming) t.aiming = 0, take_back(t.phase);
        else if (t.filled >> t.phase & 1) take_back(t.phase);
        else if (t.phase > 0) t.phase--, take_back(t.phase);
    } else if (in->pressed & NAVAL_KEY_X) send_orders();
}

/* -- the panels over it --------------------------------------------------------------------------------- */

static void panel_things(void)
{
    int i;

    naval_ui_clear(&t.ui);
    if (t.panel == 1) {
        for (i = 0; i < NAVAL_PHRASES; i++)
            naval_ui_add(&t.ui, ID_PHRASE + i, NAVAL_PLATE, 8 + (i & 1) * 154, 12 + (i >> 1) * 42, 150, 38, naval_phrase(i));
        naval_ui_add(&t.ui, ID_CLOSE, NAVAL_PLATE, 8, 194, 150, 38, naval_word("Back"));
        naval_ui_add(&t.ui, ID_SURRENDER, NAVAL_PLATE, 162, 194, 150, 38, naval_word("Surrender"));
    } else {
        naval_ui_add(&t.ui, ID_CLOSE, NAVAL_PLATE, 24, 150, 130, 42, naval_word("No"));
        naval_ui_add(&t.ui, ID_SURE, NAVAL_PLATE, 166, 150, 130, 42, naval_word("Yes"));
    }
}

static void open_panel(int panel, int focus)
{
    t.panel = panel;
    t.ui.focus = focus;
    t.ui.touched = -1;
    t.ui.was_down = 1; /* the touch that opened it chooses nothing */
    t.sound = NAVAL_SOUND_CHOOSE;
}

static void panel_step(const NavalInput *in)
{
    int id;

    panel_things();
    if (in->pressed & NAVAL_KEY_B) id = ID_CLOSE, t.sound = NAVAL_SOUND_BACK;
    else {
        t.ui.sound = NAVAL_SOUND_NONE;
        id = naval_ui_step(&t.ui, in);
        if (t.ui.sound != NAVAL_SOUND_NONE) t.sound = t.ui.sound;
    }
    if (id == ID_CLOSE) t.panel = 0;
    else if (id == ID_SURRENDER) open_panel(2, ID_CLOSE);
    else if (id == ID_SURE) t.panel = 0, naval_session_surrender();
    else if (id >= ID_PHRASE) {
        naval_session_say(id - ID_PHRASE);
        t.said = id - ID_PHRASE, t.said_frames = 240;
        t.panel = 0;
    }
}

void naval_table_step(const NavalInput *in)
{
    static uint32_t last;
    NavalStage stage = naval_session_stage();
    const NavalMatch *match = naval_session_match();
    uint32_t now[8];
    int heard, i;
    uint32_t sum = 2166136261u;

    t.frames++;
    if (stage == NAVAL_STAGE_PLANNING && match->turn != t.turn) { /* a new turn: an empty table */
        t.turn = match->turn;
        memset(&t.orders, 0, sizeof t.orders);
        t.filled = t.phase = t.aiming = t.refused = t.ahead = t.warning = 0;
        for (i = 0; i < NAVAL_PHASES; i++) t.warning |= coming(mine() ^ 1, i) > 0;
        t.held = -1;
        if (t.kind <= GREAT && weapon_of(my_ship(), t.kind) < 0) t.kind = weapon_of(my_ship(), CANNON) >= 0 ? CANNON : FOCUS;
        t.changed = 1;
    }
    while ((heard = naval_session_heard()) >= 0) t.heard = heard, t.heard_frames = 240, t.sound = NAVAL_SOUND_MOVE;
    if (t.heard_frames && !--t.heard_frames) t.heard = -1;
    if (t.said_frames && !--t.said_frames) t.said = -1;
    if (t.refused) t.refused--;

    if (t.panel) panel_step(in);
    else if ((in->down && !t.was_down && on_menu(in->x, in->y)) || in->pressed & (NAVAL_KEY_Y | NAVAL_KEY_START)) {
        t.held = -1;
        open_panel(1, in->pressed & NAVAL_KEY_START ? ID_SURRENDER : ID_PHRASE);
    } else if (stage == NAVAL_STAGE_PLANNING && naval_session_table_open()) {
        plan(in);
        if (naval_session_stage() == NAVAL_STAGE_PLANNING) naval_session_draft(&t.orders);
    } else t.held = -1;
    if (in->pressed || in->down || t.was_down) t.changed = 1;
    if (stage == NAVAL_STAGE_PLANNING && naval_session_table_open() && (in->pressed || in->down)) t.warning = 0;
    t.was_down = in->down;
    if (in->down) t.x = in->x, t.y = in->y;

    now[0] = stage, now[1] = naval_session_left_ms() / 1000, now[2] = t.frames / 16;
    now[3] = naval_session_they_sealed(), now[4] = (uint32_t)(t.heard + 1) * 16 + t.said + 1, now[5] = t.refused > 0;
    now[6] = naval_session_away(), now[7] = naval_session_table_open();
    for (i = 0; i < 8; i++) sum = (sum ^ now[i]) * 16777619u;
    if (sum != last) t.changed = 1;
    last = sum;
}

int naval_table_changed(void)
{
    int changed = t.changed;
    t.changed = 0;
    return changed;
}

int naval_table_sound(void)
{
    int sound = t.sound;
    t.sound = NAVAL_SOUND_NONE;
    return sound;
}

/* -- drawing -------------------------------------------------------------------------------------------- */

#define WHITE 0xF0F4F4
#define SOFT 0x9AA8B0
#define GREEN 0x60E068
#define RED 0xFF7058
#define ORANGE 0xFFA048

static void ring(NavalCanvas *c, int x, int y, int radius, uint32_t rgb)
{
    int i, j;
    for (j = -radius; j <= radius; j++)
        for (i = -radius; i <= radius; i++) {
            int d = i * i + j * j;
            if (d <= radius * radius && d >= (radius - 2) * (radius - 2)) naval_fill(c, x + i, y + j, 1, 1, rgb, 255);
        }
}

/* How a wind stands for the side that fires: the arrow's way and colour. `against`: it is the other captain who fires, so
 * what is good for them is bad here. */
static void draw_wind(NavalCanvas *c, int x, int y, int aim, int harm, int against)
{
    int good = aim * harm >= 90 * 100, bad = aim * harm <= 65 * 100;
    char text[12];

    if (good) naval_draw(c, naval_picture(against ? "sign-down" : "sign-up"), x, y, 255, against ? NAVAL_FLIP : 0);
    else if (bad) naval_draw(c, naval_picture(against ? "sign-up" : "sign-down"), x, y, 255, against ? NAVAL_FLIP : 0);
    else naval_put(c, "sign-level", x - 1, y + 3);
    snprintf(text, sizeof text, "%d%%", aim);
    naval_text(c, x + 17, y + 2, text, good ? against ? RED : GREEN : bad ? against ? GREEN : RED : WHITE, 0);
    if (harm != 100) {
        snprintf(text, sizeof text, "%s", harm > 130 ? "++" : harm > 100 ? "+" : "-");
        naval_text(c, x + 42, y + 2, text, harm > 100 ? ORANGE : SOFT, 0);
    }
}

static void draw_strip(NavalCanvas *c)
{
    const NavalMatch *match = naval_session_match();
    NavalStage stage = naval_session_stage();
    char text[32];

    if (stage == NAVAL_STAGE_PLANNING || stage == NAVAL_STAGE_SEALED) {
        const NavalSide *side = &match->side[mine()];
        int left = (int)((naval_session_left_ms() + 999) / 1000), spirit = naval_spirit_before(match, mine(), &t.orders, NAVAL_PHASES);
        int open = naval_session_table_open(), i;
        int ahead = stage == NAVAL_STAGE_PLANNING && looks_ahead();
        snprintf(text, sizeof text, "%s %d/%d", naval_word("Turn"), match->turn + ahead, NAVAL_TURNS);
        naval_text(c, 22, 13, text, ahead ? NAVAL_GOLD : WHITE, 0);
        if (open && stage == NAVAL_STAGE_PLANNING && may_look()) naval_text(c, 12, 13, ahead ? "<" : ">", NAVAL_GOLD, 0);
        if (open && stage == NAVAL_STAGE_PLANNING) {
            snprintf(text, sizeof text, "%d:%02d", left / 60, left % 60);
            naval_text(c, 90, 7, text, left <= 10 && t.frames / 16 & 1 ? RED : ORANGE, NAVAL_BIG);
        } else naval_put(c, "sign-glass", 106, 9);
        naval_put(c, "order-focus-small", 146, 10);
        /* the spirit now, and what these orders leave */
        for (i = 0; i < side->ship.spirit_most; i++) {
            int x = 167 + i * 88 / side->ship.spirit_most, w = 88 / side->ship.spirit_most;
            naval_fill(c, x, 13, w > 1 ? w - 1 : 1, 11, i < spirit ? 0x38D040 : i < side->spirit ? 0x1C5C28 : 0x283038, 255);
        }
        snprintf(text, sizeof text, "%d/%d", spirit, side->ship.spirit_most);
        naval_text(c, 294, 13, text, WHITE, NAVAL_RIGHT);
    } else if (stage == NAVAL_STAGE_SHOWING || stage == NAVAL_STAGE_OVER) {
        const NavalTurn *turn = naval_session_turn();
        const NavalMatch *before = stage == NAVAL_STAGE_SHOWING ? naval_session_before() : match;
        int32_t hull[2] = {before->side[mine()].hull, before->side[mine() ^ 1].hull};
        int phase, k, i;
        for (phase = 0; stage == NAVAL_STAGE_SHOWING && phase < turn->phases && phase <= t.seen_phase; phase++) {
            int acts = phase < t.seen_phase ? 2 : t.seen_acts;
            for (k = 0; k < acts; k++) {
                const NavalAct *act = &turn->act[phase][turn->wind[phase].first ^ k];
                if (act->done) hull[0] = act->hull[mine()], hull[1] = act->hull[mine() ^ 1];
            }
        }
        for (i = 0; i < 2; i++) {
            const NavalShip *ship = &before->side[mine() ^ i].ship;
            int x = 20 + i * 142;
            naval_text(c, x, 13, naval_word(i ? "Foe" : "You"), i ? RED : GREEN, 0);
            naval_bar(c, x + 24, 13, 72, 11, hull[i], ship->hull, hull[i] * 4 < ship->hull ? 0xE04828 : 0x38C040);
            naval_number(c, x + 134, 13, (int)hull[i], WHITE, NAVAL_RIGHT);
        }
    }
}

static const char *const phase_names[NAVAL_PHASES] = {"I", "II", "III", "IV"};

/* The phases' numbers: in the middle, or at the left where the marks of a plan come after them. */
static void draw_column_heads(NavalCanvas *c, int lit, int plan)
{
    int i;
    for (i = 0; i < NAVAL_PHASES; i++) {
        if (i == lit) naval_fill(c, column_x[i], GRID_Y, column_w, GRID_BOTTOM - GRID_Y, 0x506840, 110);
        naval_text(c, column_x[i] + (plan ? 5 : column_w / 2), GRID_Y + 2, phase_names[i], i == lit ? NAVAL_GOLD : SOFT, plan ? 0 : NAVAL_CENTRE);
    }
}

static void line(NavalCanvas *c, int y) { naval_fill(c, 9, y, 302, 1, 0x34505C, 255); }

/* A torpedo on its way, at a column's right edge: `against` it is the other captain's. */
static void draw_coming(NavalCanvas *c, int x, int y, int count, int against)
{
    char text[8];

    if (!count) return;
    naval_draw(c, naval_picture("order-torpedo-small"), x, y, against && t.frames / 16 & 1 ? 150 : 255, against ? NAVAL_FLIP : 0);
    naval_outline(c, x - 1, y - 1, 20, 20, against ? RED : GREEN);
    if (count > 1) {
        snprintf(text, sizeof text, "%d", count);
        naval_text(c, x + 12, y + 9, text, WHITE, NAVAL_SHADOW);
    }
}

/* The next turn's winds, and what is already on its way there. */
static void draw_ahead(NavalCanvas *c)
{
    const NavalMatch *match = naval_session_match();
    int i, k, me = mine(), last = t.aiming ? naval_reach(match, t.phase) : -1;

    for (i = 0; i < NAVAL_PHASES; i++) naval_fill(c, column_x[i], GRID_Y, column_w, GRID_BOTTOM - GRID_Y, 0x284878, 90);
    draw_column_heads(c, t.aiming ? t.arrival - NAVAL_PHASES : -1, 1);
    line(c, 53), line(c, 73), line(c, 114);
    naval_text(c, 25, 58, naval_word("You"), GREEN, NAVAL_CENTRE);
    naval_text(c, 25, 88, naval_word("Next"), NAVAL_GOLD, NAVAL_CENTRE);
    naval_text(c, 25, 119, naval_word("Foe"), RED, NAVAL_CENTRE);
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalWind *wind = &match->wind[NAVAL_PHASES + i];
        int x = column_x[i], count = 0, burst = wind->great[me] && weapon_of(my_ship(), GREAT) >= 0;
        draw_wind(c, x + 1, 56, wind->aim[me], wind->harm[me], 0);
        draw_wind(c, x + 1, 117, wind->aim[me ^ 1], wind->harm[me ^ 1], 1);
        if (burst) naval_put(c, "sign-burst", x + column_w - 16, 40);
        if (wind->great[me ^ 1] && weapon_of(&match->side[me ^ 1].ship, GREAT) >= 0) naval_put(c, "sign-burst", x + column_w - 13, 116);
        naval_text(c, x + column_w - (burst ? 34 : 19), GRID_Y + 2, wind->first == me ? naval_word("1st") : "", GREEN, 0);
        for (k = 0; k < NAVAL_PHASES; k++)
            count += t.filled >> k & 1 && !(t.aiming && k == t.phase) && t.orders.phase[k].phase == NAVAL_PHASES + i;
        draw_coming(c, x + (column_w - 18) / 2, 85, count, 0);
        if (t.aiming && NAVAL_PHASES + i <= last) {
            int lit = NAVAL_PHASES + i == t.arrival;
            naval_outline(c, x + 1, 74, column_w - 2, 39, lit ? NAVAL_GOLD : 0x907030);
            if (lit && t.frames / 16 & 1) naval_put(c, "order-torpedo-small", x + (column_w - 18) / 2 + (count ? 20 : 0), 85);
        }
    }
}

static void draw_plan(NavalCanvas *c)
{
    const NavalMatch *match = naval_session_match();
    int planning = naval_session_stage() == NAVAL_STAGE_PLANNING, i;
    int over = t.held >= 0 ? column_at(t.x, t.y) : -1;

    if (planning && looks_ahead()) {
        draw_ahead(c);
        return;
    }
    draw_column_heads(c, planning ? over >= 0 ? over : t.phase : -1, 1);
    line(c, 53), line(c, 73), line(c, 114);
    naval_put(c, "sign-speak", 16, 36);
    naval_text(c, 25, 58, naval_word("You"), GREEN, NAVAL_CENTRE);
    naval_text(c, 25, 88, naval_word("Order"), WHITE, NAVAL_CENTRE);
    naval_text(c, 25, 119, naval_word("Foe"), RED, NAVAL_CENTRE);
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalWind *wind = &match->wind[i];
        const NavalOrder *order = &t.orders.phase[i];
        int x = column_x[i], me = mine(), kind = kind_of(my_ship(), order->kind, order->weapon);
        int burst = wind->great[me] && weapon_of(my_ship(), GREAT) >= 0, sent = coming(me, i), due = coming(me ^ 1, i);
        draw_wind(c, x + 1, 56, wind->aim[me], wind->harm[me], 0);
        draw_wind(c, x + 1, 117, wind->aim[me ^ 1], wind->harm[me ^ 1], 1);
        if (burst) naval_put(c, "sign-burst", x + column_w - 16, 40);
        if (wind->great[me ^ 1] && weapon_of(&match->side[me ^ 1].ship, GREAT) >= 0) naval_put(c, "sign-burst", x + column_w - 13, 116);
        naval_text(c, x + column_w - (burst ? 34 : 19), GRID_Y + 2, wind->first == me ? naval_word("1st") : "", GREEN, 0);
        draw_coming(c, x + column_w - 21, 75, sent, 0);
        draw_coming(c, x + column_w - 21, 94, due, 1);
        if (t.filled >> i & 1) {
            int bad = naval_order_refused(match, me, &t.orders, i, order) != NAVAL_ALLOWED;
            int shared = sent || due; /* torpedoes of the turn before have the right side: the order small, its figures round it */
            if (shared) naval_draw(c, naval_picture(small_tokens[kind]), x + 4, order->kind == NAVAL_FIRE ? 76 : 84, bad ? 130 : 255, bad ? NAVAL_GREY : 0);
            else naval_draw(c, naval_picture(tokens[kind]), x + 4, 78, bad ? 130 : 255, bad ? NAVAL_GREY : 0);
            if (bad) naval_text(c, x + (shared ? 25 : 40), shared ? 79 : 86, "?!", RED, 0);
            else if (order->kind == NAVAL_FIRE) {
                char text[12];
                snprintf(text, sizeof text, "-%d", my_ship()->weapon[order->weapon].cost);
                naval_text(c, x + (shared ? 25 : 38), shared ? 79 : kind == TORPEDO ? 78 : 86, text, SOFT, 0);
                if (kind == TORPEDO) {
                    snprintf(text, sizeof text, "%s%s", order->phase >= NAVAL_PHASES ? "+" : ">", phase_names[order->phase % NAVAL_PHASES]);
                    naval_text(c, x + (shared ? 7 : 38), shared ? 98 : 93, text, ORANGE, 0);
                }
            }
        } else if (planning) naval_draw(c, naval_picture("order-focus-small"), x + (column_w - 18) / 2, 84, 90, NAVAL_GREY); /* what an empty phase is */
        if (t.aiming && i > t.phase) {
            naval_outline(c, x + 1, 74, column_w - 2, 39, i == t.arrival ? NAVAL_GOLD : 0x907030);
            if (i == t.arrival && t.frames / 16 & 1) naval_put(c, "order-torpedo-small", x + column_w - 22, 84);
        }
    }
    if (planning && !t.aiming) naval_outline(c, column_x[t.phase], 74, column_w, 40, NAVAL_GOLD);
}

static void act_words(const NavalAct *act, char text[24], uint32_t *rgb)
{
    int i, damage = 0, critical = 0;

    for (i = 0; i < act->shots; i++) damage += act->shot[i].damage, critical |= act->shot[i].result == NAVAL_CRITICAL;
    *rgb = WHITE;
    if (act->shots && (damage || !act->repaired)) {
        if (damage) snprintf(text, 24, "%d%s", damage, critical ? "!" : ""), *rgb = critical ? ORANGE : WHITE;
        else snprintf(text, 24, "%s", naval_word("miss")), *rgb = SOFT;
    } else if (act->repaired) snprintf(text, 24, "+%d", (int)act->repaired), *rgb = GREEN;
    else if (act->launched > NAVAL_PHASES) snprintf(text, 24, "%s %s", naval_word("next"), phase_names[(act->launched - 1) % NAVAL_PHASES]), *rgb = ORANGE;
    else if (act->launched) snprintf(text, 24, "%s", naval_word("away")), *rgb = ORANGE;
    else if (act->spirit > 0) snprintf(text, 24, "+%d", act->spirit), *rgb = 0x60C8FF;
    else text[0] = 0;
}

static void draw_show(NavalCanvas *c)
{
    const NavalTurn *turn = naval_session_turn();
    const NavalMatch *before = naval_session_before();
    int phase, k;

    draw_column_heads(c, t.seen_phase < turn->phases ? t.seen_phase : -1, 0);
    line(c, 53), line(c, 94);
    naval_put(c, "sign-speak", 16, 36);
    naval_text(c, 25, 68, naval_word("You"), GREEN, NAVAL_CENTRE);
    naval_text(c, 25, 109, naval_word("Foe"), RED, NAVAL_CENTRE);
    for (phase = 0; phase < turn->phases; phase++) {
        int acts = phase < t.seen_phase ? 2 : phase == t.seen_phase ? t.seen_acts : 0;
        for (k = 0; k < 2; k++) {
            int side = turn->wind[phase].first ^ k, y = side == mine() ? 54 : 95, x = column_x[phase];
            const NavalAct *act = &turn->act[phase][side];
            char text[24];
            uint32_t rgb;
            if (k >= acts) {
                if (phase == t.seen_phase && k == acts && t.frames / 16 & 1) naval_text(c, x + column_w / 2, y + 14, "...", SOFT, NAVAL_CENTRE);
                continue;
            }
            if (!act->done) continue;
            {   /* what it does, and beside it what comes from a phase before: a battery's repeats, a torpedo */
                const NavalShip *ship = &before->side[side].ship;
                int late = -1, i;
                for (i = act->shots - 1; i >= 0 && late < 0; i--) if (act->shot[i].from != phase) late = act->shot[i].weapon;
                naval_put(c, tokens[kind_of(ship, act->kind, act->weapon)], x + (column_w - 30) / 2 - (late >= 0 ? 10 : 0), y);
                if (late >= 0) naval_put(c, small_tokens[kind_of(ship, NAVAL_FIRE, late)], x + column_w / 2 + 8, y + 6);
            }
            act_words(act, text, &rgb);
            naval_text(c, x + column_w / 2, y + 28, text, rgb, NAVAL_CENTRE | NAVAL_SHADOW);
        }
    }
}

static const char *refusal_words(NavalRefusal why)
{
    switch (why) {
    case NAVAL_NO_SPIRIT: return "Not enough spirit in this phase: focus before it.";
    case NAVAL_NO_WIND: return "The great cannon needs the wind of a phase marked with a star.";
    case NAVAL_NO_REPAIRS: return "No repairs are left in this battle.";
    case NAVAL_NO_ROOM: return "A torpedo hits in a later phase: there is none after this one.";
    default: return "Your ship does not have it.";
    }
}

/* What the order under the cursor does in the phase under the cursor. */
static void foot_words(char out[160], uint32_t *rgb)
{
    const NavalMatch *match = naval_session_match();
    int weapon = t.kind <= GREAT ? weapon_of(my_ship(), t.kind) : -1;
    const char *name;

    *rgb = WHITE;
    out[0] = 0;
    if (t.refused) {
        snprintf(out, 160, "%s", naval_word(refusal_words(t.why))), *rgb = RED;
        return;
    }
    if (t.aiming) {
        int next = t.arrival >= NAVAL_PHASES, torpedo = t.orders.phase[t.phase].weapon;
        snprintf(out, 160, "%s\n%s: %s %d%%, %s %d", naval_word(next ? "In the next turn: they will see it." : "Where does the torpedo hit?"),
                 phase_names[t.arrival % NAVAL_PHASES], naval_word("hits"), naval_chance(match, mine(), torpedo, t.arrival), naval_word("about"),
                 (int)naval_damage(match, mine(), torpedo, t.arrival));
        *rgb = NAVAL_GOLD;
        return;
    }
    if (t.ahead) {
        snprintf(out, 160, "%s", naval_word("The winds of the next turn.\nTorpedoes fly three phases at most."));
        return;
    }
    if (t.warning) {
        char where[24] = "";
        size_t used = 0;
        int i, all = 0;
        for (i = 0; i < NAVAL_PHASES; i++) all += coming(mine() ^ 1, i);
        for (i = 0; i < NAVAL_PHASES; i++)
            if (coming(mine() ^ 1, i)) used += (size_t)snprintf(where + used, sizeof where - used, "%s%s", used ? ", " : "", phase_names[i]);
        snprintf(out, 160, "%s %s.\n%s", naval_word(all > 1 ? "Torpedoes come at you in" : "A torpedo comes at you in"), where,
                 naval_word(all > 1 ? "Guard there: they do half." : "Guard there: it does half."));
        *rgb = RED;
        return;
    }
    if (weapon >= 0) {
        const NavalWeapon *w = &my_ship()->weapon[weapon];
        int phase = t.kind == TORPEDO && naval_reach(match, t.phase) > t.phase ? t.phase + 1 : t.phase;
        static const char *const what[] = {"one volley", "repeats", "comes later", "needs a star"};
        name = naval_weapon_name(my_ship()->id, weapon);
        snprintf(out, 160, "%s: %s %d\n%s %d%%, %s %d; %s", name[0] ? name : naval_word("Weapon"), naval_word("spirit"), w->cost, naval_word("hits"),
                 naval_chance(match, mine(), weapon, phase), naval_word("about"), (int)naval_damage(match, mine(), weapon, phase), naval_word(what[t.kind]));
    } else if (t.kind == GUARD) snprintf(out, 160, "%s", naval_word("Guard: what hits in this phase does half. Costs nothing."));
    else if (t.kind == FOCUS) snprintf(out, 160, "%s", naval_word("Focus: gives spirit for the phases after. An empty phase is one too."));
    else if (t.kind == REPAIR)
        snprintf(out, 160, "%s (%s %d)", naval_word("Repair: gives back part of the hull."), naval_word("left:"), match->side[mine()].repairs);
    else snprintf(out, 160, "%s", naval_word("Your ship does not have it."));
}

static void bubble(NavalCanvas *c, int y, const char *who, int phrase, uint32_t rgb)
{
    char text[64];
    snprintf(text, sizeof text, "%s: %s", who, naval_phrase(phrase));
    naval_text(c, 12, y, text, rgb, 0);
}

void naval_table_draw(NavalCanvas *c)
{
    NavalStage stage = naval_session_stage();
    int planning = stage == NAVAL_STAGE_PLANNING && naval_session_table_open(), i;
    char text[160];
    uint32_t rgb = WHITE;

    naval_clip_none(c);
    if (t.panel) {
        naval_put(c, "sheet-bottom", 0, 0);
        panel_things();
        if (t.panel == 2) {
            naval_card(c, 16, 40, 288, 96);
            naval_paragraph(c, 30, 60, 260, naval_word("Strike your colours? The other captain wins this battle."), NAVAL_INK, 0);
        }
        naval_ui_draw(&t.ui, c);
        return;
    }
    naval_put(c, "table", 0, 0);
    if (stage < NAVAL_STAGE_PLANNING) return;
    draw_strip(c);
    if (stage == NAVAL_STAGE_SHOWING) draw_show(c);
    else if (stage == NAVAL_STAGE_PLANNING || stage == NAVAL_STAGE_SEALED) draw_plan(c);

    for (i = 0; i < KINDS; i++) {
        int armed = i > GREAT || weapon_of(my_ship(), i) >= 0, may = planning && armed && refusal(i, t.phase) == NAVAL_ALLOWED;
        if (!armed) continue;
        naval_draw(c, naval_picture(tokens[i]), socket_x[i] - 15, SOCKET_Y - 15, may ? 255 : 110, may ? 0 : NAVAL_GREY);
        if (planning && i == t.kind && !t.aiming) ring(c, socket_x[i], SOCKET_Y, 19, NAVAL_GOLD);
    }

    if (stage == NAVAL_STAGE_PLANNING && !planning) snprintf(text, sizeof text, "%s", naval_word("The turn is about to begin."));
    else if (planning) foot_words(text, &rgb);
    else if (stage == NAVAL_STAGE_SEALED) snprintf(text, sizeof text, "%s", naval_word(naval_session_away() ? "The other captain is out of reach: waiting for them."
                                                                                       : "Your orders are sealed. The other captain still plans."));
    else if (stage == NAVAL_STAGE_SHOWING) snprintf(text, sizeof text, "%s", naval_word("Watch the battle above. What each ship does is written here."));
    else snprintf(text, sizeof text, "%s", naval_word(stage == NAVAL_STAGE_BROKEN ? "The battle has been cut short." : "The battle is over."));
    if (t.heard >= 0 || t.said >= 0) {
        if (t.heard >= 0) bubble(c, 195, naval_session_their_name(), t.heard, NAVAL_GOLD);
        if (t.said >= 0) bubble(c, 209, naval_word("You"), t.said, WHITE);
    } else naval_paragraph(c, 12, 195, 218, text, rgb, 0);

    if (planning && t.aiming && other_turn(0)) naval_text(c, 273, 203, naval_word(looks_ahead() ? "This turn" : "Next turn"), NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
    else naval_text(c, 273, planning ? 197 : 203, naval_word(planning ? "Send" : stage == NAVAL_STAGE_SEALED ? "Sealed" : ""), planning ? NAVAL_CREAM : 0x5C2C10,
               (planning ? NAVAL_BIG : 0) | NAVAL_CENTRE | (planning ? NAVAL_SHADOW : 0));
    if ((stage == NAVAL_STAGE_PLANNING || stage == NAVAL_STAGE_SEALED) && naval_session_they_sealed()) naval_put(c, "sign-check", 12, 128);
    if (t.held >= 0) naval_draw(c, naval_picture(tokens[t.held]), t.x - 15, t.y - 24, 230, 0);
}
