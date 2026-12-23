/* The captain's table (docs/naval-battles.md, "The order table"): the bottom screen while a match's battle runs. While a
 * turn is planned it holds the winds of the four phases, the orders placed and the seven kinds of orders, or, looking
 * ahead, the winds of the next turn. Guns, spells, things and crew are in drawers that open over the sockets. While the
 * turn is shown it holds what each ship did, as the top screen comes to it. */
#include <stdio.h>
#include <string.h>

#include "naval_menu.h"
#include "naval_session.h"

enum { GUNS, GREAT, GUARD, FOCUS, MAGIC, ITEMS, CREW, KINDS }; /* the sockets, from the left */
enum { ID_CLOSE = 1, ID_SURRENDER, ID_SURE, ID_SHIPS, ID_MINE, ID_THEIRS, ID_PHRASE = 100 };
enum { NO_PANEL, PHRASES, SURE, SHIPS };
#define OPTIONS 4 /* in a drawer */

static const char *const tokens[KINDS] = {"order-cannon", "order-great", "order-guard", "order-focus", "order-magic", "order-item", "order-crew"};
static const char *const kind_names[KINDS] = {
    NAVAL_SAYS("Guns"), NAVAL_SAYS("Great cannon"), NAVAL_SAYS("Guard"), NAVAL_SAYS("Focus"),
    NAVAL_SAYS("Magic"), NAVAL_SAYS("Locker"), NAVAL_SAYS("Crew")
};

/* The picture's places (port/3ds/naval/table.png), and the drawer's over it. */
static const int column_x[NAVAL_PHASES] = {45, 112, 179, 246}, column_w = 65;
static const int socket_x[KINDS] = {27, 71, 115, 159, 204, 248, 292};
#define SOCKET_Y 162
#define GRID_Y 39
#define GRID_BOTTOM 135
#define DRAWER_Y 137
#define OPTION_W 136
#define OPTION_H 48
#define OPTION_X(i) (4 + ((i) & 1) * (OPTION_W + 3))
#define OPTION_Y(i) (140 + ((i) >> 1) * (OPTION_H + 2))
#define BACK_X 282

static struct {
    NavalOrders orders;
    int filled;         /* a bit for each phase with an order placed */
    int phase, kind;    /* what the buttons act on */
    int drawer, option; /* the kind's drawer is open, and what the buttons act on in it */
    int about;          /* the foot speaks of the phase's order, not of the kind */
    int aiming;         /* the gun placed in `phase` waits for a phase, `arrival`: a torpedo's to hit in, a battery's last. 0 no */
    int arrival;        /* as NavalOrder.phase: from NAVAL_PHASES on, the next turn's */
    int ahead;          /* the next turn's winds are looked at */
    int warning;        /* a torpedo comes in this turn, and nothing has been pressed yet */
    int sure;           /* told of an order that cannot be: sending again sends */
    int turn;           /* the orders are this turn's */
    int panel, theirs;  /* over it; SHIPS: the other captain's */
    NavalUi ui;
    int was_down, held; /* the stylus: the socket it took, or, in a drawer, the option; -1 none */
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

/* -- the orders there are ------------------------------------------------------------------------------- */

static int has_drawer(int kind) { return kind == GUNS || kind >= MAGIC; }

/* What is at this place of a kind's drawer: 0 nothing, 1 an order, 2 one of the crew who helps without any. `what` is
 * NavalOrder's. */
static int option_at(int kind, int option, int *what)
{
    const NavalShip *ship = my_ship();

    if (kind == GUNS || kind == GREAT) {
        *what = kind == GREAT ? NAVAL_MOUNTS : option;
        return ship->weapon[*what].kind != NAVAL_NO_WEAPON;
    }
    *what = (kind == ITEMS ? NAVAL_LOCKER : kind == MAGIC ? NAVAL_SPELL_BOOK : NAVAL_BERTHS) + option;
    return !ship->thing[*what].piece ? 0 : ship->thing[*what].effect ? 1 : 2;
}

static int armed(int kind)
{
    int i, what;
    if (kind == GUARD || kind == FOCUS) return 1;
    if (kind == GREAT) return option_at(GREAT, 0, &what);
    for (i = 0; i < OPTIONS; i++)
        if (option_at(kind, i, &what)) return 1;
    return 0;
}

static int kind_of(const NavalOrder *order)
{
    if (order->kind == NAVAL_FIRE) return order->what == NAVAL_MOUNTS ? GREAT : GUNS;
    if (order->kind == NAVAL_USE) return order->what < NAVAL_SPELL_BOOK ? ITEMS : order->what < NAVAL_BERTHS ? MAGIC : CREW;
    return order->kind == NAVAL_GUARD ? GUARD : FOCUS;
}

static const char *officer_name(int phase) { return naval_piece_name(naval_session_my_fit()->place[NAVAL_FIT_OFFICERS + phase], my_ship()->id); }
static int weapon_kind(const NavalOrder *order) { return order->kind == NAVAL_FIRE ? my_ship()->weapon[order->what].kind : NAVAL_NO_WEAPON; }

/* The order, and the orders it would stand among: a gun has one a turn, so placed again it leaves its phase of before. */
static NavalRefusal judge(int kind, int option, int phase, NavalOrder *order, NavalOrders *among)
{
    const NavalMatch *match = naval_session_match();
    int what = 0, i;

    memset(order, 0, sizeof *order);
    *among = t.orders;
    if (kind == GUARD || kind == FOCUS) {
        order->kind = kind == GUARD ? NAVAL_GUARD : NAVAL_FOCUS;
        return NAVAL_ALLOWED;
    }
    if (option_at(kind, option, &what) != 1) return NAVAL_NOT_ARMED;
    order->kind = kind <= GREAT ? NAVAL_FIRE : NAVAL_USE, order->what = (uint8_t)what;
    if (kind <= GREAT) {
        int gun = my_ship()->weapon[what].kind;
        for (i = 0; i < NAVAL_PHASES; i++)
            if (i != phase && among->phase[i].kind == NAVAL_FIRE && among->phase[i].what == what) memset(&among->phase[i], 0, sizeof among->phase[i]);
        if (gun == NAVAL_TORPEDO) order->phase = (uint8_t)(phase + 1);
        else if (gun == NAVAL_BATTERY) { /* to its last phase in this turn */
            int last = naval_reach(match, mine(), what, phase);
            order->phase = (uint8_t)(last < NAVAL_PHASES ? last : NAVAL_PHASES - 1);
        }
    }
    return naval_order_refused(match, mine(), among, phase, order);
}

static NavalRefusal refusal(int kind, int option, int phase)
{
    NavalOrder order;
    NavalOrders among;
    return judge(kind, option, phase, &order, &among);
}

/* How many orders of the kind can be given in the phase. */
static int ready_in(int kind, int phase)
{
    int i, count = 0;
    if (!has_drawer(kind)) return refusal(kind, 0, phase) == NAVAL_ALLOWED;
    for (i = 0; i < OPTIONS; i++) count += refusal(kind, i, phase) == NAVAL_ALLOWED;
    return count;
}

/* The first phase a gun placed in `phase` may be aimed at, and the last. */
static int first_aim(int phase) { return phase + (weapon_kind(&t.orders.phase[phase]) == NAVAL_TORPEDO); }
static int last_aim(int phase) { return naval_reach(naval_session_match(), mine(), t.orders.phase[phase].what, phase); }

/* The columns are the next turn's: looked at, or a gun is being aimed there. */
static int looks_ahead(void) { return t.aiming ? t.arrival >= NAVAL_PHASES : t.ahead; }
static int may_look(void) { return naval_session_match()->turn < NAVAL_TURNS; }

/* What of a side's comes in this phase besides its order: torpedoes that hit, batteries that go on. From NAVAL_PHASES on,
 * in the next turn, as my orders stand. */
static void coming(int side, int phase, int *torpedoes, int *batteries)
{
    static const NavalOrders none;
    const NavalMatch *match = naval_session_match();
    const NavalOrders *orders = side == mine() ? &t.orders : &none;
    const NavalComing *before = match->side[side].coming;
    unsigned fires;
    int i;

    *torpedoes = *batteries = 0;
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalOrder *order = &orders->phase[i];
        int gun = order->kind == NAVAL_FIRE ? match->side[side].ship.weapon[order->what].kind : NAVAL_NO_WEAPON;
        if (gun == NAVAL_TORPEDO && order->phase == phase && !(t.aiming && i == t.phase)) ++*torpedoes;
        if (gun == NAVAL_BATTERY && phase >= NAVAL_PHASES && order->phase >= phase) ++*batteries;
        if (phase < NAVAL_PHASES && before[i].weapon && before[i].phase == phase && match->side[side].ship.weapon[before[i].weapon - 1].kind == NAVAL_TORPEDO)
            ++*torpedoes;
    }
    if (phase < NAVAL_PHASES)
        for (fires = naval_goes_on(match, side, orders, phase); fires; fires >>= 1) *batteries += fires & 1;
}

static int torpedoes_at_me(int phase)
{
    int torpedoes, batteries;
    coming(mine() ^ 1, phase, &torpedoes, &batteries);
    return torpedoes;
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
            t.about = 0;
            return;
        }
    t.about = 1; /* all four are placed: what the last one does */
}

static void open_drawer(int kind)
{
    int i, what, best = -1;

    for (i = 0; i < OPTIONS; i++) {
        int is = option_at(kind, i, &what);
        if (is && best < 0) best = i;
        if (is == 1 && refusal(kind, i, t.phase) == NAVAL_ALLOWED) { best = i; break; }
    }
    if (best < 0) {
        refuse(NAVAL_NOT_ARMED);
        return;
    }
    t.kind = kind, t.drawer = 1, t.option = best;
    t.refused = 0;
    t.sound = NAVAL_SOUND_CHOOSE;
}

static void close_drawer(void)
{
    t.drawer = 0;
    t.held = -1;
    t.refused = 0;
}

static void place(int kind, int option, int phase)
{
    NavalOrder order;
    NavalOrders among;
    NavalRefusal why = judge(kind, option, phase, &order, &among);
    int i, gun;

    t.phase = phase;
    t.kind = kind;
    t.aiming = t.ahead = t.sure = 0;
    if (why != NAVAL_ALLOWED) {
        refuse(why);
        return;
    }
    for (i = 0; i < NAVAL_PHASES; i++)
        if (memcmp(&among.phase[i], &t.orders.phase[i], sizeof among.phase[i])) t.filled &= ~(1 << i);
    t.orders = among;
    t.orders.phase[phase] = order;
    t.filled |= 1 << phase;
    close_drawer();
    t.sound = NAVAL_SOUND_CHOOSE;
    gun = weapon_kind(&order);
    if ((gun == NAVAL_TORPEDO || gun == NAVAL_BATTERY) && last_aim(phase) > first_aim(phase)) t.aiming = 1, t.arrival = order.phase;
    else next_phase();
}

static void take_back(int phase)
{
    if (!(t.filled >> phase & 1)) return;
    memset(&t.orders.phase[phase], 0, sizeof t.orders.phase[phase]);
    t.filled &= ~(1 << phase);
    t.about = t.sure = 0;
    t.sound = NAVAL_SOUND_BACK;
}

static void aim_at(int phase)
{
    if (phase < first_aim(t.phase) || phase > last_aim(t.phase)) return;
    t.arrival = phase;
    t.orders.phase[t.phase].phase = (uint8_t)phase; /* the spirit left is shown with it */
}

static void aimed(int phase)
{
    if (phase < first_aim(t.phase) || phase > last_aim(t.phase)) return;
    aim_at(phase);
    t.aiming = 0;
    t.sound = NAVAL_SOUND_CHOOSE;
    next_phase();
}

/* The other turn's columns: for the gun being aimed, when it reaches both, or to look at the winds. */
static int other_turn(int act)
{
    if (t.aiming) {
        if (first_aim(t.phase) >= NAVAL_PHASES || last_aim(t.phase) < NAVAL_PHASES) return 0;
        if (act) aim_at(t.arrival < NAVAL_PHASES ? NAVAL_PHASES : NAVAL_PHASES - 1);
    } else {
        if (!may_look()) return 0;
        if (act) t.ahead = !t.ahead;
    }
    if (act) t.sound = NAVAL_SOUND_MOVE;
    return 1;
}

static int is_bad(int phase)
{
    return t.filled >> phase & 1 &&
           naval_order_refused(naval_session_match(), mine(), &t.orders, phase, &t.orders.phase[phase]) != NAVAL_ALLOWED;
}

static void send_orders(void)
{
    int i, bad = 0;

    if (!naval_session_table_open()) return;
    t.aiming = t.ahead = 0;
    for (i = 0; i < NAVAL_PHASES; i++) bad |= is_bad(i);
    if (bad && !t.sure) {
        t.sure = 1;
        t.sound = NAVAL_SOUND_BACK;
        return;
    }
    close_drawer();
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

static int option_under(int x, int y)
{
    int i, what;
    for (i = 0; i < OPTIONS; i++)
        if (x >= OPTION_X(i) && x < OPTION_X(i) + OPTION_W && y >= OPTION_Y(i) && y < OPTION_Y(i) + OPTION_H) return option_at(t.kind, i, &what) ? i : -1;
    return -1;
}

static int on_button(int x, int y) { return x >= 232 && y >= 188; }
static int on_turn(int x, int y) { return x < 88 && y < GRID_Y - 6; }
static int on_menu(int x, int y) { return x < 44 && y >= GRID_Y - 6 && y < 54; }
static int on_ships(int x, int y) { return x < 44 && y >= 54 && y < GRID_BOTTOM; }

static void to_phase(int phase)
{
    t.phase = phase, t.about = t.filled >> phase & 1, t.refused = 0;
    t.sound = NAVAL_SOUND_MOVE;
}

/* A drawer is open: its options, the phases above it, and the way back. */
static void choose(const NavalInput *in)
{
    int column = in->down ? column_at(in->x, in->y) : column_at(t.x, t.y), what;

    if (in->down && !t.was_down) {
        t.held = option_under(in->x, in->y);
        if (t.held >= 0) {
            if (t.held != t.option) t.sound = NAVAL_SOUND_MOVE;
            t.option = t.held, t.refused = 0;
        } else if (column >= 0) to_phase(column);
        else if (in->x >= BACK_X - 2 || in->y < DRAWER_Y) close_drawer(), t.sound = NAVAL_SOUND_BACK;
    } else if (!in->down && t.was_down && t.held >= 0) { /* dropped: on a phase, or where it was taken */
        int held = t.held;
        t.held = -1;
        if (column >= 0) place(t.kind, held, column);
        else if (option_under(t.x, t.y) == held) place(t.kind, held, t.phase);
    }
    if (!t.drawer) return;
    if (in->pressed & (NAVAL_KEY_L | NAVAL_KEY_R)) to_phase((t.phase + (in->pressed & NAVAL_KEY_L ? NAVAL_PHASES - 1 : 1)) % NAVAL_PHASES);
    else if (in->pressed & (NAVAL_KEY_LEFT | NAVAL_KEY_RIGHT | NAVAL_KEY_UP | NAVAL_KEY_DOWN)) {
        int across = t.option ^ 1, down = t.option ^ 2, corner = t.option ^ 3;
        int to = in->pressed & (NAVAL_KEY_LEFT | NAVAL_KEY_RIGHT) ? across : down;
        if (!option_at(t.kind, to, &what)) to = corner;
        if (!option_at(t.kind, to, &what)) return;
        t.option = to, t.refused = 0;
        t.sound = NAVAL_SOUND_MOVE;
    } else if (in->pressed & NAVAL_KEY_A) place(t.kind, t.option, t.phase);
    else if (in->pressed & NAVAL_KEY_B) close_drawer(), t.sound = NAVAL_SOUND_BACK;
}

static void plan(const NavalInput *in)
{
    int column = in->down ? column_at(in->x, in->y) : column_at(t.x, t.y);

    if (t.drawer) {
        choose(in);
        return;
    }
    if (in->down && !t.was_down) {
        t.held = socket_at(in->x, in->y);
        if (t.held >= 0) {
            if (t.held != t.kind) t.sound = NAVAL_SOUND_MOVE;
            t.kind = t.held, t.refused = t.ahead = t.aiming = t.about = 0;
        } else if (on_turn(in->x, in->y)) other_turn(1);
        else if (column >= 0) {
            if (t.aiming) {
                int phase = looks_ahead() ? NAVAL_PHASES + column : column;
                if (phase >= first_aim(t.phase)) aimed(phase);
                else t.aiming = 0, to_phase(column);
            } else if (t.ahead) t.ahead = 0, t.sound = NAVAL_SOUND_MOVE;
            else if (column == t.phase && t.filled >> column & 1) take_back(column);
            else to_phase(column);
        } else if (on_button(in->x, in->y)) {
            if (t.aiming && other_turn(1)) return;
            send_orders();
            return;
        }
    } else if (!in->down && t.was_down && t.held >= 0) { /* dropped: on a phase, or where it was taken */
        int held = t.held;
        t.held = -1;
        if (column >= 0) t.phase = column;
        if (column >= 0 || socket_at(t.x, t.y) == held) {
            if (has_drawer(held)) open_drawer(held);
            else place(held, 0, t.phase);
        }
        return;
    }
    if (in->pressed & (NAVAL_KEY_L | NAVAL_KEY_R)) other_turn(1);
    else if (t.ahead && !t.aiming && in->pressed & ~NAVAL_KEY_X) t.ahead = 0, t.sound = NAVAL_SOUND_MOVE; /* back to this turn, nothing else */
    else if (in->pressed & (NAVAL_KEY_LEFT | NAVAL_KEY_RIGHT)) {
        int step = in->pressed & NAVAL_KEY_LEFT ? -1 : 1;
        if (t.aiming) {
            int first = first_aim(t.phase), last = last_aim(t.phase), to = t.arrival + step;
            aim_at(to < first ? last : to > last ? first : to);
            t.sound = NAVAL_SOUND_MOVE;
        } else to_phase((t.phase + step + NAVAL_PHASES) % NAVAL_PHASES);
    } else if (in->pressed & (NAVAL_KEY_UP | NAVAL_KEY_DOWN) && !t.aiming) {
        int step = in->pressed & NAVAL_KEY_UP ? -1 : 1, i;
        for (i = 0; i < KINDS; i++) {
            t.kind = (t.kind + step + KINDS) % KINDS;
            if (armed(t.kind)) break;
        }
        t.refused = t.about = 0;
        t.sound = NAVAL_SOUND_MOVE;
    } else if (in->pressed & NAVAL_KEY_A) {
        if (t.aiming) aimed(t.arrival);
        else if (has_drawer(t.kind)) open_drawer(t.kind);
        else place(t.kind, 0, t.phase);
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
    if (t.panel == PHRASES) {
        for (i = 0; i < NAVAL_PHRASES; i++)
            naval_ui_add(&t.ui, ID_PHRASE + i, NAVAL_PLATE, 8 + (i & 1) * 154, 12 + (i >> 1) * 42, 150, 38, naval_phrase(i));
        naval_ui_alike(&t.ui, 0);
        naval_ui_add(&t.ui, ID_CLOSE, NAVAL_PLATE, 8, 194, 84, 38, naval_word("Back"));
        naval_ui_add(&t.ui, ID_SHIPS, NAVAL_PLATE, 96, 194, 102, 38, naval_word("Ships"));
        naval_ui_add(&t.ui, ID_SURRENDER, NAVAL_PLATE, 202, 194, 110, 38, naval_word("Surrender"));
        naval_ui_alike(&t.ui, NAVAL_PHRASES);
    } else if (t.panel == SURE) {
        naval_ui_add(&t.ui, ID_CLOSE, NAVAL_PLATE, 24, 150, 130, 42, naval_word("No"));
        naval_ui_add(&t.ui, ID_SURE, NAVAL_PLATE, 166, 150, 130, 42, naval_word("Yes"));
    } else {
        naval_ui_add(&t.ui, ID_MINE, NAVAL_PLATE, 6, 4, 100, 34, naval_word("You"));
        naval_ui_add(&t.ui, ID_THEIRS, NAVAL_PLATE, 110, 4, 100, 34, naval_word("Foe"));
        naval_ui_add(&t.ui, ID_CLOSE, NAVAL_PLATE, 214, 4, 100, 34, naval_word("Back"));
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
    if (t.panel == SHIPS && in->pressed & (NAVAL_KEY_L | NAVAL_KEY_R)) t.ui.focus = t.theirs ? ID_MINE : ID_THEIRS, t.sound = NAVAL_SOUND_MOVE;
    if (t.panel == SHIPS && (t.ui.focus == ID_MINE || t.ui.focus == ID_THEIRS)) t.theirs = t.ui.focus == ID_THEIRS;
    if (id == ID_CLOSE) t.panel = NO_PANEL;
    else if (id == ID_SURRENDER) open_panel(SURE, ID_CLOSE);
    else if (id == ID_SHIPS) t.theirs = 0, open_panel(SHIPS, ID_MINE);
    else if (id == ID_SURE) t.panel = NO_PANEL, naval_session_surrender();
    else if (id >= ID_PHRASE) {
        naval_session_say(id - ID_PHRASE);
        t.said = id - ID_PHRASE, t.said_frames = 240;
        t.panel = NO_PANEL;
    }
}

void naval_table_step(const NavalInput *in)
{
    static uint32_t last;
    NavalStage stage = naval_session_stage();
    const NavalMatch *match = naval_session_match();
    uint32_t now[8];
    int heard, i, begun = stage >= NAVAL_STAGE_PLANNING && stage <= NAVAL_STAGE_OVER;
    uint32_t sum = 2166136261u;

    t.frames++;
    if (stage == NAVAL_STAGE_PLANNING && match->turn != t.turn) { /* a new turn: an empty table */
        t.turn = match->turn;
        memset(&t.orders, 0, sizeof t.orders);
        t.filled = t.phase = t.aiming = t.refused = t.ahead = t.warning = t.drawer = t.about = t.sure = 0;
        for (i = 0; i < NAVAL_PHASES; i++) t.warning |= torpedoes_at_me(i) > 0;
        t.held = -1;
        if (!armed(t.kind)) t.kind = armed(GUNS) ? GUNS : FOCUS;
        t.changed = 1;
    }
    while ((heard = naval_session_heard()) >= 0) t.heard = heard, t.heard_frames = 240, t.sound = NAVAL_SOUND_MOVE;
    if (t.heard_frames && !--t.heard_frames) t.heard = -1;
    if (t.said_frames && !--t.said_frames) t.said = -1;
    if (t.refused) t.refused--;

    if (t.panel) panel_step(in);
    else if (((in->down && !t.was_down && on_menu(in->x, in->y)) || in->pressed & (NAVAL_KEY_Y | NAVAL_KEY_START)) && !t.drawer) {
        t.held = -1;
        open_panel(PHRASES, in->pressed & NAVAL_KEY_START ? ID_SURRENDER : ID_PHRASE);
    } else if (in->down && !t.was_down && on_ships(in->x, in->y) && begun && !t.aiming) {
        t.held = -1;
        t.theirs = in->y >= 94;
        open_panel(SHIPS, t.theirs ? ID_THEIRS : ID_MINE);
    } else if (stage == NAVAL_STAGE_PLANNING && naval_session_table_open()) {
        plan(in);
        if (naval_session_stage() == NAVAL_STAGE_PLANNING) naval_session_draft(&t.orders);
    } else t.held = -1, t.drawer = 0;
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
#define RED_INK 0xA01008

static void ring(NavalCanvas *c, int x, int y, int radius, uint32_t rgb)
{
    int i, j;
    for (j = -radius; j <= radius; j++)
        for (i = -radius; i <= radius; i++) {
            int d = i * i + j * j;
            if (d <= radius * radius && d >= (radius - 2) * (radius - 2)) naval_fill(c, x + i, y + j, 1, 1, rgb, 255);
        }
}

/* Text that must end before `w` pixels. */
static void cut_text(NavalCanvas *c, int x, int y, int w, const char *text, uint32_t rgb)
{
    naval_clip(c, x, y - 1, w, 14);
    naval_text(c, x, y, text, rgb, 0);
    naval_clip_none(c);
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
        snprintf(text, sizeof text, naval_word("Turn %d/%d"), match->turn + ahead, NAVAL_TURNS);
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
                const NavalAct *act = &turn->act[phase][turn->first[phase] ^ k];
                if (act->done) hull[0] = act->hull[mine()], hull[1] = act->hull[mine() ^ 1];
            }
        }
        k = naval_text_width(naval_word("You"), 0), i = naval_text_width(naval_word("Foe"), 0);
        k = (k > i ? k : i) + 6; /* the bars begin after the longer word */
        for (i = 0; i < 2; i++) {
            const NavalShip *ship = &before->side[mine() ^ i].ship;
            int x = 20 + i * 142;
            naval_text(c, x, 13, naval_word(i ? "Foe" : "You"), i ? RED : GREEN, 0);
            naval_bar(c, x + k, 13, 96 - k, 11, hull[i], ship->hull, hull[i] * 4 < ship->hull ? 0xE04828 : 0x38C040);
            naval_number(c, x + 134, 13, (int)hull[i], WHITE, NAVAL_RIGHT);
        }
    }
}

/* The phases' numbers: in the middle, or at the left where the marks of a plan come after them. */
static void draw_column_heads(NavalCanvas *c, int lit, int plan)
{
    int i;
    for (i = 0; i < NAVAL_PHASES; i++) {
        if (i == lit) naval_fill(c, column_x[i], GRID_Y, column_w, GRID_BOTTOM - GRID_Y, 0x506840, 110);
        naval_text(c, column_x[i] + (plan ? 5 : column_w / 2), GRID_Y + 2, naval_phase_names[i], i == lit ? NAVAL_GOLD : SOFT, plan ? 0 : NAVAL_CENTRE);
    }
}

static void line(NavalCanvas *c, int y) { naval_fill(c, 9, y, 302, 1, 0x34505C, 255); }

/* What lasts on a ship, two at a time if there are more. */
static void draw_states(NavalCanvas *c, const uint8_t state[NAVAL_STATES], int y, uint32_t rgb)
{
    int has[NAVAL_STATES], count = 0, i, first;

    for (i = 0; i < NAVAL_STATES; i++) if (state[i]) has[count++] = i;
    if (!count) return;
    first = count > 2 ? (int)(t.frames / 64 % ((unsigned)(count + 1) / 2)) * 2 : 0;
    for (i = 0; i < 2 && first + i < count; i++) naval_put(c, naval_state_icon(has[first + i]), (count == 1 ? 18 : 10) + i * 16, y);
    naval_fill(c, 10, y + 15, 30, 1, rgb, 255);
}

/* The left column: whose each row is, and what lasts on both ships. */
static void draw_rows(NavalCanvas *c, const char *middle, uint32_t rgb)
{
    const NavalMatch *match = naval_session_match();
    const uint8_t *my_state = match->side[mine()].state, *their_state = match->side[mine() ^ 1].state;
    int i, any = 0;

    for (i = 0; i < NAVAL_STATES; i++) any |= my_state[i] | their_state[i];
    naval_text(c, 25, 58, naval_word("You"), GREEN, NAVAL_CENTRE);
    naval_text(c, 25, 119, naval_word("Foe"), RED, NAVAL_CENTRE);
    if (!any) naval_text(c, 25, 88, middle, rgb, NAVAL_CENTRE);
    draw_states(c, my_state, 76, GREEN);
    draw_states(c, their_state, 96, RED);
}

/* Guns ordered before that fire or hit in a phase, from the column's right edge: `against` they are the other captain's. */
static int draw_coming(NavalCanvas *c, int x, int y, int torpedoes, int batteries, int against)
{
    static const char *const icons[2] = {"order-torpedo-small", "order-battery-small"};
    int counts[2] = {torpedoes, batteries}, i, used = 0;
    char text[8];

    for (i = 0; i < 2; i++) {
        int at = x - 20 * used;
        if (!counts[i]) continue;
        naval_draw(c, naval_picture(icons[i]), at, y, against && t.frames / 16 & 1 ? 150 : 255, against ? NAVAL_FLIP : 0);
        naval_outline(c, at - 1, y - 1, 20, 20, against ? RED : GREEN);
        if (counts[i] > 1) {
            snprintf(text, sizeof text, "%d", counts[i]);
            naval_text(c, at + 12, y + 9, text, WHITE, NAVAL_SHADOW);
        }
        used++;
    }
    return used;
}

static void draw_winds(NavalCanvas *c, int x, const NavalWind *wind)
{
    const NavalMatch *match = naval_session_match();
    int me = mine(), burst = wind->great[me] && my_ship()->weapon[NAVAL_MOUNTS].kind == NAVAL_GREAT;

    draw_wind(c, x + 1, 56, wind->aim[me], wind->harm[me], 0);
    draw_wind(c, x + 1, 117, wind->aim[me ^ 1], wind->harm[me ^ 1], 1);
    if (burst) naval_put(c, "sign-burst", x + column_w - 16, 40);
    if (wind->great[me ^ 1] && match->side[me ^ 1].ship.weapon[NAVAL_MOUNTS].kind == NAVAL_GREAT) naval_put(c, "sign-burst", x + column_w - 13, 116);
}

/* The next turn's winds, and what is already on its way there. */
static void draw_ahead(NavalCanvas *c)
{
    const NavalMatch *match = naval_session_match();
    int i, me = mine(), first = t.aiming ? first_aim(t.phase) : 0, last = t.aiming ? last_aim(t.phase) : -1;
    int battery = t.aiming && weapon_kind(&t.orders.phase[t.phase]) == NAVAL_BATTERY;

    for (i = 0; i < NAVAL_PHASES; i++) naval_fill(c, column_x[i], GRID_Y, column_w, GRID_BOTTOM - GRID_Y, 0x284878, 90);
    draw_column_heads(c, t.aiming ? t.arrival - NAVAL_PHASES : -1, 1);
    line(c, 53), line(c, 73), line(c, 114);
    draw_rows(c, naval_word("Next"), NAVAL_GOLD);
    for (i = 0; i < NAVAL_PHASES; i++) {
        const NavalWind *wind = &match->wind[NAVAL_PHASES + i];
        int x = column_x[i], phase = NAVAL_PHASES + i, torpedoes, batteries, used;
        int burst = wind->great[me] && my_ship()->weapon[NAVAL_MOUNTS].kind == NAVAL_GREAT;
        draw_winds(c, x, wind);
        if (wind->first == me) naval_text(c, x + column_w - (burst ? 16 : 1), GRID_Y + 2, naval_word("1st"), GREEN, NAVAL_RIGHT);
        coming(me, phase, &torpedoes, &batteries);
        used = draw_coming(c, x + column_w - 21, 85, torpedoes, batteries, 0);
        if (t.aiming && phase >= first && phase <= last) {
            int lit = battery ? phase <= t.arrival : phase == t.arrival;
            naval_outline(c, x + 1, 74, column_w - 2, 39, lit ? NAVAL_GOLD : 0x907030);
            if (lit && !battery && t.frames / 16 & 1) naval_put(c, "order-torpedo-small", x + (used > 1 ? 3 : 8), 85);
        }
    }
}

static void draw_order(NavalCanvas *c, int i)
{
    const NavalOrder *order = &t.orders.phase[i];
    const NavalShip *ship = my_ship();
    int x = column_x[i], me = mine(), torpedoes, batteries, up, down, shared, gun = weapon_kind(order), cost = 0, bad = is_bad(i);
    char text[16];

    coming(me, i, &torpedoes, &batteries);
    up = draw_coming(c, x + column_w - 21, 75, torpedoes, batteries, 0);
    coming(me ^ 1, i, &torpedoes, &batteries);
    down = draw_coming(c, x + column_w - 21, 94, torpedoes, batteries, 1);
    shared = up || down; /* what comes from before has the right side: the order small, its figures round it */
    if (!(t.filled >> i & 1)) { /* what an empty phase is, and who has it */
        const char *who = officer_name(i);
        if (naval_session_stage() == NAVAL_STAGE_PLANNING) naval_draw(c, naval_picture("order-focus-small"), shared ? x + 4 : x + (column_w - 18) / 2, 78, 90, NAVAL_GREY);
        if (!down) naval_text(c, x + column_w / 2, 99, who, SOFT, NAVAL_CENTRE);
        else if (down < 2) cut_text(c, x + 3, 99, column_w - 25, who, SOFT);
        return;
    }
    if (order->kind == NAVAL_FIRE) cost = ship->weapon[order->what].cost;
    else if (order->kind == NAVAL_USE) cost = ship->thing[order->what].cost;
    naval_draw(c, naval_picture(naval_order_icon(ship, order->kind, order->what, shared)), x + 4, shared ? 76 : 78, bad ? 130 : 255, bad ? NAVAL_GREY : 0);
    if (bad) {
        if (up < 2) naval_text(c, x + (shared ? 25 : 40), shared ? 79 : 86, "?!", RED, 0);
        return;
    }
    if (cost && up < 2) {
        snprintf(text, sizeof text, "-%d", cost);
        naval_text(c, x + (shared ? 25 : 38), shared ? 79 : gun == NAVAL_TORPEDO || gun == NAVAL_BATTERY ? 78 : 86, text, SOFT, 0);
    }
    if (gun == NAVAL_TORPEDO || (gun == NAVAL_BATTERY && order->phase > i)) {
        snprintf(text, sizeof text, "%s%s", order->phase >= NAVAL_PHASES ? "+" : ">", naval_phase_names[order->phase % NAVAL_PHASES]);
        if (down < 2) naval_text(c, x + (shared ? 7 : 38), shared ? 98 : 93, text, ORANGE, 0);
    } else if (order->kind == NAVAL_USE && ship->thing[order->what].effect == NAVAL_SET_STATE)
        naval_put(c, naval_state_icon(ship->thing[order->what].state), x + (shared ? 6 : 40), shared ? 97 : cost ? 97 : 86);
}

static void draw_plan(NavalCanvas *c)
{
    const NavalMatch *match = naval_session_match();
    int planning = naval_session_stage() == NAVAL_STAGE_PLANNING, i, me = mine();
    int over = t.held >= 0 ? column_at(t.x, t.y) : -1;
    int first = t.aiming ? first_aim(t.phase) : 0, last = t.aiming ? last_aim(t.phase) : -1;
    int battery = t.aiming && weapon_kind(&t.orders.phase[t.phase]) == NAVAL_BATTERY;

    if (planning && looks_ahead()) {
        draw_ahead(c);
        return;
    }
    draw_column_heads(c, planning ? over >= 0 ? over : t.phase : -1, 1);
    line(c, 53), line(c, 73), line(c, 114);
    naval_put(c, "sign-speak", 16, 36);
    draw_rows(c, naval_word("Order"), WHITE);
    for (i = 0; i < NAVAL_PHASES; i++) {
        int x = column_x[i], burst = match->wind[i].great[me] && my_ship()->weapon[NAVAL_MOUNTS].kind == NAVAL_GREAT;
        NavalMatch then;
        draw_winds(c, x, &match->wind[i]);
        naval_foresee(match, me, &t.orders, i, &then); /* one made quick acts first */
        if (naval_acts_first(&then, me, i)) naval_text(c, x + column_w - (burst ? 16 : 1), GRID_Y + 2, naval_word("1st"), GREEN, NAVAL_RIGHT);
        draw_order(c, i);
        if (t.aiming && i >= first && i <= last) {
            int lit = battery ? i <= t.arrival : i == t.arrival;
            naval_outline(c, x + 1, 74, column_w - 2, 39, lit ? NAVAL_GOLD : 0x907030);
            if (lit && !battery && t.frames / 16 & 1) naval_put(c, "order-torpedo-small", x + column_w - 22, 84);
        }
    }
    if (planning && !t.aiming) naval_outline(c, column_x[t.phase], 74, column_w, 40, NAVAL_GOLD);
}

/* What came of an act, in a few letters; -1, or the state it gave. */
static int act_words(const NavalShip *ship, const NavalAct *act, char text[24], uint32_t *rgb)
{
    int i, damage = 0, critical = 0, stopped = 0, state = -1;

    for (i = 0; i < act->shots; i++)
        damage += act->shot[i].damage, critical |= act->shot[i].result == NAVAL_CRITICAL, stopped |= act->shot[i].result == NAVAL_STOPPED;
    text[0] = 0;
    *rgb = WHITE;
    if (act->failed) snprintf(text, 24, "%s", naval_word("silenced")), *rgb = SOFT;
    else if (damage) snprintf(text, 24, "%d%s", damage, critical ? "!" : ""), *rgb = critical ? ORANGE : WHITE;
    else if (act->mended) snprintf(text, 24, "+%d", (int)act->mended), *rgb = GREEN;
    else if (act->kind == NAVAL_USE && ship->thing[act->what].effect == NAVAL_SET_STATE) state = ship->thing[act->what].state;
    else if (act->shots) snprintf(text, 24, "%s", naval_word(stopped ? "stopped" : "miss")), *rgb = SOFT;
    else if (act->launched > NAVAL_PHASES) snprintf(text, 24, naval_word("next %s"), naval_phase_names[(act->launched - 1) % NAVAL_PHASES]), *rgb = ORANGE;
    else if (act->launched) snprintf(text, 24, "%s", naval_word("away")), *rgb = ORANGE;
    else if (act->spirit > 0) snprintf(text, 24, "+%d", act->spirit), *rgb = 0x60C8FF;
    return state;
}

/* The weapon of what an act brings from a phase before, a battery that goes on or a torpedo; -1 none. */
static int late_of(const NavalAct *act, int phase)
{
    int i;
    for (i = act->shots - 1; i >= 0; i--)
        if (act->shot[i].from != phase && act->shot[i].weapon < NAVAL_WEAPONS) return act->shot[i].weapon;
    return -1;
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
            int side = turn->first[phase] ^ k, y = side == mine() ? 54 : 95, x = column_x[phase], late, state;
            const NavalAct *act = &turn->act[phase][side];
            const NavalShip *ship = &before->side[side].ship;
            char text[24];
            uint32_t rgb;
            if (k >= acts) {
                if (phase == t.seen_phase && k == acts && t.frames / 16 & 1) naval_text(c, x + column_w / 2, y + 14, "...", SOFT, NAVAL_CENTRE);
                continue;
            }
            if (!act->done) continue;
            /* what it does, and beside it what comes from a phase before: a battery's repeats, a torpedo */
            late = late_of(act, phase);
            naval_draw(c, naval_picture(naval_order_icon(ship, act->kind, act->what, 0)), x + (column_w - 30) / 2 - (late >= 0 ? 10 : 0), y,
                       act->failed ? 130 : 255, act->failed ? NAVAL_GREY : 0);
            if (late >= 0) naval_put(c, naval_weapon_icon(ship->weapon[late].kind, 1), x + column_w / 2 + 8, y + 6);
            state = act_words(ship, act, text, &rgb);
            if (state >= 0) naval_put(c, naval_state_icon(state), x + column_w / 2 - 7, y + 27);
            else naval_text(c, x + column_w / 2, y + 28, text, rgb, NAVAL_CENTRE | NAVAL_SHADOW);
        }
    }
}

/* -- words ---------------------------------------------------------------------------------------------- */

static const char *refusal_words(NavalRefusal why, int shortly)
{
    switch (why) {
    case NAVAL_NO_SPIRIT: return shortly ? NAVAL_SAYS("no spirit") : NAVAL_SAYS("Not enough spirit in this phase: focus before it.");
    case NAVAL_NO_WIND: return shortly ? NAVAL_SAYS("needs a star") : NAVAL_SAYS("The great cannon needs the wind of a phase marked with a star.");
    case NAVAL_NONE_LEFT: return shortly ? NAVAL_SAYS("none left") : NAVAL_SAYS("None is left in this battle.");
    case NAVAL_NO_ROOM: return shortly ? NAVAL_SAYS("too late") : NAVAL_SAYS("A torpedo hits in a later phase: there is none after this one.");
    case NAVAL_BUSY: return shortly ? NAVAL_SAYS("still firing") : NAVAL_SAYS("That gun still fires from the turn before.");
    case NAVAL_NO_POINTS: return shortly ? NAVAL_SAYS("no spells left") : NAVAL_SAYS("The officer of this phase has no spells left.");
    case NAVAL_NO_VOICE: return shortly ? NAVAL_SAYS("silenced") : NAVAL_SAYS("Your ship is silenced: no spells for now.");
    default: return shortly ? "" : NAVAL_SAYS("Your ship does not have it.");
    }
}

static const char *weapon_name(const NavalShip *ship, int weapon)
{
    const char *name = weapon < NAVAL_MOUNTS ? naval_piece_name(ship->weapon[weapon].piece, ship->id) : naval_great_name(ship->id);
    return name[0] ? name : naval_word(weapon < NAVAL_MOUNTS ? "Gun" : "Great cannon");
}

static const char *what_name(const NavalShip *ship, int kind, int what)
{
    if (kind == NAVAL_FIRE) return weapon_name(ship, what);
    if (kind == NAVAL_USE) return naval_piece_name(ship->thing[what].piece, ship->id);
    return naval_word(kind == NAVAL_GUARD ? "Guard" : "Focus");
}

/* What an order is expected to do in a phase. */
static void order_figures(int kind, int what, int phase, int hits, char out[64])
{
    const NavalShip *ship = my_ship();
    NavalMatch then;

    out[0] = 0;
    naval_foresee(naval_session_match(), mine(), &t.orders, phase, &then);
    if (kind == NAVAL_FIRE) snprintf(out, 64, naval_word("hits %d%%, about %d"), naval_chance(&then, mine(), what, hits),
                                     (int)naval_damage(&then, mine(), what, hits, hits == phase));
    else if (kind == NAVAL_USE) {
        char words[32];
        naval_thing_words(ship, &ship->thing[what], naval_thing_damage(&then, mine(), what, phase), words);
        snprintf(out, 64, "%s", words);
    }
}

/* What the foot of the table says while the captain plans. */
static void foot_words(char out[200], uint32_t *rgb)
{
    const NavalShip *ship = my_ship();
    char figures[64];

    *rgb = WHITE;
    out[0] = 0;
    if (t.sure) {
        snprintf(out, 200, "%s", naval_word("An order marked ?! cannot be done as things stand. Send again to go without it.")), *rgb = RED;
        return;
    }
    if (t.refused) {
        snprintf(out, 200, "%s", naval_word(refusal_words(t.why, 0))), *rgb = RED;
        return;
    }
    if (t.aiming) {
        const NavalOrder *order = &t.orders.phase[t.phase];
        int next = t.arrival >= NAVAL_PHASES;
        *rgb = NAVAL_GOLD;
        if (weapon_kind(order) == NAVAL_BATTERY) {
            int volleys = t.arrival - t.phase + 1;
            char where[24];
            snprintf(where, sizeof where, next ? naval_word("next %s") : "%s", naval_phase_names[t.arrival % NAVAL_PHASES]);
            snprintf(out, 200, naval_word(volleys == 1 ? "Until which phase does it fire?\nto %s: %d volley, spirit %d"
                                                       : "Until which phase does it fire?\nto %s: %d volleys, spirit %d"), where, volleys,
                     ship->weapon[order->what].cost * volleys);
            return;
        }
        order_figures(NAVAL_FIRE, order->what, t.phase, t.arrival, figures);
        snprintf(out, 200, "%s\n%s: %s", naval_word(next ? "In the next turn: they will see it." : "Where does the torpedo hit?"),
                 naval_phase_names[t.arrival % NAVAL_PHASES], figures);
        return;
    }
    if (t.ahead) {
        snprintf(out, 200, "%s", naval_word("The winds of the next turn.\nTorpedoes and batteries reach it."));
        return;
    }
    if (t.warning) {
        char where[24] = "";
        size_t used = 0;
        int i, all = 0;
        for (i = 0; i < NAVAL_PHASES; i++) all += torpedoes_at_me(i);
        for (i = 0; i < NAVAL_PHASES; i++)
            if (torpedoes_at_me(i)) used += (size_t)snprintf(where + used, sizeof where - used, "%s%s", used ? ", " : "", naval_phase_names[i]);
        snprintf(out, 200, naval_word(all > 1 ? "Torpedoes come at you in %s.\nGuard there: they do half."
                                              : "A torpedo comes at you in %s.\nGuard there: it does half."), where);
        *rgb = RED;
        return;
    }
    if (t.about && t.filled >> t.phase & 1) { /* the order there */
        const NavalOrder *order = &t.orders.phase[t.phase];
        int gun = weapon_kind(order);
        order_figures(order->kind, order->what, t.phase, gun == NAVAL_TORPEDO ? order->phase : t.phase, figures);
        snprintf(out, 200, "%s, %s: %s\n%s", naval_phase_names[t.phase], officer_name(t.phase), what_name(ship, order->kind, order->what),
                 figures[0] ? figures : naval_word(order->kind == NAVAL_GUARD ? "what hits here does half" : "gives spirit for what comes after"));
        return;
    }
    if (!armed(t.kind)) snprintf(out, 200, naval_word("%s: your ship carries none."), naval_word(kind_names[t.kind]));
    else if (t.kind == GREAT) {
        order_figures(NAVAL_FIRE, NAVAL_MOUNTS, t.phase, t.phase, figures);
        snprintf(out, 200, naval_word("%s: spirit %d\n%s; needs a star"), weapon_name(ship, NAVAL_MOUNTS), ship->weapon[NAVAL_MOUNTS].cost, figures);
    } else if (t.kind == GUARD) snprintf(out, 200, "%s", naval_word("Guard: what hits in this phase does half. Costs nothing."));
    else if (t.kind == FOCUS) snprintf(out, 200, naval_word("Focus +%d: spirit for the phases after. An empty phase is one too."), naval_focus_gives(ship));
    else {
        int ready = ready_in(t.kind, t.phase), i;
        for (i = 0; i < NAVAL_PHASES && t.kind == GUNS; i++) /* one ordered in another phase could move: it is not counted */
            ready -= i != t.phase && weapon_kind(&t.orders.phase[i]) != NAVAL_NO_WEAPON && t.orders.phase[i].what < NAVAL_MOUNTS &&
                     refusal(GUNS, t.orders.phase[i].what, t.phase) == NAVAL_ALLOWED;
        snprintf(out, 200, naval_word("%s, phase %s (%s): %d ready\n%s"), naval_word(kind_names[t.kind]), naval_phase_names[t.phase], officer_name(t.phase),
                 ready, naval_word(t.kind == GUNS ? "Each gun fires once in a turn." : t.kind == MAGIC ? "Spells never miss." :
                                                        t.kind == ITEMS ? "Things cost no spirit." : "Once each in a battle."));
    }
}

/* -- the drawer ----------------------------------------------------------------------------------------- */

static void draw_option(NavalCanvas *c, int i)
{
    const NavalShip *ship = my_ship();
    const NavalMatch *match = naval_session_match();
    int x = OPTION_X(i), y = OPTION_Y(i) + (t.held == i), what, is = option_at(t.kind, i, &what), lit = t.option == i;
    NavalRefusal why = is == 1 ? refusal(t.kind, i, t.phase) : NAVAL_ALLOWED;
    int off = is != 1 || why != NAVAL_ALLOWED, cost = 0, j, ordered = -1;
    uint32_t ink = off ? 0x7A6C54 : NAVAL_INK, soft = off ? 0x8A7C64 : NAVAL_INK_SOFT;
    const char *name, *icon;
    const NavalPicture *picture;
    char text[64], third[64] = "";
    NavalMatch then;

    naval_stretch(c, lit ? "square-on" : "square", x, y, OPTION_W, OPTION_H, 6, 6, 6, 6, is ? off && !lit ? 200 : 255 : 90);
    if (!is) {
        naval_text(c, x + OPTION_W / 2, y + 18, naval_word("empty"), 0x8A7C64, NAVAL_CENTRE);
        return;
    }
    for (j = 0; j < NAVAL_PHASES; j++)
        if (t.filled >> j & 1 && kind_of(&t.orders.phase[j]) == t.kind && t.orders.phase[j].what == what) ordered = j;
    naval_foresee(match, mine(), &t.orders, t.phase, &then);
    text[0] = 0;
    if (t.kind == GUNS) {
        const NavalWeapon *w = &ship->weapon[what];
        int hits = w->kind == NAVAL_TORPEDO ? t.phase + 1 : t.phase;
        name = weapon_name(ship, what), icon = naval_weapon_icon(w->kind, 1), cost = w->cost;
        if (hits < 2 * NAVAL_PHASES) snprintf(text, sizeof text, naval_word("%d%%  about %d"), naval_chance(&then, mine(), what, hits), (int)naval_damage(&then, mine(), what, hits, hits == t.phase));
        if (w->kind == NAVAL_BATTERY) snprintf(third, sizeof third, naval_word(w->reach == 1 ? "+%d phase" : "+%d phases"), w->reach);
        else if (w->kind == NAVAL_TORPEDO) snprintf(third, sizeof third, naval_word(w->reach == 1 ? "within %d phase" : "within %d phases"), w->reach);
        else snprintf(third, sizeof third, "%s", naval_word("one volley"));
        if (ordered >= 0 && ordered != t.phase) snprintf(third, sizeof third, naval_word("moves from %s"), naval_phase_names[ordered]);
    } else {
        const NavalThing *thing = &ship->thing[what];
        name = naval_piece_name(thing->piece, ship->id), icon = naval_piece_icon(thing->piece), cost = thing->cost;
        if (is == 2) {
            snprintf(text, sizeof text, "%s", naval_word("works by itself"));
            naval_piece_figures(ship->id, NULL, thing->piece, third);
        } else {
            int uses = naval_uses_before(match, mine(), &t.orders, t.phase, what);
            naval_thing_words(ship, thing, naval_thing_damage(&then, mine(), what, t.phase), text);
            if (t.kind == MAGIC) snprintf(third, sizeof third, "%s: %d", officer_name(t.phase), naval_points_before(match, mine(), &t.orders, t.phase));
            else if (t.kind == ITEMS) snprintf(third, sizeof third, naval_word("left: %d"), uses);
            else snprintf(third, sizeof third, "%s", naval_word("once"));
        }
    }
    picture = icon ? naval_picture(icon) : NULL;
    if (picture) naval_draw(c, picture, x + 15 - picture->w / 2, y + 15 - picture->h / 2, off ? 130 : 255, off ? NAVAL_GREY : 0);
    cut_text(c, x + 29, y + 5, OPTION_W - 33, name, ink);
    if (t.kind != GUNS && is == 1 && ship->thing[what].effect == NAVAL_SET_STATE) {
        naval_draw(c, naval_picture(naval_state_icon(ship->thing[what].state)), x + 29, y + 18, off ? 130 : 255, off ? NAVAL_GREY : 0);
        snprintf(text, sizeof text, naval_word(ship->thing[what].turns == 1 ? "%d turn" : "%d turns"), ship->thing[what].turns);
        naval_text(c, x + 47, y + 19, text, ink, 0);
    } else cut_text(c, x + 29, y + 19, OPTION_W - 33, text, ink);
    if (why != NAVAL_ALLOWED) naval_text(c, x + 8, y + 33, naval_word(refusal_words(why, 1)), RED_INK, 0);
    else naval_text(c, x + 8, y + 33, third, ordered >= 0 && ordered != t.phase ? RED_INK : soft, 0);
    if (cost && is == 1) {
        snprintf(text, sizeof text, "-%d", cost);
        naval_text(c, x + OPTION_W - 6, y + 33, text, why == NAVAL_NO_SPIRIT ? RED_INK : ink, NAVAL_RIGHT);
        naval_draw_within(c, naval_picture("order-focus-small"), x + OPTION_W - 8 - naval_text_width(text, 0) - 14, y + 32, 14, 14);
    }
}

static void draw_drawer(NavalCanvas *c)
{
    int i;

    naval_fill(c, 0, DRAWER_Y, 320, 240 - DRAWER_Y, 0x101A20, 255);
    naval_fill(c, 0, DRAWER_Y, 320, 1, 0xA88848, 255);
    for (i = 0; i < OPTIONS; i++) draw_option(c, i);
    naval_put(c, tokens[t.kind], BACK_X + 3, 141);
    naval_text(c, BACK_X + 18, 174, naval_phase_names[t.phase], NAVAL_GOLD, NAVAL_CENTRE);
    naval_stretch(c, "square", BACK_X, 190, 36, OPTION_H, 6, 6, 6, 6, 255);
    naval_put(c, "left", BACK_X + 11, 206);
}

/* -- both ships, open ----------------------------------------------------------------------------------- */

static void draw_ships(NavalCanvas *c)
{
    int side = t.theirs ? mine() ^ 1 : mine(), i, y = 46, rows = 0, step;
    const NavalSide *s = &naval_session_match()->side[side];
    const NavalShip *ship = &s->ship;
    const NavalFit *fit = t.theirs ? naval_session_their_fit() : naval_session_my_fit();
    const char *name = naval_ship_name(ship->id);
    char text[48];
    static const char *const names[] = {
        NAVAL_SAYS("Armour"), NAVAL_SAYS("Magic armour"), NAVAL_SAYS("Dodge"), NAVAL_SAYS("Critical"), NAVAL_SAYS("Spells")
    };
    int values[5];

    values[0] = ship->defence, values[1] = ship->shield, values[2] = ship->dodge, values[3] = ship->sharp, values[4] = ship->magic;
    naval_card(c, 4, 40, 148, 196);
    naval_card(c, 154, 40, 162, 196);
    naval_text(c, 14, y, name[0] ? name : "?", NAVAL_INK, 0), y += 14;
    naval_bar(c, 14, y + 1, 62, 9, s->hull, ship->hull, s->hull * 4 < ship->hull ? 0xE04828 : 0x38A040);
    snprintf(text, sizeof text, "%d", (int)s->hull);
    naval_text(c, 142, y, text, NAVAL_INK, NAVAL_RIGHT), y += 13;
    naval_text(c, 14, y, naval_word("Spirit"), NAVAL_INK_SOFT, 0);
    snprintf(text, sizeof text, "%d/%d +%d", s->spirit, ship->spirit_most, ship->spirit_gain);
    naval_text(c, 142, y, text, NAVAL_INK, NAVAL_RIGHT), y += 13;
    for (i = 0; i < 5; i++) {
        if (!values[i] && i >= 3) continue;
        naval_text(c, 14, y, naval_word(names[i]), NAVAL_INK_SOFT, 0);
        snprintf(text, sizeof text, i >= 3 ? "+%d%%" : "%d", values[i]);
        naval_text(c, 142, y, text, NAVAL_INK, NAVAL_RIGHT), y += 13;
    }
    naval_fill(c, 14, y + 1, 128, 1, 0x8A6C40, 255), y += 4;
    for (i = 0; i < NAVAL_PHASES; i++) { /* the officers, and the spells each may still cast */
        naval_text(c, 14, y, naval_phase_names[i], NAVAL_INK_SOFT, 0);
        naval_text(c, 40, y, naval_piece_name(fit->place[NAVAL_FIT_OFFICERS + i], ship->id), NAVAL_INK, 0);
        naval_draw_within(c, naval_picture("order-magic-small"), 116, y - 1, 13, 13);
        naval_number(c, 142, y, s->points[i], NAVAL_INK, NAVAL_RIGHT), y += 13;
    }
    for (i = 0; i < NAVAL_STATES; i++) { /* what lasts on it, in two columns */
        int x = 14 + (rows & 1) * 66;
        if (!s->state[i]) continue;
        naval_put(c, naval_state_icon(i), x, y + 2 + rows / 2 * 15);
        snprintf(text, sizeof text, naval_word(s->state[i] == 1 ? "%d turn" : "%d turns"), s->state[i]);
        naval_text(c, x + 17, y + 3 + rows / 2 * 15, text, NAVAL_INK, 0), rows++;
    }
    for (rows = 0, i = 0; i < NAVAL_WEAPONS; i++) rows += ship->weapon[i].kind != NAVAL_NO_WEAPON;
    for (i = 0; i < NAVAL_THINGS; i++) rows += ship->thing[i].piece != 0;
    step = rows > 13 ? 186 / rows : 14, y = 46;
    for (i = 0; i < NAVAL_WEAPONS; i++) {
        const NavalWeapon *w = &ship->weapon[i];
        if (w->kind == NAVAL_NO_WEAPON) continue;
        naval_draw_within(c, naval_picture(naval_weapon_icon(w->kind, 1)), 161, y - 1, 13, 13);
        cut_text(c, 177, y, 106, weapon_name(ship, i), NAVAL_INK);
        naval_number(c, 308, y, w->power, NAVAL_INK_SOFT, NAVAL_RIGHT), y += step;
    }
    for (i = 0; i < NAVAL_THINGS; i++) {
        const NavalThing *thing = &ship->thing[i];
        const char *icon = naval_piece_icon(thing->piece);
        int spent = thing->effect && !NAVAL_IS_SPELL(i) && !s->left[i];
        if (!thing->piece) continue;
        if (icon) naval_draw_within(c, naval_picture(icon), 161, y - 1, 13, 13);
        cut_text(c, 177, y, 112, naval_piece_name(thing->piece, ship->id), spent ? 0x9A8C70 : NAVAL_INK);
        if (thing->effect && NAVAL_IS_SPELL(i)) snprintf(text, sizeof text, "-%d", thing->cost);
        else if (thing->effect) snprintf(text, sizeof text, "x%d", s->left[i]);
        else text[0] = 0;
        naval_text(c, 308, y, text, spent ? 0x9A8C70 : NAVAL_INK_SOFT, NAVAL_RIGHT), y += step;
    }
}

/* -- the whole of it ------------------------------------------------------------------------------------ */

static void bubble(NavalCanvas *c, int y, const char *who, int phrase, uint32_t rgb)
{
    char text[64];
    snprintf(text, sizeof text, "%s: %s", who, naval_phrase(phrase));
    naval_text(c, 12, y, text, rgb, 0);
}

/* The acts just seen, by name. */
static void draw_seen(NavalCanvas *c)
{
    const NavalTurn *turn = naval_session_turn();
    int phase = t.seen_acts ? t.seen_phase : t.seen_phase - 1, acts = t.seen_acts ? t.seen_acts : 2, k, y = 195;

    if (phase >= turn->phases) phase = turn->phases - 1, acts = 2;
    if (phase < 0) {
        naval_paragraph(c, 12, 195, 218, naval_word("Watch the battle above. What each ship does is written here."), WHITE, 0);
        return;
    }
    for (k = 0; k < acts; k++, y += 14) {
        int side = turn->first[phase] ^ k, mark;
        const NavalAct *act = &turn->act[phase][side];
        const NavalShip *ship = &naval_session_before()->side[side].ship;
        const char *who = naval_word(side == mine() ? "You" : "Foe"), *name = what_name(ship, act->kind, act->what);
        char words[24], tail[64] = "";
        int late, room, x = 14 + naval_text_width(who, 0) + 4;
        uint32_t rgb;
        if (!act->done) continue;
        naval_text(c, 12, y, who, side == mine() ? GREEN : RED, 0);
        late = late_of(act, phase);
        if (late >= 0) { /* its order, and apart from it what came from a phase before */
            NavalAct own = *act, before = {0};
            int i;
            before.kind = NAVAL_GUARD;
            for (i = own.shots = 0; i < act->shots; i++) {
                NavalAct *whose = act->shot[i].from != phase && act->shot[i].weapon < NAVAL_WEAPONS ? &before : &own;
                whose->shot[whose->shots++] = act->shot[i];
            }
            if (own.kind == NAVAL_FOCUS || own.kind == NAVAL_GUARD) own.spirit = 0;
            mark = act_words(ship, &own, words, &rgb);
            snprintf(tail, sizeof tail, "%s%s; ", words[0] || mark >= 0 ? " " : "", mark >= 0 ? naval_state_name(mark) : words);
            act_words(ship, &before, words, &rgb);
            snprintf(tail + strlen(tail), sizeof tail - strlen(tail), "%s %s", naval_word(ship->weapon[late].kind == NAVAL_TORPEDO ? "torpedo" : "battery"), words);
        } else {
            mark = act_words(ship, act, words, &rgb);
            if (words[0] || mark >= 0) snprintf(tail, sizeof tail, ": %s", mark >= 0 ? naval_state_name(mark) : words);
        }
        room = 214 + 14 - x - naval_text_width(tail, 0); /* a long name gives way to what came of it */
        cut_text(c, x, y, room, name, WHITE);
        x += naval_text_width(name, 0) < room ? naval_text_width(name, 0) : room;
        naval_text(c, x, y, tail, WHITE, 0);
    }
}

void naval_table_draw(NavalCanvas *c)
{
    NavalStage stage = naval_session_stage();
    int planning = stage == NAVAL_STAGE_PLANNING && naval_session_table_open(), i;
    char text[200];
    uint32_t rgb = WHITE;

    naval_clip_none(c);
    if (t.panel) {
        naval_put(c, "sheet-bottom", 0, 0);
        panel_things();
        if (t.panel == SURE) {
            naval_card(c, 16, 40, 288, 96);
            naval_paragraph(c, 30, 60, 260, naval_word("Strike your colours? The other captain wins this battle."), NAVAL_INK, 0);
        } else if (t.panel == SHIPS) draw_ships(c);
        naval_ui_draw(&t.ui, c);
        return;
    }
    naval_put(c, "table", 0, 0);
    if (stage < NAVAL_STAGE_PLANNING) return;
    draw_strip(c);
    if (stage == NAVAL_STAGE_SHOWING) draw_show(c);
    else if (stage == NAVAL_STAGE_PLANNING || stage == NAVAL_STAGE_SEALED) draw_plan(c);

    if (planning && t.drawer) {
        draw_drawer(c);
        if (t.held >= 0 && t.y < DRAWER_Y) naval_draw(c, naval_picture(tokens[t.kind]), t.x - 15, t.y - 24, 230, 0);
        return;
    }
    for (i = 0; i < KINDS; i++) {
        int has = armed(i), may = planning && has && ready_in(i, t.phase) > 0;
        if (!has) continue;
        naval_draw(c, naval_picture(tokens[i]), socket_x[i] - 15, SOCKET_Y - 15, may ? 255 : 110, may ? 0 : NAVAL_GREY);
        if (planning && i == t.kind && !t.aiming) ring(c, socket_x[i], SOCKET_Y, 19, NAVAL_GOLD);
    }

    text[0] = 0;
    if (stage == NAVAL_STAGE_PLANNING && !planning) snprintf(text, sizeof text, "%s", naval_word("The turn is about to begin."));
    else if (planning) foot_words(text, &rgb);
    else if (stage == NAVAL_STAGE_SEALED) snprintf(text, sizeof text, "%s", naval_word(naval_session_away() ? "The other captain is out of reach: waiting for them."
                                                                                       : "Your orders are sealed. The other captain still plans."));
    else if (stage != NAVAL_STAGE_SHOWING) snprintf(text, sizeof text, "%s", naval_word(stage == NAVAL_STAGE_BROKEN ? "The battle has been cut short." : "The battle is over."));
    if (t.heard >= 0 || t.said >= 0) {
        if (t.heard >= 0) bubble(c, 195, naval_session_their_name(), t.heard, NAVAL_GOLD);
        if (t.said >= 0) bubble(c, 209, naval_word("You"), t.said, WHITE);
    } else if (stage == NAVAL_STAGE_SHOWING) draw_seen(c);
    else naval_paragraph(c, 12, naval_paragraph_lines(218, text) > 2 ? 190 : 195, 218, text, rgb, 0);

    if (planning && t.aiming && other_turn(0)) naval_text(c, 273, 203, naval_word(looks_ahead() ? "This turn" : "Next turn"), NAVAL_CREAM, NAVAL_CENTRE | NAVAL_SHADOW);
    else naval_text(c, 273, planning ? 197 : 203, naval_word(planning ? "Send" : stage == NAVAL_STAGE_SEALED ? "Sealed" : ""), planning ? NAVAL_CREAM : 0x5C2C10,
               (planning ? NAVAL_BIG : 0) | NAVAL_CENTRE | (planning ? NAVAL_SHADOW : 0));
    if ((stage == NAVAL_STAGE_PLANNING || stage == NAVAL_STAGE_SEALED) && naval_session_they_sealed()) naval_put(c, "sign-check", 12, 128);
    if (t.held >= 0) naval_draw(c, naval_picture(tokens[t.held]), t.x - 15, t.y - 24, 230, 0);
}
